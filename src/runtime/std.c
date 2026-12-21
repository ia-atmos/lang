// Standard library.

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "atmos.h"
#include "lib.h"

AVal atm_tag_todo = A_NIL_INIT;
AVal atm_tag_iter[A_ITER_N] = { [0 ... A_ITER_N-1] = A_NIL_INIT };

void a_iter_tag (AVal f, int kind) {
    f.u.o->tag = a_tag_id(atm_tag_iter[kind]);
}
AVal atm_g_print = A_NIL_INIT;
AVal atm_g_type = A_NIL_INIT;
AVal atm_g_tag = A_NIL_INIT;
AVal atm_g_tostring = A_NIL_INIT;
AVal atm_g_tonumber = A_NIL_INIT;
AVal atm_g_tostringf = A_NIL_INIT;
AVal atm_g_assert = A_NIL_INIT;
AVal atm_g_iter = A_NIL_INIT;
AVal atm_g_open = A_NIL_INIT;
AVal atm_g_raw = A_NIL_INIT;
// `to`: the conversions, all open (atmos-iter#33d, #39a; named `into`
// by atmos#77, `xto` by atmos#79, and `to` again by atmos-libs#31a,
// once a module is a name only where it is imported)
AVal atm_g_to = A_NIL_INIT;
// `$import`: a standard module (atmos-libs#30a)
AVal atm_g_import = A_NIL_INIT;
AVal atm_g_super = A_NIL_INIT;
AVal atm_g_super_task = A_NIL_INIT;
AVal atm_g_is = A_NIL_INIT;
AVal atm_g_data = A_NIL_INIT;
AVal atm_g_env = A_NIL_INIT;
AVal atm_g_math = A_NIL_INIT;
// `bit`: the bitwise operations (atmos#214)
AVal atm_g_bit = A_NIL_INIT;
// `_G`: the table of the program, seen by every module
AVal atm_g_G = A_NIL_INIT;

///////////////////////////////////////////////////////////////////////////////
// BASE
///////////////////////////////////////////////////////////////////////////////

// `v` as a string through the open function `tostring` (atmos-oo#13):
// its native form, unless a clause was added to it (owned).
AStatus a_tostring_open (AVal v, AVal* out) {
    // a dead string has no content to show (atmos-pin#38)
    if (v.type==A_BYTES && a_is_fin(v)) {
        return a_err_fin(v);
    }
    AFunc* g = A_FUNCTION_OF(atm_g_tostring);
    if (A_TABLE_OF(g->caps[1])->an <= 2) {
        return a_deepstring(v, out);
    }
    int base = a_top;
    a_pushc(v);
    AStatus st = a_call(atm_g_tostring, base);
    if (st != A_OK) {
        return st;
    }
    AVal r = (a_top > base) ? a_stk[base] : a_nil();
    *out = (r.type == A_BYTES) ? (a_inc(r), r) : a_tostring(r);
    a_settop(base);
    return A_OK;
}

static AStatus print1 (int raw, AVal v) {
    AVal s;
    AStatus st = raw ? a_tostring_raw(v, &s) : a_tostring_open(v, &s);
    if (st != A_OK) {
        return st;
    }
    fwrite(A_BYTES_OF(s)->s, 1, A_BYTES_OF(s)->len, stdout);
    a_dec(s);
    return A_OK;
}

static AStatus print_x (int raw, int argc, AVal* argv) {
    for (int i=0; i<argc; i++) {
        if (i > 0) {
            fputc('\t', stdout);
        }
        AStatus st = print1(raw, argv[i]);
        if (st != A_OK) {
            return st;
        }
    }
    fputc('\n', stdout);
    return A_OK;
}

// print(...): shows the arguments separated by tabs, each by the open
// `to.string`, so that the clauses of the program apply: `print` is open
// (atmos-threads, 2026-12-13), and a function that calls it is not frozen.
static AStatus std_print (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return print_x(0, argc, argv);
}

// raw.print(...): the same, by the native `raw.to.string`, with no clause
// of the program: frozen, it may be called from a frozen function.
static AStatus raw_print (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return print_x(1, argc, argv);
}

// type(v): the name of the type as a tag.
static AStatus std_type (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_tagz(a_typename_sub(arg(argc,argv,0))));
    return A_OK;
}

// tag(v): the tag of a value, or nil (atmos-lang#180); a tag is its own
// tag (atmos#227).
// tag(v, t): changes the tag of a table, a task or a pool to `t`, a
// string or nil; returns `v`.
static AStatus std_tag (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    if (argc < 2) {
        AVal t = (v.type >> 3 == A_TAG >> 3) ? v : a_tagof(v);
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
// to.string(v) always gives a constant string (atmos#92c, data#7): a
// string itself if it is a constant, else a constant copy (also of a
// frozen one, which data.unfreeze may give back); a tag its constant
// text; any other value a new constant string. The default clause of the open `to.string`
// writes the elements of a table by the open `to.string` (raw 0); the
// native `raw.to.string` writes them natively too (raw 1).
static AStatus tostring_x (int raw, int argc, AVal* argv) {
    AVal v = arg(argc,argv,0);
    AVal s;
    if (v.type >> 3 == A_TAG >> 3 && a_truthy(arg(argc,argv,1))) {
        // to.string(t, true): the name of the tag `t`, with no colon
        // (atmos#82a)
        s = a_bytes(A_TAG_OF(v)->s, A_TAG_OF(v)->len);
    } else if (v.type==A_BYTES && A_BYTES_OF(v)->frozen!=A_CONST) {
        if (a_is_fin(v)) {
            return a_err_fin(v);
        }
        s = a_bytes(A_BYTES_OF(v)->s, A_BYTES_OF(v)->len);
    } else {
        AStatus st = raw ? a_deepstring_raw(v, &s) : a_deepstring(v, &s);
        if (st != A_OK) {
            return st;
        }
    }
    // a constant is not written again: a thread may share it
    if (A_BYTES_OF(s)->frozen != A_CONST) {
        A_BYTES_OF(s)->frozen = A_CONST;
    }
    a_push(s);
    return A_OK;
}

static AStatus std_tostring (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return tostring_x(0, argc, argv);
}

static AStatus raw_tostring (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return tostring_x(1, argc, argv);
}

// `v` as a string by the native `raw.to.string`, with no clause of the
// program at any depth (owned).
AStatus a_tostring_raw (AVal v, AVal* out) {
    if (v.type==A_BYTES && a_is_fin(v)) {
        return a_err_fin(v);
    }
    return a_deepstring_raw(v, out);
}

static AStatus std_tonumber (AFunc* self, int argc, AVal* argv);

// to.number(v, t): with a target `t` (atmos-libs#164c), the number of
// `v` as `:number.integer` (the integer equal to it, or nil if it is
// not exact or does not fit the build's integer, as Lua's
// math.tointeger) or as `:number.float` (the float equal to it);
// `:number` leaves it as it is. Out of line: `to.number(v)` pays one
// test.
static __attribute__((noinline)) AStatus tonumber_to (AFunc* self, AVal* argv) {
    const char* s = (argv[1].type >> 3 == A_TAG >> 3) ? A_BYTES_OF(argv[1])->s : "";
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
        if (top->type == A_NUMBER_FLOAT) {
            AVal x = a_numi(top->u.n);
            *top = (x.type == A_NUMBER_INTEGER) ? x : a_nil();
        }
    } else if (top->type == A_NUMBER_INTEGER) {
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
    if (v.type >> 3 == A_SLICE >> 3 && A_SLICE_IS_BYTES(v)) {
        // the parse of C needs a NUL at the end: its bytes with one
        // (atmos-slices#118b)
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal c = a_bytes(A_BYTES_OF(A_SLICE_BASE(v))->s + A_SLICE_OFF(v), a_slice_len(v));
        AStatus st = std_tonumber(self, 1, &c);
        a_dec(c);
        return st;
    }
    if (a_isnum(v)) {
        a_push(v);
        return A_OK;
    }
    if (v.type != A_BYTES) {
        a_push(a_nil());
        return A_OK;
    }
    const char* s = A_BYTES_OF(v)->s;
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
    ok = ok && (size_t)(end - A_BYTES_OF(v)->s) == A_BYTES_OF(v)->len;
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

// The collection of a function of `iter`: what `loop ... in` walks,
// but `nil`, which `a_next` walks. Its members are `v, k`: in a table or a pool, the value and
// its key; over a number `n`, `v` goes from `0` to `n-1` and `k` is
// `nil`; over two numbers `a, b`, from `a` up to `b` excluded, as the
// range of a loop, and over three, `a, b, s`, by the step `s`; over a function, the first and second values of each
// call, until it gives `nil`.
typedef struct {
    AVal xs, lim, step;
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
    if (c->xs.type!=A_TABLE && c->xs.type >> 3 != A_SLICE >> 3 && c->xs.type!=A_TASKS && c->xs.type!=A_BYTES && c->xs.type!=A_FUNCTION && !a_isnum(c->xs)) {
        return a_error("invalid argument to '%s' : expected table, tasks, string, number or function : got %s",
            name, a_typename(c->xs));
    }
    return A_OK;
}

// The members of `xs` in the order of its walk, keys ignored, for `a <++ b`
// and `a ++> b` (atmos#131a): each one owned, in a new array. They are all
// read before the first store, so that `xs` may be the side that changes.
void atm_members_free (AVal* vs, size_t n) {
    for (size_t i=0; i<n; i++) {
        a_dec(vs[i]);
    }
    free(vs);
}

AStatus atm_members (const char* op, AVal xs, AVal** vs, size_t* n) {
    *vs = NULL;
    *n  = 0;
    if (xs.type!=A_TABLE && xs.type >> 3 != A_SLICE >> 3 && xs.type!=A_TASKS &&
        xs.type!=A_BYTES && xs.type!=A_FUNCTION && !a_isnum(xs))
    {
        return a_error("invalid operation '%s' : expected iterable : got %s",
            op, a_typename(xs));
    }
    size_t cap = (xs.type == A_TABLE) ? (size_t) A_TABLE_OF(xs)->an + 8 : 8;
    AVal* out = malloc(cap * sizeof(AVal));
    size_t i = 0;
    AStatus st = A_OK;
    if (xs.type == A_TABLE) {
        // its values in the order of a_next, with no walk
        if (a_is_fin(xs)) {
            free(out);
            return a_err_fin(xs);
        }
        ATab* t = A_TABLE_OF(xs);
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
    } else {
        AVal pos=a_nil(), k=a_nil(), v=a_nil();
        while (1) {
            st = a_next(xs, a_nil(), a_nil(), &pos, &k, &v);
            if (st!=A_OK || k.type==A_NIL) {
                break;
            }
            if (i == cap) {
                cap = 2*cap;
                out = realloc(out, cap * sizeof(AVal));
            }
            AVal x = a_member(xs, k, v);
            a_inc(x);
            out[i++] = x;
        }
        a_clr(&k);
        a_clr(&v);
        a_clr(&pos);
    }
    if (st != A_OK) {
        atm_members_free(out, i);
        return st;
    }
    *vs = out;
    *n  = i;
    return A_OK;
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
    if (dst.type!=A_NIL && dst.type!=A_TABLE) {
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
            st = a_setindex(t, a_int(n++), a_member(c.xs, k, v));
        } else {
            if (c.xs.type==A_FUNCTION && v.type==A_NIL) {
                // an iterator gives a key and a value (atmos-iter#94)
                st = a_error("invalid argument to 'to.table' : expected a key and a value");
                break;
            }
            // a step of a pool or a number is a key of itself
            st = a_setindex(t, k, a_elem(k, v));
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
        ATab* d = A_TABLE_OF(t);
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
                if (a_tab_get(A_TABLE_OF(seen), k2).type == A_NIL) {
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
        AVal x = a_member(c.xs, k, v);
        int64_t b;
        if (!a_isnum(x) || !a_toint(x,&b) || b<0 || b>255) {
            st = a_error("invalid argument to 'to.bytes' : expected byte : got %s",
                a_typename(x));
            break;
        }
        char ch = (char) b;
        a_str_add(A_BYTES_OF(ret), &ch, 1);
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

// The tag of any text by its 64-bit FNV-1a, `:h` + 16 hex digits
// (atmos#174): a plain name, fixed across runs, builds and platforms.
static AVal tag_hash (const char* s, size_t n) {
    char b[18];
    snprintf(b, sizeof(b), "h%016llx", (unsigned long long) a_hash64(s, n));
    return a_tagn(b, 17);
}

// to.tag(s): the tag written in the string `s`, with its colon, as
// `to.string` writes it: `":x"`, `":a.b"`.
// to.tag(s, :name): the tag whose name is `s`, with no colon: letters,
// digits, `_` and `.` only.
// to.tag(s, :hash): the tag of any text, by its hash (atmos#174).
// An empty `s` is an error (env-iup#31), as any other argument
// (atmos#82c).
static AStatus std_to_tag (AFunc* self, int argc, AVal* argv) {
    (void) self;
#ifdef ATM_THREAD
    // a thread makes no tag (atmos-threads#8.2)
    if (a_thr != NULL) {
        return a_error("invalid thread : 'xto.tag' : a thread makes no tag");
    }
#endif
    AVal v = arg(argc, argv, 0);
    if (v.type!=A_BYTES && !(v.type >> 3 == A_SLICE >> 3 && A_SLICE_IS_BYTES(v))) {
        return a_error("invalid argument to 'to.tag' : expected bytes : got %s",
            (v.type >> 3 == A_SLICE >> 3) ? a_typename_sub(v) : a_typename(v));
    }
    // bytes, or a slice of bytes in place (atmos-slices#118b)
    const char* s;
    int64_t len;
    if (arg_text(argc, argv, 0, "to.tag", &s, &len) != A_OK) {
        return A_ERROR;
    }
    AVal m = arg(argc, argv, 1);
    if (a_truthy(m)) {
        int hash = 0;
        if (m.type >> 3 == A_TAG >> 3 && !strcmp(A_BYTES_OF(m)->s,"hash")) {
            hash = 1;
        } else if (m.type >> 3 != A_TAG >> 3 || strcmp(A_BYTES_OF(m)->s,"name")) {
            return a_error("invalid argument to 'to.tag' : expected :name or :hash");
        }
        if (len == 0) {
            return a_error("invalid argument to 'to.tag' : expected a name");
        }
        if (hash) {
            a_push(tag_hash(s, len));
            return A_OK;
        }
        if (!a_tag_isname(s, len)) {
            return a_error("invalid argument to 'to.tag' : expected a name (letters, digits, _ and .) : for any text, use :hash");
        }
        a_push(a_tagn(s, len));
        return A_OK;
    }
    if (len==0 || s[0]!=':') {
        return a_error("invalid argument to 'to.tag' : expected ':'");
    }
    if (!a_tag_isname(s+1, len-1)) {
        return a_error("invalid argument to 'to.tag' : expected a name after ':' (letters, digits, _ and .)");
    }
    a_push(a_tagn(s+1, len-1));
    return A_OK;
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
    a_push((argv[0].type == A_NUMBER_INTEGER) ? argv[0] : a_numi(up ? A_RF(ceil)(x) : A_RF(floor)(x)));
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
    if (argv[0].type == A_NUMBER_INTEGER) {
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

// math.clamp(v, min, max): `v` limited to [min, max], the value first for
// `x -> math.clamp(lo, hi)`; the chosen one keeps its subtype; an error if
// min > max (atmos#219)
static AStatus math_clamp (AFunc* self, int argc, AVal* argv) {
    (void) self;
    double x = 0;
    for (int i=0; i<3; i++) {
        if (argn(argc, argv, i, "clamp", &x) != A_OK) {
            return A_ERROR;
        }
    }
    if (a_num_cmp(argv[1], argv[2]) == 1) {
        return a_error("invalid argument to 'clamp' : empty interval");
    }
    if (a_num_cmp(argv[0], argv[1]) == -1) {
        a_push(argv[1]);
    } else if (a_num_cmp(argv[0], argv[2]) == 1) {
        a_push(argv[2]);
    } else {
        a_push(argv[0]);
    }
    return A_OK;
}

// bit.and(a, b), bit.or, bit.xor, bit.shl(a, n), bit.shr(a, n),
// bit.not(a) (atmos#214): the bitwise operations, on integers. A direct
// call `bit.and(a, b)` is compiled to the operation itself; these
// functions are its value, `f(bit.and)`.
#define BIT2(name, op)                                                  \
    static AStatus bit_##name (AFunc* self, int argc, AVal* argv) {     \
        (void) self;                                                    \
        AVal d = a_nil();                                               \
        if (a_bit(op, &d, arg(argc,argv,0), arg(argc,argv,1)) != A_OK) { \
            return A_ERROR;                                             \
        }                                                               \
        a_push(d);                                                      \
        return A_OK;                                                    \
    }

BIT2(and, A_BAND)
BIT2(or,  A_BOR)
BIT2(xor, A_BXOR)
BIT2(shl, A_SHL)
BIT2(shr, A_SHR)

static AStatus bit_not (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal d = a_nil();
    if (a_bnot(&d, arg(argc,argv,0)) != A_OK) {
        return A_ERROR;
    }
    a_push(d);
    return A_OK;
}

// The generator of `math.random` and `iter.random` (atmos-iter#62a):
// xorshift32, whose state fits an integer of any build; it is never 0.
uint32_t atm_rng_step (uint32_t x) {
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

// The seed is mixed first (the finalizer of murmur3, over the seed plus
// the golden ratio), so that small seeds (1, 2, 3...) do not start with
// states of few bits, whose first numbers are near 0 (sdl-snxkx finding
// 35)
static uint32_t rng_mix (uint32_t x) {
    x += 0x9E3779B9u;
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return (x == 0) ? 0x9E3779B9u : x;
}

uint32_t atm_rng_seed (double n) {
    return rng_mix((uint32_t) (int64_t) n);
}

// A seed of its own (atmos-libs#37a, #38a), as Lua 5.4 makes one: the
// time, the CPU clock (a tick counter on a board with no clock), the
// address of a local (which varies from run to run on a host with
// address randomization), and a count, so that two seeds of the same
// run differ.
uint32_t atm_rng_auto (void) {
    static A_TLS uint32_t count = 0;
    int local;
    uint64_t t = (uint64_t) time(NULL);
    uint64_t c = (uint64_t) clock();
    uint64_t a = (uint64_t) (uintptr_t) &local;
    uint64_t h = t ^ (c << 20) ^ (a >> 4) ^ ((uint64_t) ++count * 0x9E3779B97F4A7C15ull);
    return rng_mix((uint32_t) (h ^ (h >> 32)));
}

static A_TLS uint32_t RNG = 0x9E3779B9u;

#ifdef ATM_THREAD
// A thread starts from a seed that the program draws from its own state
// when it starts the thread (the author, 2026-12-14): threads draw other
// numbers, and `math.randomseed(n)` in the program repeats them all.
uint32_t atm_rng_fork (void) {
    RNG = atm_rng_step(RNG);
    return rng_mix(RNG);
}

void atm_rng_set (uint32_t x) {
    RNG = x;
}
#endif

// The number of the state `x`: in [0,1) with no bounds, in [0,b) with
// one, in [a,b) with two (atmos-slices#14b).
AStatus atm_rng_num (uint32_t x, const char* f, int argc, AVal* argv, AVal* out) {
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

// math.random(v): an element of the vector `v` (a table 0..n-1, or a slice
// of one), from the same generator (atmos#220); a table with keys of its
// own (a dictionary), bytes and an empty vector are errors. The element
// is borrowed.
static AStatus math_random_vec (AVal v, AVal* out) {
    ATab* t = NULL;
    int64_t off = 0;
    int64_t n = 0;
    if (v.type >> 3 == A_SLICE >> 3) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal b = A_SLICE_BASE(v);
        if (b.type != A_TABLE) {
            return a_error("invalid argument to 'random' : expected number "
                "or vector : got slice of bytes");
        }
        t   = A_TABLE_OF(b);
        off = A_SLICE_OFF(v);
        n   = a_slice_len(v);
    } else {
        if (a_is_fin(v)) {
            return a_err_fin(v);
        }
        t = A_TABLE_OF(v);
        if (t->elive > 0) {
            return a_error("invalid argument to 'random' : expected number "
                "or vector : got dictionary");
        }
        n = t->an;
    }
    if (n <= 0) {
        return a_error("invalid argument to 'random' : empty vector");
    }
    RNG = atm_rng_step(RNG);
    int64_t i = (int64_t) ((RNG / 4294967296.0) * (double) n);
    *out = t->arr[off + i];
    return A_OK;
}

// math.random(): [0,1)
// math.random(n): 0..n-1
// math.random(a, b): a..b-1 (atmos-slices#14b)
// math.random(v): an element of a vector (atmos#220)
// a step of the generator, whose state is kept for you
static AStatus math_random (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (argc>0 && (argv[0].type==A_TABLE || argv[0].type >> 3 == A_SLICE >> 3)) {
        if (argc > 1) {
            return a_error("invalid argument to 'random' : expected a "
                "single vector");
        }
        AVal x;
        if (math_random_vec(argv[0], &x) != A_OK) {
            return A_ERROR;
        }
        // the element is borrowed from the vector (atmos#221)
        a_pushc(x);
        return A_OK;
    }
    if (argc>0 && !a_isnum(argv[0])) {
        return a_error("invalid argument to 'random' : expected number or "
            "vector : got %s", a_typename(argv[0]));
    }
    RNG = atm_rng_step(RNG);
    AVal x;
    if (atm_rng_num(RNG, "random", argc, argv, &x) != A_OK) {
        return A_ERROR;
    }
    a_push(x);
    return A_OK;
}

// math.randomseed(n): the numbers from `n`, the same at each run
// math.randomseed(): from a seed of its own, other at each run
// (atmos-libs#37a); with neither, the numbers start the same at each run
static AStatus math_randomseed (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (arg(argc, argv, 0).type == A_NIL) {
        RNG = atm_rng_auto();
        return A_OK;
    }
    double n = 0;
    if (argn(argc, argv, 0, "randomseed", &n) != A_OK) {
        return A_ERROR;
    }
    RNG = atm_rng_seed(n);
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
    const char* s = A_BYTES_OF(k)->s;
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
    int ret = strcmp(A_BYTES_OF(s1)->s, A_BYTES_OF(s2)->s);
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
static A_TLS XPath* DEEP = NULL;

// A table: its tag, and each field with `to.string`, a string
// between quotes.
// An element of a table as a string: by the open `to.string`, or, raw,
// by the native one.
static inline AStatus deep_elem (int raw, AVal v, AVal* s) {
    return raw ? a_tostring_raw(v, s) : a_tostring_open(v, s);
}

static AStatus deep_table (int raw, Buf* b, AVal v) {
    for (XPath* p=DEEP; p!=NULL; p=p->up) {
        if (p->t == A_TABLE_OF(v)) {
            buf_add(b, "<cycle>", 7);
            return A_OK;
        }
    }
    XPath path = { A_TABLE_OF(v), DEEP, (DEEP == NULL) ? 0 : DEEP->d+1 };
    if (path.d > A_DEEP_MAX) {
        return a_error("invalid string : too deep");
    }
    DEEP = &path;

    // collects the entries
    ATab* t = A_TABLE_OF(v);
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
            // only a number is positional: a tag `:0` is not (atmos#174)
            if (j<nt && a_isnum(es[j].k) && knum(es[j].k,&kn) && kn==i) {
                i++;
            } else if (es[j].k.type == A_BYTES) {
                // a string key between quotes: `.["x"]=`
                char* q = a_dump_text(es[j].k);
                buf_add(b, ".[", 2);
                buf_add(b, q, strlen(q));
                buf_add(b, "]=", 2);
                free(q);
            } else if (es[j].k.type >> 3 == A_TAG >> 3 && A_TAG_OF(es[j].k)->len>0 &&
                       !isdigit((unsigned char)A_TAG_OF(es[j].k)->s[0]) &&
                       a_tag_isname(A_TAG_OF(es[j].k)->s, A_TAG_OF(es[j].k)->len)) {
                // a field: `x=`
                buf_str(b, es[j].k);
                buf_add(b, "=", 1);
            } else if (es[j].k.type >> 3 == A_TAG >> 3) {
                // a tag key that is not a field: `.[:0]=`
                buf_add(b, ".[", 2);
                buf_str(b, a_tag_text(es[j].k));
                buf_add(b, "]=", 2);
            } else if (j >= nt) {
                // any other key: `.[true]=`, `.[[1]]=`
                AVal s;
                st = deep_elem(raw, es[j].k, &s);
                if (st != A_OK) {
                    break;
                }
                buf_add(b, ".[", 2);
                buf_str(b, s);
                buf_add(b, "]=", 2);
                a_dec(s);
            } else {
                // a number out of the sequence: `.[5]=`
                AVal s = a_tostring(es[j].k);
                buf_add(b, ".[", 2);
                buf_str(b, s);
                buf_add(b, "]=", 2);
                a_dec(s);
            }
            if (es[j].v.type >> 3 == A_SLICE >> 3 && A_SLICE_BASE(es[j].v).type==A_BYTES &&
                a_slice_chk(es[j].v)==A_OK) {
                AVal c = a_slice_copy(es[j].v);
                char* q = a_dump_text(c);
                buf_add(b, q, strlen(q));
                free(q);
                a_dec(c);
            } else if (es[j].v.type == A_BYTES) {
                char* q = a_dump_text(es[j].v);
                buf_add(b, q, strlen(q));
                free(q);
            } else {
                AVal s;
                st = deep_elem(raw, es[j].v, &s);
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

// The native `to.string`, deep: a table with its fields, any other value
// as itself (owned); raw, the fields natively too (`raw.to.string`),
// else by the open `to.string` (the default clause of `to.string`).
static AStatus deep_x (int raw, AVal v, AVal* out) {
    // a slice shows as its elements, as the vector of its base
    // (atmos-slices)
    if (v.type >> 3 == A_SLICE >> 3) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal c = a_slice_copy(v);
        AStatus st = deep_x(raw, c, out);
        a_dec(c);
        return st;
    }
    if (v.type != A_TABLE) {
        *out = a_tostring(v);
        return A_OK;
    }
    Buf b = { NULL, 0, 0 };
    AStatus st = deep_table(raw, &b, v);
    if (st == A_OK) {
        *out = buf_val(&b);
    } else {
        free(b.s);
    }
    return st;
}

AStatus a_deepstring (AVal v, AVal* out) {
    return deep_x(0, v, out);
}

AStatus a_deepstring_raw (AVal v, AVal* out) {
    return deep_x(1, v, out);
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
    if (v.type >> 3 == A_SLICE >> 3) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        AVal c = a_slice_copy(v);
        if (c.type == A_BYTES) {
            // already a new string: one copy of the bytes (atmos-slices#121b)
            a_set(dst, c);
            return A_OK;
        }
        AStatus st = copy(dst, c, up);
        a_dec(c);
        return st;
    }
    // a string: a new mutable one (atmos-strings #18b)
    if (v.type == A_BYTES) {
        if (a_is_fin(v)) {
            return a_err_fin(v);
        }
        a_set(dst, a_bytes(A_BYTES_OF(v)->s, A_BYTES_OF(v)->len));
        return A_OK;
    }
    if (v.type != A_TABLE) {
        // the copy is free to go anywhere
        if (a_chk_store(v, 0) != A_OK) {
            return A_ERROR;
        }
        a_cpy(dst, v);
        return A_OK;
    }
    for (CPath* p=up; p!=NULL; p=p->up) {
        if (p->t == A_TABLE_OF(v)) {
            return a_error("invalid copy : unexpected cycle");
        }
    }
    CPath path = { A_TABLE_OF(v), up, (up == NULL) ? 0 : up->d+1 };
    if (path.d > A_DEEP_MAX) {
        return a_error("invalid copy : too deep");
    }
    AVal ret = a_tab();
    uint32_t pos = 0;
    AVal k, x;
    AStatus st = A_OK;
    while (st==A_OK && a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
        AVal c = a_nil();
        st = copy(&c, x, &path);
        if (st == A_OK) {
            st = a_chk_store(k, 0);
        }
        if (st == A_OK) {
            a_tab_set(A_TABLE_OF(ret), k, c);
        }
        a_dec(c);
    }
    if (st == A_OK) {
        A_TABLE_OF(ret)->hdr.tag = A_TABLE_OF(v)->hdr.tag;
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

// data.freeze(v) / data.unfreeze(v) (data#7, data#13, data#16): in place,
// on an exclusive tree; the argument of the call holds one more reference
// to the root, besides its holder, if any. They give `v`.
#define DATA_ARG_RC 1

static AStatus data_freeze (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    AStatus st = a_freeze(v, DATA_ARG_RC);
    if (st == A_OK) {
        a_pushc(v);
    }
    return st;
}

static AStatus data_unfreeze (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    AStatus st = a_unfreeze(v, DATA_ARG_RC);
    if (st == A_OK) {
        a_pushc(v);
    }
    return st;
}

///////////////////////////////////////////////////////////////////////////////
// XIS (atmos-libs#14a): the value first, as in `a ?? b`
///////////////////////////////////////////////////////////////////////////////

// is.deep(a, b)
static AStatus is_deep (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_deep(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

// is.type(v, t)
// is.void(v): the block of `v` ended (atmos-tag#9): `v ?? ::void::`.
static AStatus is_void (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_dead(arg(argc,argv,0))));
    return A_OK;
}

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

// is.under(a, b): `a` is a structural subtype of `b` (atmos-sub S2)
static AStatus is_under (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_under(arg(argc,argv,0), arg(argc,argv,1))));
    return A_OK;
}

// is.over(a, b) = is.under(b, a); the order is partial, so it is not
// the negation of is.under
static AStatus is_over (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_bool(a_is_under(arg(argc,argv,1), arg(argc,argv,0))));
    return A_OK;
}

// is.match(v, x): `v ?? x` (atmos-sub S6)
static AStatus is_match (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int ok = 0;
    if (a_match(&ok, arg(argc,argv,0), arg(argc,argv,1)) != A_OK) {
        return A_ERROR;
    }
    a_push(a_bool(ok));
    return A_OK;
}

// is.order(a, b): `:lt`, `:eq`, `:gt`, or nil (atmos-sub S8)
static AStatus is_order (AFunc* self, int argc, AVal* argv) {
    (void) self;
    a_push(a_order(arg(argc,argv,0), arg(argc,argv,1)));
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
AVal atm_envs[ATM_ENVS_MAX] = { [0 ... ATM_ENVS_MAX-1] = A_NIL_INIT };
int  atm_nenvs = 0;

static AStatus std_env (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal e = arg(argc, argv, 0);
    if (e.type == A_NIL) {
        return A_OK;    // an environment file that registers nothing
    }
    if (e.type != A_TABLE) {
        return a_error("invalid environment : expected table");
    }
    if (atm_nenvs == ATM_ENVS_MAX) {
        return a_error("invalid environment : too many environments");
    }
    AVal k = a_tagz("mode");
    AVal mode = a_tab_get(A_TABLE_OF(e), k);
    a_dec(k);
    int primary = (atm_nenvs == 0);
    const char* want = primary ? "primary" : "secondary";
    AVal kw = a_tagz(want);
    int ok = (mode.type == A_TABLE) && a_truthy(a_tab_get(A_TABLE_OF(mode), kw));
    a_dec(kw);
    if (!ok) {
        return a_error("invalid environment : expected %s mode", want);
    }
    AVal kc = a_tagz("current");
    AVal vc = a_tagz(want);
    a_tab_set(A_TABLE_OF(mode), kc, vc);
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
        AVal f = a_tab_get(A_TABLE_OF(atm_envs[i]), k);
        a_dec(k);
        if (f.type == A_NIL) {
            k = a_tagz("quit");
            f = a_tab_get(A_TABLE_OF(atm_envs[i]), k);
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
    if (v.type != A_BYTES) {
        // a slice of bytes is not text for C (atmos-slices#115a)
        return a_error("invalid argument to '%s' : expected bytes : got %s",
            f, (v.type >> 3 == A_SLICE >> 3) ? a_typename_sub(v) : a_typename(v));
    }
    const char* p;
    if (a_bytes_c(v, &p) != A_OK) {
        return A_ERROR;
    }
    *s = A_BYTES_OF(v);
    return A_OK;
}

AStatus arg_text_x (int argc, AVal* argv, int i, const char* f, const char** s, int64_t* n) {
    AVal v = arg(argc, argv, i);
    if (v.type >> 3 == A_SLICE >> 3 && A_SLICE_IS_BYTES(v)) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        *s = A_BYTES_OF(A_SLICE_BASE(v))->s + A_SLICE_OFF(v);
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
    return f.type==A_FUNCTION && A_FUNCTION_OF(f)->fn==clause_call;
}

int a_clause_is (AVal f) {
    return clause_is(f);
}

// The clauses of an open function, and their number of slots.
static AVal* clause_list (AFunc* g, int* n) {
    ATab* t = A_TABLE_OF(g->caps[1]);
    *n = (int) t->an;
    return t->arr;
}

// A tag as stored (`false`, any value) back to nil.
static AVal clause_tag (AVal t) {
    return (t.type == A_BOOLEAN) ? a_nil() : t;
}

// The tag by which an argument is matched against a tag: itself, if
// a tag, or its tag, if an object (atmos-lang#180). NULL otherwise.
static AStr* clause_argtag (AVal arg) {
    if (arg.type >> 3 == A_TAG >> 3) {
        return A_TAG_OF(arg);
    }
    AVal tag = a_tagof(arg);
    return (tag.type >> 3 == A_TAG >> 3) ? A_TAG_OF(tag) : NULL;
}

// How specific a tag is for an argument, as `arg ?? tag`: 0 if it does
// not match.
static int clause_score (AVal tag, AVal arg, AStr* argtag) {
    if (tag.type == A_NIL) {
        return 1;
    }
    if (tag.type >> 3 != A_TAG >> 3) {
        return a_is(arg, tag) ? 3 : 0;
    }
    AStr* s = A_BYTES_OF(tag);
    if (argtag != NULL) {
        if (s==argtag || (argtag->len > s->len && argtag->s[s->len]=='.' &&
                          !memcmp(s->s, argtag->s, s->len)))
        {
            return 3 + (int) s->len;
        }
    }
    const char* type = a_typename_raw(arg);
    if (type[0]==s->s[0] && !strcmp(type, s->s)) {
        return 2;                   // the name of its type
    }
    return 0;
}

// The tag by which an argument is chosen, for an error message.
static const char* clause_argname (AVal arg) {
    AStr* s = (arg.type == A_TABLE) ? clause_argtag(arg) : NULL;
    return (s != NULL) ? s->s : a_typename(arg);
}

#define CLAUSE_PARS 16

AStatus a_clause_pick (AVal f, int argc, AVal* argv, AVal* out) {
    if (!clause_is(f)) {
        *out = f;
        return A_OK;
    }
    AFunc* g = A_FUNCTION_OF(f);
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
            A_BYTES_OF(g->caps[0])->s, buf);
    }
    *out = l[best];
    return A_OK;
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
    ATab* t = A_TABLE_OF(self->caps[1]);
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
            ids[j] = (a.type >> 3 == A_TAG >> 3) ? A_TAG_CODE(a) :
                     (a.type>=A_TABLE && a.type<=A_TASKS) ? a.u.o->tag : 0;
            ok = (a.type != A_NATIVE_RESOURCE);     // its type name is its kind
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
        g.type = A_FUNCTION;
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
    if (f.type != A_FUNCTION) {
        return a_error("invalid call : expected function : got %s",
            a_typename(f));
    }
    return A_FUNCTION_OF(f)->fn(A_FUNCTION_OF(f), argc, argv);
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
            if ((m >> A_TYPE5(A_NIL)) & 1) {    // a clause names `nil`
                return clause_call_slow(self, argc, argv);
            }
            break;
        }
        AVal a = argv[j];
        // a type some clause names, a tag, a native value (its kind), or
        // an object with a tag
        if (((m >> A_TYPE5(a.type)) & 1) ||
            (a.type>=A_TABLE && a.type<=A_TASKS && a.u.o->tag!=0)) {
            return clause_call_slow(self, argc, argv);
        }
    }
    if (f.type != A_FUNCTION) {
        return a_error("invalid call : expected function : got %s",
            a_typename(f));
    }
    return A_FUNCTION_OF(f)->fn(A_FUNCTION_OF(f), argc, argv);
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
    if (p.type >> 3 != A_TAG >> 3 || t.type >> 3 != A_TAG >> 3) {
        return 0;
    }
    AStr* a = A_BYTES_OF(p);
    AStr* b = A_BYTES_OF(t);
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
    AFunc* g = A_FUNCTION_OF(f);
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
            A_BYTES_OF(g->caps[0])->s);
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
    if (h.type != A_FUNCTION) {
        return a_error("invalid super : expected function : got %s",
            a_typename(h));
    }
    return A_FUNCTION_OF(h)->fn(A_FUNCTION_OF(h), na, args);
}

// A new open function named `name`, with no clauses (owned).
static AVal open_new (AVal name) {
    AVal v = a_func(clause_call, CLAUSE_CAPS);
    AFunc* g = A_FUNCTION_OF(v);
    g->caps[0] = name;
    g->caps[1] = a_tab();           // owned by the function
    g->caps[CLAUSE_N] = a_int(0);
    g->caps[CLAUSE_M] = a_int((((AInt) 1) << A_TYPE5(A_TAG)) | (((AInt) 1) << A_TYPE5(A_NATIVE_RESOURCE)));
    a_inc(g->caps[0]);
    return v;
}

// Adds the clause `f` of tags `tags[0..n)` to the open function `g`.
static AStatus open_add (AVal g, AVal f, int n, AVal* tags) {
    AFunc* fn = A_FUNCTION_OF(g);
    const char* id = A_BYTES_OF(fn->caps[0])->s;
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
    ATab* t0 = A_TABLE_OF(fn->caps[1]);
    if (t0->an==0 && (f.type>=A_TABLE || f.type==A_NATIVE_RESOURCE)) {
        fn->hdr.depth = a_pdepth(f);
        fn->hdr.lin   = f.u.o->lin;
    } else if (a_pdepth(f) > a_pdepth(g)) {
        return a_error("invalid clause : '%s' would outlive what the "
            "clause refers to", id);
    }
    ATab* t = A_TABLE_OF(fn->caps[1]);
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
        if (tags[j].type!=A_NIL && tags[j].type >> 3 != A_TAG >> 3) {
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
        if (tags[j].type >> 3 == A_TAG >> 3) {
            // a bit per whole type (A_TYPE5)
            for (int ty=A_NIL; ty<=A_BOX; ty++) {
                AVal x = a_nil();
                x.type = (AType) ty;
                if (strcmp(a_typename_raw(x), "?") &&
                    !strcmp(a_typename_raw(x), A_BYTES_OF(tags[j])->s)) {
                    m |= ((AInt) 1) << A_TYPE5(ty);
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
    AFunc* g = A_FUNCTION_OF(f);
    AVal v = open_new(g->caps[0]);
    AFunc* h = A_FUNCTION_OF(v);
    h->hdr.depth = g->hdr.depth;
    h->hdr.lin   = g->hdr.lin;
    h->caps[CLAUSE_N] = a_int(-1);  // called once: no cache
    ATab* t = A_TABLE_OF(h->caps[1]);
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
            A_BYTES_OF(g->caps[0])->s);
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
    const char* id = A_BYTES_OF(name)->s;

    // the tag of the function (atmos-lang#180): only the declaration
    // that creates it gives it, another tag is an error
    uint32_t tag = (f.type>=A_TABLE || f.type==A_NATIVE_RESOURCE) ? f.u.o->tag : 0;
    if (cur.type==A_FUNCTION || cur.type==A_TASK) {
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
    } else if (set && (cur.type==A_FUNCTION || cur.type==A_TASK)) {
        g = open_new(name);
        open_add(g, cur, 0, NULL);
    } else if (cur.type==A_FUNCTION || cur.type==A_TASK) {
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
static const char* TO_NAMES[7] = {
    "string", "number", "vector", "table", "tag", "bytes", "stringf"
};

// A new open function `to.<name>`, with the native form of `raw.to` as
// its default clause (owned).
static AVal to_open (AVal rawto, const char* id) {
    AVal key  = a_tagz(id);
    char full[16];
    snprintf(full, sizeof(full), "to.%s", id);
    AVal name = a_bytesz(full);
    AVal g    = open_new(name);
    open_add(g, a_tab_get(A_TABLE_OF(rawto), key), 0, NULL);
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
    field(atm_g_math, "clamp",      math_clamp);
    field(atm_g_math, "random",     math_random);
    field(atm_g_math, "randomseed", math_randomseed);
    konst(atm_g_math, "huge", a_num(INFINITY));
    konst(atm_g_math, "pi",   a_num(3.14159265358979323846));
}

static void mod_bit (void) {
    atm_g_bit = a_tab();
    field(atm_g_bit, "and", bit_and);
    field(atm_g_bit, "or",  bit_or);
    field(atm_g_bit, "xor", bit_xor);
    field(atm_g_bit, "not", bit_not);
    field(atm_g_bit, "shl", bit_shl);
    field(atm_g_bit, "shr", bit_shr);
}

// `iter` (atmos-iter#76, #90): one module, in
// liter.c.
static void mod_iter (void) {
    atm_g_iter = a_tab();
    atm_iter_mod(atm_g_iter);
}

// `to`: `to.string` and `to.number` exist from the start, since `print`
// and the runtime convert by them; the others are born here.
static void mod_to (void) {
    AVal k = a_tagz("to");
    AVal rawto = a_tab_get(A_TABLE_OF(atm_g_raw), k);
    a_dec(k);
    atm_g_to = a_tab();
    for (int i=0; i<7; i++) {
        AVal key = a_tagz(TO_NAMES[i]);
        AVal g;
        if (i == 0) {
            g = atm_g_tostring;
            a_inc(g);
        } else if (i == 1) {
            g = atm_g_tonumber;
            a_inc(g);
        } else if (i == 6) {
            g = atm_g_tostringf;
            a_inc(g);
        } else {
            g = to_open(rawto, TO_NAMES[i]);
        }
        a_tab_set(A_TABLE_OF(atm_g_to), key, g);
        a_dec(g);
        a_dec(key);
    }
}

static void mod_is (void) {
    atm_g_is = a_tab();
    field(atm_g_is, "void", is_void);
    field(atm_g_is, "deep", is_deep);
    field(atm_g_is, "in",   is_in);
    field(atm_g_is, "match", is_match);
    field(atm_g_is, "order", is_order);
    field(atm_g_is, "over", is_over);
    field(atm_g_is, "under", is_under);
    field(atm_g_is, "tag",  is_tag);
    field(atm_g_is, "type", is_type);
}

static void mod_data (void) {
    atm_g_data = a_tab();
    field(atm_g_data, "copy", data_copy);
    field(atm_g_data, "freeze", data_freeze);
    field(atm_g_data, "unfreeze", data_unfreeze);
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
    { "bit",    &atm_g_bit,    mod_bit               },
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
    if (n.type!=A_NUMBER_INTEGER || n.u.i<0 || n.u.i>=MODS_N) {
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
    field(atm_g_raw, "equal", raw_equal);
    field(atm_g_raw, "print", raw_print);
    {
        AVal rawto = a_tab();
        field(rawto, "string", std_tostring);
        field(rawto, "number", std_tonumber);
        field(rawto, "vector", std_vector_of);
        field(rawto, "table",  std_to_table);
        field(rawto, "tag",    std_to_tag);
        field(rawto, "bytes",  std_to_bytes);
        AVal k = a_tagz("to");
        a_tab_set(A_TABLE_OF(atm_g_raw), k, rawto);
        a_dec(k);
        atm_g_tostring = to_open(rawto, "string");
        atm_g_tonumber = to_open(rawto, "number");
        // the default clause of the open `to.string` writes the elements
        // by it; `raw.to.string` is native at every depth (atmos-threads,
        // 2026-12-13)
        field(rawto, "string",  raw_tostring);
        // `to.stringf` and `raw.to.stringf`: the format, in the place of
        // `string.format` (atmos-threads, 2026-12-13)
        field(rawto, "stringf", atm_tostringf);
        atm_g_tostringf = to_open(rawto, "stringf");
        field(rawto, "stringf", atm_raw_tostringf);
        a_freeze_lib(rawto);
        a_dec(rawto);
    }
    atm_g_assert   = a_func(std_assert, 0);
    atm_g_env = a_func(std_env, 0);

    atm_g_G = a_tab();
    atm_tag_todo = a_tagz("todo");
    atm_tag_iter[A_ITER_SOURCE] = a_tagz("iter.source");
    atm_tag_iter[A_ITER_PIPE]   = a_tagz("iter.pipe");
    atm_tag_iter[A_ITER_SINK]   = a_tagz("iter.pipe.sink");

    atm_lib_slice_init();
    atm_lib_ev_init();
    atm_lib_thread_init();

    // the values of the runtime are owned by it
    a_own(atm_g_print);
    a_own(atm_g_type);
    a_own(atm_g_tag);
    a_own(atm_g_import);
    a_own(atm_g_tostring);
    a_own(atm_g_tonumber);
    a_own(atm_g_tostringf);
    a_own(atm_g_assert);
    a_own(atm_g_open);
    a_own(atm_g_raw);
    a_own(atm_g_super);
    a_own(atm_g_super_task);
    a_own(atm_g_env);
    a_own(atm_g_G);
    a_own(atm_tag_todo);
    for (int i=0; i<A_ITER_N; i++) {
        a_own(atm_tag_iter[i]);
    }

    // the functions of the runtime that reach no mutable global are
    // closed (atmos-const#8a); `next`, `to.*`, `print` (which calls the
    // open `to.string`, atmos-threads 2026-12-13) and the clauses are open
    A_FUNCTION_OF(atm_g_type)->closed   = 1;
    A_FUNCTION_OF(atm_g_tag)->closed    = 1;
    A_FUNCTION_OF(atm_g_assert)->closed = 1;
    A_FUNCTION_OF(atm_g_import)->closed = 1;

    // `raw` is frozen (atmos-const#3a), as the standard modules; `_G` is
    // the table of the program
    a_freeze_lib(atm_g_raw);
#ifdef ATM_THREAD
    // with threads, every module is built here, by the program, before
    // any thread: built at its first `import`, it could be built by a
    // thread, as its own (atmos-threads)
    for (int i=0; i<MODS_N; i++) {
        (void) atm_std_mod(i);
    }
#endif
}

void atm_std_quit (void) {
    a_clr(&atm_g_print);
    a_clr(&atm_g_type);
    a_clr(&atm_g_tag);
    a_clr(&atm_g_import);
    a_clr(&atm_g_tostring);
    a_clr(&atm_g_tonumber);
    a_clr(&atm_g_tostringf);
    a_clr(&atm_g_assert);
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
    a_clr(&atm_tag_todo);
    for (int i=0; i<A_ITER_N; i++) {
        a_clr(&atm_tag_iter[i]);
    }
    a_typename_quit();
    for (int i=0; i<MODS_N; i++) {
        a_clr(MODS[i].val);
    }
    atm_lib_thread_quit();
    atm_lib_ev_quit();
    atm_lib_slice_quit();
}
