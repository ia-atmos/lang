// Atmos compiler: command line (atmos-cli#20..#37).
//
//   atmos x [args]             compiles x.atm, builds it in build/, runs it
//   atmos --test x             with the `test` blocks
//   atmos --emit=exe[:out] x   builds only (default ./x)
//   atmos --emit=c[:dir] x     the C only (stdout, or one file per module)
//   atmos --emit=lex|ast x     the tokens or the tree (compiler debugging)
//   atmos --debug=on,syms,asan,pin x
//                              -O0 -g; the address sanitizer; pin unchecked
//   atmos --env=A/ x           the environment of the directory A
//   atmos --verbose x          the phases of the build, on stderr
//
// What the project almost never changes is in x.cfg, beside x.atm: its
// environments, the build directory, pkg-config, C and link flags, the
// C compiler, and the options of Atmos (atm). No environment variable
// is read.
//

#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <glob.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>

#include "atmc.h"

#ifndef ATMOS_HOME
#define ATMOS_HOME "."
#endif
#ifndef ATMOS_NAME
#define ATMOS_NAME "atmos"
#endif
#ifndef ATMOS_VERSION
#define ATMOS_VERSION "unknown"
#endif

static char* slurp (const char* path, size_t* len) {
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, ATMOS_NAME " : cannot open '%s'\n", path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = xalloc(n + 1);
    if (fread(buf, 1, n, f) != (size_t)n) {
        fprintf(stderr, ATMOS_NAME " : cannot read '%s'\n", path);
        exit(1);
    }
    fclose(f);
    buf[n] = '\0';
    *len = n;
    return buf;
}

// Dumps one token per line: LIN SEP TAG STR.
static void dump_lex (void) {
    Tk tk;
    while (lexer_token(&tk)) {
        printf("%d %d %s %s", tk.lin, tk.sep, lexer_tag(tk.tag), tk.str);
        if (tk.tag == TK_CLK) {
            printf(" %.0f", tk.clk);
        }
        printf("\n");
    }
}

// Root with `src/runtime/` and `build/`: the directory of the compiler
// itself, if the runtime is there (so that a checkout may be moved), or
// the directory where it was built (atmos-cli#31a).
static const char* home_dir (void) {
    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe)-1);
    if (n > 0) {
        exe[n] = '\0';
        char* sep = strrchr(exe, '/');
        if (sep != NULL) {
            *sep = '\0';
            char* hdr = xfmt("%s/src/runtime/atmos.h", exe);
            if (access(hdr, R_OK) == 0) {
                return xfmt("%s", exe);
            }
        }
    }
    return ATMOS_HOME;
}

// The options of Atmos (atm of a .cfg): the program and the runtime
// agree on them.
static int OPT_F32 = 0;
// pin: 0 on, 1 off, 2 unchecked
static int OPT_PIN_OFF = 0;

// --debug=<on,syms,asan,pin> (atmos-cli#35); on: OPT_DEBUG, of the coder
static int OPT_SYMS = 0;
static int OPT_ASAN = 0;
static int OPT_DBG_PIN = 0;     // pin unchecked, the user's choice for the run

// the C compiler: cc.bin of a .cfg; if given, the runtime is compiled
// with it too (the libraries of build/ are made by make with cc)
static const char* OPT_CC = "cc";
static int OPT_CC_SET = 0;

// --emit=lex|ast|c: nothing is compiled, so no pkg-config
static int OPT_NO_BUILD = 0;

// where the build is kept: `build` of x.cfg (atmos-cli#25a), or `build`
// in the current directory
static const char* OPT_BUILD = NULL;

// --verbose (atmos-cli#36): the phases of the build, on stderr
static int OPT_VERBOSE = 0;

static double now_s (void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec/1e9;
}

static void verbose (const char* phase, const char* what, double t0) {
    if (!OPT_VERBOSE) {
        return;
    }
    if (t0 < 0) {
        fprintf(stderr, ATMOS_NAME " : %-7s : %s\n", phase, what);
    } else {
        fprintf(stderr, ATMOS_NAME " : %-7s : %-30s : %.2f s\n",
            phase, what, now_s()-t0);
    }
}

// The runtime of the configuration, or NULL if it cannot be built.
static const char* runtime (const char* home, int asan) {
    char* rel = xfmt("build/libatmos%s%s%s%s%s%s.a",
        OPT_F32     ? "-f32" : "",
        OPT_INT32   ? "-i32" : "",
        OPT_TIME_MS ? "-ms"  : "",
        (OPT_PIN_OFF==1) ? "-nopin" : (OPT_PIN_OFF==2) ? "-unchecked" : "",
        OPT_THREAD  ? "-thr" : "",
        asan        ? "-asan" : "");
    char* lib = xfmt("%s/%s", home, rel);
    // only the default configuration is built in advance: another one
    // is built when a program first asks for it, with the output of the
    // build in a log, so that its warnings do not reach the output of
    // the program; the log is shown only if the build fails
    if (access(lib, R_OK) != 0) {
        char* log = xfmt("%s.log", lib);
        char* mk = xfmt("mkdir -p %s/build 2>/dev/null && "
            "make -s -C %s %s >%s 2>&1", home, home, rel, log);
        if (system(mk)!=0 || access(lib, R_OK)!=0) {
            // the log, if the directory could be written
            char* show = xfmt("[ -f %s ] && cat %s >&2", log, log);
            if (system(show) != 0) {
                // no log: the directory cannot be written
            }
            fprintf(stderr, ATMOS_NAME " : runtime not found : %s\n"
                "    build it with : make -C %s %s\n", lib, home, rel);
            return NULL;
        }
    }
    return lib;
}

///////////////////////////////////////////////////////////////////////////////
// ENVIRONMENTS: `--env=A/` reads `A/env.atm` before the program, and
// what its build needs from `A/env.cfg`, a table of data (atmos-cli#8a):
//
//   [ pkg = ["sdl2", "SDL2_image"],     ;; through pkg-config
//     cc  = [inc=["c/src"], src=["c/src/*.c"], flags=["-DX"]],
//     ld  = [lib=["c/libx.a"], dir=["lib"], flags=["-lm"]],
//     atm = [clock=:us, float=64, integer=64, pin=:on] ]
//
// The paths are relative to the directory of the environment. No code
// runs: the file is read here, as data.
///////////////////////////////////////////////////////////////////////////////

// A value of env.cfg: a string (also a tag with no colon, or a number,
// as text), or a table of entries, each with a key or not.
typedef struct CfgV {
    int    tab;
    char*  s;
    int    n;
    char** keys;
    struct CfgV** vs;
} CfgV;

static const char* CFG_PATH = NULL;
static const char* CFG_P    = NULL;
static const char* CFG_KIND = "environment";    // or "configuration"

static void cfg_err (const char* msg) {
    fprintf(stderr, ATMOS_NAME " : invalid %s : %s : %s\n",
        CFG_KIND, CFG_PATH, msg);
    exit(1);
}

// blanks and `;;` comments
static void cfg_ws (void) {
    while (1) {
        while (*CFG_P!='\0' && isspace((unsigned char)*CFG_P)) {
            CFG_P++;
        }
        if (CFG_P[0]==';' && CFG_P[1]==';') {
            while (*CFG_P!='\0' && *CFG_P!='\n') {
                CFG_P++;
            }
        } else {
            return;
        }
    }
}

static char* cfg_word (void) {
    const char* b = CFG_P;
    while (isalnum((unsigned char)*CFG_P) || *CFG_P=='_' ||
           *CFG_P=='.' || *CFG_P=='-')
    {
        CFG_P++;
    }
    if (CFG_P == b) {
        cfg_err("expected a string, a tag, a number, or a table");
    }
    return xfmt("%.*s", (int)(CFG_P-b), b);
}

static CfgV* cfg_val (void) {
    cfg_ws();
    CfgV* v = xalloc(sizeof(CfgV));
    if (*CFG_P=='"' || *CFG_P=='\'') {
        // escapes as in Atmos: \" \' \\ \n \t
        char q = *CFG_P++;
        char* buf = xalloc(strlen(CFG_P) + 1);
        size_t n = 0;
        while (*CFG_P!='\0' && *CFG_P!=q && *CFG_P!='\n') {
            if (*CFG_P == '\\') {
                char c = CFG_P[1];
                if (c=='"' || c=='\'' || c=='\\') {
                    buf[n++] = c;
                } else if (c == 'n') {
                    buf[n++] = '\n';
                } else if (c == 't') {
                    buf[n++] = '\t';
                } else {
                    cfg_err(xfmt("invalid escape in a string : \\%c", c));
                }
                CFG_P += 2;
            } else {
                buf[n++] = *CFG_P++;
            }
        }
        if (*CFG_P != q) {
            cfg_err("unterminated string");
        }
        buf[n] = '\0';
        v->s = buf;
        CFG_P++;
    } else if (*CFG_P == ':') {
        CFG_P++;
        v->s = cfg_word();
    } else if (*CFG_P == '[') {
        CFG_P++;
        v->tab = 1;
        while (1) {
            cfg_ws();
            if (*CFG_P == ']') {
                CFG_P++;
                break;
            }
            char* key = NULL;
            if (isalpha((unsigned char)*CFG_P) || *CFG_P=='_') {
                const char* save = CFG_P;
                char* w = cfg_word();
                cfg_ws();
                if (*CFG_P == '=') {
                    CFG_P++;
                    key = w;
                } else {
                    CFG_P = save;
                }
            }
            CfgV* x = cfg_val();
            v->keys = realloc(v->keys, (v->n+1) * sizeof(char*));
            v->vs   = realloc(v->vs,   (v->n+1) * sizeof(CfgV*));
            v->keys[v->n] = key;
            v->vs[v->n]   = x;
            v->n++;
            cfg_ws();
            if (*CFG_P == ',') {
                CFG_P++;
            } else if (*CFG_P != ']') {
                cfg_err("expected ',' or ']'");
            }
        }
    } else {
        v->s = cfg_word();
    }
    return v;
}

// The fields of a table must be among `ok` (a list ended by NULL).
static void cfg_fields (CfgV* t, const char* where, const char** ok) {
    if (t==NULL || !t->tab) {
        cfg_err(xfmt("expected a table : %s", where));
    }
    for (int i=0; i<t->n; i++) {
        int found = 0;
        for (int j=0; t->keys[i]!=NULL && ok[j]!=NULL; j++) {
            found = found || !strcmp(t->keys[i], ok[j]);
        }
        if (!found) {
            cfg_err(xfmt("unknown field of %s : %s", where,
                (t->keys[i] != NULL) ? t->keys[i] : "(no name)"));
        }
    }
}

static CfgV* cfg_get (CfgV* t, const char* key) {
    for (int i=0; t!=NULL && i<t->n; i++) {
        if (t->keys[i]!=NULL && !strcmp(t->keys[i],key)) {
            return t->vs[i];
        }
    }
    return NULL;
}

// The strings of a list, or none.
static int cfg_list (CfgV* l, const char* where, char*** out) {
    if (l == NULL) {
        *out = NULL;
        return 0;
    }
    if (!l->tab) {
        cfg_err(xfmt("expected a list of strings : %s", where));
    }
    *out = xalloc((l->n+1) * sizeof(char*));
    for (int i=0; i<l->n; i++) {
        if (l->keys[i]!=NULL || l->vs[i]->tab) {
            cfg_err(xfmt("expected a list of strings : %s", where));
        }
        (*out)[i] = l->vs[i]->s;
    }
    return l->n;
}

// What the environments add to the build, in the order read.
static char* ENV_CFLAGS  = "";
static char* ENV_SRCS    = "";
// the C sources of `cc.src`, one by one (ENV_SRCS has them quoted)
static char** ENV_SRCV  = NULL;
static char** ENV_SRCR  = NULL;   // the directory of the .cfg of each
static int    ENV_NSRCV = 0;
static char* ENV_LDFLAGS = "";

// An option of Atmos that an environment requires (`atm` of env.cfg):
// another value required by another environment is an error.
//
// In the `x.cfg` of a program (atmos-cli#15a), an option is a default of
// the program, and an environment that requires another value is an
// error. The user's choice for one run (`--debug=pin`, atmos-cli#35)
// overrides the program's, and is an error against an environment's.
static const char* ENV_OPT_BY[4];
static const char* ENV_OPT_VAL[4];
static int CFG_IS_PROG = 0;
static void env_opt (int i, const char* name, const char* want,
                     const char* v0, const char* v1, int* opt)
{
    if (strcmp(want,v0) && strcmp(want,v1)) {
        cfg_err(xfmt("atm.%s : expected '%s' or '%s'", name, v0, v1));
    }
    // --debug=pin: no checks, as unchecked; `off`, which has none either,
    // stays
    if (i==3 && OPT_DBG_PIN && strcmp(want,"off")) {
        if (CFG_IS_PROG) {
            *opt = !strcmp(v1, "unchecked");
            return;
        }
        if (strcmp(want,"unchecked")) {
            cfg_err(xfmt("the environment requires pin=%s : got --debug=pin", want));
        }
    }
    if (ENV_OPT_BY[i]!=NULL && strcmp(ENV_OPT_VAL[i],want)) {
        cfg_err(xfmt("the %s asks %s=%s : %s requires %s",
            CFG_IS_PROG ? "program" : "environment",
            name, want, ENV_OPT_BY[i], ENV_OPT_VAL[i]));
    }
    ENV_OPT_BY[i]  = CFG_PATH;
    ENV_OPT_VAL[i] = want;
    *opt = !strcmp(want, v1);
}

// The output of a command, with no final newline, or an error.
static char* env_run (const char* cmd, const char* what) {
    FILE* f = popen(cmd, "r");
    char buf[4096];
    size_t n = (f == NULL) ? 0 : fread(buf, 1, sizeof(buf)-1, f);
    int st = (f == NULL) ? -1 : pclose(f);
    if (st != 0) {
        cfg_err(what);
    }
    while (n>0 && isspace((unsigned char)buf[n-1])) {
        n--;
    }
    buf[n] = '\0';
    return xfmt("%s", buf);
}

// `--env=A/`: the file of the environment, and what its build needs.
// a path of env.cfg: relative to the directory, or absolute as given
static char* env_path (const char* abs, const char* x) {
    return (x[0] == '/') ? xfmt("%s", x) : xfmt("%s/%s", abs, x);
}

// Reads a file of configuration: a table of data.
static CfgV* cfg_read (const char* path, const char* shown, const char* kind) {
    size_t len;
    CFG_PATH = shown;
    CFG_KIND = kind;
    CFG_P = slurp(path, &len);
    CfgV* t = cfg_val();
    cfg_ws();
    if (*CFG_P != '\0') {
        cfg_err("expected the end of the file after the table");
    }
    return t;
}

// `atm.thread` (atmos-threads#7): `true`, or a table with `kill` (a
// positive number of milliseconds, #6.6.1), which also turns threads on. Only in the `.cfg` of a program:
// an environment does not require threads.
static void cfg_thread (CfgV* v, int prog) {
    static const char* THR[] = { "kill", NULL };
    if (!prog) {
        cfg_err("atm.thread : only in the configuration of a program");
    }
    if (!v->tab) {
        if (strcmp(v->s, "true")) {
            cfg_err("atm.thread : expected true or a table");
        }
        OPT_THREAD = 1;
        return;
    }
    cfg_fields(v, "atm.thread", THR);
    OPT_THREAD = 1;
    CfgV* k = cfg_get(v, "kill");
    if (k != NULL) {
        const char* s = k->tab ? "" : k->s;
        long n = 0;
        int ok = (*s != '\0');
        for (const char* c=s; ok && *c!='\0'; c++) {
            ok = isdigit((unsigned char)*c) && (n = n*10 + (*c-'0')) <= 3600000;
        }
        if (!ok || n == 0) {
            cfg_err("atm.thread.kill : expected milliseconds, from 1 to 3600000");
        }
        OPT_THREAD_KILL = (int) n;
    }
}

// What a table of configuration adds to the build: `abs` is its
// directory, for its paths. With `prog`, the `x.cfg` of a program, which
// may also name its environments (`env`).
static void cfg_apply (CfgV* t, const char* abs, int prog) {
    static const char* TOP[]  = { "pkg", "cc", "ld", "atm", NULL };
    static const char* TOPX[] = { "env", "build", "pkg", "cc", "ld", "atm", NULL };
    static const char* CC[]  = { "inc", "src", "flags", "bin", NULL };
    static const char* LD[]  = { "lib", "dir", "flags", NULL };
    static const char* ATM[] = { "clock", "float", "integer", "pin", "thread", NULL };
    cfg_fields(t, "the table", prog ? TOPX : TOP);

    // the directory of the build (atmos-cli#25a), relative to the .cfg
    CfgV* b = prog ? cfg_get(t, "build") : NULL;
    if (b != NULL) {
        if (b->tab) {
            cfg_err("build : expected a value");
        }
        OPT_BUILD = env_path(abs, b->s);
    }

    char** xs;
    char* pkg_libs = "";
    int n = cfg_list(cfg_get(t,"pkg"), "pkg", &xs);
    if (n>0 && !OPT_NO_BUILD) {     // nothing is compiled: not needed
        char* names = xfmt("%s", "");
        for (int i=0; i<n; i++) {
            if (system(xfmt("pkg-config --exists '%s' 2>/dev/null", xs[i])) != 0) {
                cfg_err(xfmt("pkg : package not found : %s", xs[i]));
            }
            names = xfmt("%s '%s'", names, xs[i]);
        }
        ENV_CFLAGS  = xfmt("%s %s", ENV_CFLAGS,
            env_run(xfmt("pkg-config --cflags%s", names), "pkg : pkg-config failed"));
        // after the libraries of the environment, which may need them
        pkg_libs = env_run(xfmt("pkg-config --libs%s", names), "pkg : pkg-config failed");
    }

    CfgV* cc = cfg_get(t, "cc");
    if (cc != NULL) {
        cfg_fields(cc, "cc", CC);
        n = cfg_list(cfg_get(cc,"inc"), "cc.inc", &xs);
        for (int i=0; i<n; i++) {
            ENV_CFLAGS = xfmt("%s '-I%s'", ENV_CFLAGS, env_path(abs,xs[i]));
        }
        n = cfg_list(cfg_get(cc,"src"), "cc.src", &xs);
        for (int i=0; i<n; i++) {
            glob_t g;
            if (glob(env_path(abs,xs[i]), 0, NULL, &g) != 0) {
                cfg_err(xfmt("cc.src : no file : %s", xs[i]));
            }
            for (size_t j=0; j<g.gl_pathc; j++) {
                ENV_SRCS = xfmt("%s '%s'", ENV_SRCS, g.gl_pathv[j]);
                ENV_SRCV = realloc(ENV_SRCV, (ENV_NSRCV+1) * sizeof(char*));
                ENV_SRCR = realloc(ENV_SRCR, (ENV_NSRCV+1) * sizeof(char*));
                ENV_SRCR[ENV_NSRCV] = xfmt("%s", abs);
                ENV_SRCV[ENV_NSRCV++] = xfmt("%s", g.gl_pathv[j]);
            }
            globfree(&g);
        }
        n = cfg_list(cfg_get(cc,"flags"), "cc.flags", &xs);
        for (int i=0; i<n; i++) {
            ENV_CFLAGS = xfmt("%s %s", ENV_CFLAGS, xs[i]);
        }
        CfgV* bin = cfg_get(cc, "bin");
        if (bin != NULL) {
            if (bin->tab) {
                cfg_err("cc.bin : expected a value");
            }
            OPT_CC = bin->s;    // the last one wins
            OPT_CC_SET = 1;
        }
    }

    CfgV* ld = cfg_get(t, "ld");
    if (ld != NULL) {
        cfg_fields(ld, "ld", LD);
        n = cfg_list(cfg_get(ld,"lib"), "ld.lib", &xs);
        for (int i=0; i<n; i++) {
            ENV_LDFLAGS = xfmt("%s '%s'", ENV_LDFLAGS, env_path(abs,xs[i]));
        }
        n = cfg_list(cfg_get(ld,"dir"), "ld.dir", &xs);
        for (int i=0; i<n; i++) {
            char* d = env_path(abs, xs[i]);
            ENV_LDFLAGS = xfmt("%s '-L%s' '-Wl,-rpath,%s'", ENV_LDFLAGS, d, d);
        }
        n = cfg_list(cfg_get(ld,"flags"), "ld.flags", &xs);
        for (int i=0; i<n; i++) {
            ENV_LDFLAGS = xfmt("%s %s", ENV_LDFLAGS, xs[i]);
        }
    }
    ENV_LDFLAGS = xfmt("%s %s", ENV_LDFLAGS, pkg_libs);

    CfgV* a = cfg_get(t, "atm");
    if (a != NULL) {
        cfg_fields(a, "atm", ATM);
        for (int i=0; i<a->n; i++) {
            if (a->keys[i]!=NULL && !strcmp(a->keys[i], "thread")) {
                cfg_thread(a->vs[i], prog);
                continue;
            }
            if (a->vs[i]->tab) {
                cfg_err(xfmt("atm.%s : expected a value", a->keys[i]));
            }
            const char* k = a->keys[i];
            const char* v = a->vs[i]->s;
            if (!strcmp(k, "clock")) {
                env_opt(0, "clock", v, "us", "ms", &OPT_TIME_MS);
            } else if (!strcmp(k, "float")) {
                env_opt(1, "float", v, "64", "32", &OPT_F32);
            } else if (!strcmp(k, "integer")) {
                env_opt(2, "integer", v, "64", "32", &OPT_INT32);
            } else {
                // -1: env_opt kept the user's choice (ATMOS_PIN), which
                // stays (sdl-flare)
                int pin = -1;
                if (!strcmp(v, "unchecked")) {
                    env_opt(3, "pin", v, "on", "unchecked", &pin);
                    if (pin != -1) {
                        OPT_PIN_OFF = pin ? 2 : 0;
                    }
                } else {
                    env_opt(3, "pin", v, "on", "off", &pin);
                    if (pin != -1) {
                        OPT_PIN_OFF = pin ? 1 : 0;
                    }
                }
            }
        }
    }
}


// `clock`, a reserved name, is the clock that comes with Atmos
// (atmos-envs#17d): primary only, so valid only as the first
// environment. Alone, it is the implicit clock; followed by others, it is
// read as the environment `src/env/clock/` of the home of Atmos.
static int ENV_SEEN  = 0;   // the environments given so far
static int ENV_CLOCK = 0;   // the first is `clock`

static void env_dir_ (const char* arg);

static void env_dir (const char* arg) {
    int first = (ENV_SEEN++ == 0);
    if (!strcmp(arg, "clock")) {
        if (!first) {
            fprintf(stderr, ATMOS_NAME " : invalid environment : clock : "
                "must be the first (primary only)\n");
            exit(1);
        }
        ENV_CLOCK = 1;
        return;
    }
    if (ENV_CLOCK == 1) {
        ENV_CLOCK = 2;      // read now, before this one
        env_dir_(xfmt("%s/src/env/clock/", home_dir()));
    }
    env_dir_(arg);
}

static void env_dir_ (const char* arg) {
    char* abs = realpath(arg, NULL);
    if (abs == NULL) {
        fprintf(stderr, ATMOS_NAME " : invalid environment : %s : %s\n",
            arg, strerror(errno));
        exit(1);
    }
    char* atm = xfmt("%s/env.atm", abs);
    if (access(atm, R_OK) != 0) {
        fprintf(stderr, ATMOS_NAME " : invalid environment : %s : "
            "expected the file env.atm\n", arg);
        exit(1);
    }
    if (OPT_NENVS == 16) {
        fprintf(stderr, ATMOS_NAME " : too many environments\n");
        exit(1);
    }
    // the path as given, so that an error names it as the user wrote it
    const char* sep = (arg[0]!='\0' && arg[strlen(arg)-1]=='/') ? "" : "/";
    OPT_ENVS[OPT_NENVS++] = xfmt("%s%senv.atm", arg, sep);

    char* cfg = xfmt("%s/env.cfg", abs);
    if (access(cfg, R_OK) != 0) {
        return;     // an environment of Atmos only
    }
    CfgV* t = cfg_read(cfg, xfmt("%s%senv.cfg", arg, sep), "environment");
    CFG_IS_PROG = 0;
    cfg_apply(t, abs, 0);
}

// `atmos x` (or `atmos x.atm`): the program `x.atm`, and, if present,
// what its build needs from `x.cfg`, beside it (atmos-cli#15a): the
// format of env.cfg, and `env`, the directories of its environments,
// which any `--env` replaces as a whole (atmos-cli#43a). Its paths are
// relative to its directory. With `--cfg=<file>`, that file in place of
// `x.cfg`, which is not read (atmos-cli#42b).
// Returns the file of the program.
static const char* prog_cfg (const char* inp, const char* cfgf, const char** envs, int nenvs) {
    size_t n = strlen(inp);
    int has_ext = (n>4 && !strcmp(inp+n-4, ".atm"));
    // `x.atm` first: `x` may be the executable of an earlier build
    // (atmos-cli#37)
    if (!has_ext) {
        char* with = xfmt("%s.atm", inp);
        if (access(with, R_OK) == 0) {
            inp = with;
            n += 4;
            has_ext = 1;
        }
    }
    CfgV* t = NULL;
    char* abs = NULL;
    char* dir = NULL;      // the directory as given, for the paths shown
    const char* cfg = NULL;
    if (cfgf != NULL) {
        if (access(cfgf, R_OK) != 0) {
            fprintf(stderr, ATMOS_NAME " : invalid option : --cfg=%s : file not found\n", cfgf);
            exit(1);
        }
        cfg = cfgf;
    } else if (has_ext) {
        char* c = xfmt("%.*s.cfg", (int)(n-4), inp);
        if (access(c, R_OK) == 0) {
            cfg = c;
        }
    }
    if (cfg != NULL) {
        t = cfg_read(cfg, cfg, "configuration");
        const char* sl = strrchr(cfg, '/');
        dir = (sl == NULL) ? xfmt("%s", "") : xfmt("%.*s", (int)(sl-cfg+1), cfg);
        abs = realpath((dir[0]=='\0') ? "." : dir, NULL);
    }
    if (t != NULL) {
        char** xs;
        int m = cfg_list(cfg_get(t,"env"), "env", &xs);
        const char* path = CFG_PATH;
        for (int i=0; nenvs==0 && i<m; i++) {
            env_dir((xs[i][0]=='/') ? xs[i] : xfmt("%s%s", dir, xs[i]));
        }
        for (int i=0; i<nenvs; i++) {
            env_dir(envs[i]);
        }
        CFG_PATH = path;
        CFG_KIND = "configuration";
        CFG_IS_PROG = 1;
        cfg_apply(t, abs, 1);
    } else {
        for (int i=0; i<nenvs; i++) {
            env_dir(envs[i]);
        }
    }
    return inp;
}

// The C compiler with its flags: -O1; those of the .cfg files (env.cfg, then x.cfg), so
// that a `-O` of a .cfg wins; then those of --debug=syms, last.
// Three classes of diagnostics, which are errors of type in the C of a
// prelude or of a native, stop the build: gcc 14 and clang already have
// most of them as errors. The other warnings show. They come before the
// flags of the .cfg, which may turn a class off (from doom, 2026-12-24).
#define CC_ERRS "-Werror=incompatible-pointer-types " \
                "-Werror=implicit-function-declaration " \
                "-Werror=int-conversion"
// The C that is not of a .atm (`cc.src`, and the runtime) has no
// diagnostics: it may be of third parties.
#define CC_QUIET "-w"
static const char* cc_flags (const char* home, int asan) {
    char* r = xfmt("%s -O1 " CC_ERRS " %s %s %s %s %s %s %s %s -I%s/src/runtime",
        OPT_CC,
        ENV_CFLAGS,
        asan ? "-fsanitize=address -fno-omit-frame-pointer -g" : "",
        OPT_F32     ? "-DATM_FLOAT_32" : "",
        OPT_INT32   ? "-DATM_INTEGER_32"     : "",
        OPT_TIME_MS ? "-DATM_CLOCK_MS"    : "",
        (OPT_PIN_OFF==1) ? "-DATM_PIN_OFF" : (OPT_PIN_OFF==2) ? "-DATM_PIN_UNCHECKED" : "",
        OPT_THREAD  ? "-DATM_THREAD -pthread" : "",
        OPT_SYMS ? "-O0 -g" : "",
        home);
    // one space between the words, for --verbose
    char* o = r;
    for (char* c=r; *c!='\0'; c++) {
        if (*c!=' ' || (o>r && o[-1]!=' ')) {
            *o++ = *c;
        }
    }
    *o = '\0';
    return r;
}

static const char* env_objs (const char* cc);

///////////////////////////////////////////////////////////////////////////////
// A program with modules (`import`): one C unit per module, each
// compiled to an object that is kept in a cache, so that only the units
// whose C changed are compiled again, at the same time.
///////////////////////////////////////////////////////////////////////////////


// The file has exactly the text.
static int file_is (const char* path, const char* txt) {
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    size_t n = strlen(txt);
    char* buf = xalloc(n + 2);
    size_t m = fread(buf, 1, n+1, f);
    fclose(f);
    return m==n && !memcmp(buf,txt,n);
}

// Writes the file aside and renames it, so that another build never
// reads half of it.
static int file_put (const char* path, const char* txt) {
    char* tmp = xfmt("%s.%d", path, (int)getpid());
    FILE* f = fopen(tmp, "w");
    if (f == NULL) {
        return 0;
    }
    fputs(txt, f);
    fclose(f);
    return rename(tmp, path) == 0;
}

// The directory of the build, or NULL if it cannot be written (then
// nothing is kept). Each way of compiling (the command of the C
// compiler, and the test blocks, which change the C) has a directory
// of its own inside it, named by a hash, with the command in the file
// `cmd`: a build with other flags does not take the place of this one.
static const char* cache_dir (const char* base, const char* cc) {
    const char* cmd = xfmt("%s%s", cc, OPT_TEST ? " (--test)" : "");
    unsigned int h = 2166136261u;
    for (const char* c=cmd; *c!='\0'; c++) {
        h = (h ^ (unsigned char)*c) * 16777619u;
    }
    const char* dir = xfmt("%s/%08x", base, h);
    if (system(xfmt("mkdir -p '%s' 2>/dev/null", dir))!=0 ||
        access(dir, W_OK)!=0)
    {
        return NULL;
    }
    const char* file = xfmt("%s/cmd", dir);
    if (!file_is(file, cmd)) {
        file_put(file, cmd);
    }
    return dir;
}

static const char* build_dir (const char* cc) {
    return cache_dir((OPT_BUILD != NULL) ? OPT_BUILD : "build", cc);
}

// The name of the files of the program itself in the build: its path,
// as the name of a module, so that two programs of a directory do not
// take the place of each other.
static const char* main_name (const char* inp) {
    char* name = xfmt("%s", inp);
    for (char* c=name; *c!='\0'; c++) {
        if (!isalnum((unsigned char)*c)) {
            *c = '_';
        }
    }
    return name;
}

static int mtime (const char* path, struct timespec* t) {
    struct stat st;
    if (stat(path, &st) != 0) {
        return 0;
    }
    *t = st.st_mtim;
    return 1;
}

// An object of the build is good if no file that its C included (the
// list that the C compiler left in `dep`, in the format of make) is
// newer than it. The C itself is not checked here: it comes first in
// the list.
static int cache_ok (const char* obj, const char* dep) {
    struct timespec to;
    if (!mtime(obj, &to)) {
        return 0;
    }
    FILE* f = fopen(dep, "r");
    if (f == NULL) {
        return 0;
    }
    int ok = 1;
    int n = 0;
    char w[4096];
    while (ok && fscanf(f, "%4095s", w)==1) {
        // the continuations, the target, and the C itself, which comes
        // first and was in a temporary directory
        if (!strcmp(w,"\\") || n++<2) {
            continue;
        }
        struct timespec td;
        ok = mtime(w, &td) && (td.tv_sec < to.tv_sec ||
            (td.tv_sec==to.tv_sec && td.tv_nsec<=to.tv_nsec));
    }
    fclose(f);
    return ok;
}

// Runs the commands, at most as many at the same time as there are
// processors. Returns 0 if all succeed.
static int run_all (char** cmds, int n) {
    long max = sysconf(_SC_NPROCESSORS_ONLN);
    if (max < 1) {
        max = 1;
    }
    int fail = 0;
    int live = 0;
    int i = 0;
    while (i<n || live>0) {
        if (i<n && live<max && !fail) {
            pid_t pid = fork();
            if (pid == 0) {
                execl("/bin/sh", "sh", "-c", cmds[i], (char*)NULL);
                _exit(127);
            }
            if (pid < 0) {
                fail = 1;
            } else {
                live++;
            }
            i++;
        } else if (live > 0) {
            int status = 0;
            if (wait(&status) > 0) {
                live--;
                fail = fail || !WIFEXITED(status) || WEXITSTATUS(status)!=0;
            }
        } else {
            break;
        }
    }
    return fail;
}

// The objects of the C sources of the environments (`cc.src`), as a
// list for the link, or NULL on a failure. Each one is kept in the
// directory of the build, under `env/` and its path, and compiled
// again only if the source, or a file that it includes, is newer
// (atmos#56: an environment has no Makefile, so its C is built here,
// once). If the directory cannot be written, the sources themselves go
// to the link, as before.
static const char* env_objs (const char* cc) {
    if (ENV_NSRCV == 0) {
        return "";
    }
    // where the build of the program goes (--build, or the current
    // directory): with --build, or when the directory of an environment
    // cannot be written
    const char* here = NULL;
    int here_ok = 0;
    char** cmds = xalloc(ENV_NSRCV * sizeof(char*));
    int ncmds = 0;
    char* objs = xfmt("%s", "");
    for (int i=0; i<ENV_NSRCV; i++) {
        const char* src = ENV_SRCV[i];
        // in the directory of its environment, so that every program
        // of it shares one build, unless the user gave --build
        const char* dir = (OPT_BUILD != NULL) ? NULL :
            cache_dir(xfmt("%s/build", ENV_SRCR[i]), cc);
        if (dir == NULL) {
            if (!here_ok) {
                here = build_dir(cc);
                here_ok = 1;
            }
            dir = here;
        }
        if (dir == NULL) {
            // nothing is kept: the sources go to the link
            return xfmt("%s %s", CC_QUIET, ENV_SRCS);
        }
        dir = xfmt("%s/env", dir);
        if (system(xfmt("mkdir -p '%s' 2>/dev/null", dir)) != 0) {
            return NULL;
        }
        char* real = realpath(src, NULL);
        char* name = xfmt("%s", (real != NULL) ? real : src);
        free(real);
        for (char* c=name; *c!='\0'; c++) {
            if (!isalnum((unsigned char)*c)) {
                *c = '_';
            }
        }
        char* obj = xfmt("%s/%s.o", dir, name);
        char* dep = xfmt("%s/%s.d", dir, name);
        objs = xfmt("%s '%s'", objs, obj);
        struct timespec ts, to;
        if (mtime(src,&ts) && mtime(obj,&to) &&
            (ts.tv_sec < to.tv_sec ||
             (ts.tv_sec==to.tv_sec && ts.tv_nsec<=to.tv_nsec)) &&
            cache_ok(obj,dep))
        {
            continue;
        }
        cmds[ncmds++] = xfmt(
            "%s " CC_QUIET " -MD -MF '%s.%d' -c '%s' -o '%s.%d' && "
            "mv '%s.%d' '%s' && mv '%s.%d' '%s'",
            cc, dep, (int)getpid(), src, obj, (int)getpid(),
            dep, (int)getpid(), dep, obj, (int)getpid(), obj);
    }
    if (run_all(cmds, ncmds) != 0) {
        return NULL;
    }
    return objs;
}

// The runtime compiled with cc.bin, as objects (no archiver is needed)
// in `dir`/rt: each source of src/runtime is compiled again only if it,
// or a file that it includes, is newer than its object. Returns the
// list for the link, or NULL on a failure.
static const char* runtime_objs (const char* home, const char* cc, const char* dir) {
    glob_t g;
    if (glob(xfmt("%s/src/runtime/*.c", home), 0, NULL, &g) != 0) {
        fprintf(stderr, ATMOS_NAME " : runtime not found : %s/src/runtime\n", home);
        return NULL;
    }
    const char* rt = xfmt("%s/rt", dir);
    if (system(xfmt("mkdir -p '%s' 2>/dev/null", rt)) != 0) {
        globfree(&g);
        return NULL;
    }
    char** cmds = xalloc(g.gl_pathc * sizeof(char*));
    int ncmds = 0;
    char* objs = xfmt("%s", "");
    for (size_t i=0; i<g.gl_pathc; i++) {
        const char* src = g.gl_pathv[i];
        const char* b = strrchr(src, '/') + 1;
        char* obj = xfmt("%s/%.*s.o", rt, (int)(strlen(b)-2), b);
        char* dep = xfmt("%s/%.*s.d", rt, (int)(strlen(b)-2), b);
        objs = xfmt("%s '%s'", objs, obj);
        struct timespec ts, to;
        if (mtime(src,&ts) && mtime(obj,&to) &&
            (ts.tv_sec < to.tv_sec ||
             (ts.tv_sec==to.tv_sec && ts.tv_nsec<=to.tv_nsec)) &&
            cache_ok(obj,dep))
        {
            continue;
        }
        cmds[ncmds++] = xfmt(
            "%s " CC_QUIET " -MD -MF '%s.%d' -c '%s' -o '%s.%d' && "
            "mv '%s.%d' '%s' && mv '%s.%d' '%s'",
            cc, dep, (int)getpid(), src, obj, (int)getpid(),
            dep, (int)getpid(), dep, obj, (int)getpid(), obj);
    }
    globfree(&g);
    double t0 = now_s();
    if (run_all(cmds, ncmds) != 0) {
        fprintf(stderr, ATMOS_NAME " : the runtime failed to compile with %s\n", OPT_CC);
        return NULL;
    }
    if (ncmds > 0) {
        verbose("cc", xfmt("runtime : %d compiled", ncmds), t0);
    }
    return objs;
}

// Builds the C units into an executable, `exe`, or, if NULL, one in the
// directory of the build, which is returned in `*out`. The C and the
// object of each unit stay in the directory of the build, under the name
// of its module: a unit is compiled again only if its C changed, or a
// file that its C includes. A directory of the build that cannot be
// written is an error (atmos-cli#31a).
static int build_units_x (CUnit* us, int n, const char* inp, const char* exe,
                          const char** out, const char* cc, const char* dir);

static int build_units (CUnit* us, int n, const char* inp, const char* exe,
                        const char** out)
{
    const char* home = home_dir();
    const char* cc = cc_flags(home, OPT_ASAN);
    const char* dir = build_dir(cc);
    if (dir == NULL) {
        fprintf(stderr, ATMOS_NAME " : cannot write the build directory '%s'\n",
            (OPT_BUILD != NULL) ? OPT_BUILD : "build");
        return 1;
    }
    // Two builds in one directory at the same time would share its files:
    // one could remove or replace an object that the other is about to
    // link (pico-1oom). The build, from the first check of the cache to
    // the link, holds a lock on the directory, and waits for the other.
    int fd = open(xfmt("%s/lock", dir), O_CREAT|O_RDWR, 0644);
    if (fd >= 0) {
        while (flock(fd, LOCK_EX)!=0 && errno==EINTR) {
        }
    }
    int ret = build_units_x(us, n, inp, exe, out, cc, dir);
    if (fd >= 0) {
        close(fd);      // releases the lock
    }
    return ret;
}

static int build_units_x (CUnit* us, int n, const char* inp, const char* exe,
                          const char** out, const char* cc, const char* dir)
{
    const char* home = home_dir();
    // with cc.bin, the runtime is compiled by it (atmos-cli#40a); else,
    // the library that make builds with cc
    const char* lib = OPT_CC_SET ? runtime_objs(home, cc, dir)
                                 : runtime(home, OPT_ASAN);
    if (lib == NULL) {
        return 1;
    }
    int direct = (exe != NULL);     // --emit=exe: linked in place
    if (exe == NULL) {
        exe = xfmt("%s/%s", dir, main_name(inp));
    }
    *out = exe;

    double t0 = now_s();
    char** cmds = xalloc(n * sizeof(char*));
    int ncmds = 0;
    char* objs = xfmt("%s", "");
    for (int i=0; i<n; i++) {
        const char* name = (i == 0) ? main_name(inp) : us[i].name;
        char* src = xfmt("%s/%s.c", dir, name);
        char* obj = xfmt("%s/%s.o", dir, name);
        char* dep = xfmt("%s/%s.d", dir, name);
        objs = xfmt("%s %s", objs, obj);
        if (file_is(src,us[i].c) && cache_ok(obj,dep)) {
            continue;
        }
        unlink(obj);
        if (!file_put(src,us[i].c)) {
            fprintf(stderr, ATMOS_NAME " : cannot write '%s'\n", src);
            return 1;
        }
        cmds[ncmds++] = xfmt(
            "%s -MD -MF %s.%d -c %s -o %s.%d && "
            "mv %s.%d %s && mv %s.%d %s",
            cc, dep, (int)getpid(), src, obj, (int)getpid(),
            dep, (int)getpid(), dep, obj, (int)getpid(), obj);
        if (OPT_VERBOSE) {
            verbose("cc", xfmt("%s -c %s", cc, src), -1);
        }
    }
    int ret = run_all(cmds, ncmds);
    verbose("cc", xfmt("%d compiled, %d from %s", ncmds, n-ncmds,
        (OPT_BUILD != NULL) ? OPT_BUILD : "build/"), t0);
    const char* eo = (ret == 0) ? env_objs(cc) : "";
    if (eo == NULL) {
        ret = 1;
    }
    if (ret == 0) {
        // linked aside and renamed, so that a program that runs the same
        // executable at the same time is not disturbed
        t0 = now_s();
        // the executable of --emit=exe is linked in place: a linker such
        // as emcc names its side files after it (x.js, x.wasm)
        const char* cmd = direct ?
            xfmt("%s%s %s %s -lm %s -o '%s'",
                cc, objs, eo, lib, ENV_LDFLAGS, exe) :
            xfmt("%s%s %s %s -lm %s -o '%s.%d' && mv '%s.%d' '%s'",
                cc, objs, eo, lib, ENV_LDFLAGS,
                exe, (int)getpid(), exe, (int)getpid(), exe);
        ret = system(cmd);
        verbose("link", exe, t0);
    }
    return ret;
}

static const char* USAGE =
    "Usage: " ATMOS_NAME " [<options>] <program> [--] [<args>] ...\n"
    "       " ATMOS_NAME " --help | --version\n"
    "\n"
    "The program is x.atm, or x. It is built in build/ and runs with the\n"
    "arguments. What its build always needs is in x.cfg, beside it: its\n"
    "environments (env), the build directory (build), and pkg, cc, ld, atm.\n"
    "\n"
    "Options:\n"
    "   --test              Enable the test blocks.\n"
    "   --emit=<what>[:<path>]\n"
    "                       Stop and give one result instead of running:\n"
    "                       exe (default path ./x), c (one .c per module in\n"
    "                       the directory <path>, or the standard output),\n"
    "                       lex or ast (the tokens or the tree).\n"
    "   --debug=<list>      on (_G.DEBUG is true), syms (-O0 -g), asan\n"
    "                       (the address sanitizer), pin (pin unchecked),\n"
    "                       separated by commas.\n"
    "   --cfg=<file>        The configuration of the build, in place of\n"
    "                       x.cfg beside the program.\n"
    "   --env=<dir>         An environment: <dir>/env.atm first, and what\n"
    "                       <dir>/env.cfg says the build needs (repeatable:\n"
    "                       the first is the primary; `clock`, the clock of\n"
    "                       Atmos, may only be the first; replaces the env\n"
    "                       of the .cfg of the program).\n"
    "   --verbose           Show the phases of the build, on stderr.\n"
    "   --help              Show this text.\n"
    "   --version           Show the version.\n"
    "   --                  The end of the options.\n";

static void usage (void) {
    fputs(USAGE, stderr);
    exit(1);
}

static void bad_opt (const char* opt, const char* msg) {
    fprintf(stderr, ATMOS_NAME " : invalid option : %s : %s\n", opt, msg);
    exit(1);
}

// --debug=<on,syms,asan,pin>: a value is required (atmos-cli#35c)
static void opt_debug (const char* arg, const char* v) {
    if (*v == '\0') {
        bad_opt(arg, "expected on, syms, asan, or pin");
    }
    char* l = xfmt("%s", v);
    for (char* w=strtok(l,","); w!=NULL; w=strtok(NULL,",")) {
        if (!strcmp(w,"on")) {
            OPT_DEBUG = 1;
            OPT_AUDIT = 1;
        } else if (!strcmp(w,"syms")) {
            OPT_SYMS = 1;
            OPT_AUDIT = 1;
        } else if (!strcmp(w,"asan")) {
            OPT_ASAN = 1;
            OPT_AUDIT = 1;
        } else if (!strcmp(w,"pin")) {
            OPT_DBG_PIN = 1;
            OPT_PIN_OFF = 2;
        } else {
            bad_opt(arg, xfmt("unknown '%s' : expected on, syms, asan, or pin", w));
        }
    }
}

// Writes a file per unit in the directory, and prints their paths.
static int emit_c (CUnit* us, int n, const char* dir) {
    if (system(xfmt("mkdir -p '%s'", dir)) != 0) {
        fprintf(stderr, ATMOS_NAME " : cannot create '%s'\n", dir);
        return 1;
    }
    for (int j=0; j<n; j++) {
        char* path = xfmt("%s/%s.c", dir, us[j].name);
        FILE* f = fopen(path, "w");
        if (f == NULL) {
            fprintf(stderr, ATMOS_NAME " : cannot write '%s'\n", path);
            return 1;
        }
        fputs(us[j].c, f);
        fclose(f);
        printf("%s\n", path);
    }
    return 0;
}

int main (int argc, char** argv) {
    // --emit (atmos-cli#34): 0 runs, else what to stop at, and where
    enum { RUN, LEX, AST, C, EXE } emit = RUN;
    const char* out = NULL;
    const char* inp = NULL;
    const char* envs[16];
    int nenvs = 0;
    const char* cfgf = NULL;     // --cfg=<file> (atmos-cli#42b)
    int i = 1;
    for (; i<argc && inp==NULL; i++) {
        const char* a = argv[i];
        if (!strcmp(a, "--help")) {
            fputs(USAGE, stdout);
            return 0;
        } else if (!strcmp(a, "--version")) {
            printf(ATMOS_NAME " " ATMOS_VERSION "\n");
            return 0;
        } else if (!strcmp(a, "--")) {
            if (i+1 < argc) {
                inp = argv[++i];
            }
        } else if (!strcmp(a, "--test")) {
            OPT_TEST = 1;
        } else if (!strcmp(a, "--verbose")) {
            OPT_VERBOSE = 1;
        } else if (!strncmp(a, "--debug=", 8)) {
            opt_debug(a, a+8);
        } else if (!strcmp(a, "--debug")) {
            opt_debug(a, "");
        } else if (!strncmp(a, "--emit=", 7)) {
            char* v = xfmt("%s", a+7);
            char* c = strchr(v, ':');
            if (c != NULL) {
                *c = '\0';
                out = c + 1;
                if (*out == '\0') {
                    bad_opt(a, "expected a path after ':'");
                }
            }
            if (!strcmp(v,"lex")) {
                emit = LEX;
            } else if (!strcmp(v,"ast")) {
                emit = AST;
            } else if (!strcmp(v,"c")) {
                emit = C;
            } else if (!strcmp(v,"exe")) {
                emit = EXE;
            } else {
                bad_opt(a, "expected lex, ast, c, or exe");
            }
        } else if (!strcmp(a, "--emit")) {
            bad_opt(a, "expected lex, ast, c, or exe");
        } else if (!strncmp(a, "--cfg=", 6) && a[6]!='\0') {
            if (cfgf != NULL) {
                bad_opt(a, "given twice");
            }
            cfgf = a + 6;
        } else if (!strcmp(a, "--cfg") || !strcmp(a, "--cfg=")) {
            bad_opt(a, "expected a file");
        } else if (!strncmp(a, "--env=", 6) && a[6]!='\0') {
            if (nenvs == 16) {
                fprintf(stderr, ATMOS_NAME " : too many environments\n");
                return 1;
            }
            envs[nenvs++] = a + 6;
        } else if (a[0] == '-') {
            bad_opt(a, "unknown (see " ATMOS_NAME " --help)");
        } else {
            inp = a;
        }
    }
    if (inp == NULL) {
        usage();
    }
    // the arguments of the program: what follows it, after an optional --
    if (i<argc && !strcmp(argv[i],"--")) {
        argv[i] = argv[i-1];
        i++;
    }

    OPT_NO_BUILD = (emit==LEX || emit==AST || emit==C);
    double t0 = now_s();
    inp = prog_cfg(inp, cfgf, envs, nenvs);

    size_t len;
    char* src = slurp(inp, &len);
    lexer_init(inp, src, len);

    FILE* to = stdout;
    if (out!=NULL && (emit==LEX || emit==AST)) {
        to = freopen(out, "w", stdout);
        if (to == NULL) {
            fprintf(stderr, ATMOS_NAME " : cannot write '%s'\n", out);
            return 1;
        }
    }

    if (emit == LEX) {
        dump_lex();
        return 0;
    }

    Expr* prog = parser_main();
    verbose("read", inp, t0);

    if (emit == AST) {
        for (int j=0; j<prog->u.block.es.n; j++) {
            ast_dump(prog->u.block.es.v[j]);
            printf("\n");
        }
        return 0;
    }

    t0 = now_s();
    int nglobals;
    resolver_main(prog, &nglobals);
    labels_main(prog);
    resolver_fields();
    verbose("resolve", "", t0);

    t0 = now_s();
    CUnit* units;
    int nunits = coder_main(prog, &units);
    verbose("c", xfmt("%d unit%s", nunits, (nunits==1) ? "" : "s"), t0);

    if (emit == C) {
        // to the standard output, or one file per unit in the directory,
        // whose paths are printed (what another build needs)
        if (out == NULL) {
            if (nunits > 1) {
                fprintf(stderr, ATMOS_NAME " : a program with modules has "
                    "one C file per module : give a directory, as --emit=c:<dir>\n");
                return 1;
            }
            fputs(units[0].c, stdout);
            return 0;
        }
        return emit_c(units, nunits, out);
    }

    if (emit==EXE && out==NULL) {
        // ./x for x.atm
        const char* b = strrchr(inp, '/');
        b = (b == NULL) ? inp : b+1;
        size_t n = strlen(b);
        out = xfmt("./%.*s", (int)((n>4 && !strcmp(b+n-4,".atm")) ? n-4 : n), b);
    }

    if (out != NULL) {
        // the directory of the executable
        const char* sl = strrchr(out, '/');
        if (sl!=NULL && sl!=out &&
            system(xfmt("mkdir -p '%.*s'", (int)(sl-out), out))!=0)
        {
            fprintf(stderr, ATMOS_NAME " : cannot create the directory of '%s'\n", out);
            return 1;
        }
    }
    const char* xfile = NULL;
    int ret = build_units(units, nunits, inp, out, &xfile);
    if (ret != 0) {
        fprintf(stderr, ATMOS_NAME " : C compilation failed\n");
        return 1;
    }
    if (emit == EXE) {
        return 0;
    }

    // runs the program with the remaining arguments
    verbose("run", xfile, -1);
    fflush(stderr);
    argv[i-1] = (char*)xfile;
    execv(xfile, &argv[i-1]);
    fprintf(stderr, ATMOS_NAME " : cannot run %s : %s\n", xfile, strerror(errno));
    return (errno==ENOENT) ? 127 : 126;
}
