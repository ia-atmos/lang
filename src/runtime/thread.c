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
#include <signal.h>

// the moment that the end of the program gives to the threads to stop
#define GRACE_MS 200

// atm=[thread=[kill=<ms>]] (#6.6.1, #7): a thread that an abort did not
// stop after that time is cut where it is, by an asynchronous cancel
// (never inside a `lock` or a section of the runtime, where cancel is
// off). The program that asks for it defines it (coder.c). Unsafe for C
// that allocates: it may leave the allocator or the output locked.
int atm_thr_kill_ms __attribute__((weak)) = 0;
#define KILL_SIG (SIGRTMIN + 1)

typedef struct AThread {
    pthread_t id;
    // the function of the block, and its arguments: held by the program
    // until the thread ends
    AVal    fn;
    int     nargs;
    AVal*   args;
    // the values of the program that the copies of `*x` refer to: a
    // thread does not count them, the program releases them at the end
    int     nkeep;
    AVal*   keep;
    // the sign of the result: ' ', '&' or '*'
    char    res;
    // the task that started it: the end is emitted to its subtree
    struct ATask* own;
    // the handle, NULL once the program released it
    AObj*   hnd;
    int     lin;
    int     depth;
    // asked to stop (the handle was released); when, for the kill; cut
    // by the kill
    _Atomic int stop;
    double  stop_at;
    int     killed;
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
A_TLS int          a_thr_defer = 0;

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

///////////////////////////////////////////////////////////////////////////////
// VALUES ACROSS THE BORDER (#4)
///////////////////////////////////////////////////////////////////////////////

// The values that an object holds with a reference: those of a table
// (a key of a removed entry, if it holds it), the captures of a function,
// the value of a box, the base of a slice, what a native holds.
typedef void (*Each) (AVal* x, void* ctx);

static void each (AObj* o, Each f, void* ctx) {
    switch (o->type) {
        case A_TAB: {
            ATab* t = (ATab*) o;
            for (uint32_t i=0; i<t->an; i++) {
                f(&t->arr[i], ctx);
            }
            for (uint32_t i=0; i<t->en; i++) {
                if (t->ents[i].v.type != A_NIL) {
                    f(&t->ents[i].k, ctx);
                    f(&t->ents[i].v, ctx);
                } else if (t->ents[i].k.type < A_TAB) {
                    f(&t->ents[i].k, ctx);
                }
            }
            break;
        }
        case A_FUNC:
        case A_TASK: {
            AFunc* fn = (AFunc*) o;
            for (int i=0; i<fn->ncap; i++) {
                f(&fn->caps[i], ctx);
            }
            break;
        }
        case A_SLICE:
            f(&((AFunc*)o)->caps[0], ctx);
            break;
        case A_BOX:
            f(&((ABox*)o)->v, ctx);
            break;
        case A_NAT: {
            ANat* n = (ANat*) o;
            for (int i=0; i<n->nholds; i++) {
                f(&n->holds[i], ctx);
            }
            break;
        }
        default:
            break;
    }
}

// A growing list of objects.
typedef struct Objs {
    AObj** v;
    int    n;
    int    cap;
} Objs;

static void objs_add (Objs* l, AObj* o) {
    if (l->n == l->cap) {
        l->cap = (l->cap == 0) ? 16 : l->cap*2;
        l->v = realloc(l->v, l->cap * sizeof(AObj*));
    }
    l->v[l->n++] = o;
}

#define A_THR_SEEN 0xFFFFFFFEu

static void seen_add (AVal* x, void* ctx) {
    if (x->type>=A_TAG && x->u.o->clin==A_THR_MARK) {
        x->u.o->clin = A_THR_SEEN;
        objs_add((Objs*) ctx, x->u.o);
    }
}

static void foreign_inc (AVal* x, void* ctx) {
    (void) ctx;
    if (x->type>=A_TAG && x->u.o->clin!=A_THR_SEEN) {
        a_inc(*x);
    }
}

// In the program: the objects of a thread that `v` reaches become the
// program's (their mark goes, their counts are right), and each value
// of the program that they hold gets the reference that the thread did
// not count. Its first pass marks them, so that the second one tells
// them from the values of the program.
static void adopt (AVal v) {
    if (v.type<A_TAG || v.u.o->clin!=A_THR_MARK) {
        return;
    }
    Objs l = { NULL, 0, 0 };
    seen_add(&v, &l);
    for (int i=0; i<l.n; i++) {
        each(l.v[i], seen_add, &l);
    }
    for (int i=0; i<l.n; i++) {
        each(l.v[i], foreign_inc, NULL);
    }
    for (int i=0; i<l.n; i++) {
        l.v[i]->clin = 0;
    }
    free(l.v);
}

// A frozen value, which goes by `&`: also a frozen function (#4c.1).
static int is_frozen (AVal v) {
    return !A_DYN(v) || a_is_frozen(v) ||
           (v.type==A_FUNC && A_FUNC_OF(v)->closed);
}

// The text of a type for the messages.
static const char* what (AVal v) {
    if (v.type == A_FUNC) {
        return "open function";
    }
    if (v.type==A_TAB || v.type==A_STR) {
        return a_is_frozen(v) ? "frozen table" : "mutable table";
    }
    return a_typename(v);
}

// A value inside a copy: static or frozen, as it is; a mutable string,
// copied; anything else is an error.
static AStatus copy_in (AVal x, AVal* out, Objs* fresh) {
    if (is_frozen(x)) {
        *out = x;
        a_inc(x);
        return A_OK;
    }
    if (x.type == A_STR) {
        *out = a_bytes(A_STR_OF(x)->s, A_STR_OF(x)->len);
        objs_add(fresh, out->u.o);
        return A_OK;
    }
    return a_error("unexpected %s inside", (x.type == A_TAB) ?
        "mutable table" : what(x));
}

// `*x` (#4i.1, #4k.1): a mutable copy of a table, flat (its frozen
// values by reference, its mutable strings copied, a mutable table
// inside an error), or of a string. `fresh` gets the new objects. In a
// thread, the new objects are its own.
static AStatus copy_flat (AVal v, AVal* out, Objs* fresh) {
    if (!A_DYN(v)) {
        *out = v;
        return A_OK;
    }
    if (v.type == A_STR) {
        *out = a_bytes(A_STR_OF(v)->s, A_STR_OF(v)->len);
        objs_add(fresh, out->u.o);
        return A_OK;
    }
    if (v.type != A_TAB) {
        return a_error("expected a table or a string : got %s", what(v));
    }
    AVal t = a_tab();
    t.u.o->tag = v.u.o->tag;
    objs_add(fresh, t.u.o);
    uint32_t pos = 0;
    AVal k, x;
    while (a_tab_next(A_TAB_OF(v), &pos, &k, &x)) {
        AVal k2, x2;
        AStatus st = copy_in(k, &k2, fresh);
        if (st != A_OK) {
            a_dec(t);
            return st;
        }
        st = copy_in(x, &x2, fresh);
        if (st != A_OK) {
            a_dec(k2);
            a_dec(t);
            return st;
        }
        a_tab_set(A_TAB_OF(t), k2, x2);
        a_dec(k2);
        a_dec(x2);
    }
    *out = t;
    return A_OK;
}

static void keep_add (AVal* x, void* ctx) {
    AThread* t = (AThread*) ctx;
    if (x->type>=A_TAG && x->u.o->clin!=A_THR_MARK) {
        t->keep = realloc(t->keep, (t->nkeep+1) * sizeof(AVal));
        t->keep[t->nkeep++] = *x;
        a_inc(*x);
    }
}

// In the program: a copy for `*x` becomes the thread's, and the values
// of the program that it holds are kept by `t` (the thread does not
// count them).
static void hand (AThread* t, AVal c, Objs* fresh) {
    (void) c;
    for (int i=0; i<fresh->n; i++) {
        fresh->v[i]->clin = A_THR_MARK;
    }
    for (int i=0; i<fresh->n; i++) {
        each(fresh->v[i], keep_add, t);
    }
}

// In a thread: what the result `*e` may hold, deep (#4n.1): its own
// values, and frozen ones; no open function, task or native.
static void res_chk (AVal* x, void* ctx) {
    AStatus* st = (AStatus*) ctx;
    if (*st!=A_OK || x->type<A_TAG) {
        return;
    }
    if (x->u.o->clin != A_THR_MARK) {
        if (!is_frozen(*x)) {
            *st = a_error("invalid thread : result : unexpected %s", what(*x));
        }
        return;
    }
    if ((x->type==A_FUNC && !A_FUNC_OF(*x)->closed) || x->type==A_NAT ||
        x->type==A_SLICE || x->type==A_BOX)
    {
        *st = a_error("invalid thread : result : unexpected %s", what(*x));
    }
}

static AStatus res_deep (AVal v) {
    AStatus st = A_OK;
    res_chk(&v, &st);
    if (st!=A_OK || v.type<A_TAG || v.u.o->clin!=A_THR_MARK) {
        return st;
    }
    Objs l = { NULL, 0, 0 };
    seen_add(&v, &l);
    for (int i=0; i<l.n && st==A_OK; i++) {
        each(l.v[i], res_chk, &st);
        each(l.v[i], seen_add, &l);
    }
    for (int i=0; i<l.n; i++) {
        l.v[i]->clin = A_THR_MARK;
    }
    free(l.v);
    return st;
}

// In a thread: the result, by its sign (#4l, #4n.1, #4p.1). `ret` is
// owned.
static AStatus res_of (AThread* t, AVal* ret) {
    AVal v = *ret;
    switch (t->res) {
        case '&':
            if (!is_frozen(v)) {
                return a_error("invalid thread : result : expected a frozen value : got %s",
                    what(v));
            }
            return A_OK;
        case '*':
            if (!A_DYN(v)) {
                return A_OK;
            }
            if (v.u.o->clin != A_THR_MARK) {
                // a frozen value of the program: a mutable copy of it, the
                // thread's own
                Objs fresh = { NULL, 0, 0 };
                AVal c;
                AStatus st = copy_flat(v, &c, &fresh);
                free(fresh.v);
                if (st != A_OK) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), "%s", a_error_msg());
                    return a_error("invalid thread : result : %s", msg);
                }
                *ret = c;
                return A_OK;
            }
            return res_deep(v);
        default:
            if (A_DYN(v)) {
                return a_error("invalid thread : expected a static result "
                    "(or '&' or '*' on the last expression) : got %s", what(v));
            }
            return A_OK;
    }
}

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
// at that moment is lost). After a kill, the runtime may have been cut in
// the middle of an operation: nothing is released.
static void thr_cleanup (void* arg) {
    AThread* t = (AThread*) arg;
    t->st = A_ABORT;
    if (!t->killed) {
        a_state_free();
    }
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
        if (t->args[i].type>=A_TAG && t->args[i].u.o->clin==A_THR_MARK) {
            // a copy of `*x`: its reference passes to the thread
            t->args[i] = a_nil();
        }
    }
    a_lin = 0;
    st = a_call(t->fn, base);
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old);
    pthread_cleanup_pop(0);

    // the result leaves the stack with its reference (if it is the
    // thread's)
    AVal ret = a_nil();
    if (st==A_OK && a_top>base) {
        ret = a_stk[base];
        a_stk[base] = a_nil();
    }
    if (st == A_ESCAPE) {
        st = a_escape_err();
    } else if (st == A_ABORT) {
        // it was asked to stop: nobody awaits it
    } else if (st!=A_OK && st!=A_ERROR) {
        a_lin = t->lin;
        st = a_error("invalid thread : unexpected %s",
            (st == A_BREAK) ? "break" : "exit");
    } else if (st == A_OK) {
        a_lin = t->lin;
        AVal r = ret;
        st = res_of(t, &r);
        if (r.u.o != ret.u.o) {
            a_dec(ret);
            ret = r;
        }
    }
    t->st = st;
    if (st == A_OK) {
        // static, of the program (frozen), or the thread's: the program
        // adopts it
        t->ret = ret;
    } else {
        a_dec(ret);
        if (st == A_ERROR) {
            a_err_save(&t->err);
        }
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
        // a copy that no thread took (it did not start)
        adopt(t->args[i]);
        a_dec(t->args[i]);
    }
    free(t->args);
    for (int i=0; i<t->nkeep; i++) {
        a_dec(t->keep[i]);
    }
    free(t->keep);
    if (t->hold) {
        a_dec(t->ret);
    } else if (t->st==A_OK && t->ret.type>=A_TAG && t->ret.u.o->clin==A_THR_MARK) {
        // a result that nobody took: the thread's reference goes
        adopt(t->ret);
        a_dec(t->ret);
    }
    free(t);
}

static double now_ms (void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec*1e3 + ts.tv_nsec/1e6;
}

// The kill (stage 2): the signal makes the cancel asynchronous, in the
// thread itself, which a pending cancel then ends at once (or when
// cancel is on again).
static void on_kill (int sig) {
    (void) sig;
    int old;
    pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, &old);
}

static pthread_cond_t WCV = PTHREAD_COND_INITIALIZER;
static int WATCH = 0;

// The watchdog: cuts each thread asked to stop `atm_thr_kill_ms` ago and
// still running.
static void* watchdog (void* arg) {
    (void) arg;
    pthread_mutex_lock(&MX);
    while (1) {
        double nxt = -1;
        double now = now_ms();
        for (AThread* t=RUNS; t!=NULL; t=t->rnxt) {
            if (!atomic_load(&t->stop) || t->killed) {
                continue;
            }
            double at = t->stop_at + atm_thr_kill_ms;
            if (at <= now) {
                t->killed = 1;
                pthread_kill(t->id, KILL_SIG);
            } else if (nxt<0 || at<nxt) {
                nxt = at;
            }
        }
        if (nxt < 0) {
            pthread_cond_wait(&WCV, &MX);
        } else {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            double ns = ts.tv_nsec + (nxt-now)*1e6;
            time_t sec = (time_t) (ns / 1e9);
            ts.tv_sec  += sec;
            ts.tv_nsec  = (long) (ns - (double)sec*1e9);
            pthread_cond_timedwait(&WCV, &MX, &ts);
        }
    }
    return NULL;
}

// Asks a running thread to stop. Under MX, so that the thread, which
// goes to DONE under MX, is still alive for the cancel.
static void thr_stop (AThread* t) {
    if (atomic_load(&t->stop)) {
        return;
    }
    atomic_store(&t->stop, 1);
    pthread_cancel(t->id);
    if (atm_thr_kill_ms > 0) {
        t->stop_at = now_ms();
        if (!WATCH) {
            struct sigaction sa;
            memset(&sa, 0, sizeof(sa));
            sa.sa_handler = on_kill;
            sigemptyset(&sa.sa_mask);
            sigaction(KILL_SIG, &sa, NULL);
            pthread_t w;
            pthread_attr_t at;
            pthread_attr_init(&at);
            pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
            WATCH = (pthread_create(&w, &at, watchdog, NULL) == 0);
            pthread_attr_destroy(&at);
        }
        pthread_cond_signal(&WCV);
    }
}

///////////////////////////////////////////////////////////////////////////////
// C API (atmos.h)
///////////////////////////////////////////////////////////////////////////////

static A_TLS int PROTECT = 0;
static A_TLS int PROTECT_OLD = 0;

int atm_thread_stopped (void) {
    return a_thr_stop!=NULL && atomic_load(a_thr_stop);
}

void atm_thread_protect (void) {
    if (a_thr!=NULL && PROTECT++==0) {
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &PROTECT_OLD);
    }
}

void atm_thread_unprotect (void) {
    if (a_thr!=NULL && PROTECT>0 && --PROTECT==0) {
        int old;
        pthread_setcancelstate(PROTECT_OLD, &old);
    }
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
            if (t->ret.type>=A_TAG && t->ret.u.o->clin==A_THR_MARK) {
                // the thread's: adopted with the reference that it had
                adopt(t->ret);
            } else {
                a_inc(t->ret);
            }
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
    AVal res = arg(argc, argv, 2);
    int nargs = (argc > 3) ? argc-3 : 0;
    // a name with no sign holds a static value (#4m.2); `&x` a frozen
    // one (#4j.1); `*x` is copied (#4i.1, #4k.1)
    for (int i=0; i<nargs; i++) {
        AVal v = argv[3+i];
        char buf[64];
        const char* x = list_name(names, i, buf, sizeof(buf));
        if (x[0] == '&') {
            if (!is_frozen(v)) {
                return a_error("invalid thread : '%s' : expected a frozen value : got %s",
                    x+1, what(v));
            }
            // a value pinned to a block is emptied at its end, also while
            // a thread that an abort left still reads it (#11, open)
            if (A_DYN(v) && v.u.o->pinned!=0 && v.u.o->pinned!=A_KONST &&
                v.u.o->depth>0)
            {
                return a_error("invalid thread : '%s' : a pinned value goes "
                    "by '&' only later (atmos-threads#11) : use '*'", x+1);
            }
        } else if (x[0] == '*') {
            if (v.type==A_FUNC || v.type==A_SLICE) {
                return a_error("invalid thread : '%s' : a function goes by '&'", x+1);
            }
            if (A_DYN(v) && v.type!=A_TAB && v.type!=A_STR) {
                return a_error("invalid thread : '%s' : unexpected %s", x+1, what(v));
            }
        } else if (A_DYN(v)) {
            return a_error("invalid thread : '%s' : expected a static value : got %s",
                x, what(v));
        }
    }
    AThread* t = calloc(1, sizeof(AThread));
    t->fn    = f;
    a_inc(f);
    t->res   = (res.type==A_STR && A_STR_OF(res)->len>0) ? A_STR_OF(res)->s[0] : ' ';
    t->nargs = nargs;
    t->args  = calloc((nargs > 0) ? nargs : 1, sizeof(AVal));
    for (int i=0; i<nargs; i++) {
        AVal v = argv[3+i];
        char buf[64];
        const char* x = list_name(names, i, buf, sizeof(buf));
        if (x[0]=='*' && A_DYN(v)) {
            // the copy is made here, by the program, and handed over
            Objs fresh = { NULL, 0, 0 };
            AVal c;
            AStatus st = copy_flat(v, &c, &fresh);
            if (st != A_OK) {
                free(fresh.v);
                for (int j=0; j<i; j++) {
                    a_dec(t->args[j]);
                }
                for (int j=0; j<t->nkeep; j++) {
                    a_dec(t->keep[j]);
                }
                free(t->keep);
                free(t->args);
                a_dec(f);
                free(t);
                char msg[256];
                snprintf(msg, sizeof(msg), "%s", a_error_msg());
                return a_error("invalid thread : '%s' : %s", x+1, msg);
            }
            hand(t, c, &fresh);
            free(fresh.v);
            t->args[i] = c;
        } else {
            t->args[i] = v;
            a_inc(v);
        }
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
