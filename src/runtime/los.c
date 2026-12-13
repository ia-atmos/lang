// Library `os`.

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "lib.h"

AVal atm_g_os;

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
    fflush(NULL);
    _exit((int)code);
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

// os.date(fmt [, t]): the local time `t` (seconds since the epoch, by
// default now) formatted as strftime of C (atmos-libs, pico-frescogo).
static AStatus os_date (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AStr* f;
    if (arg_str(argc, argv, 0, "date", &f) != A_OK) {
        return A_ERROR;
    }
    int64_t t;
    if (arg_int(argc, argv, 1, "date", 1, (int64_t) time(NULL), &t) != A_OK) {
        return A_ERROR;
    }
    time_t tt = (time_t) t;
    struct tm tm;
    if (localtime_r(&tt, &tm) == NULL) {
        return a_error("invalid argument to 'date' : time out of range");
    }
    // a mark at the end tells an empty result from a buffer too small
    size_t fn = strlen(f->s);
    char* fm = malloc(fn + 2);
    memcpy(fm, f->s, fn);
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

// os.mkdir(path): makes a directory. Gives true, or `nil, msg` (as an
// existing path).
static AStatus os_mkdir (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AStr* s;
    if (arg_str(argc, argv, 0, "mkdir", &s) != A_OK) {
        return A_ERROR;
    }
    if (mkdir(s->s, 0777) != 0) {
        return os_fail(s->s);
    }
    a_push(a_bool(1));
    return A_OK;
}

static int name_cmp (const void* a, const void* b) {
    return strcmp(*(char* const*)a, *(char* const*)b);
}

// os.dir(path): a vector with the names in the directory, but `.` and
// `..`, sorted by their bytes. Gives `nil, msg` if it cannot be read.
static AStatus os_dir (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AStr* s;
    if (arg_str(argc, argv, 0, "dir", &s) != A_OK) {
        return A_ERROR;
    }
    DIR* d = opendir(s->s);
    if (d == NULL) {
        return os_fail(s->s);
    }
    int n = 0, cap = 16;
    char** ns = malloc(cap * sizeof(char*));
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) {
            continue;
        }
        if (n == cap) {
            cap *= 2;
            ns = realloc(ns, cap * sizeof(char*));
        }
        ns[n++] = strdup(e->d_name);
    }
    closedir(d);
    qsort(ns, n, sizeof(char*), name_cmp);
    AVal ret = a_tab();
    for (int i=0; i<n; i++) {
        AVal x = a_bytesz(ns[i]);
        a_tab_set(A_TAB_OF(ret), a_int(i), x);
        a_dec(x);
        free(ns[i]);
    }
    free(ns);
    a_push(ret);
    return A_OK;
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
    field(atm_g_os, "dir",    os_dir);
    field(atm_g_os, "mkdir",  os_mkdir);
    field(atm_g_os, "remove", os_remove);
    field(atm_g_os, "time",   os_time);
    field(atm_g_os, "clock",  os_clock);
    field(atm_g_os, "getenv", os_getenv);
    field(atm_g_os, "exit",   os_exit);
}

void atm_lib_os_quit (void) {
    a_clr(&atm_g_os);
}
