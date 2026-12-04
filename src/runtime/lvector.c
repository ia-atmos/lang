// Library `vector`: tables used as sequences, with the keys
// `0..#t-1`, and strings, vectors of bytes (atmos-strings #2b).

#include "lib.h"

AVal atm_g_vector;

// Argument 0 of function `f` as a table, with its length.
static AStatus arg_vec (int argc, AVal* argv, const char* f, int64_t* n) {
    AVal t = arg(argc, argv, 0);
    if (t.type == A_SLICE) {
        // a slice does not grow nor shrink (atmos-slices)
        return a_error("invalid argument to '%s' : unexpected slice", f);
    }
    if (t.type!=A_TAB && t.type!=A_STR) {
        return a_error("invalid argument to '%s' : expected table : got %s",
            f, a_typename(t));
    }
    // every function of `vector` writes into its table
    if (a_is_frozen(t)) {
        return (t.type == A_STR) ? a_err_frozen_str() : a_err_frozen();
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
    if (t.type == A_STR) {
        // appended, then moved to its position
        if (a_setindex(t, a_int(n), argv[2]) != A_OK) {
            return A_ERROR;
        }
        AStr* x = A_STR_OF(t);
        char c = x->s[n];
        memmove(x->s+i+1, x->s+i, n-i);
        x->s[i] = c;
        a_pushc(argv[2]);
        return A_OK;
    }
    // the table must be able to hold the value
    if (a_chk_tab(A_TAB_OF(t), argv[2]) != A_OK) {
        return A_ERROR;
    }
    for (int64_t j=n; j>i; j--) {
        a_tab_set(A_TAB_OF(t), a_int(j), a_tab_get(A_TAB_OF(t),a_int(j-1)));
    }
    a_tab_set(A_TAB_OF(t), a_int(i), argv[2]);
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
    if (argv[0].type == A_STR) {
        A_STR_OF(argv[0])->len = 0;
        A_STR_OF(argv[0])->s[0] = '\0';
        return A_OK;
    }
    ATab* t = A_TAB_OF(argv[0]);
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
    if (argv[0].type == A_STR) {
        AStr* x = A_STR_OF(argv[0]);
        a_push(a_int((unsigned char) x->s[i]));
        memmove(x->s+i, x->s+i+1, n-i);     // the NUL too
        x->len--;
        return A_OK;
    }
    ATab* t = A_TAB_OF(argv[0]);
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
// comes before `b`, and defaults to `a < b`. The sort is stable.
static AStatus slice_sort (AVal s, AVal cmp);

static AStatus vec_sort (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n;
    if (arg(argc,argv,0).type == A_SLICE) {
        AVal cmp = arg(argc, argv, 1);
        if (cmp.type!=A_NIL && cmp.type!=A_FUNC) {
            return a_error("invalid argument to 'sort' : expected function : got %s",
                a_typename(cmp));
        }
        return slice_sort(argv[0], cmp);
    }
    if (arg_vec(argc, argv, "sort", &n) != A_OK) {
        return A_ERROR;
    }
    AVal cmp = arg(argc, argv, 1);
    if (cmp.type!=A_NIL && cmp.type!=A_FUNC) {
        return a_error("invalid argument to 'sort' : expected function : got %s",
            a_typename(cmp));
    }
    // the comparator may change the table: sorts a copy
    AVal* v   = malloc((n+1) * sizeof(AVal));
    AVal* tmp = malloc((n+1) * sizeof(AVal));
    if (argv[0].type == A_STR) {
        AStr* x = A_STR_OF(argv[0]);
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
    ATab* t = A_TAB_OF(argv[0]);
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

///////////////////////////////////////////////////////////////////////////////
// SEQUENCES (atmos-libs#21a, #25a): read a table 0..n-1 or bytes, and give
// a new value of the type of their first argument; a byte is an integer
// 0..255, and tables and bytes do not mix.
///////////////////////////////////////////////////////////////////////////////

// Argument `i` of `f` as a sequence (a table or bytes, frozen or not).
static inline AStatus arg_seq (int argc, AVal* argv, int i, const char* f, int64_t* n) {
    AVal t = arg(argc, argv, i);
    if (t.type == A_STR) {
        *n = A_STR_OF(t)->len;
        return A_OK;
    }
    if (t.type!=A_TAB && t.type!=A_STR) {
        return a_error("invalid argument to '%s' : expected table or bytes : got %s",
            f, a_typename(t));
    }
    AVal len = a_nil();
    if (a_len(&len, t) != A_OK) {
        return A_ERROR;
    }
    *n = len.u.i;
    return A_OK;
}

// `a` and `b` are both tables or both bytes.
static AStatus same_kind (AVal a, AVal b, const char* f) {
    if (a.type != b.type) {
        return a_error("invalid argument to '%s' : expected %s : got %s",
            f, a_typename(a), a_typename(b));
    }
    return A_OK;
}

// Element `i` of a sequence (borrowed; a byte is an integer).
static AVal seq_get (AVal v, int64_t i) {
    if (v.type == A_STR) {
        return a_int((unsigned char) A_STR_OF(v)->s[i]);
    }
    return a_tab_get(A_TAB_OF(v), a_int(i));
}

// A new empty sequence of the kind of `v` (owned).
static AVal seq_new (AVal v) {
    return (v.type == A_STR) ? a_bytes("", 0) : a_tab();
}

// Appends the elements `i..j-1` of `src` to `dst`, of the same kind.
static AStatus seq_add (AVal dst, AVal src, int64_t i, int64_t j) {
    if (dst.type == A_STR) {
        a_str_add(A_STR_OF(dst), A_STR_OF(src)->s + i, j - i);
        return A_OK;
    }
    ATab* t = A_TAB_OF(dst);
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
// value, members of tables by `xis.deep`.
static int seq_eq (AVal v, int64_t i, AVal x, int64_t k) {
    if (v.type == A_STR) {
        return A_STR_OF(v)->s[i] == A_STR_OF(x)->s[k];
    }
    return a_deep(seq_get(v,i), seq_get(x,k));
}

// The first position from `i` where `x` (of length `m`) occurs in `v`
// (of length `n`), or -1.
static int64_t seq_find (AVal v, int64_t n, AVal x, int64_t m, int64_t i) {
    if (v.type == A_STR) {
        const char* s = A_STR_OF(v)->s;
        const char* p = A_STR_OF(x)->s;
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
    ATM_UNSLICE(vec_find);
    int64_t n=0, m=0, i=0;
    if (arg_seq(argc,argv,0,"find",&n)!=A_OK ||
        arg_seq(argc,argv,1,"find",&m)!=A_OK ||
        same_kind(argv[0],argv[1],"find")!=A_OK ||
        arg_int(argc,argv,2,"find",1,0,&i)!=A_OK)
    {
        return A_ERROR;
    }
    i = seq_pos(i, n);
    if (i < 0) {
        i = 0;
    }
    int64_t at = seq_find(argv[0], n, argv[1], m, i);
    if (at < 0) {
        a_push(a_nil());
        return A_OK;
    }
    a_push(a_int(at));
    a_push(a_int(at + m));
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
    if (v.type == A_SLICE) {
        if (a_slice_chk(v) != A_OK) {
            return A_ERROR;
        }
        n = a_slice_len(v);
    } else if (arg_seq(argc,argv,0,"slice",&n) != A_OK) {
        return A_ERROR;
    }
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
    if (v.type == A_SLICE) {
        a_push(a_slice(A_SLICE_BASE(v), A_SLICE_OFF(v)+i, cap));
    } else {
        a_push(a_slice(v, i, cap));
    }
    return A_OK;
}

// vector.repeat(v, n, sep): `n` copies of `v`, with `sep` between them.
static AStatus vec_repeat (AFunc* self, int argc, AVal* argv) {
    (void) self;
    ATM_UNSLICE(vec_repeat);
    int64_t len=0, n=0, m=0;
    if (arg_seq(argc,argv,0,"repeat",&len)!=A_OK ||
        arg_int(argc,argv,1,"repeat",0,0,&n)!=A_OK)
    {
        return A_ERROR;
    }
    int sep = (arg(argc,argv,2).type != A_NIL);
    if (sep && (arg_seq(argc,argv,2,"repeat",&m)!=A_OK ||
                same_kind(argv[0],argv[2],"repeat")!=A_OK))
    {
        return A_ERROR;
    }
    if (argv[0].type == A_STR) {
        // one buffer of the final size
        const char* a = A_STR_OF(argv[0])->s;
        const char* b = sep ? A_STR_OF(argv[2])->s : NULL;
        int64_t total = (n > 0) ? n*len + (n-1)*m : 0;
        AVal ret = a_bytes(NULL, total);
        char* d = A_STR_OF(ret)->s;
        for (int64_t i=0; i<n; i++) {
            if (i>0 && sep) {
                memcpy(d, b, m);
                d += m;
            }
            memcpy(d, a, len);
            d += len;
        }
        a_push(ret);
        return A_OK;
    }
    AVal ret = seq_new(argv[0]);
    AStatus st = A_OK;
    for (int64_t i=0; i<n && st==A_OK; i++) {
        if (i>0 && sep) {
            st = seq_add(ret, argv[2], 0, m);
        }
        if (st == A_OK) {
            st = seq_add(ret, argv[0], 0, len);
        }
    }
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

// vector.split(v, sep): a vector with the pieces of `v` between the
// occurrences of the subsequence `sep`, each of the kind of `v`.
static AStatus vec_split (AFunc* self, int argc, AVal* argv) {
    (void) self;
    ATM_UNSLICE(vec_split);
    int64_t n=0, m=0;
    if (arg_seq(argc,argv,0,"split",&n)!=A_OK ||
        arg_seq(argc,argv,1,"split",&m)!=A_OK ||
        same_kind(argv[0],argv[1],"split")!=A_OK)
    {
        return A_ERROR;
    }
    if (m == 0) {
        return a_error("invalid argument to 'split' : empty separator");
    }
    AVal ret = a_tab();
    AStatus st = A_OK;
    int64_t lo = 0;
    while (st == A_OK) {
        int64_t at = seq_find(argv[0], n, argv[1], m, lo);
        int64_t hi = (at < 0) ? n : at;
        AVal piece;
        if (argv[0].type == A_STR) {
            piece = a_bytes(A_STR_OF(argv[0])->s + lo, hi - lo);
        } else {
            piece = seq_new(argv[0]);
            st = seq_add(piece, argv[0], lo, hi);
        }
        if (st == A_OK) {
            a_tab_set(A_TAB_OF(ret), a_int(A_TAB_OF(ret)->an), piece);
        }
        a_dec(piece);
        if (at < 0) {
            break;
        }
        lo = at + m;
    }
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

// vector.join(vs, sep): the sequences of the vector `vs` one after the
// other, with `sep` between them. The result has the kind of `sep`, or
// of the first sequence without `sep` (a table if `vs` is empty), and
// every sequence must be of that kind.
static AStatus vec_join (AFunc* self, int argc, AVal* argv) {
    (void) self;
    ATM_UNSLICE(vec_join);
    int64_t n=0, m=0;
    if (arg_seq(argc,argv,0,"join",&n) != A_OK) {
        return A_ERROR;
    }
    if (argv[0].type != A_TAB) {
        return a_error("invalid argument to 'join' : expected table : got %s",
            a_typename(argv[0]));
    }
    int sep = (arg(argc,argv,1).type != A_NIL);
    if (sep && arg_seq(argc,argv,1,"join",&m)!=A_OK) {
        return A_ERROR;
    }
    AVal kind = sep ? argv[1] : (n > 0) ? seq_get(argv[0],0) : a_nil();
    if (kind.type == A_SLICE) {
        return atm_unsliced_x(vec_join, self, argc, argv, 1);
    }
    if (kind.type!=A_NIL && kind.type!=A_TAB && kind.type!=A_STR) {
        return a_error("invalid argument to 'join' : expected table or bytes : got %s",
            a_typename(kind));
    }
    if (kind.type == A_STR) {
        // bytes: the total size first, then one buffer
        int64_t total = 0;
        for (int64_t i=0; i<n; i++) {
            AVal x = seq_get(argv[0], i);
            if (x.type == A_SLICE) {
                // slices in the vector: joined as copies (atmos-slices)
                return atm_unsliced_x(vec_join, self, argc, argv, 1);
            }
            if (x.type != A_STR) {
                return same_kind(kind, x, "join");
            }
            total += A_STR_OF(x)->len + ((i>0 && sep) ? m : 0);
        }
        AVal ret = a_bytes(NULL, total);
        char* d = A_STR_OF(ret)->s;
        for (int64_t i=0; i<n; i++) {
            if (i>0 && sep) {
                memcpy(d, A_STR_OF(argv[1])->s, m);
                d += m;
            }
            AStr* x = A_STR_OF(seq_get(argv[0], i));
            memcpy(d, x->s, x->len);
            d += x->len;
        }
        a_push(ret);
        return A_OK;
    }
    AVal ret = (kind.type == A_NIL) ? a_tab() : seq_new(kind);
    AStatus st = A_OK;
    for (int64_t i=0; i<n && st==A_OK; i++) {
        AVal x = seq_get(argv[0], i);
        if (x.type == A_SLICE) {
            a_dec(ret);
            return atm_unsliced_x(vec_join, self, argc, argv, 1);
        }
        if (x.type!=A_TAB && x.type!=A_STR) {
            st = a_error("invalid argument to 'join' : expected table or bytes : got %s",
                a_typename(x));
            break;
        }
        st = same_kind(ret, x, "join");
        if (st==A_OK && i>0 && sep) {
            st = seq_add(ret, argv[1], 0, m);
        }
        if (st == A_OK) {
            AVal len = a_nil();
            st = a_len(&len, x);
            if (st == A_OK) {
                st = seq_add(ret, x, 0, len.u.i);
            }
        }
    }
    if (st != A_OK) {
        a_dec(ret);
        return st;
    }
    a_push(ret);
    return A_OK;
}

// The functions that read sequences take a slice as a copy of its
// elements (atmos-slices): the arguments that are slices, and, for
// `join`, the slices in the vector of its first argument.
AStatus atm_unsliced_x (AFn f, AFunc* self, int argc, AVal* argv, int join) {
    int any = 0;
    for (int i=0; i<argc; i++) {
        if (argv[i].type == A_SLICE) {
            if (a_slice_chk(argv[i]) != A_OK) {
                return A_ERROR;
            }
            any = 1;
        }
    }
    AVal vs = (join && argc>0 && argv[0].type==A_TAB) ? argv[0] : a_nil();
    if (vs.type == A_TAB) {
        ATab* t = A_TAB_OF(vs);
        for (uint32_t i=0; i<t->an; i++) {
            if (t->arr[i].type == A_SLICE) {
                if (a_slice_chk(t->arr[i]) != A_OK) {
                    return A_ERROR;
                }
                any = 1;
            }
        }
    }
    if (!any) {
        return f(self, argc, argv);
    }
    AVal* xs = malloc((argc+1) * sizeof(AVal));
    for (int i=0; i<argc; i++) {
        xs[i] = (argv[i].type == A_SLICE) ? a_slice_copy(argv[i]) : (a_inc(argv[i]), argv[i]);
    }
    if (vs.type == A_TAB) {
        ATab* t = A_TAB_OF(vs);
        AVal c = a_tab();
        for (uint32_t i=0; i<t->an; i++) {
            AVal x = t->arr[i];
            if (x.type == A_SLICE) {
                AVal y = a_slice_copy(x);
                a_tab_set(A_TAB_OF(c), a_int(i), y);
                a_dec(y);
            } else {
                a_tab_set(A_TAB_OF(c), a_int(i), x);
            }
        }
        a_dec(xs[0]);
        xs[0] = c;
    }
    AStatus st = f(self, argc, xs);
    for (int i=0; i<argc; i++) {
        a_dec(xs[i]);
    }
    free(xs);
    return st;
}

void atm_lib_vector_init (void) {
    atm_g_vector = a_tab();
    field(atm_g_vector, "clear",  vec_clear);
    field(atm_g_vector, "find",   vec_find);
    field(atm_g_vector, "insert", vec_insert);
    field(atm_g_vector, "join",   vec_join);
    field(atm_g_vector, "remove", vec_remove);
    field(atm_g_vector, "repeat", vec_repeat);
    field(atm_g_vector, "slice",  vec_slice);
    field(atm_g_vector, "sort",   vec_sort);
    field(atm_g_vector, "split",  vec_split);
}

void atm_lib_vector_quit (void) {
    a_clr(&atm_g_vector);
}
