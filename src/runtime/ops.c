// Structural operations: ++ ?? and the module `is`.

#include <stdlib.h>
#include <string.h>

#include "atmos.h"

// is.type(v, t): `t` is the type of `v`, or a dot prefix of it
// (`:xtask` of `xtask.done`, `:number` of `number.integer`, `:dead` of
// `dead.table`).
int a_is_type (AVal v, AVal t) {
    if (t.type >> 3 != A_TAG >> 3) {
        return 0;
    }
    // a type has a code apart (its first two groups zero): any other tag
    // stops here
    uint32_t j = A_TAG_CODE(t);
    if (j==0 || j>=256) {
        return 0;
    }
    return a_tag_under_i(v.type, j);
}

// is.tag(v, t): `v` has a tag, and `t` is it or a dot prefix of it.
int a_is_tag (AVal v, AVal t) {
    if (t.type >> 3 != A_TAG >> 3) {
        return 0;
    }
    if (v.type == A_TABLE) {
        // the common case, with no call: the index of its tag
        return v.u.o->tag!=0 && a_tag_under_i(v.u.o->tag, A_TAG_CODE(t));
    }
    // a tag is its own tag, as `tag(v)` gives (atmos#227)
    AVal tag = (v.type >> 3 == A_TAG >> 3) ? v : a_tagof(v);
    return (tag.type != A_NIL) && a_tag_under(tag, t);
}

// CYCLES (atmos-libs#27): is.deep and is.sub pass down the pairs of
// tables they are comparing on the current path. A pair met again on its
// own path is a cycle: it holds, and any difference shows elsewhere on
// the walk.
typedef struct Pair {
    ATab* a;
    ATab* b;
    struct Pair* up;
    int   d;        // depth, bounded by A_DEEP_MAX (review D-L5)
} Pair;

// A pair one level down: past A_DEEP_MAX, the program stops, as on a
// stack overflow (`??` and is.deep have no error to give).
static Pair pair_down (ATab* a, ATab* b, Pair* up) {
    Pair p = { a, b, up, (up == NULL) ? 0 : up->d+1 };
    if (p.d > A_DEEP_MAX) {
        a_stk_overflow();
    }
    return p;
}

static int on_path (Pair* path, ATab* a, ATab* b) {
    for (Pair* p=path; p!=NULL; p=p->up) {
        if (p->a==a && p->b==b) {
            return 1;
        }
    }
    return 0;
}

// A slice is compared by its elements, as the vector of its base
// (atmos-slices): `f` runs on copies of the slices among `a` and `b`. A
// slice of a dead base matches nothing but itself.
static int by_copy (int (*f)(AVal,AVal,Pair*), AVal a, AVal b, Pair* up) {
    if ((a.type >> 3 == A_SLICE >> 3 && a_is_dead_i(a)) ||
        (b.type >> 3 == A_SLICE >> 3 && a_is_dead_i(b))) {
        return 0;
    }
    AVal x = (a.type >> 3 == A_SLICE >> 3) ? a_slice_copy(a) : a;
    AVal y = (b.type >> 3 == A_SLICE >> 3) ? a_slice_copy(b) : b;
    int r = f(x, y, up);
    if (a.type >> 3 == A_SLICE >> 3) {
        a_dec(x);
    }
    if (b.type >> 3 == A_SLICE >> 3) {
        a_dec(y);
    }
    return r;
}

static int deep (AVal a, AVal b, Pair* up) {
    if (a_eq(a, b)) {
        return 1;
    } else if (a.type >> 3 == A_SLICE >> 3 || b.type >> 3 == A_SLICE >> 3) {
        return by_copy(deep, a, b, up);
    } else if (a.type==A_BYTES && b.type==A_BYTES) {
        return a_str_eq(a, b);
    } else if (a.type!=A_TABLE || b.type!=A_TABLE) {
        return 0;
    }
    ATab* ta = A_TABLE_OF(a);
    ATab* tb = A_TABLE_OF(b);
    if (on_path(up, ta, tb)) {
        return 1;
    }
    if (!a_eq(a_tag_str(ta->hdr.tag), a_tag_str(tb->hdr.tag))) {
        return 0;
    }
    Pair path = pair_down(ta, tb, up);
    uint32_t pos = 0;
    AVal k, v;
    while (a_tab_next(ta, &pos, &k, &v)) {
        if (!deep(v, a_tab_get(tb, k), &path)) {
            return 0;
        }
    }
    pos = 0;
    while (a_tab_next(tb, &pos, &k, &v)) {
        if (a_tab_get(ta, k).type == A_NIL) {
            return 0;
        }
    }
    return 1;
}

// is.deep(a, b): the same value, or the same type and: strings with the
// same bytes; tables with the same tag and the same fields, each deep.
int a_deep (AVal a, AVal b) {
    return deep(a, b, NULL);
}

static int sub (AVal a, AVal b, Pair* up) {
    if (a_eq(a, b)) {
        return 1;
    } else if (a.type >> 3 == A_SLICE >> 3 || b.type >> 3 == A_SLICE >> 3) {
        return by_copy(sub, a, b, up);
    } else if (a.type != b.type) {
        return 0;
    } else if (a.type >> 3 == A_TAG >> 3) {
        return a_tag_under(a, b);
    } else if (a.type == A_BYTES) {
        // equal contents, no prefix (atmos-sub S3)
        return a_str_eq(a, b);
    } else if (a.type == A_TABLE) {
        ATab* ta = A_TABLE_OF(a);
        ATab* tb = A_TABLE_OF(b);
        if (on_path(up, ta, tb)) {
            return 1;
        }
        AVal bt = a_tag_str(tb->hdr.tag);
        if (bt.type!=A_NIL && !a_is_tag(a, bt)) {
            return 0;
        }
        Pair path = pair_down(ta, tb, up);
        uint32_t pos = 0;
        AVal k, v;
        while (a_tab_next(tb, &pos, &k, &v)) {
            if (!sub(a_tab_get(ta, k), v, &path)) {
                return 0;
            }
        }
        return 1;
    } else {
        return 0;
    }
}

// is.under(a, b): `a` is a structural subtype of `b` (atmos-sub S2, S3).
// `a == b`, or the same type and: tags, `a <= b`; bytes, equal contents;
// tables, `b` has no tag or `is.tag(a, tag(b))`, and every field `k=v` of
// `b` has `is.under(a@k, v)`.
int a_is_under (AVal a, AVal b) {
    return sub(a, b, NULL);
}

// a ?? b: is.type(a, b) || is.tag(a, b) || is.under(a, b)
int a_is (AVal v, AVal x) {
    if (x.type >> 3 == A_TAG >> 3) {
        // the same, with no tests that cannot hold: a tag is its own tag
        // (atmos#227), and only a tag is a subtype of a tag (atmos#98)
        if (v.type >> 3 == A_TAG >> 3) {
            return a_tag_under(v, x) || a_is_type(v, x);
        }
        return a_is_tag(v, x) || a_is_type(v, x);
    }
    return a_is_type(v, x) || a_is_tag(v, x) || a_is_under(v, x);
}

// `v ?? x` where `x` is no literal tag: a goto tag tests the label of a
// task (atmos#231 G1, G10), and a path is an error. `op` names it in the
// errors.
static AStatus match (int* ok, AVal v, AVal x, const char* op) {
    AStr* xs = (x.type >> 3 == A_TAG >> 3) ? A_TAG_OF(x) : NULL;
    if (xs!=NULL && xs->len==8 && !memcmp(xs->s,"::void::",8)) {
        // the state of any value, reserved as `::done::` (atmos-tag#9;
        // `::dead::` before 2026-12-20)
        *ok = a_is_dead(v);
    } else if (A_GTAG_IS(x)) {
        if (a_task_at(v, x, op, ok) != A_OK) {
            return A_ERROR;
        }
    } else if (x.type==A_TABLE && A_TABLE_OF(x)->an==2 &&
               A_GTAG_IS(A_TABLE_OF(x)->arr[0]))
    {
        return a_error("invalid %s : unexpected path : use data.at", op);
    } else {
        *ok = a_is(v, x);
    }
    return A_OK;
}

// is.match(v, x): the function of `??` (atmos-sub S6)
AStatus a_match (int* ok, AVal v, AVal x) {
    return match(ok, v, x, "??");
}

AStatus a_isop (AVal* dst, AVal v, AVal x, int neg) {
    int ok;
    if (match(&ok, v, x, neg ? "!?" : "??") != A_OK) {
        return A_ERROR;
    }
    a_set(dst, a_bool(neg ? !ok : ok));
    return A_OK;
}

// The bytes of a text, a string or a slice of one.
static int text (AVal v, const char** s, int64_t* n) {
    if (v.type == A_BYTES) {
        *s = A_BYTES_OF(v)->s;
        *n = A_BYTES_OF(v)->len;
        return 1;
    }
    if (A_SLICE_IS_BYTES(v) && a_slice_chk(v)==A_OK) {
        *s = A_BYTES_OF(A_SLICE_BASE(v))->s + A_SLICE_OFF(v);
        *n = a_slice_len(v);
        return 1;
    }
    return 0;
}

// is.order(a, b): `:lt`, `:eq`, `:gt`, or nil when the two are not
// comparable (atmos-sub S8). is.deep is `:eq`; numbers by `<`; texts byte
// by byte, a prefix first; tags by `<` (dot prefix); tables by
// is.under.
AVal a_order (AVal a, AVal b) {
    int c = 2;      // 2: not comparable
    const char *x, *y;
    int64_t nx, ny;
    if (a_deep(a, b)) {
        c = 0;
    } else if (a_isnum(a) && a_isnum(b)) {
        c = a_num_cmp(a, b);
    } else if (text(a, &x, &nx) && text(b, &y, &ny)) {
        int64_t n = (nx < ny) ? nx : ny;
        c = memcmp(x, y, (size_t)n);
        c = (c < 0) ? -1 : (c > 0) ? 1 : (nx > ny) - (nx < ny);
    } else if (a.type >> 3 == A_TAG >> 3 && b.type >> 3 == A_TAG >> 3) {
        c = a_tag_under(a, b) ? -1 : a_tag_under(b, a) ? 1 : 2;
    } else if (a.type==A_TABLE && b.type==A_TABLE) {
        c = a_is_under(a, b) ? -1 : a_is_under(b, a) ? 1 : 2;
    }
    switch (c) {
        case -1: return a_tagz("lt");
        case  0: return a_tagz("eq");
        case  1: return a_tagz("gt");
        default: return a_nil();
    }
}

AStatus a_in (AVal* dst, AVal v, AVal t) {
    int ret = 0;
    if (t.type == A_TASKS) {
        // the tasks of a pool
        AVal x = a_tasks_tab(t);
        AStatus st = a_in(dst, v, x);
        a_dec(x);
        return st;
    }
    if (t.type == A_TABLE) {
        // any value, or any non-numeric key
        uint32_t pos = 0;
        AVal k, x;
        while (!ret && a_tab_next(A_TABLE_OF(t), &pos, &k, &x)) {
            // `v ?? x` for some value, or non-numeric key (atmos-sub S7)
            if (a_match(&ret, v, x) != A_OK) {
                return A_ERROR;
            }
            if (!ret && !a_isnum(k) && a_match(&ret, v, k) != A_OK) {
                return A_ERROR;
            }
        }
    } else if (a_isnum(t)) {
        // an integer in the range 0..t-1
        int64_t i;
        ret = a_isnum(v) && a_toint(v,&i) && i>=0 && a_num_cmp(v,t)==-1;
    } else {
        return a_error("invalid argument to 'in' : unexpected %s",
            a_typename(t));
    }
    a_set(dst, a_bool(ret));
    return A_OK;
}

// A string with a number: no conversion (atmos-strings #16b); a byte is
// appended in place (atmos#103a).
static AStatus err_cat_num_op (const char* op) {
    return a_error("invalid operation '%s' : unexpected number : "
                   "use `set s[+] = c` to append a byte", op);
}
static AStatus err_cat_num (void) {
    return err_cat_num_op("++");
}

// Two strings: a new mutable string (atmos-strings #2b).
static AStatus cat_str (AVal* dst, AVal a, AVal b) {
    AStr* x = A_BYTES_OF(a);
    AStr* y = A_BYTES_OF(b);
    AVal ret = a_bytes(x->s, x->len);
    a_str_add(A_BYTES_OF(ret), y->s, y->len);
    a_set(dst, ret);
    return A_OK;
}

// The tag of `a ++ b` (atmos-oo#16a): the same tag, or the one of the
// operand that has a tag; two different tags are an error.
static AStatus cat_tag (uint32_t ta, uint32_t tb, uint32_t* tag) {
    if (ta!=0 && tb!=0 && ta!=tb) {
        return a_error("invalid operation '++' : different tags :%s and :%s",
            A_BYTES_OF(a_tag_str(ta))->s, A_BYTES_OF(a_tag_str(tb))->s);
    }
    *tag = (tb != 0) ? tb : ta;
    return A_OK;
}

AStatus a_cat (AVal* dst, AVal a, AVal b) {
    // a slice concatenates as a copy of its elements (atmos-slices)
    if (a.type >> 3 == A_SLICE >> 3 || b.type >> 3 == A_SLICE >> 3) {
        if ((a.type >> 3 == A_SLICE >> 3 && a_slice_chk(a)!=A_OK) ||
            (b.type >> 3 == A_SLICE >> 3 && a_slice_chk(b)!=A_OK))
        {
            return A_ERROR;
        }
        AVal x = (a.type >> 3 == A_SLICE >> 3) ? a_slice_copy(a) : a;
        AVal y = (b.type >> 3 == A_SLICE >> 3) ? a_slice_copy(b) : b;
        AStatus st = a_cat(dst, x, y);
        if (a.type >> 3 == A_SLICE >> 3) {
            a_dec(x);
        }
        if (b.type >> 3 == A_SLICE >> 3) {
            a_dec(y);
        }
        return st;
    }
    // a pool concatenates as the vector of its tasks
    if (a.type==A_TASKS || b.type==A_TASKS) {
        AVal x = (a.type == A_TASKS) ? a_tasks_tab(a) : a;
        AVal y = (b.type == A_TASKS) ? a_tasks_tab(b) : b;
        AStatus st = a_cat(dst, x, y);
        if (a.type == A_TASKS) {
            a_dec(x);
        }
        if (b.type == A_TASKS) {
            a_dec(y);
        }
        return st;
    }
    // a string only with a string: a number is not turned into text, and
    // a byte is appended by `set s@+ = b` (atmos-strings #16b)
    if (a.type==A_BYTES && b.type==A_BYTES) {
        if (a_is_fin(a)) {
            return a_err_fin(a);
        }
        if (a_is_fin(b)) {
            return a_err_fin(b);
        }
        return cat_str(dst, a, b);
    }
    if (a.type!=A_TABLE || b.type!=A_TABLE) {
        int ok_a = (a.type==A_TABLE || (a.type==A_BYTES && b.type!=A_TABLE));
        AVal x = ok_a ? b : a;
        if ((a.type==A_BYTES || b.type==A_BYTES) && a_isnum(x)) {
            return err_cat_num();
        }
        return a_error("invalid operation '++' : unexpected %s",
            a_typename(x));
    }

    uint32_t tag;
    if (cat_tag(a.u.o->tag, b.u.o->tag, &tag) != A_OK) {
        return A_ERROR;
    }
    // the result is an unpinned table, born with what the operands hold
    AVal ret = a_tab();
    ATab* t = A_TABLE_OF(ret);
    uint32_t pos = 0;
    AVal k, v;
    while (a_tab_next(A_TABLE_OF(a), &pos, &k, &v)) {
        a_born(ret, k);
        a_born(ret, v);
        a_tab_set(t, k, v);
    }
    t->hdr.tag = tag;
    // keys 0,1,... of `b` in sequence are appended
    int64_t n = 0;
    pos = 0;
    while (a_tab_next(A_TABLE_OF(b), &pos, &k, &v)) {
        a_born(ret, k);
        a_born(ret, v);
        if (k.type==A_NUMBER_INTEGER && k.u.i==n) {
            a_tab_set(t, a_int(t->an), v);
            n++;
        } else {
            a_tab_set(t, k, v);
        }
    }
    a_set(dst, ret);
    return A_OK;
}

// set a ++= b, with `a` a table: the entries of `b` go into `a` itself,
// as `++` would put them (the keys 0,1,... of `b` in sequence after the
// last index of `a`, the other keys over those of `a`, the tag of `b` if
// any; two different tags an error), each one stored as by
// `set a@k = v`, with its checks. The entries of `b` are read before the
// first store.
// `set a ++= b` with a slice as `b`: its elements, as a copy (atmos-slices).
static AStatus cat_set_slice (AVal a, AVal b) {
    if (a_slice_chk(b) != A_OK) {
        return A_ERROR;
    }
    AVal y = a_slice_copy(b);
    AStatus st = a_cat_set(a, y);
    a_dec(y);
    return st;
}

AStatus a_cat_set (AVal a, AVal b) {
    // a string: the bytes of `b` appended in place
    if (a.type == A_BYTES) {
        if (a_isnum(b)) {
            return err_cat_num();
        }
        if (b.type != A_BYTES) {
            if (b.type >> 3 == A_SLICE >> 3) {
                return cat_set_slice(a, b);
            }
            return a_error("invalid operation '++' : unexpected %s",
                a_typename(b));
        }
        if (a_is_fin(a)) {
            return a_err_fin(a);
        }
        if (a_is_fin(b)) {
            return a_err_fin(b);
        }
        if (a_str_frozen(a)) {
            return a_err_frozen_str(a);
        }
        a_str_add(A_BYTES_OF(a), A_BYTES_OF(b)->s, A_BYTES_OF(b)->len);
        return A_OK;
    }
    if (b.type == A_TASKS) {
        AVal y = a_tasks_tab(b);
        AStatus st = a_cat_set(a, y);
        a_dec(y);
        return st;
    }
    if (a.type >> 3 == A_SLICE >> 3) {
        return a_error("invalid operation '++' : a slice does not grow");
    }
    if (b.type >> 3 == A_SLICE >> 3) {
        return cat_set_slice(a, b);
    }
    if (b.type != A_TABLE) {
        return a_error("invalid operation '++' : unexpected %s",
            a_typename(b));
    }
    if (a_is_fin(b)) {
        return a_err_fin(b);
    }
    ATab* tb = A_TABLE_OF(b);
    if (a.type == A_TABLE) {
        uint32_t tg;
        if (cat_tag(A_TABLE_OF(a)->hdr.tag, tb->hdr.tag, &tg) != A_OK) {
            return A_ERROR;
        }
    }
    uint32_t pos = 0;
    AVal k, v;
    size_t n = 0;
    while (a_tab_next(tb, &pos, &k, &v)) {
        n++;
    }
    AVal* es = malloc((2*n + 1) * sizeof(AVal));
    size_t i = 0;
    pos = 0;
    while (i<n && a_tab_next(tb, &pos, &k, &v)) {
        a_inc(k);
        a_inc(v);
        es[2*i]   = k;
        es[2*i+1] = v;
        i++;
    }
    n = i;
    uint32_t tag = tb->hdr.tag;
    AStatus st = A_OK;
    int64_t seq = 0;
    for (i=0; i<n && st==A_OK; i++) {
        AVal x = es[2*i];
        AVal y = es[2*i+1];
        if (x.type==A_NUMBER_INTEGER && x.u.i==seq) {
            st = a_setindex(a, a_int(A_TABLE_OF(a)->an), y);
            seq++;
        } else {
            st = a_setindex(a, x, y);
        }
    }
    if (st==A_OK && tag!=0) {
        A_TABLE_OF(a)->hdr.tag = tag;
    }
    for (i=0; i<n; i++) {
        a_dec(es[2*i]);
        a_dec(es[2*i+1]);
    }
    free(es);
    return st;
}

///////////////////////////////////////////////////////////////////////////////
// CONCATENATION IN PLACE: a <++ b, a ++> b (atmos#131a)
///////////////////////////////////////////////////////////////////////////////

// The other side may not be a number, though a number is iterable (0 to
// n-1): `t <++ 3` would read as appending 3, and `s <++ 65` as the byte A
// (atmos#131b).
static AStatus cat_num (const char* op, AVal dst) {
    if (dst.type == A_BYTES) {
        return err_cat_num_op(op);
    }
    return a_error("invalid operation '%s' : unexpected number : use "
        "`set t[+] = v` to append a value, or `to.vector(n)` for 0 to n-1", op);
}

// The side that changes: a mutable table, or mutable bytes.
static AStatus cat_dst (const char* op, AVal x) {
    if (x.type >> 3 == A_SLICE >> 3) {
        return a_error("invalid operation '%s' : a slice does not grow", op);
    }
    if (x.type!=A_TABLE && x.type!=A_BYTES) {
        return a_error("invalid operation '%s' : expected table or bytes : got %s",
            op, a_typename(x));
    }
    if (a_is_fin(x)) {
        return a_err_fin(x);
    }
    if (x.type == A_BYTES) {
        return a_str_frozen(x) ? a_err_frozen_str(x) : A_OK;
    }
    return A_TABLE_OF(x)->frozen ? a_err_frozen(x) : A_OK;
}

// The bytes of the members, for bytes that change: a string gives its
// bytes, an integer from 0 to 255 is one byte. In a new string (owned).
static AStatus cat_bytes (const char* op, AVal* ms, size_t n, AVal* ret) {
    AVal buf = a_bytes("", 0);
    AStr* b = A_BYTES_OF(buf);
    for (size_t i=0; i<n; i++) {
        AVal m = ms[i];
        AVal c = m;
        if (m.type >> 3 == A_SLICE >> 3) {
            if (a_slice_chk(m) != A_OK) {
                a_dec(buf);
                return A_ERROR;
            }
            c = a_slice_copy(m);
        }
        if (c.type == A_BYTES) {
            // only a member itself may be gone: a copy of a slice is new
            if (a_is_fin(c)) {
                a_dec(buf);
                return a_err_fin(c);
            }
            a_str_add(b, A_BYTES_OF(c)->s, A_BYTES_OF(c)->len);
        } else if (c.type==A_NUMBER_INTEGER && c.u.i>=0 && c.u.i<=255) {
            char x = (char) c.u.i;
            a_str_add(b, &x, 1);
        } else {
            AStatus st = (c.type == A_NUMBER_INTEGER) ?
                a_error("invalid operation '%s' : expected byte (0 to 255) : got %lld",
                    op, (long long) c.u.i) :
                a_error("invalid operation '%s' : expected bytes or byte : got %s",
                    op, a_typename(c));
            if (m.type >> 3 == A_SLICE >> 3) {
                a_dec(c);
            }
            a_dec(buf);
            return st;
        }
        if (m.type >> 3 == A_SLICE >> 3) {
            a_dec(c);
        }
    }
    *ret = buf;
    return A_OK;
}

// a <++ b: each member of `b`, in order, at the end of `a`, as by
// `set a@+ = v`, with its checks.
AStatus a_cat_in (AVal* dst, AVal a, AVal b) {
    if (cat_dst("<++", a) != A_OK) {
        return A_ERROR;
    }
    // bytes with a string: no walk
    if (a.type==A_BYTES && b.type==A_BYTES) {
        if (a_is_fin(b)) {
            return a_err_fin(b);
        }
        AStr* y = A_BYTES_OF(b);
        if (a.u.o == b.u.o) {
            // grows what it reads: a copy first
            AVal c = a_bytes(y->s, y->len);
            a_str_add(A_BYTES_OF(a), A_BYTES_OF(c)->s, A_BYTES_OF(c)->len);
            a_dec(c);
        } else {
            a_str_add(A_BYTES_OF(a), y->s, y->len);
        }
        a_cpy(dst, a);
        return A_OK;
    }
    if (a_isnum(b)) {
        return cat_num("<++", a);
    }
    AVal* ms;
    size_t n;
    if (atm_members("<++", b, &ms, &n) != A_OK) {
        return A_ERROR;
    }
    AStatus st = A_OK;
    if (a.type == A_BYTES) {
        AVal buf;
        st = cat_bytes("<++", ms, n, &buf);
        if (st == A_OK) {
            a_str_add(A_BYTES_OF(a), A_BYTES_OF(buf)->s, A_BYTES_OF(buf)->len);
            a_dec(buf);
        }
    } else {
        for (size_t i=0; i<n && st==A_OK; i++) {
            st = a_setindex_next(a, ms[i]);
        }
    }
    atm_members_free(ms, n);
    if (st == A_OK) {
        a_cpy(dst, a);
    }
    return st;
}

// a ++> b: the members of `a`, in order, at the start of `b`; the
// vector of `b` moves after them, each position stored as by
// `set b@i = v`, with its checks.
AStatus a_cat_pre (AVal* dst, AVal a, AVal b) {
    if (cat_dst("++>", b) != A_OK) {
        return A_ERROR;
    }
    if (a_isnum(a)) {
        return cat_num("++>", b);
    }
    AVal* ms;
    size_t n;
    if (atm_members("++>", a, &ms, &n) != A_OK) {
        return A_ERROR;
    }
    AStatus st = A_OK;
    if (b.type == A_BYTES) {
        AVal buf;
        st = cat_bytes("++>", ms, n, &buf);
        if (st == A_OK) {
            AStr* x = A_BYTES_OF(b);
            AStr* y = A_BYTES_OF(buf);
            uint32_t len = x->len;
            a_str_add(x, y->s, y->len);
            memmove(x->s + y->len, x->s, len);
            memcpy(x->s, y->s, y->len);
            a_dec(buf);
        }
    } else {
        // the vector of `b`, read before the first store
        ATab* t = A_TABLE_OF(b);
        size_t len = t->an;
        AVal* olds = malloc((len + 1) * sizeof(AVal));
        for (size_t i=0; i<len; i++) {
            olds[i] = t->arr[i];
            a_inc(olds[i]);
        }
        for (size_t i=0; i<n+len && st==A_OK; i++) {
            st = a_setindex(b, a_int((AInt) i), (i < n) ? ms[i] : olds[i-n]);
        }
        for (size_t i=0; i<len; i++) {
            a_dec(olds[i]);
        }
        free(olds);
    }
    atm_members_free(ms, n);
    if (st == A_OK) {
        a_cpy(dst, b);
    }
    return st;
}

// F(): a call with no arguments; a step of `iter` directly (see
// AFunc.step).
static inline AStatus call_iter (AVal it, int base) {
    if (A_FUNCTION_OF(it)->step && it.u.o->pinned!=A_FIN) {
        AFunc* f = A_FUNCTION_OF(it);
        AStatus st = f->fn(f, 0, &a_stk[base]);
        if (st != A_OK) {
            a_settop(base);
        }
        return st;
    }
    return a_call(it, base);
}

// The results of a call at `base`: the first two in `k` and `v`, the
// others moved down to `base`, `*nx` of them.
static void next_rets (int base, AVal* k, AVal* v, int* nx) {
    int n = a_top - base;
    a_set(k, (n > 0) ? a_stk[base]   : a_nil());
    a_set(v, (n > 1) ? a_stk[base+1] : a_nil());
    *nx = (n > 2) ? n-2 : 0;
    for (int j=0; j<*nx; j++) {
        a_stk[base+j] = a_stk[base+2+j];
    }
    a_top = base + *nx;
}

AStatus a_next_x_slow (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v, int* nx) {
    *nx = 0;
    if (it.type == A_FUNCTION) {
        // F(): an iterator, called with no arguments (atmos-iter#73d);
        // again after `nil, :todo` (#89)
        int base = a_top;
        AStatus st;
        while ((st = call_iter(it, base))==A_OK && a_is_todo(base)) {
            a_settop(base);
        }
        if (st == A_OK) {
            next_rets(base, k, v, nx);
        }
        return st;
    }
    return a_next(it, lim, step, pos, k, v);
}

void a_next_bind (int nx, int n, AVal** xs) {
    int base = a_top - nx;
    for (int i=0; i<n; i++) {
        if (i < nx) {
            a_set(xs[i], a_stk[base+i]);
        } else {
            a_clr(xs[i]);
        }
    }
    for (int i=n; i<nx; i++) {
        a_dec(a_stk[base+i]);
    }
    a_top = base;
}

AStatus a_next_slow (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v) {
    int64_t p = (pos->type == A_NUMBER_INTEGER) ? pos->u.i : 0;
    switch (it.type) {
        case A_TABLE: {
            if (a_is_fin(it)) {
                return a_err_fin(it);
            }
            uint32_t i = (uint32_t) p;
            AVal x, y;
            if (a_tab_next(A_TABLE_OF(it), &i, &x, &y)) {
                a_cpy(k, x);
                a_cpy(v, y);
            } else {
                a_clr(k);
                a_clr(v);
            }
            *pos = a_int(i);
            return A_OK;
        }
        case A_TASKS: {
            // each live task, in the order of spawn (atmos-iter#58a,
            // #59, #79a: one value); the position is the spawn number
            // after it
            if (a_is_dead(it)) {
                return a_err_fin(it);
            }
            int64_t i = p;
            ATask* x = a_tasks_iter(A_TASKS_OF(it), &i);
            if (x != NULL) {
                a_cpy(k, a_obj(&x->node.hdr));
            } else {
                a_clr(k);
            }
            *pos = a_int(i);
            return A_OK;
        }
        case A_SLICE_BYTES: case A_SLICE_TABLE: {
            // the positions of the slice and the elements of the base
            // (atmos-slices); the length is read at each step, as the base
            // may change (#3), and a hole of a table is skipped
            if (a_slice_chk(it) != A_OK) {
                return A_ERROR;
            }
            AVal b = A_SLICE_BASE(it);
            int64_t off = A_SLICE_OFF(it);
            int64_t n   = a_slice_len(it);
            if (b.type == A_TABLE) {
                while (p<n && A_TABLE_OF(b)->arr[off+p].type==A_NIL) {
                    p++;
                }
            }
            if (p < n) {
                a_set(k, a_int(p));
                if (b.type == A_BYTES) {
                    a_set(v, a_int((unsigned char) A_BYTES_OF(b)->s[off+p]));
                } else {
                    a_cpy(v, A_TABLE_OF(b)->arr[off+p]);
                }
            } else {
                a_clr(k);
                a_clr(v);
            }
            *pos = a_int(p + 1);
            return A_OK;
        }
        case A_BYTES: {
            // the index and each byte, an integer (atmos-strings #4);
            // the length is read at each step, as the string may change
            if (p < A_BYTES_OF(it)->len) {
                a_set(k, a_int(p));
                a_set(v, a_int((unsigned char) A_BYTES_OF(it)->s[p]));
            } else {
                a_clr(k);
                a_clr(v);
            }
            *pos = a_int(p + 1);
            return A_OK;
        }
        case A_NIL:
            a_set(k, a_int(p));
            *pos = a_int(p + 1);
            return A_OK;
        case A_NUMBER_INTEGER:
        case A_NUMBER_FLOAT: {
            AVal x;
            int end;
            if (step.type != A_NIL) {
                // a..b by s: a, a+s, a+2s, ... while before b, which is
                // excluded (atmos-slices#14b); each
                // value is computed from `a`, so a float step does
                // not drift
                if (!a_isnum(step) || !a_isnum(lim)) {
                    return a_error("invalid loop : expected number : got %s",
                        a_typename(a_isnum(step) ? lim : step));
                }
                int sgn = a_num_cmp(step, a_int(0));
                if (sgn!=-1 && sgn!=1) {
                    return a_error("invalid loop : step is 0");
                }
                if (it.type==A_NUMBER_INTEGER && step.type==A_NUMBER_INTEGER) {
                    x = a_int((AInt) ((AUInt)it.u.i + (AUInt)p*(AUInt)step.u.i));
                } else {
                    x = a_num(a_float(it) + (AFloat)p * a_float(step));
                }
                int c = a_num_cmp(x, lim);
                end = (c != -sgn);
            } else if (a_isnum(lim)) {
                // a..b-1 (atmos-slices#14b)
                x = (it.type == A_NUMBER_INTEGER) ? a_int(it.u.i + p) : a_num(it.u.n + p);
                int c = a_num_cmp(x, lim);
                end = (c != -1);
            } else if (lim.type == A_NIL) {
                // 0..n-1
                x   = a_int(p);
                end = (a_num_cmp(x, it) != -1);
            } else {
                return a_error("invalid loop : expected number : got %s",
                    a_typename(lim));
            }
            // one value (atmos-iter#79a); the key only ever held a number
            // or nil in this walk, nothing to release
            a_put(k, end ? a_nil() : x);
            *pos = a_int(p + 1);
            return A_OK;
        }
        case A_FUNCTION: {
            // F(): an iterator, called with no arguments (atmos-iter#73d);
            // again after `nil, :todo` (#89)
            int base = a_top;
            AStatus st;
            while ((st = call_iter(it, base))==A_OK && a_is_todo(base)) {
                a_settop(base);
            }
            if (st != A_OK) {
                return st;
            }
            a_set(k, (a_top > base) ? a_stk[base] : a_nil());
            a_set(v, (a_top > base+1) ? a_stk[base+1] : a_nil());
            for (int i=base+2; i<a_top; i++) {
                a_dec(a_stk[i]);
            }
            a_top = base;
            return A_OK;
        }
        default:
            return a_error("invalid loop : unexpected %s", a_typename(it));
    }
}
