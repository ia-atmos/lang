// The library `iter` (atmos-iter#73d, #75c, #76): an iterator is a
// function `F` that gives its values at each call, and nil at the end; it
// is used once. `iter.source` makes one from a collection, `iter.pipe`
// makes one from another (each stage gets exactly what the previous one
// gave), and `iter.sink` walks one to a value. There is no key that drives
// a walk: the position is kept in the iterator.

#include <math.h>

#include "lib.h"

///////////////////////////////////////////////////////////////////////////////
// HELPERS
///////////////////////////////////////////////////////////////////////////////

// A call of the iterator `F`: its values from `base` (the old top), and
// their number in `*n`; 0 at the end (no value, or a first nil).
static AStatus pull (AVal F, int* n) {
    int base = a_top;
    AStatus st;
    if (F.type==A_FUNC && A_FUNC_OF(F)->step && F.u.o->pinned!=A_FIN) {
        // a stage of `iter`: called directly (see AFunc.step)
        AFunc* f = A_FUNC_OF(F);
        st = f->fn(f, 0, &a_stk[base]);
        if (st != A_OK) {
            a_settop(base);
            return st;
        }
    } else {
        st = a_call(F, base);
        if (st != A_OK) {
            return st;
        }
    }
    *n = a_top - base;
    if (*n==0 || a_stk[base].type==A_NIL) {
        a_settop(base);
        *n = 0;
    }
    return A_OK;
}

// f(the n values at base): its first result in `*r` (owned)
static AStatus call_on (AVal f, int base, int n, AVal* r) {
    int fb = a_top;
    for (int i=0; i<n; i++) {
        a_pushc(a_stk[base+i]);
    }
    AStatus st = a_call(f, fb);
    if (st == A_OK) {
        *r = (a_top > fb) ? a_stk[fb] : a_nil();
        a_inc(*r);
    }
    a_settop(fb);
    return st;
}

static AStatus want_fn (const char* name, AVal f) {
    if (f.type != A_FUNC) {
        return a_error("invalid argument to '%s' : expected function : got %s",
            name, a_typename(f));
    }
    return A_OK;
}

// the iterator of a stage: a collection is refused (atmos-iter#74a)
static AStatus want_it (const char* name, AVal F) {
    if (F.type != A_FUNC) {
        return a_error("invalid argument to '%s' : expected iterator : got %s (use iter.source)",
            name, a_typename(F));
    }
    return A_OK;
}

static int is_coll (AVal x) {
    return x.type==A_TAB || x.type==A_SLICE || x.type==A_STR || x.type==A_TASKS;
}

static AStatus want_coll (const char* name, AVal x) {
    if (!is_coll(x)) {
        return a_error("invalid argument to '%s' : expected table, tasks or string : got %s",
            name, a_typename(x));
    }
    return A_OK;
}

// A new iterator: the native function `fn`, with `n` captures, the first
// `m` from `vs` (the rest nil)
static AVal it_new (AFn fn, int n, int m, AVal* vs) {
    AVal it = a_func(fn, n);
    AVal* c = A_FUNC_OF(it)->caps;
    for (int i=0; i<m; i++) {
        a_inc(vs[i]);
        c[i] = vs[i];
    }
    A_FUNC_OF(it)->step = 1;
    a_func_scope(it);
    return it;
}

///////////////////////////////////////////////////////////////////////////////
// SOURCES
///////////////////////////////////////////////////////////////////////////////

// kv, k, v: the native walk of a collection; caps: x, pos, k, v, mode
enum { M_KV, M_K, M_V };

static AStatus walk_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[0].type==A_TAB && c[0].u.o->pinned!=A_FIN) {
        // a table: by its position alone, with no copy of the key and the
        // value (a key cleared in the walk stays as a dead key, #45a)
        uint32_t i = (c[1].type == A_INT) ? (uint32_t) c[1].u.i : 0;
        AVal k, v;
        if (!a_tab_next(A_TAB_OF(c[0]), &i, &k, &v)) {
            a_push(a_nil());
            return A_OK;
        }
        c[1] = a_int(i);
        switch ((int) c[4].u.i) {
            case M_KV:
                a_pushc(k);
                a_pushc(v);
                break;
            case M_K:
                a_pushc(k);
                break;
            default:
                a_pushc(v);
                break;
        }
        return A_OK;
    }
    AStatus st = a_next(c[0], a_nil(), a_nil(), &c[1], &c[2], &c[3]);
    if (st != A_OK) {
        return st;
    }
    if (c[2].type == A_NIL) {
        a_push(a_nil());
        return A_OK;
    }
    switch ((int) c[4].u.i) {
        case M_KV:
            a_pushc(c[2]);
            if (c[3].type != A_NIL) {
                a_pushc(c[3]);
            }
            break;
        case M_K:
            a_pushc(c[2]);
            break;
        default:
            // the value, or the key of a collection with no value (a pool)
            a_pushc((c[3].type != A_NIL) ? c[3] : c[2]);
            break;
    }
    return A_OK;
}

static AStatus src_walk (const char* name, int mode, int argc, AVal* argv) {
    AVal x = arg(argc, argv, 0);
    if (want_coll(name, x) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(walk_next, 5, 1, &x);
    A_FUNC_OF(it)->caps[4] = a_int(mode);
    a_push(it);
    return A_OK;
}

static AStatus src_kv (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_walk("kv", M_KV, argc, argv);
}
static AStatus src_k (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_walk("k", M_K, argc, argv);
}
static AStatus src_v (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_walk("v", M_V, argc, argv);
}

// iv, i: the vector part, `0` to `#x-1`; caps: x, i, with value
static AStatus vec_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    while (1) {
        AVal len = a_nil();
        if (a_len(&len, c[0]) != A_OK) {
            return A_ERROR;
        }
        int64_t i = c[1].u.i;
        if (i >= len.u.i) {
            a_push(a_nil());
            return A_OK;
        }
        c[1] = a_int(i + 1);
        AVal v = a_nil();
        if (a_index(&v, c[0], a_int(i)) != A_OK) {
            return A_ERROR;
        }
        if (v.type == A_NIL) {
            continue;           // a hole
        }
        a_push(a_int(i));
        if (c[2].u.b) {
            a_push(v);
        } else {
            a_dec(v);
        }
        return A_OK;
    }
}

static AStatus src_vec (const char* name, int withv, int argc, AVal* argv) {
    AVal x = arg(argc, argv, 0);
    if (x.type!=A_TAB && x.type!=A_SLICE && x.type!=A_STR) {
        return a_error("invalid argument to '%s' : expected table or string : got %s",
            name, a_typename(x));
    }
    AVal it = it_new(vec_next, 3, 1, &x);
    A_FUNC_OF(it)->caps[1] = a_int(0);
    A_FUNC_OF(it)->caps[2] = a_bool(withv);
    a_push(it);
    return A_OK;
}

static AStatus src_iv (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_vec("iv", 1, argc, argv);
}
static AStatus src_i (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_vec("i", 0, argc, argv);
}

// nv, n: the keys that are not numbers; caps: x, pos, k, v, with value
static AStatus named_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    while (1) {
        AStatus st = a_next(c[0], a_nil(), a_nil(), &c[1], &c[2], &c[3]);
        if (st != A_OK) {
            return st;
        }
        if (c[2].type == A_NIL) {
            a_push(a_nil());
            return A_OK;
        }
        if (c[2].type==A_INT || c[2].type==A_NUM) {
            continue;
        }
        a_pushc(c[2]);
        if (c[4].u.b) {
            a_pushc(c[3]);
        }
        return A_OK;
    }
}

static AStatus src_named (const char* name, int withv, int argc, AVal* argv) {
    AVal x = arg(argc, argv, 0);
    if (x.type != A_TAB) {
        return a_error("invalid argument to '%s' : expected table : got %s",
            name, a_typename(x));
    }
    AVal it = it_new(named_next, 5, 1, &x);
    A_FUNC_OF(it)->caps[4] = a_bool(withv);
    a_push(it);
    return A_OK;
}

static AStatus src_nv (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_named("nv", 1, argc, argv);
}
static AStatus src_n (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return src_named("n", 0, argc, argv);
}

// range(n), range(a, b), range(a, b, s), as a loop walks them; caps: a,
// b, s, pos, k, v
static AStatus range_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    AStatus st = a_next(c[0], c[1], c[2], &c[3], &c[4], &c[5]);
    if (st != A_OK) {
        return st;
    }
    a_pushc(c[4]);
    return A_OK;
}

static AStatus src_range (AFunc* self, int argc, AVal* argv) {
    (void) self;
    for (int i=0; i<argc && i<3; i++) {
        if (!a_isnum(argv[i])) {
            return a_error("invalid argument to 'range' : expected number : got %s",
                a_typename(argv[i]));
        }
    }
    if (argc < 1) {
        return a_error("invalid argument to 'range' : expected number : got nil");
    }
    AVal it = it_new(range_next, 6, (argc < 3) ? argc : 3, argv);
    a_push(it);
    return A_OK;
}

// cycle(x): the values of `x` again and again, with no copy; caps: x,
// pos, k, v, some
static AStatus cycle_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    for (int round=0; round<2; round++) {
        AStatus st = a_next(c[0], a_nil(), a_nil(), &c[1], &c[2], &c[3]);
        if (st != A_OK) {
            return st;
        }
        if (c[2].type != A_NIL) {
            c[4] = a_bool(1);
            a_pushc(a_elem(c[2], c[3]));
            return A_OK;
        }
        if (!c[4].u.b) {
            break;              // empty: never
        }
        a_clr(&c[1]);           // again from the start
    }
    a_push(a_nil());
    return A_OK;
}

static AStatus src_cycle (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal x = arg(argc, argv, 0);
    if (want_coll("cycle", x) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(cycle_next, 5, 1, &x);
    A_FUNC_OF(it)->caps[4] = a_bool(0);
    a_push(it);
    return A_OK;
}

// orbit(x, f): x, f(x), f(f(x))...; caps: cur, f, started
static AStatus orbit_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[2].u.b) {
        int base = a_top;
        a_pushc(c[0]);
        AStatus st = a_call(c[1], base);
        if (st != A_OK) {
            return st;
        }
        a_cpy(&c[0], (a_top > base) ? a_stk[base] : a_nil());
        a_settop(base);
    }
    c[2] = a_bool(1);
    a_pushc(c[0]);
    return A_OK;
}

static AStatus src_orbit (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_fn("orbit", arg(argc, argv, 1)) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(orbit_next, 3, 2, argv);
    A_FUNC_OF(it)->caps[2] = a_bool(0);
    a_push(it);
    return A_OK;
}

// random(seed [, a, b]): the numbers of the generator from `seed`, as
// math.random gives them (atmos-iter#62a); caps: state, a, b, nb
static AStatus random_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    uint32_t x = atm_rng_step((uint32_t) c[0].u.i);
    c[0] = a_int((AInt) x);
    AVal n;
    if (atm_rng_num(x, "random", (int) c[3].u.i, c+1, &n) != A_OK) {
        return A_ERROR;
    }
    a_push(n);
    return A_OK;
}

static AStatus src_random (AFunc* self, int argc, AVal* argv) {
    (void) self;
    for (int i=0; i<argc && i<3; i++) {
        if (!a_isnum(argv[i])) {
            return a_error("invalid argument to 'random' : expected number : got %s",
                a_typename(argv[i]));
        }
    }
    AVal sd = arg(argc, argv, 0);
    if (!a_isnum(sd)) {
        return a_error("invalid argument to 'random' : expected number : got %s",
            a_typename(sd));
    }
    AVal it = a_func(random_next, 4);
    A_FUNC_OF(it)->step = 1;
    AVal* c = A_FUNC_OF(it)->caps;
    c[0] = a_int((AInt) atm_rng_seed(a_dbl(sd)));
    c[1] = arg(argc, argv, 1);
    c[2] = arg(argc, argv, 2);
    c[3] = a_int((argc > 1) ? ((argc > 2) ? 2 : 1) : 0);
    a_push(it);
    return A_OK;
}

// slices(v, sep): the pieces of `v` between `sep`, each a slice of `v`,
// with no list and no copy (atmos-iter#87b, #88); caps: v, sep, pos, k, e
static AStatus slices_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    AStatus st = atm_iter_split_next(c[0], c[1], &c[2], &c[3], &c[4]);
    if (st != A_OK) {
        return st;
    }
    a_pushc((c[3].type == A_NIL) ? a_nil() : c[4]);
    return A_OK;
}

static AStatus src_slices (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (atm_iter_split_chk(arg(argc,argv,0), arg(argc,argv,1)) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(slices_next, 5, 2, argv);
    a_push(it);
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// PIPES
///////////////////////////////////////////////////////////////////////////////

// map(F, f): f(the values of F)
static AStatus map_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int base = a_top;
    int n;
    if (pull(c[0], &n) != A_OK) {
        return A_ERROR;
    }
    if (n == 0) {
        a_push(a_nil());
        return A_OK;
    }
    // the values of F are the arguments of f, and its results the step
    AStatus st = a_call(c[1], base);
    if (st != A_OK) {
        return st;
    }
    if (a_top==base || a_stk[base].type==A_NIL) {
        a_settop(base);
        // a nil would end the walk early (atmos-iter#22b)
        return a_error("invalid result to 'map' : unexpected nil");
    }
    return A_OK;
}

static AStatus pipe_new (const char* name, AFn fn, int ncap, int argc, AVal* argv, int fn_at) {
    if (want_it(name, arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    if (fn_at>0 && want_fn(name, arg(argc, argv, fn_at))!=A_OK) {
        return A_ERROR;
    }
    a_push(it_new(fn, ncap, (argc < ncap) ? argc : ncap, argv));
    return A_OK;
}

static AStatus pipe_map (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return pipe_new("map", map_next, 2, argc, argv, 1);
}

// filter(F, g): the steps of F for which g holds
static AStatus filter_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n == 0) {
            a_push(a_nil());
            return A_OK;
        }
        AVal r = a_nil();
        if (call_on(c[1], base, n, &r) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        int yes = a_truthy(r);
        a_dec(r);
        if (yes) {
            return A_OK;
        }
        a_settop(base);
    }
}

static AStatus pipe_filter (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return pipe_new("filter", filter_next, 2, argc, argv, 1);
}

// take(F, n), take(F, f): the first n steps, or the steps while f
// holds; caps: F, n|f, count, done
static AStatus take_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[3].u.b) {
        a_push(a_nil());
        return A_OK;
    }
    if (c[1].type != A_FUNC) {
        int64_t m = (int64_t) a_dbl(c[1]);
        if (c[2].u.i >= m) {
            c[3] = a_bool(1);
            a_push(a_nil());
            return A_OK;
        }
        c[2] = a_int(c[2].u.i + 1);
    }
    int base = a_top;
    int n;
    if (pull(c[0], &n) != A_OK) {
        return A_ERROR;
    }
    if (n == 0) {
        c[3] = a_bool(1);
        a_push(a_nil());
        return A_OK;
    }
    if (c[1].type == A_FUNC) {
        AVal r = a_nil();
        if (call_on(c[1], base, n, &r) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        int yes = a_truthy(r);
        a_dec(r);
        if (!yes) {
            a_settop(base);
            c[3] = a_bool(1);
            a_push(a_nil());
        }
    }
    return A_OK;
}

static AStatus take_drop_new (const char* name, AFn fn, int argc, AVal* argv) {
    if (want_it(name, arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal x = arg(argc, argv, 1);
    if (x.type!=A_FUNC && !a_isnum(x)) {
        return a_error("invalid argument to '%s' : expected number or function : got %s",
            name, a_typename(x));
    }
    AVal it = it_new(fn, 4, 2, argv);
    A_FUNC_OF(it)->caps[2] = a_int(0);
    A_FUNC_OF(it)->caps[3] = a_bool(0);
    a_push(it);
    return A_OK;
}

static AStatus pipe_take (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return take_drop_new("take", take_next, argc, argv);
}

// drop(F, n), drop(F, f): the steps after the first n, or from the first
// for which f fails; caps: F, n|f, -, skipped
static AStatus drop_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int64_t i = 0;
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n==0 || c[3].u.b) {
            if (n == 0) {
                a_push(a_nil());
            }
            return A_OK;
        }
        int skip;
        if (c[1].type == A_FUNC) {
            AVal r = a_nil();
            if (call_on(c[1], base, n, &r) != A_OK) {
                a_settop(base);
                return A_ERROR;
            }
            skip = a_truthy(r);
            a_dec(r);
        } else {
            skip = (i++ < (int64_t) a_dbl(c[1]));
        }
        if (!skip) {
            c[3] = a_bool(1);
            return A_OK;
        }
        a_settop(base);
    }
}

static AStatus pipe_drop (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return take_drop_new("drop", drop_next, argc, argv);
}

// zip(F1, F2, ...): the first value of each, until one ends
static AStatus zip_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    int base = a_top;
    for (int i=0; i<self->ncap; i++) {
        int b = a_top;
        int n;
        if (pull(self->caps[i], &n) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        if (n == 0) {
            a_settop(base);
            a_push(a_nil());
            return A_OK;
        }
        a_settop(b + 1);
    }
    return A_OK;
}

static AStatus pipe_zip (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (argc < 1) {
        return want_it("zip", a_nil());
    }
    for (int i=0; i<argc; i++) {
        if (want_it("zip", argv[i]) != A_OK) {
            return A_ERROR;
        }
    }
    a_push(it_new(zip_next, argc, argc, argv));
    return A_OK;
}

// chain(F1, F2, ...): one after the other; the last capture is the index
static AStatus chain_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int m = self->ncap - 1;
    while (c[m].u.i < m) {
        int n;
        if (pull(c[c[m].u.i], &n) != A_OK) {
            return A_ERROR;
        }
        if (n > 0) {
            return A_OK;
        }
        c[m] = a_int(c[m].u.i + 1);
    }
    a_push(a_nil());
    return A_OK;
}

static AStatus pipe_chain (AFunc* self, int argc, AVal* argv) {
    (void) self;
    for (int i=0; i<argc; i++) {
        if (want_it("chain", argv[i]) != A_OK) {
            return A_ERROR;
        }
    }
    AVal it = it_new(chain_next, argc+1, argc, argv);
    A_FUNC_OF(it)->caps[argc] = a_int(0);
    a_push(it);
    return A_OK;
}

// index(F): `i` (0, 1, 2...) before the values of each step (#80a)
static AStatus index_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int base = a_top;
    a_push(c[1]);                       // the counter goes first
    int n;
    if (pull(c[0], &n) != A_OK) {
        a_settop(base);
        return A_ERROR;
    }
    if (n == 0) {
        a_settop(base);
        a_push(a_nil());
        return A_OK;
    }
    c[1] = a_int(c[1].u.i + 1);
    return A_OK;
}

static AStatus pipe_index (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("index", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(index_next, 2, 1, argv);
    A_FUNC_OF(it)->caps[1] = a_int(0);
    a_push(it);
    return A_OK;
}

// flatten(F [, f]): the members of each first value of F (or of f(its
// values)): of an iterator, its values; of a collection, its values;
// caps: F, f, inner, pos, k, v
static AStatus flatten_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    while (1) {
        if (c[2].type == A_FUNC) {
            int n;
            if (pull(c[2], &n) != A_OK) {
                return A_ERROR;
            }
            if (n > 0) {
                return A_OK;
            }
            a_clr(&c[2]);
        } else if (c[2].type != A_NIL) {
            AStatus st = a_next(c[2], a_nil(), a_nil(), &c[3], &c[4], &c[5]);
            if (st != A_OK) {
                return st;
            }
            if (c[4].type != A_NIL) {
                a_pushc(a_elem(c[4], c[5]));
                return A_OK;
            }
            a_clr(&c[2]);
            a_clr(&c[3]);
            a_clr(&c[4]);
            a_clr(&c[5]);
        }
        // the next outer step
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n == 0) {
            a_push(a_nil());
            return A_OK;
        }
        AVal in;
        if (c[1].type == A_FUNC) {
            if (call_on(c[1], base, n, &in) != A_OK) {
                a_settop(base);
                return A_ERROR;
            }
        } else {
            in = a_stk[base];
            a_inc(in);
        }
        a_settop(base);
        if (in.type!=A_FUNC && !is_coll(in)) {
            AStatus st = a_error("invalid argument to 'flatten' : expected iterator or collection : got %s",
                a_typename(in));
            a_dec(in);
            return st;
        }
        a_set(&c[2], in);
    }
}

static AStatus pipe_flatten (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("flatten", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    if (argc>1 && want_fn("flatten", argv[1])!=A_OK) {
        return A_ERROR;
    }
    a_push(it_new(flatten_next, 6, (argc < 2) ? argc : 2, argv));
    return A_OK;
}

// scan(F, acc, f): acc = f(acc, the values), at each step (#82)
static AStatus scan_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int base = a_top;
    a_pushc(c[1]);
    int n;
    if (pull(c[0], &n) != A_OK) {
        a_settop(base);
        return A_ERROR;
    }
    if (n == 0) {
        a_settop(base);
        a_push(a_nil());
        return A_OK;
    }
    AStatus st = a_call(c[2], base);
    if (st != A_OK) {
        return st;
    }
    a_cpy(&c[1], (a_top > base) ? a_stk[base] : a_nil());
    a_settop(base);
    a_pushc(c[1]);
    return A_OK;
}

static AStatus pipe_scan (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return pipe_new("scan", scan_next, 3, argc, argv, 2);
}

// the key of a step for dedup and group: f(values), or its first value
static AStatus step_key (AVal f, int base, int n, AVal* key) {
    if (f.type == A_FUNC) {
        return call_on(f, base, n, key);
    }
    *key = a_stk[base];
    a_inc(*key);
    return A_OK;
}

// dedup(F, :seq|:all [, f]): no repeat in a row, or no repeat at all, by
// the first value or by f (#82); caps: F, mode, f, last|seen, some
static AStatus dedup_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int all = c[1].u.b;
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n == 0) {
            a_push(a_nil());
            return A_OK;
        }
        AVal key;
        if (step_key(c[2], base, n, &key) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        int seen;
        if (all) {
            seen = (key.type!=A_NIL && a_tab_get(A_TAB_OF(c[3]), key).type!=A_NIL);
            if (!seen && key.type!=A_NIL) {
                a_tab_set(A_TAB_OF(c[3]), key, a_bool(1));
            }
            a_dec(key);
        } else {
            seen = c[4].u.b && a_eq(c[3], key);
            a_set(&c[3], key);
            c[4] = a_bool(1);
        }
        if (!seen) {
            return A_OK;
        }
        a_settop(base);
    }
}

static AStatus pipe_dedup (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("dedup", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal m = arg(argc, argv, 1);
    AVal kseq = a_tagz("seq");
    AVal kall = a_tagz("all");
    int is_all = a_eq(m, kall);
    int is_seq = a_eq(m, kseq);
    a_dec(kseq);
    a_dec(kall);
    if (!is_all && !is_seq) {
        return a_error("invalid argument to 'dedup' : expected :seq or :all : got %s",
            a_typename(m));
    }
    if (argc>2 && want_fn("dedup", argv[2])!=A_OK) {
        return A_ERROR;
    }
    AVal it = a_func(dedup_next, 5);
    A_FUNC_OF(it)->step = 1;
    AVal* c = A_FUNC_OF(it)->caps;
    a_inc(argv[0]);
    c[0] = argv[0];
    c[1] = a_bool(is_all);
    c[2] = arg(argc, argv, 2);
    a_inc(c[2]);
    c[3] = is_all ? a_tab() : a_nil();
    c[4] = a_bool(0);
    a_func_scope(it);
    a_push(it);
    return A_OK;
}

// slide(F, n): each window of n first values in a row, a new vector
// (#83a); caps: F, n, window (the last n)
static AStatus slide_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int64_t m = c[1].u.i;
    ATab* w = A_TAB_OF(c[2]);
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n == 0) {
            a_push(a_nil());
            return A_OK;
        }
        AVal x = a_stk[base];
        a_inc(x);
        a_settop(base);
        if ((int64_t) w->an == m) {
            // slide by one
            for (int64_t i=0; i<m-1; i++) {
                a_tab_set(w, a_int(i), w->arr[i+1]);
            }
            a_tab_set(w, a_int(m-1), x);
        } else {
            a_tab_set(w, a_int(w->an), x);
        }
        a_dec(x);
        if ((int64_t) w->an == m) {
            AVal out = a_tab();
            for (int64_t i=0; i<m; i++) {
                AStatus st = a_setindex(out, a_int(i), w->arr[i]);
                if (st != A_OK) {
                    a_dec(out);
                    return st;
                }
            }
            a_push(out);
            return A_OK;
        }
    }
}

static AStatus pipe_slide (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("slide", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal m = arg(argc, argv, 1);
    if (m.type!=A_INT || m.u.i<1) {
        return a_error("invalid argument to 'slide' : expected positive integer");
    }
    AVal it = a_func(slide_next, 3);
    A_FUNC_OF(it)->step = 1;
    AVal* c = A_FUNC_OF(it)->caps;
    a_inc(argv[0]);
    c[0] = argv[0];
    c[1] = m;
    c[2] = a_tab();
    a_func_scope(it);
    a_push(it);
    return A_OK;
}

// group(F [, f]): the first values in a row with the same key (f, or
// themselves), each run a new vector; caps: F, f, run, key, pending,
// pending key, done
static AStatus group_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[6].u.b) {
        a_push(a_nil());
        return A_OK;
    }
    AVal run = a_tab();
    // the element kept from the last call starts this run
    if (c[4].type != A_NIL) {
        a_setindex(run, a_int(0), c[4]);
        a_set(&c[3], c[5]);
        c[5] = a_nil();
        a_clr(&c[4]);
    }
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            a_dec(run);
            return A_ERROR;
        }
        if (n == 0) {
            c[6] = a_bool(1);
            if (A_TAB_OF(run)->an == 0) {
                a_dec(run);
                a_push(a_nil());
            } else {
                a_push(run);
            }
            return A_OK;
        }
        AVal key;
        if (step_key(c[1], base, n, &key) != A_OK) {
            a_settop(base);
            a_dec(run);
            return A_ERROR;
        }
        AVal x = a_stk[base];
        a_inc(x);
        a_settop(base);
        if (A_TAB_OF(run)->an==0 || a_eq(c[3], key)) {
            a_set(&c[3], key);
            AStatus st = a_setindex(run, a_int(A_TAB_OF(run)->an), x);
            a_dec(x);
            if (st != A_OK) {
                a_dec(run);
                return st;
            }
        } else {
            // a new run: keep its first element for the next call
            c[4] = x;
            c[5] = key;
            a_push(run);
            return A_OK;
        }
    }
}

static AStatus pipe_group (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("group", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    if (argc>1 && want_fn("group", argv[1])!=A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(group_next, 7, (argc < 2) ? argc : 2, argv);
    A_FUNC_OF(it)->caps[6] = a_bool(0);
    a_push(it);
    return A_OK;
}

// split(F, sep): the first values between those equal to `sep`, each
// piece a new vector, copied (#87b); caps: F, sep, done
static AStatus split_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[2].u.b) {
        a_push(a_nil());
        return A_OK;
    }
    AVal piece = a_tab();
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            a_dec(piece);
            return A_ERROR;
        }
        if (n == 0) {
            c[2] = a_bool(1);
            a_push(piece);              // the last piece, maybe empty
            return A_OK;
        }
        AVal x = a_stk[base];
        if (a_eq(x, c[1])) {
            a_settop(base);
            a_push(piece);
            return A_OK;
        }
        AStatus st = a_setindex(piece, a_int(A_TAB_OF(piece)->an), x);
        a_settop(base);
        if (st != A_OK) {
            a_dec(piece);
            return st;
        }
    }
}

static AStatus pipe_split (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("split", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(split_next, 3, (argc < 2) ? argc : 2, argv);
    A_FUNC_OF(it)->caps[2] = a_bool(0);
    a_push(it);
    return A_OK;
}

// join(F, sep): the elements of the sequences of F one after the other,
// with `sep` between them (atmos-libs); caps: F, sep, pos, k, e
static AStatus join_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    AStatus st = atm_iter_join_next(c[0], c[1], &c[2], &c[3], &c[4]);
    if (st != A_OK) {
        return st;
    }
    a_pushc((c[3].type == A_NIL) ? a_nil() : c[4]);
    return A_OK;
}

static AStatus pipe_join (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("join", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    if (atm_iter_join_chk(argv[0], arg(argc, argv, 1)) != A_OK) {
        return A_ERROR;
    }
    a_push(it_new(join_next, 5, (argc < 2) ? argc : 2, argv));
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// SINKS
///////////////////////////////////////////////////////////////////////////////

// first(F [, f]): the values of the first step, or of the first for
// which f holds; nil if there is none
static AStatus sink_first (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal F = arg(argc, argv, 0);
    AVal f = arg(argc, argv, 1);
    if (want_it("first", F) != A_OK) {
        return A_ERROR;
    }
    if (f.type!=A_NIL && want_fn("first", f)!=A_OK) {
        return A_ERROR;
    }
    while (1) {
        int base = a_top;
        int n;
        if (pull(F, &n) != A_OK) {
            return A_ERROR;
        }
        if (n == 0) {
            a_push(a_nil());
            return A_OK;
        }
        if (f.type == A_NIL) {
            return A_OK;
        }
        AVal r = a_nil();
        if (call_on(f, base, n, &r) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        int yes = a_truthy(r);
        a_dec(r);
        if (yes) {
            return A_OK;
        }
        a_settop(base);
    }
}

// A source of one value over a range or a collection (`range`, `k`,
// `v`), which a sink steps itself, with no call per element (atmos-lang
// set B): the numbers of a range walk as a loop walks them.
static inline AFunc* fast_src (AVal F) {
    if (F.type!=A_FUNC || !A_FUNC_OF(F)->step) {
        return NULL;
    }
    AFunc* s = A_FUNC_OF(F);
    if (s->fn==range_next || (s->fn==walk_next && s->caps[4].u.i!=M_KV)) {
        return s;
    }
    return NULL;
}

// A step of a fast source: its value in `*x` (borrowed), or `*some` 0 at
// the end.
static inline AStatus fast_step (AFunc* s, AVal* x, int* some) {
    AVal* c = s->caps;
    if (s->fn == range_next) {
        AStatus st = a_next(c[0], c[1], c[2], &c[3], &c[4], &c[5]);
        *x    = c[4];
        *some = (c[4].type != A_NIL);
        return st;
    }
    int keys = (c[4].u.i == M_K);
    if (c[0].type==A_TAB && c[0].u.o->pinned!=A_FIN) {
        uint32_t i = (c[1].type == A_INT) ? (uint32_t) c[1].u.i : 0;
        AVal k, v;
        *some = a_tab_next(A_TAB_OF(c[0]), &i, &k, &v);
        if (*some) {
            c[1] = a_int(i);
            *x = keys ? k : v;
        }
        return A_OK;
    }
    AStatus st = a_next(c[0], a_nil(), a_nil(), &c[1], &c[2], &c[3]);
    *some = (c[2].type != A_NIL);
    *x    = (keys || c[3].type==A_NIL) ? c[2] : c[3];
    return st;
}

// A walk of F with an optional f over each step: `each` gets the first
// value and the result of f (nil with no f), and stops by returning 1.
typedef int (*Each) (AVal x, AVal r, void* ud, AStatus* st);

static AStatus sink_walk (const char* name, AVal F, AVal f, int fopt, Each each, void* ud) {
    if (want_it(name, F) != A_OK) {
        return A_ERROR;
    }
    if (!(fopt && f.type==A_NIL) && want_fn(name, f)!=A_OK) {
        return A_ERROR;
    }
    AStatus st = A_OK;
    AFunc* fs = fast_src(F);
    while (1) {
        int base = a_top;
        int n;
        if (fs != NULL) {
            AVal y;
            int some;
            if ((st = fast_step(fs, &y, &some)) != A_OK) {
                break;
            }
            if (!some) {
                break;
            }
            a_pushc(y);
            n = 1;
        } else {
            if ((st = pull(F, &n)) != A_OK) {
                break;
            }
            if (n == 0) {
                break;
            }
        }
        AVal r = a_nil();
        if (f.type == A_FUNC) {
            if ((st = call_on(f, base, n, &r)) != A_OK) {
                a_settop(base);
                break;
            }
        }
        AVal x = a_stk[base];
        a_inc(x);
        a_settop(base);
        int stop = each(x, r, ud, &st);
        a_dec(x);
        a_dec(r);
        if (stop || st!=A_OK) {
            break;
        }
    }
    return st;
}

typedef struct {
    int     hasf;
    int64_t n;
    int     want;
    int     hit;
} Count;

static int count_each (AVal x, AVal r, void* ud, AStatus* st) {
    (void) x;
    (void) st;
    Count* c = ud;
    if (!c->hasf || a_truthy(r)) {
        c->n++;
    }
    return 0;
}

// count(F [, f])
static AStatus sink_count (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal f = arg(argc, argv, 1);
    Count c = { f.type!=A_NIL, 0, 0, 0 };
    if (sink_walk("count", arg(argc,argv,0), f, 1, count_each, &c) != A_OK) {
        return A_ERROR;
    }
    a_push(a_int(c.n));
    return A_OK;
}

static int any_each (AVal x, AVal r, void* ud, AStatus* st) {
    (void) x;
    (void) st;
    Count* c = ud;
    if (a_truthy(r) == c->want) {
        c->hit = 1;
        return 1;
    }
    return 0;
}

// any(F, f), all(F, f)
static AStatus sink_any (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Count c = { 1, 0, 1, 0 };
    if (sink_walk("any", arg(argc,argv,0), arg(argc,argv,1), 0, any_each, &c) != A_OK) {
        return A_ERROR;
    }
    a_push(a_bool(c.hit));
    return A_OK;
}

static AStatus sink_all (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Count c = { 1, 0, 0, 0 };
    if (sink_walk("all", arg(argc,argv,0), arg(argc,argv,1), 0, any_each, &c) != A_OK) {
        return A_ERROR;
    }
    a_push(a_bool(!c.hit));
    return A_OK;
}

// sum(F), mul(F): of the first values, which are numbers
typedef struct {
    const char* name;
    int         mul;
    AVal        acc;
} Arith;

static int arith_each (AVal x, AVal r, void* ud, AStatus* st) {
    (void) r;
    Arith* a = ud;
    if (!a_isnum(x)) {
        *st = a_error("invalid argument to '%s' : expected number : got %s",
            a->name, a_typename(x));
        return 1;
    }
    *st = a->mul ? a_mul(&a->acc, a->acc, x) : a_add(&a->acc, a->acc, x);
    return 0;
}

// over a fast source: each value added in place, with no stack
static AStatus arith_fast (AFunc* fs, Arith* a) {
    while (1) {
        AVal y;
        int some;
        AStatus st = fast_step(fs, &y, &some);
        if (st != A_OK) {
            return st;
        }
        if (!some) {
            return A_OK;
        }
        if (arith_each(y, a_nil(), a, &st) || st!=A_OK) {
            return st;
        }
    }
}

static AStatus sink_sum (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Arith a = { "sum", 0, a_int(0) };
    AFunc* fs = fast_src(arg(argc, argv, 0));
    if (fs != NULL) {
        if (arith_fast(fs, &a) != A_OK) {
            a_clr(&a.acc);
            return A_ERROR;
        }
        a_push(a.acc);
        return A_OK;
    }
    if (sink_walk("sum", arg(argc,argv,0), a_nil(), 1, arith_each, &a) != A_OK) {
        return A_ERROR;
    }
    a_push(a.acc);
    return A_OK;
}

static AStatus sink_mul (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Arith a = { "mul", 1, a_int(1) };
    AFunc* fs = fast_src(arg(argc, argv, 0));
    if (fs != NULL) {
        if (arith_fast(fs, &a) != A_OK) {
            a_clr(&a.acc);
            return A_ERROR;
        }
        a_push(a.acc);
        return A_OK;
    }
    if (sink_walk("mul", arg(argc,argv,0), a_nil(), 1, arith_each, &a) != A_OK) {
        return A_ERROR;
    }
    a_push(a.acc);
    return A_OK;
}

// min(F [, f]), max(F [, f]): the least or greatest first value,
// compared by itself or by f(the values); the first of those that tie
typedef struct {
    int  max;
    int  hasf;
    int  some;
    AVal x, by;
} Best;

static int best_each (AVal x, AVal r, void* ud, AStatus* st) {
    Best* b = ud;
    AVal by = b->hasf ? r : x;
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
        a_cpy(&b->x, x);
        a_cpy(&b->by, by);
    }
    return 0;
}

static AStatus best (const char* name, int max, int argc, AVal* argv) {
    AVal f = arg(argc, argv, 1);
    Best b = { max, f.type!=A_NIL, 0, a_nil(), a_nil() };
    AStatus st = sink_walk(name, arg(argc,argv,0), f, 1, best_each, &b);
    if (st == A_OK) {
        a_pushc(b.some ? b.x : a_nil());
    }
    a_clr(&b.x);
    a_clr(&b.by);
    return st;
}

static AStatus sink_min (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return best("min", 0, argc, argv);
}

static AStatus sink_max (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return best("max", 1, argc, argv);
}

// fold(F, acc, f): acc = f(acc, the values) at each step
static AStatus sink_fold (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal F = arg(argc, argv, 0);
    AVal f = arg(argc, argv, 2);
    if (want_it("fold", F)!=A_OK || want_fn("fold", f)!=A_OK) {
        return A_ERROR;
    }
    AVal acc = a_nil();
    a_cpy(&acc, arg(argc, argv, 1));
    AStatus st = A_OK;
    AFunc* fs = fast_src(F);
    while (1) {
        int base = a_top;
        a_pushc(acc);
        int n;
        if (fs != NULL) {
            AVal y;
            int some;
            if ((st = fast_step(fs, &y, &some)) != A_OK || !some) {
                a_settop(base);
                break;
            }
            a_pushc(y);
        } else {
            if ((st = pull(F, &n)) != A_OK) {
                a_settop(base);
                break;
            }
            if (n == 0) {
                a_settop(base);
                break;
            }
        }
        if ((st = a_call(f, base)) != A_OK) {
            break;
        }
        a_cpy(&acc, (a_top > base) ? a_stk[base] : a_nil());
        a_settop(base);
    }
    if (st != A_OK) {
        a_clr(&acc);
        return st;
    }
    a_push(acc);
    return A_OK;
}

// partition(F, f): two vectors of the first values, those for which f
// holds and the others (#86)
typedef struct {
    AVal yes, no;
} Part;

static int part_each (AVal x, AVal r, void* ud, AStatus* st) {
    Part* p = ud;
    AVal t = a_truthy(r) ? p->yes : p->no;
    *st = a_setindex(t, a_int(A_TAB_OF(t)->an), x);
    return 0;
}

static AStatus sink_partition (AFunc* self, int argc, AVal* argv) {
    (void) self;
    Part p = { a_tab(), a_tab() };
    if (sink_walk("partition", arg(argc,argv,0), arg(argc,argv,1), 0, part_each, &p) != A_OK) {
        a_dec(p.yes);
        a_dec(p.no);
        return A_ERROR;
    }
    a_push(p.yes);
    a_push(p.no);
    return A_OK;
}

// unzip(F): a vector for each value of the steps, as many as the values
// of the first step (#86)
static AStatus sink_unzip (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal F = arg(argc, argv, 0);
    if (want_it("unzip", F) != A_OK) {
        return A_ERROR;
    }
    AVal vs = a_tab();          // the vectors
    int m = -1;
    AStatus st = A_OK;
    while (1) {
        int base = a_top;
        int n;
        if ((st = pull(F, &n)) != A_OK || n == 0) {
            break;
        }
        if (m < 0) {
            m = n;
            for (int i=0; i<m; i++) {
                AVal t = a_tab();
                a_tab_set(A_TAB_OF(vs), a_int(i), t);
                a_dec(t);
            }
        }
        for (int i=0; i<m && st==A_OK; i++) {
            AVal t = a_tab_get(A_TAB_OF(vs), a_int(i));
            AVal x = (i < n) ? a_stk[base+i] : a_nil();
            if (x.type != A_NIL) {
                st = a_setindex(t, a_int(A_TAB_OF(t)->an), x);
            }
        }
        a_settop(base);
        if (st != A_OK) {
            break;
        }
    }
    if (st != A_OK) {
        a_dec(vs);
        return st;
    }
    if (m < 0) {
        a_dec(vs);
        a_push(a_nil());
        return A_OK;
    }
    for (int i=0; i<m; i++) {
        a_pushc(a_tab_get(A_TAB_OF(vs), a_int(i)));
    }
    a_dec(vs);
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// MODULE
///////////////////////////////////////////////////////////////////////////////

void atm_iter_mod (AVal iter) {
    AVal source = a_tab();
    field(source, "kv",     src_kv);
    field(source, "k",      src_k);
    field(source, "v",      src_v);
    field(source, "iv",     src_iv);
    field(source, "i",      src_i);
    field(source, "nv",     src_nv);
    field(source, "n",      src_n);
    field(source, "range",  src_range);
    field(source, "cycle",  src_cycle);
    field(source, "orbit",  src_orbit);
    field(source, "random", src_random);
    field(source, "slices", src_slices);
    AVal pipe = a_tab();
    field(pipe, "map",     pipe_map);
    field(pipe, "filter",  pipe_filter);
    field(pipe, "take",    pipe_take);
    field(pipe, "drop",    pipe_drop);
    field(pipe, "zip",     pipe_zip);
    field(pipe, "chain",   pipe_chain);
    field(pipe, "index",   pipe_index);
    field(pipe, "flatten", pipe_flatten);
    field(pipe, "scan",    pipe_scan);
    field(pipe, "dedup",   pipe_dedup);
    field(pipe, "slide",   pipe_slide);
    field(pipe, "group",   pipe_group);
    field(pipe, "split",   pipe_split);
    field(pipe, "join",    pipe_join);
    AVal sink = a_tab();
    field(sink, "first",     sink_first);
    field(sink, "count",     sink_count);
    field(sink, "sum",       sink_sum);
    field(sink, "mul",       sink_mul);
    field(sink, "min",       sink_min);
    field(sink, "max",       sink_max);
    field(sink, "any",       sink_any);
    field(sink, "all",       sink_all);
    field(sink, "fold",      sink_fold);
    field(sink, "partition", sink_partition);
    field(sink, "unzip",     sink_unzip);
    konst(iter, "source", source);
    konst(iter, "pipe",   pipe);
    konst(iter, "sink",   sink);
    a_dec(source);
    a_dec(pipe);
    a_dec(sink);
}
