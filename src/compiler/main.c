// Atmos compiler: command line.
//
//   atmos f.atm [args]     compiles, builds, and runs
//   atmos -c f.atm         emits C only (to stdout)
//   atmos -c -o dir f.atm  emits C only, one file per module in `dir`
//   atmos -o out f.atm     builds only
//   atmos -t f.atm         enables `test` blocks
//   atmos -e env.atm f.atm includes the file of an environment before
//                          the program
//   atmos --env=A/ f.atm   the environment of the directory A: A/env.atm
//                          before the program, and what its build needs
//                          from A/env.cfg (repeatable: the first is the
//                          primary)
//
// A compiler dedicated to an environment (`make env`, as `atmos-pico`)
// is this same program built with the file of the environment, and the
// flags that it needs, as defaults: ATMOS_ENV, ATMOS_ENV_CFLAGS,
// ATMOS_ENV_LDFLAGS, and ATMOS_NAME.
//
// Environment:
//   ATMOS_HOME     root with `src/runtime/` and `build/` (default: where the
//                  compiler is, or else where it was built)
//   ATMOS_CC       C compiler (default: cc)
//   ATMOS_CFLAGS   C flags (default: -O1)
//   ATMOS_LDFLAGS  linker flags, after the program (e.g. -lSDL2)
//   ATMOS_ASAN     if set, builds with the address sanitizer
//   ATMOS_FLOAT    if `32`, a float is a C float of 32 bits (default `64`)
//   ATMOS_INTEGER  if `32`, an integer has 32 bits (default `64`)
//   ATMOS_CLOCK    if `ms`, a clock is in milliseconds (default `us`)

#include <ctype.h>
#include <glob.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "atmc.h"

#ifndef ATMOS_HOME
#define ATMOS_HOME "."
#endif
#ifndef ATMOS_NAME
#define ATMOS_NAME "atmos"
#endif
#ifndef ATMOS_ENV
#define ATMOS_ENV NULL
#endif
#ifndef ATMOS_ENV_CFLAGS
#define ATMOS_ENV_CFLAGS ""
#endif
#ifndef ATMOS_ENV_LDFLAGS
#define ATMOS_ENV_LDFLAGS ""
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

static const char* env (const char* name, const char* def) {
    const char* v = getenv(name);
    return (v!=NULL && v[0]!='\0') ? v : def;
}

// Root with `src/runtime/` and `build/`: the variable ATMOS_HOME, or the
// directory of the compiler itself, if the runtime is there (so that a
// checkout may be moved), or the directory where it was built.
static const char* home_dir (void) {
    const char* v = getenv("ATMOS_HOME");
    if (v!=NULL && v[0]!='\0') {
        return v;
    }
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

// An option of the build with two values: 0 for `v0` (the default), 1
// for `v1`. Any other value is an error. `old` is a former name of the
// variable, which is refused, so that it is not ignored in silence.
static int opt2 (const char* name, const char* old,
                 const char* v0, const char* v1)
{
    if (getenv(old) != NULL) {
        fprintf(stderr, ATMOS_NAME " : invalid %s : "
            "renamed to %s ('%s' or '%s')\n", old, name, v1, v0);
        exit(1);
    }
    const char* v = env(name, v0);
    if (strcmp(v, v1) == 0) {
        return 1;
    }
    if (strcmp(v, v0) != 0) {
        fprintf(stderr, ATMOS_NAME " : invalid %s : "
            "expected '%s' or '%s'\n", name, v1, v0);
        exit(1);
    }
    return 0;
}

// The numeric types of the build: the program and the runtime agree on
// them.
static int OPT_F32 = 0;
// ATMOS_PIN=off: the runtime and the program without the checks of pin
static int OPT_PIN_OFF = 0;

// The address sanitizer and the C compiler: `atm.asan` and `cc.bin` of a
// .cfg (atmos-cli#19), or, for a transition, ATMOS_ASAN and ATMOS_CC.
static int OPT_ASAN = 0;
static const char* OPT_CC = "cc";

static void opts_num (void) {
    OPT_ASAN = (getenv("ATMOS_ASAN") != NULL);
    OPT_CC   = env("ATMOS_CC", "cc");
    OPT_F32     = opt2("ATMOS_FLOAT",   "ATMOS_REAL", "64", "32");
    OPT_INT32   = opt2("ATMOS_INTEGER", "ATMOS_INT",  "64", "32");
    OPT_TIME_MS = opt2("ATMOS_CLOCK",   "ATMOS_TIME", "us", "ms");
    {
        const char* p = env("ATMOS_PIN", "on");
        if (!strcmp(p, "off")) {
            OPT_PIN_OFF = 1;
        } else if (!strcmp(p, "unchecked")) {
            OPT_PIN_OFF = 2;
        } else if (strcmp(p, "on") != 0) {
            fprintf(stderr, ATMOS_NAME " : invalid ATMOS_PIN : "
                "expected 'on', 'unchecked', or 'off'\n");
            exit(1);
        }
    }
}

// The runtime of the configuration, or NULL if it cannot be built.
static const char* runtime (const char* home, int asan) {
    char* rel = xfmt("build/libatmos%s%s%s%s%s.a",
        OPT_F32     ? "-f32" : "",
        OPT_INT32   ? "-i32" : "",
        OPT_TIME_MS ? "-ms"  : "",
        (OPT_PIN_OFF==1) ? "-nopin" : (OPT_PIN_OFF==2) ? "-unchecked" : "",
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
        char q = *CFG_P++;
        const char* b = CFG_P;
        while (*CFG_P!='\0' && *CFG_P!=q && *CFG_P!='\n') {
            CFG_P++;
        }
        if (*CFG_P != q) {
            cfg_err("unterminated string");
        }
        v->s = xfmt("%.*s", (int)(CFG_P-b), b);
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
static int    ENV_NSRCV = 0;
static char* ENV_LDFLAGS = "";

// An option of the build that an environment requires: `name` is the
// variable, `want` its value; a different value given by the user, or
// by another environment, is an error.
//
// In the `x.cfg` of a program (atmos-cli#15a), an option is a default of
// the program: a variable given by the user overrides it, and an
// environment that requires another value is an error.
//
// A `--cfg` (atmos-cli#19) is the user's choice for one run, as a
// variable: it overrides the `x.cfg` of the program and an earlier
// `--cfg`, and an environment that requires another value is an error.
static const char* ENV_OPT_BY[4];
static const char* ENV_OPT_VAL[4];
static int ENV_OPT_LVL[4];
static int CFG_IS_PROG = 0;     // 0: env.cfg, 1: x.cfg, 2: --cfg
static void env_opt (int i, const char* name, const char* want,
                     const char* v0, const char* v1, int* opt)
{
    if (strcmp(want,v0) && strcmp(want,v1)) {
        cfg_err(xfmt("atm.%s : expected '%s' or '%s'", name, v0, v1));
    }
    const char* var = xfmt("ATMOS_%s", name);
    for (char* c=(char*)var; *c; c++) {
        *c = toupper((unsigned char)*c);
    }
    const char* user = getenv(var);
    if (CFG_IS_PROG && user!=NULL && user[0]!='\0') {
        return;     // the user's choice for this run
    }
    if (user!=NULL && strcmp(user,want)) {
        cfg_err(xfmt("the environment requires %s=%s : got %s", var, want, user));
    }
    if (ENV_OPT_BY[i]!=NULL && ENV_OPT_LVL[i]==0) {
        if (strcmp(ENV_OPT_VAL[i],want)) {
            static const char* WHO[] = { "environment", "program", "configuration" };
            cfg_err(xfmt("the %s asks %s=%s : %s requires %s",
                WHO[CFG_IS_PROG], var, want, ENV_OPT_BY[i], ENV_OPT_VAL[i]));
        }
    } else {
        ENV_OPT_BY[i]  = CFG_PATH;
        ENV_OPT_VAL[i] = want;
        ENV_OPT_LVL[i] = CFG_IS_PROG;
    }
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

// What a table of configuration adds to the build: `abs` is its
// directory, for its paths. With `prog`, the `x.cfg` of a program, which
// may also name its environments (`env`).
static void cfg_apply (CfgV* t, const char* abs, int prog) {
    static const char* TOP[]  = { "pkg", "cc", "ld", "atm", NULL };
    static const char* TOPX[] = { "env", "pkg", "cc", "ld", "atm", NULL };
    static const char* CC[]  = { "inc", "src", "flags", "bin", NULL };
    static const char* LD[]  = { "lib", "dir", "flags", NULL };
    static const char* ATM[] = { "clock", "float", "integer", "pin", "asan", NULL };
    cfg_fields(t, "the table", prog ? TOPX : TOP);

    char** xs;
    char* pkg_libs = "";
    int n = cfg_list(cfg_get(t,"pkg"), "pkg", &xs);
    if (n > 0) {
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
            if (a->vs[i]->tab) {
                cfg_err(xfmt("atm.%s : expected a value", a->keys[i]));
            }
            const char* k = a->keys[i];
            const char* v = a->vs[i]->s;
            if (!strcmp(k, "asan")) {
                if (strcmp(v,"true") && strcmp(v,"false")) {
                    cfg_err("atm.asan : expected 'true' or 'false'");
                }
                OPT_ASAN = !strcmp(v, "true");      // the last one wins
            } else if (!strcmp(k, "clock")) {
                env_opt(0, "clock", v, "us", "ms", &OPT_TIME_MS);
            } else if (!strcmp(k, "float")) {
                env_opt(1, "float", v, "64", "32", &OPT_F32);
            } else if (!strcmp(k, "integer")) {
                env_opt(2, "integer", v, "64", "32", &OPT_INT32);
            } else {
                int pin = 0;
                if (!strcmp(v, "unchecked")) {
                    env_opt(3, "pin", v, "on", "unchecked", &pin);
                    OPT_PIN_OFF = pin ? 2 : 0;
                } else {
                    env_opt(3, "pin", v, "on", "off", &pin);
                    OPT_PIN_OFF = pin ? 1 : 0;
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

// `--cfg=F` (atmos-cli#19): a file of configuration for one run, after
// the .cfg of the program, in the format of env.cfg. A name with no `/`
// is one of the library of the compiler, `etc/cfg/<name>.cfg` of its
// home (`--cfg=asan`); a path is a file of the user. Its paths are
// relative to its directory.
static void user_cfg (const char* arg) {
    const char* path = arg;
    if (strchr(arg, '/') == NULL) {
        size_t n = strlen(arg);
        int ext = (n>4 && !strcmp(arg+n-4, ".cfg"));
        path = xfmt("%s/etc/cfg/%s%s", home_dir(), arg, ext ? "" : ".cfg");
    }
    if (access(path, R_OK) != 0) {
        if (path!=arg && access(arg,R_OK)==0) {
            // a file here, written as a name of the library
            fprintf(stderr, ATMOS_NAME " : invalid configuration : %s : "
                "not in the library of the compiler (a file here is ./%s)\n",
                arg, arg);
        } else {
            fprintf(stderr, ATMOS_NAME " : invalid configuration : %s : %s\n",
                arg, strerror(errno));
        }
        exit(1);
    }
    CfgV* t = cfg_read(path, arg, "configuration");
    char* dir = xfmt("%s", path);
    char* sl = strrchr(dir, '/');
    if (sl == NULL) {
        dir = ".";
    } else {
        *sl = '\0';
    }
    CFG_IS_PROG = 2;
    cfg_apply(t, realpath((dir[0]=='\0') ? "/" : dir, NULL), 0);
}

// `atmos x` (or `atmos x.atm`): the program `x.atm`, and, if present,
// what its build needs from `x.cfg`, beside it (atmos-cli#15a): the
// format of env.cfg, and `env`, the directories of its environments,
// read before those of `--env`. Its paths are relative to its directory.
// Returns the file of the program.
static const char* prog_cfg (const char* inp, const char** envs, int nenvs) {
    size_t n = strlen(inp);
    int has_ext = (n>4 && !strcmp(inp+n-4, ".atm"));
    if (!has_ext && access(inp,R_OK)!=0) {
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
    if (has_ext) {
        char* cfg = xfmt("%.*s.cfg", (int)(n-4), inp);
        if (access(cfg, R_OK) == 0) {
            t = cfg_read(cfg, cfg, "configuration");
            const char* sl = strrchr(inp, '/');
            dir = (sl == NULL) ? xfmt("%s", "") : xfmt("%.*s", (int)(sl-inp+1), inp);
            abs = realpath((dir[0]=='\0') ? "." : dir, NULL);
        }
    }
    if (t != NULL) {
        char** xs;
        int m = cfg_list(cfg_get(t,"env"), "env", &xs);
        const char* path = CFG_PATH;
        for (int i=0; i<m; i++) {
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

// The C compiler with its flags: those of the environment of a
// dedicated compiler, those of the .cfg files, then those of the user.
static const char* cc_flags (const char* home, int asan) {
    // the default optimization first, so that a `-O` of a .cfg wins; the
    // user's flags last, so that they win over both (atmos-cli#15a)
    const char* user = getenv("ATMOS_CFLAGS");
    int has = (user!=NULL && user[0]!='\0');
    return xfmt("%s %s %s %s %s %s %s %s %s %s -w -I%s/src/runtime",
        OPT_CC,
        has ? "" : "-O1",
        ATMOS_ENV_CFLAGS,
        ENV_CFLAGS,
        has ? user : "",
        asan ? "-fsanitize=address -fno-omit-frame-pointer -g" : "",
        OPT_F32     ? "-DATM_FLOAT_32" : "",
        OPT_INT32   ? "-DATM_INTEGER_32"     : "",
        OPT_TIME_MS ? "-DATM_CLOCK_MS"    : "",
        (OPT_PIN_OFF==1) ? "-DATM_PIN_OFF" : (OPT_PIN_OFF==2) ? "-DATM_PIN_UNCHECKED" : "",
        home);
}

static const char* env_objs (const char* cc);

// Builds the C source into an executable. Returns 0 on success.
static int build (const char* c, const char* exe) {
    const char* home = home_dir();
    int asan = OPT_ASAN;
    const char* lib = runtime(home, asan);
    if (lib == NULL) {
        return 1;
    }
    const char* eo = env_objs(cc_flags(home, asan));
    if (eo == NULL) {
        return 1;
    }
    char* cmd = xfmt("%s %s %s %s -lm %s %s %s -o %s",
        cc_flags(home, asan), c, eo, lib,
        ATMOS_ENV_LDFLAGS, ENV_LDFLAGS,
        env("ATMOS_LDFLAGS", ""),
        exe
    );
    return system(cmd);
}

///////////////////////////////////////////////////////////////////////////////
// A program with modules (`import`): one C unit per module, each
// compiled to an object that is kept in a cache, so that only the units
// whose C changed are compiled again, at the same time.
///////////////////////////////////////////////////////////////////////////////

// Where the C and the objects of the modules are kept: the option
// `--build`, or `build` in the current directory.
static const char* OPT_BUILD = NULL;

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
static const char* build_dir (const char* cc) {
    const char* cmd = xfmt("%s%s", cc, OPT_TEST ? " (-t)" : "");
    unsigned int h = 2166136261u;
    for (const char* c=cmd; *c!='\0'; c++) {
        h = (h ^ (unsigned char)*c) * 16777619u;
    }
    const char* dir = xfmt("%s/%08x",
        (OPT_BUILD != NULL) ? OPT_BUILD : "build", h);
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
    const char* dir = build_dir(cc);
    if (dir == NULL) {
        return ENV_SRCS;    // nothing is kept: the sources go to the link
    }
    dir = xfmt("%s/env", dir);
    if (system(xfmt("mkdir -p '%s' 2>/dev/null", dir)) != 0) {
        return NULL;
    }
    char** cmds = xalloc(ENV_NSRCV * sizeof(char*));
    int ncmds = 0;
    char* objs = xfmt("%s", "");
    for (int i=0; i<ENV_NSRCV; i++) {
        const char* src = ENV_SRCV[i];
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
            "%s -MD -MF '%s.%d' -c '%s' -o '%s.%d' && "
            "mv '%s.%d' '%s' && mv '%s.%d' '%s'",
            cc, dep, (int)getpid(), src, obj, (int)getpid(),
            dep, (int)getpid(), dep, obj, (int)getpid(), obj);
    }
    if (run_all(cmds, ncmds) != 0) {
        return NULL;
    }
    return objs;
}

// Builds the C units into an executable. The C and the object of each
// unit stay in the directory of the build, under the name of its
// module: a unit is compiled again only if its C changed, or a file
// that its C includes.
// If the directory cannot be written, all is built in the temporary
// directory `tmp`, and removed.
static int build_units (CUnit* us, int n, const char* inp, const char* tmp,
                        const char* exe)
{
    const char* home = home_dir();
    int asan = OPT_ASAN;
    const char* lib = runtime(home, asan);
    if (lib == NULL) {
        return 1;
    }
    const char* cc = cc_flags(home, asan);
    const char* dir = build_dir(cc);
    int keep = (dir != NULL);
    if (!keep) {
        dir = tmp;
    }

    char** cmds = xalloc(n * sizeof(char*));
    int ncmds = 0;
    char* objs = xfmt("%s", "");
    for (int i=0; i<n; i++) {
        const char* name = (i == 0) ? main_name(inp) : us[i].name;
        char* src = xfmt("%s/%s.c", dir, name);
        char* obj = xfmt("%s/%s.o", dir, name);
        char* dep = xfmt("%s/%s.d", dir, name);
        objs = xfmt("%s %s", objs, obj);
        if (keep && file_is(src,us[i].c) && cache_ok(obj,dep)) {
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
    }
    int ret = run_all(cmds, ncmds);
    const char* eo = (ret == 0) ? env_objs(cc) : "";
    if (eo == NULL) {
        ret = 1;
    }
    if (ret == 0) {
        ret = system(xfmt("%s%s %s %s -lm %s %s %s -o %s",
            cc, objs, eo, lib, ATMOS_ENV_LDFLAGS, ENV_LDFLAGS,
            env("ATMOS_LDFLAGS",""), exe));
    }
    if (!keep) {
        for (int i=0; i<n; i++) {
            const char* name = (i == 0) ? main_name(inp) : us[i].name;
            unlink(xfmt("%s/%s.c", dir, name));
            unlink(xfmt("%s/%s.o", dir, name));
            unlink(xfmt("%s/%s.d", dir, name));
        }
    }
    return ret;
}

static void usage (void) {
    fprintf(stderr,
        "Usage: " ATMOS_NAME " [-c] [-o <out>] [-t] [-e <env>] [--env=<dir>] [--cfg=<file>] [--build <dir>] <input> [<args>] ...\n"
        "\n"
        "The input is x.atm, or x; what its build needs is read from x.cfg, if\n"
        "present (the format of env.cfg, and env = [<dir>, ...]).\n"
        "\n"
        "Options:\n"
        "   -c          Emit C only (to the standard output, or, with -o <dir>,\n"
        "               one file per module in the directory).\n"
        "   -o <out>    Build only.\n"
        "   -t          Enable test blocks.\n"
        "   -e <env>    Include the file of an environment first.\n"
        "   --env=<dir> The environment of a directory: its env.atm first,\n"
        "               and what its env.cfg says the build needs\n"
        "               (repeatable: the first is the primary; `clock`, the\n"
        "               clock of Atmos, may only be the first).\n"
        "   --cfg=<file>    A configuration for this run, after x.cfg, in the\n"
        "               format of env.cfg (repeatable). A name with no `/` is\n"
        "               one of the compiler: --cfg=asan is etc/cfg/asan.cfg.\n"
        "   --build <dir>   Keep the C and the objects of the modules in the\n"
        "               directory (default: build).\n"
    );
    if (ATMOS_ENV != NULL) {
        fprintf(stderr, "\nEnvironment: %s\n", (const char*)ATMOS_ENV);
    }
    exit(1);
}

int main (int argc, char** argv) {
    int lex  = 0;
    int ast  = 0;
    int only = 0;
    const char* exe = NULL;
    const char* inp = NULL;
    const char* envs[16];
    int nenvs = 0;
    const char* cfgs[16];
    int ncfgs = 0;
    OPT_ENV = ATMOS_ENV;
    opts_num();
    int i = 1;
    for (; i<argc && inp==NULL; i++) {
        if (!strcmp(argv[i], "--lex")) {
            lex = 1;
        } else if (!strcmp(argv[i], "--ast")) {
            ast = 1;
        } else if (!strcmp(argv[i], "-c")) {
            only = 1;
        } else if (!strcmp(argv[i], "-t")) {
            OPT_TEST = 1;
        } else if (!strcmp(argv[i], "--build") && i+1<argc) {
            OPT_BUILD = argv[++i];
        } else if (!strncmp(argv[i], "--build=", 8) && argv[i][8]!='\0') {
            OPT_BUILD = argv[i] + 8;
        } else if (!strcmp(argv[i], "-o") && i+1<argc) {
            exe = argv[++i];
        } else if (!strcmp(argv[i], "-e") && i+1<argc) {
            OPT_ENV = argv[++i];
        } else if (!strcmp(argv[i], "--env") && i+1<argc && nenvs<16) {
            envs[nenvs++] = argv[++i];
        } else if (!strncmp(argv[i], "--env=", 6) && argv[i][6]!='\0' && nenvs<16) {
            envs[nenvs++] = argv[i] + 6;
        } else if (!strcmp(argv[i], "--cfg") && i+1<argc && ncfgs<16) {
            cfgs[ncfgs++] = argv[++i];
        } else if (!strncmp(argv[i], "--cfg=", 6) && argv[i][6]!='\0' && ncfgs<16) {
            cfgs[ncfgs++] = argv[i] + 6;
        } else if (argv[i][0] == '-') {
            usage();
        } else {
            inp = argv[i];
        }
    }
    if (inp == NULL) {
        usage();
    }
    inp = prog_cfg(inp, envs, nenvs);
    for (int j=0; j<ncfgs; j++) {
        user_cfg(cfgs[j]);
    }

    if (OPT_ENV!=NULL && access(OPT_ENV,R_OK)!=0) {
        fprintf(stderr, ATMOS_NAME " : cannot read the environment '%s'\n",
            OPT_ENV);
        return 1;
    }

    size_t len;
    char* src = slurp(inp, &len);
    lexer_init(inp, src, len);

    if (lex) {
        dump_lex();
        return 0;
    }

    Expr* prog = parser_main();

    if (ast) {
        for (int j=0; j<prog->u.block.es.n; j++) {
            ast_dump(prog->u.block.es.v[j]);
            printf("\n");
        }
        return 0;
    }

    int nglobals;
    resolver_main(prog, &nglobals);

    CUnit* units;
    int nunits = coder_main(prog, &units);
    char* c = units[0].c;

    if (only) {
        // the C only: to the standard output, or, with `-o <dir>`, one
        // file per unit in the directory, whose paths are printed (what
        // another build needs to compile them)
        if (exe == NULL) {
            if (nunits > 1) {
                fprintf(stderr, ATMOS_NAME " : a program with modules has "
                    "one C file per module : give a directory with -o\n");
                return 1;
            }
            fputs(c, stdout);
            return 0;
        }
        if (system(xfmt("mkdir -p '%s'", exe)) != 0) {
            fprintf(stderr, ATMOS_NAME " : cannot create '%s'\n", exe);
            return 1;
        }
        for (int j=0; j<nunits; j++) {
            char* path = xfmt("%s/%s.c", exe, units[j].name);
            FILE* f = fopen(path, "w");
            if (f == NULL) {
                fprintf(stderr, ATMOS_NAME " : cannot write '%s'\n", path);
                return 1;
            }
            fputs(units[j].c, f);
            fclose(f);
            printf("%s\n", path);
        }
        return 0;
    }

    // builds in a temporary directory, removed at the end: in TMPDIR, as
    // is the convention, or /tmp (a host may mount /tmp with no right to
    // execute: TMPDIR then points elsewhere)
    const char* tmp = getenv("TMPDIR");
    char* dir = xfmt("%s/atmos-XXXXXX", (tmp!=NULL && tmp[0]!='\0') ? tmp : "/tmp");
    if (mkdtemp(dir) == NULL) {
        fprintf(stderr, ATMOS_NAME " : cannot create temporary directory : %s : %s\n",
            dir, strerror(errno));
        return 1;
    }
    char* cfile = xfmt("%s/main.c", dir);
    char* xfile = (exe != NULL) ? (char*)exe : xfmt("%s/main", dir);

    int ret;
    if (nunits > 1) {
        ret = build_units(units, nunits, inp, dir, xfile);
    } else {
        FILE* f = fopen(cfile, "w");
        fputs(c, f);
        fclose(f);
        ret = build(cfile, xfile);
    }
    if (ret != 0) {
        fprintf(stderr, ATMOS_NAME " : C compilation failed\n");
        ret = 1;
    } else if (exe == NULL) {
        // runs the program with the remaining arguments
        pid_t pid = fork();
        if (pid == 0) {
            argv[i-1] = xfile;
            execv(xfile, &argv[i-1]);
            // as a shell: 126 for a file that cannot run (a directory
            // with no right to execute, as a /tmp mounted noexec)
            fprintf(stderr, ATMOS_NAME " : cannot run %s : %s\n",
                xfile, strerror(errno));
            _exit(errno==ENOENT ? 127 : 126);
        }
        int status = 0;
        waitpid(pid, &status, 0);
        ret = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        unlink(xfile);
    }

    unlink(cfile);
    rmdir(dir);
    return ret;
}
