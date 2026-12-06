// Standard library.

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "atmos.h"
#include "lib.h"

AVal atm_g_print;
AVal atm_g_type;
AVal atm_g_tag;
AVal atm_g_tostring;
AVal atm_g_tonumber;
AVal atm_g_assert;
AVal atm_g_next;
AVal atm_g_iter;
AVal atm_g_open;
AVal atm_g_raw;
// `to`: the conversions, all open (atmos-iter#33d, #39a; named `into`
// by atmos#77, `xto` by atmos#79, and `to` again by atmos-libs#31a,
// once a module is a name only where it is imported)
AVal atm_g_to;
// `$import`: a standard module (atmos-libs#30a)
AVal atm_g_import;
AVal atm_g_super;
AVal atm_g_super_task;
AVal atm_g_is;
AVal atm_g_data;
AVal atm_g_env;
AVal atm_g_math;
// `_G`: the table of the program, seen by every module
AVal atm_g_G;

///////////////////////////////////////////////////////////////////////////////
// BASE
///////////////////////////////////////////////////////////////////////////////

// `v` as a string through the open function `tostring` (atmos-oo#13):
// its native form, unless a clause was added to it (owned).
AStatus a_tostring_open (AVal v, AVal* out) {
    // a dead string has no content to show (atmos-pin#38)
    if (v.type==A_STR && a_is_fin(v)) {
        return a_err_fin(v);
    }
    AFunc* g = A_FUNC_OF(atm_g_tostring);
    if (A_TAB_OF(g->caps[1])->an <= 2) {
        return a_deepstring(v, out);
    }
    int base = a_top;
    a_pushc(v);
    AStatus st = a_call(atm_g_tostring, base);
    if (st != A_OK) {
        return st;
    }
    AVal r = (a_top > base) ? a_stk[base] : a_nil();
    *out = (r.type == A_STR) ? (a_inc(r), r) : a_tostring(r);
    a_settop(base);
    return A_OK;
}

static AStatus print1 (AVal v) {
    AVal s;
    AStatus st = a_tostring_open(v, &s);
    if (st != A_OK) {
        return st;
    }
    fwrite(A_STR_OF(s)->s, 1, A_STR_OF(s)->len, stdout);
    a_dec(s);
    return A_OK;
}

// print(...): shows the arguments separated by tabs.
static AStatus std_print (AFunc* self, int argc, AVal* argv) {
    (void) self;
    for (int i=0; i<argc; i++) {
        if (i > 0) {
            fputc('\t', stdout);
        }
        AStatus st = print1(argv[i]);
        if (st != A_OK) {
            return st;
        }
    }
    fputc('\n', stdout);
    return A_OK;
}

// type(v): the name of the type as a tag.
static AStatus std_type (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_tagz(a_typename_sub(arg(argc,argv,0))));
    return A_OK;
}

// tag(v): the tag of a value, or nil (atmos-lang#180).
// tag(v, t): changes the tag of a table, a task or a pool to `t`, a
// string or nil; returns `v`.
static AStatus std_tag (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    if (argc < 2) {
        AVal t = a_tagof(v);
        a_inc(t);
        a_push(t);
        return A_OK;
    }
    if (a_settag(v, argv[1]) != A_OK) {
        return A_ERROR;
    }
    a_inc(v);
    a_push(v);
    return A_OK;
}

// tostring(v)
// to.string(v) always gives a frozen string (atmos#92c): a string itself
// if it is frozen, else a frozen copy; a tag its frozen text; any other
// value a new frozen string.
static AStatus std_tostring (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc,argv,0);
    AVal s;
    if (v.type==A_TAG && a_truthy(arg(argc,argv,1))) {
        // to.string(t, true): the name of the tag `t`, with no colon
        // (atmos#82a)
        s = a_bytes(A_TAG_OF(v)->s, A_TAG_OF(v)->len);
    } else if (v.type==A_STR && !a_str_frozen(v)) {
        if (a_is_fin(v)) {
            return a_err_fin(v);
        }
        s = a_bytes(A_STR_OF(v)->s, A_STR_OF(v)->len);
    } else {
        AStatus st = a_deepstring(v, &s);
        if (st != A_OK) {
            return st;
        }
    }
    A_STR_OF(s)->frozen = 1;
    a_push(s);
    return A_OK;
}

static AStatus std_tonumber (AFunc* self, int argc, AVal* argv);

// to.number(v, t): with a target `t` (atmos-libs#164c), the number of
// `v` as `:number.integer` (the integer equal to it, or nil if it is
// not exact or does not fit the build's integer, as Lua's
// math.tointeger) or as `:number.float` (the float equal to it);
// `:number` leaves it as it is. Out of line: `to.number(v)` pays one
// test.
static __attribute__((noinline)) AStatus tonumber_to (AFunc* self, AVal* argv) {
    const char* s = (argv[1].type == A_TAG) ? A_STR_OF(argv[1])->s : "";
    int k;
    if (!strcmp(s, "number.integer")) {
        k = 1;
    } else if (!strcmp(s, "number.float")) {
        k = 2;
    } else if (!strcmp(s, "number")) {
        k = 0;
    } else {
        return a_error("invalid to.number : expected :number, :number.integer or :number.float");
    }
    AStatus st = std_tonumber(self, 1, argv);
    if (st!=A_OK || k==0) {
        return st;
    }
    AVal* top = &a_stk[a_top-1];
    if (k == 1) {
        if (top->type == A_NUM) {
            AVal x = a_numi(top->u.n);
            *top = (x.type == A_INT) ? x : a_nil();
        }
    } else if (top->type == A_INT) {
        *top = a_num((AFloat) top->u.i);
    }
    return A_OK;
}

// tonumber(v): a number, or a string holding a whole number literal:
// an integer if it has neither a fraction nor an exponent.
static AStatus std_tonumber (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (argc>1 && argv[1].type!=A_NIL) {
        return tonumber_to(self, argv);
    }
    AVal v = arg(argc, argv, 0);
    if (v.type==A_SLICE && A_SLICE_BYTES(v)) {
        // the parse of C needs a NUL at the end: its bytes with one
        // (atmos-slices#118b)
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal c = a_bytes(A_STR_OF(A_SLICE_BASE(v))->s + A_SLICE_OFF(v), a_slice_len(v));
        AStatus st = std_tonumber(self, 1, &c);
        a_dec(c);
        return st;
    }
    if (a_isnum(v)) {
        a_push(v);
        return A_OK;
    }
    if (v.type != A_STR) {
        a_push(a_nil());
        return A_OK;
    }
    const char* s = A_STR_OF(v)->s;
    while (*s==' ' || *s=='\t' || *s=='\n') {
        s++;
    }
    const char* d = (*s=='-' || *s=='+') ? s+1 : s;
    int hex = (d[0]=='0' && (d[1]=='x' || d[1]=='X'));
    char* end;
    AVal ret;
    if (strpbrk(s, hex ? ".pP" : ".eEnN") == NULL) {
        // as a literal: a decimal that does not fit the integer is a
        // float, a hexadecimal wraps
        uint64_t u = strtoull(d, &end, hex ? 16 : 10);
        if (hex || u<=(uint64_t)A_INT_MAX) {
            ret = a_int((AInt)((*s == '-') ? 0 - u : u));
        } else {
            ret = a_num(A_STRTOR(s, &end));
        }
    } else {
        ret = a_num(A_STRTOR(s, &end));
    }
    int ok = (end != s) && (end != d);
    while (*end==' ' || *end=='\t' || *end=='\n') {
        end++;
    }
    ok = ok && (size_t)(end - A_STR_OF(v)->s) == A_STR_OF(v)->len;
    a_push(ok ? ret : a_nil());
    return A_OK;
}

// assert(v, msg): raises if `v` is falsy, else returns its arguments.
static AStatus std_assert (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (!a_truthy(arg(argc,argv,0))) {
        AVal msg = arg(argc, argv, 1);
        if (msg.type == A_NIL) {
            return a_error("assertion failed");
        }
        // the whole message, with no buffer of a_error (review D-L10)
        a_pay_clear();
        a_pay_add(a_tostring(msg));
        return a_throw();
    }
    for (int i=0; i<argc; i++) {
        a_pushc(argv[i]);
    }
    return A_OK;
}

// raw.next(x, k): the native walk of `x`, by its last key `k` (nil to
// start), as a loop walks it, and never a clause (atmos-iter#30a, #32a).
// Gives the next key and value, or nil after the last:
//  - table: the key and value that follow `k`
//  - string: the index `k+1` and its character
//  - number n: `k+1`, below `n`
//  - pool: the position `k+1` among the live tasks, and the task
//  - function: a call to it (an iterator), `k` ignored
static AStatus std_next (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal x = arg(argc, argv, 0);
    AVal k = arg(argc, argv, 1);
    switch (x.type) {
        case A_TAB: {
            uint32_t pos;
            if (!a_tab_after(A_TAB_OF(x), k, &pos)) {
                return a_error("invalid argument to 'next' : unknown key");
            }
            AVal k2, v2;
            if (a_tab_next(A_TAB_OF(x), &pos, &k2, &v2)) {
                a_pushc(k2);
                a_pushc(v2);
            } else {
                a_push(a_nil());
            }
            return A_OK;
        }
        case A_TASKS: {
            // the live task after the task `k`, by its spawn number, even
            // if `k` ended since (atmos-iter#58a)
            if (a_is_dead(x)) {
                return a_err_fin(x);
            }
            int64_t i = 0;
            if (k.type != A_NIL) {
                // a task of the pool, or one that ended and left it (as
                // a key just cleared, atmos-iter#45a)
                ANode* up = (k.type == A_XTASK) ? A_TASK_OF(k)->node.up : NULL;
                if (k.type!=A_XTASK || (up!=&A_TASKS_OF(x)->node && up!=NULL)) {
                    return a_error("invalid argument to 'next' : unknown key");
                }
                i = (int64_t) A_TASK_OF(k)->node.seq + 1;
            }
            ATask* t = a_tasks_iter(A_TASKS_OF(x), &i);
            if (t != NULL) {
                // the task as the key and as the value (atmos#130b)
                a_pushc(a_obj(&t->node.hdr));
                a_pushc(a_obj(&t->node.hdr));
            } else {
                a_push(a_nil());
            }
            return A_OK;
        }
        case A_STR:
        case A_INT:
        case A_NUM: {
            if (k.type!=A_NIL && k.type!=A_INT) {
                return a_error("invalid argument to 'next' : expected integer key : got %s",
                    a_typename(k));
            }
            int64_t i = (k.type == A_NIL) ? 0 : k.u.i + 1;
            if (x.type == A_STR) {
                if (i>=0 && i<(int64_t)A_STR_OF(x)->len) {
                    a_push(a_int(i));
                    a_push(a_int((unsigned char) A_STR_OF(x)->s[i]));
                } else {
                    a_push(a_nil());
                }
                return A_OK;
            }
            // the number as the key and as the value (atmos#130b)
            if (a_num_cmp(a_int(i), x) == -1) {
                a_push(a_int(i));
                a_push(a_int(i));
            } else {
                a_push(a_nil());
            }
            return A_OK;
        }
        case A_FUNC: {
            // a function is its own `next`: f(k) (atmos-iter#61b)
            int base = a_top;
            a_pushc(k);
            return a_call(x, base);
        }
        default:
            return a_error("invalid argument to 'next' : expected table, string, number, tasks or function : got %s",
                a_typename(x));
    }
}

// The collection of a function of `iter`: what `loop ... in` walks,
// but `nil`, which `a_next` walks. Its members are `v, k`: in a table or a pool, the value and
// its key; over a number `n`, `v` goes from `0` to `n-1` and `k` is
// `nil`; over two numbers `a, b`, from `a` up to `b` excluded, as the
// range of a loop, and over three, `a, b, s`, by the step `s`; over a function, the first and second values of each
// call, until it gives `nil`.
typedef struct {
    AVal xs, lim, step;
    int  swap;
} Cur;

// The collection is argument 0, or the range of arguments 0 and 1 when
// both are numbers and the call has the `nrest` arguments that follow.
// Sets `*next` to the index of the first argument after it.
static AStatus cur_init (const char* name, int argc, AVal* argv, int nrest,
    Cur* c, int* next)
{
    c->xs  = arg(argc, argv, 0);
    c->lim  = a_nil();
    c->step = a_nil();
    *next   = 1;
    if (a_isnum(c->xs) && argc>=2+nrest && a_isnum(argv[1])) {
        c->lim = argv[1];
        *next  = 2;
        // a third number is the step, if the call still has the
        // arguments that follow
        if (argc>=3+nrest && a_isnum(argv[2])) {
            c->step = argv[2];
            *next   = 3;
        }
    }
    if (c->xs.type!=A_TAB && c->xs.type!=A_SLICE && c->xs.type!=A_TASKS && c->xs.type!=A_STR && c->xs.type!=A_FUNC && !a_isnum(c->xs)) {
        return a_error("invalid argument to '%s' : expected table, tasks, string, number or function : got %s",
            name, a_typename(c->xs));
    }
    // the element of a step is its value, else its key (atmos-iter#61b)
    c->swap = 0;
    return A_OK;
}

static AStatus arg_fn (const char* name, AVal f) {
    if (f.type != A_FUNC) {
        return a_error("invalid argument to '%s' : expected function : got %s",
            name, a_typename(f));
    }
    return A_OK;
}

// What a function of `iter` does with each member: `each` gets the
// member and `f(v, k)` (or nil with no `f`), and stops the walk by
// returning 1, or by setting `*st`.
typedef int (*Each) (AVal v, AVal k, AVal r, void* ud, AStatus* st);

// Walks the collection of the arguments with `f(v, k)`, which is
// argument `*next` (optional if `opt`).
// The steps of a walk; `many` is a constant in each of its two uses, so
// that a source that gives two values at most (a number, a range, a
// string, a pool, a table with no tag) keeps the step of a_next, with no
// test for more values (atmos-lang#95).
static inline __attribute__((always_inline)) AStatus walk_steps (Cur* c,
    AVal f, Each each, void* ud, int many)
{
    AStatus st = A_OK;
    AVal pos=a_nil(), k=a_nil(), v=a_nil();
    while (1) {
        int nx = 0;
        if (many) {
            st = a_next_x_slow(c->xs, c->lim, c->step, &pos, &k, &v, &nx);
        } else {
            st = a_next(c->xs, c->lim, c->step, &pos, &k, &v);
        }
        if (st!=A_OK || k.type==A_NIL) {
            if (many && nx>0) {
                a_settop(a_top - nx);
            }
            break;
        }
        AVal vv = a_elem(k, v);
        AVal kk = k;
        AVal r = a_nil();
        if (f.type == A_FUNC) {
            // f(v, k, ...): the values after the second follow
            // (atmos-iter#53d)
            int ex = a_top - nx;
            int base = a_top;
            a_pushc(vv);
            a_pushc(kk);
            for (int i=0; many && i<nx; i++) {
                a_pushc(a_stk[ex+i]);
            }
            st = a_call(f, base);
            if (st != A_OK) {
                a_settop(ex);
                break;
            }
            r = (a_top > base) ? a_stk[base] : a_nil();
            a_inc(r);
            a_settop(ex);
        } else if (many && nx>0) {
            a_settop(a_top - nx);
        }
        int stop = each(vv, kk, r, ud, &st);
        a_dec(r);
        if (stop || st!=A_OK) {
            break;
        }
    }
    a_clr(&k);
    a_clr(&v);
    a_clr(&pos);
    return st;
}

static AStatus walk (const char* name, int argc, AVal* argv, int nrest,
    int opt, Each each, void* ud)
{
    Cur c;
    int next;
    if (cur_init(name, argc, argv, nrest, &c, &next) != A_OK) {
        return A_ERROR;
    }
    AVal f = arg(argc, argv, next);
    if (!(opt && f.type==A_NIL) && arg_fn(name, f)!=A_OK) {
        return A_ERROR;
    }
    // only a function or a tagged table may give more than two values
    if (a_next_many(c.xs)) {
        return walk_steps(&c, f, each, ud, 1);
    } else {
        return walk_steps(&c, f, each, ud, 0);
    }
}

// The members of `xs` in the order of its walk, keys ignored, for `a <++ b`
// and `a ++> b` (atmos#131a): each one owned, in a new array. They are all
// read before the first store, so that `xs` may be the side that changes.
typedef struct {
    AVal*  vs;
    size_t n;
    size_t cap;
} Members;

static int members_each (AVal v, AVal k, AVal r, void* ud, AStatus* st) {
    (void) k;
    (void) r;
    (void) st;
    Members* m = (Members*) ud;
    if (m->n == m->cap) {
        m->cap = (m->cap == 0) ? 8 : 2*m->cap;
        m->vs  = realloc(m->vs, m->cap * sizeof(AVal));
    }
    a_inc(v);
    m->vs[m->n++] = v;
    return 0;
}

void atm_members_free (AVal* vs, size_t n) {
    for (size_t i=0; i<n; i++) {
        a_dec(vs[i]);
    }
    free(vs);
}

AStatus atm_members (const char* op, AVal xs, AVal** vs, size_t* n) {
    *vs = NULL;
    *n  = 0;
    if (xs.type!=A_TAB && xs.type!=A_SLICE && xs.type!=A_TASKS &&
        xs.type!=A_STR && xs.type!=A_FUNC && !a_isnum(xs))
    {
        return a_error("invalid operation '%s' : expected iterable : got %s",
            op, a_typename(xs));
    }
    // a table with no tag: its values in the order of a_next, with no walk
    if (xs.type==A_TAB && xs.u.o->tag==0) {
        ATab* t = A_TAB_OF(xs);
        size_t cap = (size_t) t->an + 8;
        AVal* out = malloc(cap * sizeof(AVal));
        size_t i = 0;
        uint32_t pos = 0;
        AVal k, v;
        while (a_tab_next(t, &pos, &k, &v)) {
            if (i == cap) {
                cap = 2*cap;
                out = realloc(out, cap * sizeof(AVal));
            }
            a_inc(v);
            out[i++] = v;
        }
        *vs = out;
        *n  = i;
        return A_OK;
    }
    Members m = { NULL, 0, 0 };
    AStatus st = walk(op, 1, &xs, 0, 1, members_each, &m);
    if (st != A_OK) {
        atm_members_free(m.vs, m.n);
        return st;
    }
    *vs = m.vs;
    *n  = m.n;
    return A_OK;
}

// iter.first(xs [, f]): the first member `v` of `xs`, or the first for
// which `f(v, k)` is truthy, and its `k`; nil if there is none (named
// `find` before atmos-iter#68a). iter.count(xs [, f]): how many members,
// or how many for which `f(v, k)` is truthy (atmos-iter#63a).
typedef struct {
    int hasf;
    int found;
    int64_t n;
} First;

static int first_each (AVal v, AVal k, AVal r, void* ud, AStatus* st) {
    (void) st;
    First* x = ud;
    if (x->hasf && !a_truthy(r)) {
        return 0;
    }
    x->found = 1;
    a_pushc(v);
    a_pushc(k);
    return 1;
}

static int count_each (AVal v, AVal k, AVal r, void* ud, AStatus* st) {
    (void) v;
    (void) k;
    (void) st;
    First* x = ud;
    if (!x->hasf || a_truthy(r)) {
        x->n++;
    }
    return 0;
}

// whether the call has a function after its collection (or its range)
static int has_fn (int argc, AVal* argv) {
    int i = (argc>=2 && a_isnum(arg(argc,argv,0)) && a_isnum(arg(argc,argv,1))) ? 2 : 1;
    if (i==2 && argc>=3 && a_isnum(arg(argc,argv,2))) {
        i = 3;
    }
    return arg(argc, argv, i).type != A_NIL;
}

static AStatus std_first (AFunc* self, int argc, AVal* argv) {
    (void) self;
    First x = { has_fn(argc, argv), 0, 0 };
    AStatus st = walk("first", argc, argv, 0, 1, first_each, &x);
    if (st==A_OK && !x.found) {
        a_push(a_nil());
    }
    return st;
}

static AStatus std_count (AFunc* self, int argc, AVal* argv) {
    (void) self;
    First x = { has_fn(argc, argv), 0, 0 };
    if (walk("count", argc, argv, 0, 1, count_each, &x) != A_OK) {
        return A_ERROR;
    }
    a_push(a_int(x.n));
    return A_OK;
}

// iter.any(xs, f), iter.all(xs, f): whether `f(v, k)` is truthy for
// some member, or for every member (true if there is none).
typedef struct {
    int want;       // the answer of `f` that decides
    int hit;
} Any;

static int any_each (AVal v, AVal k, AVal r, void* ud, AStatus* st) {
    (void) v;
    (void) k;
    (void) st;
    Any* a = ud;
    if (a_truthy(r) == a->want) {
        a->hit = 1;
        return 1;
    }
    return 0;
}

static AStatus std_any (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Any a = { 1, 0 };
    if (walk("any", argc, argv, 1, 0, any_each, &a) != A_OK) {
        return A_ERROR;
    }
    a_push(a_bool(a.hit));
    return A_OK;
}

static AStatus std_all (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Any a = { 0, 0 };
    if (walk("all", argc, argv, 1, 0, any_each, &a) != A_OK) {
        return A_ERROR;
    }
    a_push(a_bool(!a.hit));
    return A_OK;
}

// The results of the combinators and sources of `iter` (atmos-iter#37a):
// tagged tables, lazy, walked again at each walk, by `a_next` with the
// position of the walk of their collection:
//  - `:iter.map [xs, f]`, `:iter.filter [xs, f]` (`[xs, f, lim, step]`
//    for a range): `f(v, k)` in place of each member, or the members
//    for which it is truthy
//  - `:iter.keys [xs]`, `:iter.fields [xs]`: the keys, the fields
//    whose keys are not numbers (no `iter.values`, atmos-iter#52a: the
//    values alone are `loop _, v in t`, or `to.vector`)
//  - `:iter.zip [xs, ys, ...]`: the members of its collections side by
//    side, until the shorter ends, as `[kx, ky, ...], ex, ey, ...`: the
//    keys of the collections in a new table, then each element
//    (atmos-iter#51a, #53d)
//  - `:iter.split [v, sep]`, `:iter.join [vs, sep]`, `:iter.repeat [v, n,
//    sep]`: the lazy forms of `vector.split`, `vector.join` and
//    `vector.repeat`, stepped in lvector.c (atmos-libs#29b)
// They are not called; an explicit `next` over one is an error.
enum { VIEW_MAP, VIEW_FILTER, VIEW_KEYS, VIEW_FIELDS, VIEW_ZIP,
       VIEW_SPLIT, VIEW_JOIN, VIEW_REPEAT, VIEW_N };
static AVal VIEW_TAGS[VIEW_N];
static uint32_t VIEW_IDS[VIEW_N];
// The tags of the views are registered one after the other at start, so
// that the kind of a view is its tag minus the first (VIEW_DENSE); if
// they were not, the list is searched.
static uint32_t VIEW_BASE;
static int VIEW_DENSE;

static inline int view_kind (AVal x) {
    if (x.type != A_TAB) {
        return -1;
    }
    uint32_t tag = A_TAB_OF(x)->hdr.tag;
    if (VIEW_DENSE) {
        uint32_t d = tag - VIEW_BASE;   // a tag before the first wraps
        return (d < VIEW_N) ? (int) d : -1;
    }
    if (tag == 0) {
        return -1;
    }
    for (int i=0; i<VIEW_N; i++) {
        if (tag == VIEW_IDS[i]) {
            return i;
        }
    }
    return -1;
}

int atm_is_view (AVal x) {
    return view_kind(x) >= 0;
}

static AVal view_src (AVal x) {
    return a_tab_get(A_TAB_OF(x), a_int(0));
}

int atm_elem_first (AVal x) {
    switch (view_kind(x)) {
        case VIEW_MAP:
            // the result is the value (atmos-iter#56a)
            return 0;
        case VIEW_FILTER:
            return atm_elem_first(view_src(x));
        case VIEW_KEYS:
        case VIEW_FIELDS:
            return 1;
        case VIEW_ZIP:
            return 0;
        default:
            // the element is the key: a number, a function, a pool
            // (atmos-iter#58a)
            return x.type==A_FUNC || x.type==A_TASKS || a_isnum(x);
    }
}

// composite keys (see below, atmos-iter#67d)
int atm_is_ckey (AVal k);
static AVal ckey (AVal k);
static AStatus ckey_set (AVal t, int i, AVal v);

// One step of a zip: its position is a function that only holds, for
// each collection, its position and its last two values.
static AStatus zip_hold (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    return A_OK;
}

static AStatus zip_step (AVal it, AVal* pos, AVal* k, AVal* v, int* nx) {
    ATab* t = A_TAB_OF(it);
    int n = (int) t->an;
    if (pos->type != A_FUNC) {
        // one more slot: the key, one table for the walk (#67d)
        a_set(pos, a_func(zip_hold, 3*n+1));
    }
    AVal* c = A_FUNC_OF(*pos)->caps;
    for (int i=0; i<n; i++) {
        AStatus st = a_next(t->arr[i], a_nil(), a_nil(), &c[3*i], &c[3*i+1], &c[3*i+2]);
        if (st != A_OK) {
            return st;
        }
        if (c[3*i+1].type == A_NIL) {
            a_clr(k);
            a_clr(v);
            return A_OK;
        }
    }
    // the keys, in the table of the walk: the key of this step
    if (c[3*n].type == A_NIL) {
        c[3*n] = ckey(a_nil());
    }
    AVal ks = c[3*n];
    for (int i=0; i<n; i++) {
        AStatus st = ckey_set(ks, i, c[3*i+1]);
        if (st != A_OK) {
            return st;
        }
    }
    a_cpy(k, ks);
    for (int i=0; i<n; i++) {
        AVal e = a_elem(c[3*i+1], c[3*i+2]);
        if (i == 0) {
            a_cpy(v, e);
        } else {
            a_pushc(e);
        }
    }
    *nx = n - 1;
    return A_OK;
}

// One step of `iter.split`, `iter.join` or `iter.repeat` (lvector.c),
// apart, so that the step of the other views keeps its code.
static __attribute__((noinline))
AStatus seq_step (int kind, ATab* t, AVal* pos, AVal* k, AVal* v) {
    AVal a0 = (t->an > 0) ? t->arr[0] : a_nil();
    AVal a1 = (t->an > 1) ? t->arr[1] : a_nil();
    AVal a2 = (t->an > 2) ? t->arr[2] : a_nil();
    switch (kind) {
        case VIEW_SPLIT: return atm_iter_split_next(a0, a1, pos, k, v);
        case VIEW_JOIN:  return atm_iter_join_next(a0, a1, pos, k, v);
        default:         return atm_iter_repeat_next(a0, a1, a2, pos, k, v);
    }
}

// One step of a view: the next member of its collection that it gives,
// and the values after the second, which stay on the stack, `*nx` of
// them (atmos-iter#53d). The element is the first value over a number or
// a function, the second over the others. The function of a map or a
// filter gets `f(v, k, ...)`.
AStatus atm_view_next_x (AVal it, AVal* pos, AVal* k, AVal* v, int* nx) {
    *nx = 0;
    int kind = view_kind(it);
    ATab* t  = A_TAB_OF(it);
    if (kind == VIEW_ZIP) {
        return zip_step(it, pos, k, v, nx);
    }
    if (kind >= VIEW_SPLIT) {
        return seq_step(kind, t, pos, k, v);
    }
    // the collection and the function are at 0 and 1, in the array part
    AVal src = (t->an > 0) ? t->arr[0] : a_nil();
    if (kind==VIEW_KEYS || kind==VIEW_FIELDS) {
        while (1) {
            AStatus st = a_next(src, a_nil(), a_nil(), pos, k, v);
            if (st!=A_OK || k->type==A_NIL) {
                return st;
            }
            if (kind!=VIEW_FIELDS || (k->type!=A_INT && k->type!=A_NUM)) {
                break;
            }
        }
        if (kind == VIEW_KEYS) {
            // the key is the member: as the key and as the value
            // (atmos#130b)
            a_cpy(v, *k);
        }
        return A_OK;
    }
    AVal f    = (t->an > 1) ? t->arr[1] : a_nil();
    // the limit and the step of a range are at 2 and 3, in the array
    // part, read with no search (atmos-lang#95)
    AVal lim  = (t->an > 2) ? t->arr[2] : a_nil();
    AVal step = (t->an > 3) ? t->arr[3] : a_nil();
    while (1) {
        int sx = 0;
        AStatus st = a_next_x(src, lim, step, pos, k, v, &sx);
        if (st!=A_OK || k->type==A_NIL) {
            a_settop(a_top - sx);
            return st;
        }
        AVal ev = a_elem(*k, *v);
        AVal* e = &ev;
        AVal* o = k;
        int ex = a_top - sx;
        int base = a_top;
        a_pushc(*e);
        a_pushc(*o);
        for (int i=0; i<sx; i++) {
            a_pushc(a_stk[ex+i]);
        }
        st = a_call(f, base);
        if (st != A_OK) {
            a_settop(ex);
            return st;
        }
        AVal r = (a_top > base) ? a_stk[base] : a_nil();
        if (kind == VIEW_MAP) {
            if (r.type == A_NIL) {
                a_settop(ex);
                // a nil would end the walk early (atmos-iter#22b)
                return a_error("invalid result to 'map' : unexpected nil");
            }
            // a map keeps the key of its collection and gives its one
            // result after it, also over a collection whose element is
            // the key, a number or a function (atmos-iter#56a, #53d)
            a_cpy(v, r);
            a_settop(ex);
            return A_OK;
        }
        int yes = a_truthy(r);
        a_settop(base);
        if (yes) {
            // a filter passes all the values on
            *nx = sx;
            return A_OK;
        }
        a_settop(ex);
    }
}

AStatus atm_view_next (AVal it, AVal* pos, AVal* k, AVal* v) {
    int nx = 0;
    AStatus st = atm_view_next_x(it, pos, k, v, &nx);
    a_settop(a_top - nx);
    return st;
}

// A new view of kind `kind` over `xs` (and `f`, `lim`, `step`).
static AStatus view_push (int kind, AVal xs, AVal f, AVal lim, AVal step) {
    AVal t = a_tab();
    a_tag(t, VIEW_TAGS[kind]);
    AStatus st = A_OK;
    a_born(t, xs);
    st = a_setindex(t, a_int(0), xs);
    if (st==A_OK && f.type!=A_NIL) {
        a_born(t, f);
        st = a_setindex(t, a_int(1), f);
    }
    if (st==A_OK && lim.type!=A_NIL) {
        st = a_setindex(t, a_int(2), lim);
    }
    if (st==A_OK && step.type!=A_NIL) {
        st = a_setindex(t, a_int(3), step);
    }
    if (st != A_OK) {
        a_dec(t);
        return st;
    }
    a_push(t);
    return A_OK;
}

static AStatus view_new (const char* name, int kind, int argc, AVal* argv) {
    Cur c;
    int next;
    if (cur_init(name, argc, argv, 1, &c, &next) != A_OK) {
        return A_ERROR;
    }
    AVal f = arg(argc, argv, next);
    if (arg_fn(name, f) != A_OK) {
        return A_ERROR;
    }
    return view_push(kind, c.xs, f, c.lim, c.step);
}

static AStatus std_filter (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return view_new("filter", VIEW_FILTER, argc, argv);
}

static AStatus std_map (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return view_new("map", VIEW_MAP, argc, argv);
}

// The clauses of `next` for the views (atmos-iter#55a): `next(vs, k)`
// with the rules of the protocol (atmos-iter#48d, #57): the key of the
// collection goes through the view, and only the values after it
// change. A loop and `iter` walk the views natively, with the same
// result.

// The step of the collection `src` (a range with `lim` and `step`) after
// the key `k`, by `next`: its values are pushed, from `a_top`; none, or
// a first nil, at the end.
static AStatus src_next (AVal src, AVal lim, AVal step, AVal k) {
    if (a_isnum(src) && lim.type!=A_NIL) {
        // a range: the key is the element; its position from the start
        // gives the next one, as a loop computes it
        int64_t p = 0;
        if (k.type != A_NIL) {
            if (!a_isnum(k)) {
                return a_error("invalid argument to 'next' : unknown key");
            }
            AFloat d = a_float(k) - a_float(src);
            AFloat s = (step.type == A_NIL) ? 1.0 : a_float(step);
            p = (int64_t) llround(d / s) + 1;
        }
        AVal pos = a_int(p);
        AVal k2 = a_nil(), v2 = a_nil();
        AStatus st = a_next(src, lim, step, &pos, &k2, &v2);
        if (st == A_OK) {
            // the member as the key and as the value (atmos#130b)
            a_push(k2);
            if (k2.type != A_NIL) {
                a_push(v2);
            } else {
                a_clr(&v2);
            }
        } else {
            a_clr(&v2);
        }
        return st;
    }
    int base = a_top;
    a_pushc(src);
    a_pushc(k);
    return a_call(atm_g_next, base);
}

// the parts of a view
#define VIEW_SRC(t)  (((t)->an > 0) ? (t)->arr[0] : a_nil())
#define VIEW_F(t)    (((t)->an > 1) ? (t)->arr[1] : a_nil())
#define VIEW_LIM(t)  (((t)->an > 2) ? (t)->arr[2] : a_nil())
#define VIEW_STEP(t) (((t)->an > 3) ? (t)->arr[3] : a_nil())

// next(vs, k) over a map, a filter, keys or fields
static AStatus view_clause (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal vs = arg(argc, argv, 0);
    AVal k  = arg(argc, argv, 1);
    int kind = view_kind(vs);
    if (kind < 0) {
        return a_error("invalid argument to 'next' : expected a view of 'iter'");
    }
    ATab* t  = A_TAB_OF(vs);
    AVal src = VIEW_SRC(t);
    AVal f   = VIEW_F(t);
    AVal lim  = (kind==VIEW_MAP || kind==VIEW_FILTER) ? VIEW_LIM(t)  : a_nil();
    AVal step = (kind==VIEW_MAP || kind==VIEW_FILTER) ? VIEW_STEP(t) : a_nil();
    AVal key = a_nil();
    a_cpy(&key, k);
    while (1) {
        int base = a_top;
        AStatus st = src_next(src, lim, step, key);
        if (st != A_OK) {
            a_clr(&key);
            return st;
        }
        int n = a_top - base;
        if (n==0 || a_stk[base].type==A_NIL) {
            a_settop(base);
            a_clr(&key);
            a_push(a_nil());
            return A_OK;
        }
        // the values of the collection stay at `base`; the results go
        // after them, and are moved down at the end
        if (kind==VIEW_KEYS || kind==VIEW_FIELDS) {
            AVal k2 = a_stk[base];
            if (kind==VIEW_FIELDS && (k2.type==A_INT || k2.type==A_NUM)) {
                a_cpy(&key, k2);
                a_settop(base);
                continue;
            }
            // the key and its value, as the native walk gives them; keys
            // give the key twice (atmos#130b)
            a_settop(base + ((n > 2) ? 2 : n));
            if (kind == VIEW_KEYS) {
                a_settop(base + 1);
                a_pushc(a_stk[base]);
            }
            a_clr(&key);
            return A_OK;
        }
        AVal e = a_elem(a_stk[base], (n > 1) ? a_stk[base+1] : a_nil());
        AVal o = a_stk[base];
        int fb = a_top;
        a_pushc(e);
        a_pushc(o);
        for (int i=2; i<n; i++) {
            a_pushc(a_stk[base+i]);
        }
        st = a_call(f, fb);
        if (st != A_OK) {
            a_settop(base);
            a_clr(&key);
            return st;
        }
        AVal r = (a_top > fb) ? a_stk[fb] : a_nil();
        if (kind == VIEW_MAP) {
            if (r.type == A_NIL) {
                a_settop(base);
                a_clr(&key);
                return a_error("invalid result to 'map' : unexpected nil");
            }
            // the key, then the result (atmos-iter#56a)
            AVal kk = a_stk[base];
            a_inc(kk);
            a_inc(r);
            a_settop(base);
            a_push(kk);
            a_push(r);
            a_clr(&key);
            return A_OK;
        }
        int yes = a_truthy(r);
        a_settop(fb);
        if (yes) {
            // a filter passes all the values on
            a_clr(&key);
            return A_OK;
        }
        a_cpy(&key, a_stk[base]);
        a_settop(base);
    }
}

// next(vs, k) over a zip: `k` is the table of the keys of its
// collections, or nil at the start (atmos-iter#51a)
static AStatus zip_clause (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal vs = arg(argc, argv, 0);
    AVal k  = arg(argc, argv, 1);
    ATab* t = A_TAB_OF(vs);
    int n = (int) t->an;
    if (k.type!=A_NIL && k.type!=A_TAB) {
        return a_error("invalid argument to 'next' : unknown key");
    }
    AVal ks = ckey(k);
    int base = a_top;
    for (int i=0; i<n; i++) {
        AVal src = t->arr[i];
        AVal ki = (k.type == A_TAB) ? a_tab_get(A_TAB_OF(k), a_int(i)) : a_nil();
        int b = a_top;
        AStatus st = src_next(src, a_nil(), a_nil(), ki);
        if (st != A_OK) {
            a_settop(base);
            a_dec(ks);
            return st;
        }
        int m = a_top - b;
        if (m==0 || a_stk[b].type==A_NIL) {
            a_settop(base);
            a_dec(ks);
            a_push(a_nil());
            return A_OK;
        }
        st = ckey_set(ks, i, a_stk[b]);
        if (st != A_OK) {
            a_settop(base);
            a_dec(ks);
            return st;
        }
        // keep the element of this collection only
        AVal e = a_elem(a_stk[b], (m > 1) ? a_stk[b+1] : a_nil());
        a_inc(e);
        a_settop(b);
        a_push(e);
    }
    // the elements are at `base`: the key goes before them
    a_push(a_nil());
    for (int i=a_top-1; i>base; i--) {
        a_stk[i] = a_stk[i-1];
    }
    a_stk[base] = ks;
    return A_OK;
}

// The combinators of atmos-iter#63a, #65, #68a: `take`, `drop`, `chain`,
// `reverse`, `index`, `flatten`, `cycle`. Each is a tagged table, a view
// walked by a pure clause of `next`, by a loop as by an explicit `next`.
// A composite key (`[i, k]`, `[j, k]`...) is a table tagged `:iter.key`,
// made once per walk and updated in place at each step (atmos-iter#67d):
// the key of a step is valid until the next step.
enum { CV_TAKE, CV_DROP, CV_CHAIN, CV_REVERSE, CV_INDEX, CV_FLATTEN, CV_CYCLE, CV_N };
static AVal     CV_TAGS[CV_N];
static uint32_t CV_IDS[CV_N];
static AVal     KEY_TAG;
static uint32_t KEY_ID;

int atm_is_ckey (AVal k) {
    return k.type==A_TAB && A_TAB_OF(k)->hdr.tag==KEY_ID;
}

// the composite key of the step: `k` itself when it is one, else new
static AVal ckey (AVal k) {
    if (atm_is_ckey(k)) {
        a_inc(k);
        return k;
    }
    AVal t = a_tab();
    a_tag(t, KEY_TAG);
    return t;
}

static AVal ckey_get (AVal k, int i) {
    return atm_is_ckey(k) ? a_tab_get(A_TAB_OF(k), a_int(i)) : a_nil();
}

static AStatus ckey_set (AVal t, int i, AVal v) {
    if (v.type < A_TAB) {
        a_tab_set(A_TAB_OF(t), a_int(i), v);
        return A_OK;
    }
    return a_setindex(t, a_int(i), v);
}

// the step of `src` after `k` is at `base`, `*n` values; 0 at the end
static AStatus cv_src (AVal src, AVal k, int base, int* n) {
    AStatus st = src_next(src, a_nil(), a_nil(), k);
    if (st != A_OK) {
        return st;
    }
    *n = a_top - base;
    if (*n==0 || a_stk[base].type==A_NIL) {
        a_settop(base);
        *n = 0;
    }
    return A_OK;
}

// f(e, k, ...) over the step at `base` (`n` values): its result is truthy
static AStatus cv_test (AVal f, int base, int n, int* yes) {
    int fb = a_top;
    a_pushc(a_elem(a_stk[base], (n > 1) ? a_stk[base+1] : a_nil()));
    a_pushc(a_stk[base]);
    for (int i=2; i<n; i++) {
        a_pushc(a_stk[base+i]);
    }
    AStatus st = a_call(f, fb);
    if (st == A_OK) {
        *yes = a_truthy((a_top > fb) ? a_stk[fb] : a_nil());
    }
    a_settop(fb);
    return st;
}

// replaces the key of the step at `base` by the composite key `ck`
static void cv_rekey (int base, AVal ck) {
    a_dec(a_stk[base]);
    a_stk[base] = ck;
}

static AStatus cv_end (void) {
    a_push(a_nil());
    return A_OK;
}

static AStatus cv_clause (AFunc* self, int argc, AVal* argv) {
    int kind = (int) self->caps[0].u.i;
    AVal vs  = arg(argc, argv, 0);
    AVal k   = arg(argc, argv, 1);
    ATab* t  = A_TAB_OF(vs);
    AVal a0  = (t->an > 0) ? t->arr[0] : a_nil();
    AVal a1  = (t->an > 1) ? t->arr[1] : a_nil();
    int base = a_top;
    int n    = 0;
    AStatus st;
    switch (kind) {
        case CV_TAKE: {
            if (a1.type == A_FUNC) {
                // while f: the key of the collection goes through
                if ((st = cv_src(a0, k, base, &n)) != A_OK || n == 0) {
                    return (st != A_OK) ? st : cv_end();
                }
                int yes = 0;
                if ((st = cv_test(a1, base, n, &yes)) != A_OK) {
                    a_settop(base);
                    return st;
                }
                if (!yes) {
                    a_settop(base);
                    return cv_end();
                }
                return A_OK;
            }
            // the first n: the key [i, k]
            int64_t i = atm_is_ckey(k) ? ckey_get(k, 0).u.i + 1 : 0;
            int64_t m;
            if (!a_isnum(a1) || !a_toint(a1, &m)) {
                return a_error("invalid argument to 'take' : expected number or function");
            }
            if (i >= m) {
                return cv_end();
            }
            if ((st = cv_src(a0, ckey_get(k, 1), base, &n)) != A_OK || n == 0) {
                return (st != A_OK) ? st : cv_end();
            }
            AVal ck = ckey(k);
            ckey_set(ck, 0, a_int(i));
            ckey_set(ck, 1, a_stk[base]);
            cv_rekey(base, ck);
            return A_OK;
        }
        case CV_DROP: {
            // the key of the collection goes through; the first call
            // skips the first n, or those for which f holds
            if (k.type != A_NIL) {
                if ((st = cv_src(a0, k, base, &n)) != A_OK || n == 0) {
                    return (st != A_OK) ? st : cv_end();
                }
                return A_OK;
            }
            int64_t m = 0;
            if (a1.type!=A_FUNC && (!a_isnum(a1) || !a_toint(a1, &m))) {
                return a_error("invalid argument to 'drop' : expected number or function");
            }
            AVal key = a_nil();
            for (int64_t i=0; ; i++) {
                if ((st = cv_src(a0, key, base, &n)) != A_OK || n == 0) {
                    a_clr(&key);
                    return (st != A_OK) ? st : cv_end();
                }
                int skip;
                if (a1.type == A_FUNC) {
                    if ((st = cv_test(a1, base, n, &skip)) != A_OK) {
                        a_settop(base);
                        a_clr(&key);
                        return st;
                    }
                } else {
                    skip = (i < m);
                }
                if (!skip) {
                    a_clr(&key);
                    return A_OK;
                }
                a_cpy(&key, a_stk[base]);
                a_settop(base);
            }
        }
        case CV_CHAIN: {
            // one collection after the other: the key [j, k]
            int64_t j = atm_is_ckey(k) ? ckey_get(k, 0).u.i : 0;
            AVal key = ckey_get(k, 1);
            a_inc(key);
            while (j < (int64_t) t->an) {
                if ((st = cv_src(t->arr[j], key, base, &n)) != A_OK) {
                    a_dec(key);
                    return st;
                }
                if (n > 0) {
                    a_dec(key);
                    AVal ck = ckey(k);
                    ckey_set(ck, 0, a_int(j));
                    ckey_set(ck, 1, a_stk[base]);
                    cv_rekey(base, ck);
                    return A_OK;
                }
                j++;
                a_dec(key);
                key = a_nil();
            }
            a_dec(key);
            return cv_end();
        }
        case CV_REVERSE: {
            // a vector from its end: the index, decreasing
            if (a0.type != A_TAB) {
                return a_error("invalid argument to 'reverse' : expected table : got %s",
                    a_typename(a0));
            }
            ATab* v = A_TAB_OF(a0);
            int64_t i;
            if (k.type == A_NIL) {
                i = (int64_t) v->an - 1;
            } else if (k.type == A_INT) {
                i = k.u.i - 1;
            } else {
                return a_error("invalid argument to 'next' : unknown key");
            }
            while (i>=0 && (i>=(int64_t)v->an || v->arr[i].type==A_NIL)) {
                i--;
            }
            if (i < 0) {
                return cv_end();
            }
            a_push(a_int(i));
            a_pushc(v->arr[i]);
            return A_OK;
        }
        case CV_INDEX: {
            // the position in the walk: the key [i, k], then i and the
            // values of the collection
            int64_t i = atm_is_ckey(k) ? ckey_get(k, 0).u.i + 1 : 0;
            if ((st = cv_src(a0, ckey_get(k, 1), base, &n)) != A_OK || n == 0) {
                return (st != A_OK) ? st : cv_end();
            }
            AVal ck = ckey(k);
            ckey_set(ck, 0, a_int(i));
            ckey_set(ck, 1, a_stk[base]);
            cv_rekey(base, ck);
            // i goes right after the key
            a_push(a_nil());
            for (int x=a_top-1; x>base+1; x--) {
                a_stk[x] = a_stk[x-1];
            }
            a_stk[base+1] = a_int(i);
            return A_OK;
        }
        case CV_FLATTEN: {
            // the members of each member (or of f(v, k)): the key [ko, ki],
            // with the inner collection kept at 2
            AVal ko = ckey_get(k, 0);
            AVal ki = ckey_get(k, 1);
            AVal in = ckey_get(k, 2);
            a_inc(ko);
            a_inc(ki);
            a_inc(in);
            int fresh = (k.type == A_NIL);
            while (1) {
                if (fresh) {
                    // the next outer member, and its collection
                    if ((st = cv_src(a0, ko, base, &n)) != A_OK || n == 0) {
                        a_dec(ko); a_dec(ki); a_dec(in);
                        return (st != A_OK) ? st : cv_end();
                    }
                    a_dec(ko);
                    ko = a_stk[base];
                    a_inc(ko);
                    AVal e = a_elem(a_stk[base], (n > 1) ? a_stk[base+1] : a_nil());
                    a_dec(in);
                    if (a1.type == A_FUNC) {
                        int fb = a_top;
                        a_pushc(e);
                        a_pushc(a_stk[base]);
                        if ((st = a_call(a1, fb)) != A_OK) {
                            a_settop(base);
                            a_dec(ko); a_dec(ki);
                            return st;
                        }
                        in = (a_top > fb) ? a_stk[fb] : a_nil();
                        a_inc(in);
                    } else {
                        in = e;
                        a_inc(in);
                    }
                    a_settop(base);
                    a_dec(ki);
                    ki = a_nil();
                    fresh = 0;
                }
                if ((st = cv_src(in, ki, base, &n)) != A_OK) {
                    a_dec(ko); a_dec(ki); a_dec(in);
                    return st;
                }
                if (n > 0) {
                    AVal ck = ckey(k);
                    ckey_set(ck, 0, ko);
                    ckey_set(ck, 1, a_stk[base]);
                    ckey_set(ck, 2, in);
                    a_dec(ko); a_dec(ki); a_dec(in);
                    cv_rekey(base, ck);
                    return A_OK;
                }
                fresh = 1;
            }
        }
        case CV_CYCLE: {
            // the collection again and again: the key [lap, k]
            int64_t lap = atm_is_ckey(k) ? ckey_get(k, 0).u.i : 0;
            if ((st = cv_src(a0, ckey_get(k, 1), base, &n)) != A_OK) {
                return st;
            }
            if (n == 0) {
                if (k.type == A_NIL) {
                    return cv_end();        // empty: never
                }
                lap++;
                if ((st = cv_src(a0, a_nil(), base, &n)) != A_OK || n == 0) {
                    return (st != A_OK) ? st : cv_end();
                }
            }
            AVal ck = ckey(k);
            ckey_set(ck, 0, a_int(lap));
            ckey_set(ck, 1, a_stk[base]);
            cv_rekey(base, ck);
            return A_OK;
        }
    }
    return cv_end();
}

// A new combinator view: its tag and its arguments, in order
static AStatus cv_new (const char* name, int kind, int argc, AVal* argv, int min, int max) {
    if (argc < min) {
        return a_error("invalid argument to '%s' : expected iterable : got nil", name);
    }
    AVal t = a_tab();
    a_tag(t, CV_TAGS[kind]);
    int m = (argc < max) ? argc : max;
    for (int i=0; i<m; i++) {
        if (argv[i].type >= A_TAB) {
            a_born(t, argv[i]);
        }
        AStatus st = a_setindex(t, a_int(i), argv[i]);
        if (st != A_OK) {
            a_dec(t);
            return st;
        }
    }
    a_push(t);
    return A_OK;
}

static AStatus std_take (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("take", CV_TAKE, argc, argv, 2, 2);
}
static AStatus std_drop (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("drop", CV_DROP, argc, argv, 2, 2);
}
static AStatus std_chain (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("chain", CV_CHAIN, argc, argv, 1, 255);
}
static AStatus std_reverse (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("reverse", CV_REVERSE, argc, argv, 1, 1);
}
static AStatus std_index (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("index", CV_INDEX, argc, argv, 1, 1);
}
static AStatus std_flatten (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("flatten", CV_FLATTEN, argc, argv, 1, 2);
}
static AStatus std_cycle (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return cv_new("cycle", CV_CYCLE, argc, argv, 1, 1);
}

// to.vector(xs [, dst]), to.table(xs [, dst]) (atmos-iter#39a, #50a,
// #40c): the members of `xs`, in the order of the walk, at `0`, `1`,
// `2`... (`to.vector`), or at exactly their keys (`to.table`). With no
// `dst`, into a new table. With `dst`, into `dst`, written as the walk
// goes, with no snapshot, as a loop that assigns: a chain over `dst`
// itself that writes ahead of what it reads is undefined (atmos-iter#44a).
// At the end `dst` keeps only what was written: `to.vector` clears the
// indexes after the count, and keeps the other keys; `to.table` clears
// the keys it did not write.
static AStatus to_walk (const char* name, int vec, int argc, AVal* argv) {
    Cur c;
    int next;
    if (cur_init(name, argc, argv, 0, &c, &next) != A_OK) {
        return A_ERROR;
    }
    AVal dst = arg(argc, argv, next);
    if (dst.type!=A_NIL && dst.type!=A_TAB) {
        return a_error("invalid argument to '%s' : expected table : got %s",
            name, a_typename(dst));
    }
    AVal t    = (dst.type == A_NIL) ? a_tab() : (a_inc(dst), dst);
    AVal seen = (!vec && dst.type!=A_NIL) ? a_tab() : a_nil();
    int64_t n = 0;
    AStatus st;
    AVal pos=a_nil(), k=a_nil(), v=a_nil();
    while (1) {
        st = a_next(c.xs, c.lim, c.step, &pos, &k, &v);
        if (st!=A_OK || k.type==A_NIL) {
            break;
        }
        if (vec) {
            st = a_setindex(t, a_int(n++), a_elem(k, v));
        } else {
            if (atm_is_ckey(k)) {
                // a composite key lives one step (atmos-iter#67d)
                st = a_error("invalid argument to 'to.table' : unexpected composite key");
                break;
            }
            st = a_setindex(t, k, v);
            if (st==A_OK && seen.type!=A_NIL) {
                st = a_setindex(seen, k, a_bool(1));
            }
        }
        if (st != A_OK) {
            break;
        }
    }
    a_clr(&k);
    a_clr(&v);
    a_clr(&pos);
    if (st==A_OK && dst.type!=A_NIL) {
        ATab* d = A_TAB_OF(t);
        if (vec) {
            // the indexes after the count, from the last
            while (st==A_OK && (int64_t)d->an > n) {
                st = a_setindex(t, a_int(d->an - 1), a_nil());
            }
        } else {
            // the keys not written (clearing while walking is allowed)
            uint32_t p = 0;
            AVal k2, v2;
            while (st==A_OK && a_tab_next(d, &p, &k2, &v2)) {
                if (a_tab_get(A_TAB_OF(seen), k2).type == A_NIL) {
                    a_inc(k2);
                    st = a_setindex(t, k2, a_nil());
                    a_dec(k2);
                }
            }
        }
    }
    a_clr(&seen);
    if (st != A_OK) {
        a_dec(t);
        return st;
    }
    a_push(t);
    return A_OK;
}

static AStatus std_vector_of (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return to_walk("to.vector", 1, argc, argv);
}

static AStatus std_to_table (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return to_walk("to.table", 0, argc, argv);
}

// to.bytes(xs) (atmos-libs#23a): new bytes with the members of `xs`, in
// the order of the walk, each an integer 0..255; the inverse of
// `to.vector` of bytes.
static AStatus std_to_bytes (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Cur c;
    int next;
    if (cur_init("to.bytes", argc, argv, 0, &c, &next) != A_OK) {
        return A_ERROR;
    }
    AVal ret = a_bytes("", 0);
    AStatus st;
    AVal pos=a_nil(), k=a_nil(), v=a_nil();
    while (1) {
        st = a_next(c.xs, c.lim, c.step, &pos, &k, &v);
        if (st!=A_OK || k.type==A_NIL) {
            break;
        }
        AVal x = a_elem(k, v);
        int64_t b;
        if (!a_isnum(x) || !a_toint(x,&b) || b<0 || b>255) {
            st = a_error("invalid argument to 'to.bytes' : expected byte : got %s",
                a_typename(x));
            break;
        }
        char ch = (char) b;
        a_str_add(A_STR_OF(ret), &ch, 1);
    }
    a_clr(&k);
    a_clr(&v);
    a_clr(&pos);
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

// to.tag(v): the tag whose name is the string `v`; a tag is itself; nil
// for any other value.
// The escapes of a quoted name (`\n`, `\t`, `\r`, `\\`, `\"`, `\'`,
// `\xHH`, `\ddd`), decoded into `out`; 0 if one is invalid.
static int tag_unquote (const char* s, size_t n, char* out, size_t* m) {
    size_t k = 0;
    for (size_t i=0; i<n; i++) {
        char c = s[i];
        if (c != '\\') {
            if (c == '"') {
                return 0;
            }
            out[k++] = c;
            continue;
        }
        if (++i == n) {
            return 0;
        }
        c = s[i];
        switch (c) {
            case 'n':  out[k++] = '\n'; break;
            case 't':  out[k++] = '\t'; break;
            case 'r':  out[k++] = '\r'; break;
            case '\\': out[k++] = '\\'; break;
            case '"':  out[k++] = '"';  break;
            case '\'': out[k++] = '\''; break;
            case 'x': {
                int v = 0;
                for (int j=0; j<2; j++) {
                    if (++i >= n || !isxdigit((unsigned char)s[i])) {
                        return 0;
                    }
                    int d = (unsigned char) s[i];
                    v = v*16 + (isdigit(d) ? d-'0' : (tolower(d)-'a'+10));
                }
                out[k++] = (char) v;
                break;
            }
            default:
                if (isdigit((unsigned char)c)) {
                    int v = c - '0';
                    for (int j=0; j<2 && i+1<n && isdigit((unsigned char)s[i+1]); j++) {
                        v = v*10 + (s[++i] - '0');
                    }
                    if (v > 255) {
                        return 0;
                    }
                    out[k++] = (char) v;
                } else {
                    return 0;
                }
                break;
        }
    }
    *m = k;
    return 1;
}

// to.tag(s): the tag written in the string `s`, with its colon, as
// `to.string` writes it: `":x"`, `":a.b"`, `":\"a b\""`.
// to.tag(s, true): the tag whose name is `s`, with no colon.
// Any other argument is an error (atmos#82c).
static AStatus std_to_tag (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    if (v.type!=A_STR && !(v.type==A_SLICE && A_SLICE_BYTES(v))) {
        return a_error("invalid argument to 'to.tag' : expected bytes : got %s",
            (v.type == A_SLICE) ? a_typename_sub(v) : a_typename(v));
    }
    // bytes, or a slice of bytes in place (atmos-slices#118b)
    const char* s;
    int64_t len;
    if (arg_text(argc, argv, 0, "to.tag", &s, &len) != A_OK) {
        return A_ERROR;
    }
    if (a_truthy(arg(argc, argv, 1))) {
        if (len>0 && s[0]==':') {
            return a_error("invalid argument to 'to.tag' : unexpected ':' in a name");
        }
        a_push(a_tagn(s, len));
        return A_OK;
    }
    if (len==0 || s[0]!=':') {
        return a_error("invalid argument to 'to.tag' : expected ':'");
    }
    const char* name = s + 1;
    size_t n = len - 1;
    if (n>=2 && name[0]=='"' && name[n-1]=='"') {
        char* buf = malloc(n);
        size_t m;
        int ok = tag_unquote(name+1, n-2, buf, &m);
        if (ok) {
            a_push(a_tagn(buf, m));
        }
        free(buf);
        if (!ok) {
            return a_error("invalid argument to 'to.tag' : invalid quoted name");
        }
        return A_OK;
    }
    if (!a_tag_isname(name, n)) {
        return a_error("invalid argument to 'to.tag' : expected a name or a quoted name after ':'");
    }
    a_push(a_tagn(name, n));
    return A_OK;
}

// iter.fold(xs, acc, f): `acc` folded with `acc = f(acc, v, k)` over
// each member.
static AStatus std_fold (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Cur c;
    int next;
    if (cur_init("fold", argc, argv, 2, &c, &next) != A_OK) {
        return A_ERROR;
    }
    AVal acc = a_nil();
    a_cpy(&acc, arg(argc, argv, next));
    AVal f = arg(argc, argv, next+1);
    if (arg_fn("fold", f) != A_OK) {
        a_clr(&acc);
        return A_ERROR;
    }
    AStatus st;
    AVal pos=a_nil(), k=a_nil(), v=a_nil();
    while (1) {
        int nx = 0;
        st = a_next_x(c.xs, c.lim, c.step, &pos, &k, &v, &nx);
        if (st!=A_OK || k.type==A_NIL) {
            a_settop(a_top - nx);
            break;
        }
        int ex = a_top - nx;
        int base = a_top;
        a_pushc(acc);
        a_pushc(a_elem(k, v));
        a_pushc(k);
        for (int i=0; i<nx; i++) {
            a_pushc(a_stk[ex+i]);
        }
        st = a_call(f, base);
        if (st != A_OK) {
            a_settop(ex);
            break;
        }
        a_cpy(&acc, (a_top > base) ? a_stk[base] : a_nil());
        a_settop(ex);
    }
    a_clr(&k);
    a_clr(&v);
    a_clr(&pos);
    if (st != A_OK) {
        a_clr(&acc);
        return st;
    }
    a_push(acc);
    return A_OK;
}

// iter.sum(xs): the sum of the members, `0` if there is none.
static int sum_each (AVal v, AVal k, AVal r, void* ud, AStatus* st) {
    (void) k;
    (void) r;
    AVal* acc = ud;
    if (!a_isnum(v)) {
        *st = a_error("invalid argument to 'sum' : expected number : got %s",
            a_typename(v));
        return 1;
    }
    *st = a_add(acc, *acc, v);
    return 0;
}

static AStatus std_sum (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal acc = a_int(0);
    if (walk("sum", argc, argv, 0, 1, sum_each, &acc) != A_OK) {
        return A_ERROR;
    }
    a_push(acc);
    return A_OK;
}

// iter.min(xs [, f]), iter.max(xs [, f]): the least or the greatest
// member `v` of `xs`, compared by `v` or by `f(v, k)` with `<`, and its
// `k`; the first of those that tie. Gives nil if there is none.
typedef struct {
    int  max;
    int  hasf;
    int  some;
    AVal v, k, by;
} Best;

static int best_each (AVal v, AVal k, AVal r, void* ud, AStatus* st) {
    Best* b = ud;
    AVal by = b->hasf ? r : v;
    int better = !b->some;
    if (!better) {
        AVal lt = a_nil();
        *st = b->max ? a_lt(&lt, b->by, by) : a_lt(&lt, by, b->by);
        if (*st != A_OK) {
            return 1;
        }
        better = a_truthy(lt);
    }
    if (better) {
        b->some = 1;
        a_cpy(&b->v,  v);
        a_cpy(&b->k,  k);
        a_cpy(&b->by, by);
    }
    return 0;
}

static AStatus best (const char* name, int max, int argc, AVal* argv) {
    Best b = { max, 0, 0, a_nil(), a_nil(), a_nil() };
    // the function, if any, follows the collection or its range
    int i = (argc>=2 && a_isnum(arg(argc,argv,0)) && a_isnum(arg(argc,argv,1))) ? 2 : 1;
    b.hasf = (arg(argc, argv, i).type != A_NIL);
    AStatus st = walk(name, argc, argv, 0, 1, best_each, &b);
    if (st==A_OK && b.some) {
        a_pushc(b.v);
        a_pushc(b.k);
    } else if (st == A_OK) {
        a_push(a_nil());
    }
    a_clr(&b.v);
    a_clr(&b.k);
    a_clr(&b.by);
    return st;
}

static AStatus std_min (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return best("min", 0, argc, argv);
}

static AStatus std_max (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return best("max", 1, argc, argv);
}

// iter.zip(xs, ys, ...): a view of the members of its collections side
// by side, until the shorter ends (`:iter.zip [xs, ys, ...]`,
// atmos-iter#51a, #53d): `loop _, x, y in iter.zip(xs, ys) {...}`.
static AStatus std_zip (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (argc < 1) {
        return a_error("invalid argument to 'zip' : expected table, tasks, string, number or function : got nil");
    }
    AVal t = a_tab();
    a_tag(t, VIEW_TAGS[VIEW_ZIP]);
    for (int i=0; i<argc; i++) {
        AVal xs = argv[i];
        if (xs.type!=A_TAB && xs.type!=A_SLICE && xs.type!=A_TASKS && xs.type!=A_STR && xs.type!=A_FUNC && !a_isnum(xs)) {
            a_dec(t);
            return a_error("invalid argument to 'zip' : expected table, tasks, string, number or function : got %s",
                a_typename(xs));
        }
        a_born(t, xs);
        AStatus st = a_setindex(t, a_int(i), xs);
        if (st != A_OK) {
            a_dec(t);
            return st;
        }
    }
    a_push(t);
    return A_OK;
}

// iter.keys(xs), iter.fields(t): views of the keys, and the fields whose keys are not numbers, of a table, a
// pool or a string, in the order of the walk (atmos-iter#37a).
static AStatus src_new (const char* name, int kind, int argc, AVal* argv) {
    AVal xs = arg(argc, argv, 0);
    if (xs.type!=A_TAB && xs.type!=A_SLICE && xs.type!=A_TASKS && xs.type!=A_STR) {
        return a_error("invalid argument to '%s' : expected table, tasks or string : got %s",
            name, a_typename(xs));
    }
    return view_push(kind, xs, a_nil(), a_nil(), a_nil());
}

static AStatus std_keys (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_new("keys", VIEW_KEYS, argc, argv);
}

static AStatus std_fields (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_new("fields", VIEW_FIELDS, argc, argv);
}

// iter.split(v, sep), iter.join(vs [, sep]), iter.repeat(v, n [, sep]):
// views with the pieces of `v` between the occurrences of `sep`, as
// slices of `v`; the elements of the sequences of `vs` one after the
// other, with `sep` between them; the elements of `n` copies of `v`,
// with `sep` between them (atmos-libs#29b).
static AStatus std_isplit (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc,argv,0), sep = arg(argc,argv,1);
    if (atm_iter_split_chk(v, sep) != A_OK) {
        return A_ERROR;
    }
    return view_push(VIEW_SPLIT, v, sep, a_nil(), a_nil());
}

static AStatus std_ijoin (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal vs = arg(argc,argv,0), sep = arg(argc,argv,1);
    if (atm_iter_join_chk(vs, sep) != A_OK) {
        return A_ERROR;
    }
    return view_push(VIEW_JOIN, vs, sep, a_nil(), a_nil());
}

static AStatus std_irepeat (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc,argv,0), n = arg(argc,argv,1), sep = arg(argc,argv,2);
    if (atm_iter_repeat_chk(v, n, sep) != A_OK) {
        return A_ERROR;
    }
    return view_push(VIEW_REPEAT, v, n, sep, a_nil());
}

///////////////////////////////////////////////////////////////////////////////
// MATH
///////////////////////////////////////////////////////////////////////////////

// Argument `i` as a number.
static AStatus argn (int argc, AVal* argv, int i, const char* f, double* n) {
    AVal v = arg(argc, argv, i);
    if (!a_isnum(v)) {
        return a_error("invalid argument to '%s' : expected number : got %s",
            f, a_typename(v));
    }
    *n = a_dbl(v);
    return A_OK;
}

// Argument `i` as a float, for the functions that compute with floats.
static AStatus argr (int argc, AVal* argv, int i, const char* f, AFloat* n) {
    double d;
    if (argn(argc, argv, i, f, &d) != A_OK) {
        return A_ERROR;
    }
    *n = a_float(argv[i]);
    return A_OK;
}

#define MATH1(name, expr)                                               \
    static AStatus math_##name (AFunc* self, int argc, AVal* argv) {    \
        (void) self;                                                    \
        AFloat x = 0;                                                    \
        if (argr(argc, argv, 0, #name, &x) != A_OK) {                   \
            return A_ERROR;                                             \
        }                                                               \
        a_push(a_num(expr));                                            \
        return A_OK;                                                    \
    }

MATH1(sqrt,  A_RF(sqrt)(x))
MATH1(sin,   A_RF(sin)(x))
MATH1(cos,   A_RF(cos)(x))
MATH1(tan,   A_RF(tan)(x))
MATH1(asin,  A_RF(asin)(x))
MATH1(acos,  A_RF(acos)(x))
MATH1(exp,   A_RF(exp)(x))
MATH1(log,   A_RF(log)(x))

// math.floor(x) / math.ceil(x): an integer, if it fits
static AStatus math_round (int up, int argc, AVal* argv) {
    AFloat x = 0;
    if (argr(argc, argv, 0, up ? "ceil" : "floor", &x) != A_OK) {
        return A_ERROR;
    }
    a_push((argv[0].type == A_INT) ? argv[0] : a_numi(up ? A_RF(ceil)(x) : A_RF(floor)(x)));
    return A_OK;
}

static AStatus math_floor (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return math_round(0, argc, argv);
}

static AStatus math_ceil (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return math_round(1, argc, argv);
}

// math.abs(x): keeps the subtype
static AStatus math_abs (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AFloat x = 0;
    if (argr(argc, argv, 0, "abs", &x) != A_OK) {
        return A_ERROR;
    }
    if (argv[0].type == A_INT) {
        AInt i = argv[0].u.i;
        a_push(a_int((i < 0) ? (AInt)(0 - (AUInt)i) : i));
    } else {
        a_push(a_num(A_RF(fabs)(x)));
    }
    return A_OK;
}

// math.atan(y [, x]): the angle of the point (x, y), with x=1 by
// default, as in Lua.
static AStatus math_atan (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AFloat y = 0;
    AFloat x = 1;
    if (argr(argc,argv,0,"atan",&y) != A_OK) {
        return A_ERROR;
    }
    if (argc>1 && argr(argc,argv,1,"atan",&x)!=A_OK) {
        return A_ERROR;
    }
    a_push(a_num(A_RF(atan2)(y, x)));
    return A_OK;
}

// math.pow(x, y)
// math.atan2(y, x): the angle of the point (x, y), in (-pi, pi].
static AStatus math_atan2 (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AFloat y = 0;
    AFloat x = 0;
    if (argr(argc,argv,0,"atan2",&y)!=A_OK ||
        argr(argc,argv,1,"atan2",&x)!=A_OK)
    {
        return A_ERROR;
    }
    a_push(a_num(A_RF(atan2)(y, x)));
    return A_OK;
}

static AStatus math_pow (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AFloat x = 0;
    AFloat y = 0;
    if (argr(argc,argv,0,"pow",&x)!=A_OK || argr(argc,argv,1,"pow",&y)!=A_OK) {
        return A_ERROR;
    }
    a_push(a_num(A_RF(pow)(x, y)));
    return A_OK;
}

// math.min(...) / math.max(...)
static AStatus math_minmax (int max, int argc, AVal* argv) {
    const char* f = max ? "max" : "min";
    double x = 0;
    if (argn(argc, argv, 0, f, &x) != A_OK) {
        return A_ERROR;
    }
    // the chosen argument keeps its subtype
    AVal ret = argv[0];
    for (int i=1; i<argc; i++) {
        if (argn(argc, argv, i, f, &x) != A_OK) {
            return A_ERROR;
        }
        int c = a_num_cmp(argv[i], ret);
        if (max ? c==1 : c==-1) {
            ret = argv[i];
        }
    }
    a_push(ret);
    return A_OK;
}

static AStatus math_min (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return math_minmax(0, argc, argv);
}

static AStatus math_max (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return math_minmax(1, argc, argv);
}

// The generator of `math.random` and `iter.random` (atmos-iter#62a):
// xorshift32, whose state fits an integer of any build; it is never 0.
static uint32_t rng_step (uint32_t x) {
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

// The seed is mixed first (the finalizer of murmur3, over the seed plus
// the golden ratio), so that small seeds (1, 2, 3...) do not start with
// states of few bits, whose first numbers are near 0 (sdl-snxkx finding
// 35)
static uint32_t rng_seed (double n) {
    uint32_t x = (uint32_t) (int64_t) n + 0x9E3779B9u;
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return (x == 0) ? 0x9E3779B9u : x;
}

static uint32_t RNG = 0x9E3779B9u;

// The number of the state `x`: in [0,1) with no bounds, in [0,b) with
// one, in [a,b) with two (atmos-slices#14b).
static AStatus rng_num (uint32_t x, const char* f, int argc, AVal* argv, AVal* out) {
    double r = x / 4294967296.0;
    if (argc == 0) {
        *out = a_num(r);
        return A_OK;
    }
    double a = 0;
    double b = 0;
    if (argn(argc, argv, 0, f, &b) != A_OK) {
        return A_ERROR;
    }
    if (argc > 1) {
        a = b;
        if (argn(argc, argv, 1, f, &b) != A_OK) {
            return A_ERROR;
        }
    }
    if (b <= a) {
        return a_error("invalid argument to '%s' : empty interval", f);
    }
    *out = a_numi(a + floor(r * (b - a)));
    return A_OK;
}

// math.random(): [0,1)
// math.random(n): 0..n-1
// math.random(a, b): a..b-1 (atmos-slices#14b)
// a step of the generator, whose state is kept for you
static AStatus math_random (AFunc* self, int argc, AVal* argv) {
    (void) self;
    RNG = rng_step(RNG);
    AVal x;
    if (rng_num(RNG, "random", argc, argv, &x) != A_OK) {
        return A_ERROR;
    }
    a_push(x);
    return A_OK;
}

// math.randomseed(n)
static AStatus math_randomseed (AFunc* self, int argc, AVal* argv) {
    (void) self;
    double n = 0;
    if (argn(argc, argv, 0, "randomseed", &n) != A_OK) {
        return A_ERROR;
    }
    RNG = rng_seed(n);
    return A_OK;
}

// iter.random(seed [, a, b]): the numbers of the generator from `seed`,
// a pure source with no end (atmos-iter#62a): the key of a step is the
// state of the generator, its value the number, as `math.random` gives
// it with the same bounds; the same seed gives the same numbers.
static AStatus random_clause (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal vs = arg(argc, argv, 0);
    AVal k  = arg(argc, argv, 1);
    ATab* t = A_TAB_OF(vs);
    uint32_t x;
    if (k.type == A_NIL) {
        double sd = 0;
        if (t->an < 1 || !a_isnum(t->arr[0])) {
            return a_error("invalid argument to 'random' : expected number");
        }
        sd = a_dbl(t->arr[0]);
        x = rng_seed(sd);
    } else if (k.type == A_INT) {
        x = (uint32_t) k.u.i;
    } else {
        return a_error("invalid argument to 'next' : unknown key");
    }
    x = rng_step(x);
    AVal n;
    int nb = (int) t->an - 1;
    if (rng_num(x, "random", (nb > 0) ? nb : 0, t->arr + 1, &n) != A_OK) {
        return A_ERROR;
    }
    a_push(a_int((AInt) x));
    a_push(n);
    return A_OK;
}

static AVal RAND_TAG;

static AStatus std_irandom (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (argc<1 || !a_isnum(argv[0])) {
        return a_error("invalid argument to 'random' : expected number : got %s",
            a_typename(arg(argc, argv, 0)));
    }
    AVal t = a_tab();
    a_tag(t, RAND_TAG);
    for (int i=0; i<argc && i<3; i++) {
        a_tab_set(A_TAB_OF(t), a_int(i), argv[i]);
    }
    a_push(t);
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// DEEP STRINGS (atmos-libs#3a)
///////////////////////////////////////////////////////////////////////////////

// Number of a key, if it is a number or a numeric string.
static int knum (AVal k, double* n) {
    if (a_isnum(k)) {
        *n = a_dbl(k);
        return 1;
    }
    char* end;
    const char* s = A_STR_OF(k)->s;
    *n = strtod(s, &end);
    return (end != s) && (*end == '\0');
}

// Numbers in order, then everything else by its string.
static int kcmp (const void* p1, const void* p2) {
    AVal k1 = ((const AEnt*)p1)->k;
    AVal k2 = ((const AEnt*)p2)->k;
    double n1, n2;
    if (knum(k1,&n1) && knum(k2,&n2)) {
        return (n1 > n2) - (n1 < n2);
    }
    AVal s1 = a_tostring(k1);
    AVal s2 = a_tostring(k2);
    int ret = strcmp(A_STR_OF(s1)->s, A_STR_OF(s2)->s);
    a_dec(s1);
    a_dec(s2);
    return ret;
}

// The tables being written by `to.string`, from the root down to the
// current one (atmos-libs#3a): a table already on the path is written
// `<cycle>`. The path lives across the open calls of the fields, so
// that a clause of a type inside a table keeps it.
typedef struct XPath {
    ATab*         t;
    struct XPath* up;
    int           d;    // depth, bounded by A_DEEP_MAX (review D-L5)
} XPath;
static XPath* DEEP = NULL;

// A table: its tag, and each field with `to.string`, a string
// between quotes.
static AStatus deep_table (Buf* b, AVal v) {
    for (XPath* p=DEEP; p!=NULL; p=p->up) {
        if (p->t == A_TAB_OF(v)) {
            buf_add(b, "<cycle>", 7);
            return A_OK;
        }
    }
    XPath path = { A_TAB_OF(v), DEEP, (DEEP == NULL) ? 0 : DEEP->d+1 };
    if (path.d > A_DEEP_MAX) {
        return a_error("invalid string : too deep");
    }
    DEEP = &path;

    // collects the entries
    ATab* t = A_TAB_OF(v);
    AEnt* es = malloc((t->an + t->en + 1) * sizeof(AEnt));
    AVal tag = a_tag_str(t->hdr.tag);
    int n = 0;
    uint32_t pos = 0;
    AVal k, x;
    AStatus st = A_OK;
    // numbers and texts, in order; any other key (a boolean, a table, a
    // task, a function) after them, as `@(k)=v` (review D-L4): these are
    // collected from the end of `es`, backwards
    int cap = t->an + t->en + 1;
    int no = 0;
    while (a_tab_next(t, &pos, &k, &x)) {
        if (!a_isnum(k) && !a_istext(k)) {
            no++;
            es[cap-no].k = k;
            es[cap-no].v = x;
            continue;
        }
        es[n].k = k;
        es[n].v = x;
        n++;
    }

    if (st == A_OK) {
        qsort(es, n, sizeof(AEnt), kcmp);
        // the other keys, after the sorted ones, in the order of the table
        for (int j=0; j<no/2; j++) {
            AEnt e = es[cap-no+j];
            es[cap-no+j] = es[cap-1-j];
            es[cap-1-j] = e;
        }
        memmove(es + n, es + cap - no, no * sizeof(AEnt));
        int nt = n;
        n += no;
        if (tag.type != A_NIL) {
            // the tag with its colon
            AVal s = a_tostring(tag);
            buf_str(b, s);
            buf_add(b, " ", 1);
            a_dec(s);
        }
        buf_add(b, "[", 1);

        // keys 0,1,... in sequence are positional
        double i = 0;
        for (int j=0; j<n && st==A_OK; j++) {
            if (j > 0) {
                buf_add(b, ", ", 2);
            }
            double kn;
            if (j<nt && knum(es[j].k,&kn) && kn==i) {
                i++;
            } else if (es[j].k.type == A_STR) {
                // a string key between quotes: `@("x")=`
                char* q = a_dump_text(es[j].k);
                buf_add(b, "@(", 2);
                buf_add(b, q, strlen(q));
                buf_add(b, ")=", 2);
                free(q);
            } else if (es[j].k.type==A_TAG &&
                       a_tag_isname(A_TAG_OF(es[j].k)->s, A_TAG_OF(es[j].k)->len)) {
                // a field: `x=`
                buf_str(b, es[j].k);
                buf_add(b, "=", 1);
            } else if (es[j].k.type == A_TAG) {
                // any other tag key: `@(:"a b")=`
                buf_add(b, "@(", 2);
                buf_str(b, a_tag_text(es[j].k));
                buf_add(b, ")=", 2);
            } else if (j >= nt) {
                // any other key: `@(true)=`, `@([1])=`
                AVal s;
                st = a_tostring_open(es[j].k, &s);
                if (st != A_OK) {
                    break;
                }
                buf_add(b, "@(", 2);
                buf_str(b, s);
                buf_add(b, ")=", 2);
                a_dec(s);
            } else {
                AVal s = a_tostring(es[j].k);
                buf_str(b, s);
                buf_add(b, "=", 1);
                a_dec(s);
            }
            if (es[j].v.type==A_SLICE && A_SLICE_BASE(es[j].v).type==A_STR &&
                a_slice_chk(es[j].v)==A_OK) {
                AVal c = a_slice_copy(es[j].v);
                char* q = a_dump_text(c);
                buf_add(b, q, strlen(q));
                free(q);
                a_dec(c);
            } else if (es[j].v.type == A_STR) {
                char* q = a_dump_text(es[j].v);
                buf_add(b, q, strlen(q));
                free(q);
            } else {
                AVal s;
                st = a_tostring_open(es[j].v, &s);
                if (st == A_OK) {
                    buf_str(b, s);
                    a_dec(s);
                }
            }
        }
        buf_add(b, "]", 1);
    }
    free(es);
    DEEP = path.up;
    return st;
}

// The native `to.string` (`raw.to.string`), deep: a table with its
// fields, any other value as itself (owned).
AStatus a_deepstring (AVal v, AVal* out) {
    // a slice shows as its elements, as the vector of its base
    // (atmos-slices)
    if (v.type == A_SLICE) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal c = a_slice_copy(v);
        AStatus st = a_deepstring(c, out);
        a_dec(c);
        return st;
    }
    if (v.type != A_TAB) {
        *out = a_tostring(v);
        return A_OK;
    }
    Buf b = { NULL, 0, 0 };
    AStatus st = deep_table(&b, v);
    if (st == A_OK) {
        *out = buf_val(&b);
    } else {
        free(b.s);
    }
    return st;
}

// The tables being copied, on the current path: a table met again on its
// own path is a cycle, an error as in data.dump (atmos-libs#27).
typedef struct CPath {
    ATab* t;
    struct CPath* up;
    int   d;        // depth, bounded by A_DEEP_MAX (review D-L5)
} CPath;

static AStatus copy (AVal* dst, AVal v, CPath* up) {
    // a slice: a copy of its elements, of the kind of its base
    // (atmos-slices#10)
    if (v.type == A_SLICE) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal c = a_slice_copy(v);
        if (c.type == A_STR) {
            // already a new string: one copy of the bytes (atmos-slices#121b)
            a_set(dst, c);
            return A_OK;
        }
        AStatus st = copy(dst, c, up);
        a_dec(c);
        return st;
    }
    // a string: a new mutable one (atmos-strings #18b)
    if (v.type == A_STR) {
        if (a_is_fin(v)) {
            return a_err_fin(v);
        }
        a_set(dst, a_bytes(A_STR_OF(v)->s, A_STR_OF(v)->len));
        return A_OK;
    }
    if (v.type != A_TAB) {
        // the copy is free to go anywhere
        if (a_chk_store(v, 0) != A_OK) {
            return A_ERROR;
        }
        a_cpy(dst, v);
        return A_OK;
    }
    for (CPath* p=up; p!=NULL; p=p->up) {
        if (p->t == A_TAB_OF(v)) {
            return a_error("invalid copy : unexpected cycle");
        }
    }
    CPath path = { A_TAB_OF(v), up, (up == NULL) ? 0 : up->d+1 };
    if (path.d > A_DEEP_MAX) {
        return a_error("invalid copy : too deep");
    }
    AVal ret = a_tab();
    uint32_t pos = 0;
    AVal k, x;
    AStatus st = A_OK;
    while (st==A_OK && a_tab_next(A_TAB_OF(v), &pos, &k, &x)) {
        AVal c = a_nil();
        st = copy(&c, x, &path);
        if (st == A_OK) {
            st = a_chk_store(k, 0);
        }
        if (st == A_OK) {
            a_tab_set(A_TAB_OF(ret), k, c);
        }
        a_dec(c);
    }
    if (st == A_OK) {
        A_TAB_OF(ret)->hdr.tag = A_TAB_OF(v)->hdr.tag;
        a_set(dst, ret);
    } else {
        a_dec(ret);
    }
    return st;
}

// data.copy(v)
// Deep copy of tables and strings, for data.copy.
AStatus a_xcopy (AVal* dst, AVal v) {
    return copy(dst, v, NULL);
}

static AStatus data_copy (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal ret = a_nil();
    AStatus st = a_xcopy(&ret, arg(argc,argv,0));
    if (st == A_OK) {
        a_push(ret);
    }
    return st;
}

///////////////////////////////////////////////////////////////////////////////
// XIS (atmos-libs#14a): the value first, as in `a ?? b`
///////////////////////////////////////////////////////////////////////////////

// is.dot(s, p): an error when `s` or `p` is not a string
static AStatus is_dot (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal s = arg(argc, argv, 0);
    AVal p = arg(argc, argv, 1);
    if (!a_istext(s) || p.type!=s.type) {
        return a_error("invalid is.dot : expected tags or bytes : got %s and %s",
            a_typename(s), a_typename(p));
    }
    a_push(a_bool(a_dot(s, p)));
    return A_OK;
}

// is.deep(a, b)
static AStatus is_deep (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_deep(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

// is.type(v, t)
static AStatus is_type (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_type(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

// is.tag(v, t)
static AStatus is_tag (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_tag(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

// is.sub(a, b): `a` is a structural subtype of `b`
static AStatus is_sub (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_sub(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

// is.sup(a, b) = is.sub(b, a); the order is partial, so it is not
// the negation of is.sub
static AStatus is_sup (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_sub(arg(argc,argv,1), arg(argc,argv,0))));
    return A_OK;
}

// is.in(v, t): membership
static AStatus is_in (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal ret = a_nil();
    AStatus st = a_in(&ret, arg(argc,argv,0), arg(argc,argv,1));
    if (st == A_OK) {
        a_push(ret);
    }
    return st;
}

// raw.equal(a, b): identity, the native `==`
static AStatus raw_equal (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_eq(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// ATMOS
///////////////////////////////////////////////////////////////////////////////

// $env(e), internal: the compiler calls it with the last value of each
// environment file (atmos-envs#18). It registers an environment, a table
// with `sleep`, `step` and `finalize` (functions, optional) and `mode`
// (`[primary=true, secondary=true]`).
// The first one registered is the primary, and must support it; every
// other is a secondary, and must support it. The runtime writes the
// mode it got in `mode.current` (:primary or :secondary). The generic
// `main` (src/runtime/main.c) calls the steps in order and the quits in reverse.
AVal atm_envs[ATM_ENVS_MAX];
int  atm_nenvs = 0;

static AStatus std_env (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal e = arg(argc, argv, 0);
    if (e.type == A_NIL) {
        return A_OK;    // an environment file that registers nothing
    }
    if (e.type != A_TAB) {
        return a_error("invalid environment : expected table");
    }
    if (atm_nenvs == ATM_ENVS_MAX) {
        return a_error("invalid environment : too many environments");
    }
    AVal k = a_tagz("mode");
    AVal mode = a_tab_get(A_TAB_OF(e), k);
    a_dec(k);
    int primary = (atm_nenvs == 0);
    const char* want = primary ? "primary" : "secondary";
    AVal kw = a_tagz(want);
    int ok = (mode.type == A_TAB) && a_truthy(a_tab_get(A_TAB_OF(mode), kw));
    a_dec(kw);
    if (!ok) {
        return a_error("invalid environment : expected %s mode", want);
    }
    AVal kc = a_tagz("current");
    AVal vc = a_tagz(want);
    a_tab_set(A_TAB_OF(mode), kc, vc);
    a_dec(kc);
    a_dec(vc);
    // the runtime owns it: a pinned table would be finalized with its
    // block, before its `quit` is called
    if (e.u.o->pinned) {
        return a_error("invalid environment : expected unpinned table");
    }
    a_inc(e);
    a_own(e);
    atm_envs[atm_nenvs++] = e;
    return A_OK;
}

void atm_env_quit (void) {
    for (int i=atm_nenvs-1; i>=0; i--) {
        // `finalize`, or `quit`, its former name
        AVal k = a_tagz("finalize");
        AVal f = a_tab_get(A_TAB_OF(atm_envs[i]), k);
        a_dec(k);
        if (f.type == A_NIL) {
            k = a_tagz("quit");
            f = a_tab_get(A_TAB_OF(atm_envs[i]), k);
            a_dec(k);
        }
        if (f.type == A_NIL) {
            continue;
        }
        int base = a_top;
        AStatus st = a_call(f, base);
        a_settop(base);
        if (st != A_OK) {
            if (st == A_ESCAPE) {
                st = a_escape_err();
            }
            a_error_dump();
            a_pay_clear();
        }
    }
}

///////////////////////////////////////////////////////////////////////////////

AStatus arg_str (int argc, AVal* argv, int i, const char* f, AStr** s) {
    AVal v = arg(argc, argv, i);
    if (v.type != A_STR) {
        // a slice of bytes is not text for C (atmos-slices#115a)
        return a_error("invalid argument to '%s' : expected bytes : got %s",
            f, (v.type == A_SLICE) ? a_typename_sub(v) : a_typename(v));
    }
    const char* p;
    if (a_bytes_c(v, &p) != A_OK) {
        return A_ERROR;
    }
    *s = A_STR_OF(v);
    return A_OK;
}

AStatus arg_text_x (int argc, AVal* argv, int i, const char* f, const char** s, int64_t* n) {
    AVal v = arg(argc, argv, i);
    if (v.type==A_SLICE && A_SLICE_BYTES(v)) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        *s = A_STR_OF(A_SLICE_BASE(v))->s + A_SLICE_OFF(v);
        *n = a_slice_len(v);
        return A_OK;
    }
    AStr* x;
    if (arg_str(argc, argv, i, f, &x) != A_OK) {
        return A_ERROR;
    }
    *s = x->s;
    *n = x->len;
    return A_OK;
}

AStatus arg_int (int argc, AVal* argv, int i, const char* f, int opt,
    int64_t def, int64_t* n)
{
    AVal v = arg(argc, argv, i);
    if (opt && v.type==A_NIL) {
        *n = def;
        return A_OK;
    }
    if (!a_toint(v, n)) {
        return a_error("invalid argument to '%s' : expected integer : got %s",
            f, a_isnum(v) ? "float" : a_typename(v));
    }
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// CLAUSES
///////////////////////////////////////////////////////////////////////////////

// An open function (atmos-oo#13), as declared by `var func f (x :T, y)
// {...}`, is a function whose captures hold its name and the list of its
// clauses, a table that grows in place:
//
//      caps[0]               its name
//      caps[1]               a table whose array part holds, per clause:
//          [i]                 the function (or task prototype)
//          [i+1]               n, the number of its parameters
//          [i+2 .. i+2+n)      their tags (`false`: any value)
//
// A new clause enters the same function, so every path to it (`f`,
// `m.f`, a module that kept it) sees the clause.
//
// A call chooses the clause whose tags all match the arguments
// (`arg ?? tag`). Among those, the most specific one: the parameters
// are compared from the left, and a longer tag wins over a shorter one,
// which wins over the name of a type (`:table`), which wins over no tag.

static AStatus clause_call (AFunc* self, int argc, AVal* argv);

static int clause_is (AVal f) {
    return f.type==A_FUNC && A_FUNC_OF(f)->fn==clause_call;
}

int a_clause_is (AVal f) {
    return clause_is(f);
}

// The clauses of an open function, and their number of slots.
static AVal* clause_list (AFunc* g, int* n) {
    ATab* t = A_TAB_OF(g->caps[1]);
    *n = (int) t->an;
    return t->arr;
}

// A tag as stored (`false`, any value) back to nil.
static AVal clause_tag (AVal t) {
    return (t.type == A_BOOL) ? a_nil() : t;
}

// The tag by which an argument is matched against a tag: itself, if
// a tag, or its tag, if an object (atmos-lang#180). NULL otherwise.
static AStr* clause_argtag (AVal arg) {
    if (arg.type == A_TAG) {
        return A_TAG_OF(arg);
    }
    AVal tag = a_tagof(arg);
    return (tag.type == A_TAG) ? A_TAG_OF(tag) : NULL;
}

// How specific a tag is for an argument, as `arg ?? tag`: 0 if it does
// not match.
static int clause_score (AVal tag, AVal arg, AStr* argtag) {
    if (tag.type == A_NIL) {
        return 1;
    }
    if (tag.type != A_TAG) {
        return a_is(arg, tag) ? 3 : 0;
    }
    AStr* s = A_STR_OF(tag);
    if (argtag != NULL) {
        if (s==argtag || (argtag->len > s->len && argtag->s[s->len]=='.' &&
                          !memcmp(s->s, argtag->s, s->len)))
        {
            return 3 + (int) s->len;
        }
    }
    const char* type = a_typename(arg);
    if (type[0]==s->s[0] && !strcmp(type, s->s)) {
        return 2;                   // the name of its type
    }
    return 0;
}

// The tag by which an argument is chosen, for an error message.
static const char* clause_argname (AVal arg) {
    AStr* s = (arg.type == A_TAB) ? clause_argtag(arg) : NULL;
    return (s != NULL) ? s->s : a_typename(arg);
}

#define CLAUSE_PARS 16

AStatus a_clause_pick (AVal f, int argc, AVal* argv, AVal* out) {
    if (!clause_is(f)) {
        *out = f;
        return A_OK;
    }
    AFunc* g = A_FUNC_OF(f);
    AStr* tags[CLAUSE_PARS];
    for (int j=0; j<CLAUSE_PARS; j++) {
        tags[j] = (j < argc) ? clause_argtag(argv[j]) : NULL;
    }
    int best = -1;
    int bests[CLAUSE_PARS];
    int nl;
    AVal* l = clause_list(g, &nl);
    for (int i=0; i<nl; ) {
        int n = (int) l[i+1].u.i;
        // applies? more specific than the best so far, from the left?
        int cur[CLAUSE_PARS];
        int ok  = 1;
        int cmp = (best == -1);
        for (int j=0; ok && j<CLAUSE_PARS; j++) {
            cur[j] = (j < n) ?
                clause_score(clause_tag(l[i+2+j]), arg(argc,argv,j), tags[j]) : 1;
            ok = (cur[j] > 0);
            if (cmp == 0) {
                cmp = cur[j] - bests[j];
            }
        }
        if (ok && cmp>0) {
            best = i;
            memcpy(bests, cur, sizeof(cur));
        }
        i += 2 + n;
    }
    if (best == -1) {
        char buf[256];
        size_t len = 0;
        buf[0] = '\0';
        for (int j=0; j<argc && len<sizeof(buf)-1; j++) {
            len += snprintf(buf+len, sizeof(buf)-len, "%s%s",
                (j > 0) ? ", " : "", clause_argname(argv[j]));
        }
        return a_error("invalid call : no clause of '%s' for (%s)",
            A_STR_OF(g->caps[0])->s, buf);
    }
    *out = l[best];
    return A_OK;
}

// The native `next`, `raw.next` (borrowed from `raw`).
static AVal RAW_NEXT;

// The clause of `next` by which a loop walks the tagged table `x`, or
// nil for its native walk: the loop asks once, when it starts
// (atmos-iter#30a).
AVal atm_next_clause (AVal x) {
    // a loop over a frozen table walks it natively (atmos-const, atmos#73):
    // a clause of `next` is open code, which a frozen table cannot reach
    if (a_is_frozen(x)) {
        return a_nil();
    }
    if (!clause_is(atm_g_next) || clause_argtag(x)==NULL) {
        return a_nil();
    }
    int nl;
    clause_list(A_FUNC_OF(atm_g_next), &nl);
    if (nl <= 2) {
        return a_nil();             // only the native one
    }
    AVal args[2] = { x, a_nil() };
    AVal f = a_nil();
    if (a_clause_pick(atm_g_next, 2, args, &f) != A_OK) {
        return a_nil();
    }
    if (f.type!=A_FUNC || (RAW_NEXT.type==A_FUNC && f.u.o==RAW_NEXT.u.o)) {
        return a_nil();
    }
    return f;
}

// The last choices of an open function, by the tags and types of its
// arguments (atmos-oo, follow-up of #13), so that a call site over a few
// kinds of values (`draw(shape)` over mixed shapes) does not choose again.
// caps[2] is the number of parameters that choose (-1 for no cache: a
// clause matches by value, not by tag, or has too many parameters),
// caps[3] the entry to replace next, caps[4] a budget of misses: the
// cache stops being filled when it misses much more than it hits, until
// a new clause. Then CLAUSE_E entries of: the clause chosen (nil for
// none), the id of the tag of each argument, and its type.
// caps[5] is the default clause, of no tags (nil for none), and caps[6]
// a bit per type: those whose name some clause has as a tag, and tags
// and native values (which have a kind). An argument with no tag
// matches a tag only by its type name, so a call whose arguments have
// no tag and none of these types takes the default clause, with no
// choice (a call of `next` over a plain table).
#define CLAUSE_N    2
#define CLAUSE_R    3
#define CLAUSE_B    4
#define CLAUSE_D    5
#define CLAUSE_M    6
#define CLAUSE_E    4
#define CLAUSE_P    4
#define CLAUSE_ES   (1 + 2*CLAUSE_P)
#define CLAUSE_X(i) (7 + (i)*CLAUSE_ES)
#define CLAUSE_CAPS CLAUSE_X(CLAUSE_E)
#define CLAUSE_BUDGET 32

static void clause_reset (AFunc* self) {
    for (int i=0; i<CLAUSE_E; i++) {
        a_clr(&self->caps[CLAUSE_X(i)]);
    }
    self->caps[CLAUSE_R] = a_int(0);
    self->caps[CLAUSE_B] = a_int(CLAUSE_BUDGET);
}

// The key of an argument: its type and the id of its tag (0 for none).
// A tag is never collected, so an id always names the same tag.
static int clause_hit (AVal* e, int n, uint32_t* ids, int* types) {
    if (e[0].type == A_NIL) {
        return 0;
    }
    for (int j=0; j<n; j++) {
        if ((uint32_t) e[1+j].u.i != ids[j] || e[1+CLAUSE_P+j].u.i != types[j]) {
            return 0;
        }
    }
    return 1;
}

static void clause_keep (AVal* e, int n, uint32_t* ids, int* types, AVal f) {
    for (int j=0; j<n; j++) {
        e[1+j] = a_int((AInt) ids[j]);
        e[1+CLAUSE_P+j] = a_int(types[j]);
    }
    a_cpy(&e[0], f);
}

static __attribute__((noinline)) AStatus clause_call_slow (AFunc* self, int argc, AVal* argv) {
    AVal f = a_nil();
    // only a default clause (an open function nobody extended, as
    // `tostring`): no choice to make
    ATab* t = A_TAB_OF(self->caps[1]);
    int n = (int) self->caps[CLAUSE_N].u.i;
    if (t->an==2 && t->arr[1].u.i==0) {
        f = t->arr[0];
    } else {
        uint32_t ids[CLAUSE_P];
        int types[CLAUSE_P];
        int ok = (n >= 0) && (self->caps[CLAUSE_B].u.i > 0);
        for (int j=0; ok && j<n; j++) {
            AVal a = arg(argc, argv, j);
            types[j] = a.type;
            // a tag: its own id; an object: the id of its tag
            ids[j] = (a.type==A_TAG || (a.type>=A_TAB && a.type<=A_TASKS)) ?
                        a.u.o->tag : 0;
            ok = (a.type != A_NAT);     // its type name is its kind
        }
        if (ok) {
            for (int i=0; i<CLAUSE_E; i++) {
                AVal* e = &self->caps[CLAUSE_X(i)];
                if (clause_hit(e, n, ids, types)) {
                    f = e[0];
                    AInt b = self->caps[CLAUSE_B].u.i;
                    if (b < CLAUSE_BUDGET) {
                        self->caps[CLAUSE_B] = a_int(b + 1);
                    }
                    goto CALL;
                }
            }
        }
        AVal g = a_obj(&self->hdr);
        g.type = A_FUNC;
        AStatus st = a_clause_pick(g, argc, argv, &f);
        if (st != A_OK) {
            return st;
        }
        if (ok) {
            int r = (int) self->caps[CLAUSE_R].u.i;
            clause_keep(&self->caps[CLAUSE_X(r)], n, ids, types, f);
            self->caps[CLAUSE_R] = a_int((r + 1) % CLAUSE_E);
            self->caps[CLAUSE_B] = a_int(self->caps[CLAUSE_B].u.i - 4);
        }
    }
CALL:
    if (f.type != A_FUNC) {
        return a_error("invalid call : expected function : got %s",
            a_typename(f));
    }
    return A_FUNC_OF(f)->fn(A_FUNC_OF(f), argc, argv);
}

static AStatus clause_call (AFunc* self, int argc, AVal* argv) {
    // arguments that only the default clause takes (as for an open
    // function nobody extended): no choice to make
    int  n = (int) self->caps[CLAUSE_N].u.i;
    AVal f = self->caps[CLAUSE_D];
    if (n<0 || f.type==A_NIL) {
        return clause_call_slow(self, argc, argv);
    }
    AInt m = self->caps[CLAUSE_M].u.i;
    for (int j=0; j<n; j++) {
        if (j >= argc) {
            if (m & 1) {            // a clause names `nil`
                return clause_call_slow(self, argc, argv);
            }
            break;
        }
        AVal a = argv[j];
        // a type some clause names, a tag, a native value (its kind), or
        // an object with a tag
        if (((m >> a.type) & 1) ||
            (a.type>=A_TAB && a.type<=A_TASKS && a.u.o->tag!=0)) {
            return clause_call_slow(self, argc, argv);
        }
    }
    if (f.type != A_FUNC) {
        return a_error("invalid call : expected function : got %s",
            a_typename(f));
    }
    return A_FUNC_OF(f)->fn(A_FUNC_OF(f), argc, argv);
}

// Whether the tag `p` of a clause is as or more general than the tag
// `t` of another, for the same parameter: no tag, the same tag, or a
// dot prefix of it.
static int clause_above (AVal p, AVal t) {
    if (p.type == A_NIL) {
        return 1;
    }
    if (a_eq(p, t)) {
        return 1;
    }
    if (p.type!=A_TAG || t.type!=A_TAG) {
        return 0;
    }
    AStr* a = A_STR_OF(p);
    AStr* b = A_STR_OF(t);
    return b->len > a->len && b->s[a->len]=='.' && !memcmp(a->s, b->s, a->len);
}

// $super(f, n, tag1, ..., tagN, args...): calls, with `args`, the most
// specific clause of `f` that applies to them among the parents of the
// clause of tags `tag1..tagN`: those whose every tag is as or more
// general, and that differ in some.
static AStatus super_pick (int argc, AVal* argv, AVal* ret, int* na_, AVal** args_) {
    AVal f = arg(argc, argv, 0);
    int  n = (int) arg(argc, argv, 1).u.i;
    AVal* own = &argv[2];
    int   na  = argc - 2 - n;
    AVal* args = &argv[2+n];
    if (!clause_is(f)) {
        return a_error("invalid super : expected a function with clauses");
    }
    AFunc* g = A_FUNC_OF(f);
    AStr* tags[CLAUSE_PARS];
    for (int j=0; j<CLAUSE_PARS; j++) {
        tags[j] = (j < na) ? clause_argtag(args[j]) : NULL;
    }
    int best = -1;
    int bests[CLAUSE_PARS];
    int nl;
    AVal* l = clause_list(g, &nl);
    for (int i=0; i<nl; ) {
        int m = (int) l[i+1].u.i;
        // a parent of the running clause?
        int above = 1;
        int diff  = 0;
        for (int j=0; above && (j<m || j<n); j++) {
            AVal p = (j < m) ? clause_tag(l[i+2+j]) : a_nil();
            AVal t = (j < n) ? own[j]         : a_nil();
            above = clause_above(p, t);
            diff  = diff || !a_eq(p, t);
        }
        if (above && diff) {
            int cur[CLAUSE_PARS];
            int ok  = 1;
            int cmp = (best == -1);
            for (int j=0; ok && j<CLAUSE_PARS; j++) {
                AVal a = (j < na) ? args[j] : a_nil();
                cur[j] = (j < m) ? clause_score(clause_tag(l[i+2+j]), a, tags[j]) : 1;
                ok = (cur[j] > 0);
                if (cmp == 0) {
                    cmp = cur[j] - bests[j];
                }
            }
            if (ok && cmp>0) {
                best = i;
                memcpy(bests, cur, sizeof(cur));
            }
        }
        i += 2 + m;
    }
    if (best == -1) {
        return a_error("invalid super : no parent clause of '%s'",
            A_STR_OF(g->caps[0])->s);
    }
    *ret   = l[best];
    *na_   = na;
    *args_ = args;
    return A_OK;
}

static AStatus std_super (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal h = a_nil(); int na = 0; AVal* args = NULL;
    AStatus st = super_pick(argc, argv, &h, &na, &args);
    if (st != A_OK) {
        return st;
    }
    if (h.type != A_FUNC) {
        return a_error("invalid super : expected function : got %s",
            a_typename(h));
    }
    return A_FUNC_OF(h)->fn(A_FUNC_OF(h), na, args);
}

// A new open function named `name`, with no clauses (owned).
static AVal open_new (AVal name) {
    AVal v = a_func(clause_call, CLAUSE_CAPS);
    AFunc* g = A_FUNC_OF(v);
    g->caps[0] = name;
    g->caps[1] = a_tab();           // owned by the function
    g->caps[CLAUSE_N] = a_int(0);
    g->caps[CLAUSE_M] = a_int((((AInt) 1) << A_TAG) | (((AInt) 1) << A_NAT));
    a_inc(g->caps[0]);
    return v;
}

// Adds the clause `f` of tags `tags[0..n)` to the open function `g`.
static AStatus open_add (AVal g, AVal f, int n, AVal* tags) {
    AFunc* fn = A_FUNC_OF(g);
    const char* id = A_STR_OF(fn->caps[0])->s;
    if (n > CLAUSE_PARS) {
        return a_error("invalid clause : '%s' has too many parameters", id);
    }
    // the same tags twice
    int nl;
    AVal* l = clause_list(fn, &nl);
    for (int i=0; i<nl; ) {
        int m = (int) l[i+1].u.i;
        int same = 1;
        for (int j=0; same && (j<m || j<n); j++) {
            AVal t1 = (j < m) ? clause_tag(l[i+2+j]) : a_nil();
            AVal t2 = (j < n) ? tags[j]              : a_nil();
            same = a_eq(t1, t2);
        }
        if (same) {
            return a_error("invalid clause : '%s' already has it", id);
        }
        i += 2 + m;
    }
    // a clause lives as long as the function: it cannot hold what a
    // deeper block owns; a new function lives as its first clause
    ATab* t0 = A_TAB_OF(fn->caps[1]);
    if (t0->an==0 && f.type>=A_TAB) {
        fn->hdr.depth = a_pdepth(f);
        fn->hdr.lin   = f.u.o->lin;
    } else if (a_pdepth(f) > a_pdepth(g)) {
        return a_error("invalid clause : '%s' would outlive what the "
            "clause refers to", id);
    }
    ATab* t = A_TAB_OF(fn->caps[1]);
    a_tab_set(t, a_int(t->an), f);
    a_tab_set(t, a_int(t->an), a_int(n));
    for (int j=0; j<n; j++) {
        AVal tag = (tags[j].type == A_NIL) ? a_bool(0) : tags[j];
        a_tab_set(t, a_int(t->an), tag);
    }
    // a new clause: the last choices may no longer hold
    clause_reset(fn);
    AInt cn = fn->caps[CLAUSE_N].u.i;
    for (int j=0; cn>=0 && j<n; j++) {
        if (tags[j].type!=A_NIL && tags[j].type!=A_TAG) {
            cn = -1;                // matched by value
        }
    }
    if (cn>=0 && n>cn) {
        cn = (n > CLAUSE_P) ? -1 : n;
    }
    fn->caps[CLAUSE_N] = a_int(cn);
    // the default clause, and the types named by its tags
    int dflt = 1;
    AInt m = fn->caps[CLAUSE_M].u.i;
    for (int j=0; j<n; j++) {
        if (tags[j].type == A_NIL) {
            continue;
        }
        dflt = 0;
        if (tags[j].type == A_TAG) {
            for (int ty=A_NIL; ty<=A_BOX; ty++) {
                AVal x = a_nil();
                x.type = (AType) ty;
                if (!strcmp(a_typename(x), A_STR_OF(tags[j])->s)) {
                    m |= ((AInt) 1) << ty;
                }
            }
        }
    }
    fn->caps[CLAUSE_M] = a_int(m);
    if (dflt) {
        a_cpy(&fn->caps[CLAUSE_D], f);
    }
    return A_OK;
}

// $super_task(f, n, tag1, ..., tagN): the parents of the task clause
// of tags `tag1..tagN`, as a new open function, which `await Super(...)`
// or `spawn Super(...)` calls with the arguments, evaluated once. It
// picks among them as `$super` does (atmos-oo, follow-up of #13).
static AStatus std_super_task (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal f = arg(argc, argv, 0);
    int  n = (int) arg(argc, argv, 1).u.i;
    AVal* own = &argv[2];
    if (!clause_is(f)) {
        return a_error("invalid super : expected a function with clauses");
    }
    AFunc* g = A_FUNC_OF(f);
    AVal v = open_new(g->caps[0]);
    AFunc* h = A_FUNC_OF(v);
    h->hdr.depth = g->hdr.depth;
    h->hdr.lin   = g->hdr.lin;
    h->caps[CLAUSE_N] = a_int(-1);  // called once: no cache
    ATab* t = A_TAB_OF(h->caps[1]);
    int nl;
    AVal* l = clause_list(g, &nl);
    for (int i=0; i<nl; ) {
        int m = (int) l[i+1].u.i;
        // a parent of the running clause?
        int above = 1;
        int diff  = 0;
        for (int j=0; above && (j<m || j<n); j++) {
            AVal p = (j < m) ? clause_tag(l[i+2+j]) : a_nil();
            AVal q = (j < n) ? own[j]               : a_nil();
            above = clause_above(p, q);
            diff  = diff || !a_eq(p, q);
        }
        if (above && diff) {
            for (int j=0; j<2+m; j++) {
                a_tab_set(t, a_int(t->an), l[i+j]);
            }
        }
        i += 2 + m;
    }
    if (t->an == 0) {
        a_dec(v);
        return a_error("invalid super : no parent clause of '%s'",
            A_STR_OF(g->caps[0])->s);
    }
    a_push(v);
    return A_OK;
}

// $open(cur, name, set, f, tag1, ..., tagN): the clause `f`, of N
// parameters, enters the open function `cur`, which is the result. If
// `cur` is nil, a new open function. If `cur` is a plain function and
// the result is assigned (`set`), a new open function, with `cur` as its
// default clause.
static AStatus std_open (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal cur  = arg(argc, argv, 0);
    AVal name = arg(argc, argv, 1);
    int  set  = a_truthy(arg(argc, argv, 2));
    AVal f    = arg(argc, argv, 3);
    int  n    = (argc > 4) ? argc-4 : 0;
    const char* id = A_STR_OF(name)->s;

    // the tag of the function (atmos-lang#180): only the declaration
    // that creates it gives it, another tag is an error
    uint32_t tag = (f.type >= A_TAB) ? f.u.o->tag : 0;
    if (cur.type==A_FUNC || cur.type==A_TASK) {
        uint32_t ctag = cur.u.o->tag;
        if (tag!=0 && tag!=ctag) {
            return a_error("invalid clause : '%s' keeps the tag of its creation",
                id);
        }
        tag = ctag;
    }

    AVal g;
    if (clause_is(cur)) {
        g = cur;
        a_inc(g);
    } else if (cur.type == A_NIL) {
        g = open_new(name);
    } else if (set && (cur.type==A_FUNC || cur.type==A_TASK)) {
        g = open_new(name);
        open_add(g, cur, 0, NULL);
    } else if (cur.type==A_FUNC || cur.type==A_TASK) {
        return a_error("invalid clause : '%s' is not open", id);
    } else {
        return a_error("invalid clause : '%s' is not a function : got %s",
            id, a_typename(cur));
    }
    g.u.o->tag = tag;
    AStatus st = open_add(g, f, n, &argv[4]);
    if (st != A_OK) {
        a_dec(g);
        return st;
    }
    a_push(g);
    return A_OK;
}

// The open functions of `to` (atmos-iter#33d, #39a, atmos-libs#31a),
// each with its native form in `raw.to`.
static const char* TO_NAMES[6] = {
    "string", "number", "vector", "table", "tag", "bytes"
};

// A new open function `to.<name>`, with the native form of `raw.to` as
// its default clause (owned).
static AVal to_open (AVal rawto, const char* id) {
    AVal key  = a_tagz(id);
    char full[16];
    snprintf(full, sizeof(full), "to.%s", id);
    AVal name = a_bytesz(full);
    AVal g    = open_new(name);
    open_add(g, a_tab_get(A_TAB_OF(rawto), key), 0, NULL);
    a_dec(name);
    a_dec(key);
    return g;
}

///////////////////////////////////////////////////////////////////////////////
// STANDARD MODULES (atmos-libs#30a)
///////////////////////////////////////////////////////////////////////////////

// A standard module is an ordinary table, the same at each `import`,
// built at its first `import`: a program pays only for the modules
// that it imports. Its value is owned by the runtime and frozen.

static void mod_math (void) {
    atm_g_math = a_tab();
    field(atm_g_math, "floor",      math_floor);
    field(atm_g_math, "ceil",       math_ceil);
    field(atm_g_math, "abs",        math_abs);
    field(atm_g_math, "sqrt",       math_sqrt);
    field(atm_g_math, "sin",        math_sin);
    field(atm_g_math, "cos",        math_cos);
    field(atm_g_math, "tan",        math_tan);
    field(atm_g_math, "asin",       math_asin);
    field(atm_g_math, "acos",       math_acos);
    field(atm_g_math, "atan",       math_atan);
    field(atm_g_math, "atan2",      math_atan2);
    field(atm_g_math, "exp",        math_exp);
    field(atm_g_math, "log",        math_log);
    field(atm_g_math, "pow",        math_pow);
    field(atm_g_math, "min",        math_min);
    field(atm_g_math, "max",        math_max);
    field(atm_g_math, "random",     math_random);
    field(atm_g_math, "randomseed", math_randomseed);
    konst(atm_g_math, "huge", a_num(INFINITY));
    konst(atm_g_math, "pi",   a_num(3.14159265358979323846));
}

// `iter`, over what `loop ... in` walks, and the clauses of `next` for
// its views and combinators (atmos-iter#55a, #63a, #65, #62a): only its
// functions make values of those tags.
static void mod_iter (void) {
    for (int i=0; i<CV_N; i++) {
        AVal f = a_func(cv_clause, 1);
        A_FUNC_OF(f)->caps[0] = a_int(i);
        open_add(atm_g_next, f, 1, &CV_TAGS[i]);
        a_dec(f);
    }
    {
        AVal f = a_func(random_clause, 0);
        open_add(atm_g_next, f, 1, &RAND_TAG);
        a_dec(f);
    }
    for (int i=0; i<VIEW_N; i++) {
        AVal f = a_func((i == VIEW_ZIP) ? zip_clause : view_clause, 0);
        open_add(atm_g_next, f, 1, &VIEW_TAGS[i]);
        a_dec(f);
    }
    atm_g_iter = a_tab();
    field(atm_g_iter, "first",  std_first);
    field(atm_g_iter, "count",  std_count);
    field(atm_g_iter, "filter", std_filter);
    field(atm_g_iter, "map",    std_map);
    field(atm_g_iter, "any",    std_any);
    field(atm_g_iter, "all",    std_all);
    field(atm_g_iter, "fold",   std_fold);
    field(atm_g_iter, "sum",    std_sum);
    field(atm_g_iter, "min",    std_min);
    field(atm_g_iter, "max",    std_max);
    field(atm_g_iter, "zip",    std_zip);
    field(atm_g_iter, "take",    std_take);
    field(atm_g_iter, "drop",    std_drop);
    field(atm_g_iter, "chain",   std_chain);
    field(atm_g_iter, "reverse", std_reverse);
    field(atm_g_iter, "index",   std_index);
    field(atm_g_iter, "flatten", std_flatten);
    field(atm_g_iter, "cycle",   std_cycle);
    field(atm_g_iter, "random",  std_irandom);
    field(atm_g_iter, "keys",   std_keys);
    field(atm_g_iter, "fields", std_fields);
    field(atm_g_iter, "join",   std_ijoin);
    field(atm_g_iter, "repeat", std_irepeat);
    field(atm_g_iter, "split",  std_isplit);
}

// `to`: `to.string` and `to.number` exist from the start, since `print`
// and the runtime convert by them; the others are born here.
static void mod_to (void) {
    AVal k = a_tagz("to");
    AVal rawto = a_tab_get(A_TAB_OF(atm_g_raw), k);
    a_dec(k);
    atm_g_to = a_tab();
    for (int i=0; i<6; i++) {
        AVal key = a_tagz(TO_NAMES[i]);
        AVal g;
        if (i == 0) {
            g = atm_g_tostring;
            a_inc(g);
        } else if (i == 1) {
            g = atm_g_tonumber;
            a_inc(g);
        } else {
            g = to_open(rawto, TO_NAMES[i]);
        }
        a_tab_set(A_TAB_OF(atm_g_to), key, g);
        a_dec(g);
        a_dec(key);
    }
}

static void mod_is (void) {
    atm_g_is = a_tab();
    field(atm_g_is, "deep", is_deep);
    field(atm_g_is, "dot",  is_dot);
    field(atm_g_is, "in",   is_in);
    field(atm_g_is, "sub",  is_sub);
    field(atm_g_is, "sup",  is_sup);
    field(atm_g_is, "tag",  is_tag);
    field(atm_g_is, "type", is_type);
}

static void mod_data (void) {
    atm_g_data = a_tab();
    field(atm_g_data, "copy", data_copy);
    atm_lib_load_init();
}

// The standard modules, in the order of the compiler (parser.c, STDS).
static const struct {
    const char* name;
    AVal*       val;
    void      (*init) (void);
} MODS[] = {
    { "math",   &atm_g_math,   mod_math              },
    { "string", &atm_g_string, atm_lib_string_init   },
    { "vector", &atm_g_vector, atm_lib_vector_init   },
    { "iter",   &atm_g_iter,   mod_iter              },
    { "io",     &atm_g_io,     atm_lib_io_init       },
    { "os",     &atm_g_os,     atm_lib_os_init       },
    { "to",     &atm_g_to,     mod_to                },
    { "is",     &atm_g_is,     mod_is                },
    { "data",   &atm_g_data,   mod_data              },
};
#define MODS_N ((int) (sizeof(MODS) / sizeof(MODS[0])))

AVal atm_std_mod (int i) {
    if (MODS[i].val->type == A_NIL) {
        MODS[i].init();
        a_own(*MODS[i].val);
        a_freeze_lib(*MODS[i].val);
    }
    return *MODS[i].val;
}

// `import iter`: `$import(3)`, the standard module by its number in
// MODS, which the compiler checks.
static AStatus std_import (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal n = arg(argc, argv, 0);
    if (n.type!=A_INT || n.u.i<0 || n.u.i>=MODS_N) {
        return a_error("invalid import : expected standard module");
    }
    AVal v = atm_std_mod((int) n.u.i);
    a_inc(v);
    a_push(v);
    return A_OK;
}

void atm_std_init (void) {
    atm_g_open     = a_func(std_open, 0);
    atm_g_super    = a_func(std_super, 0);
    atm_g_super_task = a_func(std_super_task, 0);
    atm_g_print    = a_func(std_print, 0);
    atm_g_type     = a_func(std_type, 0);
    atm_g_tag      = a_func(std_tag, 0);
    atm_g_import   = a_func(std_import, 0);
    // `raw`: the native form of each function born open (atmos-iter#32a);
    // `raw.to` has the conversions of `to`, which are born open (#33d,
    // #39a, atmos-oo#13)
    atm_g_raw = a_tab();
    field(atm_g_raw, "next", std_next);
    field(atm_g_raw, "equal", raw_equal);
    {
        AVal rawto = a_tab();
        field(rawto, "string", std_tostring);
        field(rawto, "number", std_tonumber);
        field(rawto, "vector", std_vector_of);
        field(rawto, "table",  std_to_table);
        field(rawto, "tag",    std_to_tag);
        field(rawto, "bytes",  std_to_bytes);
        AVal k = a_tagz("to");
        a_tab_set(A_TAB_OF(atm_g_raw), k, rawto);
        a_dec(k);
        atm_g_tostring = to_open(rawto, "string");
        atm_g_tonumber = to_open(rawto, "number");
        a_freeze_lib(rawto);
        a_dec(rawto);
    }
    atm_g_assert   = a_func(std_assert, 0);
    // `next` is born open too (atmos-iter#30a): a type extends it with
    // `var func next (q :Queue, k)`, and a loop over a value of that
    // type walks by the clause
    AVal nxkey  = a_tagz("next");
    AVal nxname = a_bytesz("next");
    RAW_NEXT   = a_tab_get(A_TAB_OF(atm_g_raw), nxkey);
    a_dec(nxkey);
    atm_g_next = open_new(nxname);
    open_add(atm_g_next, RAW_NEXT, 0, NULL);
    a_dec(nxname);
    // the tags of the values of `iter`: a loop knows them, before `iter`
    // is imported (its clauses of `next` are added with it)
    {
        const char* tags[VIEW_N] = { "iter.map", "iter.filter", "iter.keys",
                                     "iter.fields", "iter.zip", "iter.split",
                                     "iter.join", "iter.repeat" };
        for (int i=0; i<VIEW_N; i++) {
            VIEW_TAGS[i] = a_tagz(tags[i]);
            VIEW_IDS[i]  = a_tag_id(VIEW_TAGS[i]);
        }
        VIEW_BASE  = VIEW_IDS[0];
        VIEW_DENSE = 1;
        for (int i=0; i<VIEW_N; i++) {
            VIEW_DENSE = VIEW_DENSE && (VIEW_IDS[i] == VIEW_BASE + i);
        }
        const char* cv[CV_N] = { "iter.take", "iter.drop", "iter.chain",
            "iter.reverse", "iter.index", "iter.flatten", "iter.cycle" };
        for (int i=0; i<CV_N; i++) {
            CV_TAGS[i] = a_tagz(cv[i]);
            CV_IDS[i]  = a_tag_id(CV_TAGS[i]);
        }
        KEY_TAG  = a_tagz("iter.key");
        KEY_ID   = a_tag_id(KEY_TAG);
        RAND_TAG = a_tagz("iter.random");
    }

    atm_g_env = a_func(std_env, 0);

    atm_g_G = a_tab();

    atm_lib_slice_init();

    // the values of the runtime are owned by it
    a_own(atm_g_print);
    a_own(atm_g_type);
    a_own(atm_g_tag);
    a_own(atm_g_import);
    a_own(atm_g_tostring);
    a_own(atm_g_tonumber);
    a_own(atm_g_assert);
    a_own(atm_g_next);
    a_own(atm_g_open);
    a_own(atm_g_raw);
    a_own(atm_g_super);
    a_own(atm_g_super_task);
    a_own(atm_g_env);
    a_own(atm_g_G);

    // the functions of the runtime that reach no mutable global are
    // closed (atmos-const#8a); `next`, `to.*`, and the clauses are open
    A_FUNC_OF(atm_g_print)->closed  = 1;
    A_FUNC_OF(atm_g_type)->closed   = 1;
    A_FUNC_OF(atm_g_tag)->closed    = 1;
    A_FUNC_OF(atm_g_assert)->closed = 1;
    A_FUNC_OF(atm_g_import)->closed = 1;

    // `raw` is frozen (atmos-const#3a), as the standard modules; `_G` is
    // the table of the program
    a_freeze_lib(atm_g_raw);
}

void atm_std_quit (void) {
    a_clr(&atm_g_print);
    a_clr(&atm_g_type);
    a_clr(&atm_g_tag);
    a_clr(&atm_g_import);
    a_clr(&atm_g_tostring);
    a_clr(&atm_g_tonumber);
    a_clr(&atm_g_assert);
    a_clr(&atm_g_next);
    a_clr(&atm_g_open);
    a_clr(&atm_g_raw);
    a_clr(&atm_g_super);
    a_clr(&atm_g_super_task);
    for (int i=0; i<atm_nenvs; i++) {
        a_clr(&atm_envs[i]);
    }
    atm_nenvs = 0;
    a_clr(&atm_g_env);
    a_clr(&atm_g_G);
    for (int i=0; i<MODS_N; i++) {
        a_clr(MODS[i].val);
    }
    atm_lib_slice_quit();
}
