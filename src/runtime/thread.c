// Threads (atmos-threads; the design in .claude/plans/261211-threads-design.md).
//
// `thread () { B }` is compiled as `do { val h = $thread(func () { B }) ;
// await(h) ; $thread_ret(h) }`: the function runs on a thread of its own,
// with an interpreter of its own (the value stack, the line, the pending
// error: `A_TLS` in atmos.h). The task awaits the handle `h`, a native,
// and the end of the thread reaches it as an event of the loop: an emit of
// the handle to the subtree of the task that started it, as the end of a
// task (step 2 of 261211-threads-impl.md).
//
// A thread never writes the header of a value of the program: `a_inc`,
// `a_dec` and `a_name` skip every object that it did not make
// (A_THR_FOREIGN in atmos.h).
//
// Each thread is kept in an `AThread` from its start until the program
// has seen its end and released its handle. The thread itself never
// frees it, nor touches a value of the program at its end: it appends
// itself to the queue `DONE` and wakes the loop; the program delivers the
// end (`atm_thr_drain`) and frees what is left.

#include <stdio.h>
#include <time.h>

#include "lib.h"

#ifdef ATM_THREAD

#include <pthread.h>

typedef struct AThread {
    pthread_t id;
    // the function of the block, held by the program until the thread ends
    AVal    fn;
    // the task that started it: the end is emitted to its subtree
    struct ATask* own;
    // the handle, NULL once the program released it
    AObj*   hnd;
    int     lin;
    int     depth;
    // the thread ended (in DONE or delivered), and the program saw it
    int     ended;
    int     delivered;
    // its result: a static value, or an error; `hold`: the program
    // counts the value (a tag), since it was delivered
    AStatus st;
    AVal    ret;
    int     hold;
    AErr    err;
    struct AThread* nxt;
} AThread;

A_TLS AThread* a_thr = NULL;

static pthread_mutex_t MX = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  CV = PTHREAD_COND_INITIALIZER;
// the threads that ended and that the program did not see yet, in order
static AThread* DONE = NULL;
static AThread* LAST = NULL;
// running threads; and threads whose end the program awaits: started,
// with a handle, not delivered yet
static int RUN  = 0;
static int PEND = 0;

static const char* KIND = "thread";

static void* thr_run (void* arg) {
    AThread* t = (AThread*) arg;
    a_thr   = t;
    a_lin   = t->lin;
    a_depth = t->depth;
    if (!a_state_new()) {
        t->st = A_ERROR;
        snprintf(t->err.msg, sizeof(t->err.msg),
            "invalid thread : not enough memory for the stack");
        t->err.thr = t->lin;
    } else {
        // the call has no line: the line of the thread is in the trace
        // of the program already, as the call of $thread_ret
        int base = a_top;
        a_lin = 0;
        AStatus st = a_call(t->fn, base);
        AVal ret = (st==A_OK && a_top>base) ? a_stk[base] : a_nil();
        if (st == A_ESCAPE) {
            st = a_escape_err();
        } else if (st!=A_OK && st!=A_ERROR) {
            a_lin = t->lin;
            st = a_error("invalid thread : unexpected %s",
                (st == A_BREAK) ? "break" : "exit");
        } else if (st==A_OK && A_DYN(ret)) {
            // step 2: only a static value comes back (#4l)
            a_lin = t->lin;
            st = a_error("invalid thread : expected a static result : got %s",
                a_typename(ret));
        }
        t->st = st;
        if (st == A_OK) {
            // a static value: nothing of the thread
            t->ret = ret;
        } else {
            a_err_save(&t->err);
        }
        a_state_free();
    }

    pthread_mutex_lock(&MX);
    t->ended = 1;
    t->nxt = NULL;
    if (LAST == NULL) {
        DONE = t;
    } else {
        LAST->nxt = t;
    }
    LAST = t;
    RUN--;
    pthread_cond_broadcast(&CV);
    pthread_mutex_unlock(&MX);
    atm_env_wake();
    a_thr = NULL;
    return NULL;
}

// Unlinks `t` from DONE. Under MX.
static void done_rem (AThread* t) {
    AThread** p = &DONE;
    AThread*  prv = NULL;
    while (*p!=NULL && *p!=t) {
        prv = *p;
        p = &(*p)->nxt;
    }
    if (*p == t) {
        *p = t->nxt;
        if (LAST == t) {
            LAST = prv;
        }
    }
}

// The program releases what a thread kept of it. Out of MX.
static void thr_free (AThread* t) {
    a_dec(t->fn);
    if (t->hold) {
        a_dec(t->ret);
    }
    free(t);
}

// The handle is released (its block ended, normally or by an abort).
static void thr_fin (void* p) {
    AThread* t = (AThread*) p;
    int dead = 0;
    pthread_mutex_lock(&MX);
    t->hnd = NULL;
    if (!t->delivered) {
        PEND--;
    }
    if (t->ended) {
        if (!t->delivered) {
            done_rem(t);
        }
        dead = 1;
    }
    // else: the thread still runs, and goes to DONE when it ends, where
    // the program frees it
    pthread_mutex_unlock(&MX);
    if (dead) {
        thr_free(t);
    }
}

int atm_thr_pending (void) {
    pthread_mutex_lock(&MX);
    int n = PEND;
    pthread_mutex_unlock(&MX);
    return n > 0;
}

int atm_thr_wait (double us) {
    pthread_mutex_lock(&MX);
    if (DONE == NULL) {
        if (us < 0) {
            pthread_cond_wait(&CV, &MX);
        } else {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            double ns = ts.tv_nsec + us*1e3;
            ts.tv_sec  += (time_t) (ns / 1e9);
            ts.tv_nsec  = (long) (ns - ((double)(time_t)(ns/1e9))*1e9);
            pthread_cond_timedwait(&CV, &MX, &ts);
        }
    }
    int any = (DONE != NULL);
    pthread_mutex_unlock(&MX);
    return any;
}

AStatus atm_thr_drain (void) {
    AStatus st = A_OK;
    while (st == A_OK) {
        pthread_mutex_lock(&MX);
        AThread* t = DONE;
        if (t != NULL) {
            DONE = t->nxt;
            if (DONE == NULL) {
                LAST = NULL;
            }
            if (t->hnd != NULL) {
                t->delivered = 1;
                PEND--;
            }
        }
        pthread_mutex_unlock(&MX);
        if (t == NULL) {
            break;
        }
        if (t->hnd == NULL) {
            // nobody awaits it any more
            thr_free(t);
            continue;
        }
        if (t->st == A_OK) {
            a_inc(t->ret);
            t->hold = 1;
        }
        // the handle lives (its block awaits it): so does its task
        AVal h = a_obj(t->hnd);
        a_inc(h);
        st = a_emit_thread(t->own, h);
        a_dec(h);
    }
    return st;
}

void atm_thr_quit (void) {
    // step 2: every thread runs to its end (no abort yet)
    pthread_mutex_lock(&MX);
    while (RUN > 0) {
        pthread_cond_wait(&CV, &MX);
    }
    pthread_mutex_unlock(&MX);
    while (1) {
        pthread_mutex_lock(&MX);
        AThread* t = DONE;
        if (t != NULL) {
            DONE = t->nxt;
            t->delivered = 1;
            if (t->hnd != NULL) {
                PEND--;
            }
        }
        if (DONE == NULL) {
            LAST = NULL;
        }
        pthread_mutex_unlock(&MX);
        if (t == NULL) {
            break;
        }
        // a handle still alive is released with its block, later
        if (t->hnd == NULL) {
            thr_free(t);
        }
    }
}

int a_thr_is (AVal v) {
    return a_nat_is(v, KIND);
}

int a_thr_ended (AVal v) {
    AThread* t = (AThread*) a_nat_ptr(v);
    return t!=NULL && t->delivered;
}

// $thread(f): starts `f` on a thread of its own, and gives its handle.
static AStatus thr_start (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal f = arg(argc, argv, 0);
    if (f.type != A_FUNC) {
        return a_error("invalid thread : expected function : got %s",
            a_typename(f));
    }
    if (a_cur == NULL) {
        return a_error("invalid thread : expected enclosing task");
    }
    AThread* t = calloc(1, sizeof(AThread));
    t->fn    = f;
    a_inc(f);
    t->own   = a_cur;
    t->lin   = a_lin;
    t->depth = a_depth + 1;
    t->ret   = a_nil();
    AVal h = a_nat(t, thr_fin, KIND);
    t->hnd = h.u.o;

    pthread_mutex_lock(&MX);
    RUN++;
    PEND++;
    pthread_mutex_unlock(&MX);
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    int r = pthread_create(&t->id, &at, thr_run, t);
    pthread_attr_destroy(&at);
    if (r != 0) {
        pthread_mutex_lock(&MX);
        RUN--;
        pthread_mutex_unlock(&MX);
        // the handle releases `t` (not started: as ended, not delivered)
        t->ended = 1;
        t->delivered = 1;
        PEND--;
        a_dec(h);
        return a_error("invalid thread : cannot start a thread");
    }
    a_push(h);
    return A_OK;
}

// $thread_ret(h): the result of the thread, or its error.
static AStatus thr_ret (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal h = arg(argc, argv, 0);
    if (!a_thr_is(h) || a_nat_ptr(h)==NULL) {
        return a_error("invalid thread : expected thread");
    }
    AThread* t = (AThread*) a_nat_ptr(h);
    if (!t->delivered) {
        return a_error("invalid thread : not ended");
    }
    if (t->st != A_OK) {
        return a_err_load(&t->err);
    }
    a_pushc(t->ret);
    return A_OK;
}

AVal atm_g_thread;
AVal atm_g_thread_ret;

void atm_lib_thread_init (void) {
    atm_g_thread = a_func(thr_start, 0);
    a_own(atm_g_thread);
    atm_g_thread_ret = a_func(thr_ret, 0);
    a_own(atm_g_thread_ret);
}

void atm_lib_thread_quit (void) {
    a_clr(&atm_g_thread);
    a_clr(&atm_g_thread_ret);
}

#else

void atm_lib_thread_init (void) {
}

void atm_lib_thread_quit (void) {
}

#endif
