// Helpers shared by the library files.

#ifndef ATMOS_LIB_H
#define ATMOS_LIB_H

#include <stdlib.h>
#include <string.h>

#include "atmos.h"

// Growing byte buffer.
typedef struct Buf {
    char*  s;
    size_t n;
    size_t cap;
} Buf;

static inline void buf_add (Buf* b, const char* s, size_t n) {
    if (b->n + n > b->cap) {
        b->cap = (b->n + n) * 2;
        b->s = realloc(b->s, b->cap);
    }
    memcpy(b->s + b->n, s, n);
    b->n += n;
}

static inline void buf_str (Buf* b, AVal s) {
    buf_add(b, A_BYTES_OF(s)->s, A_BYTES_OF(s)->len);
}

// The buffer as a string (owned), releasing the buffer.
static inline AVal buf_val (Buf* b) {
    AVal v = a_bytes(b->s ? b->s : "", b->n);
    free(b->s);
    b->s = NULL;
    b->n = b->cap = 0;
    return v;
}

// Argument `i`, or nil.
static inline AVal arg (int argc, AVal* argv, int i) {
    return (i < argc) ? argv[i] : a_nil();
}

// Field `name` of the library table `t`: a function, or a constant.
static inline void field (AVal t, const char* name, AFn fn) {
    AVal k = a_tagz(name);
    AVal f = a_func(fn, 0);
    // a function of a library is closed (atmos-const#3a): its C code
    // reaches no mutable global of the program
    A_FUNCTION_OF(f)->closed = 1;
    a_tab_set(A_TABLE_OF(t), k, f);
    a_dec(k);
    a_dec(f);
}

static inline void konst (AVal t, const char* name, AVal v) {
    AVal k = a_tagz(name);
    a_tab_set(A_TABLE_OF(t), k, v);
    a_dec(k);
}

// Argument `i` of function `f` as a string, or as an integer. A
// missing integer takes `def`, if `opt`.
AStatus arg_str (int argc, AVal* argv, int i, const char* f, AStr** s);
AStatus arg_int (int argc, AVal* argv, int i, const char* f, int opt,
    int64_t def, int64_t* n);


// Argument `i` of `f` as text, in place: bytes, or a slice of bytes read
// in its base (atmos-slices#118b), `n` bytes from `*s`, with no NUL at the
// end of a slice.
AStatus arg_text_x (int argc, AVal* argv, int i, const char* f, const char** s, int64_t* n);

static inline AStatus arg_text (int argc, AVal* argv, int i, const char* f, const char** s, int64_t* n) {
    if (i < argc) {
        AVal v = argv[i];
        if (v.type==A_BYTES && v.u.o->pinned!=A_FIN) {
            *s = A_BYTES_OF(v)->s;
            *n = A_BYTES_OF(v)->len;
            return A_OK;
        }
    }
    return arg_text_x(argc, argv, i, f, s, n);
}

// Libraries: each creates and releases its global table.
void atm_lib_string_init (void);
void atm_lib_string_quit (void);
void atm_lib_vector_init (void);
void atm_lib_vector_quit (void);
void atm_lib_os_init (void);
void atm_lib_os_quit (void);
void atm_lib_io_init (void);
void atm_lib_io_quit (void);
void atm_lib_load_init (void);
void atm_lib_slice_init (void);
void atm_lib_slice_quit (void);
// the source of events of a pattern with pipes (liter.c, atmos-await)
void atm_lib_ev_init (void);
void atm_lib_thread_init (void);
void atm_lib_thread_quit (void);
void atm_lib_ev_quit (void);

// The steps of `iter.slices` and `iter.join` (lvector.c,
// atmos-libs#29b): the check of their arguments, and one step of a walk.
AStatus atm_iter_split_chk   (AVal v, AVal sep);
AStatus atm_iter_split_next  (AVal v, AVal sep, AVal* pos, AVal* k, AVal* e);
AStatus atm_iter_join_chk    (AVal vs, AVal sep);
AStatus atm_iter_join_next   (AVal vs, AVal sep, AVal* pos, AVal* k, AVal* e);

// the generator of `math.random` and `iter.random` (std.c)
uint32_t atm_rng_step (uint32_t x);
AStatus atm_tostringf (AFunc* self, int argc, AVal* argv);
AStatus atm_raw_tostringf (AFunc* self, int argc, AVal* argv);
uint32_t atm_rng_seed (double n);
uint32_t atm_rng_auto (void);
AStatus  atm_rng_num  (uint32_t x, const char* f, int argc, AVal* argv, AVal* out);

// the functions of `iter` into `iter` (liter.c)
void atm_iter_mod (AVal iter);

#endif
