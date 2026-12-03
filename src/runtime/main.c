// Generic driver, used when the program defines no `main` of its own:
// runs the main chunk, then drives the environments registered with
// `atmos.env` (see atmos.h), or, with none, lets time pass by the clock
// until the program terminates or nothing can awake it.

#include <stdio.h>

#include "atmos.h"

// Defined as 1 by a program built with -t (the compiler emits it).
int atm_test_mode __attribute__((weak)) = 0;

// With no environment, the built-in clock lets the time pass (clock.c).
static AStatus run_clock (AStatus st) {
    int end = 0;
    while (st==A_OK && !end && atm_alive()) {
        st = atm_clock_step(1, &end);
    }
    return st;
}

// The function `name` of the environment `i`, or nil.
static AVal env_fn (int i, const char* name) {
    AVal k = a_strz(name);
    AVal f = a_tab_get(A_TAB_OF(atm_envs[i]), k);
    a_dec(k);
    return f;
}

// Calls the `step` of the environment `i`, if it has one, with its
// mode (:primary or :secondary): `*end` tells whether it gave a true
// value.
static AStatus env_call (int i, const char* name, int* end) {
    *end = 0;
    AVal f = env_fn(i, name);
    if (f.type == A_NIL) {
        return A_OK;
    }
    int base = a_top;
    a_push(a_strz((i == 0) ? "primary" : "secondary"));
    atm_step_begin();
    AStatus st = atm_step_end(a_call(f, base));
    if (st == A_OK) {
        *end = (a_top > base) && a_truthy(a_stk[base]);
    }
    a_settop(base);
    return st;
}

// The environments: each `step`, in order, until one gives true or the
// main chunk is no longer pending, also in the middle of a round: a
// step after the program ended would see its values released.
static AStatus run_envs (AStatus st) {
    int end = 0;
    while (st==A_OK && !end && atm_alive()) {
        for (int i=0; i<atm_nenvs && st==A_OK && !end && atm_alive(); i++) {
            st = env_call(i, "step", &end);
        }
        fflush(stdout);
    }
    return st;
}

static AStatus fail (AStatus st) {
    fflush(stdout);
    if (st == A_ESCAPE) {
        st = a_escape_err();
    }
    if (st != A_OK) {
        a_error_dump();
    }
    return st;
}

// Weak: a program or an environment with a C `main` of its own (the
// embedding case) takes its place, also when the runtime is linked as
// objects (cc.bin, atmos-cli#40), not only from the archive.
__attribute__((weak))
int main (int argc, char** argv) {
    atm_init(argc, argv);
    AStatus st = atm_main();

    // one environment with no step and no sleep: the host drives the
    // program (a browser), which stays alive after this returns
    if (!atm_test_mode && st==A_OK && atm_nenvs==1 &&
        env_fn(0,"step").type==A_NIL && env_fn(0,"sleep").type==A_NIL)
    {
        fflush(stdout);
        return 0;
    }

    if (atm_test_mode) {
        // under -t no loop runs: time and input come from the test only
    } else if (atm_nenvs == 0) {
        st = run_clock(st);
    } else if (env_fn(0,"sleep").type != A_NIL) {
        st = atm_env_loop(st);      // the primary sleeps (envs.c)
    } else {
        st = run_envs(st);          // as before: the steps wait
    }

    // the program ended, or nothing can awake the main chunk: it is
    // aborted
    if (st == A_OK) {
        st = atm_stop();
    }
    st = fail(st);

    // the environments quit in reverse order, also after an error,
    // inside `atm_quit`, after the values of the program are released
    fflush(stdout);
    atm_quit();
    return (st == A_OK) ? 0 : 1;
}
