// Tables.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "atmos.h"

#define EMPTY (-1)

// A dead key (see hdel) holds its key only if it is not a table, a task or
// another object that could hold the table back (a table as its own key):
// such a key is kept as a bare address, only compared, never read.
#define DEAD_OWNS(k) ((k).type < A_TABLE && (k).type != A_NATIVE_RESOURCE)

AVal a_tab (void) {
    ATab* t = calloc(1, sizeof(ATab));
    t->hdr.rc   = 1;
    t->hdr.type = A_TABLE;
    A_THR_NEW(&t->hdr);
    return a_obj(&t->hdr);
}

void a_tab_clear (ATab* t) {
    // the table is emptied first: releasing an entry may reach it again
    AVal*    arr  = t->arr;
    AEnt*    ents = t->ents;
    uint32_t an   = t->an;
    uint32_t en   = t->en;
    free(t->idx);
    t->arr  = NULL;
    t->ents = NULL;
    t->idx  = NULL;
    t->an = t->acap = 0;
    t->en = t->ecap = t->elive = t->icap = 0;
    for (uint32_t i=0; i<an; i++) {
        a_dec(arr[i]);
    }
    for (uint32_t i=0; i<en; i++) {
        if (ents[i].v.type!=A_NIL || DEAD_OWNS(ents[i].k)) {
            a_dec(ents[i].k);
        }
        a_dec(ents[i].v);
    }
    free(arr);
    free(ents);
}

void a_tab_free (ATab* t) {
    a_tab_clear(t);
}

///////////////////////////////////////////////////////////////////////////////
// HASH PART
///////////////////////////////////////////////////////////////////////////////

static uint32_t hash (AVal k) {
    uint64_t x;
    switch (k.type) {
        case A_BOOLEAN:
            x = k.u.b + 1;
            break;
        case A_NUMBER_INTEGER:
            x = (uint64_t) k.u.i;
            break;
        case A_NUMBER_FLOAT:
            {
                double d = k.u.n;
                memcpy(&x, &d, sizeof(x));
            }
            break;
        case A_BYTES:
        case A_TAG: case A_TAG_GOTO:
            return A_BYTES_OF(k)->hash;
        default:
            x = (uint64_t)(uintptr_t) k.u.o;
            break;
    }
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return (uint32_t) x;
}

// The same key: a string key is matched by identity, as any reference
// (atmos#88, anticipating atmos-strings #3, #8a); a dictionary by text is
// keyed by `to.tag(s)`.
static inline int key_eq (AVal a, AVal b) {
    return a.type==b.type && (a.type<A_TAG ? a_eq(a,b) : a.u.o==b.u.o);
}

// Position in `idx` of the key, or of the empty slot where it goes.
static uint32_t probe (ATab* t, AVal k) {
    uint32_t i = hash(k) & (t->icap - 1);
    while (1) {
        int32_t e = t->idx[i];
        if (e == EMPTY) {
            return i;
        }
        if (key_eq(t->ents[e].k, k)) {
            return i;
        }
        i = (i + 1) & (t->icap - 1);
    }
}

// Drops the tombstones, keeping the insertion order, and rebuilds the
// index with room for one more entry.
static void rehash (ATab* t) {
    uint32_t n = 0;
    for (uint32_t i=0; i<t->en; i++) {
        if (t->ents[i].v.type != A_NIL) {
            t->ents[n++] = t->ents[i];
        } else if (DEAD_OWNS(t->ents[i].k)) {
            // a dead key (see hdel) goes now
            a_dec(t->ents[i].k);
        }
    }
    t->en = n;

    uint32_t cap = 4;
    while (cap < (n+1)*2) {
        cap *= 2;
    }
    if (cap != t->icap) {
        t->icap = cap;
        t->ecap = cap / 2;
        t->idx  = realloc(t->idx,  cap * sizeof(int32_t));
        t->ents = realloc(t->ents, t->ecap * sizeof(AEnt));
    }
    for (uint32_t i=0; i<t->icap; i++) {
        t->idx[i] = EMPTY;
    }
    for (uint32_t i=0; i<n; i++) {
        t->idx[probe(t, t->ents[i].k)] = i;
    }
}

static AVal hget (ATab* t, AVal k) {
    if (t->elive == 0) {
        return a_nil();
    }
    int32_t e = t->idx[probe(t, k)];
    return (e == EMPTY) ? a_nil() : t->ents[e].v;
}

// Removes a key, returning its value (owned), or nil.
static AVal hdel (ATab* t, AVal k) {
    if (t->elive == 0) {
        return a_nil();
    }
    int32_t e = t->idx[probe(t, k)];
    if (e==EMPTY || t->ents[e].v.type==A_NIL) {
        return a_nil();
    }
    // the entry stays as a dead key, with its key and a nil value, until
    // the next rehash (as in Lua): a walk past the key just cleared still
    // finds its place (atmos-iter#45a)
    AVal v = t->ents[e].v;
    t->ents[e].v = a_nil();
    if (!DEAD_OWNS(t->ents[e].k)) {
        a_dec(t->ents[e].k);
    }
    t->elive--;
    return v;
}

static void hset (ATab* t, AVal k, AVal v) {
    if (v.type == A_NIL) {
        a_dec(hdel(t, k));
        return;
    }
    if (t->icap > 0) {
        int32_t e = t->idx[probe(t, k)];
        if (e!=EMPTY && t->ents[e].v.type!=A_NIL) {
            a_cpy(&t->ents[e].v, v);
            return;
        }
        if (e != EMPTY) {
            // a dead key set again goes to the end, as a new key: its
            // entry becomes a tombstone, which keeps its index slot, so
            // probes go through it
            if (DEAD_OWNS(t->ents[e].k)) {
                a_dec(t->ents[e].k);
            }
            t->ents[e].k = a_nil();
        }
    }
    if (t->en == t->ecap) {
        rehash(t);
    }
    a_inc(k);
    a_inc(v);
    t->ents[t->en].k = k;
    t->ents[t->en].v = v;
    t->idx[probe(t, k)] = t->en;
    t->en++;
    t->elive++;
}

///////////////////////////////////////////////////////////////////////////////
// ARRAY PART
///////////////////////////////////////////////////////////////////////////////

// A float key with an integral value is the same key as the integer.
static AVal norm (AVal k) {
    return (k.type == A_NUMBER_FLOAT) ? a_numi(k.u.n) : k;
}

// Array index of a normalized key, or -1.
static int64_t aidx (AVal k) {
    if (k.type==A_NUMBER_INTEGER && k.u.i>=0
#if A_INT_BITS > 32
        && k.u.i<4294967296LL
#endif
    ) {
        return k.u.i;
    }
    return -1;
}

static void apush (ATab* t, AVal v) {
    if (t->an == t->acap) {
        t->acap = (t->acap == 0) ? 4 : t->acap*2;
        t->arr  = realloc(t->arr, t->acap * sizeof(AVal));
    }
    t->arr[t->an++] = v;
}

///////////////////////////////////////////////////////////////////////////////

AVal a_tab_get (ATab* t, AVal k) {
    k = norm(k);
    int64_t i = aidx(k);
    if (i>=0 && i<t->an) {
        return t->arr[i];
    }
    return hget(t, k);
}

#if defined(ATM_THREAD) && defined(ATM_DEBUG)
static void shr_leak (ATab* t, AVal k, AVal v) {
    uint32_t m = A_SHR_IS(&t->hdr) ? t->hdr.clin : 0;
    AVal xs[2] = { k, v };
    for (int i=0; i<2; i++) {
        AVal x = xs[i];
        if (!A_DYN(x)) {
            continue;
        }
        uint32_t mx = A_SHR_IS(x.u.o) ? x.u.o->clin : 0;
        if (mx!=m && (mx!=0 || !a_is_frozen(x)) && a_shr_leak==0) {
            a_shr_leak = a_lin;
        }
    }
}
#endif

void a_tab_set (ATab* t, AVal k, AVal v) {
#if defined(ATM_THREAD) && defined(ATM_DEBUG)
    // only in the library of --debug=asan (the author, 2026-12-13): the
    // compiler and the lock already close the ways out of a box
    if (a_shr_held) {
        shr_leak(t, k, v);
    }
#endif
    k = norm(k);
    int64_t i = aidx(k);
    if (i>=0 && i<t->an) {
        a_cpy(&t->arr[i], v);
        // the last element is never nil
        while (t->an>0 && t->arr[t->an-1].type==A_NIL) {
            t->an--;
        }
    } else if (i>=0 && i==t->an) {
        if (v.type == A_NIL) {
            return;
        }
        a_inc(v);
        apush(t, v);
        // the keys that follow move in from the hash part
        while (t->elive > 0) {
            AVal x = hdel(t, a_int(t->an));
            if (x.type == A_NIL) {
                break;
            }
            apush(t, x);
        }
    } else {
        hset(t, k, v);
    }
}

// A position in the other keys has this bit, so that a walk there does
// not depend on the size of the array part: a loop may clear the last
// index (the array part shrinks) or the current key while it walks.
#define POS_HASH 0x80000000u

int a_tab_next (ATab* t, uint32_t* pos, AVal* k, AVal* v) {
    if (!(*pos & POS_HASH)) {
        while (*pos < t->an) {
            uint32_t i = (*pos)++;
            if (t->arr[i].type != A_NIL) {
                *k = a_int(i);
                *v = t->arr[i];
                return 1;
            }
        }
        *pos = POS_HASH;
    }
    while ((*pos & ~POS_HASH) < t->en) {
        AEnt* e = &t->ents[(*pos)++ & ~POS_HASH];
        if (e->v.type != A_NIL) {
            *k = e->k;
            *v = e->v;
            return 1;
        }
    }
    return 0;
}

int a_tab_after (ATab* t, AVal k, uint32_t* pos) {
    if (k.type == A_NIL) {
        *pos = 0;
        return 1;
    }
    k = norm(k);
    int64_t i = aidx(k);
    if (i>=0 && i<t->an) {
        *pos = i + 1;
        return 1;
    }
    int32_t e = (t->icap == 0) ? EMPTY : t->idx[probe(t, k)];
    if (e != EMPTY) {
        // a live key, or a dead key just cleared (atmos-iter#45a)
        *pos = POS_HASH | (uint32_t)(e + 1);
        return 1;
    }
    if (i>=0 && i<t->acap) {
        // an index of the array part just cleared, which shrank it: the
        // walk goes on in the other keys (atmos-iter#45a)
        *pos = POS_HASH;
        return 1;
    }
    return 0;
}

///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// STRINGS AS VECTORS OF BYTES (atmos-strings #2b, #4)
///////////////////////////////////////////////////////////////////////////////

AStatus a_err_frozen_str (AVal s) {
    return a_error("invalid set : %s bytes", a_frozen_name(s));
}

// The position `k` in the string `s`.
static AStatus str_pos (AVal s, AVal k, int64_t* i) {
    if (a_is_fin(s)) {
        return a_err_fin(s);
    }
    if (!a_isnum(k) || !a_toint(k,i)) {
        return a_error("invalid index : expected integer : got %s",
            a_typename(k));
    }
    return A_OK;
}

// s@k: the byte at `k`, an integer, or nil out of the string.
static AStatus str_index (AVal* dst, AVal s, AVal k) {
    int64_t i;
    if (str_pos(s, k, &i) != A_OK) {
        return A_ERROR;
    }
    AStr* x = A_BYTES_OF(s);
    if (i>=0 && i<(int64_t)x->len) {
        a_set(dst, a_int((unsigned char) x->s[i]));
    } else {
        a_clr(dst);
    }
    return A_OK;
}

// set s@k = v: a write takes what a read gives, a byte 0 to 255. Inside
// the string it replaces, at its end it appends; nil removes the last.
static AStatus str_setindex (AVal s, AVal k, AVal v) {
    int64_t i;
    if (str_pos(s, k, &i) != A_OK) {
        return A_ERROR;
    }
    if (a_str_frozen(s)) {
        return a_err_frozen_str(s);
    }
    AStr* x = A_BYTES_OF(s);
    int64_t n = x->len;
    if (v.type == A_NIL) {
        if (i == n-1) {
            x->len--;
            x->s[x->len] = '\0';
            return A_OK;
        } else if (i == n) {
            return A_OK;
        }
        return a_error("invalid set : nil inside bytes");
    }
    int64_t b;
    if (!a_isnum(v) || !a_toint(v,&b) || b<0 || b>255) {
        char num[64];
        if (a_isnum(v)) {
            a_num_fmt(num, sizeof(num), v);
        }
        return a_error("invalid set : expected byte (0 to 255) : got %s",
            a_isnum(v) ? num : a_typename(v));
    }
    if (i>=0 && i<n) {
        x->s[i] = (char) b;
    } else if (i == n) {
        char c = (char) b;
        a_str_add(x, &c, 1);
    } else {
        return a_error("invalid index : out of bounds");
    }
    return A_OK;
}

// The position in the base of the key `k` of the slice `v`, or -1 if `k`
// is not one of its positions now (atmos-slices#3).
static AStatus slice_pos (AVal v, AVal k, int64_t* p) {
    if (a_slice_chk(v) != A_OK) {
        return A_ERROR;
    }
    int64_t i;
    if (!a_isnum(k) || !a_toint(k,&i)) {
        return a_error("invalid index : expected integer : got %s",
            a_typename(k));
    }
    *p = (i>=0 && i<a_slice_len(v)) ? A_SLICE_OFF(v)+i : -1;
    return A_OK;
}

// v@k: the element of the base at the position of `k`, or nil out of the
// slice.
static AStatus slice_index (AVal* dst, AVal v, AVal k) {
    int64_t p;
    if (slice_pos(v, k, &p) != A_OK) {
        return A_ERROR;
    }
    if (p < 0) {
        a_clr(dst);
        return A_OK;
    }
    return a_index_x(dst, A_SLICE_BASE(v), a_int(p));
}

// set v@k = x: writes the base (atmos-slices#2); a slice does not grow
// nor shrink: `nil` and a position out of it are errors.
static AStatus slice_setindex (AVal v, AVal k, AVal x) {
    int64_t p;
    if (slice_pos(v, k, &p) != A_OK) {
        return A_ERROR;
    }
    if (x.type == A_NIL) {
        return a_error("invalid set : nil in a slice");
    }
    if (p < 0) {
        return a_error("invalid index : out of the slice");
    }
    return a_setindex_x(A_SLICE_BASE(v), a_int(p), x);
}

// The fields of a task (`t.x`, `pub.x`) live in a table that the first
// write makes: it is pinned with the task, and goes when the task leaves
// its scope. A task with no fields reads nil, as a table.
AStatus a_index_x (AVal* dst, AVal t, AVal k) {
    if (t.type == A_XTASK) {
        if (a_is_dead(t)) {
            return a_err_fin(t);
        }
        if (A_TASK_OF(t)->pool!=NULL && A_TASK_OF(t)->node.dead) {
            a_pplog("field", t);
        }
        t = A_TASK_OF(t)->fields;
        if (t.type == A_NIL) {
            a_clr(dst);
            return A_OK;
        }
        return a_index(dst, t, k);
    }
    if (t.type == A_BYTES) {
        return str_index(dst, t, k);
    }
    if (t.type >> 3 == A_SLICE >> 3) {
        return slice_index(dst, t, k);
    }
    if (t.type != A_TABLE) {
        return a_error("invalid index : expected table : got %s",
            a_typename(t));
    }
    if (a_is_fin(t)) {
        return a_err_fin(t);
    }
    a_cpy(dst, a_tab_get(A_TABLE_OF(t), k));
    return A_OK;
}

AStatus a_setindex_x (AVal t, AVal k, AVal v) {
    if (t.type == A_XTASK) {
        if (a_is_dead(t)) {
            return a_err_fin(t);
        }
        if (A_TASK_OF(t)->pool!=NULL && A_TASK_OF(t)->node.dead) {
            a_pplog("field", t);
        }
        ATask* x = A_TASK_OF(t);
        if (x->fields.type == A_NIL) {
            AVal f = a_tab();
            AStatus st = a_fields_set(x, f);
            a_dec(f);
            if (st != A_OK) {
                return st;
            }
        }
        return a_setindex(x->fields, k, v);
    }
    if (t.type == A_BYTES) {
        return str_setindex(t, k, v);
    }
    if (t.type >> 3 == A_SLICE >> 3) {
        return slice_setindex(t, k, v);
    }
    if (t.type != A_TABLE) {
        return a_error("invalid index : expected table : got %s",
            a_typename(t));
    }
    if (a_is_fin(t)) {
        return a_err_fin(t);
    }
    if (a_is_frozen(t)) {
        // the same function again changes nothing: a clause of an open
        // function of a library, `var func into.string (v :T)`, sets the
        // function that it extended in place
        if (k.type!=A_NIL && (v.type>=A_FUNCTION || v.type==A_NATIVE_RESOURCE) &&
            a_same(a_tab_get(A_TABLE_OF(t),k), v))
        {
            return A_OK;
        }
        return a_err_frozen(t);
    }
    if (k.type==A_NIL || (k.type==A_NUMBER_FLOAT && k.u.n!=k.u.n)) {
        return a_error("invalid index : unexpected %s",
            (k.type == A_NIL) ? "nil" : "nan");
    }
    if (a_chk_tab(A_TABLE_OF(t),k)!=A_OK || a_chk_tab(A_TABLE_OF(t),v)!=A_OK) {
        return A_ERROR;
    }
    a_tab_put(A_TABLE_OF(t), k, v);
    return A_OK;
}

#if A_SITES
// The entry of `k`, a tag, which `*c` remembers. -1: none.
static int32_t site_find (ATab* t, AVal k, ASite* c) {
    if (t->elive == 0) {
        return -1;
    }
    int32_t e = t->idx[probe(t, k)];
    if (e==EMPTY || t->ents[e].v.type==A_NIL) {
        return -1;
    }
    if (e <= UINT16_MAX) {
        *c = e;
    }
    return e;
}

// The fields of a task are a table (see a_index_x).
static int site_task (AVal* t) {
    if (t->type!=A_XTASK || a_is_dead(*t) ||
        A_TASK_OF(*t)->fields.type!=A_TABLE)
    {
        return 0;
    }
    if (A_TASK_OF(*t)->pool!=NULL && A_TASK_OF(*t)->node.dead) {
        a_pplog("field", *t);
    }
    *t = A_TASK_OF(*t)->fields;
    return 1;
}

AStatus a_index_find (AVal* dst, AVal t, AVal k, ASite* c) {
    if (site_task(&t)) {
        return a_index_site(dst, t, k, c);
    }
    if (t.type==A_TABLE && !a_is_fin(t)) {
        int32_t e = site_find(A_TABLE_OF(t), k, c);
        if (e >= 0) {
            a_cpy(dst, A_TABLE_OF(t)->ents[e].v);
            return A_OK;
        }
    }
    return a_index_x(dst, t, k);
}

AStatus a_setindex_find (AVal t, AVal k, AVal v, ASite* c) {
    if (site_task(&t)) {
        return a_setindex_site(t, k, v, c);
    }
    if (t.type==A_TABLE && !A_TABLE_OF(t)->slow &&
        v.type>=A_BOOLEAN && v.type<A_TAG)
    {
        int32_t e = site_find(A_TABLE_OF(t), k, c);
        if (e>=0 && !A_DYN(A_TABLE_OF(t)->ents[e].v)) {
            a_set(&A_TABLE_OF(t)->ents[e].v, v);
            return A_OK;
        }
    }
    return a_setindex_x(t, k, v);
}
#endif

static AStatus check (AVal t);

AStatus a_out_tab (AVal t, AVal k, AVal v) {
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return a_error("invalid set :out : unexpected thread");
    }
#endif
    // a field of a task: the table of the fields
    if (t.type == A_XTASK) {
        if (a_is_dead(t)) {
            return a_err_fin(t);
        }
        if (A_TASK_OF(t)->pool!=NULL && A_TASK_OF(t)->node.dead) {
            a_pplog("field", t);
        }
        ATask* x = A_TASK_OF(t);
        if (x->fields.type == A_NIL) {
            AVal f = a_tab();
            AStatus st = a_fields_set(x, f);
            a_dec(f);
            if (st != A_OK) {
                return st;
            }
        }
        t = x->fields;
    }
    if (t.type >> 3 == A_SLICE >> 3) {
        return a_error("invalid set :out : unexpected slice");
    }
    AStatus st = check(t);
    if (st != A_OK) {
        return st;
    }
    if (t.type == A_BYTES) {
        return str_setindex(t, k, v);
    }
    if (a_is_frozen(t)) {
        return a_err_frozen(t);
    }
    if (k.type==A_NIL || (k.type==A_NUMBER_FLOAT && k.u.n!=k.u.n)) {
        return a_error("invalid index : unexpected %s",
            (k.type == A_NIL) ? "nil" : "nan");
    }
    if (a_out_chk(v) != A_OK) {
        return A_ERROR;
    }
    a_tab_put(A_TABLE_OF(t), k, v);
    return A_OK;
}

void a_tab_put (ATab* t, AVal k, AVal v) {
    // the value that a pinned table owned in this key leaves it
    AObj* h = &t->hdr;
    // a shared box owns its values with no pin: the old one is released
    // (atmos-threads#3)
    if (h->pinned && !A_SHR_IS(h)) {
        AVal old = a_tab_get(t, k);
        if ((old.type>=A_TABLE || old.type==A_NATIVE_RESOURCE) &&
            old.u.o->pinned==2 &&
            old.u.o->depth==h->depth && !(old.type==v.type && old.u.o==v.u.o))
        {
            a_inc(old);
            a_tab_set(t, k, v);
            a_retire(old, h->depth, h);
            return;
        }
    }
    a_tab_set(t, k, v);
}

AStatus a_len (AVal* dst, AVal v) {
    switch (v.type) {
        case A_TABLE:
            if (a_is_fin(v)) {
                return a_err_fin(v);
            }
            a_set(dst, a_int(A_TABLE_OF(v)->an));
            return A_OK;
        case A_BYTES:
            if (a_is_fin(v)) {
                return a_err_fin(v);
            }
            a_set(dst, a_int(A_BYTES_OF(v)->len));
            return A_OK;
        case A_TASKS:
            a_set(dst, a_int(a_tasks_len(A_TASKS_OF(v))));
            return A_OK;
        case A_SLICE_BYTES: case A_SLICE_TABLE:
            if (a_slice_chk(v) != A_OK) {
                return A_ERROR;
            }
            a_set(dst, a_int(a_slice_len(v)));
            return A_OK;
        default:
            return a_error("invalid operation '#' : unexpected %s",
                a_typename(v));
    }
}

// The length of a vector or of a string, which `check` accepted.
// The length of a slice, out of line: vlen stays small enough to be
// inlined into the writes that end a vector (a_setindex_next).
static __attribute__((noinline)) int64_t vlen_slice (AVal t) {
    return a_slice_len(t);
}

static inline int64_t vlen (AVal t) {
    if (t.type >> 3 == A_SLICE >> 3) {
        return vlen_slice(t);
    }
    return (t.type == A_BYTES) ? A_BYTES_OF(t)->len : A_TABLE_OF(t)->an;
}

static AStatus check (AVal t) {
    if (t.type == A_BYTES) {
        return a_is_fin(t) ? a_err_fin(t) : A_OK;
    }
    if (t.type >> 3 == A_SLICE >> 3) {
        return a_slice_chk(t);
    }
    if (t.type != A_TABLE) {
        return a_error("invalid index : expected table : got %s",
            a_typename(t));
    }
    if (a_is_fin(t)) {
        return a_err_fin(t);
    }
    return A_OK;
}

AStatus a_index_last (AVal* dst, AVal t) {
    if (check(t) != A_OK) {
        return A_ERROR;
    }
    return a_index(dst, t, a_int(vlen(t) - 1));
}

AStatus a_setindex_last (AVal t, AVal v) {
    if (check(t) != A_OK) {
        return A_ERROR;
    }
    if (vlen(t) == 0) {
        // an empty vector has no last element (the index would be -1):
        // removing it (nil) has no effect, assigning to it is an error
        if (v.type == A_NIL) {
            return A_OK;
        }
        return a_error("invalid index : no last element");
    }
    return a_setindex(t, a_int(vlen(t) - 1), v);
}

// set :out t@+ = v: the place is the next index of `t`, now.
AStatus a_out_next (AVal* k, AVal t) {
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return a_error("invalid set :out : unexpected thread");
    }
#endif
    if (t.type >> 3 == A_SLICE >> 3) {
        return a_error("invalid set : a slice does not grow");
    }
    if (check(t) != A_OK) {
        return A_ERROR;
    }
    a_set(k, a_int(vlen(t)));
    return A_OK;
}

AStatus a_setindex_next (AVal t, AVal v) {
    if (t.type >> 3 == A_SLICE >> 3) {
        return a_error("invalid set : a slice does not grow");
    }
    if (check(t) != A_OK) {
        return A_ERROR;
    }
    return a_setindex(t, a_int(vlen(t)), v);
}

AStatus a_tag (AVal t, AVal tag) {
    if (t.type != A_TABLE) {
        return a_error("invalid tag operation : expected table : got %s",
            a_typename(t));
    }
    // a frozen table gets its tag in its constructor, `:X &[...]`
    // (atmos-const#13a)
    if (a_is_frozen(t)) {
        return a_error("invalid tag : %s table", a_frozen_name(t));
    }
    A_TABLE_OF(t)->hdr.tag = a_tag_id(tag);
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// FROZEN VALUES (atmos-const)
///////////////////////////////////////////////////////////////////////////////

AStatus a_err_frozen (AVal t) {
    return a_error("invalid set : %s table", a_frozen_name(t));
}

// What a constant may hold (data#15): NULL if `v` is static or a constant,
// or the name of what it is not.
static const char* frozen_bad (AVal v) {
    switch (v.type) {
        case A_NIL: case A_BOOLEAN: case A_NUMBER_INTEGER: case A_NUMBER_FLOAT: case A_NATIVE_POINTER: case A_TAG: case A_TAG_GOTO:
            return NULL;
        case A_BYTES:
            switch (A_BYTES_OF(v)->frozen) {
                case A_CONST:  return NULL;
                case 0:        return "mutable bytes";
                default:       return "frozen bytes";
            }
        case A_TABLE:
            switch (A_TABLE_OF(v)->frozen) {
                case A_CONST:  return NULL;
                case 0:        return "mutable table";
                default:       return "frozen table";
            }
        case A_FUNCTION:
            return A_FUNCTION_OF(v)->closed ? NULL : "open function";
        default:
            return a_typename(v);
    }
}

// The key of an entry in an error: `[0]`, `.x`, or the type of the key.
static AStatus frozen_err (const char* op, const char* what, AVal k) {
    if (k.type == A_NUMBER_INTEGER) {
        return a_error("invalid %s : %s at [%lld]", op, what,
            (long long) k.u.i);
    } else if (k.type >> 3 == A_TAG >> 3) {
        return a_error("invalid %s : %s at .%s", op, what,
            A_BYTES_OF(k)->s);
    } else {
        return a_error("invalid %s : %s at a key of type %s", op, what,
            a_typename(k));
    }
}

// A literal belongs to the program, as a tag: no block, no pin (#21).
static void frozen_lit (AObj* o) {
    o->pinned = A_KONST;
    o->depth  = 0;
    o->ceil   = 0;
    o->clin   = 0;
}

// The table is born a constant (data#15): nothing in it changes state.
AStatus a_freeze_new (AVal t, int lit) {
    ATab* tab = A_TABLE_OF(t);
    uint32_t pos = 0;
    AVal k, x;
    while (a_tab_next(tab, &pos, &k, &x)) {
        const char* bad = frozen_bad(k);
        if (bad == NULL) {
            bad = frozen_bad(x);
        }
        if (bad != NULL) {
            return frozen_err("constant", bad, k);
        }
    }
    tab->frozen = A_CONST;
    tab->slow   = 1;
    if (lit) {
        frozen_lit(&tab->hdr);
    }
    return A_OK;
}

// The exclusive tree (data#2, data#15): the tables and strings in a
// value, each held by one reference (at most `rc` for the root), down to
// the leaves. One walk for data.freeze, data.unfreeze, `move` and
// `share`; the mode says what the leaves and the parts may be:
// - A_TREE_FREEZE: parts mutable or frozen (an earlier frozen value
//   inside is taken into the tree, so that an unfreeze gives it back);
//   leaves static, constants, frozen functions;
// - A_TREE_UNFREEZE: parts frozen; the same leaves;
// - A_TREE_LEND (`move` into a thread): parts mutable and not pinned; a
//   constant, a frozen value or a frozen function is a leaf, which goes
//   by reference;
// - A_TREE_OWN (`share`, `move` into or out of a box): parts mutable and
//   not pinned; leaves static only (a box holds nothing of outside it).
// `add`, if given, gets each part.
static int frozen_of (AVal v) {
    return (v.type == A_TABLE) ? A_TABLE_OF(v)->frozen : A_BYTES_OF(v)->frozen;
}

// "shared table", "pinned bytes", ...: `s` is one of the five states
static const char* part_name (AVal v, const char* s) {
    static const char* T[][2] = {
        { "constant table", "constant bytes" },
        { "frozen table",   "frozen bytes"   },
        { "mutable table",  "mutable bytes"  },
        { "shared table",   "shared bytes"   },
        { "pinned table",   "pinned bytes"   },
    };
    int i = (s[0]=='c') ? 0 : (s[0]=='f') ? 1 : (s[0]=='m') ? 2 :
            (s[0]=='s') ? 3 : 4;
    return T[i][v.type != A_TABLE];
}

// `hint` follows the message: "" or " (...)"
static AStatus tree_err (const char* op, const char* what, AVal k, int d,
                         const char* hint)
{
    if (d == 0) {
        return a_error("invalid %s : %s%s", op, what, hint);
    }
    if (k.type == A_NUMBER_INTEGER) {
        return a_error("invalid %s : %s at [%lld]%s", op, what,
            (long long) k.u.i, hint);
    } else if (k.type >> 3 == A_TAG >> 3) {
        return a_error("invalid %s : %s at .%s%s", op, what,
            A_BYTES_OF(k)->s, hint);
    }
    return a_error("invalid %s : %s at a key of type %s%s", op, what,
        a_typename(k), hint);
}

static AStatus tree_chk (const char* op, AVal v, AVal k, int rc, int mode,
                         void (*add)(AObj*, void*), void* ctx, int d)
{
    int mv = (mode==A_TREE_LEND || mode==A_TREE_OWN);
    if (v.type!=A_TABLE && v.type!=A_BYTES) {
        const char* bad = frozen_bad(v);
        if (bad==NULL && mode==A_TREE_OWN && A_DYN(v)) {
            bad = "frozen function";
        }
        return (bad == NULL) ? A_OK : tree_err(op, bad, k, d,
            (mode == A_TREE_OWN) ? " (a copy is data.copy)" : "");
    }
    int f = frozen_of(v);
    if (mv && f!=0) {
        if (mode == A_TREE_LEND) {
            return A_OK;
        }
        // a box holds nothing of outside it
        return tree_err(op, (f == A_CONST)
            ? part_name(v, "constant") : part_name(v, "frozen"), k, d,
            " (a copy is data.copy)");
    }
    if (f == A_CONST) {
        return A_OK;
    }
    if (mode==A_TREE_UNFREEZE && f==0) {
        // a mutable value inside, which no freeze made
        return tree_err(op, part_name(v, "mutable"), k, d, "");
    }
    if (a_is_fin(v)) {
        return a_err_fin(v);
    }
    if (v.u.o->rc > rc) {
        return tree_err(op, part_name(v, "shared"), k, d, "");
    }
    if (mv && (v.u.o->pinned==1 || (v.u.o->pinned==2 && !A_SHR_IS(v.u.o)))) {
        return tree_err(op, part_name(v, "pinned"), k, d, "");
    }
    if (d > A_DEEP_MAX) {
        return a_error("invalid %s : too deep", op);
    }
    if (add != NULL) {
        add(v.u.o, ctx);
    }
    if (v.type == A_TABLE) {
        uint32_t pos = 0;
        AVal kk, x;
        while (a_tab_next(A_TABLE_OF(v), &pos, &kk, &x)) {
            // a constant or frozen string is a key as a tag is (a field)
            int field = (kk.type==A_BYTES && frozen_of(kk)!=0);
            if ((!field && tree_chk(op, kk, kk, 1, mode, add, ctx, d+1) != A_OK) ||
                tree_chk(op, x, kk, 1, mode, add, ctx, d+1) != A_OK)
            {
                return A_ERROR;
            }
        }
    }
    return A_OK;
}

AStatus a_tree_chk (const char* op, AVal v, int rc, int mode,
                    void (*add)(AObj*, void*), void* ctx)
{
    return tree_chk(op, v, a_nil(), rc, mode, add, ctx, 0);
}

// `to` for the root, `in` for the values inside (the pin, the block and
// the tag stay as they are, #15a).
static void exclusive_set (AVal v, int to, int in) {
    if (v.type == A_BYTES) {
        if (A_BYTES_OF(v)->frozen != A_CONST) {
            A_BYTES_OF(v)->frozen = to;
        }
        return;
    }
    if (v.type!=A_TABLE || A_TABLE_OF(v)->frozen==A_CONST) {
        return;
    }
    ATab* tab = A_TABLE_OF(v);
    tab->frozen = to;
    tab->slow   = (to != 0);
    uint32_t pos = 0;
    AVal k, x;
    while (a_tab_next(tab, &pos, &k, &x)) {
        exclusive_set(k, in, in);
        exclusive_set(x, in, in);
    }
}

AStatus a_freeze (AVal v, int extra) {
    if (v.type!=A_TABLE && v.type!=A_BYTES) {
        const char* bad = frozen_bad(v);
        if (bad != NULL) {
            return a_error("invalid freeze : %s", bad);
        }
        return A_OK;
    }
    // a constant, and a frozen value (its root or a part), stay as they are
    if (frozen_of(v) != 0) {
        return A_OK;
    }
    if (A_THR_FOREIGN(v.u.o)) {
        return a_error("invalid freeze : value of outside the thread");
    }
    if (a_tree_chk("freeze", v, 1+extra, A_TREE_FREEZE, NULL, NULL) != A_OK) {
        return A_ERROR;
    }
    exclusive_set(v, A_FROZEN_ROOT, A_FROZEN);
    return A_OK;
}

AStatus a_unfreeze (AVal v, int extra) {
    if (v.type!=A_TABLE && v.type!=A_BYTES) {
        return A_OK;
    }
    const char* what = (v.type==A_TABLE) ? "table" : "bytes";
    switch (frozen_of(v)) {
        case 0:
            return A_OK;
        case A_CONST:
            return a_error("invalid unfreeze : constant %s", what);
        case A_FROZEN:
            // only the root of a freeze gives the writing back: a part of
            // a frozen value stays frozen while its root is
            return a_error("invalid unfreeze : part of a frozen value");
    }
    // a thread does not write a value that the program lent to it
    if (A_THR_FOREIGN(v.u.o)) {
        return a_error("invalid unfreeze : value of outside the thread");
    }
    if (a_tree_chk("unfreeze", v, 1+extra, A_TREE_UNFREEZE, NULL, NULL) != A_OK) {
        return A_ERROR;
    }
    exclusive_set(v, 0, 0);
    return A_OK;
}

AStatus a_frozen_chk (AVal v) {
    const char* bad = frozen_bad(v);
    if (bad != NULL) {
        return a_error("invalid '&' : expected constant : got %s", bad);
    }
    return A_OK;
}

void a_freeze_lib (AVal t) {
    uint32_t pos = 0;
    AVal k, x;
    while (a_tab_next(A_TABLE_OF(t), &pos, &k, &x)) {
        if (x.type == A_BYTES) {
            A_BYTES_OF(x)->frozen = A_CONST;
        }
    }
    A_TABLE_OF(t)->frozen = A_CONST;
    A_TABLE_OF(t)->slow   = 1;
    frozen_lit(t.u.o);
}

AStatus a_tab_fill (AVal t, int i, int n) {
    AStatus st = A_OK;
    for (int j=0; j<n && st==A_OK; j++) {
        AVal v = a_stk[a_top-n+j];
        a_born(t, v);
        st = a_chk_tab(A_TABLE_OF(t), v);
        if (st == A_OK) {
            a_tab_set(A_TABLE_OF(t), a_int(i+j), v);
        }
    }
    a_settop(a_top - n);
    return st;
}

void a_args_pack (AVal t, int n) {
    AVal k = a_tagz("n");
    for (int j=0; j<n; j++) {
        a_tab_set(A_TABLE_OF(t), a_int(j), a_stk[a_top-n+j]);
    }
    a_tab_set(A_TABLE_OF(t), k, a_int(n));
    a_dec(k);
    a_settop(a_top - n);
}

int a_args_unpack (AVal t) {
    AVal k = a_tagz("n");
    int n = (int) a_tab_get(A_TABLE_OF(t), k).u.i;
    a_dec(k);
    for (int i=0; i<n; i++) {
        a_pushc(a_tab_get(A_TABLE_OF(t), a_int(i)));
    }
    return n;
}
