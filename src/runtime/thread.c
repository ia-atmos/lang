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
    // the seed of math.random in the thread, drawn by the program
    uint32_t rng;
    AVal*   keep;
    // the sign of the result: ' ', '&' or '*'
    char    res;
    // the box whose lock it is in
    struct AShr* lockd;
    // the shared boxes that it holds by `&x` (#3f.1)
    int     nboxes;
    struct AShr** boxes;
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

// A shared box: a value reached only under its mutex, in `lock`. Its
// objects hold its mark (A_SHR_BOX | id) and nothing else of them is
// referred to from outside it (#3c A). The program counts them inside a
// lock, as a thread does (`a_thr_box`).
typedef struct AShr {
    pthread_mutex_t mx;
    // the one condition of the monitor: `emit s` in a lock wakes who
    // waits in `await lock s` (the author, 2026-12-19)
    pthread_cond_t  cv;
    uint64_t        ver;
    uint32_t mark;
    AVal     v;
    // threads that hold it (`&x`), counted by the program
    int      holds;
    // its handle was released, or `unmonitor` took its value
    int      closed;
    // unused since `unmonitor` waits for no thread (kept at 0)
    int      waiting;
    // in NOTES, to be emitted by the loop
    int      noted;
    AObj*    hnd;
    struct AShr* nnxt;
} AShr;

static void shr_note (AShr* s);
static struct timespec after (double us);
static void shr_free (AShr* s);

A_TLS AThread*     a_thr      = NULL;
// out of a lock, a mark that no object of the box has (A_THR_MARK)
A_TLS uint32_t     a_thr_box  = A_THR_MARK;
AObj*              a_shr_emitting = NULL;
A_TLS int          a_shr_held = 0;
A_TLS uint32_t     a_shr_leak = 0;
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
        case A_TABLE: {
            ATab* t = (ATab*) o;
            for (uint32_t i=0; i<t->an; i++) {
                f(&t->arr[i], ctx);
            }
            for (uint32_t i=0; i<t->en; i++) {
                if (t->ents[i].v.type != A_NIL) {
                    f(&t->ents[i].k, ctx);
                    f(&t->ents[i].v, ctx);
                } else if (t->ents[i].k.type < A_TABLE &&
                           t->ents[i].k.type != A_NATIVE_RESOURCE) {
                    f(&t->ents[i].k, ctx);
                }
            }
            break;
        }
        case A_FUNCTION:
        case A_TASK: {
            AFunc* fn = (AFunc*) o;
            for (int i=0; i<fn->ncap; i++) {
                f(&fn->caps[i], ctx);
            }
            break;
        }
        case A_SLICE_BYTES: case A_SLICE_TABLE:
            f(&((AFunc*)o)->caps[0], ctx);
            break;
        case A_BOX:
            f(&((ABox*)o)->v, ctx);
            break;
        case A_NATIVE_RESOURCE: {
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
    if (x->type>=A_COUNTED && A_CLIN(x->u.o)==A_THR_MARK) {
        x->u.o->clin = A_THR_SEEN;
        objs_add((Objs*) ctx, x->u.o);
    }
}

static void foreign_inc (AVal* x, void* ctx) {
    (void) ctx;
    if (x->type>=A_COUNTED && A_CLIN(x->u.o)!=A_THR_SEEN) {
        a_inc(*x);
    }
}

// In the program: the objects of a thread that `v` reaches become the
// program's (their mark goes, their counts are right), and each value
// of the program that they hold gets the reference that the thread did
// not count. Its first pass marks them, so that the second one tells
// them from the values of the program.
static void adopt (AVal v) {
    if (v.type<A_NATIVE_RESOURCE || A_CLIN(v.u.o)!=A_THR_MARK) {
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
           (v.type==A_FUNCTION && A_FUNCTION_OF(v)->closed);
}

// The text of a type for the messages.
static const char* what (AVal v) {
    if (v.type == A_FUNCTION) {
        return "open function";
    }
    if (v.type == A_BYTES) {
        return a_is_frozen(v) ? "frozen string" : "mutable string";
    }
    if (v.type == A_TABLE) {
        return a_is_frozen(v) ? "frozen table" : "mutable table";
    }
    return a_typename(v);
}

static void objs_add_cb (AObj* o, void* ctx) {
    objs_add((Objs*) ctx, o);
}

// The exclusive tree of a move or a share (data#2): the walk of tab.c;
// `frozen` lets a frozen value inside go by reference (to a thread), or
// not (a box holds nothing of outside it). `l` gets the mutable parts.
static AStatus tree_chk (AVal v, Objs* l, int frozen, const char* who, int depth) {
    (void) depth;
    if (!A_DYN(v)) {
        return A_OK;
    }
    return a_tree_chk(who, v, 1, frozen ? A_TREE_LEND : A_TREE_OWN,
        objs_add_cb, l);
}

static void keep_take (AVal* x, void* ctx) {
    AThread* t = (AThread*) ctx;
    if (x->type>=A_COUNTED && A_CLIN(x->u.o)!=A_THR_MARK) {
        // the reference that the moved object held, counted by the
        // program, is now kept by `t`: the thread does not count it
        t->keep = realloc(t->keep, (t->nkeep+1) * sizeof(AVal));
        t->keep[t->nkeep++] = *x;
    }
}

// In the program: the objects of a value moved to a thread (`move x` in
// its list) become the thread's, and the frozen values of the program
// that they hold are kept by `t`, with the references that they held.
static void hand (AThread* t, Objs* l) {
    for (int i=0; i<l->n; i++) {
        l->v[i]->clin   = A_THR_MARK;
        l->v[i]->ceil   = 0;
        l->v[i]->depth  = 0;
    }
    for (int i=0; i<l->n; i++) {
        each(l->v[i], keep_take, t);
    }
}

// In a thread: what the result `*e` may hold, deep (#4n.1): its own
// values, and frozen ones; no open function, task or native.
static void res_chk (AVal* x, void* ctx) {
    AStatus* st = (AStatus*) ctx;
    if (*st!=A_OK || x->type<A_NATIVE_RESOURCE) {
        return;
    }
    if (A_CLIN(x->u.o) != A_THR_MARK) {
        if (!is_frozen(*x)) {
            *st = a_error("invalid thread : result : unexpected %s", what(*x));
        }
        return;
    }
    if ((x->type==A_FUNCTION && !A_FUNCTION_OF(*x)->closed) || x->type==A_NATIVE_RESOURCE ||
        x->type >> 3 == A_SLICE >> 3 || x->type==A_BOX)
    {
        *st = a_error("invalid thread : result : unexpected %s", what(*x));
    }
}

static AStatus res_deep (AVal v) {
    AStatus st = A_OK;
    res_chk(&v, &st);
    if (st!=A_OK || v.type<A_NATIVE_RESOURCE || A_CLIN(v.u.o)!=A_THR_MARK) {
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
            // `move e`: a value of the thread, which becomes the program's
            if (!A_DYN(v)) {
                return A_OK;
            }
            if (A_CLIN(v.u.o) != A_THR_MARK) {
                return a_error("invalid thread : result : 'move' expects a "
                    "value of the thread : got %s (a frozen value goes by '&')",
                    what(v));
            }
            return res_deep(v);
        default:
            if (A_DYN(v)) {
                return a_error("invalid thread : expected a static result "
                    "(or '&e' or 'move e' as the last expression) : got %s", what(v));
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
    atm_rng_set(t->rng);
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
        if (t->args[i].type>=A_COUNTED && A_CLIN(t->args[i].u.o)==A_THR_MARK) {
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
    if (st==A_OK && a_top>base+1) {
        // a thread gives one value (the author, 2026-12-14): several go
        // in a table made by the thread
        int n = a_top - base;
        a_settop(base);
        a_lin = t->lin;
        st = a_error("invalid thread : expected one result : got %d "
            "(several go as 'move [a, b]')", n);
    }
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

// The thread ended: the program takes back what it lent by the list, so
// that a frozen value is written again right after its threads
// (`data.unfreeze`, data#15). Out of MX.
static void args_free (AThread* t) {
    for (int i=0; i<t->nargs; i++) {
        // (a moved value that no thread took: it did not start)
        adopt(t->args[i]);
        a_dec(t->args[i]);
        t->args[i] = a_nil();
    }
    // and the frozen values that a moved tree held (keep_take)
    for (int i=0; i<t->nkeep; i++) {
        a_dec(t->keep[i]);
    }
    t->nkeep = 0;
}

// The program releases what a thread kept of it. Out of MX.
static void thr_free (AThread* t) {
    a_dec(t->fn);
    args_free(t);
    free(t->args);
    free(t->keep);
    for (int i=0; i<t->nboxes; i++) {
        AShr* sh = t->boxes[i];
        pthread_mutex_lock(&MX);
        int left = --sh->holds;
        int dead = (left==0 && sh->closed && sh->hnd==NULL);
        if (left==0 && sh->waiting) {
            sh->waiting = 0;
            shr_note(sh);
        }
        pthread_mutex_unlock(&MX);
        if (dead) {
            shr_free(sh);
        }
    }
    free(t->boxes);
    if (t->hold) {
        a_dec(t->ret);
    } else if (t->st==A_OK && t->ret.type>=A_COUNTED && A_CLIN(t->ret.u.o)==A_THR_MARK) {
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

///////////////////////////////////////////////////////////////////////////////
// SHARED VALUES (#3)
///////////////////////////////////////////////////////////////////////////////


static const char* KIND_SHR = "monitor";
static uint32_t SHR_IDS = 0;
// the boxes whose handle the loop emits: the last thread that held one
// ended while the program waited for it (`unshare`)
static AShr* NOTES = NULL;
// the box that the program holds (a lock has no other lock inside)
static AShr* PROG_BOX = NULL;
// in a thread, the cancel state before a lock
static A_TLS int LOCK_OLD = 0;

int a_shr_is (AVal v) {
    return a_nat_is(v, KIND_SHR);
}

static AShr* shr_of (AVal h) {
    return a_shr_is(h) ? (AShr*) a_nat_ptr(h) : NULL;
}

// The box that the running code holds, or NULL.
static AShr* shr_cur (void) {
    return (a_thr != NULL) ? a_thr->lockd : PROG_BOX;
}

// The objects of a box hold its mark, and are owned by the runtime for
// the pin (pinned at depth 0, as the values of the libraries): the pin
// names no one of them, and so keeps the mark (`clin`).
static void marks (Objs* fresh, uint32_t mark) {
    for (int i=0; i<fresh->n; i++) {
        fresh->v[i]->clin   = mark;
        fresh->v[i]->ceil   = 0;
        fresh->v[i]->pinned = 2;
        fresh->v[i]->depth  = 0;
    }
}

// The objects of the box `mark` that `v` reaches.
static void shr_objs (AVal v, uint32_t mark, Objs* l) {
    if (!A_DYN(v) || A_CLIN(v.u.o)!=mark) {
        return;
    }
    for (int i=0; i<l->n; i++) {
        if (l->v[i] == v.u.o) {
            return;
        }
    }
    objs_add(l, v.u.o);
    if (v.type == A_TABLE) {
        ATab* t = A_TABLE_OF(v);
        for (uint32_t j=0; j<t->an; j++) {
            shr_objs(t->arr[j], mark, l);
        }
        for (uint32_t j=0; j<t->en; j++) {
            if (t->ents[j].v.type != A_NIL) {
                shr_objs(t->ents[j].k, mark, l);
                shr_objs(t->ents[j].v, mark, l);
            }
        }
    }
}

static void shr_free (AShr* s) {
    AVal v = s->v;
    s->v = a_nil();
    // a cycle inside the box: nobody else breaks it (the pin does not
    // own these objects), so its tables are emptied here
    if (A_DYN(v)) {
        Objs l = { NULL, 0, 0 };
        shr_objs(v, s->mark, &l);
        for (int i=0; i<l.n; i++) {
            l.v[i]->rc++;
        }
        for (int i=0; i<l.n; i++) {
            if (l.v[i]->type == A_TABLE) {
                a_tab_clear((ATab*) l.v[i]);
            }
        }
        for (int i=0; i<l.n; i++) {
            a_dec(a_obj(l.v[i]));
        }
        free(l.v);
    }
    a_dec(v);
    pthread_mutex_destroy(&s->mx);
    pthread_cond_destroy(&s->cv);
    free(s);
}

// The handle is released: the box closes, and goes once no thread holds
// it (#3f.1).
static void shr_fin (void* p) {
    AShr* s = (AShr*) p;
    pthread_mutex_lock(&MX);
    s->hnd = NULL;
    s->closed = 1;
    if (s->noted) {
        AShr** q = &NOTES;
        while (*q != s) {
            q = &(*q)->nnxt;
        }
        *q = s->nnxt;
        s->noted = 0;
    }
    int dead = (s->holds == 0);
    pthread_mutex_unlock(&MX);
    if (dead) {
        shr_free(s);
    }
}

// The loop emits the handle of a box. Under MX.
static void shr_note (AShr* s) {
    if (!s->noted && s->hnd!=NULL) {
        s->noted = 1;
        s->nnxt = NOTES;
        NOTES = s;
    }
}

AStatus a_share (AVal* dst, AVal v) {
    // a box is of the program: a thread makes none (nor takes one apart)
    if (a_thr != NULL) {
        return a_error("invalid monitor : unexpected thread");
    }
    if (a_shr_held) {
        return a_error("invalid monitor : unexpected lock");
    }
    // share e: the tree of `v` moves into a new box, with no copy; a
    // frozen value inside it is an error (a box holds nothing of outside
    // it, #3c A)
    Objs l = { NULL, 0, 0 };
    AStatus st = tree_chk(v, &l, 0, "monitor", 0);
    if (st != A_OK) {
        free(l.v);
        return st;
    }
    AShr* s = calloc(1, sizeof(AShr));
    s->v = a_nil();             // memory set to zero is no value
    pthread_mutex_init(&s->mx, NULL);
    pthread_cond_init(&s->cv, NULL);
    pthread_mutex_lock(&MX);
    s->mark = A_SHR_BOX | (++SHR_IDS & 0xFFFFFF);
    pthread_mutex_unlock(&MX);
    marks(&l, s->mark);
    free(l.v);
    s->v = v;
    a_inc(v);
    AVal h = a_nat(s, shr_fin, KIND_SHR);
    s->hnd = h.u.o;
    a_set(dst, h);
    return A_OK;
}

// move x, move t.k (the author, 2026-12-14, data#2): the value leaves its
// place, which is left with nil; the border that receives it checks its
// tree.
// `move x`, `move t[k]`: the tree is checked in its place, which holds
// its one reference, and only then is the place left with nil (the
// author, 2026-12-14: an error keeps the value where it was).
static AStatus move_chk (AVal v, int frozen, int extra) {
    if (frozen==2 || !A_DYN(v) || a_shr_is(v) || (frozen && is_frozen(v))) {
        return A_OK;        // the border says what it accepts
    }
    Objs l = { NULL, 0, 0 };
    v.u.o->rc -= extra;
    AStatus st = tree_chk(v, &l, frozen, "move", 0);
    v.u.o->rc += extra;
    free(l.v);
    return st;
}

AStatus a_move_var (AVal* dst, AVal* slot, int frozen) {
    if (move_chk(*slot, frozen, 0) != A_OK) {
        return A_ERROR;
    }
    AVal old = *dst;
    *dst  = *slot;
    *slot = a_nil();
    a_dec(old);
    return A_OK;
}

AStatus a_move_idx (AVal* dst, AVal t, AVal k, int frozen) {
    AStatus st = a_index(dst, t, k);
    if (st != A_OK) {
        return st;
    }
    // `dst` holds a second reference for now
    if (move_chk(*dst, frozen, 1) != A_OK) {
        return A_ERROR;
    }
    return a_setindex(t, k, a_nil());
}

// A table `h` receives the dynamic value `v`, and one of them is of a
// box (a_chk_tab): both are of the same box, or it is an error.
AStatus a_shr_chk (AObj* h, AVal v) {
    uint32_t m  = A_SHR_IS(h) ? A_CLIN(h) : 0;
    uint32_t mx = A_SHR_IS(v.u.o) ? A_CLIN(v.u.o) : 0;
    if (mx!=0 && mx!=m) {
        return a_error("invalid set : a value of a monitor leaves it only by 'move'");
    }
    if (mx != m) {
        return a_error("invalid set : a value enters a monitor by 'move', "
            "or as a copy made inside its lock");
    }
    return A_OK;
}

// Takes the mutex of `s`; a closed monitor is an error, tested under it
// (`unmonitor` closes it under it).
static AStatus lock_take (AShr* s) {
    int old = 0;
    if (a_thr != NULL) {
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old);
    }
    pthread_mutex_lock(&s->mx);
    pthread_mutex_lock(&MX);
    int closed = s->closed;
    pthread_mutex_unlock(&MX);
    if (closed) {
        pthread_mutex_unlock(&s->mx);
        if (a_thr != NULL) {
            int x;
            pthread_setcancelstate(old, &x);
        }
        return a_error("invalid lock : closed monitor");
    }
    if (a_thr != NULL) {
        LOCK_OLD = old;
        a_thr->lockd = s;
    } else {
        PROG_BOX = s;
    }
    a_thr_box = s->mark;
    a_shr_held = 1;
    a_shr_leak = 0;
    return A_OK;
}

// $lock(h): takes the mutex of the box, in the program as in a thread:
// it blocks until the mutex is free (the author, 2026-12-13: the body of
// a lock never awaits, so the wait is the time of a lock of a thread; a
// thread stuck in C inside a lock holds the program too). In a thread,
// cancel is off until the unlock (#6.5).
static AStatus lock_ (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AShr* s = shr_of(arg(argc, argv, 0));
    if (s == NULL) {
        return a_error("invalid lock : expected monitor");
    }
    if (shr_cur() != NULL) {
        return a_error("invalid lock : unexpected enclosing lock");
    }
    return lock_take(s);
}

static const char* list_name (AVal names, int i, char* buf, size_t n);

// The gate of a lock (the author, 2026-12-13): what leaves it other than
// by its value (a throw, an escape: the values of the pending exit) is a
// static value, or a string that the box does not keep. No walk: a table,
// a slice, a function, a native could reach a value of the box.
static void own (AObj* o) {
    o->clin   = (a_thr != NULL) ? A_THR_MARK : 0;
    o->pinned = 0;
    o->depth  = 0;
}

static int pay_ok (uint32_t mark) {
    for (int i=0; i<a_pay_n; i++) {
        AVal v = a_pay[i];
        if (!A_DYN(v)) {
            continue;
        }
        if (v.type != A_BYTES) {
            return 0;
        }
        if (A_CLIN(v.u.o) == mark) {
            // made inside the lock (what is made there is the box's): it
            // leaves if only the exit holds it, as the message of an error
            if (v.u.o->rc != 1) {
                return 0;
            }
            own(v.u.o);
        }
    }
    return 1;
}

// $lock_call(f, "&a,*b,c", h, a, b, c): calls the body of the lock with
// the value of the box and the names of its list, as the list of a
// thread: `x` a static value, `&x` a frozen value, `move x` (`*` here) a
// value that enters the box, with no copy.
static AStatus lock_call (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal f = arg(argc, argv, 0);
    AVal names = arg(argc, argv, 1);
    AShr* s = shr_of(arg(argc, argv, 2));
    if (s==NULL || s!=shr_cur()) {
        return a_error("invalid lock : expected monitor");
    }
    int nargs = (argc > 3) ? argc-3 : 0;
    for (int i=0; i<nargs; i++) {
        AVal v = argv[3+i];
        char buf[64];
        const char* x = list_name(names, i, buf, sizeof(buf));
        if (x[0] == '&') {
            if (!is_frozen(v)) {
                return a_error("invalid lock : '%s' : expected a frozen value : got %s",
                    x+1, what(v));
            }
        } else if (x[0] == '*') {
            Objs l = { NULL, 0, 0 };
            if (tree_chk(v, &l, 0, "move", 0) != A_OK) {
                free(l.v);
                char msg[256];
                snprintf(msg, sizeof(msg), "%s", a_error_msg());
                return a_error("invalid lock : '%s' : %s", x+1, msg);
            }
            free(l.v);
        } else if (A_DYN(v)) {
            return a_error("invalid lock : '%s' : expected a static value : got %s",
                x, what(v));
        }
    }
    int base = a_top;
    a_pushc(s->v);
    for (int i=0; i<nargs; i++) {
        AVal v = argv[3+i];
        char buf[64];
        const char* x = list_name(names, i, buf, sizeof(buf));
        if (x[0]=='*' && A_DYN(v)) {
            // checked above: its objects become the box's
            Objs l = { NULL, 0, 0 };
            (void) tree_chk(v, &l, 0, "move", 0);
            marks(&l, s->mark);
            free(l.v);
        }
        a_pushc(v);
    }
    AStatus st = a_call(f, base);
    if (st!=A_OK && st!=A_ABORT && !pay_ok(s->mark)) {
        a_pay_clear();
        return a_error("invalid lock : only a static value or a string "
            "leaves it by a throw or an escape");
    }
    return st;
}

// The audit of a box at the exit of its lock, under --debug (decided
// 2026-12-11, an oracle for P1): each object of the box has as many
// references as the box gives it (its parents in the box, and the box
// itself for the root). One more is a reference that left the lock, a
// store path that P1 missed.
int atm_shr_audit __attribute__((weak)) = 0;

typedef struct { Objs l; int* in; } Audit;

static int audit_at (Audit* a, AObj* o) {
    for (int i=0; i<a->l.n; i++) {
        if (a->l.v[i] == o) {
            return i;
        }
    }
    return -1;
}

static void audit_walk (Audit* a, AVal v, uint32_t mark) {
    if (!A_DYN(v) || A_CLIN(v.u.o)!=mark) {
        return;
    }
    int i = audit_at(a, v.u.o);
    if (i >= 0) {
        a->in[i]++;
        return;
    }
    objs_add(&a->l, v.u.o);
    a->in = realloc(a->in, a->l.cap * sizeof(int));
    a->in[a->l.n-1] = 1;
    if (v.type != A_TABLE) {
        return;
    }
    ATab* t = A_TABLE_OF(v);
    for (uint32_t j=0; j<t->an; j++) {
        audit_walk(a, t->arr[j], mark);
    }
    for (uint32_t j=0; j<t->en; j++) {
        AEnt* e = &t->ents[j];
        if (e->v.type == A_NIL) {
            continue;
        }
        audit_walk(a, e->k, mark);
        audit_walk(a, e->v, mark);
    }
}

static void audit (AShr* s) {
    Audit a = { { NULL, 0, 0 }, NULL };
    audit_walk(&a, s->v, s->mark);
    for (int i=0; i<a.l.n; i++) {
        if (a.l.v[i]->rc != a.in[i]) {
            fprintf(stderr, "==> AUDIT: lock : %s of a monitor with %d "
                "references outside it (line %u)\n",
                a_typename(a_obj(a.l.v[i])), a.l.v[i]->rc - a.in[i],
                (unsigned) a_lin);
            abort();
        }
    }
    free(a.l.v);
    free(a.in);
}

static AStatus unlock (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AShr* s = shr_of(arg(argc, argv, 0));
    if (s==NULL || s!=shr_cur()) {
        return A_OK;
    }
    uint32_t leak = a_shr_leak;
    a_shr_held = 0;
    a_shr_leak = 0;
    if (atm_shr_audit && leak==0) {
        audit(s);
    }
    if (a_thr != NULL) {
        a_thr->lockd = NULL;
        a_thr_box = A_THR_MARK;
        pthread_mutex_unlock(&s->mx);
        int old;
        pthread_setcancelstate(LOCK_OLD, &old);
    } else {
        PROG_BOX = NULL;
        a_thr_box = A_THR_MARK;
        pthread_mutex_unlock(&s->mx);
    }
    if (leak != 0) {
        a_lin = leak;
        return a_error("invalid lock : a value of a monitor leaves it, "
            "or enters it, only by 'move'");
    }
    return A_OK;
}

// $lock_out(v, sign): the value of a lock: static, or `move e` (`*`
// here), a value of the box that leaves it with no copy (the author,
// 2026-12-14, data#3): an exclusive tree, which becomes the program's or
// the thread's.
static AStatus lock_out (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    AVal sg = arg(argc, argv, 1);
    int move = (sg.type==A_BYTES && A_BYTES_OF(sg)->len>0);
    if (!A_DYN(v)) {
        a_pushc(v);
        return A_OK;
    }
    if (!move) {
        return a_error("invalid lock : expected a static value (or 'move e' "
            "as the last expression) : got %s", what(v));
    }
    Objs l = { NULL, 0, 0 };
    if (tree_chk(v, &l, 0, "move", 0) != A_OK) {
        free(l.v);
        char msg[256];
        snprintf(msg, sizeof(msg), "%s", a_error_msg());
        return a_error("invalid lock : %s", msg);
    }
    for (int i=0; i<l.n; i++) {
        own(l.v[i]);
    }
    free(l.v);
    a_pushc(v);
    return A_OK;
}

// $lock_emit(): `emit s` inside a lock of `s` (the author, 2026-12-19):
// wakes who waits in `await lock s`: a thread on the condition of the
// monitor, the program by the handle, which the loop emits.
static AStatus lock_emit (AFunc* self, int argc, AVal* argv) {
    (void) self; (void) argc; (void) argv;
    AShr* s = shr_cur();
    if (s == NULL) {
        return a_error("invalid emit : expected enclosing lock");
    }
    s->ver++;
    pthread_cond_broadcast(&s->cv);
    pthread_mutex_lock(&MX);
    shr_note(s);
    if (a_thr != NULL) {
        pthread_cond_broadcast(&CV);
    }
    pthread_mutex_unlock(&MX);
    if (a_thr != NULL) {
        atm_env_wake();
    }
    a_push(a_nil());
    return A_OK;
}

// In a thread, under the mutex of `s`: sleeps until an `emit s` after
// `v0` (0), the monitor closes (1), or the thread is asked to stop (2).
static int cv_wait (AShr* s, uint64_t v0) {
    while (s->ver == v0) {
        struct timespec ts = after(20000);
        pthread_cond_timedwait(&s->cv, &s->mx, &ts);
        pthread_mutex_lock(&MX);
        int closed = s->closed;
        pthread_mutex_unlock(&MX);
        if (closed) {
            return 1;
        }
        if (a_thr_stop!=NULL && atomic_load(a_thr_stop)) {
            return 2;
        }
    }
    return 0;
}

// The end of a wait that did not hold: the mutex is released first, so
// that the message of the error is not an object of the monitor.
static AStatus cv_fail (AVal h, int w) {
    (void) unlock(NULL, 1, &h);
    if (w == 2) {
        return A_ABORT;
    }
    return a_error("invalid lock : closed monitor");
}

// $lock_cond(f, "a,&b", h, a, b): `await lock s (...) -> filter \{...}`
// (the author, 2026-12-19): takes the mutex and tests the filter `f`
// inside it. True: the mutex stays taken, for the body. False: in the
// program, the mutex is released and the result is false (the program
// awaits the handle and tests again); in a thread, it sleeps on the
// condition and tests again. With no filter (`f` nil), the program has
// awaited already, and a thread sleeps until the next `emit s`.
static AStatus lock_cond (AFunc* self, int argc, AVal* argv) {
    AVal f = arg(argc, argv, 0);
    AVal h = arg(argc, argv, 2);
    AShr* s = shr_of(h);
    if (s == NULL) {
        return a_error("invalid lock : expected monitor");
    }
    if (shr_cur() != NULL) {
        return a_error("invalid lock : unexpected enclosing lock");
    }
    AStatus st = lock_take(s);
    if (st != A_OK) {
        return st;
    }
    if (f.type == A_NIL) {
        if (a_thr != NULL) {
            int w = cv_wait(s, s->ver);
            if (w != 0) {
                return cv_fail(h, w);
            }
        }
        a_push(a_bool(1));
        return A_OK;
    }
    while (1) {
        int base = a_top;
        st = lock_call(self, argc, argv);
        if (st != A_OK) {
            a_settop(base);
            (void) unlock(NULL, 1, &h);
            return st;
        }
        int ok = (a_top > base) && a_truthy(a_stk[base]);
        a_settop(base);
        if (ok) {
            a_push(a_bool(1));
            return A_OK;
        }
        if (a_thr == NULL) {
            st = unlock(NULL, 1, &h);
            if (st != A_OK) {
                return st;
            }
            a_push(a_bool(0));
            return A_OK;
        }
        int w = cv_wait(s, s->ver);
        if (w != 0) {
            return cv_fail(h, w);
        }
    }
}

// $unshare(h): `unmonitor s`: the value of the monitor leaves it, with no
// copy, at once (the author, 2026-12-19: the program waits for no
// thread). It takes the mutex (at most the time of a lock), closes the
// monitor, and wakes who waits in it: a later lock of a thread that
// still holds it is an error.
static AStatus unshare (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal h = arg(argc, argv, 0);
    AShr* s = shr_of(h);
    if (s==NULL || s->closed) {
        return a_error("invalid unmonitor : expected monitor");
    }
    if (shr_cur() != NULL) {
        return a_error("invalid unmonitor : unexpected lock");
    }
    pthread_mutex_lock(&s->mx);
    pthread_mutex_lock(&MX);
    s->closed = 1;
    pthread_mutex_unlock(&MX);
    pthread_cond_broadcast(&s->cv);
    AVal v = s->v;
    s->v = a_nil();
    pthread_mutex_unlock(&s->mx);
    // the program waiting in `await lock s` wakes, and finds it closed
    pthread_mutex_lock(&MX);
    shr_note(s);
    pthread_mutex_unlock(&MX);
    // its objects become the program's
    if (A_DYN(v)) {
        Objs l = { NULL, 0, 0 };
        objs_add(&l, v.u.o);
        for (int i=0; i<l.n; i++) {
            AObj* o = l.v[i];
            o->clin   = 0;
            o->pinned = 0;
            if (o->type == A_TABLE) {
                ATab* t = (ATab*) o;
                for (uint32_t j=0; j<t->an; j++) {
                    if (A_DYN(t->arr[j]) && A_SHR_IS(t->arr[j].u.o)) {
                        objs_add(&l, t->arr[j].u.o);
                    }
                }
                for (uint32_t j=0; j<t->en; j++) {
                    AVal xs[2] = { t->ents[j].k, t->ents[j].v };
                    for (int q=0; q<2; q++) {
                        if (A_DYN(xs[q]) && A_SHR_IS(xs[q].u.o) &&
                            A_CLIN(xs[q].u.o)==s->mark)
                        {
                            objs_add(&l, xs[q].u.o);
                        }
                    }
                }
            }
        }
        free(l.v);
    }
    a_push(v);
    return A_OK;
}

int atm_thr_pending (void) {
    pthread_mutex_lock(&MX);
    // a thread that runs may release a box that the program awaits
    int n = PEND + RUN + (NOTES != NULL);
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
    if (DONE==NULL && NOTES==NULL) {
        if (us < 0) {
            pthread_cond_wait(&CV, &MX);
        } else {
            struct timespec ts = after(us);
            pthread_cond_timedwait(&CV, &MX, &ts);
        }
    }
    int any = (DONE!=NULL || NOTES!=NULL);
    pthread_mutex_unlock(&MX);
    return any;
}

AStatus atm_thr_drain (void) {
    AStatus st = A_OK;
    // the boxes that the program waited for (#3g.2, #3i.1)
    while (st == A_OK) {
        pthread_mutex_lock(&MX);
        AShr* sh = NOTES;
        AVal h = a_nil();
        if (sh != NULL) {
            NOTES = sh->nnxt;
            sh->noted = 0;
            if (sh->hnd != NULL) {
                h = a_obj(sh->hnd);
            }
        }
        pthread_mutex_unlock(&MX);
        if (sh == NULL) {
            break;
        }
        if (h.type != A_NIL) {
            a_inc(h);
            AObj* old = a_shr_emitting;
            a_shr_emitting = h.u.o;
            st = a_emit_thread(NULL, h);
            a_shr_emitting = old;
            a_dec(h);
        }
    }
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
            if (t->ret.type>=A_COUNTED && A_CLIN(t->ret.u.o)==A_THR_MARK) {
                // the thread's: adopted with the reference that it had
                adopt(t->ret);
            } else {
                a_inc(t->ret);
            }
            t->hold = 1;
        }
        args_free(t);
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
    if (!a_thr_is(v)) {
        return 0;
    }
    AThread* t = (AThread*) a_nat_ptr(v);
    return t!=NULL && t->delivered;
}

// The name `i` of the list "a,b,c", for a message.
static const char* list_name (AVal names, int i, char* buf, size_t n) {
    const char* s = (names.type == A_BYTES) ? A_BYTES_OF(names)->s : "";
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
    if (f.type != A_FUNCTION) {
        return a_error("invalid thread : expected function : got %s",
            a_typename(f));
    }
    if (a_cur == NULL) {
        return a_error("invalid thread : expected enclosing task");
    }
    AVal res = arg(argc, argv, 2);
    int nargs = (argc > 3) ? argc-3 : 0;
    // a name with no sign holds a static value (#4m.2); `&x` a frozen
    // one (#4j.1); `move x` (`*` here) moves a mutable one (data#2)
    for (int i=0; i<nargs; i++) {
        AVal v = argv[3+i];
        char buf[64];
        const char* x = list_name(names, i, buf, sizeof(buf));
        if (x[0] == '&') {
            if (!is_frozen(v) && !a_shr_is(v)) {
                return a_error("invalid thread : '%s' : expected a frozen value : got %s",
                    x+1, what(v));
            }
            if (a_shr_is(v) && shr_of(v)->closed) {
                return a_error("invalid thread : '%s' : closed monitor", x+1);
            }
        } else if (x[0] == '*') {
            if (a_shr_is(v)) {
                return a_error("invalid thread : '%s' : a monitor goes by '&'", x+1);
            }
            Objs l = { NULL, 0, 0 };
            if (tree_chk(v, &l, 1, "move", 0) != A_OK) {
                free(l.v);
                char msg[256];
                snprintf(msg, sizeof(msg), "%s", a_error_msg());
                return a_error("invalid thread : '%s' : %s", x+1, msg);
            }
            free(l.v);
        } else if (A_DYN(v)) {
            return a_error("invalid thread : '%s' : expected a static value : got %s",
                x, what(v));
        }
    }
    AThread* t = calloc(1, sizeof(AThread));
    t->fn    = f;
    a_inc(f);
    t->res   = (res.type==A_BYTES && A_BYTES_OF(res)->len>0) ? A_BYTES_OF(res)->s[0] : ' ';
    t->nargs = nargs;
    t->args  = calloc((nargs > 0) ? nargs : 1, sizeof(AVal));
    a_nils(t->args, (nargs > 0) ? nargs : 1);
    t->ret   = a_nil();
    for (int i=0; i<nargs; i++) {
        AVal v = argv[3+i];
        char buf[64];
        const char* x = list_name(names, i, buf, sizeof(buf));
        if (x[0]=='*' && A_DYN(v)) {
            // `move x`, checked above: its objects become the thread's
            Objs l = { NULL, 0, 0 };
            (void) tree_chk(v, &l, 1, "move", 0);
            hand(t, &l);
            free(l.v);
            // the reference of the call goes with it: the program does
            // not touch the count of an object that a thread now owns
            t->args[i] = v;
            argv[3+i] = a_nil();
        } else if (a_shr_is(v)) {
            // a box: the thread gets a handle of its own, and the box
            // waits for the thread to end (#3f.1)
            AShr* sh = shr_of(v);
            pthread_mutex_lock(&MX);
            sh->holds++;
            pthread_mutex_unlock(&MX);
            t->boxes = realloc(t->boxes, (t->nboxes+1) * sizeof(AShr*));
            t->boxes[t->nboxes++] = sh;
            AVal p = a_nat(sh, NULL, KIND_SHR);
            p.u.o->clin = A_THR_MARK;
            t->args[i] = p;
        } else {
            t->args[i] = v;
            a_inc(v);
        }
    }
    t->own   = a_cur;
    t->rng   = atm_rng_fork();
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

AVal atm_g_thread = A_NIL_INIT;
AVal atm_g_thread_ret = A_NIL_INIT;

AVal atm_g_lock, atm_g_lock_call, atm_g_lock_out, atm_g_unlock;
AVal atm_g_lock_cond, atm_g_lock_emit, atm_g_unshare;

static void fn (AVal* g, AFn f) {
    *g = a_func(f, 0);
    a_own(*g);
}

void atm_lib_thread_init (void) {
    fn(&atm_g_thread,     thr_start);
    fn(&atm_g_thread_ret, thr_ret);
    fn(&atm_g_lock,       lock_);
    fn(&atm_g_lock_call,  lock_call);
    fn(&atm_g_lock_out,   lock_out);
    fn(&atm_g_unlock,     unlock);
    fn(&atm_g_lock_cond,  lock_cond);
    fn(&atm_g_lock_emit,  lock_emit);
    fn(&atm_g_unshare,    unshare);
}

void atm_lib_thread_quit (void) {
    a_clr(&atm_g_thread);
    a_clr(&atm_g_thread_ret);
    a_clr(&atm_g_lock);
    a_clr(&atm_g_lock_call);
    a_clr(&atm_g_lock_out);
    a_clr(&atm_g_unlock);
    a_clr(&atm_g_lock_cond);
    a_clr(&atm_g_lock_emit);
    a_clr(&atm_g_unshare);
}

#else

void atm_lib_thread_init (void) {
}

void atm_lib_thread_quit (void) {
}

#endif
