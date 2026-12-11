// Threads (atmos-threads; the design in .claude/plans/261211-threads-design.md).
//
// `thread (a, b) { B }` is compiled as
//     do { val h = $thread(func (a, b) { B }, "a,b", a, b) ;
//          await(h) ; $thread_ret(h) }
// The function runs on a thread of its own, with an interpreter of its
// own (the value stack, the line, the pending error: `A_TLS` in atmos.h).
// The task awaits the handle `h`, a native, and the end of the thread
// reaches it as an event of the loop: an emit of the handle to the
// subtree of the task that started it, as the end of a task.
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
//
// An abort (atmos-threads#5.1, #6.5): the handle is released with its
// block, and the program goes on at once. The thread is asked to stop:
// its flag, which the code in Atmos tests at each step of a loop and at
// each call (`a_thr_chk`), and a deferred `pthread_cancel`, which stops C
// blocked in a call of the system. Either way the thread releases its
// values (`a_state_free`) and goes to DONE as at a normal end; nobody
// waits for it. At the end of the program, the threads still running are
// asked to stop and given a moment (`GRACE_MS`); one that is still
// running after it is stuck in C (#6.4).

#include <stdio.h>
#include <time.h>

#include "lib.h"

#ifdef ATM_THREAD

#include <pthread.h>

// the moment that the end of the program gives to the threads to stop
#define GRACE_MS 200

typedef struct AThread {
    pthread_t id;
    // the function of the block, and its arguments: held by the program
    // until the thread ends
    AVal    fn;
    int     nargs;
    AVal*   args;
    // the task that started it: the end is emitted to its subtree
    struct ATask* own;
    // the handle, NULL once the program released it
    AObj*   hnd;
    int     lin;
    int     depth;
    // asked to stop (the handle was released)
    _Atomic int stop;
    // the thread ended (in DONE or delivered), and the program saw it
    int     ended;
    int     delivered;
    // its result: a static value, or an error; `hold`: the program
    // counts the value (a tag), since it was delivered
    AStatus st;
    AVal    ret;
    int     hold;
    AErr    err;
    // in DONE; among the running threads
    struct AThread* nxt;
    struct AThread* rprv;
    struct AThread* rnxt;
} AThread;

A_TLS AThread*     a_thr      = NULL;
A_TLS _Atomic int* a_thr_stop = NULL;

static pthread_mutex_t MX = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  CV = PTHREAD_COND_INITIALIZER;
// the threads that ended and that the program did not see yet, in order
static AThread* DONE = NULL;
static AThread* LAST = NULL;
// the running threads; and the threads whose end the program awaits:
// started, with a handle, not delivered yet
static AThread* RUNS = NULL;
static int RUN  = 0;
static int PEND = 0;

static const char* KIND = "thread";

// The end of a thread, normal or not: it goes to DONE. Cancel is off.
static void thr_end (AThread* t) {
    pthread_mutex_lock(&MX);
    t->ended = 1;
    t->nxt = NULL;
    if (LAST == NULL) {
        DONE = t;
    } else {
        LAST->nxt = t;
    }
    LAST = t;
    if (t->rprv == NULL) {
        RUNS = t->rnxt;
    } else {
        t->rprv->rnxt = t->rnxt;
    }
    if (t->rnxt != NULL) {
        t->rnxt->rprv = t->rprv;
    }
    RUN--;
    pthread_cond_broadcast(&CV);
    pthread_mutex_unlock(&MX);
    atm_env_wake();
}

// A cancel stopped the thread in a call of the system: what the stack
// holds is released, as by an abort (a value that only a C function held
// at that moment is lost).
static void thr_cleanup (void* arg) {
    AThread* t = (AThread*) arg;
    t->st = A_ABORT;
    a_state_free();
    a_thr = NULL;
    a_thr_stop = NULL;
    thr_end(t);
}

static void* thr_run (void* arg) {
    AThread* t = (AThread*) arg;
    int old;
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old);
    a_thr      = t;
    a_thr_stop = &t->stop;
    a_lin      = t->lin;
    a_depth    = t->depth;
    if (!a_state_new()) {
        t->st = A_ERROR;
        t->err.isval = 0;
        snprintf(t->err.msg, sizeof(t->err.msg),
            "invalid thread : not enough memory for the stack");
        t->err.thr = t->lin;
        a_thr = NULL;
        a_thr_stop = NULL;
        thr_end(t);
        return NULL;
    }

    AStatus st;
    int base = a_top;
    pthread_cleanup_push(thr_cleanup, t);
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, &old);
    // the call has no line: the line of the thread is in the trace of
    // the program already, as the call of $thread_ret
    for (int i=0; i<t->nargs; i++) {
        a_push(t->args[i]);
    }
    a_lin = 0;
    st = a_call(t->fn, base);
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old);
    pthread_cleanup_pop(0);

    AVal ret = (st==A_OK && a_top>base) ? a_stk[base] : a_nil();
    if (st == A_ESCAPE) {
        st = a_escape_err();
    } else if (st == A_ABORT) {
        // it was asked to stop: nobody awaits it
    } else if (st!=A_OK && st!=A_ERROR) {
        a_lin = t->lin;
        st = a_error("invalid thread : unexpected %s",
            (st == A_BREAK) ? "break" : "exit");
    } else if (st==A_OK && A_DYN(ret)) {
        // only a static value comes back for now (#4l)
        a_lin = t->lin;
        st = a_error("invalid thread : expected a static result : got %s",
            a_typename(ret));
    }
    t->st = st;
    if (st == A_OK) {
        // a static value: nothing of the thread
        t->ret = ret;
    } else if (st == A_ERROR) {
        a_err_save(&t->err);
    }
    a_state_free();
    a_thr = NULL;
    a_thr_stop = NULL;
    thr_end(t);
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
    for (int i=0; i<t->nargs; i++) {
        a_dec(t->args[i]);
    }
    free(t->args);
    if (t->hold) {
        a_dec(t->ret);
    }
    free(t);
}

// Asks a running thread to stop. Under MX, so that the thread, which
// goes to DONE under MX, is still alive for the cancel.
static void thr_stop (AThread* t) {
    atomic_store(&t->stop, 1);
    pthread_cancel(t->id);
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
    } else {
        // it goes to DONE when it stops, where the program frees it
        thr_stop(t);
    }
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

// The time `us` microseconds from now, for pthread_cond_timedwait.
static struct timespec after (double us) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    double ns = ts.tv_nsec + us*1e3;
    time_t s = (time_t) (ns / 1e9);
    ts.tv_sec  += s;
    ts.tv_nsec  = (long) (ns - (double)s*1e9);
    return ts;
}

int atm_thr_wait (double us) {
    pthread_mutex_lock(&MX);
    if (DONE == NULL) {
        if (us < 0) {
            pthread_cond_wait(&CV, &MX);
        } else {
            struct timespec ts = after(us);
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

int atm_thr_quit (void) {
    pthread_mutex_lock(&MX);
    for (AThread* t=RUNS; t!=NULL; t=t->rnxt) {
        thr_stop(t);
    }
    struct timespec ts = after(GRACE_MS * 1000.0);
    while (RUN > 0) {
        if (pthread_cond_timedwait(&CV, &MX, &ts) != 0) {
            break;
        }
    }
    int stuck = (RUN > 0);
    pthread_mutex_unlock(&MX);
    if (stuck) {
        return 1;
    }
    while (1) {
        pthread_mutex_lock(&MX);
        AThread* t = DONE;
        if (t != NULL) {
            DONE = t->nxt;
            if (t->hnd != NULL) {
                PEND--;
            }
            t->delivered = 1;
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
    return 0;
}

int a_thr_is (AVal v) {
    return a_nat_is(v, KIND);
}

int a_thr_ended (AVal v) {
    AThread* t = (AThread*) a_nat_ptr(v);
    return t!=NULL && t->delivered;
}

// The name `i` of the list "a,b,c", for a message.
static const char* list_name (AVal names, int i, char* buf, size_t n) {
    const char* s = (names.type == A_STR) ? A_STR_OF(names)->s : "";
    for (; i>0 && *s!='\0'; s++) {
        if (*s == ',') {
            i--;
        }
    }
    size_t k = 0;
    while (s[k]!='\0' && s[k]!=',' && k+1<n) {
        buf[k] = s[k];
        k++;
    }
    buf[k] = '\0';
    return buf;
}

// $thread(f, "a,b", a, b): starts `f` with the arguments on a thread of
// its own, and gives its handle.
static AStatus thr_start (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal f = arg(argc, argv, 0);
    AVal names = arg(argc, argv, 1);
    if (f.type != A_FUNC) {
        return a_error("invalid thread : expected function : got %s",
            a_typename(f));
    }
    if (a_cur == NULL) {
        return a_error("invalid thread : expected enclosing task");
    }
    int nargs = (argc > 2) ? argc-2 : 0;
    // a name with no sign holds a static value (#4m.2)
    for (int i=0; i<nargs; i++) {
        AVal v = argv[2+i];
        if (A_DYN(v)) {
            char buf[64];
            return a_error("invalid thread : '%s' : expected a static value : got %s",
                list_name(names, i, buf, sizeof(buf)), a_typename(v));
        }
    }
    AThread* t = calloc(1, sizeof(AThread));
    t->fn    = f;
    a_inc(f);
    t->nargs = nargs;
    t->args  = calloc((nargs > 0) ? nargs : 1, sizeof(AVal));
    for (int i=0; i<nargs; i++) {
        t->args[i] = argv[2+i];
        a_inc(t->args[i]);
    }
    t->own   = a_cur;
    t->lin   = a_lin;
    t->depth = a_depth + 1;
    t->ret   = a_nil();
    atomic_init(&t->stop, 0);
    AVal h = a_nat(t, thr_fin, KIND);
    t->hnd = h.u.o;

    pthread_mutex_lock(&MX);
    RUN++;
    PEND++;
    t->rprv = NULL;
    t->rnxt = RUNS;
    if (RUNS != NULL) {
        RUNS->rprv = t;
    }
    RUNS = t;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    int r = pthread_create(&t->id, &at, thr_run, t);
    pthread_attr_destroy(&at);
    if (r != 0) {
        RUN--;
        PEND--;
        RUNS = t->rnxt;
        if (RUNS != NULL) {
            RUNS->rprv = NULL;
        }
        // the handle releases `t`: as ended and delivered
        t->ended = 1;
        t->delivered = 1;
    }
    pthread_mutex_unlock(&MX);
    if (r != 0) {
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
