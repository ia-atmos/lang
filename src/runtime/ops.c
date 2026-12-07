// Structural operations: ++ ?? and the module `is`.

#include <stdlib.h>
#include <string.h>

#include "atmos.h"

// `a` is `b`, or a prefix of `b` followed by a dot.
static int prefix (AStr* a, AStr* b) {
    if (a == b) {
        return 1;
    }
    return (b->len > a->len) && (b->s[a->len] == '.') &&
           !memcmp(a->s, b->s, a->len);
}

// is.dot(s, p): the tag `s` is `p`, or begins with `p` and a dot; the
// same for two strings.
int a_dot (AVal s, AVal p) {
    if (s.type==A_TAG && p.type==A_TAG) {
        return a_tag_under(s, p);
    }
    return s.type==A_STR && p.type==A_STR &&
           prefix(A_STR_OF(p), A_STR_OF(s));
}

// is.type(v, t): `t` is the type of `v`, or a dot prefix of it
// (`:xtask` of `xtask.done`, `:number` of `number.integer`, `:dead` of
// `dead.table`).
int a_is_type (AVal v, AVal t) {
    if (t.type != A_TAG) {
        return 0;
    }
    AStr* st = A_STR_OF(t);
    // the first letter of the type is that of its subtypes: most tags
    // (`:Key`, `:X.Y`) are not a type, and stop here
    static const char FIRST[] = {
        [A_NIL]='n', [A_BOOL]='b', [A_INT]='n', [A_NUM]='n', [A_STR]='b',
        [A_TAG]='t', [A_TAB]='t', [A_FUNC]='f', [A_TASK]='t', [A_XTASK]='x',
        [A_TASKS]='t', [A_NAT]='n', [A_SLICE]='s', [A_BOX]='b'
    };
    if (st->len == 0) {
        return 0;
    }
    if (FIRST[v.type] != st->s[0]) {
        // `:dead.<kind>` (atmos-slices#11g): only a dead value; other
        // tags with a `d` (`:draw`) stop at the text
        if (st->s[0]!='d' || !a_is_dead_i(v) || st->len<4 ||
            memcmp(st->s,"dead",4) || (st->len>4 && st->s[4]!='.')) {
            return 0;
        }
    }
    const char* type = a_typename_sub(v);
    size_t n = strlen(type);
    return (n >= st->len) && !memcmp(type, st->s, st->len) &&
           (type[st->len]=='\0' || type[st->len]=='.');
}

// is.tag(v, t): `v` has a tag, and `t` is it or a dot prefix of it.
int a_is_tag (AVal v, AVal t) {
    if (t.type != A_TAG) {
        return 0;
    }
    if (v.type == A_TAB) {
        // the common case, with no call: the index of its tag
        return v.u.o->tag!=0 && a_tag_under(a_tag_str(v.u.o->tag), t);
    }
    AVal tag = a_tagof(v);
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
    if ((a.type==A_SLICE && a_is_dead_i(a)) ||
        (b.type==A_SLICE && a_is_dead_i(b))) {
        return 0;
    }
    AVal x = (a.type == A_SLICE) ? a_slice_copy(a) : a;
    AVal y = (b.type == A_SLICE) ? a_slice_copy(b) : b;
    int r = f(x, y, up);
    if (a.type == A_SLICE) {
        a_dec(x);
    }
    if (b.type == A_SLICE) {
        a_dec(y);
    }
    return r;
}

static int deep (AVal a, AVal b, Pair* up) {
    if (a_eq(a, b)) {
        return 1;
    } else if (a.type==A_SLICE || b.type==A_SLICE) {
        return by_copy(deep, a, b, up);
    } else if (a.type==A_STR && b.type==A_STR) {
        return a_str_eq(a, b);
    } else if (a.type!=A_TAB || b.type!=A_TAB) {
        return 0;
    }
    ATab* ta = A_TAB_OF(a);
    ATab* tb = A_TAB_OF(b);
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
    } else if (a.type==A_SLICE || b.type==A_SLICE) {
        return by_copy(sub, a, b, up);
    } else if (a.type != b.type) {
        return 0;
    } else if (a.type == A_TAG) {
        return a_dot(a, b);
    } else if (a.type == A_STR) {
        return a_str_eq(a, b);
    } else if (a.type == A_TAB) {
        ATab* ta = A_TAB_OF(a);
        ATab* tb = A_TAB_OF(b);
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

// is.sub(a, b): `a` is a structural subtype of `b`. The same type, and:
// tags, `is.dot(a, b)`; tables, `b` has no tag or `is.tag(a, tag(b))`,
// and every field `k=v` of `b` has `is.sub(a@k, v)`; any other value,
// `is.deep(a, b)`.
int a_is_sub (AVal a, AVal b) {
    return sub(a, b, NULL);
}

// a ?? b: is.type(a, b) || is.tag(a, b) || is.sub(a, b)
int a_is (AVal v, AVal x) {
    if (x.type == A_TAG) {
        // the same, with no tests that cannot hold: a tag has no tag, and
        // only a tag is a subtype of a tag (atmos#98)
        if (v.type == A_TAG) {
            return a_tag_under(v, x) || a_is_type(v, x);
        }
        return a_is_tag(v, x) || a_is_type(v, x);
    }
    return a_is_type(v, x) || a_is_tag(v, x) || a_is_sub(v, x);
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
    if (t.type == A_TAB) {
        // any value, or any non-numeric key
        uint32_t pos = 0;
        AVal k, x;
        while (!ret && a_tab_next(A_TAB_OF(t), &pos, &k, &x)) {
            ret = a_is_sub(x, v) || (!a_isnum(k) && a_is_sub(k, v));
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
                   "use `set s@+ = c` to append a byte", op);
}
static AStatus err_cat_num (void) {
    return err_cat_num_op("++");
}

// Two strings: a new mutable string (atmos-strings #2b).
static AStatus cat_str (AVal* dst, AVal a, AVal b) {
    AStr* x = A_STR_OF(a);
    AStr* y = A_STR_OF(b);
    AVal ret = a_bytes(x->s, x->len);
    a_str_add(A_STR_OF(ret), y->s, y->len);
    a_set(dst, ret);
    return A_OK;
}

// The tag of `a ++ b` (atmos-oo#16a): the same tag, or the one of the
// operand that has a tag; two different tags are an error.
static AStatus cat_tag (uint32_t ta, uint32_t tb, uint32_t* tag) {
    if (ta!=0 && tb!=0 && ta!=tb) {
        return a_error("invalid operation '++' : different tags :%s and :%s",
            A_STR_OF(a_tag_str(ta))->s, A_STR_OF(a_tag_str(tb))->s);
    }
    *tag = (tb != 0) ? tb : ta;
    return A_OK;
}

AStatus a_cat (AVal* dst, AVal a, AVal b) {
    // a slice concatenates as a copy of its elements (atmos-slices)
    if (a.type==A_SLICE || b.type==A_SLICE) {
        if ((a.type==A_SLICE && a_slice_chk(a)!=A_OK) ||
            (b.type==A_SLICE && a_slice_chk(b)!=A_OK))
        {
            return A_ERROR;
        }
        AVal x = (a.type == A_SLICE) ? a_slice_copy(a) : a;
        AVal y = (b.type == A_SLICE) ? a_slice_copy(b) : b;
        AStatus st = a_cat(dst, x, y);
        if (a.type == A_SLICE) {
            a_dec(x);
        }
        if (b.type == A_SLICE) {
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
    if (a.type==A_STR && b.type==A_STR) {
        if (a_is_fin(a)) {
            return a_err_fin(a);
        }
        if (a_is_fin(b)) {
            return a_err_fin(b);
        }
        return cat_str(dst, a, b);
    }
    if (a.type!=A_TAB || b.type!=A_TAB) {
        int ok_a = (a.type==A_TAB || (a.type==A_STR && b.type!=A_TAB));
        AVal x = ok_a ? b : a;
        if ((a.type==A_STR || b.type==A_STR) && a_isnum(x)) {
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
    ATab* t = A_TAB_OF(ret);
    uint32_t pos = 0;
    AVal k, v;
    while (a_tab_next(A_TAB_OF(a), &pos, &k, &v)) {
        a_born(ret, k);
        a_born(ret, v);
        a_tab_set(t, k, v);
    }
    t->hdr.tag = tag;
    // keys 0,1,... of `b` in sequence are appended
    int64_t n = 0;
    pos = 0;
    while (a_tab_next(A_TAB_OF(b), &pos, &k, &v)) {
        a_born(ret, k);
        a_born(ret, v);
        if (k.type==A_INT && k.u.i==n) {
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
// any; two different tags an error), each one stored as by `set a@k = v`, with its checks. The
// entries of `b` are read before the first store.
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
    if (a.type == A_STR) {
        if (a_isnum(b)) {
            return err_cat_num();
        }
        if (b.type != A_STR) {
            if (b.type == A_SLICE) {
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
            return a_err_frozen_str();
        }
        a_str_add(A_STR_OF(a), A_STR_OF(b)->s, A_STR_OF(b)->len);
        return A_OK;
    }
    if (b.type == A_TASKS) {
        AVal y = a_tasks_tab(b);
        AStatus st = a_cat_set(a, y);
        a_dec(y);
        return st;
    }
    if (a.type == A_SLICE) {
        return a_error("invalid operation '++' : a slice does not grow");
    }
    if (b.type == A_SLICE) {
        return cat_set_slice(a, b);
    }
    if (b.type != A_TAB) {
        return a_error("invalid operation '++' : unexpected %s",
            a_typename(b));
    }
    if (a_is_fin(b)) {
        return a_err_fin(b);
    }
    ATab* tb = A_TAB_OF(b);
    if (a.type == A_TAB) {
        uint32_t tg;
        if (cat_tag(A_TAB_OF(a)->hdr.tag, tb->hdr.tag, &tg) != A_OK) {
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
        if (x.type==A_INT && x.u.i==seq) {
            st = a_setindex(a, a_int(A_TAB_OF(a)->an), y);
            seq++;
        } else {
            st = a_setindex(a, x, y);
        }
    }
    if (st==A_OK && tag!=0) {
        A_TAB_OF(a)->hdr.tag = tag;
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
    if (dst.type == A_STR) {
        return err_cat_num_op(op);
    }
    return a_error("invalid operation '%s' : unexpected number : use "
        "`set t@+ = v` to append a value, or `to.vector(n)` for 0 to n-1", op);
}

// The side that changes: a mutable table, or mutable bytes.
static AStatus cat_dst (const char* op, AVal x) {
    if (x.type == A_SLICE) {
        return a_error("invalid operation '%s' : a slice does not grow", op);
    }
    if (x.type!=A_TAB && x.type!=A_STR) {
        return a_error("invalid operation '%s' : expected table or bytes : got %s",
            op, a_typename(x));
    }
    if (a_is_fin(x)) {
        return a_err_fin(x);
    }
    if (x.type == A_STR) {
        return a_str_frozen(x) ? a_err_frozen_str() : A_OK;
    }
    return A_TAB_OF(x)->frozen ? a_err_frozen() : A_OK;
}

// The bytes of the members, for bytes that change: a string gives its
// bytes, an integer from 0 to 255 is one byte. In a new string (owned).
static AStatus cat_bytes (const char* op, AVal* ms, size_t n, AVal* ret) {
    AVal buf = a_bytes("", 0);
    AStr* b = A_STR_OF(buf);
    for (size_t i=0; i<n; i++) {
        AVal m = ms[i];
        AVal c = m;
        if (m.type == A_SLICE) {
            if (a_slice_chk(m) != A_OK) {
                a_dec(buf);
                return A_ERROR;
            }
            c = a_slice_copy(m);
        }
        if (c.type == A_STR) {
            // only a member itself may be gone: a copy of a slice is new
            if (a_is_fin(c)) {
                a_dec(buf);
                return a_err_fin(c);
            }
            a_str_add(b, A_STR_OF(c)->s, A_STR_OF(c)->len);
        } else if (c.type==A_INT && c.u.i>=0 && c.u.i<=255) {
            char x = (char) c.u.i;
            a_str_add(b, &x, 1);
        } else {
            AStatus st = (c.type == A_INT) ?
                a_error("invalid operation '%s' : expected byte (0 to 255) : got %lld",
                    op, (long long) c.u.i) :
                a_error("invalid operation '%s' : expected bytes or byte : got %s",
                    op, a_typename(c));
            if (m.type == A_SLICE) {
                a_dec(c);
            }
            a_dec(buf);
            return st;
        }
        if (m.type == A_SLICE) {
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
    if (a.type==A_STR && b.type==A_STR) {
        if (a_is_fin(b)) {
            return a_err_fin(b);
        }
        AStr* y = A_STR_OF(b);
        if (a.u.o == b.u.o) {
            // grows what it reads: a copy first
            AVal c = a_bytes(y->s, y->len);
            a_str_add(A_STR_OF(a), A_STR_OF(c)->s, A_STR_OF(c)->len);
            a_dec(c);
        } else {
            a_str_add(A_STR_OF(a), y->s, y->len);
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
    if (a.type == A_STR) {
        AVal buf;
        st = cat_bytes("<++", ms, n, &buf);
        if (st == A_OK) {
            a_str_add(A_STR_OF(a), A_STR_OF(buf)->s, A_STR_OF(buf)->len);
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
    if (b.type == A_STR) {
        AVal buf;
        st = cat_bytes("++>", ms, n, &buf);
        if (st == A_OK) {
            AStr* x = A_STR_OF(b);
            AStr* y = A_STR_OF(buf);
            uint32_t len = x->len;
            a_str_add(x, y->s, y->len);
            memmove(x->s + y->len, x->s, len);
            memcpy(x->s, y->s, y->len);
            a_dec(buf);
        }
    } else {
        // the vector of `b`, read before the first store
        ATab* t = A_TAB_OF(b);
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

// Whether the walk of the tagged table `it` goes by a clause of `next`:
// decided at the start, when the position is nil, and kept in it.
static __attribute__((noinline)) int next_by_clause (AVal it, AVal* pos) {
    if (pos->type == A_NIL) {
        AVal f = atm_next_clause(it);
        if (f.type == A_FUNC) {
            a_cpy(pos, f);
        }
    }
    return (pos->type == A_FUNC);
}

// A step by the clause in the position: `k, v = clause(it, k)`.
static __attribute__((noinline)) AStatus next_clause_step (AVal it, AVal* pos, AVal* k, AVal* v) {
    int base = a_top;
    a_pushc(it);
    a_pushc(*k);
    AStatus st = a_call(*pos, base);
    if (st != A_OK) {
        return st;
    }
    a_set(k, (a_top > base) ? a_stk[base] : a_nil());
    a_set(v, (a_top > base+1) ? a_stk[base+1] : a_nil());
    for (int j=base+2; j<a_top; j++) {
        a_dec(a_stk[j]);
    }
    a_top = base;
    return A_OK;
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
    if (it.type == A_FUNC) {
        // f(k): a function is its own `next` (atmos-iter#61b)
        int base = a_top;
        a_pushc(*k);
        AStatus st = a_call(it, base);
        if (st == A_OK) {
            next_rets(base, k, v, nx);
        }
        return st;
    }
    if (it.type==A_TAB && !a_is_fin(it)) {
        if (A_TAB_OF(it)->hdr.tag!=0 && atm_is_view(it)) {
            return atm_view_next_x(it, pos, k, v, nx);
        }
        if (pos->type!=A_INT && next_by_clause(it, pos)) {
            int base = a_top;
            a_pushc(it);
            a_pushc(*k);
            AStatus st = a_call(*pos, base);
            if (st == A_OK) {
                next_rets(base, k, v, nx);
            }
            return st;
        }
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
    int64_t p = (pos->type == A_INT) ? pos->u.i : 0;
    switch (it.type) {
        case A_TAB: {
            if (a_is_fin(it)) {
                return a_err_fin(it);
            }
            // a tagged table with a clause of `next`: the loop decides
            // when it starts (a nil position) and keeps the clause as its
            // position; a step of a native walk pays one test
            // a view of `iter` (atmos-iter#37a), walked natively
            if (__builtin_expect(A_TAB_OF(it)->hdr.tag!=0, 0) && atm_is_view(it)) {
                return atm_view_next(it, pos, k, v);
            }
            if (__builtin_expect(pos->type!=A_INT, 0) && next_by_clause(it, pos)) {
                return next_clause_step(it, pos, k, v);
            }
            uint32_t i = (uint32_t) p;
            AVal x, y;
            if (a_tab_next(A_TAB_OF(it), &i, &x, &y)) {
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
            // each live task, as the key, in the order of spawn
            // (atmos-iter#58a, #59); the position is the spawn number
            // after it, as `next(ts, t)` finds it
            if (a_is_dead(it)) {
                return a_err_fin(it);
            }
            int64_t i = p;
            ATask* x = a_tasks_iter(A_TASKS_OF(it), &i);
            if (x != NULL) {
                // the task is the key, and also the value (atmos#130b)
                a_cpy(k, a_obj(&x->node.hdr));
                a_cpy(v, a_obj(&x->node.hdr));
            } else {
                a_clr(k);
                a_clr(v);
            }
            *pos = a_int(i);
            return A_OK;
        }
        case A_SLICE: {
            // the positions of the slice and the elements of the base
            // (atmos-slices); the length is read at each step, as the base
            // may change (#3), and a hole of a table is skipped
            if (a_slice_chk(it) != A_OK) {
                return A_ERROR;
            }
            AVal b = A_SLICE_BASE(it);
            int64_t off = A_SLICE_OFF(it);
            int64_t n   = a_slice_len(it);
            if (b.type == A_TAB) {
                while (p<n && A_TAB_OF(b)->arr[off+p].type==A_NIL) {
                    p++;
                }
            }
            if (p < n) {
                a_set(k, a_int(p));
                if (b.type == A_STR) {
                    a_set(v, a_int((unsigned char) A_STR_OF(b)->s[off+p]));
                } else {
                    a_cpy(v, A_TAB_OF(b)->arr[off+p]);
                }
            } else {
                a_clr(k);
                a_clr(v);
            }
            *pos = a_int(p + 1);
            return A_OK;
        }
        case A_STR: {
            // the index and each byte, an integer (atmos-strings #4);
            // the length is read at each step, as the string may change
            if (p < A_STR_OF(it)->len) {
                a_set(k, a_int(p));
                a_set(v, a_int((unsigned char) A_STR_OF(it)->s[p]));
            } else {
                a_clr(k);
                a_clr(v);
            }
            *pos = a_int(p + 1);
            return A_OK;
        }
        case A_NIL:
            a_set(k, a_int(p));
            a_set(v, a_int(p));
            *pos = a_int(p + 1);
            return A_OK;
        case A_INT:
        case A_NUM: {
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
                if (it.type==A_INT && step.type==A_INT) {
                    x = a_int((AInt) ((AUInt)it.u.i + (AUInt)p*(AUInt)step.u.i));
                } else {
                    x = a_num(a_float(it) + (AFloat)p * a_float(step));
                }
                int c = a_num_cmp(x, lim);
                end = (c != -sgn);
            } else if (a_isnum(lim)) {
                // a..b-1 (atmos-slices#14b)
                x = (it.type == A_INT) ? a_int(it.u.i + p) : a_num(it.u.n + p);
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
            // the member is its key, and also its value (atmos#130b); the
            // key only ever held a number or nil in this walk, nothing to
            // release; the value may hold what a map put there
            a_put(k, end ? a_nil() : x);
            a_set(v, end ? a_nil() : x);
            *pos = a_int(p + 1);
            return A_OK;
        }
        case A_FUNC: {
            // f(k): a function is its own `next`; an iterator with a state
            // answers `true` as its key (atmos-iter#61b)
            int base = a_top;
            a_pushc(*k);
            AStatus st = a_call(it, base);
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
