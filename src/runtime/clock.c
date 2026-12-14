// The built-in clock: lets the time pass by the monotonic clock of the
// host. It drives a program with no environment (src/runtime/main.c),
// and, as an environment of its own (`--env=clock`,
// atmos-envs#17d), its `sleep` is in envs.c.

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
#ifdef ATM_THREAD
    // the threads that ended: each end is an event (thread.c)
    {
        AStatus st = atm_thr_drain();
        if (st!=A_OK || !atm_alive()) {
            return st;
        }
    }
#endif
    double nxt = atm_next();
    if (alone) {
        // sleeps until the nearest timer, and delivers the time elapsed,
        // at least up to it; with no timer, nothing can awake the program
        // but a thread
#ifdef ATM_THREAD
        if (atm_thr_pending()) {
            fflush(stdout);
            double t0 = now();
            int ended = atm_thr_wait((nxt < 0) ? -1 : nxt*A_CLOCK_US);
            if (nxt < 0) {
                return A_OK;    // the end goes at the next step
            }
            double dt = now() - t0;
            if (!ended) {
                dt = (dt > nxt) ? dt : nxt;
            }
            dt += carry;
            double whole = floor(dt);
            carry = dt - whole;
            AStatus st = atm_thr_drain();
            if (st!=A_OK || whole<=0 || !atm_alive()) {
                return st;
            }
            return atm_emit(a_int((AInt)whole));
        }
#endif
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
