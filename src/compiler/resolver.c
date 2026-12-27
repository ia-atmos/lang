// Atmos compiler: resolver.
//
// Binds every access to its declaration through lexical scopes, marks
// calls to reserved names, and checks assignments, and the spawns that
// would be aborted at the end of their blocks.

#include <stdlib.h>
#include <string.h>

#include "atmc.h"

typedef struct Scope {
    Var** vars;
    int   n;
    // the outermost block of the program or of a module: its names are
    // top-level variables
    int   top;
    // of a module: above it, only the names of the environments are
    // seen (and those of the runtime)
    int   closed;
    struct Scope* up;
    // the names declared so far in the blocks inside it: a name declared
    // here after one of them hides it as well (atmos-lang#178)
    Var** inner;
    int   ninner;
} Scope;

// Scope of the main block, above which modules are resolved.
static Scope* SCOPE_MAIN = NULL;

static Scope* SCOPE = NULL;
static int    N     = 0;

// Number of enclosing loops in the current function.
static int LOOPS = 0;
// the `lock` blocks around the code being resolved (atmos-threads#3)
static int LOCKS = 0;

// Number of enclosing defers.
static int DEFERS = 0;

// Current function.
Proto* PROTO_MAIN = NULL;
static Proto* PROTO = NULL;
static int    NPROTOS = 0;

// Top-level variables of the main chunk.
// Module being resolved, and the number of functions of each.
static int MOD = 0;
static int MODLID[FILES_MAX];

static Var** GLOBALS  = NULL;
static int   NGLOBALS = 0;

// Global variables provided by the runtime: the basic functions; the
// libraries are standard modules, names only where imported
// (atmos-libs#30a).
static const char* BUILTINS[][2] = {
    { "print",    "atm_g_print"    },
    { "type",     "atm_g_type"     },
    { "tag",      "atm_g_tag"      },
    { "assert",   "atm_g_assert"   },
    // the native form of each function born open (atmos-iter#32a)
    { "raw",      "atm_g_raw"      },
    // the table of the program, seen by every module (atmos-lang#166)
    { "_G",       "atm_g_G"        },
    // of the compiler: a clause of an open function (`var func f (x :T)`),
    // and the call of its parent clause (`super(...)`)
    { "$open",    "atm_g_open"     },
    { "$super",   "atm_g_super"    },
    { "$super_task", "atm_g_super_task" },
    // the registration of an environment file's value (atmos-envs#18)
    { "$env",     "atm_g_env"      },
    // a standard module, `import iter` (atmos-libs#30a), and `t@(i, j)`,
    // `vector.slice`, which needs no import
    { "$import",  "atm_g_import"   },
    { "$slice",   "atm_g_slice"    },
    // the source of events of `await P -> f` (atmos-await)
    { "$evsrc",   "atm_g_evsrc"    },
    { "$evstep",  "atm_g_evstep"   },
    { "$evget",   "atm_g_evget"    },
    // `thread () {...}` (atmos-threads)
    { "$thread",     "atm_g_thread"     },
    { "$thread_ret", "atm_g_thread_ret" },
    // shared values (atmos-threads#3)
    { "$lock",       "atm_g_lock"       },
    { "$lock_call",  "atm_g_lock_call"  },
    { "$lock_out",   "atm_g_lock_out"   },
    { "$unlock",     "atm_g_unlock"     },
    { "$lock_cond",  "atm_g_lock_cond"  },
    { "$lock_emit",  "atm_g_lock_emit"  },
    { "$unshare",    "atm_g_unshare"    },
    { NULL, NULL }
};

static const char* SPECIALS[] = {
    "", "do", "break", "until", "while", "return", "escape", "throw",
    "abort", "skip", NULL
};

static void res (Expr* e);
static void closed_all (void);
static void thread_all (void);
static void reach_all (void);
static int  reach_top (void);

// The members of `iter` that may follow `->` or `-->` with no prefix
// (atmos-iter#85a, #90): its pipes and the pipes that end with a value.
// Its sources (`v`, `range`...) are written in full: `iter.v(t)`.
static const char* ITER_PIPES[] = {
    "map", "filter", "take", "drop", "nth", "zip", "chain", "index", "flatten",
    "scan", "dedup", "slide", "group", "split", "join",
    "count", "sum", "mul", "min", "max", "any", "all", "fold",
    "partition", "unzip", "vector", "table", "run", NULL
};
static const char* ITER_SOURCES[] = {
    "kv", "k", "v", "iv", "i", "nv", "n", "range", "cycle", "orbit",
    "random", "slices", NULL
};

static int iter_pipe (const char* id) {
    for (int i=0; ITER_PIPES[i]!=NULL; i++) {
        if (!strcmp(ITER_PIPES[i], id)) {
            return 1;
        }
    }
    return 0;
}

// `F -> filter(g)`, with `filter` not declared: the access becomes
// `iter.filter`, with no `import iter` needed. Returns 0 when the name
// is not one of `iter`.
static int stage_iter (Expr* e) {
    const char* id = e->tk.str;
    for (int i=0; ITER_SOURCES[i]!=NULL; i++) {
        if (!strcmp(ITER_SOURCES[i], id)) {
            err(e->tk, "invalid pipe : a source of 'iter' is written "
                "in full, as 'iter.%s'", id);
        }
    }
    if (!iter_pipe(id)) {
        return 0;
    }
    int k = 0;
    while (STDS[k]!=NULL && strcmp(STDS[k], "iter")) {
        k++;
    }
    Tk tk = e->tk;
    // $import(k)
    Expr* f = xalloc(sizeof(Expr));
    f->tag = E_ACC;
    f->tk  = tk;
    f->tk.tag = TK_ID;
    f->tk.str = "$import";
    f->tk.len = 7;
    Expr* n = xalloc(sizeof(Expr));
    n->tag = E_NUM;
    n->tk  = tk;
    n->tk.tag = TK_NUM;
    n->tk.str = xfmt("%d", k);
    n->tk.len = strlen(n->tk.str);
    Expr* call = xalloc(sizeof(Expr));
    call->tag = E_CALL;
    call->tk  = tk;
    call->u.call.f = f;
    list_add(&call->u.call.es, n);
    // :filter
    Expr* key = xalloc(sizeof(Expr));
    key->tag = E_TAG;
    key->tk  = tk;
    key->tk.tag = TK_TAG;
    key->tk.str = xfmt(":%s", id);
    key->tk.len = strlen(key->tk.str);
    e->tag   = E_INDEX;
    e->stage = 0;
    e->u.index.t    = call;
    e->u.index.kind = IDX_EXPR;
    e->u.index.idx  = key;
    return 1;
}

///////////////////////////////////////////////////////////////////////////////

static void scope_push (void) {
    Scope* s = xalloc(sizeof(Scope));
    s->up = SCOPE;
    SCOPE = s;
}

static void scope_pop (void) {
    Scope* s = SCOPE;
    Scope* u = s->up;
    if (u != NULL) {
        u->inner = realloc(u->inner, (u->ninner+s->n+s->ninner+1) * sizeof(Var*));
        for (int i=0; i<s->n; i++) {
            u->inner[u->ninner++] = s->vars[i];
        }
        for (int i=0; i<s->ninner; i++) {
            u->inner[u->ninner++] = s->inner[i];
        }
    }
    SCOPE = u;
}

static Var* lookup (const char* id);

// `bit.and(a, b)` and the other direct calls of the standard module
// `bit` (atmos#214): the operation itself, as the operators `&`, `|`,
// `^`, `<<`, `>>`, `~` were, with no call. The name `bit` is the module
// here (a local that hides it is not), and the module is a constant, so
// the call is always that function. The field of the call, or NULL.
static const char* bit_field (Expr* f) {
    if (f->tag!=E_INDEX || f->u.index.kind!=IDX_EXPR ||
        f->u.index.t->tag!=E_ACC || f->u.index.idx==NULL ||
        f->u.index.idx->tag!=E_TAG)
    {
        return NULL;
    }
    Var* v = (f->u.index.t->var != NULL) ? f->u.index.t->var :
             lookup(f->u.index.t->tk.str);
    if (v==NULL || v->std==NULL || strcmp(v->std, "bit")) {
        return NULL;
    }
    return f->u.index.idx->tk.str;
}

static int bit_call (Expr* e) {
    // field, operator of the compiler, arity
    static const struct { const char* f; const char* op; int n; } BITS[] = {
        { ":and", "&",  2 }, { ":or",  "|",  2 }, { ":xor", "^", 2 },
        { ":shl", "<<", 2 }, { ":shr", ">>", 2 }, { ":not", "~", 1 },
    };
    const char* fld = bit_field(e->u.call.f);
    if (fld == NULL) {
        return 0;
    }
    List* es = &e->u.call.es;
    for (int i=0; i<es->n; i++) {
        if (es->v[i]->tag == E_DOTS) {
            return 0;
        }
    }
    for (int i=0; i<6; i++) {
        if (strcmp(BITS[i].f, fld)) {
            continue;
        }
        if (es->n != BITS[i].n) {
            err(e->u.call.f->u.index.idx->tk, "invalid call : bit.%s : expected %d argument%s",
                fld+1, BITS[i].n, (BITS[i].n == 1) ? "" : "s");
        }
        Expr* a = es->v[0];
        Expr* b = (BITS[i].n == 2) ? es->v[1] : NULL;
        e->tk.str = BITS[i].op;
        if (b == NULL) {
            e->tag = E_UNO;
            memset(&e->u, 0, sizeof(e->u));
            e->u.uno.e = a;
        } else {
            e->tag = E_BIN;
            memset(&e->u, 0, sizeof(e->u));
            e->u.bin.e1 = a;
            e->u.bin.e2 = b;
        }
        return 1;
    }
    return 0;
}

// `$import(i)`, of `import iter` (atmos-libs#30a): the name of the
// standard module, or NULL for any other expression.
static const char* std_of (Expr* e) {
    if (e==NULL || e->tag!=E_CALL || e->u.call.f->tag!=E_ACC ||
        strcmp(e->u.call.f->tk.str, "$import") || e->u.call.es.n!=1 ||
        e->u.call.es.v[0]->tag!=E_NUM)
    {
        return NULL;
    }
    return STDS[atoi(e->u.call.es.v[0]->tk.str)];
}

// The standard module of the declaration being made, if any: a name
// that already is that module may be imported again (an environment
// and the program, or two blocks, import the same module).
static const char* DCL_STD = NULL;

static int same_std (Var* o) {
    return DCL_STD!=NULL && o!=NULL && o->std!=NULL && !strcmp(o->std, DCL_STD);
}

// A name is declared once in a block and in all the blocks inside it,
// before or after (atmos-lang#178): a declaration may not hide a name
// that is visible (of the runtime, of an environment, of the file), nor
// one that a block inside its block declared before it. A name of
// another file that is neither of the runtime nor of an environment is
// not hidden (the body of an environment against a function of the
// program, declared ahead). `_`, `it` (the implicit parameter) and the
// names of the compiler (`$...`) are not checked.
static int chk_skip (Tk tk) {
    return tk.lin==0 || tk.same || !strcmp(tk.str,"_") ||
           !strcmp(tk.str,"it") || tk.str[0]=='$';
}

// Reports the first hiding of the declaration `tk` (1), going on to the
// others of the program (sdl-snxkx finding 40): one message for each
// declaration, and an inner one that was reported is not reported again.
static int chk_hide (Tk tk) {
    if (chk_skip(tk)) {
        return 0;
    }
    Var* o = lookup(tk.str);
    if (o!=NULL && !same_std(o)) {
        if (o->csym != NULL) {
            err_go(tk, "invalid declaration : '%s' hides a name of the runtime",
                tk.str);
            return 1;
        } else if (o->env && !(tk.file>0 && tk.file==o->tk.file)) {
            err_go(tk, "invalid declaration : '%s' hides a name of an environment",
                tk.str);
            return 1;
        } else if (o->tk.file == tk.file) {
            err_go(tk, "invalid declaration : '%s' hides the declaration at line %d",
                tk.str, o->tk.lin);
            return 1;
        }
    }
    for (int i=0; i<SCOPE->ninner; i++) {
        Var* w = SCOPE->inner[i];
        if (w->tk.lin>0 && !w->tk.same && w->tk.file==tk.file &&
            !strcmp(w->tk.str,tk.str) && !same_std(w) && !w->bad)
        {
            err_go(w->tk, "invalid declaration : '%s' hides the declaration at line %d",
                tk.str, tk.lin);
            // the inner one is refused, and this one holds (review
            // D-L12: its uses were not found)
            w->bad = 1;
            return 0;
        }
    }
    return 0;
}

static int scope_has (const char* id) {
    for (int i=0; i<SCOPE->n; i++) {
        Var* v = SCOPE->vars[i];
        if (!strcmp(v->tk.str, id) && !same_std(v) && !v->bad) {
            return 1;
        }
    }
    return 0;
}

static Var* declare (Tk tk, VarKind kind) {
    // a name is declared once in a block (atmos-lang#166, #178)
    int bad = 0;
    if (scope_has(tk.str) && !chk_skip(tk)) {
        err_go(tk, "invalid declaration : '%s' is already declared", tk.str);
        bad = 1;
    } else {
        bad = chk_hide(tk);
    }
    // a thread has no pin (atmos-threads#1)
    if (kind == V_PIN) {
        for (Proto* p=PROTO; p!=NULL; p=p->up) {
            if (p->thread) {
                err(tk, "invalid %s : unexpected pin",
                    (p->thread == 2) ? "lock" : "thread");
            }
        }
    }
    Var* v = xalloc(sizeof(Var));
    v->bad  = bad;
    v->tk   = tk;
    v->kind = kind;
    v->id    = ++N;
    v->slot  = -1;
    v->proto = PROTO;
    SCOPE->vars = realloc(SCOPE->vars, (SCOPE->n+1) * sizeof(Var*));
    SCOPE->vars[SCOPE->n++] = v;

    int top = SCOPE->top;
    v->mod = MOD;
    v->env = (MOD==0 && tk.file>0 && tk.file<ENV_FILES);
    if (top) {
        v->global = 1;
        for (int i=0; i<NGLOBALS; i++) {
            if (GLOBALS[i]->mod==MOD && !strcmp(GLOBALS[i]->tk.str,tk.str)) {
                v->nth++;
            }
        }
        GLOBALS = realloc(GLOBALS, (NGLOBALS+1) * sizeof(Var*));
        GLOBALS[NGLOBALS++] = v;
    }
    return v;
}

// Innermost declaration of a name: the latest one in each scope.
// From a module, the main block only has the names of the environments.
static Var* lookup (const char* id) {
    int env = 0;
    for (Scope* s=SCOPE; s!=NULL; s=s->up) {
        int main = (s == SCOPE_MAIN);
        for (int i=s->n-1; i>=0; i--) {
            Var* v = s->vars[i];
            // a declaration that was refused is not a name (sdl-snxkx
            // finding 44): the program does not compile, and later
            // messages point to the one that holds
            if (!strcmp(v->tk.str, id) && (!env || !main || v->env) && !v->bad) {
                return v;
            }
        }
        env = env || s->closed;
    }
    return NULL;
}

// A variable of an enclosing function is captured by every function
// from the current one up to its owner. Static variables are not.
// A global name used in `PROTO`: it decides if the functions up to the
// one that declares it are closed (atmos-const#8a).
static void gref (Var* v) {
    for (Proto* p=PROTO; p!=NULL && p!=v->proto; p=p->up) {
        int has = 0;
        for (int i=0; i<p->ngrefs; i++) {
            has = has || (p->grefs[i] == v);
        }
        if (!has) {
            p->grefs = realloc(p->grefs, (p->ngrefs+1) * sizeof(Var*));
            p->grefs[p->ngrefs++] = v;
        }
    }
}

// Code reaches a global only after its declaration (the author,
// 2026-12-13): a reference to a global made by code that runs where it is
// written (the top level of a file, an anonymous function, a spawn
// block) is kept here with its place, and checked at the end
// (`reach_all`), when the globals that each function reaches are known.
// The body of a function bound to a global name, and of a clause, runs
// when the name is called: it is not kept (REACH_DEFER), and counts
// where the name is referred to. The destination of an assignment is
// not a use (REACH_OFF).
typedef struct { Var* v; Tk tk; } ReachEv;
static ReachEv* REACH = NULL;
static int NREACH = 0;

// `&\{...}`, `&func () {...}`: checked once `closed` is known
static Expr** AMPS = NULL;
static int NAMPS = 0;
static void amp_all (void);
static int REACH_DEFER = 0;
static int REACH_OFF = 0;
static Tk  REACH_TK;

static Expr* lit_strip (Expr* e);

// The reads `t.x` of the program (resolver_fields, below).
static Expr** FLDS  = NULL;
static int    NFLDS = 0;
// the names of `val m = import "f"`
static Var**  IMPS  = NULL;
static int    NIMPS = 0;

// The place `t.x` is written, or its value leaves it.
static void fld_place (Expr* e) {
    while (e->tag == E_PARENS) {
        e = e->u.parens.e;
    }
    if (e->tag == E_INDEX) {
        e->place = 1;
        Expr* t = e->u.index.t;
        if (t->tag==E_ACC && t->var!=NULL) {
            t->var->nfld = -1;
        }
    }
}

static void capture (Tk tk, Var* v) {
    v->nuse++;
    REACH_TK = tk;
    if (v->csym!=NULL || v->global) {
        gref(v);
        if (v->csym==NULL && REACH_DEFER==0 && REACH_OFF==0) {
            REACH = realloc(REACH, (NREACH+1) * sizeof(ReachEv));
            REACH[NREACH++] = (ReachEv) { v, REACH_TK };
        }
        return;
    }
    // a thread reaches no variable of the task (atmos-threads)
    for (Proto* p=PROTO; p!=v->proto; p=p->up) {
        if (p->thread) {
            const char* w = (p->thread == 2) ? "lock" : "thread";
            err(tk, "invalid %s : '%s' is not in the list of the %s",
                w, v->tk.str, w);
        }
    }
    for (Proto* p=PROTO; p!=v->proto; p=p->up) {
        // the function that the variable names: it is the function
        // itself there, and a capture would be a cycle
        if (p->self == v) {
            break;
        }
        int has = 0;
        for (int i=0; i<p->ncaps; i++) {
            has = has || (p->caps[i] == v);
        }
        if (!has) {
            p->caps = realloc(p->caps, (p->ncaps+1) * sizeof(Var*));
            p->caps[p->ncaps++] = v;
        }
        // a captured mutable variable is shared through a box
        if (v->kind == V_VAR) {
            v->boxed = 1;
        } else if (v->kind == V_PIN) {
            v->pcap = 1;
            v->boxed = v->boxed || v->pset;
        }
    }
}

// Variable that names the next function to be resolved.
static Var* SELF = NULL;

static Proto** PROTOS = NULL;

static Proto* proto_new (int dots, int task) {
    Proto* p = xalloc(sizeof(Proto));
    PROTOS = realloc(PROTOS, (NPROTOS+1) * sizeof(Proto*));
    PROTOS[NPROTOS] = p;
    p->id   = NPROTOS++;
    p->mod  = MOD;
    p->lid  = MODLID[MOD]++;
    p->up   = PROTO;
    p->dots = dots;
    p->task = task;
    p->self = SELF;
    SELF = NULL;
    return p;
}

static void res_patt (Patt* p) {
    if (p == NULL) {
        return;
    }
    res(p->at);
    res(p->e);
    for (int i=0; i<p->args.n; i++) {
        res(p->args.v[i]);
    }
    res_patt(p->a);
    res_patt(p->b);
}

// `spawn {...}` blocks around the current expression, in the current
// prototype
static int SBLKS = 0;
// the `await(false)` that the parser adds at the end of each module, to
// keep it until the program ends
static Expr* MOD_AWT = NULL;

// An await is only valid lexically inside a task body.
static void chk_await (Tk tk, const char* what) {
    if (!PROTO->task) {
        err(tk, "invalid %s : expected enclosing task", what);
    }
    if (DEFERS > 0) {
        err(tk, "invalid %s : unexpected enclosing defer", what);
    }
}

// The top level of a module has nothing reactive but `spawn`: an
// import never waits, and the body of a module runs to its end as an
// initialization (atmos-lang#163, #166).
static void chk_mod (Tk tk, const char* what) {
    if (PROTO->module && SBLKS == 0) {
        err(tk, "invalid %s : unexpected top level of module "
                "(use a task or spawn)", what);
    }
}

static void chk_susp (Tk tk, const char* what) {
    chk_await(tk, what);
    chk_mod(tk, what);
}

// `func f () {...}` at the top level of a file declares `f` ahead, as
// a constant, if it is unknown, so functions may refer to each other
// regardless of their order. Elsewhere `func f` is an error, and nothing
// is declared ahead (atmos-lang#166).
static void hoist (List* l) {
    for (int i=0; i<l->n; i++) {
        Expr* e = l->v[i];
        // `var func f (...)` (atmos-oo#13): `f` is declared ahead as a
        // `var`, nil until the first clause executes, which opens it
        if (e->tag==E_DCL && e->u.dcl.open &&
            lookup(e->u.dcl.ids[0].str)==NULL)
        {
            declare(e->u.dcl.ids[0], V_VAR);
            continue;
        }
        if (e->tag!=E_SET || !e->u.set.proto) {
            continue;
        }
        Expr* dst = e->u.set.dsts.v[0];
        if (dst->tag==E_ACC && lookup(dst->tk.str)==NULL) {
            declare(dst->tk, V_VAL)->hfunc = 1;
        }
    }
}

static Special special (Expr* e) {
    if (e->tag != E_ACC) {
        return SP_NONE;
    }
    for (int i=1; SPECIALS[i]!=NULL; i++) {
        if (!strcmp(SPECIALS[i], e->tk.str)) {
            return (Special) i;
        }
    }
    return SP_NONE;
}

static void res_list (List* l) {
    for (int i=0; i<l->n; i++) {
        res(l->v[i]);
    }
}

// The expression about to be resolved is an item of a block. Only
// there a statement with no value is valid: a declaration, an
// assignment, or a defer.
static int STMT = 0;

// The value of the expression about to be resolved is not used, and
// it is the last statement of its block. A task spawned there with no
// pool is aborted when the block ends, having only the reaction of its
// own start. A spawn before the last one may be awoken by what follows
// it, also by the start of another spawn.
static int VOID = 0;
static int TAIL = 0;

static void res_in (Expr* e, int isvoid, int tail) {
    VOID = isvoid;
    TAIL = tail;
    res(e);
    VOID = 0;
    TAIL = 0;
}

// A pin given away by its block, which a block may not do (`invalid
// escape` when it executes, unless the value is not dynamic, as in
// `pin x = 10`): a warning. The value of a block gives away the pins of
// that block; a `return`, those of the function; a `break`, those
// declared inside the loop; an `escape`, those declared inside the `do`
// that it reaches. A pin inside a constructor that is given leaves
// with it.

// The scopes of the function, of the innermost loop, and of the
// enclosing `do` blocks with a tag.
static Scope* FUN_SCOPE  = NULL;
static Scope* LOOP_SCOPE = NULL;

typedef struct DoEsc {
    const char* tag;
    Scope* sc;
    struct DoEsc* up;
} DoEsc;

static DoEsc* DOS = NULL;

// `v` is declared in a scope from the current one up to `to`.
static int in_scopes (Var* v, Scope* to) {
    for (Scope* sc=SCOPE; sc!=NULL; sc=sc->up) {
        for (int i=0; i<sc->n; i++) {
            if (sc->vars[i] == v) {
                return 1;
            }
        }
        if (sc == to) {
            break;
        }
    }
    return 0;
}

static void giveaway (Expr* e, Scope* to) {
    switch (e->tag) {
        case E_LIST:
            for (int i=0; i<e->u.list.es.n; i++) {
                giveaway(e->u.list.es.v[i], to);
            }
            break;
        case E_PARENS:
            giveaway(e->u.parens.e, to);
            break;
        case E_TAGGED:
            giveaway(e->u.tagged.e, to);
            break;
        case E_TABLE:
            for (int i=0; i<e->u.table.ks.n; i++) {
                if (e->u.table.ks.v[i] != NULL) {
                    giveaway(e->u.table.ks.v[i], to);
                }
            }
            for (int i=0; i<e->u.table.vs.n; i++) {
                if (e->u.table.vs.v[i] != NULL) {
                    giveaway(e->u.table.vs.v[i], to);
                }
            }
            break;
        case E_ACC:
            if (e->var!=NULL && e->var->kind==V_PIN && in_scopes(e->var,to)) {
                // the line to change is the one of the declaration
                warn(e->tk, "pinned value given away by its block "
                    "(expected 'val' at line %d, or 'unpin %s')",
                    e->var->tk.lin, e->tk.str);
            }
            break;
        default:
            break;
    }
}

static void chk_giveaway (Expr* e, Scope* sc) {
    giveaway(e, sc);
}

// `isvoid`: the value of the block is not used.
static void res_stmts (List* l, int isvoid) {
    for (int i=0; i<l->n; i++) {
        int last = (i == l->n-1);
        STMT = 1;
        res_in(l->v[i], isvoid || !last, last);
    }
    STMT = 0;
    if (!isvoid && l->n>0) {
        chk_giveaway(l->v[l->n-1], SCOPE);
    }
}

static void res_block (Expr* e, int isvoid) {
    scope_push();
    res_stmts(&e->u.block.es, isvoid);
    scope_pop();
}

// Spawns to check when all declarations are known: a task may be
// declared after the spawn.
static Expr** SPAWNS  = NULL;
static int    NSPAWNS = 0;
// The spawn is the value of a `pin` that ends its block: a warning.
static int*   SPAWNS_PIN = NULL;

static void spawns_add_x (Expr* e, int pin) {
    SPAWNS = realloc(SPAWNS, (NSPAWNS+1) * sizeof(Expr*));
    SPAWNS_PIN = realloc(SPAWNS_PIN, (NSPAWNS+1) * sizeof(int));
    SPAWNS[NSPAWNS] = e;
    SPAWNS_PIN[NSPAWNS++] = pin;
}

static void spawns_add (Expr* e) {
    spawns_add_x(e, 0);
}

// The spawns that give the value of `e`: itself, or the last expression
// of the branches of an `if`, of a `do`, of a block.
static void spawns_of (Expr* e) {
    if (e == NULL) {
        return;
    }
    switch (e->tag) {
        case E_PARENS:
            spawns_of(e->u.parens.e);
            break;
        case E_SPAWN:
            if (e->u.spawn.pool == NULL) {
                spawns_add_x(e, 1);
            }
            break;
        case E_SPAWN_BLK:
            spawns_add_x(e, 1);
            break;
        case E_DO:
            spawns_of(e->u.xdo.blk);
            break;
        case E_BLOCK:
            if (e->u.block.es.n > 0) {
                spawns_of(e->u.block.es.v[e->u.block.es.n-1]);
            }
            break;
        case E_PROTO:
            // a lambda of an if/ifs/match, expanded in place
            if (e->u.proto.inl) {
                spawns_of(e->u.proto.blk);
            }
            break;
        case E_IFS:
            for (int i=0; i<e->u.ifs.n; i++) {
                spawns_of(e->u.ifs.cases[i].body);
            }
            break;
        default:
            break;
    }
}

static int awaits (Expr* e);

static int awaits_list (List* l) {
    for (int i=0; i<l->n; i++) {
        if (awaits(l->v[i])) {
            return 1;
        }
    }
    return 0;
}

// The expression has an awaiting construct that belongs to the task
// that evaluates it: not in a nested function or task, and not in a
// nested `spawn {...}`.
static int awaits (Expr* e) {
    if (e == NULL) {
        return 0;
    }
    switch (e->tag) {
        case E_AWAIT:
        case E_PAR:
        case E_MUTE_ON:
        case E_SOLO:
        case E_CONTEXT:
            return 1;
        case E_INDEX:
            return awaits(e->u.index.t) || awaits(e->u.index.idx);
        case E_TABLE:
            return awaits_list(&e->u.table.ks) ||
                   awaits_list(&e->u.table.vs);
        case E_TAGGED:
            return awaits(e->u.tagged.e);
        case E_UNO:
            return awaits(e->u.uno.e);
        case E_BIN:
            return awaits(e->u.bin.e1) || awaits(e->u.bin.e2);
        case E_CALL:
            return awaits(e->u.call.f) || awaits_list(&e->u.call.es);
        case E_PARENS:
            return awaits(e->u.parens.e);
        case E_LIST:
            return awaits_list(&e->u.list.es);
        case E_WHERE:
            return awaits_list(&e->u.where.dcls) || awaits(e->u.where.e);
        case E_DCL:
            return awaits(e->u.dcl.set);
        case E_SET:
            return awaits_list(&e->u.set.dsts) || awaits(e->u.set.src);
        case E_BLOCK:
            return awaits_list(&e->u.block.es);
        case E_DO:
            return awaits(e->u.xdo.blk);
        case E_IFS:
            if (awaits(e->u.ifs.head)) {
                return 1;
            }
            for (int i=0; i<e->u.ifs.n; i++) {
                if (awaits(e->u.ifs.cases[i].cnd) ||
                    awaits(e->u.ifs.cases[i].body))
                {
                    return 1;
                }
            }
            return 0;
        case E_LOOP:
            return awaits(e->u.loop.itr) || awaits(e->u.loop.blk);
        case E_CATCH:
            return awaits(e->u.xcatch.cnd) || awaits(e->u.xcatch.blk);
        case E_PROTO:
            // a lambda of an if/ifs/match is expanded in place
            return e->u.proto.inl && awaits(e->u.proto.blk);
        case E_SPAWN:
            return awaits(e->u.spawn.pool) || awaits(e->u.spawn.f) ||
                   awaits(e->u.spawn.ctx) ||
                   awaits_list(&e->u.spawn.args);
        case E_TASKS:
            return awaits(e->u.tasks.n) || awaits(e->u.tasks.f) ||
                   awaits(e->u.tasks.ctx);
        case E_EMIT:
            return awaits(e->u.emit.to) || awaits(e->u.emit.e);
        case E_MUTE:
            return awaits(e->u.mute.t) || awaits_list(&e->u.mute.args);
        default:
            return 0;
    }
}

// The prototype of the task that a spawn starts, if it is known at
// compile time: a literal, or a name with a single definition.
// `pin t = if c { spawn {...} }`: the blocks that give the value of `e`,
// which the pin holds, are promoted to tasks, as in `pin t = spawn {...}`.
// The same places as in `spawns_of`.
static void spawns_pin (Expr* e) {
    if (e == NULL) {
        return;
    }
    switch (e->tag) {
        case E_PARENS:
            spawns_pin(e->u.parens.e);
            break;
        case E_SPAWN_BLK:
            spawn_promote(e, NULL, e->u.sblk.tag, e->u.sblk.blk);
            break;
        case E_DO:
            spawns_pin(e->u.xdo.blk);
            break;
        case E_BLOCK:
            if (e->u.block.es.n > 0) {
                spawns_pin(e->u.block.es.v[e->u.block.es.n-1]);
            }
            break;
        case E_PROTO:
            if (e->u.proto.inl) {
                spawns_pin(e->u.proto.blk);
            }
            break;
        case E_IFS:
            for (int i=0; i<e->u.ifs.n; i++) {
                spawns_pin(e->u.ifs.cases[i].body);
            }
            break;
        default:
            break;
    }
}

static Expr* spawn_proto (Expr* f) {
    while (f->tag == E_PARENS) {
        f = f->u.parens.e;
    }
    if (f->tag==E_ACC && f->var!=NULL && !f->var->redef) {
        f = f->var->def;
    }
    if (f!=NULL && f->tag==E_PROTO && f->u.proto.task) {
        return f;
    }
    return NULL;
}

static void chk_spawns (void) {
    for (int i=0; i<NSPAWNS; i++) {
        Expr* e = SPAWNS[i];
        // a spawn block at the end of its block is an error, whether it
        // awaits or not: with no await it is a `do` (#204.1b); a
        // `spawn T()` only when its task may await
        int bad = (e->tag == E_SPAWN_BLK);
        if (e->tag == E_SPAWN) {
            Expr* p = spawn_proto(e->u.spawn.f);
            bad = awaits((p == NULL) ? NULL : p->u.proto.blk);
        }
        if (bad) {
            if (SPAWNS_PIN[i]) {
                warn(e->tk, "task aborted at end of block "
                    "(a pin that ends its block)");
            } else {
                err(e->tk,
                    "invalid spawn : task aborted at end of block");
            }
        }
    }
}

///////////////////////////////////////////////////////////////////////////////

// A constructor (`"..."`, `[...]`, `:X [...]`) as an operand of `==`/`!=`
// or as an index: a new object, which no other value is or holds as a key
// (atmos-strings #8a, #11a, #15a).
static void no_ctor (Expr* e, const char* op) {
    while (e->tag == E_PARENS) {
        e = e->u.parens.e;
    }
    if (e->tag==E_STR || e->tag==E_TABLE || e->tag==E_TAGGED) {
        if (!strcmp(op, "index")) {
            err(e->tk, "invalid index : unexpected constructor");
        } else {
            err(e->tk, "invalid operation '%s' : unexpected constructor : "
                "use `is.deep` to compare contents", op);
        }
    }
}

static int is_str (Expr* e) {
    while (e->tag == E_PARENS) {
        e = e->u.parens.e;
    }
    return (e->tag == E_STR);
}

// A string literal, in parentheses or not, as an operand of `==` or `!=`:
// a new object, by reference always false (atmos-sub S5). The compiler
// goes on, to report every such operand.
static void no_str_eq (Expr* e) {
    while (e->tag == E_PARENS) {
        e = e->u.parens.e;
    }
    if (e->tag == E_STR) {
        err_go(e->tk, "invalid comparison : unexpected string literal : "
            "use `is.deep`");
    }
}

// A string literal is not an operand of `??`, `!?` nor the head or a case
// of a `match` unless it is in parentheses, `("x")`: against the slip of
// comparing a tag with a text (atmos#175; again since atmos-sub S4).
static void no_bare_str (Expr* e) {
    if (e==NULL || e->tag!=E_STR) {
        return;
    }
    const char* x = e->tk.str;
    int short_ = (strlen(x) <= 16) && strchr(x,'\n')==NULL &&
                 strchr(x,'"')==NULL;
    err_go(e->tk, "invalid comparison : unexpected string literal : "
        "use (\"%s\")", (short_ ? x : "..."));
}

// Inside a lock (atmos-threads#3): nothing that awaits, no emit, no
// thread, no task (a function inside reaches only what the lock reaches).
static void chk_lock (Expr* e) {
    const char* no = NULL;
    switch (e->tag) {
        case E_AWAIT:     no = "await";  break;
        case E_PAR:       no = "par";    break;
        case E_SPAWN:
        case E_SPAWN_BLK: no = "spawn";  break;
        case E_EMIT:      no = "emit";   break;
        case E_MUTE_ON:   no = "mute";   break;
        case E_SOLO:      no = "solo";   break;
        case E_CONTEXT:   no = "context"; break;
        case E_TASKS:     no = "tasks";  break;
        case E_PROTO:
            // a function inside reaches only what the lock reaches
            if (e->u.proto.thread == 1) {
                no = "thread";
            }
            break;
        default:
            break;
    }
    if (no != NULL) {
        err(e->tk, "invalid lock : unexpected %s", no);
    }
}

static void res (Expr* e) {
    if (e!=NULL && LOCKS>0) {
        chk_lock(e);
    }
    int stmt = STMT;
    int isvoid = VOID;
    int tail   = TAIL;
    STMT = 0;
    VOID = 0;
    TAIL = 0;
    if (e == NULL) {
        return;
    }
    if (!stmt) {
        const char* what = NULL;
        switch (e->tag) {
            case E_DCL:
                what = "declaration";
                break;
            case E_SET:
                what = e->u.set.proto ? "declaration" : "assignment";
                break;
            case E_DEFER:
                what = "defer";
                break;
            case E_GOTO:
                what = "goto";
                break;
            default:
                break;
        }
        if (what != NULL) {
            err(e->tk, "invalid %s : expected statement", what);
        }
    }
    switch (e->tag) {
        case E_NIL:
        case E_BOOL:
        case E_NUM:
        case E_STR:
        case E_TAG:
        case E_GTAG:
        case E_CLK:
            break;

        case E_NAT: {
            // `$id` refers to a variable
            const char* s;
            NatKind kind = nat_kind(e->tk.str, &s);
            if (kind == NAT_ERR) {
                err(e->tk, "invalid native : unknown type");
            }
            if (kind == NAT_OLD) {
                err(e->tk, "invalid native : expected ':prelude.h' "
                    "or ':prelude.c'");
            }
            int n = 0;
            for (const char* p=s; *p!='\0'; p++) {
                n += (p[0]=='$' && nat_id(p+1)>0);
            }
            if ((kind==NAT_PRE || kind==NAT_ONCE) && n>0) {
                err(e->tk, "invalid native : unexpected variable");
            }
            // C code may reach any state: never closed (atmos-threads#4g)
            for (Proto* p=PROTO; p!=NULL; p=p->up) {
                p->nat = 1;
            }
            e->vars = xalloc((n+1) * sizeof(Var*));
            n = 0;
            for (const char* p=s; *p!='\0'; p++) {
                int len = nat_id(p+1);
                if (p[0]!='$' || len==0) {
                    continue;
                }
                char* id = xalloc(len + 1);
                memcpy(id, p+1, len);
                id[len] = '\0';
                Var* v = lookup(id);
                if (v == NULL) {
                    err(e->tk, "undeclared variable");
                }
                capture(e->tk, v);
                e->vars[n++] = v;
                p += len;
            }
            break;
        }

        case E_DOTS:
            if (!PROTO->dots) {
                err(e->tk, "invalid '...' : expected variadic function");
            }
            break;

        case E_ACC:
            if (special(e) != SP_NONE) {
                err(e->tk, "expected call syntax");
            }
            e->var = lookup(e->tk.str);
            if (e->var!=NULL && e->stage && iter_pipe(e->tk.str)) {
                // a declared name that is also a pipe of `iter` (#204.1)
                err(e->tk, "invalid pipe : '%s' is declared here; write "
                    "'iter.%s' for the pipe of iter, or '(%s)' for this one",
                    e->tk.str, e->tk.str, e->tk.str);
            }
            if (e->var==NULL && e->stage) {
                if (stage_iter(e)) {
                    res(e);
                    break;
                }
            }
            if (e->var == NULL) {
                for (int i=0; STDS[i]!=NULL; i++) {
                    if (!strcmp(STDS[i], e->tk.str)) {
                        err(e->tk, "undeclared variable : a standard "
                            "module needs 'import %s'", e->tk.str);
                    }
                }
                err(e->tk, "undeclared variable");
            }
            capture(e->tk, e->var);
            break;

        case E_INDEX:
            res(e->u.index.t);
            res(e->u.index.idx);
            if (e->u.index.kind==IDX_EXPR && e->u.index.idx->tag==E_TAG) {
                FLDS = realloc(FLDS, (NFLDS+1) * sizeof(Expr*));
                FLDS[NFLDS++] = e;
                Expr* t = e->u.index.t;
                if (t->tag==E_ACC && t->var!=NULL && t->var->nfld>=0) {
                    t->var->nfld++;
                }
            }
            if (e->u.index.idx != NULL) {
                no_ctor(e->u.index.idx, "index");
            }
            // `string.format` is removed (atmos-threads, 2026-12-13): an
            // error at compile time, not `nil` at run time
            if (e->u.index.t->tag==E_ACC && e->u.index.t->var!=NULL &&
                e->u.index.t->var->std!=NULL &&
                !strcmp(e->u.index.t->var->std, "string") &&
                e->u.index.idx!=NULL && e->u.index.idx->tag==E_TAG &&
                !strcmp(e->u.index.idx->tk.str, ":format"))
            {
                err(e->u.index.idx->tk, "invalid field : string.format is removed : use to.stringf");
            }
            break;

        case E_TABLE:
            for (int i=0; i<e->u.table.vs.n; i++) {
                res(e->u.table.ks.v[i]);
                res(e->u.table.vs.v[i]);
                if (e->u.table.ks.v[i] != NULL) {
                    no_ctor(e->u.table.ks.v[i], "index");
                }
            }
            break;

        case E_TAGGED:
            res(e->u.tagged.e);
            break;

        case E_UNO:
            // `move e` is only a name of a list, or the last expression of
            // a thread or of a lock (the parser marks them)
            if (!strcmp(e->tk.str,"move") && (e->u.uno.shr<3 || e->u.uno.shr>6)) {
                err(e->tk, "invalid move : expected the list or the last "
                    "expression of a thread or of a lock");
            }
            res(e->u.uno.e);
            if (!strcmp(e->tk.str,"unpin") || !strcmp(e->tk.str,"move")) {
                fld_place(e->u.uno.e);
            }
            // `&` of a function written in place: the compiler knows if it
            // is frozen, the check goes to compile time (atmos-lang#82)
            if (!strcmp(e->tk.str,"&")) {
                Expr* f = e->u.uno.e;
                while (f->tag == E_PARENS) {
                    f = f->u.parens.e;
                }
                if (f->tag==E_PROTO && f->proto!=NULL && !f->proto->task) {
                    AMPS = realloc(AMPS, (NAMPS+1) * sizeof(Expr*));
                    AMPS[NAMPS++] = e;
                }
            }
            // move x in a list: the variable goes on, with nil: a `var`
            if (!strcmp(e->tk.str,"move") && (e->u.uno.shr==3 || e->u.uno.shr==5)) {
                Var* x = e->u.uno.e->var;
                if (x!=NULL && x->kind==V_PIN) {
                    err(e->u.uno.e->tk, "invalid move : pinned variable "
                        "(expected 'var')");
                }
                if (x==NULL || x->kind!=V_VAR) {
                    err(e->u.uno.e->tk, "invalid move : expected 'var' variable "
                        "(a copy is data.copy(%s))", e->u.uno.e->tk.str);
                }
            }
            // share x: a `var` is left with nil; a `pin` gives its value
            // only by `share unpin x` (atmos-pin#39); a `val` keeps it
            if (!strcmp(e->tk.str,"monitor") && e->u.uno.mv!=NULL) {
                Expr* x = e->u.uno.e;
                if (x->var!=NULL && x->var->kind==V_PIN) {
                    err(x->tk, "invalid monitor : expected 'monitor unpin %s'",
                        x->tk.str);
                }
                if (x->var==NULL || x->var->kind!=V_VAR) {
                    err(x->tk, "invalid monitor : expected 'var' variable "
                        "(a copy is data.copy(%s))", x->tk.str);
                }
                e->u.uno.mv = NULL;
            }
            // unpin x: only a `pin` gives its value (atmos-pin#39)
            if (!strcmp(e->tk.str,"unpin") && e->u.uno.e->tag==E_ACC) {
                Var* x = e->u.uno.e->var;
                if (x==NULL || x->kind!=V_PIN) {
                    err(e->u.uno.e->tk, e->u.uno.shr ?
                        "invalid unmonitor : expected pin variable" :
                        "invalid unpin : expected pin variable");
                }
                if (x->pmut) {
                    x->pset = 1;
                    x->boxed = x->boxed || x->pcap;
                }
            }
            break;

        case E_BIN:
            res(e->u.bin.e1);
            res(e->u.bin.e2);
            if (!strcmp(e->tk.str,"??") || !strcmp(e->tk.str,"!?")) {
                no_bare_str(e->u.bin.e1);
                no_bare_str(e->u.bin.e2);
            }
            if (!strcmp(e->tk.str,"==") || !strcmp(e->tk.str,"!=")) {
                no_str_eq(e->u.bin.e1);
                no_str_eq(e->u.bin.e2);
                // a string was reported above, once
                if (!is_str(e->u.bin.e1)) {
                    no_ctor(e->u.bin.e1, e->tk.str);
                }
                if (!is_str(e->u.bin.e2)) {
                    no_ctor(e->u.bin.e2, e->tk.str);
                }
            }
            break;

        case E_CALL:
            if (bit_call(e)) {
                res(e);
                break;
            }
            e->u.call.sp = special(e->u.call.f);
            // goto ::done::: only a task has an end to jump to
            if (e->u.call.gdone && (PROTO==NULL || !PROTO->task)) {
                err(e->tk, "invalid goto : unknown label ::done::");
            }
            switch (e->u.call.sp) {
                case SP_NONE:
                    res(e->u.call.f);
                    break;
                case SP_BREAK:
                case SP_UNTIL:
                case SP_WHILE:
                case SP_SKIP:
                    if (LOOPS == 0) {
                        err(e->u.call.f->tk,
                            "invalid %s : expected enclosing loop",
                            e->u.call.f->tk.str);
                    }
                    break;
                default:
                    break;
            }
            // skip cnd: a single condition, no values (atmos#217)
            if (e->u.call.sp==SP_SKIP && e->u.call.es.n>1) {
                err(e->u.call.f->tk, "invalid skip : expected a single "
                    "condition");
            }
            if (e->u.call.f->tag==E_ACC && !strcmp(e->u.call.f->tk.str,"$open")) {
                // a clause, `var func f (x :T) {...}`: its body runs when
                // `f` is called, and counts for the references to `f`
                // made after it
                List* es = &e->u.call.es;
                for (int i=0; i<es->n; i++) {
                    int defer = (es->v[i]->tag == E_PROTO);
                    // the function that gets the clause is not called
                    int off = (i == 0);
                    REACH_DEFER += defer;
                    REACH_OFF   += off;
                    res(es->v[i]);
                    REACH_OFF   -= off;
                    REACH_DEFER -= defer;
                    // the direct calls of `bit` are the operation itself
                    if (off && bit_field(es->v[0])!=NULL) {
                        err(es->v[0]->u.index.idx->tk, "invalid clause : bit.%s takes no clauses",
                            bit_field(es->v[0])+1);
                    }
                    if (defer && es->v[0]->tag==E_ACC && es->v[0]->var!=NULL) {
                        Var* f = es->v[0]->var;
                        f->clauses = realloc(f->clauses,
                            (f->nclauses+1) * sizeof(Expr*));
                        f->clauses[f->nclauses++] = es->v[i];
                    }
                }
            } else {
                res_list(&e->u.call.es);
            }
            // an exit gives its values away, as the value of a block
            if (PROTO != NULL) {
                List* as = &e->u.call.es;
                if (e->u.call.sp==SP_RETURN && FUN_SCOPE!=NULL) {
                    for (int i=0; i<as->n; i++) {
                        giveaway(as->v[i], FUN_SCOPE);
                    }
                } else if (e->u.call.sp==SP_BREAK && LOOP_SCOPE!=NULL) {
                    for (int i=0; i<as->n; i++) {
                        giveaway(as->v[i], LOOP_SCOPE);
                    }
                } else if ((e->u.call.sp==SP_UNTIL || e->u.call.sp==SP_WHILE)
                           && LOOP_SCOPE!=NULL)
                {
                    // until c, v: the values after the condition
                    for (int i=1; i<as->n; i++) {
                        giveaway(as->v[i], LOOP_SCOPE);
                    }
                } else if (e->u.call.sp==SP_ESCAPE && as->n>1 &&
                           as->v[0]->tag==E_TAG)
                {
                    // the innermost `do` with that tag, or a prefix
                    const char* t = as->v[0]->tk.str;
                    for (DoEsc* x=DOS; x!=NULL; x=x->up) {
                        size_t n = strlen(x->tag);
                        if (strncmp(t,x->tag,n)==0 && (t[n]=='\0' || t[n]=='.')) {
                            for (int i=1; i<as->n; i++) {
                                giveaway(as->v[i], x->sc);
                            }
                            break;
                        }
                    }
                }
            }
            break;

        case E_PARENS:
            res(e->u.parens.e);
            break;

        case E_LIST:
            res_list(&e->u.list.es);
            break;

        case E_WHERE:
            // locals are visible in the clause and in the expression
            scope_push();
            // the expression is the last statement of a block
            res_stmts(&e->u.where.dcls, 1);
            res_in(e->u.where.e, isvoid, 1);
            scope_pop();
            break;

        case E_DCL: {
            // `var func f (x :T)` (atmos-oo#13): if `f` is visible, the
            // clause enters it, with no new declaration: `set f = $open(f,
            // ...)` if it is a `var` (a plain function there becomes the
            // default clause of a new one), or just `$open(f, ...)`, which
            // requires an open function; otherwise `f` is declared, and
            // the first clause opens it
            if (e->u.dcl.open) {
                Expr* call = e->u.dcl.set;
                Expr* cur  = call->u.call.es.v[0];
                Var*  v    = lookup(e->u.dcl.ids[0].str);
                if (v != NULL) {
                    if (v->kind == V_VAR) {
                        Expr* dst = xalloc(sizeof(Expr));
                        *dst = *cur;
                        e->tag = E_SET;
                        memset(&e->u, 0, sizeof(e->u));
                        list_add(&e->u.set.dsts, dst);
                        e->u.set.src = call;
                    } else {
                        call->u.call.es.v[2]->tk.str = "false";
                        e->tag = E_CALL;
                        e->u.call = call->u.call;
                    }
                    STMT = 1;
                    res(e);
                    break;
                }
                cur->tag = E_NIL;
                cur->tk.str = "nil";
            }
            if (e->u.dcl.rec) {
                // `val func f`: the body sees `f`, to call itself
                VarKind rk = !strcmp(e->tk.str,"var") ? V_VAR :
                             !strcmp(e->tk.str,"pin") ? V_PIN : V_VAL;
                e->vars = xalloc(sizeof(Var*));
                e->vars[0] = declare(e->u.dcl.ids[0], rk);
                e->vars[0]->pmut = e->u.dcl.mut;
                e->vars[0]->def = e->u.dcl.set;
                SELF = e->vars[0];
                {
                    int defer = (e->u.dcl.set->tag==E_PROTO && reach_top());
                    REACH_DEFER += defer;
                    res(e->u.dcl.set);
                    REACH_DEFER -= defer;
                }
                break;
            }
            if (e->u.dcl.n==1 && !strcmp(e->tk.str,"pin")) {
                spawns_pin(e->u.dcl.set);
            }
            // the initialization does not see the new variables
            {
                // `val f = func ...` at the top of a file
                int defer = (e->u.dcl.set!=NULL && e->u.dcl.set->tag==E_PROTO &&
                             e->u.dcl.n==1 && reach_top());
                REACH_DEFER += defer;
                res(e->u.dcl.set);
                REACH_DEFER -= defer;
            }
            VarKind kind = !strcmp(e->tk.str,"var") ? V_VAR :
                           !strcmp(e->tk.str,"pin") ? V_PIN : V_VAL;
            e->vars = xalloc(e->u.dcl.n * sizeof(Var*));
            DCL_STD = (e->u.dcl.n==1 && kind==V_VAL) ? std_of(e->u.dcl.set) : NULL;
            for (int i=0; i<e->u.dcl.n; i++) {
                e->vars[i] = declare(e->u.dcl.ids[i], kind);
                e->vars[i]->pmut = e->u.dcl.mut;
                e->vars[i]->std  = DCL_STD;
            }
            DCL_STD = NULL;
            if (e->u.dcl.n == 1) {
                e->vars[0]->init = e->u.dcl.set;
                Expr* im = lit_strip(e->u.dcl.set);
                if (kind==V_VAL && im!=NULL && im->tag==E_IMPORT) {
                    IMPS = realloc(IMPS, (NIMPS+1) * sizeof(Var*));
                    IMPS[NIMPS++] = e->vars[0];
                }
            }
            if (e->u.dcl.n==1 && e->u.dcl.set!=NULL &&
                e->u.dcl.set->tag==E_PROTO)
            {
                e->vars[0]->def = e->u.dcl.set;
            }
            // pin t = spawn T(), as the last statement of its block: the
            // task is aborted at once, as a spawn in that position
            if (kind==V_PIN && isvoid && tail) {
                spawns_of(e->u.dcl.set);
            }
            break;
        }

        case E_SET:
            // `func f` and `task T` declare a top-level variable: in a
            // block, they need `val` (atmos-lang#166)
            if (e->u.set.proto && e->u.set.dsts.v[0]->tag==E_ACC &&
                !SCOPE->top)
            {
                err(e->tk, "invalid %s : expected 'val %s' inside a block",
                    e->tk.str, e->tk.str);
            }
            {
                // `func f`, `task T` at the top of a file: the body runs
                // when `f` is called
                int defer = (e->u.set.proto && e->u.set.src!=NULL &&
                             e->u.set.src->tag==E_PROTO && reach_top());
                REACH_DEFER += defer;
                res(e->u.set.src);
                REACH_DEFER -= defer;
            }
            for (int i=0; i<e->u.set.dsts.n; i++) {
                Expr* dst = e->u.set.dsts.v[i];
                REACH_OFF++;
                res(dst);
                REACH_OFF--;
                fld_place(dst);
                // a `pin var` may be assigned: it owns the new value,
                // and releases the old one
                if (dst->tag==E_ACC && dst->var->kind==V_PIN &&
                    dst->var->pmut)
                {
                    dst->var->pset = 1;
                    dst->var->boxed = dst->var->boxed || dst->var->pcap;
                } else if (dst->tag==E_ACC && dst->var->kind!=V_VAR &&
                           e->u.set.op!=NULL && !strcmp(e->u.set.op,"++"))
                {
                    // `set x ++= e` extends the table of `x` in place,
                    // which needs no reassignment
                } else if (dst->tag==E_ACC && dst->var->hfunc &&
                           e->u.set.proto)
                {
                    // `func f` at the top level is a constant: its own
                    // definition, or a clause that extends it
                    Expr* src = e->u.set.src;
                    int clause = (src->tag==E_CALL &&
                        src->u.call.f->tag==E_ACC &&
                        !strcmp(src->u.call.f->tk.str,"$open"));
                    if (dst->var->def!=NULL && !clause) {
                        err(dst->tk, "invalid declaration : '%s' is already "
                            "declared", dst->tk.str);
                    }
                } else if (dst->tag==E_ACC && dst->var->csym!=NULL) {
                    // a name of the runtime (atmos#108b)
                    const char* id = dst->tk.str;
                    const char* kw = e->u.set.proto ? "func" : "set";
                    err(dst->tk, "invalid %s : '%s' is a builtin and cannot be "
                        "redefined", kw, id);
                } else if (dst->tag==E_ACC && dst->var->kind!=V_VAR) {
                    err(dst->tk, "invalid set : expected mutable variable");
                }
                // set g = func () { g }: the function holds the box of
                // `g`, which holds the function, a cycle that no pin owns
                if (dst->tag==E_ACC && dst->var->kind==V_VAR &&
                    e->u.set.src->tag==E_PROTO && e->u.set.src->proto!=NULL)
                {
                    Proto* p = e->u.set.src->proto;
                    for (int j=0; j<p->ncaps; j++) {
                        if (p->caps[j] == dst->var) {
                            warn(dst->tk, "unpinned cycle : the function "
                                "refers to '%s', which holds it (expected "
                                "'val func %s' or 'pin var %s')", dst->tk.str,
                                dst->tk.str, dst->tk.str);
                            break;
                        }
                    }
                }
                // `task T () {...}` defines `T`, if nothing else sets it
                if (dst->tag == E_ACC) {
                    if (e->u.set.proto && dst->var->def==NULL) {
                        dst->var->def = e->u.set.src;
                    } else {
                        dst->var->redef = 1;
                    }
                }
            }
            break;

        case E_BLOCK:
            res_block(e, isvoid);
            break;

        case E_DO:
            if (e->u.xdo.esc) {
                // the scope of the block, for an `escape` that reaches it
                DoEsc x = { e->tk.str, NULL, DOS };
                scope_push();
                x.sc = SCOPE;
                DOS = &x;
                res_stmts(&e->u.xdo.blk->u.block.es, isvoid);
                DOS = x.up;
                scope_pop();
            } else {
                res_block(e->u.xdo.blk, isvoid);
            }
            break;

        case E_DEFER: {
            if (e->u.defer.blk == NULL) {
                break;
            }
            // a loop does not reach into a defer
            int loops = LOOPS;
            LOOPS = 0;
            DEFERS++;
            res_block(e->u.defer.blk, 1);
            DEFERS--;
            LOOPS = loops;
            break;
        }

        case E_IFS:
            res(e->u.ifs.head);
            if (e->u.ifs.head != NULL) {
                no_bare_str(e->u.ifs.head);
            }
            for (int i=0; i<e->u.ifs.n; i++) {
                Case* c = &e->u.ifs.cases[i];
                // lambdas in cases are expanded in place
                if (c->test) {
                    c->cnd->u.proto.inl = 1;
                }
                // (a variadic one is called, to bind its `...`)
                if (c->body->tag==E_PROTO && !c->body->u.proto.dots) {
                    c->body->u.proto.inl = 1;
                }
                res(c->cnd);
                if (e->u.ifs.head!=NULL && !c->test) {
                    no_bare_str(c->cnd);
                }
                res_in(c->body, isvoid, 1);
            }
            break;

        case E_LOOP:
            res(e->u.loop.itr);
            scope_push();
            e->vars = xalloc(e->u.loop.n * sizeof(Var*));
            for (int i=0; i<e->u.loop.n; i++) {
                e->vars[i] = declare(e->u.loop.ids[i], V_VAL);
            }
            LOOPS++;
            {
                Scope* ls = LOOP_SCOPE;
                LOOP_SCOPE = SCOPE;
                res_block(e->u.loop.blk, 1);
                LOOP_SCOPE = ls;
            }
            LOOPS--;
            scope_pop();
            break;

        case E_CATCH:
            res(e->u.xcatch.cnd);
            res_block(e->u.xcatch.blk, isvoid);
            break;

        case E_ME:
            for (Proto* p=PROTO; p!=NULL; p=p->up) {
                p->pub = 1;
                if (p->task && !p->blk_own) {
                    break;
                }
            }
            break;

        case E_SPAWN:
            res(e->u.spawn.ctx);
            if (e->u.spawn.cpat != NULL) {
                res_patt(e->u.spawn.cpat);
            }
            if (e->u.spawn.gpat != NULL) {
                res_patt(e->u.spawn.gpat);
            }
            res(e->u.spawn.pool);
            res(e->u.spawn.f);
            res_list(&e->u.spawn.args);
            if (isvoid && tail && e->u.spawn.pool==NULL) {
                spawns_add(e);
            }
            break;

        case E_TASKS:
            res(e->u.tasks.ctx);
            if (e->u.tasks.cpat != NULL) {
                res_patt(e->u.tasks.cpat);
            }
            if (e->u.tasks.gpat != NULL) {
                res_patt(e->u.tasks.gpat);
            }
            res(e->u.tasks.n);
            res(e->u.tasks.f);
            break;

        case E_EMIT:
            chk_mod(e->tk, "emit");
            res(e->u.emit.to);
            res(e->u.emit.e);
            break;

        case E_AWAIT:
            if (e == MOD_AWT) {
                chk_await(e->tk, "await");
            } else {
                chk_susp(e->tk, "await");
            }
            res_patt(e->u.await.p);
            break;

        case E_IMPORT: {
            Mod* m = &MODS[e->u.import.mod];
            m->nimp++;
            m->nread += isvoid;
            if (e->u.import.blk == NULL) {
                // a module imported before: its value
                e->var = m->var;
                break;
            }
            // the body of a module: a task with no enclosing function,
            // with names of its own, above which are only the names of
            // the environments and of the runtime
            int    mod = MOD;
            Proto* up  = PROTO;
            Scope* sc  = SCOPE;
            int    loops = LOOPS;
            int    defers = DEFERS;
            MOD   = e->u.import.mod;
            PROTO = NULL;
            LOOPS  = 0;
            DEFERS = 0;
            Proto* p = proto_new(0, 1);
            p->module = 1;
            e->proto  = p;
            PROTO = p;
            SCOPE = SCOPE_MAIN;
            scope_push();
            SCOPE->top    = 1;
            SCOPE->closed = 1;
            List* es = &e->u.import.blk->u.block.es;
            hoist(es);
            int sb = SBLKS;
            SBLKS = 0;
            Expr* ma = MOD_AWT;
            MOD_AWT = es->v[es->n-1];
            res_stmts(es, 1);
            MOD_AWT = ma;
            SBLKS = sb;
            // the value of the module: `val $mod`, before the await
            Expr* dcl = es->v[es->n-2];
            m->var = dcl->vars[0];
            e->var = m->var;
            SCOPE  = sc;
            PROTO  = up;
            MOD    = mod;
            LOOPS  = loops;
            DEFERS = defers;
            break;
        }

        case E_SPAWN_BLK:
            // a transparent block has no reference: no tag (atmos#216)
            if (e->u.sblk.tag.str != NULL) {
                err(e->u.sblk.tag, "invalid spawn : unexpected tag : "
                    "a transparent task has no reference (use 'pin t = "
                    "spawn %s {...}')", e->u.sblk.tag.str);
            }
            // a transparent block shares the frame of its task
            chk_await(e->tk, "spawn");
            SBLKS++;
            res_block(e->u.sblk.blk, 1);
            SBLKS--;
            if (isvoid && tail) {
                spawns_add(e);
            } else if (tail) {
                // the value of a block whose value is used (#204.1b):
                // `val x = if c => spawn {...}`, awaits or not; a `pin`
                // holds it (spawns_pin)
                err(e->tk, "invalid spawn : a spawn block has no value and "
                    "dies with its block; hold it with a 'pin' or a pool");
            } else if (!isvoid) {
                // `[a = spawn {...}]`, `f(spawn {...})`: it was a silent nil
                // (the author, 2026-12-27)
                err(e->tk, "invalid spawn : a spawn block has no value; use "
                    "a named task");
            }
            break;

        case E_LABEL:
            break;
        case E_GOTO:
            res(e->u.xgoto.e);
            break;

        case E_PAR:
            chk_susp(e->tk, "par");
            for (int i=0; i<e->u.par.blks.n; i++) {
                // a branch is aborted when it ends, with its tasks
                res_block(e->u.par.blks.v[i], 1);
            }
            break;

        case E_MUTE:
            chk_mod(e->tk, "mute");
            res(e->u.mute.t);
            res_list(&e->u.mute.args);
            for (int i=0; i<e->u.mute.nf; i++) {
                res_patt(e->u.mute.fs[i]);
            }
            break;

        case E_CTX_FN:
            res(e->u.ctxfn.f);
            break;

        case E_CONTEXT:
            if (e->u.context.patt != NULL) {
                res_patt(e->u.context.patt);
            }
            if (e->u.context.pair != NULL) {
                res(e->u.context.pair);
            }
            chk_susp(e->tk, "context");
            res_block(e->u.context.blk, 1);
            break;

        case E_MUTE_ON:
            chk_susp(e->tk, "mute");
            for (int i=0; i<e->u.mute_on.nf; i++) {
                res_patt(e->u.mute_on.fs[i]);
            }
            res_block(e->u.mute_on.blk, 1);
            break;

        case E_SOLO:
            chk_susp(e->tk, (e->u.solo.kind == 1) ? "stage" : "solo");
            for (int i=0; i<e->u.solo.nf; i++) {
                res_patt(e->u.solo.fs[i]);
            }
            res_block(e->u.solo.blk, 1);
            break;

        case E_PROTO: {
            // a loop does not reach into a function
            int loops  = LOOPS;
            int defers = DEFERS;
            if (e->u.proto.thread == 1) {
                chk_susp(e->tk, "thread");
            }
            // the body of a lock (#3): a function with the rules of the
            // body of a thread, no await, no other lock
            int lock = (e->u.proto.thread == 2);
            if (lock) {
                if (LOCKS > 0) {
                    err(e->tk, "invalid lock : unexpected enclosing lock");
                }
                LOCKS++;
            }
            if (!e->u.proto.inl) {
                LOOPS  = 0;
                DEFERS = 0;
                e->proto = proto_new(e->u.proto.dots, e->u.proto.task);
                e->proto->thread = e->u.proto.thread;
                e->proto->blk_own = e->u.proto.blk_own;
                e->proto->tk     = e->tk;
                PROTO = e->proto;
            }
            scope_push();
            e->vars = xalloc(e->u.proto.n * sizeof(Var*));
            for (int i=0; i<e->u.proto.n; i++) {
                e->vars[i] = declare(e->u.proto.pars[i], V_PAR);
            }
            // the value of a function goes to its caller, and the one
            // of a lambda expanded in place is the one of its case
            {
                Scope* fs = FUN_SCOPE;
                Scope* ls = LOOP_SCOPE;
                DoEsc* ds = DOS;
                if (!e->u.proto.inl) {
                    FUN_SCOPE  = SCOPE;
                    LOOP_SCOPE = NULL;
                    DOS        = NULL;
                }
                res_block(e->u.proto.blk,
                    e->u.proto.inl ? isvoid : e->u.proto.task);
                FUN_SCOPE  = fs;
                LOOP_SCOPE = ls;
                DOS        = ds;
            }
            if (lock) {
                LOCKS--;
            }
            scope_pop();
            if (!e->u.proto.inl) {
                PROTO = PROTO->up;
            }
            LOOPS  = loops;
            DEFERS = defers;
            break;
        }
    }
}

Var** resolver_main (Expr* prog, int* n) {
    // runtime globals
    scope_push();
    for (int i=0; BUILTINS[i][0]!=NULL; i++) {
        Tk tk;
        memset(&tk, 0, sizeof(tk));
        tk.tag = TK_ID;
        tk.str = BUILTINS[i][0];
        declare(tk, V_VAL)->csym = BUILTINS[i][1];
    }

    // main block: its variables are static
    PROTO_MAIN = proto_new(1, 1);
    PROTO = PROTO_MAIN;
    scope_push();
    SCOPE->top = 1;
    SCOPE_MAIN = SCOPE;
    hoist(&prog->u.block.es);
    res_stmts(&prog->u.block.es, 1);
    scope_pop();
    scope_pop();
    // every hiding of a name, then stop (sdl-snxkx finding 40)
    err_end();
    chk_spawns();
    closed_all();
    amp_all();
    thread_all();
    reach_all();
    err_end();

    *n = NGLOBALS;
    return GLOBALS;
}

///////////////////////////////////////////////////////////////////////////////
// CLOSED FUNCTIONS (atmos-const#8a, atmos-threads#4c.1)
///////////////////////////////////////////////////////////////////////////////

// The names of the runtime that are not constants: `_G` and `atmos` are
// mutable tables; `print` is open: it calls the clauses of `to.string`
// (atmos-threads, 2026-12-13), so a function that calls it is not frozen.
static int builtin_konst (const char* id) {
    static const char* NO[] = {
        "_G", "atmos", "print", "$open", "$super", "$super_task",
        NULL
    };
    for (int i=0; NO[i]!=NULL; i++) {
        if (!strcmp(NO[i], id)) {
            return 0;
        }
    }
    return 1;
}

// For a thread: a function that calls C is frozen if it is otherwise
// (`tclosed`, atmos-threads#6).
static int KONST_THR = 0;

// An expression that is known to give a constant.
static int expr_konst (Expr* e) {
    if (e == NULL) {
        return 0;
    }
    switch (e->tag) {
        case E_STR:
            return 1;
        case E_NIL: case E_BOOL: case E_NUM: case E_TAG: case E_GTAG:
        case E_CLK:
            return 1;
        case E_PARENS:
            return expr_konst(e->u.parens.e);
        case E_TABLE:
            return e->u.table.konst;
        case E_TAGGED:
            return e->u.tagged.e->tag==E_TABLE && e->u.tagged.e->u.table.konst;
        case E_UNO:
            return !strcmp(e->tk.str, "&");
        case E_PROTO:
            return e->proto!=NULL &&
                   (KONST_THR ? e->proto->tclosed : e->proto->closed);
        case E_CALL: {
            // a standard module: a frozen table, except `to`, whose
            // functions are open (atmos-iter#30a)
            const char* std = std_of(e);
            return std!=NULL && strcmp(std, "to");
        }
        default:
            return 0;
    }
}

// A global name whose value is a constant.
static int var_konst (Var* v) {
    if (v->csym != NULL) {
        return builtin_konst(v->tk.str);
    }
    if (v->env || v->kind==V_VAR || v->pmut || v->redef) {
        return 0;
    }
    if (v->def != NULL) {
        return expr_konst(v->def);
    }
    return expr_konst(v->init);
}

// At the top of a file: the main one, or an imported module.
static int reach_top (void) {
    return (PROTO==PROTO_MAIN || PROTO->module) && SCOPE->top;
}

static int reach_after (Tk a, Tk at) {
    return a.file==at.file &&
           (a.lin>at.lin || (a.lin==at.lin && a.sep>at.sep));
}

static Var* reach_var (Var* v, Tk at, Var** seen, int* n);

static Var* reach_proto (Expr* d, Tk at, Var** seen, int* n) {
    if (d==NULL || d->tag!=E_PROTO || d->proto==NULL) {
        return NULL;
    }
    Proto* p = d->proto;
    for (int j=0; j<p->ngrefs; j++) {
        Var* w = p->grefs[j];
        if (w->csym != NULL) {
            continue;
        }
        Var* b = reach_var(w, at, seen, n);
        if (b != NULL) {
            return b;
        }
    }
    return NULL;
}

// The first global declared after `at` that a use of `v` at `at` may
// reach: `v` itself, or one that the function that it names reaches.
static Var* reach_var (Var* v, Tk at, Var** seen, int* n) {
    for (int i=0; i<*n; i++) {
        if (seen[i] == v) {
            return NULL;
        }
    }
    seen[(*n)++] = v;
    if (reach_after(v->tk, at)) {
        return v;
    }
    Expr* d = (v->def != NULL) ? v->def : v->init;
    if (d!=NULL && d->tag==E_SET) {
        d = d->u.set.src;
    }
    if (d!=NULL && d->tag==E_CALL && d->u.call.f->tag==E_ACC &&
        !strcmp(d->u.call.f->tk.str,"$open") && d->u.call.es.n>3)
    {
        // the first clause of an open function
        d = d->u.call.es.v[3];
    }
    Var* b = reach_proto(d, at, seen, n);
    // the clauses that it had got by then
    for (int i=0; b==NULL && i<v->nclauses; i++) {
        if (!reach_after(v->clauses[i]->tk, at)) {
            b = reach_proto(v->clauses[i], at, seen, n);
        }
    }
    return b;
}

static void reach_all (void) {
    Var** seen = xalloc((NGLOBALS+8) * sizeof(Var*));
    for (int i=0; i<NREACH; i++) {
        int n = 0;
        Var* v = REACH[i].v;
        Var* b = reach_var(v, REACH[i].tk, seen, &n);
        if (b == v) {
            err(REACH[i].tk, "invalid access : '%s' is declared after "
                "(line %d)", v->tk.str, v->tk.lin);
        } else if (b != NULL) {
            err(REACH[i].tk, "invalid access : '%s' reaches '%s', declared "
                "after (line %d)", v->tk.str, b->tk.str, b->tk.lin);
        }
    }
}

static void closed_all (void) {
    for (int i=0; i<NPROTOS; i++) {
        Proto* p = PROTOS[i];
        p->closed = (p!=PROTO_MAIN && !p->module && !p->task && !p->nat);
    }
    // the largest set: functions that call each other may all be closed
    int chg = 1;
    while (chg) {
        chg = 0;
        for (int i=0; i<NPROTOS; i++) {
            Proto* p = PROTOS[i];
            if (!p->closed) {
                continue;
            }
            for (int j=0; j<p->ngrefs; j++) {
                if (!var_konst(p->grefs[j])) {
                    p->closed = 0;
                    chg = 1;
                    break;
                }
            }
            // a closure: each capture is a `val` declared with a known
            // constant, as a global read by name (data#10)
            for (int j=0; p->closed && j<p->ncaps; j++) {
                if (!var_konst(p->caps[j])) {
                    p->closed = 0;
                    chg = 1;
                }
            }
        }
    }
}

// `&` of a function written in place that is not frozen: the error of
// the run time, at compile time, with the first name that opens it.
static void amp_all (void) {
    for (int i=0; i<NAMPS; i++) {
        Expr* f = AMPS[i]->u.uno.e;
        while (f->tag == E_PARENS) {
            f = f->u.parens.e;
        }
        Proto* p = f->proto;
        if (p->closed) {
            continue;
        }
        const char* why = NULL;
        for (int j=0; why==NULL && j<p->ncaps; j++) {
            if (!var_konst(p->caps[j])) {
                why = p->caps[j]->tk.str;
            }
        }
        for (int j=0; why==NULL && j<p->ngrefs; j++) {
            if (!var_konst(p->grefs[j])) {
                why = p->grefs[j]->tk.str;
            }
        }
        if (why != NULL) {
            err(AMPS[i]->tk, "invalid '&' : expected constant : got open "
                "function : '%s' is not a constant", why);
        } else {
            err(AMPS[i]->tk, "invalid '&' : expected constant : got open "
                "function : native code");
        }
    }
}

// A thread reaches only frozen or static globals (atmos-threads#4c.1),
// and frozen functions, which may call C (#6): the fixpoint of
// `closed_all` with no rule on native literals.
static void thread_all (void) {
    KONST_THR = 1;
    for (int i=0; i<NPROTOS; i++) {
        Proto* p = PROTOS[i];
        p->tclosed = (p!=PROTO_MAIN && !p->module && !p->task && p->ncaps==0);
    }
    int chg = 1;
    while (chg) {
        chg = 0;
        for (int i=0; i<NPROTOS; i++) {
            Proto* p = PROTOS[i];
            if (!p->tclosed) {
                continue;
            }
            for (int j=0; j<p->ngrefs; j++) {
                if (!var_konst(p->grefs[j])) {
                    p->tclosed = 0;
                    chg = 1;
                    break;
                }
            }
        }
    }
    for (int i=0; i<NPROTOS; i++) {
        Proto* p = PROTOS[i];
        if (!p->thread) {
            continue;
        }
        for (int j=0; j<p->ngrefs; j++) {
            Var* v = p->grefs[j];
            if (!var_konst(v)) {
                err(p->tk, "invalid %s : '%s' is not a constant "
                    "(expected a 'val' of '&[...]', '&import ...' or a "
                    "frozen function)",
                    (p->thread == 2) ? "lock" : "thread", v->tk.str);
            }
        }

    }
    KONST_THR = 0;
}

int resolver_globals (int mod, Var*** vs) {
    Var** l = xalloc((NGLOBALS+1) * sizeof(Var*));
    int n = 0;
    for (int i=0; i<NGLOBALS; i++) {
        if (GLOBALS[i]->mod == mod) {
            l[n++] = GLOBALS[i];
        }
    }
    *vs = l;
    return n;
}

///////////////////////////////////////////////////////////////////////////////
// FIELDS KNOWN AT COMPILE TIME
///////////////////////////////////////////////////////////////////////////////

// `m.x`, of `val m = import "f"`, is the name `x` of the module, read with
// no search, when the table of the module is only read: in the whole
// program, each import of it is a `val` whose uses are all `m.x`, or its
// value is ignored. A `set m.x`, `val n = m`, or `$m` in a native keeps
// the table.
//
// `K.x`, of `val K = &[...]`, is its literal, or is read at the entry where
// the constructor puts it (`a_index_at`, which checks the entry). So is
// a field of a module that is not a name.

// A literal table that an expression is known to give. `konst`: it is a
// constant, as what is written inside it. `fixed`: the table of a module
// that is only read.
typedef struct Lit {
    Expr* t;
    int   konst;
    int   fixed;
} Lit;

static Expr* lit_strip (Expr* e) {
    while (e != NULL) {
        if (e->tag == E_PARENS) {
            e = e->u.parens.e;
        } else if (e->tag == E_TAGGED) {
            e = e->u.tagged.e;
        } else if (e->tag==E_UNO && !strcmp(e->tk.str,"&")) {
            e = e->u.uno.e;
        } else {
            break;
        }
    }
    return e;
}

// A name that holds one value from its declaration on.
static int lit_name (Var* v) {
    return v!=NULL && v->csym==NULL && (v->kind==V_VAL || v->kind==V_PIN) &&
           !v->pmut && !v->env;
}

// Position in the constructor `t` of the last entry `[x=...]`, and in
// `ent` its place among the entries with keys. -1 if there is none, or if
// a key is computed, which may be the same one.
static int lit_find (Expr* t, const char* x, int* ent) {
    int ret = -1;
    int n   = 0;
    for (int i=0; i<t->u.table.vs.n; i++) {
        Expr* k = t->u.table.ks.v[i];
        if (k == NULL) {
            continue;
        }
        if (k->tag != E_TAG) {
            return -1;
        }
        if (!strcmp(k->tk.str, x)) {
            if (ret >= 0) {
                return -1;
            }
            ret  = i;
            *ent = n;
        }
        n++;
    }
    return ret;
}

static int mod_fixed (Mod* m) {
    return m->nread == m->nimp;
}

static Lit lit_of (Expr* e, int depth) {
    Lit no = { NULL, 0, 0 };
    e = lit_strip(e);
    if (e==NULL || depth>16) {
        return no;
    }
    switch (e->tag) {
        case E_TABLE:
            return (Lit) { e, e->u.table.konst, 0 };
        case E_ACC:
            return lit_name(e->var) ? lit_of(e->var->init, depth+1) : no;
        case E_IMPORT: {
            Mod* m = &MODS[e->u.import.mod];
            if (m->var == NULL) {
                return no;
            }
            Lit l = lit_of(m->var->init, depth+1);
            // the table itself, and not another name of it
            Expr* t = lit_strip(m->var->init);
            l.fixed = (t==l.t && mod_fixed(m));
            return l;
        }
        case E_INDEX: {
            if (e->u.index.kind!=IDX_EXPR || e->u.index.idx->tag!=E_TAG) {
                return no;
            }
            Lit l = lit_of(e->u.index.t, depth+1);
            int n;
            int i = (l.t == NULL) ? -1 :
                lit_find(l.t, e->u.index.idx->tk.str, &n);
            if (i < 0) {
                return no;
            }
            Lit r = lit_of(l.t->u.table.vs.v[i], depth+1);
            // `[...]` written inside `&[...]` is a constant too
            r.konst = r.konst || l.konst;
            return r;
        }
        default:
            return no;
    }
}

// A number or a boolean, which may take the place of the read.
static int lit_value (Expr* e) {
    return e->tag==E_NUM || e->tag==E_BOOL ||
           (e->tag==E_UNO && !strcmp(e->tk.str,"-") && e->u.uno.e->tag==E_NUM);
}

static void fld_known (Expr* e) {
    Lit l = lit_of(e->u.index.t, 0);
    // only of a constant, or of a module
    Expr* b = lit_strip(e->u.index.t);
    int mod = (b->tag==E_ACC && lit_name(b->var) && b->var->init!=NULL &&
               lit_strip(b->var->init)->tag==E_IMPORT);
    if (l.t==NULL || !(l.konst || l.fixed || mod)) {
        return;
    }
    int n;
    int i = lit_find(l.t, e->u.index.idx->tk.str, &n);
    if (i < 0) {
        return;
    }
    Expr* v = l.t->u.table.vs.v[i];
    Expr* x = NULL;
    if ((l.konst || l.fixed) && lit_value(v)) {
        x = v;
    } else if (l.fixed && mod && v->tag==E_ACC && v->var!=NULL &&
               v->var->global && lit_name(v->var))
    {
        x = v;
    }
    if (x == NULL) {
        e->ent1 = n + 1;
        return;
    }
    // the node becomes the literal or the name, in its line
    Tk tk = x->tk;
    tk.file = e->tk.file;
    tk.lin  = e->tk.lin;
    e->tag  = x->tag;
    e->tk   = tk;
    e->u    = x->u;
    e->var  = x->var;
}

void resolver_fields (void) {
    for (int i=0; i<NIMPS; i++) {
        Var* v = IMPS[i];
        MODS[lit_strip(v->init)->u.import.mod].nread += (v->nuse == v->nfld);
    }
    // the reads inside others come first: `m.K.x`
    for (int i=0; i<NFLDS; i++) {
        // (a node may be in two places of the tree)
        if (FLDS[i]->tag==E_INDEX && !FLDS[i]->place) {
            fld_known(FLDS[i]);
        }
    }
}
