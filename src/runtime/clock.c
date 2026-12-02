// The built-in clock: lets the time pass by the monotonic clock of the
// host. It drives a program with no environment (src/runtime/main.c),
// and it is also an environment of its own, `atmos.clock()`, primary
// only, under which secondaries can run (`--env=clock`, atmos-envs#17d).

#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <time.h>

#include "lib.h"

// A host with no `nanosleep` builds with `-DATM_NO_CLOCK`: then no time
// passes, and with no environment the program ends with its main chunk.
#ifdef ATM_NO_CLOCK

AStatus atm_clock_step (int alone, int* end) {
    (void) alone;
    *end = 1;
    return A_OK;
}

#else

// The time in the unit of the program (microseconds or milliseconds).
static double now (void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec*1e6 + ts.tv_nsec/1e3) / A_CLOCK_US;
}

static void sleep_units (double u) {
    double us = u * A_CLOCK_US;
    struct timespec ts;
    ts.tv_sec  = (time_t) (us / 1e6);
    ts.tv_nsec = (long) ((us - ts.tv_sec*1e6) * 1e3);
    nanosleep(&ts, NULL);
}

// The fraction of a unit not yet delivered, and when the time was last
// delivered (with secondaries), or -1.
static double carry = 0;
static double last  = -1;

// The longest sleep with secondaries, so that they poll their input.
#define POLL_US 1000.0

AStatus atm_clock_step (int alone, int* end) {
    *end = 0;
    double nxt = atm_next();
    if (alone) {
        // sleeps until the nearest timer, and delivers the time elapsed,
        // at least up to it; with no timer, nothing can awake the program
        if (nxt < 0) {
            *end = 1;
            return A_OK;
        }
        fflush(stdout);
        double t0 = now();
        sleep_units(nxt);
        double dt = now() - t0;
        dt = ((dt > nxt) ? dt : nxt) + carry;
        double whole = floor(dt);       // the fraction waits for the next
        carry = dt - whole;
        return atm_emit(a_int((AInt)whole));
    }

    // with secondaries: a short sleep, and the whole units elapsed since
    // the time was last delivered; with no timer, no time is counted
    double poll = POLL_US / A_CLOCK_US;
    if (nxt < 0) {
        last  = -1;
        carry = 0;
        sleep_units(poll);
        return A_OK;
    }
    if (last < 0) {
        last = now();
    }
    sleep_units((nxt < poll) ? nxt : poll);
    double t = now();
    double dt = (t - last) + carry;
    last = t;
    double whole = floor(dt);
    carry = dt - whole;
    if (whole <= 0) {
        return A_OK;
    }
    return atm_emit(a_int((AInt)whole));
}

#endif

// The `step` of the environment: alone if it is the only one.
static AStatus clock_step (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    int end;
    AStatus st = atm_clock_step(atm_nenvs == 1, &end);
    if (st == A_OK) {
        a_push(a_bool(end));
    }
    return st;
}

// atmos.clock(): a new environment, the built-in clock, primary only:
// `atmos.env(atmos.clock())`.
AStatus atmos_clock (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    AVal e = a_tab();
    field(e, "step", clock_step);
    AVal m = a_tab();
    konst(m, "primary", a_bool(1));
    AVal k = a_strz("mode");
    a_tab_set(A_TAB_OF(e), k, m);
    a_dec(k);
    a_dec(m);
    a_push(e);
    return A_OK;
}
