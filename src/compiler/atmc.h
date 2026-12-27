// Atmos compiler: shared declarations.

#ifndef ATMC_H
#define ATMC_H

#include <stddef.h>

///////////////////////////////////////////////////////////////////////////////
// AUX
///////////////////////////////////////////////////////////////////////////////

// Allocations live until the compiler exits.
void* xalloc (size_t n);
char* xstrndup (const char* s, size_t n);
char* xfmt (const char* fmt, ...);

// Contents of a file, or NULL if it cannot be read.
char* file_read (const char* path, size_t* len);

// Kinds of native literals, given by a leading tag:
//      `stmts`         C statements, evaluates to nil
//      `:prelude decls`    C declarations at file scope
//      `:number e`     C expression converted to a number: an integer
//                      or a float, according to its type in C
//      `:number.integer e`     ... always to an integer
//      `:number.float e`       ... always to a float
//      `:boolean e`    ... to a boolean
//      `:bytes e`      ... to bytes, a C string (NULL gives nil)
//      `:tag e`        ... a C string to the tag of that name (NULL gives
//                      nil; atmos#82f)
//      `:atmos e`      C expression of type AVal (owned); `:value` is
//                      its former name
typedef enum {
    NAT_STMT, NAT_PRE, NAT_INT, NAT_NUM, NAT_BOOL, NAT_STR, NAT_VAL,
    NAT_NUMBER, NAT_TAG, NAT_ERR,
    // `:prelude.c`: C that only the unit of its file has (`NAT_PRE` is
    // `:prelude.h`, which every unit has)
    NAT_ONCE,
    // `:prelude` alone, which is refused
    NAT_OLD
} NatKind;

// Kind of a native, and where its code starts.
NatKind nat_kind (const char* s, const char** code);

// Length of the identifier at `s`, as in `$id`.
int nat_id (const char* s);

///////////////////////////////////////////////////////////////////////////////
// LEXER
///////////////////////////////////////////////////////////////////////////////

typedef enum {
    TK_SYM, TK_OP, TK_TAG, TK_KEY, TK_ID,
    TK_NUM, TK_CLK, TK_NAT, TK_STR, TK_EOF
} TkTag;

typedef struct Tk {
    TkTag       tag;
    const char* str;
    int         len;
    // line, and separator counter (newlines and semicolons)
    int         lin;
    int         sep;
    // a `;` right before it (not a comment)
    int         semi;
    // source file, as an index in `FILES`
    int         file;
    // strings: delimiter and multi-line flag
    char        chr;
    int         multi;
    // clocks: duration in microseconds
    double      clk;
    // the name of the declaration being parsed, given again to the event
    // of its pattern (`val e = await P until e...`): it hides nothing
    int         same;
} Tk;

extern const char* FILENAME;

// Source files of the program: the main one, then the included ones.
#define FILES_MAX 256
extern const char* FILES[FILES_MAX];
extern int NFILES;

// Modules: the program (0), and each file reached by `import`, in
// order. A module is compiled to a C unit of its own. A file reached
// by `include` belongs to the module that includes it.
typedef struct Mod {
    // index in `FILES`
    int         file;
    // name in the C symbols of the module
    const char* name;
    // resolver: the variable with the value of the module (`$mod`)
    struct Var* var;
    // resolver: the imports of it, and those that only read its names,
    // `m.x`, or that ignore its value
    int nimp;
    int nread;
} Mod;
extern Mod MODS[FILES_MAX];
extern int NMODS;

// Files of the environments: those before this index, but the main
// one (0). Their names are seen by every module.
extern int ENV_FILES;

// The standard modules, `import iter` (atmos-libs#30a), in the order of
// the runtime (std.c, MODS): `$import(i)`.
extern const char* STDS[];

// File being read by the lexer.
extern int FILE_CUR;

// State of the lexer, to read an included file in the middle of
// another.
typedef struct Lex {
    const char* file;
    int         idx;
    const char* src;
    size_t      len;
    size_t      i;
    int         lin;
    int         sep;
    int         end;
} Lex;

Lex  lexer_save (void);
void lexer_restore (Lex l);

// Reports "FILE : line N : near 'STR' : MSG" and exits.
void err (Tk tk, const char* fmt, ...);
void err_go (Tk tk, const char* fmt, ...);
void err_end (void);
// Like `err`, but goes on.
void warn (Tk tk, const char* fmt, ...);

void lexer_init (const char* file, const char* src, size_t len);

// Next token. Returns 0 after the end of file was delivered.
int lexer_token (Tk* tk);

const char* lexer_tag (TkTag tag);

///////////////////////////////////////////////////////////////////////////////
// AST
///////////////////////////////////////////////////////////////////////////////

typedef enum {
    // literals: nil, true/false, 10, "s", :X, `c`, 5s, ...
    E_NIL, E_BOOL, E_NUM, E_STR, E_TAG, E_NAT, E_CLK, E_DOTS,
    // x
    E_ACC,
    // t@(e)  t@1  t.x  t@#  t@+
    E_INDEX,
    // [...]  :X [...]
    E_TABLE, E_TAGGED,
    // -e  a+b
    E_UNO, E_BIN,
    // f(...)  o::m
    E_CALL,
    // (e)  (e1,e2)
    E_PARENS, E_LIST,
    // e where {...}
    E_WHERE,
    // val x, y = e
    E_DCL,
    // set x, y = e
    E_SET,
    // { e1 ; e2 }
    E_BLOCK,
    // do :X {...}  test {...}
    E_DO,
    // defer {...}
    E_DEFER,
    // if  ifs  match
    E_IFS,
    // loop {...}  loop i {...}  loop k,v in e {...}
    E_LOOP,
    // catch e {...}
    E_CATCH,
    // func (...) {...}  task (...) {...}  \{...}
    E_PROTO,
    // task (the running task)
    E_ME,
    // spawn T(...)  spawn @ts T(...)  spawn {...}
    E_SPAWN, E_SPAWN_BLK,
    // import "file": the statements of a file, as a module
    E_IMPORT,
    // tasks(n)
    E_TASKS,
    // emit @to (e)
    E_EMIT,
    // await P
    E_AWAIT,
    // mute <P> t(b)  mute P on :T {...}
    E_MUTE, E_MUTE_ON,
    // stage P {...}  solo P {...}
    E_SOLO,
    // context [<P>] {...}  |  context [<P>] X {...} (X: the pair)
    E_CONTEXT,
    // enter F  leave F: statements of the block of a context
    E_CTX_FN,
    // par {...} with {...}
    E_PAR,
    // ::x::  goto e (atmos-goto); ::x:: as a value, a goto tag (atmos#231)
    E_LABEL, E_GOTO, E_GTAG,
} ETag;

typedef struct Expr  Expr;
typedef struct Var   Var;
typedef struct Proto Proto;

typedef struct List {
    int    n;
    Expr** v;
} List;

// How an index is given: t@(e), t@# (last), t@+ (next).
typedef enum {
    IDX_EXPR, IDX_LAST, IDX_NEXT
} IdxKind;

// Await patterns.
typedef enum {
    // value: event, tag, table, clock, task, boolean
    PT_VAL,
    // T(...): spawns the task and awaits its termination
    PT_SPAWN,
    // :any ts  :all ts
    PT_ANY, PT_ALL,
    // @t :x  :any @ts :x  :all @ts :x (events E12): `at` is the place,
    // `e` the pattern of the event
    PT_AT, PT_ANYAT, PT_ALLAT,
    // !p  p && p  p || p
    PT_NOT, PT_AND, PT_OR,
    // of the compiler: `a` whose event goes through pipes, `e` the
    // function that pulls them (`await P -> f`, atmos-await)
    PT_PIPE,
} PKind;

typedef struct Patt Patt;

struct Patt {
    PKind kind;
    Tk    tk;
    // value, task prototype, pool, or the function of PT_PIPE
    Expr* e;
    // the place of PT_AT, the pool of PT_ANYAT and PT_ALLAT
    Expr* at;
    // arguments of a spawn
    List  args;
    // operands
    Patt* a;
    Patt* b;
    // `await P -> f -> g`: the pipes after the whole pattern, applied to
    // the source of its events, the variable `src` (atmos-await)
    Expr* pipe;
    const char* src;
};

// Rejoin of a par.
typedef enum {
    PAR_NONE, PAR_ANY, PAR_ALL
} ParMode;

// Calls to reserved names are statements in disguise.
typedef enum {
    SP_NONE, SP_DO, SP_BREAK, SP_UNTIL, SP_WHILE,
    SP_RETURN, SP_ESCAPE, SP_THROW, SP_ABORT, SP_SKIP
} Special;

// One case of an if/ifs/match.
typedef struct Case {
    // condition, or NULL for `else`
    Expr* cnd;
    // match only: the condition is a lambda applied to the head
    int   test;
    // block, expression, or lambda that receives the tested value
    Expr* body;
} Case;

struct Expr {
    ETag tag;
    // main token: literal, identifier, operator, or position
    Tk   tk;
    // pipe or where operator that built this node (to reject mixes)
    const char* out;
    // a call or an await whose argument has no parentheses (`f x`,
    // `await x`): it cannot be the left operand of a binary operator
    const char* bare;
    // a name right after `->` or `-->` (`F -> filter(g)`): when it is not
    // declared, it is the pipe of `iter` (atmos-iter#85a, #90)
    int   stage;
    // resolver: variable of an access
    Var*  var;
    // resolver: variables of a declaration, loop, or prototype
    Var** vars;
    // resolver: function of a prototype
    Proto* proto;
    // labels: the label that names this statement, plus one (0: none)
    int   lab1;
    // resolver, of `t.x`: the entry of `x` in the literal of `t`, plus
    // one (0: unknown), and if it is a place that is written
    int   ent1;
    int   place;
    union {
        struct { Expr* t; IdxKind kind; Expr* idx; }    index;
        // positional entries have a NULL key
        // konst: `&[...]`, a constant (atmos-const)
        struct { List ks; List vs; int konst; }         table;
        struct { Expr* e; }                             tagged;
        // shr: the unpin of `unshare`; mv: in `share x`,
        // the `set x = nil` that leaves the variable
        struct { Expr* e; int shr; Expr* mv; }          uno;
        struct { Expr* e1; Expr* e2; }                  bin;
        // sp: set by the resolver
        // gdone: a `goto ::done::`, the `return` of a task
        struct { Expr* f; List es; Special sp; int gdone; } call;
        struct { Expr* e; }                             parens;
        struct { List es; }                             list;
        struct { List dcls; Expr* e; }                  where;
        // tk is val, var, or pin
        // rec: `val func f`, whose body sees `f`
        // opt: of a `where`, which pins a value that is unpinned
        struct { int n; Tk* ids; Expr* set; int rec; int opt; int mut;
                 int open; }
                                                        dcl;
        // proto: `func f () {}` declares `f` if it is unknown
        // op: binary operator of a compound assignment, or NULL
        // out: `set :out`, a place that refers to a value until the
        // block ends
        struct { List dsts; Expr* src; int proto; const char* op; int out; }
                                                        set;
        struct { List es; }                             block;
        // esc: has an escape tag (in tk)
        // lock: the body of `lock x {...}` (atmos-threads#3)
        struct { int esc; Expr* blk; }                  xdo;
        // blk: the plain defer, or the section `:exit` (or NULL);
        struct { Expr* blk; }                           defer;
        // head: match expression, or NULL
        struct { Expr* head; int n; Case* cases; }      ifs;
        struct { int n; Tk* ids; Expr* itr; Expr* blk; } loop;
        // pool: destination pool, or NULL
        // ctx/cpat: `context [<P>] X, spawn`; gkind/gpat: `solo|stage [<P>], spawn`
        // tag: `spawn :L T()`, the tag of the instance, `str` NULL for none
        // (atmos#216)
        struct { Expr* pool; Expr* f; List args; Expr* ctx; Patt* cpat;
                 int gkind; Patt* gpat; Tk tag; } spawn;
        struct { Expr* blk; Tk tag; }                   sblk;
        // mod: index in `MODS`
        struct { Expr* blk; int mod; }                  import;
        struct { Expr* n; Expr* f; Expr* ctx; Patt* cpat; int gkind; Patt* gpat; } tasks;
        // to: target, or NULL
        struct { Expr* to; Expr* e; }                   emit;
        struct { Patt* p; }                             await;
        struct { Expr* t; List args; int nf; Patt** fs; } mute;
        // tk is the tag
        struct { int nf; Patt** fs; Expr* blk; }        mute_on;
        // kind: 1 stage, 2 solo
        struct { int kind; int nf; Patt** fs; Expr* blk; } solo;
        // pair: X, or NULL for the block form; id: its trail, for the coder
        struct { Patt* patt; Expr* pair; Expr* blk; int id; } context;
        // leave: 0 enter, 1 leave; ctx: the context
        struct { int leave; Expr* f; Expr* ctx; }       ctxfn;
        // watch: a watching, whose values start with a boolean
        struct { ParMode mode; int watch; List blks; }  par;
        struct { Expr* cnd; Expr* blk; }                xcatch;
        // id: in the labels or the gotos of its function (atmos-goto)
        // emit: marked `::x:: -> emit`, an event when crossed (G15)
        struct { int id; int emit; }                    label;
        struct { Expr* e; int id; }                     xgoto;
        // inl: lambda of an if/ifs/match, expanded in place
        // tag: `func f :T ()`, `\:T {}` (atmos-lang#180), `str` NULL for none
        // thread: the function of `thread () {...}` (atmos-threads)
        struct { int task; int dots; int n; Tk* pars; Expr* blk; int inl;
                 Tk tag; int thread; int blk_own; }
                                                        proto;
    } u;
};

void list_add (List* l, Expr* e);
void list_ins (List* l, int i, Expr* e);

///////////////////////////////////////////////////////////////////////////////
// PARSER
///////////////////////////////////////////////////////////////////////////////

// Enables `test` blocks (-t).
extern int OPT_TEST;
extern int OPT_DEBUG;

// The numeric types of the build: integers of 32 bits (`ATMOS_INTEGER=32`)
// and time in milliseconds (`ATMOS_CLOCK=ms`). They bound the literals.
extern int OPT_INT32;
extern int OPT_TIME_MS;

// Threads (atmos-threads#7, #3g.a, #6.6.1): `atm=[thread=true]` builds
// with them; `thread=[kill=<ms>]` also cuts a thread that an abort did
// not stop after that time (0: never).
extern int OPT_THREAD;
extern int OPT_AUDIT;
extern int OPT_THREAD_KILL;

// File of an environment, included before the program (or NULL).
// the files of the environments of `--env`, in order
extern const char* OPT_ENVS[];
extern int OPT_NENVS;

// Parses the whole program into a block.
Expr* parser_main (void);

// Prints the AST as S-expressions.
void ast_dump (Expr* e);

///////////////////////////////////////////////////////////////////////////////
// RESOLVER
///////////////////////////////////////////////////////////////////////////////

typedef enum {
    V_VAL, V_VAR, V_PIN, V_PAR
} VarKind;

struct Var {
    Tk      tk;
    VarKind kind;
    // unique number
    int     id;
    // runtime global: C symbol
    const char* csym;
    // top-level variable of the main chunk: static C variable
    int     global;
    // module that declares it, and how many top-level variables of
    // the module have its name before it
    int     mod;
    int     nth;
    // top-level variable of an environment: seen by every module
    int     env;
    // declared ahead by `func f` at the top level: a constant that its
    // definition and its clauses set
    int     hfunc;
    // function that declares it
    Proto*  proto;
    // prototype that defines it, as in `task T () {...}`, and if
    // anything else assigns it
    Expr*   def;
    // the initialization of a declaration of one name (atmos-const#8a)
    Expr*   init;
    // the bodies of the clauses added to it after its declaration, `var
    // func f (x :T) {...}`: what a reference to it may run
    Expr**  clauses;
    int     nclauses;
    // `val m = import m`: the standard module (atmos-libs#30a)
    const char* std;
    // its declaration was reported as a hiding (sdl-snxkx finding 40)
    int     bad;
    int     redef;
    // every use of it, and those that only read a field of it, `v.x`
    int     nuse;
    int     nfld;
    // mutable and captured by a closure: lives in a shared box
    int     boxed;
    // a `pin` that is captured, and one that is assigned: when both,
    // it lives in a box, as a mutable variable
    int     pcap;
    int     pset;
    // a `pin var`, which may be assigned
    int     pmut;
    // coder: slot in `L`, and nesting level of its block
    int     slot;
    int     level;
};

// A label of a function (atmos-goto), filled by `labels_main`, and the
// position of its code, by the coder.
typedef struct Label {
    Expr* e;
    // its block, and the label of the level statement that holds the
    // block (-1: none) with the element of the block in it
    int   blk;
    int   up;
    int   elem;
    // elements of the statement that it names, a level (0: none), and
    // if that statement holds labels (atmos-goto D5)
    int   n;
    int   hold;
    // may be entered from outside its block: no declaration before it,
    // or it ends its block
    int   enter;
    // in the body of a loop with names, which no path enters: the label
    // before the loop (-1: none)
    int   esc;
    // its position among the statements of its block: who awaits at a
    // label tests whether the task is at it or after it (events P4)
    int   ord;
    // coder: the first trail of the elements of the statement that it
    // names, when they are trails (-1: none)
    int   kid;
    // coder: trail, resumption point, first slot after it, and nesting
    // level of its block
    int   trail;
    int   pc;
    int   slo;
    int   level;
    // coder: the catches of its trail that hold it, the outermost first,
    // by the number of their entry `CE_<n>`: a jump into a catch
    // evaluates its condition
    int*  cch;
    int   ncch;
} Label;

// A goto of a function (atmos-goto): the labels that may be the first
// of its path.
typedef struct Goto {
    Expr* e;
    int*  reach;
    int   nreach;
} Goto;

// A function being compiled: the main chunk, or a prototype that is
// not expanded in place.
struct Proto {
    int    id;
    // module of the function, its number in the module, and if it is
    // the body of the module
    int    mod;
    int    lid;
    int    module;
    // enclosing function (NULL for the main chunk)
    Proto* up;
    // variables of enclosing functions used here, in capture order
    Var**  caps;
    int    ncaps;
    // accepts `...`
    int    dots;
    // task prototype (or the main chunk): may await
    int    task;
    // a block promoted to a task, `pin t = spawn {...}` or `spawn @p {...}`:
    // `pub` inside it is its owner (option B, the author, 2026-12-20);
    // `pub`: it, or what is inside it, names `pub`
    int    blk_own;
    int    pub;
    // variable that names the function, if `val func f`: inside the
    // body it is the function itself, not a capture
    Var*   self;
    // closed (atmos-const#8a, atmos-threads#4c.1): a function with no
    // captures and no native literal, whose global names (`grefs`, also
    // those of the functions inside it) are constants
    int    nat;
    Var**  grefs;
    int    ngrefs;
    int    closed;
    // the function of `thread () {...}` (atmos-threads): it reaches no
    // variable of an enclosing function, and only frozen or static
    // globals; `tk` for the messages; `tclosed`, as `closed`, but a
    // native literal does not open it (a thread may call C, #6)
    int    thread;
    Tk     tk;
    int    tclosed;
    // its labels and gotos (atmos-goto), and its blocks that hold
    // labels: the index of a block is its `blk`
    Label* labels;
    int    nlabels;
    Goto*  gotos;
    int    ngotos;
    List** lblks;
    int    nlblks;
};

// Binds every access to its declaration and checks assignments.
// Returns the top-level variables of the main chunk.
Var** resolver_main (Expr* prog, int* n);

// A block `{...}` promoted to a task: `spawn (task () {...}) ()`, but
// `pub` inside it is its owner. `e` becomes the E_SPAWN.
void spawn_promote (Expr* e, Expr* pool, Tk tag, Expr* blk);

// The reads `t.x` that are known at compile time: the names of a module,
// and the fields of a constant table. After `labels_main`, whose errors
// are of the program as it is written.
void resolver_fields (void);

// Top-level variables of a module, in order.
int resolver_globals (int mod, Var*** vs);

// Function of the main chunk.
extern Proto* PROTO_MAIN;

///////////////////////////////////////////////////////////////////////////////
// LABELS (atmos-goto)
///////////////////////////////////////////////////////////////////////////////

// Checks the labels and gotos of the program, and fills the tables of
// their functions.
void labels_main (Expr* prog);

///////////////////////////////////////////////////////////////////////////////
// CODER
///////////////////////////////////////////////////////////////////////////////

// Generates the C source of the whole program.
// A C unit of the program: its name, and its text.
typedef struct CUnit {
    const char* name;
    char*       c;
} CUnit;

// Compiles the program to its C units, one per module: the program
// first. Returns how many.
int coder_main (Expr* prog, CUnit** units);


// The bytes of a quoted single-line literal, with its escapes decoded
// (owned); `*len` takes their number.
char* str_decode (Tk tk, int* len);

#endif
