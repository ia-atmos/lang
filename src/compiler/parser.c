// Atmos compiler: recursive descent parser, 7 precedence levels.
//
// 7_out : v where {...}
// 6_pip : v --> f     f <-- v
// 5_bin : a + b
// 4_pre : -a
// 3_met : v->f    f<-v
// 2_suf : v@(0)   v.x    x::m()   f()
//         :X() :X[]
//         f[] f"" f``
// 1_prim

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "atmc.h"

int OPT_TEST = 0;
// --debug=on: the program starts with _G.DEBUG = true
int OPT_DEBUG = 0;
int OPT_INT32 = 0;
int OPT_TIME_MS = 0;
int OPT_THREAD = 0;
// --debug=on, syms or asan: the audits of the runtime (atmos-threads)
int OPT_AUDIT = 0;
int OPT_THREAD_KILL = 0;
const char* OPT_ENVS[16];
int OPT_NENVS = 0;

static Tk TK0;
static Tk TK1;

static const char* UNOS[] = { "-", "#", "!", "~", "&", NULL };

// The bitwise operators are functions of the standard module `bit`
// (atmos#214): `a & b` is `bit.and(a, b)`. Each removed operator, and its
// compound assignment, is an error that names its function.
static const char* BITOPS[][2] = {
    { "&",   "bit.and" }, { "|",   "bit.or"  }, { "^",   "bit.xor" },
    { "<<",  "bit.shl" }, { ">>",  "bit.shr" }, { "~",   "bit.not" },
    { "&=",  "bit.and" }, { "|=",  "bit.or"  }, { "^=",  "bit.xor" },
    { "<<=", "bit.shl" }, { ">>=", "bit.shr" },
    { NULL, NULL }
};

static void bitop_err (Tk tk) {
    for (int i=0; BITOPS[i][0]!=NULL; i++) {
        if (!strcmp(BITOPS[i][0], tk.str)) {
            if (tk.str[strlen(tk.str)-1] == '=') {
                err(tk, "invalid operator '%s' : use set x = %s(x, e)",
                    tk.str, BITOPS[i][1]);
            } else if (!strcmp(tk.str, "~")) {
                err(tk, "invalid operator '~' : use bit.not(e)");
            } else {
                err(tk, "invalid operator '%s' : use %s(a, b)",
                    tk.str, BITOPS[i][1]);
            }
        }
    }
}

static const char* BINS[] = {
    "==", "!=",
    "??", "!?",
    "+", "-", "*", "/", "//", "%",
    ">", "<", ">=", "<=",
    "||", "&&",
    "++", "<++", "++>",
    NULL
};

static Expr* parser (void);
static Expr* parser_1_prim (void);
static Expr* parser_tagged (Tk tag);
static Expr* parser_7_out (Expr* pre);
static Patt* parser_await (void);
static Patt* parser_await_blk (int blk);

// The names that an await gives at once, `val e = await P until c` and
// `loop e on P until c`: its condition sees them, besides `it` (the
// author, 2026-12-19, 2b). The await takes them when it starts.
static int AWU_N   = 0;
static Tk* AWU_IDS = NULL;

static Patt* parser_await_tail (Patt* p, int n, Tk* ids);
static Expr* parser_spawn (void);
static Expr* parser_at_err (void);
static Expr* parser_2_suf (Expr* pre);
static Expr* parser_3_met (Expr* pre);
static Expr* parser_4_pre (Expr* pre);
static void konst_mark (Expr* e);
static int  is_konst_ctor (Expr* e);
static Expr* parser_5_bin (Expr* pre);
static Expr* parser_6_pip (Expr* pre);
static Expr* loop_pipe (Tk tk, Patt* p, int n, Tk* ids, Expr* blk);
static Expr* await_pipe (Tk tk, Patt* p);

///////////////////////////////////////////////////////////////////////////////
// AUX
///////////////////////////////////////////////////////////////////////////////

void list_add (List* l, Expr* e) {
    list_ins(l, l->n, e);
}

void list_ins (List* l, int i, Expr* e) {
    l->v = realloc(l->v, (l->n+1) * sizeof(Expr*));
    memmove(&l->v[i+1], &l->v[i], (l->n-i) * sizeof(Expr*));
    l->v[i] = e;
    l->n++;
}

static int in (const char** set, const char* s) {
    for (int i=0; set[i]!=NULL; i++) {
        if (!strcmp(set[i], s)) {
            return 1;
        }
    }
    return 0;
}

static Expr* mk (ETag tag, Tk tk) {
    Expr* e = xalloc(sizeof(Expr));
    e->tag = tag;
    e->tk  = tk;
    return e;
}

// The delimiters open at TK0, from the innermost: a list, so that a
// look-ahead that goes back restores it with its head.
typedef struct Delim {
    char          c;
    struct Delim* up;
} Delim;

static Delim* DELIM = NULL;

static void next (void) {
    TK0 = TK1;
    if (TK0.tag == TK_SYM) {
        char c = TK0.str[0];
        if (c=='(' || c=='[' || c=='{') {
            Delim* d = xalloc(sizeof(Delim));
            d->c  = c;
            d->up = DELIM;
            DELIM = d;
        } else if ((c==')' || c==']' || c=='}') && DELIM!=NULL) {
            DELIM = DELIM->up;
        }
    }
    lexer_token(&TK1);
}

// TK1 starts another line than TK0, or comes after a `;`.
static int new_line (void) {
    return TK0.sep != TK1.sep;
}

// Directly inside `(...)` or `[...]`, where a new line separates nothing.
static int in_parens (void) {
    return DELIM!=NULL && DELIM->c!='{';
}

// Literal tokens only match by tag: their contents are data.
static int is_lit (TkTag tag) {
    return tag==TK_STR || tag==TK_NAT || tag==TK_NUM || tag==TK_CLK;
}

static int check_str (const char* str) {
    return !is_lit(TK1.tag) && !strcmp(TK1.str,str);
}

static int check_tag (TkTag tag) {
    return TK1.tag == tag;
}

static int accept_str (const char* str) {
    if (check_str(str)) {
        next();
        return 1;
    }
    return 0;
}

static int accept_tag (TkTag tag) {
    if (check_tag(tag)) {
        next();
        return 1;
    }
    return 0;
}

static void accept_str_err (const char* str) {
    if (!accept_str(str)) {
        err(TK1, "expected '%s'", str);
    }
}

static void accept_tag_err (TkTag tag) {
    if (!accept_tag(tag)) {
        err(TK1, "expected <%s>", lexer_tag(tag));
    }
}

// Field name: keyword or identifier.
static void accept_field_err (void) {
    if (!accept_tag(TK_KEY)) {
        accept_tag_err(TK_ID);
    }
}

// `func f :T`, `\:T`: the tag of a prototype (atmos-lang#180).
static void proto_tag (Expr* p) {
    if (accept_tag(TK_TAG)) {
        p->u.proto.tag = TK0;
    }
}

static int check_op (const char** set) {
    return check_tag(TK_OP) && in(set, TK1.str);
}

// Comma-separated expressions up to (not including) `clo`.
// A trailing comma is accepted.
// Inside the delimiters `<` and `>` of an await pattern, a bare `>`
// closes the pattern: it is not the operator, unless the expression is
// enclosed by its own delimiters.
static int ANGLE = 0;

static List parser_list (const char* clo) {
    List l = { 0, NULL };
    if (check_str(clo)) {
        return l;
    }
    int angle = ANGLE;
    ANGLE = 0;
    list_add(&l, parser());
    while (accept_str(",")) {
        if (check_str(clo)) {
            break;
        }
        list_add(&l, parser());
    }
    ANGLE = angle;
    return l;
}

// Sequence of expressions up to (not including) `clo`.
static List parser_stmts (const char* clo);

// include "file.atm": the statements of the file take the place of
// the include, as if they were written there. The path is relative to
// the file with the include. A file is only included once.
static void include_file (List* l, Tk tk, const char* path);

// `import "file"`: the file is a module, compiled to a C unit of its
// own. Its body runs once, at its first import, as a task that stays
// until the program ends. Its names are its own, and the import
// evaluates to the value of the end of its body.
static Expr* import_file (Tk tk, const char* path);
static Tk tk_id (Tk tk, const char* str);

// A statement of the outermost block of a file: `include` and `import`
// are only valid there.
static int PTOP = 0;

// The callee of a `spawn` or an `await` is being read: `import "f"` there
// is a task, as `task import "f"`, also in parens (atmos-lang#166, #12).
static int FTASK = 0;
static int FTASK_NOW = 0;

// The standard modules (atmos-libs#30a), in the order of the runtime
// (std.c, MODS).
const char* STDS[] = {
    "math", "string", "vector", "iter", "io", "os", "to", "is", "data", "bit",
    NULL
};

// The first token of the statement being parsed, and its list: `import
// iter` there declares `iter`.
static const char* STMT_HEAD = NULL;
static List*       STMT_LIST = NULL;

// `a/b/../c` is `a/c`: a file has the same path from wherever it is
// reached, in the messages and in the C of its module.
static char* path_norm (const char* path) {
    char* p = xfmt("%s", path);
    for (char* up=strstr(p,"/../"); up!=NULL; up=strstr(p,"/../")) {
        char* seg = up;
        while (seg>p && seg[-1]!='/') {
            seg--;
        }
        if (seg==up || !strncmp(seg,"../",3)) {
            break;
        }
        memmove(seg, up+4, strlen(up+4)+1);
    }
    return p;
}

// The name of a module in its C symbols: its path, with `_` for what
// is not a letter or a digit.
static const char* mod_name (Tk tk, const char* path) {
    char* name = xfmt("%s", path);
    for (char* c=name; *c!='\0'; c++) {
        if (!isalnum((unsigned char)*c)) {
            *c = '_';
        }
    }
    for (int i=0; i<NMODS; i++) {
        if (!strcmp(MODS[i].name, name)) {
            err(tk, "invalid import : name of module already in use");
        }
    }
    return name;
}

// The file name after `include` or `import`, relative to the file
// that has it.
static const char* parser_path (void) {
    if (!accept_tag(TK_STR)) {
        err(TK1, "expected file name");
    }
    const char* cur = FILES[TK0.file];
    const char* sla = strrchr(cur, '/');
    const char* path = TK0.str;
    if (path[0]!='/' && sla!=NULL) {
        path = xfmt("%.*s/%s", (int)(sla-cur), cur, TK0.str);
    }
    return path_norm(path);
}

// Files read so far, by their real paths, with their modules (-1 for
// an included file).
static char* DONE[FILES_MAX];
static int   DONE_MOD[FILES_MAX];
static int   NDONE = 0;

// Modules whose bodies are being read, from the program: an import of
// one of them is a cycle.
static int BUSY[FILES_MAX];
static int NBUSY = 0;

// The real path of a file, or an error.
static char* file_real (Tk tk, const char* path, const char* what) {
    char* real = realpath(path, NULL);
    if (real == NULL) {
        err(tk, "invalid %s : cannot read file", what);
    }
    return real;
}

static int file_done (const char* real) {
    for (int i=0; i<NDONE; i++) {
        if (!strcmp(DONE[i], real)) {
            return i;
        }
    }
    return -1;
}

static void file_add (Tk tk, char* real, int mod, const char* what) {
    if (NDONE == FILES_MAX) {
        err(tk, "invalid %s : too many files", what);
    }
    DONE[NDONE] = real;
    DONE_MOD[NDONE] = mod;
    NDONE++;
}

// Reads the statements of a file in the middle of the current one.
static List file_stmts (Tk tk, const char* path, const char* real,
                        const char* what)
{
    size_t len = 0;
    char* src = file_read(real, &len);
    if (src == NULL) {
        err(tk, "invalid %s : cannot read file", what);
    }
    Lex lex = lexer_save();
    Tk  tk0 = TK0;
    Tk  tk1 = TK1;
    Delim* delim = DELIM;
    DELIM = NULL;
    lexer_init(path, src, len);
    lexer_token(&TK1);
    TK0 = TK1;
    List l = parser_stmts("<eof>");
    lexer_restore(lex);
    TK0 = tk0;
    TK1 = tk1;
    DELIM = delim;
    return l;
}

static void include_file (List* l, Tk tk, const char* path) {
    char* real = file_real(tk, path, "include");
    int i = file_done(real);
    if (i >= 0) {
        if (DONE_MOD[i] >= 0) {
            err(tk, "invalid include : file is a module");
        }
        return;
    }
    file_add(tk, real, -1, "include");
    List inc = file_stmts(tk, path, real, "include");
    for (int i=0; i<inc.n; i++) {
        list_add(l, inc.v[i]);
    }
}

// The statements of the top of a file imported as a task that start a
// module: the modules that the file imports, lifted before the statement
// that reads them (`HOISTS`). They run once, at the top of its module,
// and not at each run of the task; the statements that read their
// values stay in the body, with its names local to each run.
static int is_import_stmt (Expr* e) {
    return e->tag==E_IMPORT && e->u.import.blk!=NULL;
}

// Statements to add at the top of the file being read, before the
// current statement: the modules of the files imported as tasks (`task
// import "f"`), which may be anywhere (atmos-lang#166, #11).
static List* HOISTS = NULL;

static Expr* import_file_x (Tk tk, const char* path, int ftask) {
    Expr* e = mk(E_IMPORT, tk);
    char* real = file_real(tk, path, "import");
    int i = file_done(real);
    if (i >= 0) {
        int mod = DONE_MOD[i];
        if (mod < 0) {
            err(tk, "invalid import : file is included");
        }
        if (MODS[mod].ftask != ftask) {
            err(tk, ftask ? "invalid import : file is a module" :
                "invalid import : file is a task");
        }
        // a module whose body is still being read
        for (int j=0; j<NBUSY; j++) {
            if (BUSY[j] == mod) {
                char* cyc = xfmt("%s", FILES[MODS[mod].file]);
                for (int k=j+1; k<NBUSY; k++) {
                    cyc = xfmt("%s -> %s", cyc, FILES[MODS[BUSY[k]].file]);
                }
                err(tk, "invalid import : cycle %s -> %s",
                    cyc, FILES[MODS[mod].file]);
            }
        }
        e->u.import.mod = mod;
        return e;
    }

    int mod = NMODS;
    file_add(tk, real, mod, "import");
    MODS[mod].name = mod_name(tk, path);
    // the file of the module is the next one that the lexer reads
    MODS[mod].file = NFILES;
    MODS[mod].ftask = ftask;
    NMODS++;
    e->u.import.mod = mod;

    BUSY[NBUSY++] = mod;
    List inc = file_stmts(tk, path, real, "import");
    NBUSY--;

    if (ftask) {
        // the file is the body of a task, which receives `...`: its
        // imports stay at the top of the module, and the module gives the
        // task (`val $mod = task (...) {...}`)
        Tk ptk = tk;
        ptk.file = MODS[mod].file;
        ptk.lin  = 1;
        List top  = { 0, NULL };
        List body = { 0, NULL };
        for (int j=0; j<inc.n; j++) {
            list_add(is_import_stmt(inc.v[j]) ? &top : &body, inc.v[j]);
        }
        Expr* p = mk(E_PROTO, tk_id(ptk,"task"));
        p->u.proto.task = 1;
        p->u.proto.dots = 1;
        p->u.proto.blk  = mk(E_BLOCK, ptk);
        p->u.proto.blk->u.block.es = body;
        list_add(&top, p);
        inc = top;
    }

    // what the compiler adds to a module is at the start of its file,
    // and not at the import, which would change the C of the module
    // with who imports it
    Tk mtk = tk;
    mtk.file = MODS[mod].file;
    mtk.lin  = 1;

    // the value of the module: `val $mod = <last>`, or nil if its last
    // statement is a declaration, an assignment, or a defer
    Expr* val = NULL;
    if (inc.n > 0) {
        Expr* last = inc.v[inc.n-1];
        if (last->tag!=E_DCL && last->tag!=E_SET && last->tag!=E_DEFER) {
            val = last;
            inc.n--;
        }
    }
    if (val == NULL) {
        val = mk(E_NIL, tk_id(mtk,"nil"));
    }
    Expr* dcl = mk(E_DCL, tk_id(val->tk,"val"));
    dcl->u.dcl.n   = 1;
    dcl->u.dcl.ids = xalloc(sizeof(Tk));
    dcl->u.dcl.ids[0] = tk_id(val->tk, "$mod");
    dcl->u.dcl.set = val;
    list_add(&inc, dcl);

    // the module stays until the program ends: `await(false)`
    Tk f = mtk;
    f.tag = TK_KEY;
    f.str = "false";
    f.len = 5;
    Patt* p = xalloc(sizeof(Patt));
    p->kind = PT_VAL;
    p->tk   = f;
    p->e    = mk(E_BOOL, f);
    Expr* awt = mk(E_AWAIT, mtk);
    awt->u.await.p = p;
    list_add(&inc, awt);

    Expr* blk = mk(E_BLOCK, mtk);
    blk->u.block.es = inc;
    e->u.import.blk = blk;
    return e;
}

static Expr* import_file (Tk tk, const char* path) {
    Expr* e = import_file_x(tk, path, 0);
    // in a file imported as a task, the module goes before the
    // statement, at the top of the module of the file
    if (e->u.import.blk!=NULL && NBUSY>0 && MODS[BUSY[NBUSY-1]].ftask &&
        HOISTS!=NULL)
    {
        list_add(HOISTS, e);
        Expr* r = mk(E_IMPORT, tk);
        r->u.import.mod = e->u.import.mod;
        return r;
    }
    return e;
}

// `task import "f"`: the task whose body is the file. The module that
// gives it goes to the top of the current file, before the statement,
// and the expression reads its value.
static Expr* import_task (Tk tk, const char* path) {
    Expr* e = import_file_x(tk, path, 1);
    if (e->u.import.blk == NULL) {
        return e;
    }
    if (HOISTS == NULL) {
        err(tk, "invalid import : expected file");
    }
    list_add(HOISTS, e);
    Expr* r = mk(E_IMPORT, tk);
    r->u.import.mod = e->u.import.mod;
    return r;
}

static int parser_ids (Tk** ids);

// `$import(i)`: the standard module of the name `tk` (atmos-libs#30a).
static Expr* std_import (Tk tk) {
    int i = 0;
    while (STDS[i]!=NULL && strcmp(STDS[i], tk.str)) {
        i++;
    }
    if (STDS[i] == NULL) {
        err(tk, "invalid import : unknown module '%s' : a file is a string, "
            "as in import \"%s.atm\"", tk.str, tk.str);
    }
    Expr* call = mk(E_CALL, tk);
    call->u.call.f = mk(E_ACC, tk_id(tk, "$import"));
    Tk n = tk;
    n.tag = TK_NUM;
    n.str = xfmt("%d", i);
    n.len = strlen(n.str);
    list_add(&call->u.call.es, mk(E_NUM, n));
    return call;
}

// `import iter` as a statement declares `iter`, as `val iter = import
// iter`; `import math, vector` declares both. As an expression, it is
// the module: `val it = import iter`.
static Expr* parser_import_std (Tk itk) {
    int head = (itk.str == STMT_HEAD);
    List* l = STMT_LIST;
    STMT_HEAD = NULL;
    if (!head) {
        accept_tag_err(TK_ID);
        return std_import(TK0);
    }
    Tk* ids;
    int n = parser_ids(&ids);
    for (int i=0; i<n; i++) {
        Expr* dcl = mk(E_DCL, tk_id(ids[i], "val"));
        dcl->u.dcl.n   = 1;
        dcl->u.dcl.ids = xalloc(sizeof(Tk));
        dcl->u.dcl.ids[0] = ids[i];
        dcl->u.dcl.set = std_import(ids[i]);
        if (i == n-1) {
            return dcl;
        }
        list_add(l, dcl);
    }
    return NULL;    // unreachable
}

// After `::`: the name of a label and its closing `::`, a label (a
// statement) or a goto tag (a value, atmos#231).
static Expr* parser_gtag (int tag, const char* what) {
    if (!accept_tag(TK_KEY)) {
        accept_tag_err(TK_ID);
    }
    Expr* e = mk(tag, TK0);
    if (memchr(TK0.str, '.', TK0.len) != NULL) {
        err(TK0, xfmt("invalid %s : unexpected '.'", what));
    }
    accept_str_err("::");
    return e;
}

static List parser_stmts (const char* clo) {
    List l = { 0, NULL };
    int angle = ANGLE;
    int ptop  = PTOP;
    ANGLE = 0;
    int top = !strcmp(clo, "<eof>");
    List* hoists = HOISTS;
    List hs = { 0, NULL };
    if (top) {
        HOISTS = &hs;
    }
    while (!check_str(clo)) {
        if (l.n>0 && TK0.sep==TK1.sep) {
            err(TK1, "sequence error : expected ';' or new line");
        }
        PTOP = top;
        STMT_HEAD = TK1.str;
        STMT_LIST = &l;
        if (accept_str("::")) {
            // ::x:: a label (atmos-goto), with any name; `::x:: -> emit`
            // (or `-->`) marks it to emit when crossed (atmos-goto G15)
            Expr* x = parser_gtag(E_LABEL, "label");
            if (accept_str("->") || accept_str("-->")) {
                accept_str_err("emit");
                x->u.label.emit = 1;
            }
            list_add(&l, x);
            continue;
        }
        Expr* x = parser();
        if (top) {
            // the modules of the tasks it imports come first
            for (int i=0; i<hs.n; i++) {
                list_add(&l, hs.v[i]);
            }
            hs.n = 0;
        }
        list_add(&l, x);
    }
    HOISTS = hoists;
    PTOP  = ptop;
    ANGLE = angle;
    return l;
}

// Identifiers separated by commas.
static int parser_ids (Tk** ids) {
    int n = 0;
    *ids = NULL;
    do {
        accept_tag_err(TK_ID);
        *ids = realloc(*ids, (n+1) * sizeof(Tk));
        (*ids)[n++] = TK0;
    } while (accept_str(","));
    return n;
}

// { e1 ; e2 }
// In the body of a plain defer, at its top: a section is an error.
static int DEFX = 0;

static Expr* parser_block (void) {
    accept_str_err("{");
    Expr* e = mk(E_BLOCK, TK0);
    int defx = DEFX;
    DEFX = 0;
    e->u.block.es = parser_stmts("}");
    DEFX = defx;
    accept_str_err("}");
    return e;
}

// :exit: the section of a defer; :mute and :unmute were sections, the
// event :mute [b] replaces them (atmos#222)
static int is_defsec (const char* s) {
    return !strcmp(s,":exit") || !strcmp(s,":mute") || !strcmp(s,":unmute");
}

static void defsec_old (Tk tk) {
    if (strcmp(tk.str, ":exit")) {
        err(tk, "invalid defer : unexpected %s (use 'await :mute [%s]')",
            tk.str, !strcmp(tk.str,":mute") ? "true" : "false");
    }
}

// A single expression as a block.
static Expr* block1 (Expr* x) {
    Expr* e = mk(E_BLOCK, x->tk);
    list_add(&e->u.block.es, x);
    return e;
}

static Tk tk_id (Tk tk, const char* str) {
    tk.same = 0;
    tk.tag = TK_ID;
    tk.str = str;
    tk.len = strlen(str);
    return tk;
}

// The key of a field, `t.x` or `[x=v]`: the tag `:x`.
static Expr* mk_field (Tk tk) {
    char* s = xalloc(tk.len + 2);
    s[0] = ':';
    memcpy(s+1, tk.str, tk.len);
    s[tk.len+1] = '\0';
    tk.tag = TK_TAG;
    tk.str = s;
    tk.len = tk.len + 1;
    return mk(E_TAG, tk);
}

///////////////////////////////////////////////////////////////////////////////
// PROTOS
///////////////////////////////////////////////////////////////////////////////

// Parameters with a modifier, from the last call to `parser_pars`, which
// `proto_body` consumes: `var x`, `pin x`, `pin val x`, `pin var x`.
typedef struct { Tk id; const char* kw; int mut; } Par;
static Par* PARS  = NULL;
static int  NPARS = 0;

// Tags of the parameters, from the last call to `parser_pars`, one per
// parameter (`str` is NULL for a parameter with no tag): `func f (x :T)`
// is a clause of `f`, chosen by the tags of the arguments. See
// `parser_proto`.
static Tk*  PTAGS  = NULL;
static int  NPTAGS = 0;
static int  HASTAG = 0;

// Names opened by `var func f` so far (`f`, `m.f`), in the order of the
// program: a later `var func f` with no tag is a clause of it too.
static char** CLAUSES  = NULL;
static int    NCLAUSES = 0;

static int clauses_has (const char* name) {
    for (int i=0; i<NCLAUSES; i++) {
        if (!strcmp(CLAUSES[i], name)) {
            return 1;
        }
    }
    return 0;
}

// The clause whose body is being parsed, for `super(...)` in it.
typedef struct Clause {
    Tk    tk;           // position of the declaration
    char* name;         // `f` or `m.f`
    int   ntags;
    Tk*   tags;         // `str` is NULL for no tag
    Expr* proto;        // its parameters
    int   task;
} Clause;
static Clause* CLAUSE = NULL;

// The calls `Super(...)` not yet seen as the call of `await` or `spawn`.
static Expr** SUPERS  = NULL;
static int    NSUPERS = 0;

// The block form of a context being parsed: `enter` and `leave` are
// statements of its block (not of a function inside it).
static Expr* CTXE = NULL;

static Expr* mk (ETag tag, Tk tk);
static Tk tk_id (Tk tk, const char* str);

// The expression of a name with clauses, `f` or `m.f`, built anew.
static Expr* clause_name (Tk tk, const char* name) {
    char buf[256];
    snprintf(buf, sizeof(buf), "%s", name);
    char* save = NULL;
    char* id = strtok_r(buf, ".", &save);
    Expr* e = mk(E_ACC, tk_id(tk, strdup(id)));
    while ((id = strtok_r(NULL, ".", &save)) != NULL) {
        Expr* idx = mk(E_INDEX, tk);
        idx->u.index.t    = e;
        idx->u.index.kind = IDX_EXPR;
        Tk k = tk;
        k.str = strdup(id);
        k.len = strlen(id);
        idx->u.index.idx  = mk_field(k);
        e = idx;
    }
    return e;
}

// super(...), in the body of a function clause, and Super(...), in the
// body of a task clause:
//  super(a, b)  -->  $super(f, n, tag1, ..., tagN, a, b)
//  super()      -->  $super(f, n, tag1, ..., tagN, x, y, ...)   (its parameters)
//  Super(a, b)  -->  $super_task(f, n, tag1, ..., tagN)(a, b)   (await, spawn)
static Expr* parser_super (Tk tk) {
    Clause* c = CLAUSE;
    if (!check_str("(") || TK0.sep!=TK1.sep) {
        err(TK1, "expected '('");
    }
    accept_str_err("(");
    List args = parser_list(")");
    accept_str_err(")");
    Expr* call = mk(E_CALL, tk);
    call->u.call.f = mk(E_ACC, tk_id(tk, c->task ? "$super_task" : "$super"));
    list_add(&call->u.call.es, clause_name(c->tk, c->name));
    char* n = malloc(16);
    snprintf(n, 16, "%d", c->ntags);
    Tk num = tk;
    num.tag = TK_NUM;
    num.str = n;
    num.len = strlen(n);
    list_add(&call->u.call.es, mk(E_NUM, num));
    for (int i=0; i<c->ntags; i++) {
        if (c->tags[i].str == NULL) {
            list_add(&call->u.call.es, mk(E_NIL, tk_id(tk, "nil")));
        } else {
            list_add(&call->u.call.es, mk(E_TAG, c->tags[i]));
        }
    }
    if (args.n == 0) {
        for (int i=0; i<c->proto->u.proto.n; i++) {
            list_add(&call->u.call.es, mk(E_ACC, c->proto->u.proto.pars[i]));
        }
        if (c->proto->u.proto.dots) {
            list_add(&call->u.call.es, mk(E_DOTS, tk_id(tk, "...")));
        }
    } else {
        for (int i=0; i<args.n; i++) {
            list_add(&call->u.call.es, args.v[i]);
        }
    }
    if (!c->task) {
        return call;
    }
    // in a task clause: `$super_task(...)` are the parent tasks, called
    // with the arguments (evaluated once), only as the call of `await`
    // or `spawn`
    Expr* call2 = mk(E_CALL, tk);
    call2->u.call.f = call;
    int skip = 2 + c->ntags;
    for (int i=skip; i<call->u.call.es.n; i++) {
        list_add(&call2->u.call.es, call->u.call.es.v[i]);
    }
    call->u.call.es.n = skip;
    SUPERS = realloc(SUPERS, (NSUPERS+1) * sizeof(Expr*));
    SUPERS[NSUPERS++] = call2;
    return call2;
}

// `await Super(...)` or `spawn Super(...)`: the call `e` is allowed.
static void super_ok (Expr* e) {
    for (int i=NSUPERS-1; i>=0; i--) {
        if (SUPERS[i] == e) {
            SUPERS[i] = SUPERS[--NSUPERS];
            return;
        }
    }
}

// Only a named prototype (`func f`, `func m.f`) takes clauses.
static void pars_no_tags (Tk tk) {
    if (HASTAG) {
        err(tk, "invalid parameter : unexpected tag");
    }
    free(PTAGS);
    PTAGS  = NULL;
    NPTAGS = 0;
    HASTAG = 0;
}

// Parameters, after '(': ids separated by commas, optional `...`. A
// parameter is a declaration initialized by its argument, with the same
// modifiers: `val x` (or just `x`), `var x`, `pin x` (or `pin val x`),
// and `pin var x`. See `proto_body`.
static void parser_pars (Expr* p) {
    PARS  = NULL;
    NPARS = 0;
    PTAGS  = NULL;
    NPTAGS = 0;
    HASTAG = 0;
    while (!check_str(")")) {
        if (accept_str("...")) {
            p->u.proto.dots = 1;
            break;
        }
        const char* kw = NULL;
        int mut = 0;
        if (accept_str("pin")) {
            kw = "pin";
            if (accept_str("var")) {
                mut = 1;
            } else {
                accept_str("val");
            }
        } else if (accept_str("var")) {
            kw = "var";
        } else {
            accept_str("val");
        }
        accept_tag_err(TK_ID);
        Tk id = TK0;
        // x :T
        Tk tag = id;
        tag.str = NULL;
        if (accept_tag(TK_TAG)) {
            tag = TK0;
            HASTAG = 1;
        }
        PTAGS = realloc(PTAGS, (NPTAGS+1) * sizeof(Tk));
        PTAGS[NPTAGS++] = tag;
        if (kw != NULL) {
            PARS = realloc(PARS, (NPARS+1) * sizeof(Par));
            PARS[NPARS].id  = id;
            PARS[NPARS].kw  = kw;
            PARS[NPARS].mut = mut;
            NPARS++;
        }
        int n = p->u.proto.n;
        p->u.proto.pars = realloc(p->u.proto.pars, (n+1) * sizeof(Tk));
        p->u.proto.pars[n] = id;
        p->u.proto.n++;
        if (!accept_str(",")) {
            break;
        }
    }
    accept_str_err(")");
}

// The body of a prototype, after its parameters. A parameter with a
// modifier is declared again at the top of the body, initialized by
// itself: `var x = x`, `pin x = x`, `pin var x = x`. A `pin` makes the
// body block own the argument.
static Expr* proto_body (void) {
    Par* pars = PARS;
    int n     = NPARS;
    PARS  = NULL;
    NPARS = 0;
    Expr* ctx = CTXE;
    CTXE = NULL;
    Expr* blk = parser_block();
    CTXE = ctx;
    if (n > 0) {
        List* es = &blk->u.block.es;
        es->v = realloc(es->v, (es->n+n) * sizeof(Expr*));
        memmove(&es->v[n], &es->v[0], es->n * sizeof(Expr*));
        es->n += n;
        for (int i=0; i<n; i++) {
            Tk tk = pars[i].id;
            tk.str = pars[i].kw;
            Expr* dcl = mk(E_DCL, tk);
            dcl->u.dcl.n   = 1;
            dcl->u.dcl.mut = pars[i].mut;
            dcl->u.dcl.ids = xalloc(sizeof(Tk));
            dcl->u.dcl.ids[0] = pars[i].id;
            dcl->u.dcl.ids[0].same = 1;     // the parameter, not a new name
            dcl->u.dcl.set = mk(E_ACC, pars[i].id);
            es->v[i] = dcl;
        }
        free(pars);
    }
    return blk;
}

static void proto_par (Expr* p, Tk id, int first) {
    int n = p->u.proto.n;
    p->u.proto.pars = realloc(p->u.proto.pars, (n+1) * sizeof(Tk));
    if (first) {
        memmove(&p->u.proto.pars[1], &p->u.proto.pars[0], n * sizeof(Tk));
        p->u.proto.pars[0] = id;
    } else {
        p->u.proto.pars[n] = id;
    }
    p->u.proto.n++;
}

// \{...}  \x{...}  \(x,y){...}  \+  \-  \:T {...}  \:T x {...}  \:T (x,y) {...}
static Expr* parser_lambda (void) {
    accept_str_err("\\");
    Expr* p = mk(E_PROTO, TK0);
    proto_tag(p);

    // operator lambda: \- is \(a,b){ a - b }
    if (p->u.proto.tag.str==NULL && accept_tag(TK_OP)) {
        Tk op = TK0;
        // \& is bit.and, a function (atmos#214)
        for (int i=0; i<6; i++) {
            if (!strcmp(BITOPS[i][0], op.str)) {
                err(op, "lambda error : invalid operator '%s' : use %s",
                    op.str, BITOPS[i][1]);
            }
        }
        Tk a = tk_id(op, "a");
        Tk b = tk_id(op, "b");
        Expr* e = NULL;
        if (in(BINS, op.str)) {
            proto_par(p, a, 0);
            proto_par(p, b, 0);
            e = mk(E_BIN, op);
            e->u.bin.e1 = mk(E_ACC, a);
            e->u.bin.e2 = mk(E_ACC, b);
        } else if (in(UNOS, op.str)) {
            proto_par(p, a, 0);
            e = mk(E_UNO, op);
            e->u.uno.e = mk(E_ACC, a);
        } else {
            err(op, "lambda error : invalid operator");
        }
        p->u.proto.blk = block1(e);
        return p;
    }

    if (accept_str("(")) {
        parser_pars(p);
        pars_no_tags(p->tk);
    } else if (accept_tag(TK_ID)) {
        proto_par(p, TK0, 0);
    } else {
        proto_par(p, tk_id(TK0,"it"), 0);
    }
    if (!check_str("{")) {
        err(TK1, "expected '{'");
    }
    p->u.proto.blk = proto_body();
    return p;
}

// After `func` or `task`:
//  (...) {...}             anonymous
//  f (...) {...}           set f = func
//  t.x.f (...) {...}       set t.x.f = func
//  o::f (...) {...}        set o.f = func (self, ...)
static Expr* parser_proto (void) {
    Tk tk = TK0;
    int task = !strcmp(tk.str, "task");

    Expr* p = mk(E_PROTO, tk);
    p->u.proto.task = task;

    // func :T (...) {...}
    proto_tag(p);
    if (p->u.proto.tag.str != NULL) {
        accept_str_err("(");
        parser_pars(p);
        pars_no_tags(tk);
        p->u.proto.blk = proto_body();
        return p;
    }

    if (accept_str("(")) {
        parser_pars(p);
        pars_no_tags(tk);
        p->u.proto.blk = proto_body();
        return p;
    }

    // the destination, and a second copy of it for a clause, which
    // reads the current value: `set f = $clause(f, ...)`
    accept_tag_err(TK_ID);
    Expr* dst = mk(E_ACC, TK0);
    Expr* cur = mk(E_ACC, TK0);
    char name[256];
    snprintf(name, sizeof(name), "%s", TK0.str);
    while (accept_str(".")) {
        Tk dot = TK0;
        accept_field_err();
        Expr* i1 = mk(E_INDEX, dot);
        i1->u.index.t    = dst;
        i1->u.index.kind = IDX_EXPR;
        i1->u.index.idx  = mk_field(TK0);
        dst = i1;
        Expr* i2 = mk(E_INDEX, dot);
        i2->u.index.t    = cur;
        i2->u.index.kind = IDX_EXPR;
        i2->u.index.idx  = mk_field(TK0);
        cur = i2;
        size_t len = strlen(name);
        snprintf(name+len, sizeof(name)-len, ".%s", TK0.str);
    }

    proto_tag(p);
    accept_str_err("(");
    parser_pars(p);
    if (HASTAG) {
        err(tk, "invalid parameter : expected 'var %s' for a tag", tk.str);
    }
    pars_no_tags(tk);
    p->u.proto.blk = proto_body();

    Expr* set = mk(E_SET, tk);
    list_add(&set->u.set.dsts, dst);
    set->u.set.src   = p;
    set->u.set.proto = 1;
    (void) cur;
    (void) name;
    return set;
}

///////////////////////////////////////////////////////////////////////////////
// STATEMENTS
///////////////////////////////////////////////////////////////////////////////

// spawn {...}  |  spawn T(...)  |  spawn @ts T(...)
// spawn [@ts] :L T(...)  |  pin t = spawn :L {...}: the instance is born
// with the tag :L (atmos#216); `:L [...]`, `:L &[...]` stay tables
static Expr* parser_spawn (void) {
    accept_str_err("spawn");
    Tk tk = TK0;
    Tk tag;
    memset(&tag, 0, sizeof(tag));
    Expr* pre = NULL;
    Expr* pool = NULL;
    if (accept_str("@")) {
        pool = parser_at_err();
    }
    if (accept_tag(TK_TAG)) {
        if (TK0.sep==TK1.sep &&
            (check_tag(TK_ID) || check_str("(") || check_str("{")))
        {
            tag = TK0;
        } else {
            pre = parser_tagged(TK0);
        }
    }
    if (pre==NULL && pool==NULL && check_str("{")) {
        Expr* e = mk(E_SPAWN_BLK, tk);
        e->u.sblk.tag = tag;
        e->u.sblk.blk = parser_block();
        return e;
    }
    Expr* e = mk(E_SPAWN, tk);
    e->u.spawn.ctx   = NULL;
    e->u.spawn.cpat  = NULL;
    e->u.spawn.gkind = 0;
    e->u.spawn.gpat  = NULL;
    e->u.spawn.pool  = pool;
    e->u.spawn.tag   = tag;
    FTASK = (pre == NULL);
    Expr* call = (pre == NULL) ? parser_6_pip(NULL) :
                 parser_6_pip(parser_5_bin(parser_2_suf(pre)));
    FTASK = 0;
    if (call->tag == E_INDEX && call->u.index.kind == IDX_EXPR &&
        call->u.index.idx->tag != E_TAG)
    {
        // spawn T [x]: an index now (atmos-index)
        err(tk, "expected call syntax : T [..] is an index : "
            "spawn T <- [..] or spawn T([..])");
    }
    if (call->tag != E_CALL) {
        err(tk, "expected call syntax");
    }
    super_ok(call);
    e->u.spawn.f    = call->u.call.f;
    e->u.spawn.args = call->u.call.es;
    return parser_7_out(e);
}

// val x  |  var x, y = e  |  val func f () {...}
// A token that may start an expression, in the same line as the
// previous one. It tells if a keyword such as `return` has arguments.
static int starts_expr (void) {
    static const char* NO[] = {
        "{", "}", ")", "]", ",", "=", "=>", ">", "else", "in", "on",
        "where", "with", NULL
    };
    static const char* PRE[] = { "-", "!", "#", "~", "&", NULL };
    if (TK0.sep!=TK1.sep || check_tag(TK_EOF)) {
        return 0;
    }
    if (is_lit(TK1.tag)) {
        return 1;
    }
    if (check_tag(TK_OP)) {
        return in(PRE, TK1.str);
    }
    return !in(NO, TK1.str);
}

// e1, e2, ...: a list with no parentheses, as the single expression
// `(e1, e2, ...)`.
static Expr* parser_exprs (void) {
    Tk tk = TK1;
    Expr* e = parser();
    if (!check_str(",")) {
        return e;
    }
    Expr* l = mk(E_LIST, tk);
    list_add(&l->u.list.es, e);
    while (accept_str(",")) {
        list_add(&l->u.list.es, parser());
    }
    return l;
}

// Statements that look like calls take their arguments with or
// without parentheses, up to the end of the expression:
//      return              no values: nothing else in the line
//      return e
//      return e1, e2       same as return (e1, e2)
static const char* EXITS[] = {
    "return", "break", "escape", "throw", "abort", "until", "while",
    "skip", NULL
};

static Expr* parser_exit (Tk tk) {
    Expr* call = mk(E_CALL, tk);
    call->u.call.f = mk(E_ACC, tk);
    if (starts_expr()) {
        list_add(&call->u.call.es, parser());
        while (accept_str(",")) {
            list_add(&call->u.call.es, parser());
        }
    }
    // return (e1, e2) is return e1, e2
    List* es = &call->u.call.es;
    if (es->n==1 && es->v[0]->tag==E_LIST) {
        *es = es->v[0]->u.list.es;
    }
    // abort t: a single task, as emit takes a single event
    if (!strcmp(tk.str,"abort") && es->n>1) {
        err(tk, "expected single argument");
    }
    return call;
}

static int is_exit (Expr* e) {
    return e->tag==E_CALL && e->u.call.f->tag==E_ACC &&
           in(EXITS, e->u.call.f->tk.str);
}

static Expr* parser_dcl (void) {
    Expr* dcl = mk(E_DCL, TK0);

    // pin val x  |  pin var x  |  pin x, as pin val x
    if (!strcmp(TK0.str,"pin")) {
        if (accept_str("var")) {
            dcl->u.dcl.mut = 1;
        } else {
            accept_str("val");
        }
    }
    // val func f () {...}  |  var func f  |  pin func f  |  pin var func f
    if (accept_str("func") || accept_str("task")) {
        Tk ktk = TK0;
        Expr* p = mk(E_PROTO, TK0);
        p->u.proto.task = !strcmp(TK0.str, "task");
        accept_tag_err(TK_ID);
        Tk id = TK0;
        // var func m.f (...): the destination and a second copy of it,
        // which reads the function to extend
        Expr* dst = mk(E_ACC, TK0);
        Expr* cur = mk(E_ACC, TK0);
        char name[256];
        snprintf(name, sizeof(name), "%s", TK0.str);
        int dots = 0;
        while (accept_str(".")) {
            Tk dot = TK0;
            accept_field_err();
            dots = 1;
            Expr* i1 = mk(E_INDEX, dot);
            i1->u.index.t    = dst;
            i1->u.index.kind = IDX_EXPR;
            i1->u.index.idx  = mk_field(TK0);
            dst = i1;
            Expr* i2 = mk(E_INDEX, dot);
            i2->u.index.t    = cur;
            i2->u.index.kind = IDX_EXPR;
            i2->u.index.idx  = mk_field(TK0);
            cur = i2;
            size_t len = strlen(name);
            snprintf(name+len, sizeof(name)-len, ".%s", TK0.str);
        }
        proto_tag(p);
        accept_str_err("(");
        parser_pars(p);
        Tk* tags = PTAGS;
        int ntags = NPTAGS;
        int has   = HASTAG;
        PTAGS  = NULL;
        NPTAGS = 0;
        HASTAG = 0;

        // An open function (atmos-oo#13): every `var func f` and `var
        // task T`, with or without tags. A clause enters the function
        // itself, which every path to it sees:
        //  var func f (x :T) {...}  -->  var f = $open(f, "f", 1, func (x) {...}, :T)
        int open = !strcmp(dcl->tk.str,"var") || has || dots;
        if (!open) {
            free(tags);
            dcl->u.dcl.n   = 1;
            dcl->u.dcl.ids = xalloc(sizeof(Tk));
            dcl->u.dcl.ids[0] = id;
            p->u.proto.blk = proto_body();
            dcl->u.dcl.set = p;
            dcl->u.dcl.rec = 1;
            return dcl;
        }
        if (strcmp(dcl->tk.str,"var") || dcl->u.dcl.mut) {
            err(ktk, "invalid %s : expected 'var %s' for a clause",
                ktk.str, ktk.str);
        }
        Clause cl = { ktk, strdup(name), ntags, tags, p, p->u.proto.task };
        Clause* up = CLAUSE;
        CLAUSE = &cl;
        int nsup = NSUPERS;
        p->u.proto.blk = proto_body();
        CLAUSE = up;
        if (NSUPERS > nsup) {
            err(SUPERS[nsup]->tk,
                "invalid Super : expected 'await Super(...)' or 'spawn Super(...)'");
        }
        if (!clauses_has(name)) {
            CLAUSES = realloc(CLAUSES, (NCLAUSES+1) * sizeof(char*));
            CLAUSES[NCLAUSES++] = strdup(name);
        }
        Expr* call = mk(E_CALL, ktk);
        call->u.call.f = mk(E_ACC, tk_id(ktk, "$open"));
        list_add(&call->u.call.es, cur);
        list_add(&call->u.call.es, mk(E_STR, tk_id(ktk, strdup(name))));
        list_add(&call->u.call.es, mk(E_BOOL, tk_id(ktk, "true")));
        list_add(&call->u.call.es, p);
        for (int i=0; i<ntags; i++) {
            if (tags[i].str == NULL) {
                list_add(&call->u.call.es, mk(E_NIL, tk_id(ktk, "nil")));
            } else {
                list_add(&call->u.call.es, mk(E_TAG, tags[i]));
            }
        }
        if (dots) {
            // var func m.f (...)  -->  set m.f = $open(m.f, ...)
            Expr* set = mk(E_SET, ktk);
            list_add(&set->u.set.dsts, dst);
            set->u.set.src = call;
            return set;
        }
        dcl->u.dcl.n   = 1;
        dcl->u.dcl.ids = xalloc(sizeof(Tk));
        dcl->u.dcl.ids[0] = id;
        dcl->u.dcl.set  = call;
        dcl->u.dcl.rec  = 1;
        dcl->u.dcl.open = 1;
        return dcl;
    }

    dcl->u.dcl.n = parser_ids(&dcl->u.dcl.ids);
    if (accept_str("=")) {
        if (check_str("await")) {
            AWU_N   = dcl->u.dcl.n;
            AWU_IDS = dcl->u.dcl.ids;
        }
        Expr* spw = check_str("spawn") ? parser_spawn() : parser_exprs();
        AWU_N   = 0;
        AWU_IDS = NULL;
        if (spw->tag == E_SPAWN_BLK) {
            // pin t = spawn {...}, also as `pin t = context X, spawn {...}`:
            // the block is promoted to an anonymous task with its own
            // identity, but `pub` inside it is still its owner (option B,
            // the author, 2026-12-20)
            if (strcmp(dcl->tk.str, "pin")) {
                err(dcl->tk,
                    "invalid assignment : unexpected transparent task");
            }
            Expr* p = mk(E_PROTO, spw->tk);
            p->u.proto.task = 1;
            p->u.proto.blk  = spw->u.sblk.blk;
            p->u.proto.blk_own = 1;
            Expr* e = mk(E_SPAWN, spw->tk);
            e->u.spawn.f   = p;
            e->u.spawn.tag = spw->u.sblk.tag;
            spw = e;
        }
        dcl->u.dcl.set = spw;
    }
    return dcl;
}

// Compound assignment operators.
static const char* SETS[] = {
    "+=", "-=", "*=", "/=", "//=", "%=", "++=",
    "&=", "|=", "^=", "<<=", ">>=", "&&=", "||=",
    NULL
};

// set x, t@1 = e  |  set x += e
static Expr* parser_set (void) {
    Expr* set = mk(E_SET, TK0);
    // set :out x = e
    if (check_tag(TK_TAG) && !strcmp(TK1.str,":out")) {
        next();
        set->u.set.out = 1;
    }
    do {
        Tk tk = TK1;
        Expr* e = parser();
        if (e->tag!=E_ACC && e->tag!=E_INDEX && e->tag!=E_NAT &&
            e->tag!=E_ME)
        {
            err(tk, "expected assignable expression");
        }
        list_add(&set->u.set.dsts, e);
    } while (accept_str(","));
    // set pub = e: the fields of the task, whole (atmos#229)
    for (int i=0; i<set->u.set.dsts.n; i++) {
        Expr* d = set->u.set.dsts.v[i];
        if (d->tag==E_ME && (set->u.set.dsts.n!=1 || set->u.set.out ||
                             check_op(SETS)))
        {
            err(d->tk, "invalid set : expected single destination and '='");
        }
    }
    if (set->u.set.out && (set->u.set.dsts.n!=1 || check_op(SETS))) {
        err(TK1, "invalid set :out : expected single destination and '='");
    }
    if (check_op(SETS)) {
        // a single destination, updated in place
        if (set->u.set.dsts.n != 1) {
            err(TK1, "invalid assignment : expected single destination");
        }
        next();
        bitop_err(TK0);
        set->u.set.op = xstrndup(TK0.str, TK0.len-1);
    } else {
        accept_str_err("=");
        set->u.set.src = parser_exprs();
        return set;
    }
    set->u.set.src = parser();
    return set;
}

// Body of a case: block, lambda, or expression.
static Expr* parser_case_body (void) {
    if (check_str("{")) {
        return parser_block();
    } else if (check_str("\\")) {
        return parser_lambda();
    } else {
        return block1(parser());
    }
}

static void ifs_add (Expr* ifs, Expr* cnd, int test, Expr* body) {
    int n = ifs->u.ifs.n;
    ifs->u.ifs.cases = realloc(ifs->u.ifs.cases, (n+1) * sizeof(Case));
    ifs->u.ifs.cases[n].cnd  = cnd;
    ifs->u.ifs.cases[n].test = test;
    ifs->u.ifs.cases[n].body = body;
    ifs->u.ifs.n++;
}

// if x {...} else {...}
// if x => \{...} else {...}
// if x => y => z
static Expr* parser_if (void) {
    Expr* ifs = mk(E_IFS, TK0);
    Expr* cnd = parser();
    if (check_str("{")) {
        ifs_add(ifs, cnd, 0, parser_block());
        if (accept_str("else")) {
            ifs_add(ifs, NULL, 0, parser_block());
        }
    } else {
        accept_str_err("=>");
        if (check_str("\\")) {
            ifs_add(ifs, cnd, 0, parser_lambda());
            if (accept_str("else")) {
                ifs_add(ifs, NULL, 0, parser_block());
            }
        } else {
            ifs_add(ifs, cnd, 0, block1(parser()));
            if (accept_str("=>")) {
                ifs_add(ifs, NULL, 0, block1(parser()));
            }
        }
    }
    return ifs;
}

// ifs { x => a ; y => b ; else => c }
// match e { x => a ; \{...} => b ; else => c }
static Expr* parser_ifs (int match) {
    Expr* ifs = mk(E_IFS, TK0);
    if (match) {
        ifs->u.ifs.head = parser();
    }
    accept_str_err("{");
    while (!check_str("}")) {
        Expr* cnd  = NULL;
        int   test = 0;
        int   els  = accept_str("else");
        if (els) {
            // last case
        } else if (match && check_str("\\")) {
            cnd  = parser_lambda();
            test = 1;
        } else {
            cnd = parser();
        }
        accept_str_err("=>");
        ifs_add(ifs, cnd, test, parser_case_body());
        if (els) {
            break;
        }
    }
    accept_str_err("}");
    return ifs;
}

// loop {...}  |  loop i {...}  |  loop k,v in e {...}  |  loop e on P {...}
static Expr* parser_loop (void) {
    Expr* loop = mk(E_LOOP, TK0);
    if (check_tag(TK_ID)) {
        loop->u.loop.n = parser_ids(&loop->u.loop.ids);
    }
    if (accept_str("on")) {
        // loop e on P {...} is loop { val e = await P ; ... }
        Tk tk = TK0;
        Expr* awt = mk(E_AWAIT, tk);
        AWU_N   = loop->u.loop.n;
        AWU_IDS = loop->u.loop.ids;
        awt->u.await.p = parser_await_blk(1);
        if (awt->u.await.p->pipe != NULL) {
            return loop_pipe(tk, awt->u.await.p, loop->u.loop.n,
                loop->u.loop.ids, parser_block());
        }
        Expr* fst = awt;
        if (loop->u.loop.n > 0) {
            fst = mk(E_DCL, tk);
            fst->tk.str = "val";
            fst->u.dcl.n   = loop->u.loop.n;
            fst->u.dcl.ids = loop->u.loop.ids;
            fst->u.dcl.set = awt;
            loop->u.loop.n = 0;
        }
        loop->u.loop.blk = parser_block();
        list_ins(&loop->u.loop.blk->u.block.es, 0, fst);
        return loop;
    } else if (accept_str("in")) {
        loop->u.loop.itr = parser();
    }
    loop->u.loop.blk = parser_block();
    return loop;
}

///////////////////////////////////////////////////////////////////////////////
// AWAIT PATTERNS
///////////////////////////////////////////////////////////////////////////////

// await / watching / loop on / mute / stage / solo take one of three tiers:
//   bare    : await P      one primary (a call spawns)
//   value   : await(E)     a plain value expression (a call is a
//                          value, not a spawn)
//   pattern : await<PAT>   the combinators, with their own levels:
//       1_prim : :any/:all, (E) value, <P> group, primary
//       2_pre  : !p
//       3_bin  : p&&p, then p||p
// Any of them may be followed by pipes: `await :X -> filter(f)`.

static Patt* parser_await_3_bin (void);

static Patt* mkp (PKind kind, Tk tk) {
    Patt* p = xalloc(sizeof(Patt));
    p->kind = kind;
    p->tk   = tk;
    return p;
}

// Pattern delimiters `<` and `>`: nested ones may come glued as the
// shift tokens `<<` and `>>`, which are split on demand.
static int accept_angle (const char* one) {
    if (accept_str(one)) {
        return 1;
    }
    if (check_tag(TK_OP) && TK1.len==2 &&
        TK1.str[0]==one[0] && TK1.str[1]==one[0])
    {
        // the first half is consumed, the second stays current
        TK0 = TK1;
        TK0.str = one;
        TK0.len = 1;
        TK1.str = one;
        TK1.len = 1;
        return 2;
    }
    return 0;
}

// The pattern of `mute <P> t(b)` is followed by its target.
static int ANGLE_TARGET = 0;

// Closes a pattern. If an operand follows in the same line, the `>`
// was meant as the operator of a predicate: `<:X until a > b>`.
static void accept_angle_close (void) {
    int ok = accept_angle(">");
    if (!ok) {
        err(TK1, "expected '>'");
    }
    Tk tk = TK0;
    int opnd = is_lit(TK1.tag) || check_tag(TK_ID) || check_tag(TK_TAG) ||
               check_str("(") || check_str("[");
    // the same for half of a `>>` that closes the outermost pattern
    int half = (ok==2 && ANGLE==0);
    int target = (ANGLE==0 && ANGLE_TARGET);
    if (half || (TK0.sep==TK1.sep && opnd && !target)) {
        err(tk, "pattern error : use parentheses to disambiguate");
    }
}

// `until` and `while` left the patterns, and so did the count `(n, P)`
// (atmos-await): `await :X -> filter(f)`, `await :X -> drop(n-1)`.
static void no_pred (void) {
    err(TK0, "invalid pattern : unexpected '%s' : use '-> filter \\{ ... }'",
        TK0.str);
}

static void no_cnt (Tk tk) {
    err(tk, "invalid pattern : unexpected count : use '-> drop(n-1)'");
}

// `await true` is gone (the author, 2026-12-20): an await names what it
// awaits, and the end of a task is seen only by who names it.
static void no_true (Expr* e) {
    if (e->tag==E_BOOL && !strcmp(e->tk.str,"true")) {
        err(e->tk, "invalid await : unexpected true");
    }
}

// (E): a value
static Patt* parser_await_parens (void) {
    Tk tk = TK0;
    FTASK = 1;
    Expr* e = parser();
    FTASK = 0;
    if (e->tag==E_IMPORT && MODS[e->u.import.mod].ftask && check_str(")")) {
        // await (import "f") (...): the file is a task to spawn
        next();
        Expr* c = parser_2_suf(e);
        if (c->tag != E_CALL) {
            err(tk, "expected call syntax");
        }
        Patt* p = mkp(PT_SPAWN, tk);
        p->e    = c->u.call.f;
        p->args = c->u.call.es;
        return p;
    }
    if (check_str(",")) {
        no_cnt(tk);
    }
    no_true(e);
    Patt* p = mkp(PT_VAL, tk);
    p->e = e;
    accept_str_err(")");
    return p;
}

// `@place pat`, after the `@` (events E12): the place is a name, `pub`
// or `(e)`; the pattern is a tag or a tagged table, in the same line
// (A4).
static Patt* parser_await_at (Patt* p) {
    if (accept_str("pub")) {
        p->at = mk(E_ME, TK0);
    } else if (accept_str("(")) {
        int angle = ANGLE;
        ANGLE = 0;
        p->at = parser();
        ANGLE = angle;
        accept_str_err(")");
    } else if (check_tag(TK_ID)) {
        p->at = parser_1_prim();
    } else {
        err(TK1, "invalid await : expected name, 'task', or '(' after '@'");
    }
    // a tag, or a label of a task by its goto tag (atmos#231)
    if ((!check_tag(TK_TAG) && !check_str("::")) || TK0.sep!=TK1.sep) {
        err(TK1, "invalid await : expected tag after the place");
    }
    p->e = parser_1_prim();
    return p;
}

static Patt* parser_await_1_prim (void) {
    // :any ts  :all ts  :any @ts :x  :all @ts :x
    if (check_tag(TK_TAG) &&
        (!strcmp(TK1.str,":any") || !strcmp(TK1.str,":all")))
    {
        next();
        int any = !strcmp(TK0.str, ":any");
        if (accept_str("@")) {
            return parser_await_at(mkp(any ? PT_ANYAT : PT_ALLAT, TK0));
        }
        Patt* p = mkp(any ? PT_ANY : PT_ALL, TK0);
        p->e = parser_2_suf(NULL);
        return p;

    // @t :x
    } else if (accept_str("@")) {
        return parser_await_at(mkp(PT_AT, TK0));

    } else if (accept_str("until") || accept_str("while")) {
        no_pred();
        return NULL;

    // <p>
    } else if (accept_angle("<")) {
        ANGLE++;
        Patt* p = parser_await_3_bin();
        ANGLE--;
        accept_angle_close();
        return p;

    // (E): a value  |  (E, P): a count  |  (import "f") (...): a task
    } else if (accept_str("(")) {
        return parser_await_parens();

    // primary: a call spawns
    } else {
        Tk tk = TK1;
        FTASK = 1;
        Expr* e = parser_2_suf(NULL);
        FTASK = 0;
        if (e->tag == E_CALL) {
            super_ok(e);
            Patt* p = mkp(PT_SPAWN, tk);
            p->e    = e->u.call.f;
            p->args = e->u.call.es;
            return p;
        }
        no_true(e);
        Patt* p = mkp(PT_VAL, tk);
        p->e = e;
        return p;
    }
}

// Whether a pattern awaits at a place.
static Patt* patt_at (Patt* p) {
    if (p == NULL) {
        return NULL;
    }
    if (p->kind==PT_AT || p->kind==PT_ANYAT || p->kind==PT_ALLAT) {
        return p;
    }
    Patt* a = patt_at(p->a);
    return (a != NULL) ? a : patt_at(p->b);
}

static Patt* parser_await_2_pre (void) {
    if (check_tag(TK_OP) && !strcmp(TK1.str,"!")) {
        next();
        Patt* p = mkp(PT_NOT, TK0);
        p->a = parser_await_2_pre();
        // an event at a place is not the absence of another
        Patt* at = patt_at(p->a);
        if (at != NULL) {
            err(at->tk, "invalid pattern : unexpected '@' after '!'");
        }
        return p;
    }
    return parser_await_1_prim();
}

// Combinators follow the precedence of the operators: `!`, then
// `&&`, then `||`.
static Patt* parser_await_bin (int and) {
    const char* op = and ? "&&" : "||";
    Patt* p1 = and ? parser_await_2_pre() : parser_await_bin(1);
    while (!TK1.semi && check_tag(TK_OP) && !strcmp(TK1.str,op)) {
        next();
        Patt* p = mkp(and ? PT_AND : PT_OR, TK0);
        p->a = p1;
        p->b = and ? parser_await_2_pre() : parser_await_bin(1);
        p1 = p;
    }
    return p1;
}

static Patt* parser_await_3_bin (void) {
    Patt* p1 = parser_await_bin(0);
    // inside `<...>`: after it, `<P> until c` (parser_await_until)
    if (ANGLE>0 && TK0.sep==TK1.sep && (check_str("until") || check_str("while"))) {
        next();
        no_pred();
    }
    return p1;
}

static Patt* parser_await (void) {
    return parser_await_blk(0);
}

// The pattern of a solo, stage, mute or context names events: it takes
// no pipes.
static Patt* parser_filter (void) {
    Patt* p = parser_await();
    if (p->pipe != NULL) {
        err(p->pipe->tk, "invalid pattern : unexpected pipe");
    }
    if (p->kind == PT_PIPE) {
        err(p->tk, "invalid pattern : unexpected '%s'", p->tk.str);
    }
    // a filter sees an event at a place by its value (A2)
    Patt* at = patt_at(p);
    if (at != NULL) {
        err(at->tk, "invalid pattern : unexpected '@'");
    }
    return p;
}

///////////////////////////////////////////////////////////////////////////////
// PIPES AFTER A PATTERN (atmos-await)
///////////////////////////////////////////////////////////////////////////////

// `await P -> f -> g`: the events of P go through the pipes, as the
// values of a source: `$evsrc() -> f -> g`. The await takes the first
// value that comes out; `loop x on P -> f {...}`, each one.

static int EVN = 0;

// A task or a pool ends once: a pipe after it is an error.
static void chk_pipe (Patt* p) {
    if (p == NULL) {
        return;
    }
    if (p->kind==PT_SPAWN || p->kind==PT_ANY || p->kind==PT_ALL) {
        err(p->tk, "invalid pipe : expected events : got %s",
            (p->kind == PT_SPAWN) ? "task" : "pool");
    }
    chk_pipe(p->a);
    chk_pipe(p->b);
}

// P until c  |  P while c: the events of P for which `c` holds (or not),
// in the same line as P (on the next line, `until c` is the exit of a
// loop). `it` is the event, as in `-> filter \{ c }`, and so are the names
// that the await gives: `\(it, ...) { val e = it ; c }`. The condition is a
// predicate of the pattern (PT_PIPE with a plain function), with no
// source and no pipes: the await gives the event, and runs no `iter`.
// If `c` is a lambda, it is called with all the values of the event, as in
// `-> filter` (the author, 2026-12-22): `P until \(_, b) { c }`.
static Expr* ab_dcl (Tk tk, const char* kind, int n, Tk* ids, Expr* set);
static Expr* ab_acc (Tk tk, const char* id);
static Expr* ab_call (Tk tk, Expr* f, Expr* a, Expr* b);

// The function literal `e`, maybe in parentheses, or NULL.
static Expr* func_lit (Expr* e) {
    while (e->tag == E_PARENS) {
        e = e->u.parens.e;
    }
    return (e->tag==E_PROTO && !e->u.proto.task && !e->u.proto.thread) ? e : NULL;
}

static Patt* parser_await_until (Patt* p, int n, Tk* ids) {
    if (!(TK0.sep==TK1.sep && (check_str("until") || check_str("while")))) {
        return p;
    }
    next();
    Tk tk = TK0;
    int wh = !strcmp(tk.str, "while");
    Expr* c = parser();
    Expr* lam = func_lit(c);
    Expr* f = lam;
    // with no names and no `!`, the lambda is the predicate itself
    if (lam==NULL || wh || n>0) {
        // `\(it, b) { val a = it ; c }`, or, for a lambda,
        // `\($it, ...) { val a = $it ; val b = ... ; c($it, ...) }`
        const char* it = (lam == NULL) ? "it" : "$it";
        f = mk(E_PROTO, tk);
        proto_par(f, tk_id(tk, it), 0);
        if (lam != NULL) {
            f->u.proto.dots = 1;
            c = ab_call(tk, lam, ab_acc(tk, it), mk(E_DOTS, tk_id(tk, "...")));
        }
        Tk* is = xalloc((n+1) * sizeof(Tk));
        for (int i=0; i<n; i++) {
            is[i] = ids[i];
            is[i].same = 1;
            if (lam==NULL && i>0) {
                proto_par(f, is[i], 0);
            }
        }
        if (wh) {
            Tk t = tk;
            t.tag = TK_OP;
            t.str = "!";
            t.len = 1;
            Expr* u = mk(E_UNO, t);
            Expr* ps = mk(E_PARENS, tk);
            ps->u.parens.e = c;
            u->u.uno.e = ps;
            c = u;
        }
        Expr* blk = block1(c);
        if (lam!=NULL && n>1) {
            list_ins(&blk->u.block.es, 0,
                ab_dcl(tk, "val", n-1, &is[1], mk(E_DOTS, tk_id(tk, "..."))));
        }
        if (n>0 && strcmp(is[0].str,it) && strcmp(is[0].str,"_")) {
            list_ins(&blk->u.block.es, 0, ab_dcl(tk, "val", 1, is, ab_acc(tk, it)));
        }
        f->u.proto.blk = blk;
    }
    Patt* w = mkp(PT_PIPE, tk);
    w->a = p;
    w->e = f;
    return w;
}

// The pipes after the pattern `p`, if any.
static Patt* parser_await_pipe (Patt* p) {
    if (TK1.semi || !check_str("->")) {
        return p;
    }
    chk_pipe(p);
    Tk tk = TK1;
    p->src  = xfmt("$ev%d", ++EVN);
    p->pipe = parser_3_met(mk(E_ACC, tk_id(tk, p->src)));
    return p;
}

// `P until c`, then the pipes; `until` is the last clause, and so the
// condition takes a pipe after it (`until c -> f` is `until (c -> f)`)
static Patt* parser_await_tail (Patt* p, int n, Tk* ids) {
    p = parser_await_until(p, n, ids);
    if (p->kind==PT_PIPE && check_str("->")) {
        err(TK1, "invalid pattern : unexpected '->'");
    }
    p = parser_await_pipe(p);
    if (p->pipe!=NULL && TK0.sep==TK1.sep &&
        (check_str("until") || check_str("while")))
    {
        next();
        err(TK0, "invalid pattern : unexpected '%s' after pipes : use '-> filter \\{ ... }'",
            TK0.str);
    }
    return p;
}

static Expr* ab_acc (Tk tk, const char* id) {
    return mk(E_ACC, tk_id(tk, id));
}

static Expr* ab_nil (Tk tk) {
    Tk t = tk;
    t.tag = TK_KEY;
    t.str = "nil";
    t.len = 3;
    return mk(E_NIL, t);
}

static Expr* ab_bin (Tk tk, const char* op, Expr* a, Expr* b) {
    Tk t = tk;
    t.tag = TK_OP;
    t.str = op;
    t.len = strlen(op);
    Expr* e = mk(E_BIN, t);
    e->u.bin.e1 = a;
    e->u.bin.e2 = b;
    return e;
}

static Expr* ab_call (Tk tk, Expr* f, Expr* a, Expr* b) {
    Expr* e = mk(E_CALL, tk);
    e->u.call.f = f;
    if (a != NULL) {
        list_add(&e->u.call.es, a);
    }
    if (b != NULL) {
        list_add(&e->u.call.es, b);
    }
    return e;
}

// until c
static Expr* ab_until (Tk tk, Expr* c) {
    return ab_call(tk, ab_acc(tk, "until"), c, NULL);
}

// val/var ids = set (set may be NULL)
static Expr* ab_dcl (Tk tk, const char* kind, int n, Tk* ids, Expr* set) {
    Expr* e = mk(E_DCL, tk_id(tk, kind));
    e->u.dcl.n   = n;
    e->u.dcl.ids = ids;
    e->u.dcl.set = set;
    return e;
}

static Tk* ab_ids (Tk tk, const char* pre, int n) {
    Tk* ids = xalloc(n * sizeof(Tk));
    for (int i=0; i<n; i++) {
        ids[i] = tk_id(tk, xfmt("%s_%d", pre, i));
    }
    return ids;
}

// `val $evN = $evsrc()`, `val $evN_p = $evN -> f`,
// `val $evN_f = $evstep($evN, $evN_p)`: the head of the block
static void ab_pipe_head (Tk tk, Patt* p, List* l, const char** pp,
                          const char** ff)
{
    Tk* ev = xalloc(sizeof(Tk));
    ev[0] = tk_id(tk, p->src);
    list_add(l, ab_dcl(tk, "val", 1, ev,
        ab_call(tk, ab_acc(tk, "$evsrc"), NULL, NULL)));
    *pp = xfmt("%s_p", p->src);
    Tk* pi = xalloc(sizeof(Tk));
    pi[0] = tk_id(tk, *pp);
    list_add(l, ab_dcl(tk, "val", 1, pi, p->pipe));
    *ff = xfmt("%s_f", p->src);
    Tk* fi = xalloc(sizeof(Tk));
    fi[0] = tk_id(tk, *ff);
    list_add(l, ab_dcl(tk, "val", 1, fi,
        ab_call(tk, ab_acc(tk, "$evstep"), ab_acc(tk, p->src), ab_acc(tk, *pp))));
}

// The values of one step: an await on the pattern, whose function
// (`$evstep`, PT_PIPE) pulls the pipes when the await starts and at each
// event that matches the pattern, without waking the task while they
// give `nil, :todo`; then the step (`$evget`), or nil at their end.
//  await <P pipe f> ; set vs = $evget(src)
// With no vs, the step is the last expression, with all of its values.
static void ab_pull (Tk tk, Patt* p, const char* ff, int m, Tk* vs, List* l,
                     int at)
{
    Patt* q = xalloc(sizeof(Patt));
    *q = *p;
    q->pipe = NULL;
    q->src  = NULL;
    Patt* w = mkp(PT_PIPE, p->tk);
    w->a = q;
    w->e = ab_acc(tk, ff);
    Expr* awt = mk(E_AWAIT, tk);
    awt->u.await.p = w;
    list_ins(l, at, awt);
    Expr* get = ab_call(tk, ab_acc(tk, "$evget"), ab_acc(tk, p->src), NULL);
    if (vs == NULL) {
        list_ins(l, at+1, get);
        return;
    }
    Expr* set = mk(E_SET, tk);
    for (int i=0; i<m; i++) {
        list_add(&set->u.set.dsts, mk(E_ACC, vs[i]));
    }
    set->u.set.src = get;
    list_ins(l, at+1, set);
}

// await P -> f: do { head ; pull ; $evget(src) }, the n values of the
// step (multi M5)
static Expr* await_pipe (Tk tk, Patt* p) {
    Expr* e = mk(E_DO, tk);
    e->u.xdo.blk = mk(E_BLOCK, tk);
    List* l = &e->u.xdo.blk->u.block.es;
    const char* pf;
    const char* ff;
    ab_pipe_head(tk, p, l, &pf, &ff);
    ab_pull(tk, p, ff, 0, NULL, l, l->n);
    return e;
}

// inside the body of a thread: `*e` parses (its result)
static int THR_BODY = 0;

// The list of a thread or a lock: `(&x, move y, z)`, the names of the
// parameters of its function: `&x` a frozen value, by reference; `move
// y` a mutable one, which leaves `y` (data#2); `z` a static value (#4).
// `*` stands for the move in what the runtime gets.
static int parser_tlist (const char* what, Tk** pns, char** psg) {
    accept_str_err("(");
    Tk* ns = NULL;
    int n = 0;
    char* sg = NULL;
    while (!check_str(")")) {
        char sign = ' ';
        if (accept_str("&")) {
            sign = '&';
        } else if (check_tag(TK_KEY) && !strcmp(TK1.str,"move")) {
            next();
            sign = '*';
        }
        accept_tag_err(TK_ID);
        for (int i=0; i<n; i++) {
            if (!strcmp(ns[i].str, TK0.str)) {
                err(TK0, "invalid %s : '%s' is repeated in the list", what, TK0.str);
            }
        }
        ns = realloc(ns, (n+1) * sizeof(Tk));
        sg = realloc(sg, (n+1) * sizeof(char));
        sg[n] = sign;
        ns[n++] = TK0;
        if (!accept_str(",")) {
            break;
        }
    }
    accept_str_err(")");
    // (a wait of a monitor takes a filter before its body)
    if (!check_str("{") && !(!strcmp(what,"lock") &&
          (check_str("->") || check_str("until") || check_str("while")))) {
        err(TK1, "expected '{'");
    }
    *pns = ns;
    *psg = sg;
    return n;
}

// The argument of a name of a list: `move x` takes the value out of
// `x`, which is left with nil.
static Expr* list_arg (Tk tk, Tk name, char sign, int lock) {
    if (sign != '*') {
        return mk(E_ACC, name);
    }
    Tk mt = tk;
    mt.str = "move";
    Expr* m = mk(E_UNO, mt);
    m->u.uno.e   = mk(E_ACC, name);
    // 3, 4: the list and the result of a thread; 5, 6: of a lock
    m->u.uno.shr = lock ? 5 : 3;
    return m;
}

// "&a,*b,c": the signs and the names of a list, for the runtime
static Expr* list_names (Tk tk, int n, Tk* ns, char* sg) {
    char* names = xfmt("%s", "");
    for (int i=0; i<n; i++) {
        names = xfmt("%s%s%s%s", names, (i > 0) ? "," : "",
            (sg[i] == ' ') ? "" : ((sg[i] == '&') ? "&" : "*"), ns[i].str);
    }
    return mk(E_STR, tk_id(tk, names));
}

// thread () {...} (atmos-threads): the block runs as a function on a
// thread of its own (thread.c), which the task awaits:
//  do { val $thrN = $thread(func () {...}) ; await($thrN) ; $thread_ret($thrN) }
static int THRN = 0;
static Expr* parser_thread (Tk tk) {
    if (!OPT_THREAD) {
        err(tk, "invalid thread : expected atm=[thread=true] in the .cfg of the program");
    }
    Tk* ns = NULL;
    char* sg = NULL;
    int n = parser_tlist("thread", &ns, &sg);
    Expr* f = mk(E_PROTO, tk);
    f->u.proto.thread = 1;
    for (int i=0; i<n; i++) {
        // inside, the name is the parameter, not a hiding of the outer one
        Tk par = ns[i];
        par.same = 1;
        proto_par(f, par, 0);
    }
    THR_BODY++;
    f->u.proto.blk = proto_body();
    THR_BODY--;

    // the sign of the result, on its last expression (#4l, #4n.1,
    // #4p.1, data#2): `move e` a value of the thread, `&e` frozen (the
    // operator `&` runs in the thread), none a static value
    char res = ' ';
    {
        List* es = &f->u.proto.blk->u.block.es;
        Expr* last = (es->n > 0) ? es->v[es->n-1] : NULL;
        if (last!=NULL && last->tag==E_UNO && !strcmp(last->tk.str,"move")) {
            // `move e`: the value leaves its place, and the thread
            res = '*';
            last->u.uno.shr = 4;
        } else if (last!=NULL && ((last->tag==E_UNO && !strcmp(last->tk.str,"&")) ||
                   (last->tag==E_TABLE && last->u.table.konst) ||
                   (last->tag==E_TAGGED && last->u.tagged.e->tag==E_TABLE &&
                    last->u.tagged.e->u.table.konst)))
        {
            // `&e`, or a constant constructor `&[...]`: as `&x` in the
            // list, a constant or a frozen value, which the thread checks
            res = '&';
            if (last->tag == E_UNO) {
                last->u.uno.shr = 4;
            }
        }
    }

    // $thread(f, "&a,*b,c", "*", a, b, c): the signs and the names of
    // the list, and the sign of the result
    Expr* start = mk(E_CALL, tk);
    start->u.call.f = ab_acc(tk, "$thread");
    list_add(&start->u.call.es, f);
    {
        list_add(&start->u.call.es, list_names(tk, n, ns, sg));
        list_add(&start->u.call.es, mk(E_STR, tk_id(tk,
            (res == ' ') ? "" : ((res == '&') ? "&" : "*"))));
    }
    for (int i=0; i<n; i++) {
        list_add(&start->u.call.es, list_arg(tk, ns[i], sg[i], 0));
    }

    const char* h = xfmt("$thr%d", ++THRN);
    Expr* e = mk(E_DO, tk);
    e->u.xdo.blk = mk(E_BLOCK, tk);
    List* l = &e->u.xdo.blk->u.block.es;
    Tk* ids = xalloc(sizeof(Tk));
    ids[0] = tk_id(tk, h);
    list_add(l, ab_dcl(tk, "val", 1, ids, start));
    Patt* p = mkp(PT_VAL, tk);
    p->e = ab_acc(tk, h);
    Expr* awt = mk(E_AWAIT, tk);
    awt->u.await.p = p;
    list_add(l, awt);
    list_add(l, ab_call(tk, ab_acc(tk, "$thread_ret"), ab_acc(tk, h), NULL));
    return e;
}

// Shared values (atmos-threads#3): `share`, `unshare` and `lock` are
// keywords, which need `atm=[thread=true]`.
static int LOCK_BODY = 0;
static int SHRN = 0;

static int shr_kw (const char* kw) {
    if (!(check_tag(TK_KEY) && !strcmp(TK1.str, kw))) {
        return 0;
    }
    if (!OPT_THREAD) {
        err(TK1, "invalid %s : expected atm=[thread=true] in the .cfg of the program", kw);
    }
    return 1;
}

// share e: a new shared box with the value of `e`, with no copy; a
// variable is left with nil (#3d): a `var` by `set`, a `pin` as in
// `unpin x` (the resolver drops the `set`)
//  share x  ->  do { val $shrN = (share x) ; set x = nil ; $shrN }
static Expr* parser_share (Tk tk, Expr* x) {
    Expr* sh = mk(E_UNO, tk);
    sh->u.uno.e = x;
    if (x->tag != E_ACC) {
        return sh;
    }
    Expr* e = mk(E_DO, tk);
    e->u.xdo.blk = mk(E_BLOCK, tk);
    List* l = &e->u.xdo.blk->u.block.es;
    Tk* id = xalloc(sizeof(Tk));
    id[0] = tk_id(tk, xfmt("$shr%d", ++SHRN));
    list_add(l, ab_dcl(tk, "val", 1, id, sh));
    Expr* set = mk(E_SET, tk);
    list_add(&set->u.set.dsts, mk(E_ACC, x->tk));
    set->u.set.src = ab_nil(tk);
    list_add(l, set);
    sh->u.uno.mv = set;
    list_add(l, mk(E_ACC, id[0]));
    return e;
}

// await(h): the program awaits the handle of a monitor, which the loop
// emits after an `emit s` in a lock of it (the author, 2026-12-19)
static Expr* ab_await_val (Tk tk, const char* h) {
    Patt* p = mkp(PT_VAL, tk);
    p->e = ab_acc(tk, h);
    Expr* awt = mk(E_AWAIT, tk);
    awt->u.await.p = p;
    return awt;
}

// unmonitor x: the value of the monitor, with no copy, at once; the
// monitor is closed (#3h; the author, 2026-12-19: no await)
//  do { val $shrN = $unshare(unpin x) ; $shrN }
static Expr* parser_unshare (Tk tk) {
    if (THR_BODY > 0) {
        err(tk, "invalid unmonitor : unexpected thread");
    }
    accept_tag_err(TK_ID);
    Tk x = TK0;
    Expr* e = mk(E_DO, tk);
    e->u.xdo.blk = mk(E_BLOCK, tk);
    List* l = &e->u.xdo.blk->u.block.es;
    // the box leaves `x` as in `unpin x`: `x` is left with nil
    Expr* unp = mk(E_UNO, tk);
    unp->tk.str = "unpin";
    unp->u.uno.e = mk(E_ACC, x);
    unp->u.uno.shr = 1;
    Tk* id = xalloc(sizeof(Tk));
    id[0] = tk_id(tk, xfmt("$shr%d", ++SHRN));
    list_add(l, ab_dcl(tk, "val", 1, id,
        ab_call(tk, ab_acc(tk, "$unshare"), unp, NULL)));
    list_add(l, mk(E_ACC, id[0]));
    return e;
}

// lock x (...) {...}: the value of the box `x` is reached only here,
// under its mutex (#3), which the program and a thread block for (the
// author, 2026-12-13). The body is a function with the rules of the
// body of a thread (the author, 2026-12-12): it reaches only `x`, the
// value of the box, and the names of the list, with the same signs (a
// copy `*y` enters the box); the value of the block is static, or `*e`,
// a copy that leaves it (#3b.1).
//  do { val $shrN = x ; $lock($shrN) ; defer { $unlock($shrN) } ;
//       $lock_out($lock_call(func (x, ...) {...}, "x,...", $shrN, ...), "*"|"") }
static const char* LOCK_X = NULL;

// The names of the list without the moved ones: the filter of a wait
// reads, and moves nothing.
static int list_nomove (int n, Tk* ns, char* sg, Tk** ms, char** mg) {
    *ms = xalloc((n>0 ? n : 1) * sizeof(Tk));
    *mg = xalloc((n>0 ? n : 1) + 1);
    int m = 0;
    for (int i=0; i<n; i++) {
        if (sg[i] != '*') {
            (*ms)[m] = ns[i];
            (*mg)[m] = sg[i];
            m++;
        }
    }
    return m;
}

static Expr* lock_proto (Tk tk, Tk x, int n, Tk* ns) {
    Expr* f = mk(E_PROTO, tk);
    f->u.proto.thread = 2;
    {
        Tk par = x;
        par.same = 1;
        proto_par(f, par, 0);
    }
    for (int i=0; i<n; i++) {
        Tk par = ns[i];
        par.same = 1;
        proto_par(f, par, 0);
    }
    return f;
}

static Expr* lock_args (Tk tk, const char* fn, Expr* f, const char* h,
                        int n, Tk* ns, char* sg)
{
    Expr* call = mk(E_CALL, tk);
    call->u.call.f = ab_acc(tk, fn);
    list_add(&call->u.call.es, f);
    list_add(&call->u.call.es, list_names(tk, n, ns, sg));
    list_add(&call->u.call.es, ab_acc(tk, h));
    for (int i=0; i<n; i++) {
        list_add(&call->u.call.es, list_arg(tk, ns[i], sg[i], 1));
    }
    return call;
}

// await lock x (...) -> filter \{ c } {...}: a monitor with one
// condition (the author, 2026-12-19). The filter runs inside the lock;
// false releases it and waits for an `emit x`. In the program:
//  do { val $h = x ; defer { $unlock($h) } ;
//       loop { until $lock_cond(fc, "...", $h, ...) ; await($h) } ;
//       $lock_out($lock_call(f, ...), sign) }
// with no filter: `await($h) ; $lock_cond(nil, ...)`. In a thread, the
// wait is inside $lock_cond (a condition variable), with no loop.
static Expr* parser_lock (Tk tk, int awt) {
    accept_tag_err(TK_ID);
    Tk x = TK0;
    if (!check_str("(")) {
        err(TK1, "expected '('");
    }
    Tk* ns = NULL;
    char* sg = NULL;
    int n = parser_tlist("lock", &ns, &sg);
    for (int i=0; i<n; i++) {
        if (!strcmp(ns[i].str, x.str)) {
            err(ns[i], "invalid lock : '%s' is repeated in the list", x.str);
        }
    }
    Expr* fc = NULL;
    Tk* ms = NULL;
    char* mg = NULL;
    int m = 0;
    if (awt && accept_str("->")) {
        accept_tag_err(TK_ID);
        if (strcmp(TK0.str, "filter")) {
            err(TK0, "invalid await lock : expected 'filter'");
        }
        accept_str_err("\\");
        m = list_nomove(n, ns, sg, &ms, &mg);
        fc = lock_proto(tk, x, m, ms);
        const char* lx = LOCK_X;
        LOCK_X = x.str;
        LOCK_BODY++;
        fc->u.proto.blk = proto_body();
        LOCK_BODY--;
        LOCK_X = lx;
    } else if (awt && (accept_str("until") || accept_str("while"))) {
        // `await lock x (...) until c`: `-> filter \{ c }`, with the
        // names of the list (no event: `it` is not declared)
        Tk wtk = TK0;
        m = list_nomove(n, ns, sg, &ms, &mg);
        fc = lock_proto(tk, x, m, ms);
        const char* lx = LOCK_X;
        LOCK_X = x.str;
        LOCK_BODY++;
        Expr* c = parser();
        LOCK_BODY--;
        LOCK_X = lx;
        // there is no event to call it with, and it would be always true
        // (the author, 2026-12-22)
        if (func_lit(c) != NULL) {
            err(func_lit(c)->tk, "invalid await lock : expected condition : got function");
        }
        if (!strcmp(wtk.str, "while")) {
            Tk t = wtk;
            t.tag = TK_OP;
            t.str = "!";
            t.len = 1;
            Expr* u = mk(E_UNO, t);
            Expr* ps = mk(E_PARENS, wtk);
            ps->u.parens.e = c;
            u->u.uno.e = ps;
            c = u;
        }
        fc->u.proto.blk = block1(c);
        if (!check_str("{")) {
            err(TK1, "expected '{'");
        }
    }
    Expr* f = lock_proto(tk, x, n, ns);
    const char* lx = LOCK_X;
    LOCK_X = x.str;
    LOCK_BODY++;
    f->u.proto.blk = proto_body();
    LOCK_BODY--;
    LOCK_X = lx;
    const char* sign = "";
    {
        List* es = &f->u.proto.blk->u.block.es;
        Expr* last = (es->n > 0) ? es->v[es->n-1] : NULL;
        if (last!=NULL && last->tag==E_UNO && !strcmp(last->tk.str,"move")) {
            sign = "*";
            last->u.uno.shr = 6;
        }
    }

    const char* h = xfmt("$shr%d", ++SHRN);
    Expr* e = mk(E_DO, tk);
    e->u.xdo.blk = mk(E_BLOCK, tk);
    List* l = &e->u.xdo.blk->u.block.es;
    Tk* id = xalloc(sizeof(Tk));
    id[0] = tk_id(tk, h);
    list_add(l, ab_dcl(tk, "val", 1, id, mk(E_ACC, x)));
    if (!awt) {
        list_add(l, ab_call(tk, ab_acc(tk, "$lock"), ab_acc(tk, h), NULL));
    }
    Expr* dfr = mk(E_DEFER, tk);
    dfr->u.defer.blk = block1(ab_call(tk, ab_acc(tk, "$unlock"), ab_acc(tk, h), NULL));
    list_add(l, dfr);
    if (awt) {
        Expr* cf = (fc != NULL) ? fc : ab_nil(tk);
        Expr* cnd = (fc != NULL) ?
            lock_args(tk, "$lock_cond", cf, h, m, ms, mg) :
            lock_args(tk, "$lock_cond", cf, h, 0, NULL, NULL);
        if (THR_BODY > 0) {
            // in a thread: the wait is a condition variable, inside
            list_add(l, cnd);
        } else if (fc == NULL) {
            list_add(l, ab_await_val(tk, h));
            list_add(l, cnd);
        } else {
            Expr* loop = mk(E_LOOP, tk);
            loop->u.loop.blk = mk(E_BLOCK, tk);
            List* b = &loop->u.loop.blk->u.block.es;
            list_add(b, ab_until(tk, cnd));
            list_add(b, ab_await_val(tk, h));
            list_add(l, loop);
        }
    }
    Expr* call = lock_args(tk, "$lock_call", f, h, n, ns, sg);
    list_add(l, ab_call(tk, ab_acc(tk, "$lock_out"), call,
        mk(E_STR, tk_id(tk, sign))));
    return e;
}

// loop xs on P -> f {...}:
//  do { head ; var vs ; loop { pull ; until vs[0] == nil ; val xs = vs ; ... } }
static Expr* loop_pipe (Tk tk, Patt* p, int n, Tk* ids, Expr* blk) {
    Expr* e = mk(E_DO, tk);
    e->u.xdo.blk = mk(E_BLOCK, tk);
    List* l = &e->u.xdo.blk->u.block.es;
    const char* pf;
    const char* ff;
    ab_pipe_head(tk, p, l, &pf, &ff);
    int m = (n > 1) ? n : 1;
    Tk* vs = ab_ids(tk, xfmt("%s_v", p->src), m);
    list_add(l, ab_dcl(tk, "var", m, vs, NULL));
    Expr* loop = mk(E_LOOP, tk);
    loop->u.loop.blk = blk;
    List* b = &blk->u.block.es;
    int i = 0;
    ab_pull(tk, p, ff, m, vs, b, i);
    i += 2;
    list_ins(b, i++, ab_until(tk, ab_bin(tk, "==", mk(E_ACC, vs[0]), ab_nil(tk))));
    if (n > 0) {
        Expr* set = NULL;
        if (n == 1) {
            set = mk(E_ACC, vs[0]);
        } else {
            set = mk(E_LIST, tk);
            for (int j=0; j<n; j++) {
                list_add(&set->u.list.es, mk(E_ACC, vs[j]));
            }
        }
        list_ins(b, i++, ab_dcl(tk, "val", n, ids, set));
    }
    list_add(l, loop);
    return e;
}

// The pattern of an await, or before a block (watching, loop on).
static Patt* parser_await_blk (int blk) {
    int n = AWU_N;
    Tk* ids = AWU_IDS;
    AWU_N = 0;
    AWU_IDS = NULL;

    // value: await(E)
    if (accept_str("(")) {
        Patt* p = parser_await_parens();
        if (blk && check_str(",")) {
            no_cnt(p->tk);
        }
        return parser_await_tail(p, n, ids);
    }

    // pattern: await<PAT>
    if (accept_angle("<")) {
        ANGLE++;
        Patt* p = parser_await_3_bin();
        ANGLE--;
        accept_angle_close();
        return parser_await_tail(p, n, ids);
    }

    // bare: await P, with no combinators and no loose values
    Patt* p = parser_await_3_bin();
    if (blk && check_str(",")) {
        no_cnt(p->tk);
    }
    Patt* b = p;
    int ok;
    if (b->kind == PT_VAL) {
        ETag t = b->e->tag;
        // await t  await t.x  await ts@i: a name, as in a call
        ok = (t==E_TAG || t==E_CLK || t==E_STR || t==E_NAT || t==E_BOOL ||
              t==E_TABLE || t==E_TAGGED || t==E_PROTO ||
              t==E_ACC || t==E_INDEX);
    } else {
        ok = (b->kind!=PT_AND && b->kind!=PT_OR && b->kind!=PT_NOT);
    }
    if (!ok) {
        // at the expression, not at what follows it
        err(b->tk, "invalid await : unexpected expression");
    }
    return parser_await_tail(p, n, ids);
}


///////////////////////////////////////////////////////////////////////////////
// 1_PRIM
///////////////////////////////////////////////////////////////////////////////

// A juxtaposed call argument, with no parentheses, is a single atom:
//  - a constructor, as in Lua: f "s", f :X, f [t], f \{...}, f 1s
//  - a name, a number, nil, true, false:  f x, f 10, f nil
// A name may carry fields and indexes, but not a call: f t.x is f(t.x).
// The argument binds tighter than any operator: f x + 1 is f(x) + 1.
// `&[` with no space: a constant table is an atom as `[` is (atmos#214);
// `f &x`, `f &(e)` stay binary, as `f -x` does.
static int check_amp_tab (void) {
    if (!check_str("&")) {
        return 0;
    }
    Lex lex = lexer_save();
    Tk t1 = TK1;
    Tk t0 = TK0;
    Delim* d0 = DELIM;
    next();
    int ret = check_str("[") && TK0.sep==TK1.sep;
    lexer_restore(lex);
    TK1 = t1;
    TK0 = t0;
    DELIM = d0;
    return ret;
}

// `f [..]` is an index (atmos-index): the call is `f <- [..]` or `f([..])`
static int check_call_cons (void) {
    return check_str("\\") ||
           check_tag(TK_STR) || check_tag(TK_TAG) ||
           check_tag(TK_NAT) || check_tag(TK_CLK) ||
           check_amp_tab();
}

static int check_call_name (void) {
    static const char* LITS[] = { "nil", "true", "false", NULL };
    if (check_tag(TK_NUM)) {
        return 1;
    }
    if (check_tag(TK_ID)) {
        return 1;
    }
    return !is_lit(TK1.tag) && in(LITS, TK1.str);
}

static int check_call_arg (void) {
    return check_call_cons() || check_call_name();
}

// @-qualifier, after '@': @(e) | @num | @id | @:tag.
// Returns NULL on no match.
static Expr* parser_at (void) {
    if (accept_str("(")) {
        int angle = ANGLE;
        ANGLE = 0;
        Expr* e = parser();
        ANGLE = angle;
        accept_str_err(")");
        return e;
    } else if (accept_tag(TK_TAG)) {
        return mk(E_TAG, TK0);
    } else if (check_tag(TK_NUM) || check_tag(TK_ID)) {
        return parser_1_prim();
    } else {
        return NULL;
    }
}

static Expr* parser_at_err (void) {
    Expr* e = parser_at();
    if (e == NULL) {
        err(TK1, "expected name, number, tag, or '('");
    }
    return e;
}

// The next two tokens are a keyword and `=`: no expression starts
// like this.
static int field_key (void) {
    if (!check_tag(TK_KEY)) {
        return 0;
    }
    Lex lex = lexer_save();
    Tk tk;
    lexer_token(&tk);
    lexer_restore(lex);
    return !is_lit(tk.tag) && !strcmp(tk.str,"=");
}

// [ e, id=e, .id=e, .[k]=e ]
static Expr* parser_table (void) {
    Expr* t = mk(E_TABLE, TK0);
    while (!check_str("]")) {
        Expr* key = NULL;
        Expr* val;
        if (accept_str(".")) {
            if (accept_str("[")) {
                int angle = ANGLE;
                ANGLE = 0;
                key = parser();
                ANGLE = angle;
                accept_str_err("]");
            } else if (check_tag(TK_KEY) || check_tag(TK_ID)) {
                // `.x=1`, the long form of `x=1`; `.loop=1`
                next();
                key = mk_field(TK0);
            } else {
                err(TK1, "expected name or '['");
            }
            accept_str_err("=");
            val = parser();
        } else if (field_key()) {
            // a keyword as the name of a field, as in `t.loop`
            next();
            key = mk_field(TK0);
            accept_str_err("=");
            val = parser();
        } else {
            val = parser();
            if (val->tag==E_ACC && accept_str("=")) {
                key = mk_field(val->tk);
                val = parser();
            } else if (val->tag==E_TABLE && check_str("=")) {
                // [[k]=v]: a computed key is `.[k]=v`
                err(TK1, "invalid table : expected '.[k]=v' : [k]=v is not a key");
            }
        }
        list_add(&t->u.table.ks, key);
        list_add(&t->u.table.vs, val);
        if (!accept_str(",")) {
            break;
        }
    }
    accept_str_err("]");
    return t;
}

static Expr* parser_1_prim_ (void);

// Nesting of primaries (parentheses, tables, blocks) and of prefix
// operators, bounded to protect the C stack of the compiler and of its
// later passes (review D-L11): a level of parentheses counts twice.
#define NEST_MAX 2000
static int NEST = 0;

static Expr* parser_1_prim (void) {
    if (NEST >= NEST_MAX) {
        err(TK1, "invalid expression : too deep");
    }
    NEST++;
    // only the first primary of the callee of a spawn or an await
    FTASK_NOW = FTASK;
    FTASK = 0;
    Expr* e = parser_1_prim_();
    FTASK_NOW = 0;
    NEST--;
    return e;
}

// After a tag: :X  :X [...]  :X (...)  :X &[...]
static Expr* parser_tagged (Tk tag) {
    if ((check_str("(") || check_str("[")) && TK0.sep==TK1.sep) {
        Expr* e = mk(E_TAGGED, tag);
        e->u.tagged.e = parser_1_prim();
        return e;
    } else if (check_tag(TK_OP) && !strcmp(TK1.str,"&") &&
               TK0.sep==TK1.sep)
    {
        // a constant gets its tag in its constructor (atmos-const#13a)
        next();
        accept_str_err("[");
        Expr* e = mk(E_TAGGED, tag);
        int angle = ANGLE;
        ANGLE = 0;
        e->u.tagged.e = parser_table();
        ANGLE = angle;
        konst_mark(e);
        return e;
    } else {
        return mk(E_TAG, tag);
    }
}

static Expr* parser_1_prim_ (void) {
    // lock x {...} (atmos-threads#3), a keyword with threads only
    if (shr_kw("lock")) {
        next();
        return parser_lock(TK0, 0);
    }
    // ::x:: a goto tag (atmos#231 G2), of a label name
    if (accept_str("::")) {
        return parser_gtag(E_GTAG, "goto tag");
    }
    // literals: nil, true, false, ..., num, str, nat, clk
    if (accept_str("nil")) {
        return mk(E_NIL, TK0);
    } else if (accept_str("true") || accept_str("false")) {
        return mk(E_BOOL, TK0);
    } else if (accept_str("...")) {
        return mk(E_DOTS, TK0);
    } else if (accept_tag(TK_NUM)) {
        return mk(E_NUM, TK0);
    } else if (accept_tag(TK_STR)) {
        return mk(E_STR, TK0);
    } else if (accept_tag(TK_NAT)) {
        return mk(E_NAT, TK0);
    } else if (accept_tag(TK_CLK)) {
        return mk(E_CLK, TK0);

    // return e  break e  escape e  throw e  abort e  skip
    } else if (check_tag(TK_KEY) && in(EXITS,TK1.str)) {
        next();
        return parser_exit(TK0);

    // :enter {...}  :enter \(x) {...}  :leave {...}  :leave \(x) {...}:
    // sections of the block of a context, plain tags elsewhere
    } else if (DEFX && check_tag(TK_TAG) && is_defsec(TK1.str)) {
        defsec_old(TK1);
        err(TK1, "invalid defer : unexpected %s : expected sections only", TK1.str);
        return NULL;

    } else if (CTXE!=NULL && check_tag(TK_TAG) &&
               (!strcmp(TK1.str,":enter") || !strcmp(TK1.str,":leave")))
    {
        next();
        Tk tk = TK0;
        if (!(check_str("{") || check_str("\\"))) {
            if ((check_str("(") || check_str("[")) && TK0.sep==TK1.sep) {
                Expr* e = mk(E_TAGGED, tk);
                e->u.tagged.e = parser_1_prim();
                return e;
            }
            return mk(E_TAG, tk);
        }
        Expr* e = mk(E_CTX_FN, tk);
        e->u.ctxfn.leave = !strcmp(tk.str, ":leave");
        e->u.ctxfn.ctx   = CTXE;
        if (check_str("{")) {
            Expr* p = mk(E_PROTO, tk);
            proto_par(p, tk_id(tk,"it"), 0);
            p->u.proto.blk = proto_body();
            e->u.ctxfn.f = p;
        } else {
            e->u.ctxfn.f = parser_lambda();
        }
        return e;

    // super(...), in the body of a function clause; Super(...), in the
    // body of a task clause (keywords)
    } else if (check_tag(TK_KEY) &&
               (!strcmp(TK1.str,"super") || !strcmp(TK1.str,"Super"))) {
        next();
        Tk tk = TK0;
        if (CLAUSE == NULL) {
            err(tk, "invalid %s : expected a clause", tk.str);
        }
        if (CLAUSE->task && strcmp(tk.str,"Super")) {
            err(tk, "invalid super : expected 'Super' in a task clause");
        }
        if (!CLAUSE->task && strcmp(tk.str,"super")) {
            err(tk, "invalid Super : expected 'super' in a function clause");
        }
        return parser_super(tk);

    // id: x, __v
    } else if (accept_tag(TK_ID)) {
        return mk(E_ACC, TK0);

    // tag: :X  :X [...]  :X (...)  :X &[...]
    } else if (accept_tag(TK_TAG)) {
        return parser_tagged(TK0);

    // table: [...]
    } else if (accept_str("[")) {
        int angle = ANGLE;
        ANGLE = 0;
        Expr* t = parser_table();
        ANGLE = angle;
        return t;

    // parens: (e)  (e1,e2)  ()
    } else if (accept_str("(")) {
        Tk tk = TK0;
        // (import "f") as the callee of a spawn or an await
        FTASK = FTASK_NOW;
        FTASK_NOW = 0;
        List es = parser_list(")");
        FTASK = 0;
        accept_str_err(")");
        if (es.n == 1) {
            Expr* e = mk(E_PARENS, tk);
            e->u.parens.e = es.v[0];
            return e;
        } else {
            Expr* e = mk(E_LIST, tk);
            e->u.list.es = es;
            return e;
        }

    // pub: the running task (atmos#229)
    } else if (accept_str("pub")) {
        return mk(E_ME, TK0);

    // func, task, lambda
    } else if (accept_str("func") || accept_str("task")) {
        // task import "f": the task whose body is the file (atmos-lang#166)
        if (!strcmp(TK0.str,"task") && accept_str("import")) {
            const char* path = parser_path();
            return import_task(TK0, path);
        }
        return parser_proto();
    } else if (check_str("\\")) {
        return parser_lambda();

    // val x = 10
    } else if (accept_str("val") || accept_str("var") || accept_str("pin")) {
        return parser_dcl();

    // set x = 10
    } else if (accept_str("set")) {
        return parser_set();

    // do :X {...}  do {...}  do(...)
    } else if (accept_str("do")) {
        Tk tk = TK0;
        if (check_tag(TK_TAG) || check_str("{")) {
            Expr* e = mk(E_DO, tk);
            if (accept_tag(TK_TAG)) {
                e->tk = TK0;
                e->u.xdo.esc = 1;
            }
            e->u.xdo.blk = parser_block();
            return e;
        } else {
            // do(e): evaluates and discards
            Expr* cmd = mk(E_ACC, tk);
            Expr* call = parser_2_suf(cmd);
            call = parser_6_pip(parser_5_bin(parser_3_met(call)));
            if (call->tag != E_CALL) {
                err(tk, "expected call syntax");
            }
            return call;
        }

    // import iter  |  import math, vector  |  val it = import iter
    } else if (accept_str("import") && check_tag(TK_ID)) {
        return parser_import_std(TK0);

    // import "file"
    } else if (!strcmp(TK0.str, "import")) {
        Tk tk = TK0;
        if (FTASK_NOW) {
            // spawn import "f" (...)  |  await import "f" (...)
            FTASK_NOW = 0;
            const char* path = parser_path();
            return import_task(TK0, path);
        }
        if (!PTOP) {
            err(tk, "invalid import : expected top-level statement");
        }
        const char* path = parser_path();
        return import_file(TK0, path);

    // test {...}: only of the main program (`atmos -t f.atm`): its
    // file, the files that it includes, and the environments, but not
    // the modules that it imports
    } else if (accept_str("test")) {
        Expr* e = mk(E_DO, TK0);
        int main = (BUSY[NBUSY-1] == 0);
        e->u.xdo.blk = parser_block();
        if (!OPT_TEST || !main) {
            e->u.xdo.blk->u.block.es.n = 0;
        }
        return e;

    // catch e {...}
    } else if (accept_str("catch")) {
        Expr* e = mk(E_CATCH, TK0);
        e->u.xcatch.cnd = parser();
        e->u.xcatch.blk = parser_block();
        return e;

    // goto e (atmos-goto)
    } else if (accept_str("goto")) {
        Expr* e = mk(E_GOTO, TK0);
        e->u.xgoto.e = parser();
        // goto ::done::: the end of the task, a `return` with no value
        Expr* v = e->u.xgoto.e;
        if (v->tag==E_GTAG && !strcmp(v->tk.str,"done")) {
            Tk tk = e->tk;
            tk.tag = TK_KEY;
            tk.str = "return";
            tk.len = 6;
            Expr* call = mk(E_CALL, v->tk);     // errors at `done`
            call->u.call.f = mk(E_ACC, tk);
            call->u.call.gdone = 1;
            return call;
        }
        return e;

    // defer { B }  |  defer { :exit {...} }
    // A body of sections only: `:exit` runs at the end of the scope.
    } else if (accept_str("defer")) {
        Expr* e = mk(E_DEFER, TK0);
        accept_str_err("{");
        Tk btk = TK0;
        if (check_tag(TK_TAG) && is_defsec(TK1.str)) {
            while (!check_str("}")) {
                if (!(check_tag(TK_TAG) && is_defsec(TK1.str))) {
                    err(TK1, "invalid defer : expected :exit");
                }
                defsec_old(TK1);
                next();
                Tk tk = TK0;
                if (e->u.defer.blk != NULL) {
                    err(tk, "invalid defer : repeated %s", tk.str);
                }
                e->u.defer.blk = parser_block();
            }
            accept_str_err("}");
            return e;
        }
        Expr* blk = mk(E_BLOCK, btk);
        DEFX = 1;
        blk->u.block.es = parser_stmts("}");
        DEFX = 0;
        accept_str_err("}");
        e->u.defer.blk = blk;
        return e;

    // if, ifs, match
    } else if (accept_str("if")) {
        return parser_if();
    } else if (accept_str("ifs")) {
        return parser_ifs(0);
    } else if (accept_str("match")) {
        return parser_ifs(1);

    // loop
    } else if (accept_str("loop")) {
        return parser_loop();

    // spawn {...}  spawn T(...)
    } else if (check_str("spawn")) {
        return parser_spawn();

    // thread () {...}
    } else if (accept_str("thread")) {
        return parser_thread(TK0);


    // tasks(n)  tasks(n, f)
    } else if (accept_str("tasks")) {
        Expr* e = mk(E_TASKS, TK0);
        accept_str_err("(");
        if (!check_str(")")) {
            e->u.tasks.n = parser();
            if (accept_str(",")) {
                // the order of its tasks (pool order)
                e->u.tasks.f = parser();
            }
        }
        accept_str_err(")");
        return e;

    // emit @to (e)
    } else if (accept_str("emit")) {
        Tk tk = TK0;
        // emit s, inside a lock of `s`: wakes who waits in `await lock s`
        // (the author, 2026-12-19)
        if (LOCK_X!=NULL && check_tag(TK_ID) && !strcmp(TK1.str, LOCK_X)) {
            next();
            return ab_call(tk, ab_acc(tk, "$lock_emit"), NULL, NULL);
        }
        Expr* e = mk(E_EMIT, tk);
        if (accept_str("@")) {
            if (accept_str("pub")) {
                // the place of the task (events E12)
                e->u.emit.to = mk(E_ME, TK0);
            } else {
                e->u.emit.to = parser_at_err();
                // no target is the task (events E14)
                if (e->u.emit.to->tag==E_TAG &&
                    !strcmp(e->u.emit.to->tk.str, ":task"))
                {
                    err(e->u.emit.to->tk,
                        "invalid emit : unexpected ':task' : use no target, "
                        "or '@pub' for its place");
                }
            }
        }
        // emit e  |  emit e, v1, v2  |  emit (e, v1, v2): a head, which
        // the patterns match, and the rest, which go along (multi M1)
        if (starts_expr()) {
            Expr* evt = parser_exprs();
            // `emit(g())` passes all the values of `g`, by the rule of
            // lists, as `throw(g())`
            if (evt->tag == E_PARENS) {
                evt = evt->u.parens.e;
            }
            e->u.emit.e = evt;
            return e;
        }
        // emit <- e
        Expr* call = parser_2_suf(mk(E_ACC, tk));
        call = parser_6_pip(parser_5_bin(parser_3_met(call)));
        if (call->tag != E_CALL) {
            err(tk, "expected call syntax");
        }
        if (call->u.call.es.n == 1) {
            e->u.emit.e = call->u.call.es.v[0];
        } else {
            if (call->u.call.es.n == 0) {
                err(tk, "expected argument");
            }
            Expr* l = mk(E_LIST, tk);
            l->u.list.es = call->u.call.es;
            e->u.emit.e = l;
        }
        return parser_7_out(e);

    // await P
    } else if (accept_str("await")) {
        if (shr_kw("unmonitor")) {
            err(TK1, "invalid await : 'unmonitor' does not await");
        }
        // await lock s (...) -> filter \{...} {...} (the author, 2026-12-19)
        if (shr_kw("lock")) {
            next();
            if (LOCK_BODY > 0) {
                err(TK0, "invalid lock : unexpected enclosing lock");
            }
            return parser_7_out(parser_lock(TK0, 1));
        }
        Expr* e = mk(E_AWAIT, TK0);
        int bare = !check_str("(") && !check_str("<") && !check_str("<<");
        e->u.await.p = parser_await();
        if (e->u.await.p->pipe != NULL) {
            return await_pipe(e->tk, e->u.await.p);
        }
        if (bare) {
            e->bare = "await";
        }
        return e;

    // stage [P] {...}  |  solo [P] {...}
    // stage [<P>], spawn T(...) | spawn {...} | tasks(n): the task or the
    // pool is the stage or the solo, with its reference
    } else if (check_str("stage") || check_str("solo")) {
        int kind = check_str("stage") ? 1 : 2;
        const char* name = (kind == 1) ? "stage" : "solo";
        accept_str(name);
        Expr* e = mk(E_SOLO, TK0);
        e->u.solo.kind = kind;
        Patt* p = NULL;
        if (!check_str("{") && !check_str(",")) {
            p = parser_filter();
            e->u.solo.fs    = xalloc(sizeof(Patt*));
            e->u.solo.fs[0] = p;
            e->u.solo.nf    = 1;
        }
        if (accept_str(",")) {
            Expr* cmd = parser_1_prim();
            if (cmd->tag == E_SPAWN) {
                cmd->u.spawn.gkind = kind;
                cmd->u.spawn.gpat  = p;
                return cmd;
            } else if (cmd->tag == E_TASKS) {
                cmd->u.tasks.gkind = kind;
                cmd->u.tasks.gpat  = p;
                return cmd;
            } else if (cmd->tag == E_SPAWN_BLK) {
                // spawn { solo {...} }
                e->u.solo.blk = cmd->u.sblk.blk;
                cmd->u.sblk.blk = block1(e);
                return cmd;
            }
            err(e->tk, xfmt("invalid %s : expected spawn or tasks", name));
        }
        e->u.solo.blk = parser_block();
        return e;

    // context [<P>] {... :enter ... :leave ...}     in place
    // context [<P>] X {...}                         the block, bound to X
    // context [<P>] X, spawn T(...) | spawn {...} | tasks(n)
    // X is a context value: what the block or the command starts lives
    // in it. The pattern is between `<` `>`, as in `mute <P> t(b)`: an
    // expression may follow.
    } else if (accept_str("context")) {
        Tk tk = TK0;
        Expr* e = mk(E_CONTEXT, tk);
        e->u.context.patt = NULL;
        e->u.context.pair = NULL;
        e->u.context.id   = -1;
        if (check_str("<") || check_str("<<")) {
            ANGLE_TARGET = 1;
            e->u.context.patt = parser_filter();
            ANGLE_TARGET = 0;
        }
        if (check_str("{")) {
            Expr* up = CTXE;
            CTXE = e;
            e->u.context.blk = parser_block();
            CTXE = up;
            return e;
        }
        Expr* x = parser_6_pip(NULL);
        e->u.context.pair = x;
        Expr* up = CTXE;
        CTXE = NULL;
        if (!accept_str(",")) {
            e->u.context.blk = parser_block();
            CTXE = up;
            return e;
        }
        Expr* cmd = parser_1_prim();
        CTXE = up;
        if (cmd->tag == E_SPAWN) {
            cmd->u.spawn.ctx  = x;
            cmd->u.spawn.cpat = e->u.context.patt;
            return cmd;
        } else if (cmd->tag == E_TASKS) {
            cmd->u.tasks.ctx  = x;
            cmd->u.tasks.cpat = e->u.context.patt;
            return cmd;
        } else if (cmd->tag == E_SPAWN_BLK) {
            // spawn { context X {...} }
            e->u.context.blk = cmd->u.sblk.blk;
            cmd->u.sblk.blk = block1(e);
            return cmd;
        }
        err(tk, "invalid context : expected spawn or tasks");
        return NULL;

    // mute [<P>] t(b)  |  mute [P] on :T {...}
    // The pattern names the events silenced (none: all of them). It is
    // bare only before `on`: `mute t(b)` would read as the spawn `t(b)`.
    } else if (accept_str("mute")) {
        Tk tk = TK0;
        Patt* p = NULL;
        int angle = 0;
        if (!check_str("on")) {
            angle = check_str("<") || check_str("<<");
            ANGLE_TARGET = 1;
            p = parser_filter();
            ANGLE_TARGET = 0;
        }
        if (accept_str("on")) {
            accept_tag_err(TK_TAG);
            Expr* e = mk(E_MUTE_ON, TK0);
            if (p != NULL) {
                e->u.mute_on.fs    = xalloc(sizeof(Patt*));
                e->u.mute_on.fs[0] = p;
                e->u.mute_on.nf    = 1;
            }
            e->u.mute_on.blk = parser_block();
            return e;
        }
        Expr* e = mk(E_MUTE, tk);
        if (!angle && p != NULL) {
            // mute t(b): read as a pattern, it is the call
            if (p->kind != PT_SPAWN) {
                err(tk, "expected call syntax");
            }
            e->u.mute.t    = p->e;
            e->u.mute.args = p->args;
            return parser_7_out(e);
        }
        Expr* call = parser_6_pip(NULL);
        if (call->tag != E_CALL) {
            err(tk, "expected call syntax");
        }
        e->u.mute.t    = call->u.call.f;
        e->u.mute.args = call->u.call.es;
        if (p != NULL) {
            e->u.mute.fs    = xalloc(sizeof(Patt*));
            e->u.mute.fs[0] = p;
            e->u.mute.nf    = 1;
        }
        return parser_7_out(e);

    // par {...} with {...}
    } else if (accept_str("par")) {
        Expr* e = mk(E_PAR, TK0);
        if (accept_tag(TK_TAG)) {
            if (!strcmp(TK0.str, ":all")) {
                e->u.par.mode = PAR_ALL;
            } else if (!strcmp(TK0.str, ":any")) {
                e->u.par.mode = PAR_ANY;
            } else {
                err(TK0, "invalid par : invalid tag");
            }
        }
        do {
            list_add(&e->u.par.blks, parser_block());
        } while (accept_str("with"));
        return e;

    // watching P {...} is par :any { false, await P } with { true, ... }
    } else if (accept_str("watching")) {
        Tk tk = TK0;
        Expr* awt = mk(E_AWAIT, tk);
        awt->u.await.p = parser_await_blk(1);
        if (awt->u.await.p->pipe != NULL) {
            awt = await_pipe(tk, awt->u.await.p);
        }
        Expr* e = mk(E_PAR, tk);
        e->u.par.mode = PAR_ANY;
        e->u.par.watch = 1;
        list_add(&e->u.par.blks, block1(awt));
        list_add(&e->u.par.blks, parser_block());
        return e;

    // until c  while c
    } else if (accept_str("until") || accept_str("while")) {
        return parser_exit(TK0);

    } else {
        err(TK1, "expected expression");
        return NULL;
    }
}

///////////////////////////////////////////////////////////////////////////////
// 2_SUF
///////////////////////////////////////////////////////////////////////////////

static int is_prefix (Expr* e) {
    switch (e->tag) {
        case E_TAG:
        case E_ACC:
        case E_NAT:
        case E_CALL:
        case E_INDEX:
        case E_PARENS:
        case E_TAGGED:
        case E_ME:
            return 1;
        case E_IMPORT:
            // a file as a task: `spawn import "f" (...)` (atmos-lang#166)
            return MODS[e->u.import.mod].ftask;
        default:
            return 0;
    }
}

// The next tokens are `#` alone, then `,` or `)`: the last position, and
// not the length of what follows (atmos-slices#127a).
static int check_last (void) {
    if (!check_str("#")) {
        return 0;
    }
    Lex lex = lexer_save();
    Tk t1 = TK1;
    Tk t0 = TK0;
    Delim* d0 = DELIM;
    next();
    int ret = check_str(",") || check_str(")") || check_str("]");
    lexer_restore(lex);
    TK1 = t1;
    TK0 = t0;
    DELIM = d0;
    return ret;
}

// A position of a slice `t[i, j]`: an expression; or `#` alone, only as
// `j`, the end, as the length of `t` (NULL: the default) (atmos-slices#19a).
// `#` before an expression is its length: `t[#t - 1, #]`.
static Expr* slice_pos (int end) {
    if (check_last()) {
        if (!end) {
            err(TK1, "invalid slice : '#' is only the end");
        }
        accept_str("#");
        return NULL;
    }
    if (check_str("+")) {
        err(TK1, "invalid slice : unexpected '+' : the end is '#'");
    }
    return parser();
}

// t[i, j]: `vector.slice(t, i, j)` (atmos-slices#12a), with `j` excluded
// (#14b); both positions are required, and there is no step. `i` is
// already parsed (NULL: `#` alone, an error), and the `,` taken.
static Expr* parser_slice (Expr* t, Tk tk, Expr* i) {
    Expr* j = slice_pos(1);
    if (check_str(",")) {
        err(TK1, "invalid slice : unexpected step");
    }
    accept_str_err("]");
    // `$slice`: `vector.slice`, with no import of `vector`
    Expr* call = mk(E_CALL, tk);
    call->u.call.f = mk(E_ACC, tk_id(tk, "$slice"));
    list_add(&call->u.call.es, t);
    list_add(&call->u.call.es, i);
    if (j != NULL) {
        list_add(&call->u.call.es, j);
    }
    return call;
}

// The token after the next one is `s`.
static int peek_str (const char* s) {
    Lex lex = lexer_save();
    Tk t1 = TK1;
    Tk t0 = TK0;
    Delim* d0 = DELIM;
    next();
    int ret = check_str(s);
    lexer_restore(lex);
    TK1 = t1;
    TK0 = t0;
    DELIM = d0;
    return ret;
}

// t[e]  t[#]  t[+]  t[i, j]  t.id
static Expr* parser_idx (Expr* e) {
    Expr* ret;
    if (accept_str("[")) {
        Tk tk = TK0;
        int angle = ANGLE;
        ANGLE = 0;
        ret = mk(E_INDEX, tk);
        ret->u.index.t = e;
        if (check_str("+") && peek_str("]")) {
            accept_str("+");
            ret->u.index.kind = IDX_NEXT;
        } else if (check_str("#") && peek_str("]")) {
            accept_str("#");
            ret->u.index.kind = IDX_LAST;
        } else {
            Expr* i = slice_pos(0);
            if (accept_str(",")) {
                ANGLE = angle;
                return parser_slice(e, tk, i);
            }
            ret->u.index.kind = IDX_EXPR;
            ret->u.index.idx  = i;
        }
        ANGLE = angle;
        accept_str_err("]");
    } else {
        accept_str_err(".");
        ret = mk(E_INDEX, TK0);
        accept_field_err();
        ret->u.index.t    = e;
        ret->u.index.kind = IDX_EXPR;
        ret->u.index.idx  = mk_field(TK0);
    }
    return ret;
}

static Expr* parser_2_suf (Expr* pre) {
    int no = check_str("emit") || check_str("spawn") ||
             check_str("mute") || check_str("thread");
    Expr* e = pre ? pre : parser_1_prim();
    if (pre==NULL && is_exit(e)) {
        // it has taken the whole expression
        return e;
    }

    // the last suffix was a juxtaposed argument: 1=constructor, 2=name
    int jux = 0;

    while (1) {
        if (check_str("::") && TK0.sep==TK1.sep) {
            // `o::f()` was a method call: not in the language
            err(TK1, "invalid symbol");
        }
        int ok = !no && is_prefix(e) && (
            TK0.sep==TK1.sep ||
            check_str(".")
        );
        if (!ok && (e->tag==E_STR || e->tag==E_TABLE) &&
            TK0.sep==TK1.sep && check_str("["))
        {
            // "abc"[1]: a literal is not a prefix (atmos#122c)
            err(TK1, "a literal is indexed in parentheses : (\"...\")[i], ([...])[i]");
            return NULL;
        }
        if (!ok) {
            if (jux != 0) {
                e->bare = "call";
            }
            return e;
        }

        Expr* ret;
        if (check_str(".") || check_str("[")) {
            ret = parser_idx(e);
            jux = 0;
        } else if (jux==2 && (check_str("(") || check_call_arg())) {
            // f g x  f g()  f x (y): f(g(x)) or f(g)(x)?
            err(TK1, "invalid call : expected parentheses");
            return NULL;
        } else if (jux==1 && check_call_name()) {
            // f "a" x
            err(TK1, "invalid call : expected parentheses");
            return NULL;
        } else if (accept_str("(")) {
            // f(...)
            ret = mk(E_CALL, TK0);
            ret->u.call.f  = e;
            ret->u.call.es = parser_list(")");
            accept_str_err(")");
            jux = 0;
        } else if (check_amp_tab()) {
            // f &[t]  :T &[t]: as `&[t] -> f` (#65)
            ret = mk(E_CALL, TK1);
            ret->u.call.f = e;
            accept_str_err("&");
            Tk tk = TK0;
            Expr* x = parser_1_prim();
            if (is_konst_ctor(x)) {
                konst_mark(x);
            } else {
                Expr* u = mk(E_UNO, tk);
                u->u.uno.e = x;
                x = u;
            }
            list_add(&ret->u.call.es, x);
            jux = 1;
        } else if (check_call_cons()) {
            // f "s"  f :X
            ret = mk(E_CALL, TK1);
            ret->u.call.f = e;
            list_add(&ret->u.call.es, parser_1_prim());
            jux = 1;
        } else if (e->tag!=E_TAG && e->tag!=E_TAGGED && check_call_name()) {
            // f x  f t.x  f 10  f nil
            ret = mk(E_CALL, TK1);
            ret->u.call.f = e;
            int id = check_tag(TK_ID);
            Expr* arg = parser_1_prim();
            while (id && TK0.sep==TK1.sep &&
                   (check_str(".") || check_str("[")))
            {
                arg = parser_idx(arg);
            }
            list_add(&ret->u.call.es, arg);
            jux = 2;
        } else {
            if (jux != 0) {
                e->bare = "call";
            }
            return e;
        }
        e = ret;
    }
}

///////////////////////////////////////////////////////////////////////////////
// 3_MET .. 7_OUT
///////////////////////////////////////////////////////////////////////////////

// Pipes `e` into `f`: as an extra first/last argument if `f` is
// already a call, or as its single argument otherwise.
static Expr* pipe (Tk tk, Expr* f, Expr* e, int first) {
    Expr* call = f;
    while (call->tag == E_PARENS) {
        call = call->u.parens.e;
    }
    // `F -> filter(g)`, `F --> count`: a bare name may be of `iter`;
    // in parentheses, `F -> (max)`, it is only the declared one (#204.1)
    if (first && f->tag!=E_PARENS) {
        Expr* g = (call->tag == E_CALL) ? call->u.call.f : call;
        if (g->tag == E_ACC) {
            g->stage = 1;
        }
    }
    if (call->tag == E_CALL) {
        list_ins(&call->u.call.es, first ? 0 : call->u.call.es.n, e);
        return f;
    } else {
        Expr* ret = mk(E_CALL, tk);
        ret->u.call.f = f;
        list_add(&ret->u.call.es, e);
        return ret;
    }
}

// Whether the last expression of parser_3_met took a single pipe, for a
// prefix operator over it (#65).
static int PIPED = 0;

// `await T(a) <- x` would be `(await T(a))(x)`, a call of the result of
// the task, not `await T(a, x)` as `spawn T(a) <- x` is: an error, as
// `await x * 1ms` (atmos#215)
static void await_bare (Expr* e) {
    if (e->bare!=NULL && !strcmp(e->bare,"await")) {
        err(TK1, "invalid await : use parentheses to disambiguate");
    }
}

static Expr* parser_3_met (Expr* pre) {
    Expr* e = pre ? pre : parser_2_suf(NULL);
    int piped = 0;
    while (!TK1.semi && accept_str("->")) {
        Tk tk = TK0;
        e = pipe(tk, parser_2_suf(NULL), e, 1);
        piped = 1;
    }
    if (!TK1.semi && check_str("<-")) {
        await_bare(e);
    }
    if (!TK1.semi && accept_str("<-")) {
        Tk tk = TK0;
        // `f <- -x`: the prefix goes in parentheses; a literal `&[...]` is
        // a primary, `f <- &[1]` (#65)
        Expr* x;
        if (check_op(UNOS)) {
            Tk op = TK1;
            if (strcmp(op.str, "&")) {
                err(op, "invalid pipe : expected parentheses : f <- (%sx)",
                    op.str);
            }
            x = parser_4_pre(NULL);
            if (x->tag == E_UNO) {
                err(op, "invalid pipe : expected parentheses : f <- (&x)");
            }
        } else {
            x = parser_3_met(NULL);
        }
        PIPED = 1;
        return pipe(tk, e, x, 0);
    }
    PIPED = piped;
    return e;
}

// &[...]: the table is a constant, and so is each constructor written
// directly as one of its entries (atmos-const#9a).
static void konst_mark (Expr* e) {
    if (e == NULL) {
        return;
    }
    if (e->tag == E_TAGGED) {
        e = e->u.tagged.e;
    }
    if (e->tag != E_TABLE) {
        return;
    }
    e->u.table.konst = 1;
    for (int i=0; i<e->u.table.vs.n; i++) {
        konst_mark(e->u.table.ks.v[i]);
        konst_mark(e->u.table.vs.v[i]);
    }
}

static int is_konst_ctor (Expr* e) {
    return e->tag==E_TABLE ||
           (e->tag==E_TAGGED && e->u.tagged.e->tag==E_TABLE);
}

static Expr* parser_4_pre_ (Expr* pre);

// a prefix operator nests as a primary (review D-L11)
static Expr* parser_4_pre (Expr* pre) {
    if (NEST >= NEST_MAX) {
        err(TK1, "invalid expression : too deep");
    }
    NEST++;
    Expr* e = parser_4_pre_(pre);
    NEST--;
    return e;
}

static Expr* parser_4_pre_ (Expr* pre) {
    // `*` is only the product (data#4): no `*"..."`, no copy by a sign
    if (pre==NULL && check_tag(TK_OP) && !strcmp(TK1.str,"*")) {
        err(TK1, "invalid '*' : a mutable string or a copy is data.copy(e)");
    }
    // monitor e (atmos-threads#3, the author 2026-12-19: the name)
    if (pre==NULL && shr_kw("monitor")) {
        next();
        Tk tk = TK0;
        return parser_share(tk, parser_4_pre(NULL));
    }
    // unmonitor s: the value of the monitor, at once (the author,
    // 2026-12-19: no await)
    if (pre==NULL && shr_kw("unmonitor")) {
        next();
        return parser_unshare(TK0);
    }
    // move e: the value leaves its place; only in a list, and as the last
    // expression of a thread or of a lock (data#2, data#3)
    if (pre==NULL && shr_kw("move")) {
        next();
        Tk tk = TK0;
        Expr* e = mk(E_UNO, tk);
        e->u.uno.e = parser_4_pre(NULL);
        return e;
    }
    // unpin x, unpin t.k: the value leaves its place (atmos-pin#39)
    if (pre==NULL && accept_str("unpin")) {
        Tk tk = TK0;
        Expr* x = parser_4_pre(NULL);
        if (!(x->tag==E_INDEX && x->u.index.kind==IDX_EXPR) && x->tag!=E_ACC) {
            err(tk, "invalid unpin : expected variable or field");
        }
        Expr* e = mk(E_UNO, tk);
        e->u.uno.e = x;
        return e;
    }
    if (pre!=NULL || !check_op(UNOS)) {
        return parser_3_met(pre);
    }
    next();
    Tk tk = TK0;
    // ~x is bit.not(x) (atmos#214)
    if (!strcmp(tk.str, "~")) {
        bitop_err(tk);
    }
    // &[...]  &:X [...]: a literal, a primary, so `&[1] -> f` is f(&[1])
    // (#65)
    if (!strcmp(tk.str,"&") && TK0.sep==TK1.sep &&
        (check_str("[") || check_tag(TK_TAG)))
    {
        Expr* x = parser_1_prim();
        if (is_konst_ctor(x)) {
            konst_mark(x);
            return parser_3_met(parser_2_suf(x));
        }
        x = parser_3_met(parser_2_suf(x));
        if (PIPED) {
            err(tk, "invalid '&' : expected parentheses : (&x)->f or &(x->f)");
        }
        Expr* e = mk(E_UNO, tk);
        e->u.uno.e = x;
        return e;
    }
    PIPED = 0;
    Expr* x = parser_4_pre(NULL);
    // -x->f: the prefix and the pipe go in parentheses (#65)
    if (PIPED) {
        err(tk, "invalid '%s' : expected parentheses : (%sx)->f or %s(x->f)",
            tk.str, tk.str, tk.str);
    }
    // &x, &(x): a check that the value is a constant (#65, data#11)
    Expr* e = mk(E_UNO, tk);
    e->u.uno.e = x;
    PIPED = 0;
    return e;
}

// Binary operators follow the precedence of C, from the weakest
// level, and associate to the left. The bitwise operators are
// functions of `bit` (atmos#214).
static const char* LEVELS[][8] = {
    { "||", NULL },
    { "&&", NULL },
    { "==", "!=", "??", "!?", NULL },
    { "<", "<=", ">", ">=", NULL },
    { "++", "<++", "++>", NULL },
    { "+", "-", NULL },
    { "*", "/", "//", "%", NULL },
};

#define NLEVELS ((int)(sizeof(LEVELS) / sizeof(LEVELS[0])))

static int check_level (int lvl) {
    if (!check_tag(TK_OP)) {
        return 0;
    }
    if (ANGLE > 0) {
        // in a predicate with no delimiters of its own
        if (!strcmp(TK1.str,">") || !strcmp(TK1.str,">>")) {
            return 0;
        }
        // operator of the predicate, or combinator of the pattern?
        if (!strcmp(TK1.str,"&&") || !strcmp(TK1.str,"||")) {
            err(TK1, "pattern error : use parentheses to disambiguate");
        }
    }
    // a `&` that starts a line is unary, a constant (atmos-const#11b):
    // the binary `&` stays on the line of its left operand
    if (!strcmp(TK1.str,"&") && new_line()) {
        return 0;
    }
    // so is a `-`, but for a line inside parentheses; and no operator
    // goes on after a `;` (the author, 2026-12-22)
    if (TK1.semi || (!strcmp(TK1.str,"-") && new_line() && !in_parens())) {
        return 0;
    }
    // a binary `&`, `|`, `^`, `<<`, `>>` (atmos#214)
    bitop_err(TK1);
    for (int i=0; i<8 && LEVELS[lvl][i]!=NULL; i++) {
        if (!strcmp(LEVELS[lvl][i], TK1.str)) {
            return 1;
        }
    }
    return 0;
}

static Expr* parser_5_lvl (int lvl, Expr* pre) {
    if (lvl == NLEVELS) {
        return parser_4_pre(pre);
    }
    Expr* e1 = parser_5_lvl(lvl+1, pre);
    while (check_level(lvl)) {
        // f x + 1 and await x + 1 read as f(x) + 1 and (await x) + 1:
        // the parentheses must say it, (f x) + 1
        if (e1->bare != NULL) {
            err(TK1, xfmt("invalid %s : use parentheses to disambiguate",
                e1->bare));
        }
        next();
        Expr* e = mk(E_BIN, TK0);
        e->u.bin.e1 = e1;
        Tk tk2 = TK1;
        e->u.bin.e2 = parser_5_lvl(lvl+1, NULL);
        // 1 + f x and 1 + await x: the same, for symmetry
        if (e->u.bin.e2->bare != NULL) {
            err(tk2, xfmt("invalid %s : use parentheses to disambiguate",
                e->u.bin.e2->bare));
        }
        e1 = e;
    }
    return e1;
}

static Expr* parser_5_bin (Expr* pre) {
    return parser_5_lvl(0, pre);
}

static void check_mix (Expr* pre, const char* op) {
    if (pre->out!=NULL && strcmp(pre->out,op)) {
        err(TK1, "operation error : use parentheses to disambiguate");
    }
}

static Expr* parser_6_pip (Expr* pre) {
    Expr* e = pre ? pre : parser_5_bin(NULL);
    while (1) {
        if (TK1.semi) {
            return e;
        } else if (check_str("-->")) {
            check_mix(e, "-->");
            next();
            Tk tk = TK0;
            e = pipe(tk, parser_5_bin(NULL), e, 1);
            e->out = "-->";
        } else if (check_str("<--")) {
            await_bare(e);
            // right to left
            check_mix(e, "<--");
            next();
            Tk tk = TK0;
            Expr* arg = parser_6_pip(NULL);
            if (arg->out!=NULL && !strcmp(arg->out,"-->")) {
                err(tk, "operation error : use parentheses to disambiguate");
            }
            return pipe(tk, e, arg, 0);
        } else {
            return e;
        }
    }
}

static Expr* parser_7_out (Expr* pre) {
    Expr* e = pre ? pre : parser_6_pip(NULL);
    while (!TK1.semi && accept_str("where")) {
        Expr* ret = mk(E_WHERE, TK0);
        accept_str_err("{");
        while (!check_str("}")) {
            Expr* dcl = mk(E_DCL, TK0);
            dcl->tk.str = "val";
            dcl->u.dcl.opt = 1;
            dcl->u.dcl.n = parser_ids(&dcl->u.dcl.ids);
            accept_str_err("=");
            dcl->u.dcl.set = parser();
            list_add(&ret->u.where.dcls, dcl);
        }
        accept_str_err("}");
        ret->u.where.e = e;
        e = ret;
    }
    return e;
}

static Expr* parser (void) {
    return parser_7_out(NULL);
}

// The value of the last statement of an environment file is the
// environment, which the runtime registers when it is not nil
// (atmos-envs#18): `$env(<value>)`, which is internal. A statement
// that is not a value (a declaration, a set, a test block, a named
// prototype, native code) registers nothing: an environment with a C
// `main` of its own ends with `nil`.
static void env_value (List* l, int from) {
    if (l->n <= from) {
        return;
    }
    Expr* last = l->v[l->n-1];
    switch (last->tag) {
        case E_DCL: case E_SET: case E_DEFER: case E_PROTO: case E_NAT:
            return;
        case E_DO:
            if (!strcmp(last->tk.str, "test")) {
                return;
            }
            break;
        default:
            break;
    }
    Expr* call = mk(E_CALL, last->tk);
    call->u.call.f = clause_name(last->tk, "$env");
    list_add(&call->u.call.es, last);
    l->v[l->n-1] = call;
}

Expr* parser_main (void) {
    MODS[0].file = 0;
    MODS[0].name = "main";
    NMODS = 1;
    // the main file: an import of it is a cycle
    char* real = realpath(FILES[0], NULL);
    if (real != NULL) {
        file_add(TK1, real, 0, "import");
    }
    BUSY[NBUSY++] = 0;
    lexer_token(&TK1);
    TK0 = TK1;
    Expr* e = mk(E_BLOCK, TK1);
    List l = { 0, NULL };
    // the environments of `--env` (after those of x.cfg), in the order
    // given: the first that registers is the primary
    for (int i=0; i<OPT_NENVS; i++) {
        int from = l.n;
        include_file(&l, TK1, OPT_ENVS[i]);
        env_value(&l, from);
    }
    // the files of the environments: their names are seen by every
    // module, as those of the runtime
    ENV_FILES = NFILES;
    List prog = parser_stmts("<eof>");
    for (int i=0; i<prog.n; i++) {
        list_add(&l, prog.v[i]);
    }
    e->u.block.es = l;
    accept_str_err("<eof>");
    return e;
}
