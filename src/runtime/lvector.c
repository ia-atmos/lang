// Library `vector`: tables used as sequences, with the keys
// `0..#t-1`, and strings, vectors of bytes (atmos-strings #2b).

#include "lib.h"

AVal atm_g_vector;

// Argument 0 of function `f` as a table, with its length.
static AStatus arg_vec (int argc, AVal* argv, const char* f, int64_t* n) {
    AVal t = arg(argc, argv, 0);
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
static AStatus vec_sort (AFunc* self, int argc, AVal* argv) {
    (void) self;
    int64_t n;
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

void atm_lib_vector_init (void) {
    atm_g_vector = a_tab();
    field(atm_g_vector, "insert", vec_insert);
    field(atm_g_vector, "remove", vec_remove);
    field(atm_g_vector, "clear",  vec_clear);
    field(atm_g_vector, "sort",   vec_sort);
}

void atm_lib_vector_quit (void) {
    a_clr(&atm_g_vector);
}
