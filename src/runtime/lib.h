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
    buf_add(b, A_STR_OF(s)->s, A_STR_OF(s)->len);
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
    A_FUNC_OF(f)->closed = 1;
    a_tab_set(A_TAB_OF(t), k, f);
    a_dec(k);
    a_dec(f);
}

static inline void konst (AVal t, const char* name, AVal v) {
    AVal k = a_tagz(name);
    a_tab_set(A_TAB_OF(t), k, v);
    a_dec(k);
}

// Argument `i` of function `f` as a string, or as an integer. A
// missing integer takes `def`, if `opt`.
AStatus arg_str (int argc, AVal* argv, int i, const char* f, AStr** s);
AStatus arg_int (int argc, AVal* argv, int i, const char* f, int opt,
    int64_t def, int64_t* n);


// Calls `f` with the arguments that are slices replaced by copies of
// their elements (and, with `join`, the slices in the vector of argument
// 0), for the functions that read a vector or bytes (atmos-slices).
AStatus atm_unsliced_x (AFn f, AFunc* self, int argc, AVal* argv, int join);

// Whether an argument is a slice.
static inline int atm_has_slice (int argc, AVal* argv) {
    for (int i=0; i<argc; i++) {
        if (__builtin_expect(argv[i].type == A_SLICE, 0)) {
            return 1;
        }
    }
    return 0;
}

// At the start of a function `fn` of a library: with a slice among the
// arguments, `fn` runs again on copies.
#define ATM_UNSLICE(fn) \
    if (atm_has_slice(argc, argv)) { \
        return atm_unsliced_x(fn, self, argc, argv, 0); \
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

#endif
