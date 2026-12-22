// Library `vector`: tables used as sequences, with the keys
// `0..#t-1`, and strings, vectors of bytes (atmos-strings #2b).

#include "lib.h"

AVal atm_g_vector = A_NIL_INIT;
// `$slice`: `vector.slice`, of `t@(i, j)`, which needs no import
AVal atm_g_slice = A_NIL_INIT;

// Argument 0 of function `f` as a table, with its length.
static AStatus arg_vec (int argc, AVal* argv, const char* f, int64_t* n) {
    AVal t = arg(argc, argv, 0);
    if (t.type >> 3 == A_SLICE >> 3) {
        // a slice does not grow nor shrink (atmos-slices)
        return a_error("invalid argument to '%s' : unexpected slice", f);
    }
    if (t.type!=A_TABLE && t.type!=A_BYTES) {
        return a_error("invalid argument to '%s' : expected table : got %s",
            f, a_typename(t));
    }
    // every function of `vector` writes into its table
    if (a_is_frozen(t)) {
        return (t.type == A_BYTES) ? a_err_frozen_str(t) : a_err_frozen(t);
    }
    AVal len = a_nil();
    if (a_len(&len, t) != A_OK) {
        return A_ERROR;
    }
    *n = len.u.i;
    return A_OK;
}

// vector.insert(t, v): appends `v`.
// vector.insert(t, i, v): inserts `v` at position `i`, shifting up
// the elements from `i` on.
// Both give `v`, which the vector may have just pinned.
static AStatus vec_insert (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n;
    if (arg_vec(argc, argv, "insert", &n) != A_OK) {
        return A_ERROR;
    }
    AVal t = argv[0];
    if (argc < 3) {
        if (a_setindex(t, a_int(n), arg(argc,argv,1)) != A_OK) {
            return A_ERROR;
        }
        a_pushc(arg(argc,argv,1));
        return A_OK;
    }
    int64_t i;
    if (arg_int(argc, argv, 1, "insert", 0, 0, &i) != A_OK) {
        return A_ERROR;
    }
    if (i<0 || i>n) {
        return a_error("invalid argument to 'insert' : position out of bounds");
    }
    if (t.type == A_BYTES) {
        // appended, then moved to its position
        if (a_setindex(t, a_int(n), argv[2]) != A_OK) {
            return A_ERROR;
        }
        AStr* x = A_BYTES_OF(t);
        char c = x->s[n];
        memmove(x->s+i+1, x->s+i, n-i);
        x->s[i] = c;
        a_pushc(argv[2]);
        return A_OK;
    }
    // the table must be able to hold the value
    if (a_chk_tab(A_TABLE_OF(t), argv[2]) != A_OK) {
        return A_ERROR;
    }
    for (int64_t j=n; j>i; j--) {
        a_tab_set(A_TABLE_OF(t), a_int(j), a_tab_get(A_TABLE_OF(t),a_int(j-1)));
    }
    a_tab_set(A_TABLE_OF(t), a_int(i), argv[2]);
    a_pushc(argv[2]);
    return A_OK;
}

// vector.clear(t): removes all elements, and keeps the other keys.
static AStatus vec_clear (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n;
    if (arg_vec(argc, argv, "clear", &n) != A_OK) {
        return A_ERROR;
    }
    if (argv[0].type == A_BYTES) {
        A_BYTES_OF(argv[0])->len = 0;
        A_BYTES_OF(argv[0])->s[0] = '\0';
        return A_OK;
    }
    ATab* t = A_TABLE_OF(argv[0]);
    for (int64_t j=n-1; j>=0; j--) {
        a_tab_put(t, a_int(j), a_nil());
    }
    return A_OK;
}

// vector.remove(t): removes and gives the last element.
// vector.remove(t, i): removes and gives the element at position `i`,
// shifting down the elements after it.
static AStatus vec_remove (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n, i;
    if (arg_vec(argc,argv,"remove",&n)!=A_OK ||
        arg_int(argc,argv,1,"remove",1,n-1,&i)!=A_OK)
    {
        return A_ERROR;
    }
    if (n == 0) {
        a_push(a_nil());
        return A_OK;
    }
    if (i<0 || i>=n) {
        return a_error("invalid argument to 'remove' : position out of bounds");
    }
    if (argv[0].type == A_BYTES) {
        AStr* x = A_BYTES_OF(argv[0]);
        a_push(a_int((unsigned char) x->s[i]));
        memmove(x->s+i, x->s+i+1, n-i);     // the NUL too
        x->len--;
        return A_OK;
    }
    ATab* t = A_TABLE_OF(argv[0]);
    a_pushc(a_tab_get(t, a_int(i)));
    for (int64_t j=i; j<n-1; j++) {
        a_tab_set(t, a_int(j), a_tab_get(t,a_int(j+1)));
    }
    a_tab_set(t, a_int(n-1), a_nil());
    return A_OK;
}

// `a` comes before `b`, according to `cmp`, or to `<` if nil.
static AStatus before (AVal cmp, AVal a, AVal b, int* yes) {
    if (cmp.type == A_NIL) {
        AVal r = a_nil();
        if (a_lt(&r, a, b) != A_OK) {
            return A_ERROR;
        }
        *yes = a_truthy(r);
        return A_OK;
    }
    int base = a_top;
    a_pushc(a);
    a_pushc(b);
    AStatus st = a_call(cmp, base);
    if (st != A_OK) {
        return st;
    }
    *yes = (a_top > base) && a_truthy(a_stk[base]);
    a_settop(base);
    return A_OK;
}

// Stable merge sort of `v[0..n)`, with `tmp` as scratch.
static AStatus msort (AVal cmp, AVal* v, AVal* tmp, int64_t n) {
    if (n < 2) {
        return A_OK;
    }
    int64_t h = n / 2;
    AStatus st = msort(cmp, v, tmp, h);
    if (st == A_OK) {
        st = msort(cmp, v+h, tmp, n-h);
    }
    if (st != A_OK) {
        return st;
    }
    int64_t i=0, j=h, k=0;
    while (i<h && j<n) {
        // the right one goes first only if strictly before
        int yes;
        st = before(cmp, v[j], v[i], &yes);
        if (st != A_OK) {
            // keeps every element exactly once
            break;
        }
        tmp[k++] = yes ? v[j++] : v[i++];
    }
    while (i < h) {
        tmp[k++] = v[i++];
    }
    while (j < n) {
        tmp[k++] = v[j++];
    }
    memcpy(v, tmp, n * sizeof(AVal));
    return st;
}

// vector.sort(t, cmp): sorts in place. `cmp(a,b)` tells whether `a`
// comes before `b`, and defaults to `a < b`. The sort is stable. A pool
// is sorted by its own rule (a_tasks_sort).
static AStatus slice_sort (AVal s, AVal cmp);

static AStatus vec_sort (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n;
    if (arg(argc,argv,0).type == A_TASKS) {
        // a pool: its tasks again by `f(new, old)`, or by the function of
        // the pool (pool order)
        AVal cmp = arg(argc, argv, 1);
        if (cmp.type!=A_NIL && cmp.type!=A_FUNCTION) {
            return a_error("invalid argument to 'sort' : expected function : got %s",
                a_typename(cmp));
        }
        return a_tasks_sort(argv[0], cmp);
    }
    if (arg(argc,argv,0).type >> 3 == A_SLICE >> 3) {
        AVal cmp = arg(argc, argv, 1);
        if (cmp.type!=A_NIL && cmp.type!=A_FUNCTION) {
            return a_error("invalid argument to 'sort' : expected function : got %s",
                a_typename(cmp));
        }
        return slice_sort(argv[0], cmp);
    }
    if (arg_vec(argc, argv, "sort", &n) != A_OK) {
        return A_ERROR;
    }
    AVal cmp = arg(argc, argv, 1);
    if (cmp.type!=A_NIL && cmp.type!=A_FUNCTION) {
        return a_error("invalid argument to 'sort' : expected function : got %s",
            a_typename(cmp));
    }
    // the comparator may change the table: sorts a copy
    AVal* v   = malloc((n+1) * sizeof(AVal));
    AVal* tmp = malloc((n+1) * sizeof(AVal));
    if (argv[0].type == A_BYTES) {
        AStr* x = A_BYTES_OF(argv[0]);
        for (int64_t i=0; i<n; i++) {
            v[i] = a_int((unsigned char) x->s[i]);
        }
        AStatus st = msort(cmp, v, tmp, n);
        // the bytes that the string still has, if the comparator changed
        // it
        for (int64_t i=0; st==A_OK && i<n && i<(int64_t)x->len; i++) {
            x->s[i] = (char) v[i].u.i;
        }
        free(v);
        free(tmp);
        return st;
    }
    ATab* t = A_TABLE_OF(argv[0]);
    for (int64_t i=0; i<n; i++) {
        v[i] = a_tab_get(t, a_int(i));
        a_inc(v[i]);
    }
    AStatus st = msort(cmp, v, tmp, n);
    for (int64_t i=0; i<n; i++) {
        if (st == A_OK) {
            a_tab_set(t, a_int(i), v[i]);
        }
        a_dec(v[i]);
    }
    free(v);
    free(tmp);
    return st;
}

// vector.sort(s, cmp) of a slice: sorts its positions of the base in
// place (atmos-slices); each write goes through the slice, so a frozen
// base refuses it.
static AStatus slice_sort (AVal s, AVal cmp) {
    if (a_slice_chk(s) != A_OK) {
        return A_ERROR;
    }
    int64_t n = a_slice_len(s);
    AVal* v   = malloc((n+1) * sizeof(AVal));
    AVal* tmp = malloc((n+1) * sizeof(AVal));
    AStatus st = A_OK;
    for (int64_t i=0; i<n; i++) {
        v[i] = a_nil();
        if (st == A_OK) {
            st = a_index_x(&v[i], s, a_int(i));
        }
    }
    if (st == A_OK) {
        st = msort(cmp, v, tmp, n);
    }
    // the positions that the slice still has, if the comparator changed
    // the base
    for (int64_t i=0; st==A_OK && i<n && i<a_slice_len(s); i++) {
        if (v[i].type != A_NIL) {
            st = a_setindex_x(s, a_int(i), v[i]);
        }
    }
    for (int64_t i=0; i<n; i++) {
        a_dec(v[i]);
    }
    free(v);
    free(tmp);
    return st;
}

// vector.reverse(v): reverses `v` in place (atmos-iter#86, #88: a verb
// of `vector` changes the vector): a table 0..n-1, bytes, or the
// positions of a slice in its base.
static AStatus vec_reverse (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal v = arg(argc, argv, 0);
    if (v.type >> 3 == A_SLICE >> 3) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        int64_t n = a_slice_len(v);
        AStatus st = A_OK;
        for (int64_t i=0, j=n-1; st==A_OK && i<j; i++, j--) {
            AVal a = a_nil(), b = a_nil();
            st = a_index_x(&a, v, a_int(i));
            if (st == A_OK) {
                st = a_index_x(&b, v, a_int(j));
            }
            if (st == A_OK) {
                st = a_setindex_x(v, a_int(i), b);
            }
            if (st == A_OK) {
                st = a_setindex_x(v, a_int(j), a);
            }
            a_dec(a);
            a_dec(b);
        }
        return st;
    }
    int64_t n;
    if (arg_vec(argc, argv, "reverse", &n) != A_OK) {
        return A_ERROR;
    }
    if (v.type == A_BYTES) {
        char* x = A_BYTES_OF(v)->s;
        for (int64_t i=0, j=n-1; i<j; i++, j--) {
            char c = x[i];
            x[i] = x[j];
            x[j] = c;
        }
        return A_OK;
    }
    ATab* t = A_TABLE_OF(v);
    for (int64_t i=0, j=n-1; i<j; i++, j--) {
        AVal a = a_tab_get(t, a_int(i));
        AVal b = a_tab_get(t, a_int(j));
        a_inc(a);
        a_inc(b);
        a_tab_set(t, a_int(i), b);
        a_tab_set(t, a_int(j), a);
        a_dec(a);
        a_dec(b);
    }
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// SEQUENCES (atmos-libs#21a, #25a): read a table 0..n-1 or bytes, and give
// a new value of the type of their first argument; a byte is an integer
// 0..255, and tables and bytes do not mix.
///////////////////////////////////////////////////////////////////////////////

// A sequence that a function reads, in place (atmos-slices#118b): bytes
// from `s`, or the positions `off..off+n-1` of the array of the table `t`;
// a slice is read in its base, with no copy.
typedef struct {
    int         bytes;
    const char* s;
    ATab*       t;
    int64_t     off;
    int64_t     n;
} Seq;

static const char* seq_kind (const Seq* q) {
    return q->bytes ? "bytes" : "table";
}

// `v` as a sequence (a table, bytes or a slice, frozen or not); `ok` is 0
// if it is none of them, with no error raised.
static inline __attribute__((always_inline)) AStatus seq_of (AVal v, Seq* q, int* ok) {
    *ok = 1;
    switch (v.type) {
        case A_BYTES:
            if (a_is_fin(v)) {
                return a_err_fin(v);
            }
            q->bytes = 1;
            q->s     = A_BYTES_OF(v)->s;
            q->t     = NULL;
            q->off   = 0;
            q->n     = A_BYTES_OF(v)->len;
            return A_OK;
        case A_TABLE:
            if (a_is_fin(v)) {
                return a_err_fin(v);
            }
            q->bytes = 0;
            q->s     = NULL;
            q->t     = A_TABLE_OF(v);
            q->off   = 0;
            q->n     = A_TABLE_OF(v)->an;
            return A_OK;
        case A_SLICE_BYTES: case A_SLICE_TABLE: {
            if (a_slice_chk(v) != A_OK) {
                return A_ERROR;
            }
            AVal b = A_SLICE_BASE(v);
            q->n   = a_slice_len(v);
            q->off = A_SLICE_OFF(v);
            if (b.type == A_BYTES) {
                q->bytes = 1;
                q->s     = A_BYTES_OF(b)->s + q->off;
                q->t     = NULL;
            } else {
                q->bytes = 0;
                q->s     = NULL;
                q->t     = A_TABLE_OF(b);
            }
            return A_OK;
        }
        default:
            *ok = 0;
            return A_OK;
    }
}

// Argument `i` of `f` as a sequence.
static inline __attribute__((always_inline)) AStatus arg_seq (int argc, AVal* argv, int i, const char* f, Seq* q) {
    AVal v = arg(argc, argv, i);
    int ok;
    if (seq_of(v, q, &ok) != A_OK) {
        return A_ERROR;
    }
    if (!ok) {
        return a_error("invalid argument to '%s' : expected table or bytes : got %s",
            f, a_typename(v));
    }
    return A_OK;
}

// `a` and `b` are both tables or both bytes.
static AStatus same_kind (const Seq* a, const Seq* b, const char* f) {
    if (a->bytes != b->bytes) {
        return a_error("invalid argument to '%s' : expected %s : got %s",
            f, seq_kind(a), seq_kind(b));
    }
    return A_OK;
}

// Element `i` of a sequence (borrowed; a byte is an integer).
static AVal seq_get (const Seq* q, int64_t i) {
    if (q->bytes) {
        return a_int((unsigned char) q->s[i]);
    }
    return q->t->arr[q->off + i];
}

// A new empty sequence of the kind of `q` (owned).
static AVal seq_new (const Seq* q) {
    return q->bytes ? a_bytes("", 0) : a_tab();
}

// Appends the elements `i..j-1` of `src` to `dst`, of the same kind.
static AStatus seq_add (AVal dst, const Seq* src, int64_t i, int64_t j) {
    if (dst.type == A_BYTES) {
        a_str_add(A_BYTES_OF(dst), src->s + i, j - i);
        return A_OK;
    }
    ATab* t = A_TABLE_OF(dst);
    for (; i<j; i++) {
        AVal x = seq_get(src, i);
        if (a_chk_tab(t, x) != A_OK) {
            return A_ERROR;
        }
        a_tab_set(t, a_int(t->an), x);
    }
    return A_OK;
}

// The element `i` of `v` is equal to the element `k` of `x`: bytes by
// value, members of tables by `is.deep`.
static int seq_eq (const Seq* v, int64_t i, const Seq* x, int64_t k) {
    if (v->bytes) {
        return v->s[i] == x->s[k];
    }
    return a_deep(seq_get(v,i), seq_get(x,k));
}

// The first position from `i` where `x` occurs in `v`, or -1.
static int64_t seq_find (const Seq* v, const Seq* x, int64_t i) {
    int64_t n = v->n;
    int64_t m = x->n;
    if (v->bytes) {
        const char* s = v->s;
        const char* p = x->s;
        if (m == 0) {
            return (i <= n) ? i : -1;
        }
        while (i+m <= n) {
            const char* q = memchr(s+i, p[0], n-m-i+1);
            if (q == NULL) {
                return -1;
            }
            i = q - s;
            if (memcmp(q, p, m) == 0) {
                return i;
            }
            i++;
        }
        return -1;
    }
    for (; i+m <= n; i++) {
        int64_t k = 0;
        while (k<m && seq_eq(v,i+k,x,k)) {
            k++;
        }
        if (k == m) {
            return i;
        }
    }
    return -1;
}

// Position `i` of a sequence of length `n`, counted from the end if
// negative.
static int64_t seq_pos (int64_t i, int64_t n) {
    return (i < 0) ? i + n : i;
}

// vector.find(v, sub, i): the start and the end (excluded) of the first
// occurrence of the subsequence `sub` in `v`, from position `i` on (0 by
// default); nil if there is none (atmos-slices#14b).
static AStatus vec_find (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Seq v = {0}, x = {0};
    int64_t i=0;
    if (arg_seq(argc,argv,0,"find",&v)!=A_OK ||
        arg_seq(argc,argv,1,"find",&x)!=A_OK ||
        same_kind(&v,&x,"find")!=A_OK ||
        arg_int(argc,argv,2,"find",1,0,&i)!=A_OK)
    {
        return A_ERROR;
    }
    i = seq_pos(i, v.n);
    if (i < 0) {
        i = 0;
    }
    int64_t at = seq_find(&v, &x, i);
    if (at < 0) {
        a_push(a_nil());
        return A_OK;
    }
    a_push(a_int(at));
    a_push(a_int(at + x.n));
    return A_OK;
}

// vector.slice(v, i, j): a slice of `v` with no copy (atmos-slices#10b),
// the positions from `i` up to `j` excluded (#14b): `j - i` of them; `i`
// defaults to 0 and `j` to the length, and a negative one counts from
// the end. A slice of a slice is a slice of the same base (#7).
static AStatus vec_slice (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n=0, i=0, j=0;
    AVal v = arg(argc, argv, 0);
    Seq q = {0};
    if (arg_seq(argc,argv,0,"slice",&q) != A_OK) {
        return A_ERROR;
    }
    n = q.n;
    if (arg_int(argc,argv,1,"slice",1,0,&i)!=A_OK ||
        arg_int(argc,argv,2,"slice",1,n,&j)!=A_OK)
    {
        return A_ERROR;
    }
    i = seq_pos(i, n);
    j = seq_pos(j, n);
    if (i < 0) {
        i = 0;
    }
    if (j > n) {
        j = n;
    }
    int64_t cap = (i < j) ? j-i : 0;
    if (v.type >> 3 == A_SLICE >> 3) {
        a_push(a_slice(A_SLICE_BASE(v), A_SLICE_OFF(v)+i, cap));
    } else {
        a_push(a_slice(v, i, cap));
    }
    return A_OK;
}

// vector.repeat(v, n, sep): `n` copies of `v`, with `sep` between them.
static AStatus vec_repeat (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Seq a = {0}, b = {0};
    int64_t n=0;
    if (arg_seq(argc,argv,0,"repeat",&a)!=A_OK ||
        arg_int(argc,argv,1,"repeat",0,0,&n)!=A_OK)
    {
        return A_ERROR;
    }
    int sep = (arg(argc,argv,2).type != A_NIL);
    if (sep && (arg_seq(argc,argv,2,"repeat",&b)!=A_OK ||
                same_kind(&a,&b,"repeat")!=A_OK))
    {
        return A_ERROR;
    }
    int64_t m = sep ? b.n : 0;
    // the length of the result fits a string or a vector (review D-L8)
    int64_t per = a.n + m;
    if (per>0 && n>(int64_t)(UINT32_MAX / per)) {
        return a_error("invalid argument to 'repeat' : result too long");
    }
    if (a.bytes) {
        // one buffer of the final size
        int64_t total = (n > 0) ? n*a.n + (n-1)*m : 0;
        AVal ret = a_bytes(NULL, total);
        char* d = A_BYTES_OF(ret)->s;
        for (int64_t i=0; i<n; i++) {
            if (i>0 && sep) {
                memcpy(d, b.s, m);
                d += m;
            }
            memcpy(d, a.s, a.n);
            d += a.n;
        }
        a_push(ret);
        return A_OK;
    }
    AVal ret = seq_new(&a);
    AStatus st = A_OK;
    for (int64_t i=0; i<n && st==A_OK; i++) {
        if (i>0 && sep) {
            st = seq_add(ret, &b, 0, m);
        }
        if (st == A_OK) {
            st = seq_add(ret, &a, 0, a.n);
        }
    }
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

// vector.slices(v, sep): a vector with the pieces of `v` between the
// occurrences of the subsequence `sep`, each a slice of `v`, with no copy
// (atmos-iter#87b, #88: was `vector.split`).
static AStatus vec_slices (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Seq v = {0}, x = {0};
    if (arg_seq(argc,argv,0,"slices",&v)!=A_OK ||
        arg_seq(argc,argv,1,"slices",&x)!=A_OK ||
        same_kind(&v,&x,"slices")!=A_OK)
    {
        return A_ERROR;
    }
    if (x.n == 0) {
        return a_error("invalid argument to 'slices' : empty separator");
    }
    AVal src  = argv[0];
    AVal base = (src.type >> 3 == A_SLICE >> 3) ? A_SLICE_BASE(src) : src;
    int64_t off = (src.type >> 3 == A_SLICE >> 3) ? A_SLICE_OFF(src) : 0;
    AVal ret = a_tab();
    AStatus st = A_OK;
    int64_t lo = 0;
    while (st == A_OK) {
        int64_t at = seq_find(&v, &x, lo);
        int64_t hi = (at < 0) ? v.n : at;
        AVal piece = a_slice(base, off + lo, hi - lo);
        a_tab_set(A_TABLE_OF(ret), a_int(A_TABLE_OF(ret)->an), piece);
        a_dec(piece);
        if (at < 0) {
            break;
        }
        lo = at + x.n;
    }
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

// An element of the vector of `join` as a sequence.
static inline AStatus join_elem (AVal x, Seq* q) {
    int ok;
    if (seq_of(x, q, &ok) != A_OK) {
        return A_ERROR;
    }
    if (!ok) {
        return a_error("invalid argument to 'join' : expected table or bytes : got %s",
            a_typename(x));
    }
    return A_OK;
}

// vector.join(vs, sep): the sequences of the vector `vs` one after the
// other, with `sep` between them. The result has the kind of `sep`, or
// of the first sequence without `sep` (a table if `vs` is empty), and
// every sequence must be of that kind.
static AStatus vec_join (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Seq vs = {0}, b = {0};
    if (arg_seq(argc,argv,0,"join",&vs) != A_OK) {
        return A_ERROR;
    }
    if (vs.bytes) {
        return a_error("invalid argument to 'join' : expected table : got %s",
            a_typename(argv[0]));
    }
    int64_t n = vs.n;
    int sep = (arg(argc,argv,1).type != A_NIL);
    if (sep && arg_seq(argc,argv,1,"join",&b)!=A_OK) {
        return A_ERROR;
    }
    // the kind: of `sep`, or of the first sequence
    Seq k0 = {0};
    int kind;       // -1: none (a table), 0: table, 1: bytes
    if (sep) {
        kind = b.bytes;
    } else if (n > 0) {
        if (join_elem(seq_get(&vs,0), &k0) != A_OK) {
            return A_ERROR;
        }
        kind = k0.bytes;
    } else {
        kind = -1;
    }
    int64_t m = sep ? b.n : 0;
    if (kind == 1) {
        // bytes: the total size first, then one buffer
        int64_t total = 0;
        for (int64_t i=0; i<n; i++) {
            Seq x = {0};
            if (join_elem(seq_get(&vs,i), &x) != A_OK) {
                return A_ERROR;
            }
            if (!x.bytes) {
                return a_error("invalid argument to 'join' : expected bytes : got table");
            }
            total += x.n + ((i>0 && sep) ? m : 0);
        }
        AVal ret = a_bytes(NULL, total);
        char* d = A_BYTES_OF(ret)->s;
        for (int64_t i=0; i<n; i++) {
            if (i>0 && sep) {
                memcpy(d, b.s, m);
                d += m;
            }
            // checked by the first pass, with no code run since: the
            // text of bytes or of a slice of bytes, read directly
            AVal e = seq_get(&vs, i);
            const char* xs;
            int64_t xn;
            if (e.type == A_BYTES) {
                xs = A_BYTES_OF(e)->s;
                xn = A_BYTES_OF(e)->len;
            } else {
                xs = A_BYTES_OF(A_SLICE_BASE(e))->s + A_SLICE_OFF(e);
                xn = a_slice_len(e);
            }
            memcpy(d, xs, xn);
            d += xn;
        }
        a_push(ret);
        return A_OK;
    }
    AVal ret = a_tab();
    AStatus st = A_OK;
    for (int64_t i=0; i<n && st==A_OK; i++) {
        Seq x = {0};
        st = join_elem(seq_get(&vs,i), &x);
        if (st==A_OK && x.bytes) {
            st = a_error("invalid argument to 'join' : expected table : got bytes");
        }
        if (st==A_OK && i>0 && sep) {
            st = seq_add(ret, &b, 0, m);
        }
        if (st == A_OK) {
            st = seq_add(ret, &x, 0, x.n);
        }
    }
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// LAZY SEQUENCES (atmos-libs#29b): the steps of `iter.slices` and
// `iter.join`, called by liter.c. `vector.slices` and `vector.join`
// are their fast, eager forms.
///////////////////////////////////////////////////////////////////////////////

// The position of a walk that needs more than one number: a function
// that only holds its captures (as the step of a zip).
static AStatus hold (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    return A_OK;
}

static AStatus seq_arg (AVal v, const char* f, Seq* q) {
    int ok;
    if (seq_of(v, q, &ok) != A_OK) {
        return A_ERROR;
    }
    if (!ok) {
        return a_error("invalid argument to '%s' : expected table or bytes : got %s",
            f, a_typename(v));
    }
    return A_OK;
}

// iter.slices(v, sep): the arguments.
AStatus atm_iter_split_chk (AVal v, AVal sep) {
    Seq q = {0}, x = {0};
    if (seq_arg(v,"slices",&q)!=A_OK || seq_arg(sep,"slices",&x)!=A_OK ||
        same_kind(&q,&x,"slices")!=A_OK)
    {
        return A_ERROR;
    }
    if (x.n == 0) {
        return a_error("invalid argument to 'slices' : empty separator");
    }
    return A_OK;
}

// One step of `iter.slices(v, sep)`: the next piece of `v` between the
// occurrences of `sep`, as a slice of `v` with no copy, at keys 0, 1,
// 2... The position holds the start of the next piece (-1 at the end)
// and its key.
AStatus atm_iter_split_next (AVal v, AVal sep, AVal* pos, AVal* k, AVal* e) {
    Seq q = {0}, x = {0};
    if (seq_arg(v,"slices",&q)!=A_OK || seq_arg(sep,"slices",&x)!=A_OK) {
        return A_ERROR;
    }
    if (pos->type != A_FUNCTION) {
        a_set(pos, a_func(hold, 2));
        A_FUNCTION_OF(*pos)->caps[0] = a_int(0);
        A_FUNCTION_OF(*pos)->caps[1] = a_int(0);
    }
    AVal* c = A_FUNCTION_OF(*pos)->caps;
    int64_t lo = c[0].u.i;
    if (lo < 0) {
        a_clr(k);
        a_clr(e);
        return A_OK;
    }
    if (lo > q.n) {
        lo = q.n;   // `v` is shorter now
    }
    int64_t at = seq_find(&q, &x, lo);
    int64_t hi = (at < 0) ? q.n : at;
    if (v.type >> 3 == A_SLICE >> 3) {
        a_set(e, a_slice(A_SLICE_BASE(v), A_SLICE_OFF(v)+lo, hi-lo));
    } else {
        a_set(e, a_slice(v, lo, hi-lo));
    }
    a_set(k, a_int(c[1].u.i));
    c[0] = a_int((at < 0) ? -1 : at + x.n);
    c[1] = a_int(c[1].u.i + 1);
    return A_OK;
}

// iter.join(F, sep): the arguments.
AStatus atm_iter_join_chk (AVal vs, AVal sep) {
    if (vs.type==A_BYTES || (vs.type >> 3 == A_SLICE >> 3 && A_SLICE_IS_BYTES(vs))) {
        return a_error("invalid argument to 'join' : expected table : got %s",
            a_typename(vs));
    }
    if (vs.type!=A_TABLE && vs.type >> 3 != A_SLICE >> 3 && vs.type!=A_FUNCTION) {
        return a_error("invalid argument to 'join' : expected table or function : got %s",
            a_typename(vs));
    }
    Seq b = {0};
    if (sep.type!=A_NIL && seq_arg(sep,"join",&b)!=A_OK) {
        return A_ERROR;
    }
    return A_OK;
}

// One step of `iter.join(F, sep)`: the next element of the sequences of
// `vs` one after the other, with the elements of `sep` between them, at
// keys 0, 1, 2... The sequences are of the kind of `sep`, or of the first
// one. The position holds the walk of `vs` (its position, key and
// value), the position in the current sequence, the position in `sep`
// (-1 out of it), the next key, the kind, the state (0 before the first
// sequence, 1 in one, 2 after one); the element of a step of `vs` is its
// value, else its key (atmos-iter#61b).
enum { J_POS, J_K, J_V, J_I, J_SEP, J_OUT, J_KIND, J_STATE, J_FIRST, J_N };

AStatus atm_iter_join_next (AVal vs, AVal sep, AVal* pos, AVal* k, AVal* e) {
    int has = (sep.type != A_NIL);
    if (pos->type != A_FUNCTION) {
        Seq b = {0};
        if (has && seq_arg(sep,"join",&b)!=A_OK) {
            return A_ERROR;
        }
        a_set(pos, a_func(hold, J_N));
        AVal* c = A_FUNCTION_OF(*pos)->caps;
        c[J_I]     = a_int(0);
        c[J_SEP]   = a_int(-1);
        c[J_OUT]   = a_int(0);
        c[J_KIND]  = a_int(has ? b.bytes : -1);
        c[J_STATE] = a_int(0);
    }
    AVal* c = A_FUNCTION_OF(*pos)->caps;
    AVal el;
    while (1) {
        if (c[J_SEP].u.i >= 0) {
            // in `sep`, read only here
            Seq b = {0};
            if (seq_arg(sep,"join",&b) != A_OK) {
                return A_ERROR;
            }
            if (c[J_SEP].u.i < b.n) {
                el = seq_get(&b, c[J_SEP].u.i);
                c[J_SEP] = a_int(c[J_SEP].u.i + 1);
                break;
            }
            c[J_SEP] = a_int(-1);
        }
        if (c[J_STATE].u.i == 1) {
            Seq x = {0};
            if (seq_arg(a_member(vs, c[J_K], c[J_V]), "join", &x) != A_OK) {
                return A_ERROR;
            }
            if (c[J_I].u.i < x.n) {
                el = seq_get(&x, c[J_I].u.i);
                c[J_I] = a_int(c[J_I].u.i + 1);
                break;
            }
            c[J_STATE] = a_int(2);
        }
        // the next sequence of `vs`
        AStatus st = a_next(vs, a_nil(), a_nil(), &c[J_POS], &c[J_K], &c[J_V]);
        if (st != A_OK) {
            return st;
        }
        if (c[J_K].type == A_NIL) {
            a_clr(k);
            a_clr(e);
            return A_OK;
        }
        Seq x = {0};
        if (seq_arg(a_member(vs, c[J_K], c[J_V]), "join", &x) != A_OK) {
            return A_ERROR;
        }
        int64_t kind = c[J_KIND].u.i;
        if (kind < 0) {
            c[J_KIND] = a_int(x.bytes);
        } else if (kind != x.bytes) {
            return a_error("invalid argument to 'join' : expected %s : got %s",
                kind ? "bytes" : "table", seq_kind(&x));
        }
        if (c[J_STATE].u.i==2 && has) {
            c[J_SEP] = a_int(0);
        }
        c[J_STATE] = a_int(1);
        c[J_I] = a_int(0);
    }
    a_cpy(e, el);
    a_set(k, a_int(c[J_OUT].u.i));
    c[J_OUT] = a_int(c[J_OUT].u.i + 1);
    return A_OK;
}

void atm_lib_vector_init (void) {
    atm_g_vector = a_tab();
    field(atm_g_vector, "clear",  vec_clear);
    field(atm_g_vector, "find",   vec_find);
    field(atm_g_vector, "insert", vec_insert);
    field(atm_g_vector, "join",   vec_join);
    field(atm_g_vector, "remove", vec_remove);
    field(atm_g_vector, "repeat", vec_repeat);
    field(atm_g_vector, "reverse", vec_reverse);
    field(atm_g_vector, "slice",  vec_slice);
    field(atm_g_vector, "slices", vec_slices);
    field(atm_g_vector, "sort",   vec_sort);
}

void atm_lib_vector_quit (void) {
    a_clr(&atm_g_vector);
}

void atm_lib_slice_init (void) {
    atm_g_slice = a_func(vec_slice, 0);
    A_FUNCTION_OF(atm_g_slice)->closed = 1;
    a_own(atm_g_slice);
}

void atm_lib_slice_quit (void) {
    a_clr(&atm_g_slice);
}
