// The library `iter` (atmos-iter#73d, #76, #89, #90): an iterator is a
// function `F` that gives its values at each call; it is used once. At
// the end it gives nil (or `nil, :done`), and `nil, :todo` when it has no
// value yet. The sources (`iter.v`, `iter.range`...) make one from a
// value, the pipes make one from another (each stage gets exactly what
// the previous one gave, and passes `:todo` on), and `iter.run` walks
// one to its last value. The old sinks (`count`, `sum`, `vector`...) are
// pipes that give one value at the end.

#include <math.h>

#include "lib.h"

///////////////////////////////////////////////////////////////////////////////
// HELPERS
///////////////////////////////////////////////////////////////////////////////

// A call of the iterator `F`: its values from `base` (the old top), and
// their number in `*n`; with no value, 0 at the end (no value, a first
// nil, `nil, :done`), or -1 for `nil, :todo` (atmos-iter#89).
static AStatus pull (AVal F, int* n) {
    int base = a_top;
    AStatus st;
    if (F.type==A_FUNCTION && A_FUNCTION_OF(F)->step && F.u.o->pinned!=A_FIN) {
        // a stage of `iter`: called directly (see AFunc.step)
        AFunc* f = A_FUNCTION_OF(F);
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
        int todo = a_is_todo(base);
        a_settop(base);
        *n = todo ? -1 : 0;
    }
    return A_OK;
}

// The step of a stage that got no value: `nil, :todo` for -1, nil (the
// end) for 0.
static AStatus ret_end (int n) {
    a_push(a_nil());
    if (n < 0) {
        a_pushc(atm_tag_todo);
    }
    return A_OK;
}

// A new table into the capture `slot` (not inlined: GCC takes the
// slot, just tested for nil, for its one-byte `type`, and warns).
static __attribute__((noinline)) void new_tab (AVal* slot) {
    *slot = a_tab();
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
    if (f.type != A_FUNCTION) {
        return a_error("invalid argument to '%s' : expected function : got %s",
            name, a_typename(f));
    }
    return A_OK;
}

// the iterator of a stage: a collection is refused (atmos-iter#74a)
static AStatus want_it (const char* name, AVal F) {
    if (F.type != A_FUNCTION) {
        return a_error("invalid argument to '%s' : expected iterator : got %s (use a source, as iter.v)",
            name, a_typename(F));
    }
    return A_OK;
}

static int is_coll (AVal x) {
    return x.type==A_TABLE || x.type >> 3 == A_SLICE >> 3 || x.type==A_BYTES || x.type==A_TASKS;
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
    AVal* c = A_FUNCTION_OF(it)->caps;
    for (int i=0; i<m; i++) {
        a_inc(vs[i]);
        c[i] = vs[i];
    }
    A_FUNCTION_OF(it)->step = 1;
    a_iter_tag(it, A_ITER_PIPE);
    a_func_scope(it);
    return it;
}

///////////////////////////////////////////////////////////////////////////////
// SOURCES
///////////////////////////////////////////////////////////////////////////////

// The source of a pattern with pipes, `await :X -> f` and `loop x on :X
// -> f` (atmos-await): the event that the pattern matched, once, or
// `nil, :todo` while it holds none. It also keeps the step that the pipes
// gave at that event, for the await to take (`$evget`).
// caps: the number of values of the event (nil: none), the number of
// values of the step (-1: none), the values of the step, and the values
// of the event: all of them, as a source of `iter` gives (multi M5)
#define EV_MAX 8
#define EV_VS  (2 + EV_MAX)
static AStatus ev_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[0].type == A_NIL) {
        return ret_end(-1);
    }
    int n = (int) c[0].u.i;
    c[0] = a_nil();
    for (int i=0; i<n; i++) {
        a_pushm(&c[EV_VS+i]);
    }
    return A_OK;
}

// `$evsrc()`: a new empty source of events
static AStatus ev_src (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    (void) argv;
    AVal F = it_new(ev_next, 2 + 2*EV_MAX, 0, NULL);
    a_iter_tag(F, A_ITER_SOURCE);
    A_FUNCTION_OF(F)->caps[1] = a_int(-1);
    a_push(F);
    return A_OK;
}

// The predicate of the pattern (PT_PIPE): the event into the source,
// and a pull of the pipes, in the context of the awaiting trail. With
// `nil, :todo`, the pattern goes on, with no wake; with a step or the
// end, it is satisfied, and the source keeps the step.
// caps: the source, the pipes
static AStatus ev_pred (AFunc* self, int argc, AVal* argv) {
    AVal* fc = A_FUNCTION_OF(self->caps[0])->caps;
    // no values: a pull with no event; an event `nil` is not seen, since
    // a first `nil` would end the source
    if (argc>0 && argv[0].type==A_NIL) {
        argc = 0;
    }
    if (argc > EV_MAX) {
        return a_error("invalid pipe : expected at most %d values", EV_MAX);
    }
    fc[0] = (argc > 0) ? a_int(argc) : a_nil();
    for (int i=0; i<argc; i++) {
        a_cpy(&fc[EV_VS+i], argv[i]);
    }
    int base = a_top;
    int n;
    AStatus st = pull(self->caps[1], &n);
    // what the pipes did not take
    if (fc[0].type != A_NIL) {
        for (int i=0; i<argc; i++) {
            a_clr(&fc[EV_VS+i]);
        }
    }
    fc[0] = a_nil();
    if (st != A_OK) {
        return st;
    }
    if (n < 0) {
        a_push(a_bool(0));
        return A_OK;
    }
    if (n > EV_MAX) {
        a_settop(base);
        return a_error("invalid pipe : expected at most %d values", EV_MAX);
    }
    fc[1] = a_int(n);
    for (int i=0; i<n; i++) {
        a_cpy(&fc[2+i], a_stk[base+i]);
    }
    a_settop(base);
    a_push(a_bool(1));
    return A_OK;
}

// `$evstep(F, P)`: the predicate of the source `F` and its pipes `P`
static AStatus ev_step (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    AVal f = a_func(ev_pred, 2);
    AVal* c = A_FUNCTION_OF(f)->caps;
    a_cpy(&c[0], argv[0]);
    a_cpy(&c[1], argv[1]);
    A_FUNCTION_OF(f)->step = 1;
    a_func_scope(f);
    a_push(f);
    return A_OK;
}

// `$evget(F)`: the step that the pipes gave to the await (nil for
// their end)
static AStatus ev_get (AFunc* self, int argc, AVal* argv) {
    (void) self;
    (void) argc;
    AVal* fc = A_FUNCTION_OF(argv[0])->caps;
    int n = (int) fc[1].u.i;
    fc[1] = a_int(-1);
    if (n <= 0) {
        return ret_end(0);
    }
    for (int i=0; i<n; i++) {
        a_pushm(&fc[2+i]);
    }
    return A_OK;
}

AVal atm_g_evsrc = A_NIL_INIT;
AVal atm_g_evstep = A_NIL_INIT;
AVal atm_g_evget = A_NIL_INIT;

static AVal ev_fn (AFn fn) {
    AVal f = a_func(fn, 0);
    A_FUNCTION_OF(f)->closed = 1;
    a_own(f);
    return f;
}

void atm_lib_ev_init (void) {
    atm_g_evsrc  = ev_fn(ev_src);
    atm_g_evstep = ev_fn(ev_step);
    atm_g_evget  = ev_fn(ev_get);
}

void atm_lib_ev_quit (void) {
    a_clr(&atm_g_evsrc);
    a_clr(&atm_g_evstep);
    a_clr(&atm_g_evget);
}

// kv, k, v: the native walk of a collection; caps: x, pos, k, v, mode
enum { M_KV, M_K, M_V };

static AStatus walk_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[0].type==A_TABLE && c[0].u.o->pinned!=A_FIN) {
        // a table: by its position alone, with no copy of the key and the
        // value (a key cleared in the walk stays as a dead key, #45a)
        uint32_t i = (c[1].type == A_NUMBER_INTEGER) ? (uint32_t) c[1].u.i : 0;
        AVal k, v;
        if (!a_tab_next(A_TABLE_OF(c[0]), &i, &k, &v)) {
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
    a_iter_tag(it, A_ITER_SOURCE);
    A_FUNCTION_OF(it)->caps[4] = a_int(mode);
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
    if (x.type!=A_TABLE && x.type >> 3 != A_SLICE >> 3 && x.type!=A_BYTES) {
        return a_error("invalid argument to '%s' : expected table or string : got %s",
            name, a_typename(x));
    }
    AVal it = it_new(vec_next, 3, 1, &x);
    a_iter_tag(it, A_ITER_SOURCE);
    A_FUNCTION_OF(it)->caps[1] = a_int(0);
    A_FUNCTION_OF(it)->caps[2] = a_bool(withv);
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
        if (c[2].type==A_NUMBER_INTEGER || c[2].type==A_NUMBER_FLOAT) {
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
    if (x.type != A_TABLE) {
        return a_error("invalid argument to '%s' : expected table : got %s",
            name, a_typename(x));
    }
    AVal it = it_new(named_next, 5, 1, &x);
    a_iter_tag(it, A_ITER_SOURCE);
    A_FUNCTION_OF(it)->caps[4] = a_bool(withv);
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
    a_iter_tag(it, A_ITER_SOURCE);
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
    a_iter_tag(it, A_ITER_SOURCE);
    A_FUNCTION_OF(it)->caps[4] = a_bool(0);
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
    a_iter_tag(it, A_ITER_SOURCE);
    A_FUNCTION_OF(it)->caps[2] = a_bool(0);
    a_push(it);
    return A_OK;
}

// random(seed [, a, b]): the numbers of the generator from `seed`, as
// math.random gives them (atmos-iter#62a); a nil seed, or none, is a seed
// of its own, other at each run (atmos-libs#38a); caps: state, a, b, nb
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
    for (int i=1; i<argc && i<3; i++) {
        if (!a_isnum(argv[i])) {
            return a_error("invalid argument to 'random' : expected number : got %s",
                a_typename(argv[i]));
        }
    }
    AVal sd = arg(argc, argv, 0);
    if (sd.type!=A_NIL && !a_isnum(sd)) {
        return a_error("invalid argument to 'random' : expected number : got %s",
            a_typename(sd));
    }
    AVal it = a_func(random_next, 4);
    a_iter_tag(it, A_ITER_SOURCE);
    A_FUNCTION_OF(it)->step = 1;
    AVal* c = A_FUNCTION_OF(it)->caps;
    c[0] = a_int((AInt) ((sd.type == A_NIL) ? atm_rng_auto() : atm_rng_seed(a_dbl(sd))));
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
    a_iter_tag(it, A_ITER_SOURCE);
    a_push(it);
    return A_OK;
}


///////////////////////////////////////////////////////////////////////////////
// PIPES
///////////////////////////////////////////////////////////////////////////////

// Each pipe passes `nil, :todo` on, and keeps its state in its captures,
// changed only after its upstream gave a value (atmos-iter#89).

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
    if (n <= 0) {
        return ret_end(n);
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
        if (n <= 0) {
            return ret_end(n);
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
        return ret_end(0);
    }
    int byf = (c[1].type == A_FUNCTION);
    if (!byf && c[2].u.i>=(int64_t)a_dbl(c[1])) {
        c[3] = a_bool(1);
        return ret_end(0);
    }
    int base = a_top;
    int n;
    if (pull(c[0], &n) != A_OK) {
        return A_ERROR;
    }
    if (n <= 0) {
        if (n == 0) {
            c[3] = a_bool(1);
        }
        return ret_end(n);
    }
    if (byf) {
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
            return ret_end(0);
        }
    } else {
        // counted after the value (atmos-iter#89)
        c[2] = a_int(c[2].u.i + 1);
    }
    return A_OK;
}

static AStatus take_drop_new (const char* name, AFn fn, int argc, AVal* argv) {
    if (want_it(name, arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal x = arg(argc, argv, 1);
    if (x.type!=A_FUNCTION && !a_isnum(x)) {
        return a_error("invalid argument to '%s' : expected number or function : got %s",
            name, a_typename(x));
    }
    AVal it = it_new(fn, 4, 2, argv);
    A_FUNCTION_OF(it)->caps[2] = a_int(0);
    A_FUNCTION_OF(it)->caps[3] = a_bool(0);
    a_push(it);
    return A_OK;
}

static AStatus pipe_take (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return take_drop_new("take", take_next, argc, argv);
}

// drop(F, n), drop(F, f): the steps after the first n, or from the first
// for which f fails; caps: F, n|f, count, past
static AStatus drop_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n <= 0) {
            return ret_end(n);
        }
        if (c[3].u.b) {
            return A_OK;
        }
        int skip;
        if (c[1].type == A_FUNCTION) {
            AVal r = a_nil();
            if (call_on(c[1], base, n, &r) != A_OK) {
                a_settop(base);
                return A_ERROR;
            }
            skip = a_truthy(r);
            a_dec(r);
        } else {
            skip = (c[2].u.i < (int64_t) a_dbl(c[1]));
            if (skip) {
                c[2] = a_int(c[2].u.i + 1);
            }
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

// nth(F, i): the step at position i (0, 1, 2...) of F, and then the end:
// drop(i) -> take(1) (atmos-iter#100); caps: F, i, count, done
static AStatus nth_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[3].u.b) {
        return ret_end(0);
    }
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n <= 0) {
            if (n == 0) {
                c[3] = a_bool(1);
            }
            return ret_end(n);
        }
        if (c[2].u.i == c[1].u.i) {
            c[3] = a_bool(1);
            return A_OK;
        }
        // counted after the value (atmos-iter#89)
        c[2] = a_int(c[2].u.i + 1);
        a_settop(base);
    }
}

static AStatus pipe_nth (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("nth", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal i = arg(argc, argv, 1);
    int64_t k;
    if (!a_isnum(i) || !a_toint(i, &k) || k<0) {
        return a_error("invalid argument to 'nth' : expected non-negative integer : got %s",
            a_typename(i));
    }
    AVal it = it_new(nth_next, 4, 1, argv);
    A_FUNCTION_OF(it)->caps[1] = a_int(k);
    A_FUNCTION_OF(it)->caps[2] = a_int(0);
    A_FUNCTION_OF(it)->caps[3] = a_bool(0);
    a_push(it);
    return A_OK;
}

// zip(F1, F2, ...): the first value of each, until one ends; caps: the m
// iterators, then the value of each already pulled (nil if none), so
// that a `:todo` of one does not lose the value of another
static AStatus zip_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int m = self->ncap / 2;
    for (int i=0; i<m; i++) {
        if (c[m+i].type != A_NIL) {
            continue;
        }
        int b = a_top;
        int n;
        if (pull(c[i], &n) != A_OK) {
            return A_ERROR;
        }
        if (n <= 0) {
            return ret_end(n);
        }
        // the first value moves into the capture, the others go
        c[m+i] = a_stk[b];
        for (int j=b+1; j<a_top; j++) {
            a_dec(a_stk[j]);
        }
        a_top = b;
    }
    for (int i=0; i<m; i++) {
        a_push(c[m+i]);
        c[m+i] = a_nil();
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
    a_push(it_new(zip_next, 2*argc, argc, argv));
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
        if (n < 0) {
            return ret_end(n);
        }
        c[m] = a_int(c[m].u.i + 1);
    }
    return ret_end(0);
}

static AStatus pipe_chain (AFunc* self, int argc, AVal* argv) {
    (void) self;
    for (int i=0; i<argc; i++) {
        if (want_it("chain", argv[i]) != A_OK) {
            return A_ERROR;
        }
    }
    AVal it = it_new(chain_next, argc+1, argc, argv);
    A_FUNCTION_OF(it)->caps[argc] = a_int(0);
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
    if (n <= 0) {
        a_settop(base);
        return ret_end(n);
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
    A_FUNCTION_OF(it)->caps[1] = a_int(0);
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
        if (c[2].type == A_FUNCTION) {
            int n;
            if (pull(c[2], &n) != A_OK) {
                return A_ERROR;
            }
            if (n > 0) {
                return A_OK;
            }
            if (n < 0) {
                return ret_end(n);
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
        if (n <= 0) {
            return ret_end(n);
        }
        AVal in;
        if (c[1].type == A_FUNCTION) {
            if (call_on(c[1], base, n, &in) != A_OK) {
                a_settop(base);
                return A_ERROR;
            }
        } else {
            in = a_stk[base];
            a_inc(in);
        }
        a_settop(base);
        if (in.type!=A_FUNCTION && !is_coll(in)) {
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
    if (n <= 0) {
        a_settop(base);
        return ret_end(n);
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
    if (f.type == A_FUNCTION) {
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
        if (n <= 0) {
            return ret_end(n);
        }
        AVal key;
        if (step_key(c[2], base, n, &key) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        int seen;
        if (all) {
            seen = (key.type!=A_NIL && a_tab_get(A_TABLE_OF(c[3]), key).type!=A_NIL);
            if (!seen && key.type!=A_NIL) {
                a_tab_set(A_TABLE_OF(c[3]), key, a_bool(1));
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
    a_iter_tag(it, A_ITER_PIPE);
    A_FUNCTION_OF(it)->step = 1;
    AVal* c = A_FUNCTION_OF(it)->caps;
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

// slide(F, n, s): windows of n first values, each a new vector, the
// next one s values after the start of the last (#83a, #101): with s < n
// they overlap (`slide(2, 1)`: pairs in a row), with s = n they are
// blocks, with s > n values are skipped between them. Blocks (s >= n)
// give the last one even if shorter; windows (s < n) only full ones.
// caps: F, n, s, window, values to skip, done
static AStatus slide_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int64_t m = c[1].u.i;
    int64_t s = c[2].u.i;
    if (c[5].u.b) {
        return ret_end(0);
    }
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n < 0) {
            return ret_end(n);
        }
        if (n == 0) {
            c[5] = a_bool(1);
            if (s>=m && A_TABLE_OF(c[3])->an>0) {
                a_push(c[3]);           // the last block, shorter
                c[3] = a_nil();
                return A_OK;
            }
            return ret_end(0);
        }
        if (c[4].u.i > 0) {
            c[4] = a_int(c[4].u.i - 1);
            a_settop(base);
            continue;
        }
        AStatus st = a_setindex(c[3], a_int(A_TABLE_OF(c[3])->an), a_stk[base]);
        a_settop(base);
        if (st != A_OK) {
            return st;
        }
        if ((int64_t) A_TABLE_OF(c[3])->an == m) {
            // the window goes out; the next starts s values after it
            AVal out = c[3];
            new_tab(&c[3]);
            if (s < m) {
                ATab* w = A_TABLE_OF(out);
                for (int64_t i=s; i<m; i++) {
                    a_tab_set(A_TABLE_OF(c[3]), a_int(i-s), w->arr[i]);
                }
            } else {
                c[4] = a_int(s - m);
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
    AVal st = arg(argc, argv, 2);
    if (m.type!=A_NUMBER_INTEGER || m.u.i<1 || st.type!=A_NUMBER_INTEGER || st.u.i<1) {
        return a_error("invalid argument to 'slide' : expected size and step, positive integers");
    }
    AVal it = a_func(slide_next, 6);
    a_iter_tag(it, A_ITER_PIPE);
    A_FUNCTION_OF(it)->step = 1;
    AVal* c = A_FUNCTION_OF(it)->caps;
    a_inc(argv[0]);
    c[0] = argv[0];
    c[1] = m;
    c[2] = st;
    new_tab(&c[3]);
    c[4] = a_int(0);
    c[5] = a_bool(0);
    a_func_scope(it);
    a_push(it);
    return A_OK;
}

// Appends `x` to the vector `t`.
static AStatus push_to (AVal t, AVal x) {
    return a_setindex(t, a_int(A_TABLE_OF(t)->an), x);
}

// group(F [, f]): the first values in a row with the same key (f, or
// themselves), each run a new vector; caps: F, f, run, key, done
static AStatus group_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[4].u.b) {
        return ret_end(0);
    }
    if (c[2].type == A_NIL) {
        new_tab(&c[2]);
    }
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n < 0) {
            return ret_end(n);
        }
        if (n == 0) {
            c[4] = a_bool(1);
            if (A_TABLE_OF(c[2])->an == 0) {
                return ret_end(0);
            }
            a_push(c[2]);
            c[2] = a_nil();
            return A_OK;
        }
        AVal key;
        if (step_key(c[1], base, n, &key) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        AVal x = a_stk[base];
        a_inc(x);
        a_settop(base);
        AVal out = a_nil();
        if (A_TABLE_OF(c[2])->an>0 && !a_eq(c[3], key)) {
            // a new run: the one so far goes out
            out = c[2];
            new_tab(&c[2]);
        }
        AStatus st = push_to(c[2], x);
        a_dec(x);
        a_set(&c[3], key);
        if (st != A_OK) {
            a_clr(&out);
            return st;
        }
        if (out.type != A_NIL) {
            a_push(out);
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
    AVal it = it_new(group_next, 5, (argc < 2) ? argc : 2, argv);
    A_FUNCTION_OF(it)->caps[4] = a_bool(0);
    a_push(it);
    return A_OK;
}

// split(F, sep): the first values between those equal to `sep`, each
// piece a new vector, copied (#87b); caps: F, sep, piece, done
static AStatus split_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    if (c[3].u.b) {
        return ret_end(0);
    }
    if (c[2].type == A_NIL) {
        new_tab(&c[2]);
    }
    while (1) {
        int base = a_top;
        int n;
        if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n < 0) {
            return ret_end(n);
        }
        if (n == 0) {
            c[3] = a_bool(1);
            a_push(c[2]);           // the last piece, maybe empty
            c[2] = a_nil();
            return A_OK;
        }
        AVal x = a_stk[base];
        if (a_eq(x, c[1])) {
            a_settop(base);
            a_push(c[2]);
            new_tab(&c[2]);
            return A_OK;
        }
        AStatus st = push_to(c[2], x);
        a_settop(base);
        if (st != A_OK) {
            return st;
        }
    }
}

static AStatus pipe_split (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (want_it("split", arg(argc, argv, 0)) != A_OK) {
        return A_ERROR;
    }
    AVal it = it_new(split_next, 4, (argc < 2) ? argc : 2, argv);
    A_FUNCTION_OF(it)->caps[3] = a_bool(0);
    a_push(it);
    return A_OK;
}

// join(F, sep): the elements of the sequences of F one after the other,
// with `sep` between them (atmos-libs); caps: F, sep, pos, k, e. Its walk
// of F is the walk of a loop, which pulls again after `:todo`.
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
// RESULTS: pipes that give one value at the end (atmos-iter#89)
///////////////////////////////////////////////////////////////////////////////

// A source of one value over a range or a collection (`range`, `k`,
// `v`), which `sum` and `mul` step themselves, with no call per element
// (atmos-lang set B): the numbers of a range walk as a loop walks them.
static inline AFunc* fast_src (AVal F) {
    if (F.type!=A_FUNCTION || !A_FUNCTION_OF(F)->step) {
        return NULL;
    }
    AFunc* s = A_FUNCTION_OF(F);
    if (s->fn==range_next || (s->fn==walk_next && s->caps[4].u.i!=M_KV)) {
        return s;
    }
    return NULL;
}

// A step of a fast source: its value in `*x` (borrowed), or `*some` 0 at
// the end.
static inline __attribute__((always_inline)) AStatus fast_step (AFunc* s, AVal* x, int* some) {
    AVal* c = s->caps;
    if (s->fn == range_next) {
        AStatus st = a_next(c[0], c[1], c[2], &c[3], &c[4], &c[5]);
        *x    = c[4];
        *some = (c[4].type != A_NIL);
        return st;
    }
    int keys = (c[4].u.i == M_K);
    if (c[0].type==A_TABLE && c[0].u.o->pinned!=A_FIN) {
        uint32_t i = (c[1].type == A_NUMBER_INTEGER) ? (uint32_t) c[1].u.i : 0;
        AVal k, v;
        *some = a_tab_next(A_TABLE_OF(c[0]), &i, &k, &v);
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

// The kinds of results. Their captures: F, f, acc, acc2, emitted, kind,
// some (min, max) or the number of vectors (unzip).
enum { R_COUNT, R_SUM, R_MUL, R_MIN, R_MAX, R_ANY, R_ALL, R_FOLD,
       R_PARTITION, R_UNZIP, R_VECTOR, R_TABLE };

static const char* R_NAMES[] = { "count", "sum", "mul", "min", "max", "any",
    "all", "fold", "partition", "unzip", "vector", "table" };

static AStatus acc_num (int kind, AVal* acc, AVal x) {
    if (!a_isnum(x)) {
        return a_error("invalid argument to '%s' : expected number : got %s",
            R_NAMES[kind], a_typename(x));
    }
    return (kind == R_MUL) ? a_mul(acc, *acc, x) : a_add(acc, *acc, x);
}

// The value of a result at the end of its iterator.
static AStatus acc_emit (AVal* c, int kind) {
    switch (kind) {
        case R_MIN:
        case R_MAX:
            if (!c[6].u.b) {
                return ret_end(0);
            }
            a_pushc(c[2]);
            return A_OK;
        case R_ANY:
            a_push(a_bool(0));
            return A_OK;
        case R_ALL:
            a_push(a_bool(1));
            return A_OK;
        case R_PARTITION:
            a_pushc(c[2]);
            a_pushc(c[3]);
            return A_OK;
        case R_UNZIP: {
            int m = (int) c[6].u.i;
            if (m == 0) {
                return ret_end(0);
            }
            for (int i=0; i<m; i++) {
                a_pushc(A_TABLE_OF(c[2])->arr[i]);
            }
            return A_OK;
        }
        default:
            a_pushc(c[2]);
            return A_OK;
    }
}

static AStatus acc_next (AFunc* self, int argc, AVal* argv) {
    (void) argc;
    (void) argv;
    AVal* c = self->caps;
    int kind = (int) c[5].u.i;
    if (c[4].u.b) {
        return ret_end(0);              // given already
    }
    AFunc* fs = (kind==R_SUM || kind==R_MUL) ? fast_src(c[0]) : NULL;
    if (fs != NULL) {
        while (1) {
            AVal y;
            int some;
            AStatus st = fast_step(fs, &y, &some);
            if (st != A_OK) {
                return st;
            }
            if (!some) {
                break;
            }
            if ((st = acc_num(kind, &c[2], y)) != A_OK) {
                return st;
            }
        }
        c[4] = a_bool(1);
        return acc_emit(c, kind);
    }
    // over a fast source, its values are stepped here, with no call
    fs = fast_src(c[0]);
    while (1) {
        int base = a_top;
        int n;
        if (fs != NULL) {
            AVal y;
            int some;
            if (fast_step(fs, &y, &some) != A_OK) {
                return A_ERROR;
            }
            n = some;
            if (some) {
                a_pushc(y);
            }
        } else if (pull(c[0], &n) != A_OK) {
            return A_ERROR;
        }
        if (n < 0) {
            return ret_end(n);
        }
        if (n == 0) {
            c[4] = a_bool(1);
            return acc_emit(c, kind);
        }
        AStatus st = A_OK;
        if (kind == R_FOLD) {
            // f(acc, the values)
            int fb = a_top;
            a_pushc(c[2]);
            for (int i=0; i<n; i++) {
                a_pushc(a_stk[base+i]);
            }
            if ((st = a_call(c[1], fb)) != A_OK) {
                a_settop(base);
                return st;
            }
            a_cpy(&c[2], (a_top > fb) ? a_stk[fb] : a_nil());
            a_settop(base);
            continue;
        }
        if (kind == R_UNZIP) {
            if (c[2].type == A_NIL) {
                new_tab(&c[2]);
                c[6] = a_int(n);
                for (int i=0; i<n; i++) {
                    AVal t = a_tab();
                    a_tab_set(A_TABLE_OF(c[2]), a_int(i), t);
                    a_dec(t);
                }
            }
            int m = (int) c[6].u.i;
            for (int i=0; i<m && st==A_OK; i++) {
                AVal x = (i < n) ? a_stk[base+i] : a_nil();
                if (x.type != A_NIL) {
                    st = push_to(A_TABLE_OF(c[2])->arr[i], x);
                }
            }
            a_settop(base);
            if (st != A_OK) {
                return st;
            }
            continue;
        }
        if (kind == R_TABLE) {
            if (n<2 || a_stk[base+1].type==A_NIL) {
                a_settop(base);
                return a_error("invalid argument to 'table' : expected a key and a value");
            }
            st = a_setindex(c[2], a_stk[base], a_stk[base+1]);
            a_settop(base);
            if (st != A_OK) {
                return st;
            }
            continue;
        }
        AVal r = a_nil();
        if (c[1].type == A_FUNCTION) {
            if ((st = call_on(c[1], base, n, &r)) != A_OK) {
                a_settop(base);
                return st;
            }
        }
        AVal x = a_stk[base];
        a_inc(x);
        a_settop(base);
        int stop = 0;
        switch (kind) {
            case R_COUNT:
                if (c[1].type!=A_FUNCTION || a_truthy(r)) {
                    c[2] = a_int(c[2].u.i + 1);
                }
                break;
            case R_SUM:
            case R_MUL:
                st = acc_num(kind, &c[2], x);
                break;
            case R_MIN:
            case R_MAX: {
                AVal by = (c[1].type == A_FUNCTION) ? r : x;
                int better = !c[6].u.b;
                if (!better) {
                    AVal lt = a_nil();
                    st = (kind == R_MAX) ? a_lt(&lt, c[3], by) : a_lt(&lt, by, c[3]);
                    better = (st == A_OK) && a_truthy(lt);
                }
                if (better) {
                    c[6] = a_bool(1);
                    a_cpy(&c[2], x);
                    a_cpy(&c[3], by);
                }
                break;
            }
            case R_ANY:
                if (a_truthy(r)) {
                    a_push(a_bool(1));
                    stop = 1;
                }
                break;
            case R_ALL:
                if (!a_truthy(r)) {
                    a_push(a_bool(0));
                    stop = 1;
                }
                break;
            case R_PARTITION:
                st = push_to(a_truthy(r) ? c[2] : c[3], x);
                break;
            case R_VECTOR:
                st = push_to(c[2], x);
                break;
        }
        a_dec(x);
        a_dec(r);
        if (st != A_OK) {
            return st;
        }
        if (stop) {
            c[4] = a_bool(1);
            return A_OK;
        }
    }
}

// A result over F, with `f` (required, optional, or none) and its
// initial accumulators.
enum { F_NONE, F_OPT, F_REQ };

static AStatus acc_new (int kind, int fmode, AVal F, AVal f, AVal acc, AVal acc2) {
    const char* name = R_NAMES[kind];
    if (want_it(name, F) != A_OK) {
        return A_ERROR;
    }
    if (fmode==F_REQ || (fmode==F_OPT && f.type!=A_NIL)) {
        if (want_fn(name, f) != A_OK) {
            return A_ERROR;
        }
    } else {
        f = a_nil();
    }
    AVal it = a_func(acc_next, 7);
    a_iter_tag(it, A_ITER_SINK);
    A_FUNCTION_OF(it)->step = 1;
    AVal* c = A_FUNCTION_OF(it)->caps;
    a_inc(F);
    a_inc(f);
    c[0] = F;
    c[1] = f;
    c[2] = acc;                         // owned
    c[3] = acc2;                        // owned
    c[4] = a_bool(0);
    c[5] = a_int(kind);
    c[6] = a_int(0);
    a_func_scope(it);
    a_push(it);
    return A_OK;
}

#define ARG(i) arg(argc, argv, i)

static AStatus res_count (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_COUNT, F_OPT, ARG(0), ARG(1), a_int(0), a_nil());
}
static AStatus res_sum (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_SUM, F_NONE, ARG(0), a_nil(), a_int(0), a_nil());
}
static AStatus res_mul (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_MUL, F_NONE, ARG(0), a_nil(), a_int(1), a_nil());
}
static AStatus res_min (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_MIN, F_OPT, ARG(0), ARG(1), a_nil(), a_nil());
}
static AStatus res_max (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_MAX, F_OPT, ARG(0), ARG(1), a_nil(), a_nil());
}
static AStatus res_any (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_ANY, F_REQ, ARG(0), ARG(1), a_nil(), a_nil());
}
static AStatus res_all (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_ALL, F_REQ, ARG(0), ARG(1), a_nil(), a_nil());
}
// fold(F, acc, f)
static AStatus res_fold (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal acc = ARG(1);
    a_inc(acc);
    if (acc_new(R_FOLD, F_REQ, ARG(0), ARG(2), acc, a_nil()) != A_OK) {
        a_dec(acc);
        return A_ERROR;
    }
    return A_OK;
}
static AStatus res_partition (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal a = a_tab();
    AVal b = a_tab();
    if (acc_new(R_PARTITION, F_REQ, ARG(0), ARG(1), a, b) != A_OK) {
        a_dec(a);
        a_dec(b);
        return A_ERROR;
    }
    return A_OK;
}
static AStatus res_unzip (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return acc_new(R_UNZIP, F_NONE, ARG(0), a_nil(), a_nil(), a_nil());
}
static AStatus res_vector (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal t = a_tab();
    if (acc_new(R_VECTOR, F_NONE, ARG(0), a_nil(), t, a_nil()) != A_OK) {
        a_dec(t);
        return A_ERROR;
    }
    return A_OK;
}
static AStatus res_table (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal t = a_tab();
    if (acc_new(R_TABLE, F_NONE, ARG(0), a_nil(), t, a_nil()) != A_OK) {
        a_dec(t);
        return A_ERROR;
    }
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// RUN
///////////////////////////////////////////////////////////////////////////////

// run(F): the one loop of `iter` (atmos-iter#89): pulls F until its end,
// again after `:todo`, and gives the values of its last step (nil if
// none).
static AStatus iter_run (AFunc* self, int argc, AVal* argv) {
    (void) self;
    AVal F = arg(argc, argv, 0);
    if (want_it("run", F) != A_OK) {
        return A_ERROR;
    }
    int base = a_top;
    int m = 0;
    while (1) {
        int b = a_top;
        int n;
        if (pull(F, &n) != A_OK) {
            a_settop(base);
            return A_ERROR;
        }
        if (n < 0) {
            continue;
        }
        if (n == 0) {
            break;
        }
        // the last step replaces the one before
        for (int i=0; i<m; i++) {
            a_dec(a_stk[base+i]);
        }
        for (int i=0; i<n; i++) {
            a_stk[base+i] = a_stk[b+i];
        }
        a_top = base + n;
        m = n;
    }
    if (m == 0) {
        a_push(a_nil());
    }
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// MODULE
///////////////////////////////////////////////////////////////////////////////

// One module (atmos-iter#90): sources, pipes, results and `run`.
void atm_iter_mod (AVal iter) {
    // sources
    field(iter, "kv",     src_kv);
    field(iter, "k",      src_k);
    field(iter, "v",      src_v);
    field(iter, "iv",     src_iv);
    field(iter, "i",      src_i);
    field(iter, "nv",     src_nv);
    field(iter, "n",      src_n);
    field(iter, "range",  src_range);
    field(iter, "cycle",  src_cycle);
    field(iter, "orbit",  src_orbit);
    field(iter, "random", src_random);
    field(iter, "slices", src_slices);
    // pipes
    field(iter, "map",     pipe_map);
    field(iter, "filter",  pipe_filter);
    field(iter, "take",    pipe_take);
    field(iter, "drop",    pipe_drop);
    field(iter, "nth",     pipe_nth);
    field(iter, "zip",     pipe_zip);
    field(iter, "chain",   pipe_chain);
    field(iter, "index",   pipe_index);
    field(iter, "flatten", pipe_flatten);
    field(iter, "scan",    pipe_scan);
    field(iter, "dedup",   pipe_dedup);
    field(iter, "slide",   pipe_slide);
    field(iter, "group",   pipe_group);
    field(iter, "split",   pipe_split);
    field(iter, "join",    pipe_join);
    // results: pipes that give one value at the end
    field(iter, "count",     res_count);
    field(iter, "sum",       res_sum);
    field(iter, "mul",       res_mul);
    field(iter, "min",       res_min);
    field(iter, "max",       res_max);
    field(iter, "any",       res_any);
    field(iter, "all",       res_all);
    field(iter, "fold",      res_fold);
    field(iter, "partition", res_partition);
    field(iter, "unzip",     res_unzip);
    field(iter, "vector",    res_vector);
    field(iter, "table",     res_table);
    // the loop
    field(iter, "run", iter_run);
}
