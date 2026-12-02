// The loop of the environments with `sleep` (atmos-envs#10): the
// primary sleeps up to the nearest timer (or until input, or a wake),
// the runtime emits the time elapsed, then each environment steps.
// That nothing can awake the program is the runtime's to tell (#174):
// the clock alone with no timer ends it.
//
// The table of an environment: `mode`, `sleep(dt)` (primary: waits up
// to dt units of the clock, nil with no timer; it may return the units
// that elapsed, which the runtime then emits instead of measuring them,
// as a test with a fixed time step needs (atmos-envs#19); nil or nothing:
// the runtime measures), `wake` (primary: a box
// of a C function void(void) that ends the sleep, from another thread
// or an interrupt), `fd` (secondary: a descriptor, or a list, readable
// when it has input), `step()` (drains input and emits; never waits;
// true ends the program), `finalize()`.
//
// A primary that waits on descriptors (the clock) takes those of the
// secondaries with `atm_env_fds`, plus one of the runtime (a pipe) by
// which `atm_env_wake` reaches it. A primary with `wake` gets a thread
// of the runtime that polls the descriptors of the secondaries and
// calls it. A primary with neither, or a secondary that can only poll
// (a `step` and no `fd`), makes the sleep short.
//
// An environment with no `sleep` runs in the loop of src/runtime/main.c,
// as before (its `step` waits and emits the time), until it migrates.

#define _GNU_SOURCE

#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "lib.h"

#if defined(__EMSCRIPTEN__) && !defined(ATM_NO_THREADS)
#define ATM_NO_THREADS
#endif
#ifndef ATM_NO_THREADS
#include <pthread.h>
#endif

#define FDS_MAX 64

// the longest sleep when the primary cannot be woken by input
#define POLL_US 1000.0

static double env_now (void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec*1e6 + ts.tv_nsec/1e3) / A_CLOCK_US;
}

// The pipe of the runtime: `atm_env_wake` writes to it, a primary that
// waits on descriptors reads it.
static int PIPE[2] = { -1, -1 };

static void pipe_init (void) {
    if (PIPE[0] >= 0) {
        return;
    }
    if (pipe(PIPE) != 0) {
        PIPE[0] = PIPE[1] = -1;
        return;
    }
    fcntl(PIPE[0], F_SETFL, fcntl(PIPE[0], F_GETFL) | O_NONBLOCK);
    fcntl(PIPE[1], F_SETFL, fcntl(PIPE[1], F_GETFL) | O_NONBLOCK);
}

static void pipe_drain (void) {
    if (PIPE[0] < 0) {
        return;
    }
    char buf[64];
    while (read(PIPE[0], buf, sizeof(buf)) > 0) {
    }
}

// The wake of the primary, if it has one.
static void (* volatile WAKE) (void) = NULL;

// The descriptors of the secondaries in this round, and whether the
// primary took them (it waits on descriptors).
static int SNAP[FDS_MAX];
static int NSNAP = 0;
static int TAKEN = 0;

void atm_env_wake (void) {
    void (*w) (void) = WAKE;
    if (w != NULL) {
        w();
    } else if (PIPE[1] >= 0) {
        char c = 1;
        ssize_t r = write(PIPE[1], &c, 1);
        (void) r;
    }
}

int atm_env_fds (int* fds, int n) {
    pipe_init();
    TAKEN = 1;
    int k = 0;
    for (int i=0; i<NSNAP && k<n-1; i++) {
        fds[k++] = SNAP[i];
    }
    if (PIPE[0]>=0 && k<n) {
        fds[k++] = PIPE[0];
    }
    return k;
}

///////////////////////////////////////////////////////////////////////////////
// The thread that wakes a primary that cannot wait on descriptors.
///////////////////////////////////////////////////////////////////////////////

#ifndef ATM_NO_THREADS

static pthread_mutex_t MX = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  CV = PTHREAD_COND_INITIALIZER;
static int TH_ON = 0;
// a round of steps since the last wake: the descriptors were drained
static long GEN = 0;
static int  TFDS[FDS_MAX];
static int  TN = 0;

static void* bridge (void* arg) {
    (void) arg;
    long seen = -1;
    while (1) {
        struct pollfd p[FDS_MAX];
        pthread_mutex_lock(&MX);
        while (GEN == seen) {
            pthread_cond_wait(&CV, &MX);
        }
        seen = GEN;
        int n = TN;
        for (int i=0; i<n; i++) {
            p[i].fd = TFDS[i];
            p[i].events = POLLIN;
            p[i].revents = 0;
        }
        pthread_mutex_unlock(&MX);
        if (n>0 && poll(p,n,-1)>0) {
            void (*w) (void) = WAKE;
            if (w != NULL) {
                w();
            }
        }
    }
    return NULL;
}

// After each round of steps: the descriptors to poll next.
static void bridge_round (void) {
    if (NSNAP==0 || WAKE==NULL) {
        return;
    }
    pthread_mutex_lock(&MX);
    TN = NSNAP;
    for (int i=0; i<NSNAP; i++) {
        TFDS[i] = SNAP[i];
    }
    GEN++;
    pthread_cond_signal(&CV);
    pthread_mutex_unlock(&MX);
    if (!TH_ON) {
        pthread_t th;
        if (pthread_create(&th, NULL, bridge, NULL) == 0) {
            pthread_detach(th);
            TH_ON = 1;
        }
    }
}

#else

static int TH_ON = 0;
static void bridge_round (void) {
}

#endif

///////////////////////////////////////////////////////////////////////////////

static AVal env_get (int i, const char* name) {
    AVal k = a_strz(name);
    AVal v = a_tab_get(A_TAB_OF(atm_envs[i]), k);
    a_dec(k);
    return v;
}

static void snap_add (AVal fd) {
    if (fd.type==A_INT && NSNAP<FDS_MAX) {
        SNAP[NSNAP++] = (int) fd.u.i;
    }
}

// The descriptors of the secondaries; whether one can only poll.
static int snap (void) {
    NSNAP = 0;
    int poller = 0;
    for (int i=1; i<atm_nenvs; i++) {
        AVal fd = env_get(i, "fd");
        if (fd.type == A_TAB) {
            for (int j=0; ; j++) {
                AVal v = a_tab_get(A_TAB_OF(fd), a_int(j));
                if (v.type == A_NIL) {
                    break;
                }
                snap_add(v);
            }
        } else if (fd.type == A_INT) {
            snap_add(fd);
        } else if (env_get(i,"step").type != A_NIL) {
            poller = 1;
        }
    }
    return poller;
}

// Calls a function of an environment with the arguments on the stack
// from `base`; `*res` tells whether it gave a true value.
static AStatus env_call (AVal f, int base, int* res) {
    atm_step_begin();
    AStatus st = atm_step_end(a_call(f, base));
    if (st==A_OK && res!=NULL) {
        *res = (a_top > base) && a_truthy(a_stk[base]);
    }
    a_settop(base);
    return st;
}

static AStatus clock_sleep (AFunc* self, int argc, AVal* argv);

AStatus atm_env_loop (AStatus st) {
    AVal sleep = env_get(0, "sleep");
    AVal wake  = env_get(0, "wake");
    WAKE = (wake.type == A_NAT) ? (void (*)(void)) a_nat_ptr(wake) : NULL;
    pipe_init();
    double last  = -1;
    double carry = 0;
    int end = 0;
    while (st==A_OK && !end && atm_alive()) {
        int poller = snap();
        double nxt = atm_next();
        double dt = nxt;
        int bound = poller || (NSNAP>0 && WAKE==NULL && !TAKEN);
        if (bound) {
            double b = POLL_US / A_CLOCK_US;
            dt = (dt < 0) ? b : fmin(dt, b);
        }
        bridge_round();
        (void) TH_ON;

        // with no timer, no time is counted
        double t0 = env_now();
        if (nxt < 0) {
            last  = -1;
            carry = 0;
        } else if (last < 0) {
            last = t0;
        }

        // the clock alone with no timer: nothing can awake the program
        if (nxt<0 && atm_nenvs==1 && sleep.type==A_FUNC &&
            A_FUNC_OF(sleep)->fn==clock_sleep)
        {
            break;
        }

        int base = a_top;
        a_push((dt < 0) ? a_nil() : a_int((AInt) ceil(dt)));
        atm_step_begin();
        st = atm_step_end(a_call(sleep, base));
        // the units that elapsed, if the primary tells them (#19)
        double given = -1;
        if (st==A_OK && a_top>base && a_stk[base].type!=A_NIL) {
            AVal r = a_stk[base];
            if (!a_isnum(r) || a_dbl(r)<0) {
                st = a_error("invalid sleep : expected a number >= 0 or nil : got %s",
                    a_typename(r));
            } else {
                given = a_dbl(r);
            }
        }
        a_settop(base);
        pipe_drain();
        if (st!=A_OK || !atm_alive()) {
            break;
        }

        // the time elapsed, in whole units: the fraction waits
        if (last >= 0) {
            double t = env_now();
            double el = ((given >= 0) ? given : (t - last)) + carry;
            last = t;
            double whole = floor(el);
            carry = el - whole;
            if (whole > 0) {
                st = atm_emit(a_int((AInt) whole));
            }
        }

        // each step, in order, until one ends the program
        for (int i=0; i<atm_nenvs && st==A_OK && !end && atm_alive(); i++) {
            AVal f = env_get(i, "step");
            if (f.type != A_NIL) {
                st = env_call(f, a_top, &end);
            }
        }
        fflush(stdout);
    }
    return st;
}

// The `sleep` of the clock as an environment: waits on the descriptors
// of the secondaries and on the pipe of the runtime, up to dt units.
static AStatus clock_sleep (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal dt = arg(argc, argv, 0);
    int fds[FDS_MAX];
    int n = atm_env_fds(fds, FDS_MAX);
    struct pollfd p[FDS_MAX];
    for (int i=0; i<n; i++) {
        p[i].fd = fds[i];
        p[i].events = POLLIN;
        p[i].revents = 0;
    }
    fflush(stdout);
    if (dt.type == A_NIL) {
        poll(p, n, -1);
    } else {
        double us = (double) dt.u.i * A_CLOCK_US;
#ifdef __linux__
        struct timespec ts;
        ts.tv_sec  = (time_t) (us / 1e6);
        ts.tv_nsec = (long) ((us - ts.tv_sec*1e6) * 1e3);
        ppoll(p, n, &ts, NULL);
#else
        poll(p, n, (int) ceil(us / 1e3));
#endif
    }
    return A_OK;
}

// atmos.clock(): a new environment, the built-in clock, primary only
// (`--env=clock`): its `sleep` waits on the descriptors of the
// secondaries; it has no `step`.
AStatus atmos_clock (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    AVal e = a_tab();
    field(e, "sleep", clock_sleep);
    AVal m = a_tab();
    konst(m, "primary", a_bool(1));
    AVal k = a_strz("mode");
    a_tab_set(A_TAB_OF(e), k, m);
    a_dec(k);
    a_dec(m);
    a_push(e);
    return A_OK;
}
