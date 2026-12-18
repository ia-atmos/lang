// Library `os`.

// Only standard C (atmos-libs#40, the author 2026-12-14): what needs
// POSIX (directories) belongs elsewhere.

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lib.h"

AVal atm_g_os = A_NIL_INIT;

// os.time(): seconds since the epoch.
static AStatus os_time (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    a_push(a_int((int64_t)time(NULL)));
    return A_OK;
}

// os.clock(): seconds of CPU time used by the program.
static AStatus os_clock (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    a_push(a_num((double)clock() / CLOCKS_PER_SEC));
    return A_OK;
}

// os.getenv(name): the value of an environment variable, or nil.
static AStatus os_getenv (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AStr* s;
    if (arg_str(argc, argv, 0, "getenv", &s) != A_OK) {
        return A_ERROR;
    }
    const char* v = getenv(s->s);
    a_push((v == NULL) ? a_nil() : a_bytesz(v));
    return A_OK;
}

// os.exit(code): ends the program at once, with no defers.
static AStatus os_exit (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t code;
    if (arg_int(argc, argv, 0, "exit", 1, 0, &code) != A_OK) {
        return A_ERROR;
    }
#ifdef ATM_THREAD
    // the program ends itself: a thread would end it under it
    if (a_thr != NULL) {
        return a_error("invalid exit : unexpected thread");
    }
#endif
    fflush(NULL);
    _Exit((int)code);
    return A_OK;
}

// A failure of the system on `path`: `nil` and the message, as Lua's os
// and io do (a wrong argument raises an error instead).
static AStatus os_fail (const char* path) {
    char msg[512];
    snprintf(msg, sizeof(msg), "%s : %s", path, strerror(errno));
    a_push(a_nil());
    a_push(a_bytesz(msg));
    return A_OK;
}

static void tfield (AVal t, const char* k, AVal v) {
    AVal key = a_tagz(k);
    a_tab_set(A_TABLE_OF(t), key, v);
    a_dec(key);
}

// os.date([fmt [, t]]): the time `t` (seconds since the epoch, by default
// now) as Lua gives it (atmos-libs#39a): formatted by strftime of C, with
// `fmt` by default "%c"; in UTC if `fmt` starts with `!`; and as a table
// with the fields year, month, day, hour, min, sec, wday (1 is Sunday),
// yday (1 is the 1st of January) and isdst if `fmt` is "*t" (or "!*t").
// Only standard C (atmos-libs#40, the author 2026-12-14).
static AStatus os_date (AFunc* self, int argc, AVal* argv) {
    (void) self;
    const char* f = "%c";
    if (arg(argc, argv, 0).type != A_NIL) {
        AStr* s;
        if (arg_str(argc, argv, 0, "date", &s) != A_OK) {
            return A_ERROR;
        }
        f = s->s;
    }
    int64_t t;
    if (arg_int(argc, argv, 1, "date", 1, (int64_t) time(NULL), &t) != A_OK) {
        return A_ERROR;
    }
    int utc = (f[0] == '!');
    if (utc) {
        f++;
    }
    time_t tt = (time_t) t;
    struct tm* p = utc ? gmtime(&tt) : localtime(&tt);
    if (p == NULL) {
        return a_error("invalid argument to 'date' : time out of range");
    }
    struct tm tm = *p;
    if (f[0]=='*' && f[1]=='t' && f[2]=='\0') {
        AVal r = a_tab();
        tfield(r, "year",  a_int(tm.tm_year + 1900));
        tfield(r, "month", a_int(tm.tm_mon + 1));
        tfield(r, "day",   a_int(tm.tm_mday));
        tfield(r, "hour",  a_int(tm.tm_hour));
        tfield(r, "min",   a_int(tm.tm_min));
        tfield(r, "sec",   a_int(tm.tm_sec));
        tfield(r, "wday",  a_int(tm.tm_wday + 1));
        tfield(r, "yday",  a_int(tm.tm_yday + 1));
        tfield(r, "isdst", a_bool(tm.tm_isdst > 0));
        a_push(r);
        return A_OK;
    }
    // a mark at the end tells an empty result from a buffer too small
    size_t fn = strlen(f);
    char* fm = malloc(fn + 2);
    memcpy(fm, f, fn);
    fm[fn]   = '.';
    fm[fn+1] = '\0';
    size_t cap = 64 + 4*fn;
    for (;;) {
        char* buf = malloc(cap);
        size_t n = strftime(buf, cap, fm, &tm);
        if (n > 0) {
            a_push(a_bytes(buf, n - 1));
            free(buf);
            free(fm);
            return A_OK;
        }
        free(buf);
        if (cap > (1u << 20)) {
            free(fm);
            return a_error("invalid argument to 'date' : format too long");
        }
        cap *= 2;
    }
}

// os.remove(path): deletes a file. Gives true, or `nil, msg`.
static AStatus os_remove (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AStr* s;
    if (arg_str(argc, argv, 0, "remove", &s) != A_OK) {
        return A_ERROR;
    }
    if (remove(s->s) != 0) {
        return os_fail(s->s);
    }
    a_push(a_bool(1));
    return A_OK;
}

void atm_lib_os_init (void) {
    atm_g_os = a_tab();
    field(atm_g_os, "date",   os_date);
    field(atm_g_os, "remove", os_remove);
    field(atm_g_os, "time",   os_time);
    field(atm_g_os, "clock",  os_clock);
    field(atm_g_os, "getenv", os_getenv);
    field(atm_g_os, "exit",   os_exit);
}

void atm_lib_os_quit (void) {
    a_clr(&atm_g_os);
}
