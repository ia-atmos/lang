// Atmos runtime: public C API for generated code, natives, and
// environments.

#ifndef ATMOS_H
#define ATMOS_H

#include <stdint.h>
#include <stddef.h>

// The class of a pointer of another type, which is an error in the C of a
// program (cc_flags, in the compiler), has in clang also a lost `const`,
// which in gcc is a class of its own, only a warning.
#ifdef __clang__
#pragma clang diagnostic ignored "-Wincompatible-pointer-types-discards-qualifiers"
#endif

// ATMOS_PIN=unchecked (ATM_PIN_UNCHECKED): the checks of `pin` are
// removed, and so is what only feeds them (the ceiling and the floor of
// unpinned values). The semantics stays: pinned values are finalized at
// the end of their block, deeply. A correct program behaves the same; an
// incorrect one is not stopped.
//
// ATMOS_PIN=off (ATM_PIN_OFF): also, `pin` only holds for tasks and pools;
// a pinned table, function, or native is a plain name, released by its
// counts.
#ifdef ATM_PIN_OFF
#ifndef ATM_PIN_UNCHECKED
#define ATM_PIN_UNCHECKED
#endif
#endif

// ATM_THREAD (`atm=[thread=true]`, atmos-threads#7): the runtime is built
// for threads. Only on POSIX hosts with `pthread_cancel` (#9.1): not on
// the boards, in a browser, or on Android.
#ifdef ATM_THREAD
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__) || defined(ESP_PLATFORM) || \
    defined(PICO_ON_DEVICE) || defined(PICO_BOARD) || defined(ATM_NO_THREADS) || \
    !(defined(__unix__) || defined(__APPLE__))
#error "atm=[thread] : threads need a POSIX host (atmos-threads#9.1)"
#endif
#endif

// A_SITES: each `t.x` of the program remembers the entry where it found
// `x`, in 2 bytes of RAM (`a_index_site`). Not on the boards, where the RAM
// is short, nor with threads, which run the same code at once. A build may
// choose, with -DA_SITES=0 or 1.
#if !defined(A_SITES)
#if defined(ATM_THREAD) || defined(ESP_PLATFORM) || defined(PICO_ON_DEVICE) || \
    defined(PICO_BOARD) || !(defined(__unix__) || defined(__APPLE__) || \
    defined(_WIN32) || defined(__EMSCRIPTEN__))
#define A_SITES 0
#else
#define A_SITES 1
#endif
#endif
#if A_SITES && defined(ATM_THREAD)
#error "A_SITES : not with atm=[thread]"
#endif

// The state of an interpreter (the value stack, the line, the pending
// error...) is one per thread with ATM_THREAD (`A_TLS`), and one for the
// whole program without it.
#ifdef ATM_THREAD
#define A_TLS _Thread_local
#else
#define A_TLS
#endif

// The thread that runs this code (thread.c), or NULL in the program.
struct AThread;
#ifdef ATM_THREAD
extern A_TLS struct AThread* a_thr;
#endif

// An object made by a thread (atmos-threads#2.3 of 261211-threads-impl):
// `clin` holds this mark. A thread never names a value for the pin
// (`a_name` does nothing there), so `clin` has no other use on its
// objects. In a thread, every other object is of the program, and the
// thread never writes its header: `a_inc`, `a_dec` and `a_name` skip it.
#define A_THR_MARK 0xFFFFFFFFu
// An object of a shared box (atmos-threads#3) holds the mark of its box
// in `clin` (A_SHR_BOX, the box in the low bits): a thread inside the
// `lock` of the box counts it (`a_thr_box`), as one of its own.
#define A_SHR_BOX 0xFE000000u
#define A_SHR_IS(o) ((A_CLIN(o) & 0xFF000000u) == A_SHR_BOX)
// `clin` of a value of the program that a thread may read (its test of a
// foreign header) while the program writes it (the line of a name): both
// sides go by a relaxed atomic, the same instruction, with no race in
// form. Without threads, the plain field.
#ifdef ATM_THREAD
#define A_CLIN(o)       __atomic_load_n(&(o)->clin, __ATOMIC_RELAXED)
#define A_CLIN_SET(o,x) __atomic_store_n(&(o)->clin, (x), __ATOMIC_RELAXED)
#else
#define A_CLIN(o)       ((o)->clin)
#define A_CLIN_SET(o,x) ((o)->clin = (x))
#endif
#ifdef ATM_THREAD
extern A_TLS uint32_t a_thr_box;
// the handle of a box that the loop of the program is emitting (its end of
// a hold, #3i.1): the loop holds it while the program reacts, and that
// reference does not count for `unpin` or `unshare`
extern struct AObj* a_shr_emitting;
// a lock is held (an `emit` is an error). In the library of --debug=asan
// (ATM_DEBUG), a store of the runtime (`a_tab_set`) inside a lock that
// takes a value of a box out of it, or a mutable one into it, keeps its
// line in `a_shr_leak`, an error at the exit of the lock
extern A_TLS int      a_shr_held;
extern A_TLS uint32_t a_shr_leak;
// A new object: of the thread that makes it; inside a lock, of the
// shared value (the author, 2026-12-14, data#3: what is made inside a
// lock is the shared value's), with its mark and no pin.
#define A_THR_NEW(o) do {                                           \
        if (a_shr_held) {                                           \
            (o)->clin = a_thr_box; (o)->pinned = 2;                 \
        } else if (a_thr != NULL) {                                 \
            (o)->clin = A_THR_MARK;                                 \
        }                                                           \
    } while (0)
#define A_THR_FOREIGN(o) (a_thr!=NULL && a_thr_foreign(o))
#else
#define A_THR_NEW(o) do { } while (0)
#define A_THR_FOREIGN(o) 0
#endif

// Marks a name of the generated code that its function may not use,
// such that a build with `-Wall` gives no warning about it.
#if defined(__GNUC__) || defined(__clang__)
#define A_UNUSED __attribute__((unused))
#else
#define A_UNUSED
#endif

///////////////////////////////////////////////////////////////////////////////
// VALUES
///////////////////////////////////////////////////////////////////////////////

// The type of a value is one byte, 5 bits of type and 3 of subtype
// (atmos-tag#10a, #13a): `number.integer` is A_NUMBER_INTEGER, under
// A_NUMBER. The byte of a type is its code as a tag, with no exception
// (atmos-tag#16): `nil` has a byte of its own, and the byte 0 is no value
// (A_INVALID), memory that was never written. A test of a whole type
// compares the byte shifted by 3
// (A_TYPE5). From A_NATIVE_RESOURCE on, the values are dynamic, heap
// objects with an AObj header (A_DYN, A_COUNTED): a tag is static
// (atmos-tag#12), and `native` sits on the frontier, its static pointer
// (atmos#224) before its resource (atmos-tag#15). A_BOX is internal: it
// never reaches a program as a value. A_NUMBER, A_NATIVE, A_SLICE are the
// bytes of the whole types, which no value has.
typedef enum {
    A_INVALID         = 0,          // no value: memory not written yet
    A_NIL             = 1 << 3,
    A_BOOLEAN         = 2 << 3,
    A_NUMBER          = 3 << 3,
    A_NUMBER_INTEGER  = (3 << 3) | 1,
    A_NUMBER_FLOAT    = (3 << 3) | 2,
    A_TAG             = 4 << 3,
    A_TAG_GOTO        = (4 << 3) | 1,
    A_NATIVE_TYPE     = 5 << 3,
    A_NATIVE_POINTER  = (5 << 3) | 1,
    A_NATIVE_RESOURCE = (5 << 3) | 2,
    A_BYTES           = 6 << 3,
    A_TABLE           = 7 << 3,
    A_FUNCTION        = 8 << 3,
    A_TASK            = 9 << 3,
    A_XTASK           = 10 << 3,
    A_TASKS           = 11 << 3,
    A_SLICE           = 12 << 3,
    A_SLICE_BYTES     = (12 << 3) | 1,
    A_SLICE_TABLE     = (12 << 3) | 2,
    A_BOX             = 13 << 3
} AType;


// The whole type of a byte, with no subtype.
#define A_TYPE5(t) ((t) >> 3)

// The former names, refused with the new one in the message, so that a
// native written with one does not build in silence against another
// meaning.
#define A_BOOL     A_BOOL_was_renamed_to_A_BOOLEAN
#define A_INT      A_INT_was_renamed_to_A_INTEGER
#define A_NUM      A_NUM_was_renamed_to_A_FLOAT
#define A_STR      A_STR_was_renamed_to_A_BYTES
#define A_STR_OF   A_STR_OF_was_renamed_to_A_BYTES_OF
#define A_TAB      A_TAB_was_renamed_to_A_TABLE
#define A_TAB_OF   A_TAB_OF_was_renamed_to_A_TABLE_OF
#define A_FUNC     A_FUNC_was_renamed_to_A_FUNCTION
#define A_FUNC_OF  A_FUNC_OF_was_renamed_to_A_FUNCTION_OF
#define A_NAT      A_NAT_was_renamed_to_A_NATIVE
#define A_NAT_OF   A_NAT_OF_was_renamed_to_A_NATIVE_OF
#define A_INTEGER  A_INTEGER_was_renamed_to_A_NUMBER_INTEGER
#define A_FLOAT    A_FLOAT_was_renamed_to_A_NUMBER_FLOAT
#define A_PTR      A_PTR_was_renamed_to_A_NATIVE_POINTER
#define A_NATIVE   A_NATIVE_was_renamed_to_A_NATIVE_RESOURCE

// A dynamic value, for the pin (atmos-pin#38): a value from
// A_NATIVE_RESOURCE on. Nil, booleans, numbers, tags and native pointers
// are static.
#define A_DYN(v) ((v).type >= A_NATIVE_RESOURCE)

typedef struct AObj {
    int32_t  rc;
    uint8_t  type;
    uint8_t  pinned;
    // ceiling of an unpinned value: the outermost block of the names that
    // hold it (0 if none). It may only be pinned there or outside.
    uint16_t ceil;
    uint32_t depth;
    // line of the pin that gives the value its depth (0 if none), for
    // the message of an escape
    uint32_t lin;
    // line of the name that gives it its ceiling
    uint32_t clin;
    // the tag (atmos-lang#180): an index in the registry of tags (see
    // a_tag_str), 0 for none; it takes the padding after the header,
    // before the first 8-byte field of each object
    uint32_t tag;
} AObj;

#ifdef ATM_THREAD
// In a thread: an object that it did not make, nor of the box that it
// holds (it never writes its header).
static inline int a_thr_foreign (const AObj* o) {
    uint32_t c = A_CLIN(o);
    return c!=A_THR_MARK && c!=a_thr_box;
}
#endif

// The former names of the options of the build are refused, so that a
// program or an environment built with one does not get the defaults in
// silence.
#if defined(ATM_REAL_FLOAT) || defined(ATM_INT_32) || defined(ATM_TIME_MS)
#error "renamed: ATM_REAL_FLOAT to ATM_FLOAT_32, ATM_INT_32 to ATM_INTEGER_32, ATM_TIME_MS to ATM_CLOCK_MS"
#endif
#define A_TIME_US A_TIME_US_was_renamed_to_A_CLOCK_US
#define AReal     AReal_was_renamed_to_AFloat

// The C type of a float: a `double`, or a `float` of 32 bits when the
// runtime and the program are built with `-DATM_FLOAT_32` (the
// compiler does both under `ATMOS_FLOAT=32`). Then each operation
// between floats rounds to `float`, as in C, `math` uses the functions
// for `float`, and a float prints with the fewest digits that give it
// back. Integers do not change. `A_RF(fn)` is the function `fn` of
// <math.h> for the type.
#ifdef ATM_FLOAT_32
typedef float AFloat;
#define A_RF(fn) fn##f
#define A_STRTOR strtof
#else
typedef double AFloat;
#define A_RF(fn) fn
#define A_STRTOR strtod
#endif

// The C type of an integer: 64 bits, or 32 bits when the runtime and
// the program are built with `-DATM_INTEGER_32` (`ATMOS_INTEGER=32`). Integer
// arithmetic wraps at the size. With integers of 32 bits and floats of
// 32 bits, on a target with pointers of 32 bits, a value has 8 bytes
// instead of 16.
#ifdef ATM_INTEGER_32
typedef int32_t  AInt;
typedef uint32_t AUInt;
#define A_INT_BITS 32
#define A_INT_MIN  INT32_MIN
#define A_INT_MAX  INT32_MAX
#else
typedef int64_t  AInt;
typedef uint64_t AUInt;
#define A_INT_BITS 64
#define A_INT_MIN  INT64_MIN
#define A_INT_MAX  INT64_MAX
#endif
// 2^(A_INT_BITS-1): an integral float `d` fits if -A_INT_LIM <= d < A_INT_LIM
#define A_INT_LIM  (-(double)A_INT_MIN)

// The unit of time of a program: a clock (`1h30min`, the time of an
// emit, the time to the nearest timer) is a number of microseconds, or
// of milliseconds when the runtime and the program are built with
// `-DATM_CLOCK_MS` (`ATMOS_CLOCK=ms`). `A_CLOCK_US` is the unit in
// microseconds.
#ifdef ATM_CLOCK_MS
#define A_CLOCK_US 1000
#else
#define A_CLOCK_US 1
#endif

typedef struct AVal {
    uint8_t type;
    union {
        int     b;
        AInt    i;
        AFloat   n;
        AObj*   o;
    } u;
} AVal;

// A nil in a static initializer (atmos-tag#16: memory set to zero is no
// value, not nil).
#define A_NIL_INIT { .type = A_NIL }

// In the builds of the tests (the sanitizers, or ATM_CHECK), a value of
// byte 0, never written, stops the program where it is read.
#if defined(__SANITIZE_ADDRESS__) || defined(ATM_CHECK)
void a_invalid (void);
#define A_CHK(v) do { if ((v).type == A_INVALID) a_invalid(); } while (0)
#else
#define A_CHK(v) ((void) 0)
#endif

static inline AVal a_nil (void) {
    AVal v;
    v.type = A_NIL;
    v.u.o  = NULL;
    return v;
}

static inline AVal a_bool (int b) {
    AVal v;
    v.type = A_BOOLEAN;
    v.u.b  = !!b;
    return v;
}

static inline AVal a_int (AInt i) {
    AVal v;
    v.type = A_NUMBER_INTEGER;
#ifdef ATM_INTEGER_32
    v.u.o  = NULL;  // the integer may not fill the union
#endif
    v.u.i  = i;
    return v;
}

static inline AVal a_num (AFloat n) {
    AVal v;
    v.type = A_NUMBER_FLOAT;
#ifdef ATM_FLOAT_32
    v.u.i  = 0;     // the float may not fill the union
    v.u.o  = NULL;
#endif
    v.u.n  = n;
    return v;
}

static inline int a_isnum (AVal v) {
    return v.type==A_NUMBER_INTEGER || v.type==A_NUMBER_FLOAT;
}

// A light pointer (atmos#224, as a light userdata of Lua): a C pointer
// held in the value itself, with no allocation, no reference count, no
// finalizer and no kind, static as a number: `:native.pointer`. It is
// compared by address and may be a key; it is not a place. What it
// points to is the C side's: it may dangle.
static inline AVal a_ptr (void* p) {
    AVal v;
    v.type = A_NATIVE_POINTER;
    v.u.o  = (AObj*) p;
    return v;
}

#define A_PTR_OF(v) ((void*)(v).u.o)

// A number as a double.
static inline double a_dbl (AVal v) {
    return (v.type == A_NUMBER_INTEGER) ? (double)v.u.i : v.u.n;
}

// A number as a float.
static inline AFloat a_float (AVal v) {
    return (v.type == A_NUMBER_INTEGER) ? (AFloat)v.u.i : v.u.n;
}

// An integer if the value is integral and fits, else a float.
AVal a_numi (double n);

// A number as an integer, if it has an integral value that fits.
// Returns 0 otherwise.
int a_toint (AVal v, int64_t* i);

static inline AVal a_obj (AObj* o) {
    AVal v;
    v.type = o->type;
    v.u.o  = o;
    return v;
}

// TAGS (atmos-lang#180)
//
// Every object has a tag, held in its header as an index in a registry
// of the tags used so: a tag (A_TAG) that tags an object is kept for
// the rest of the run, and its own header holds its index (tags are
// interned and take no tag themselves). A table, a task and a pool may
// change their tag; a function or a task prototype has the tag it was
// created with; a native has its C kind; the other values have none.

// The code of the tag `s` (an A_TAG), registered at its first use; 0
// for nil, or for any other value.
uint32_t a_tag_id (AVal s);

struct AStr;

// Registers the interned name `x` of a tag, at its first use, and gives
// its code (str.c).
uint32_t a_tag_reg (struct AStr* x);

// The codes of the tags that the runtime compares on hot paths, set when
// the first tag is made: `:clock`, `:task`, `:parent`, `:global`.
extern uint32_t a_tag_k_clock, a_tag_k_task, a_tag_k_parent, a_tag_k_global;

// The tag of the code (borrowed): a tag, or nil for 0.
AVal a_tag_str (uint32_t id);

// The mask of the levels of a code (atmos-tag#7): its bits down to its
// lowest group that is not zero (16/8/5/3, from the high bits).
static inline uint32_t a_tag_mask (uint32_t c) {
    return (c & 0x7u)    ? 0xFFFFFFFFu :
           (c & 0xF8u)   ? ~0x7u :
           (c & 0xFF00u) ? ~0xFFu : ~0xFFFFu;
}

// The code `i` is `j`, or a code under it.
static inline int a_tag_under_i (uint32_t i, uint32_t j) {
    return (i & a_tag_mask(j)) == j;
}

// `t` is `p`, or `p` and a dot and more (`t <= p` of two tags).
static inline int a_tag_under (AVal t, AVal p) {
    // the codes the values hold (A_TAG_CODE)
    return a_tag_under_i((uint32_t)(uintptr_t) t.u.o, (uint32_t)(uintptr_t) p.u.o);
}

// The code of the type of `v`, with its subtype: its byte (AType).
uint32_t a_type_code (AVal v);

// The text of the tag `t` (borrowed): `:x`, or `:"a b"` for a name that
// is not made of letters, digits, `_` and `.` (atmos-strings#17a).
AVal a_tag_text (AVal t);

// The name `s` of `n` bytes is written with no quotes: letters, digits,
// `_` and `.` only.
int a_tag_isname (const char* s, size_t n);

// The tag of any value (borrowed): a tag, or nil.
AVal a_tagof (AVal v);

static inline int a_truthy (AVal v) {
    A_CHK(v);
    return !(v.type==A_NIL || (v.type==A_BOOLEAN && !v.u.b));
}

///////////////////////////////////////////////////////////////////////////////
// STATUS
///////////////////////////////////////////////////////////////////////////////

// Non-local exits propagate as a returned status, never longjmp.
// A_AWAIT is internal: a task suspended at an await.
// A_JOIN is internal: a branch of a `par :any` terminated.
// A_GOTO is internal: a goto leaves blocks for a label of an enclosing
// one (atmos-goto); the payload holds the jump.
typedef enum {
    A_OK, A_ERROR, A_ESCAPE, A_BREAK, A_RETURN, A_ABORT, A_AWAIT, A_JOIN,
    A_SKIP, A_GOTO
} AStatus;

// tag(v, t): the new tag of a table, a task or a pool; an error for the
// other values.
AStatus a_settag (AVal v, AVal tag);

// Raises an error with a formatted message as its value.
AStatus a_error (const char* fmt, ...);

// Raises the payload as an error.
AStatus a_throw (void);

// Raises the payload as an escape: a tag (or tagged table) to match a
// `do :X` block, then the values of the block.
AStatus a_escape (void);

// The pending escape matches the tag of a block.
int a_escape_is (AVal tag);


// Turns an escape that no block matched into an error.
AStatus a_escape_err (void);

// First value of the pending error, as a string.
const char* a_error_msg (void);

// An error of a thread, as text with its trace, raised again in the
// program (thread.c).
#define A_ERR_TRACE 32
typedef struct AErr {
    // a static value thrown (a tag, a number...) is kept as it is; any
    // other, as its text
    int  isval;
    AVal val;
    char msg[512];
    int  thr, n, more;
    int  calls[A_ERR_TRACE];
} AErr;
void    a_err_save (AErr* e);
AStatus a_err_load (const AErr* e);

// The value stack and the payload of a thread (thread.c).
int  a_state_new  (void);
void a_state_free (void);

// For C called by a thread (atmos-threads#6): whether the thread was
// asked to stop (an abort; 0 in the program), which C that runs long may
// test to return early; and a section that no cancel cuts, around C that
// must not stop in the middle (as one that allocates), nested. Names to
// be confirmed by the author.
#ifdef ATM_THREAD
int  atm_thread_stopped   (void);
void atm_thread_protect   (void);
void atm_thread_unprotect (void);
#else
static inline int  atm_thread_stopped   (void) { return 0; }
static inline void atm_thread_protect   (void) { }
static inline void atm_thread_unprotect (void) { }
#endif

#ifdef ATM_THREAD
// The seed of math.random of a new thread, drawn by the program; and
// its setting in the thread (std.c).
uint32_t atm_rng_fork (void);
void     atm_rng_set  (uint32_t x);
#endif

// The flag of abort of the running thread (NULL in the program): a
// thread whose block ended stops at the next step of a loop and at the
// next call (atmos-threads#5.1), with A_ABORT, which unwinds it.
#ifdef ATM_THREAD
#include <stdatomic.h>
extern A_TLS _Atomic int* a_thr_stop;
// inside a defer, which runs to its end (#12)
extern A_TLS int a_thr_defer;
static inline AStatus a_thr_chk (void) {
    return (a_thr_stop!=NULL && a_thr_defer==0 &&
            atomic_load_explicit(a_thr_stop, memory_order_relaxed)) ? A_ABORT : A_OK;
}
#else
static inline AStatus a_thr_chk (void) {
    return A_OK;
}
#endif

// Threads (thread.c), with ATM_THREAD. The loops of the program deliver
// the ends of threads as events (`atm_thr_drain`); with nothing else to
// await, they wait for one (`atm_thr_wait`: up to `us` microseconds, or
// forever with -1; true if one ended). `atm_thr_quit` stops them all:
// it waits a moment for those that stop, and gives true if one is still
// running (stuck in C), whose values must not be released.
int     atm_thr_pending (void);
int     atm_thr_wait    (double us);
AStatus atm_thr_drain   (void);
int     atm_thr_quit    (void);
// The handle of a thread, and whether the program saw its end.
int     a_thr_is    (AVal v);
int     a_thr_ended (AVal v);
// The end of a thread: an emit of its handle to the subtree of the task
// `own` that started it (task.c).
struct ATask;
AStatus a_emit_thread (struct ATask* own, AVal h);

// Shared values (atmos-threads#3, thread.c): `share e`, `*e` inside a
// lock (a copy that enters the box), the check of a value that leaves
// it (P1), and the handle of a box.
AStatus a_share   (AVal* dst, AVal v);
AStatus a_move_var (AVal* dst, AVal* slot, int frozen);
AStatus a_move_idx (AVal* dst, AVal t, AVal k, int frozen);
AStatus a_shr_chk (AObj* h, AVal v);
int     a_shr_is  (AVal v);

// Source line being executed, set by the generated code. An error
// records it, and so does every call it propagates through.
extern A_TLS int a_lin;

// Source files of the program, set by the generated code. A line in
// `a_lin` carries the index of its file in the upper bits.
extern const char* atm_files[];
#define A_LIN_FILE(n) ((n) >> 20)
#define A_LIN_LINE(n) ((n) & 0xFFFFF)

// Depth of the block being executed, set by the generated code.
//  - a block is one deeper than its parent block
//  - the block of the main chunk has depth 1
//  - a function body is one deeper than the block of its caller
//  - a task body is one deeper than the block it is attached to
extern A_TLS int a_depth;

// Nesting of data that the deep operations walk (to.string, data.copy,
// is.deep, is.sub, ??, &): bounded to protect the C stack (review D-L5).
#define A_DEEP_MAX 5000

// Shows the pending error and its trace: the calls it crossed, from
// the outermost one, then the line that raised it.
void a_error_dump (void);
void a_trace_await (int lin);

// The text of `X.dump(v)` (owned), or NULL if the value cannot be
// written (then an error is left pending).
char* a_dump_text (AVal v);

// Payload of the pending exit: the values of a break, escape, return,
// or throw, kept outside the value stack while blocks unwind.
extern A_TLS struct AVal* a_pay;
extern A_TLS int          a_pay_n;

///////////////////////////////////////////////////////////////////////////////
// MEMORY
///////////////////////////////////////////////////////////////////////////////

// Ownership convention:
//  - arguments are borrowed
//  - return values are owned (+1)
//  - a variable, slot, or stack position owns one reference

void a_free (AObj* o);

// With threads, a tag is never released (str.c): it is not counted, so
// that the program and its threads share it with no race.
// A tag is static (atmos-tag#12): the value holds its code, so only the
// dynamic values are counted, in every build.
#define A_COUNTED A_NATIVE_RESOURCE

static inline void a_inc (AVal v) {
    A_CHK(v);
    if (v.type >= A_COUNTED) {
        if (A_THR_FOREIGN(v.u.o)) {
            return;
        }
        v.u.o->rc++;
    }
}

// The last reference to a task or pool, besides that of the tree of
// tasks, went away.
void a_dropped (AObj* o);

static inline void a_dec (AVal v) {
    if (v.type >= A_COUNTED) {
        if (A_THR_FOREIGN(v.u.o)) {
            return;
        }
        if (--v.u.o->rc == 0) {
            a_free(v.u.o);
        } else if (v.u.o->rc==1 &&
            (v.type==A_XTASK || v.type==A_TASKS || v.u.o->pinned==4))
        {
            a_dropped(v.u.o);
        }
    }
}

// Stores a value into a place, with no release, field by field: a
// value is built by two stores (its type and its payload), and a load
// of the whole value right after them (as a compiler does for the copy
// of a struct) cannot be forwarded from the stores, and stalls.
static inline void a_put (AVal* dst, AVal v) {
    dst->type = v.type;
    dst->u    = v.u;
}

// Stores an owned value into a slot, releasing the old one.
static inline void a_set (AVal* dst, AVal v) {
    AVal old;
    old.type = dst->type;
    old.u    = dst->u;
    a_put(dst, v);
    a_dec(old);
}

// Stores a borrowed value into a slot, releasing the old one.
static inline void a_cpy (AVal* dst, AVal v) {
    a_inc(v);
    a_set(dst, v);
}

// Releases a slot.
static inline void a_clr (AVal* dst) {
    a_set(dst, a_nil());
}

// Moves a slot into another, emptying the source.
static inline void a_mov (AVal* dst, AVal* src) {
    AVal v = *src;
    *src = a_nil();
    a_set(dst, v);
}

// Initializes `n` new slots.
static inline void a_nils (AVal* vs, int n) {
    for (int i=0; i<n; i++) {
        vs[i] = a_nil();
    }
}

// Releases `n` slots.
static inline void a_clrs (AVal* vs, int n) {
    for (int i=0; i<n; i++) {
        a_clr(&vs[i]);
    }
}

///////////////////////////////////////////////////////////////////////////////
// VALUE STACK
///////////////////////////////////////////////////////////////////////////////

// One global value stack: the caller pushes arguments, the callee
// pushes results. Every position below `a_top` owns its value.

extern A_TLS AVal* a_stk;
extern A_TLS int   a_top;

void a_stk_overflow (void);

// Slots of the stack of values, allocated once at start (16 bytes each:
// 4 MB by default). A target with little memory builds the runtime
// with a smaller one, as in `-DA_STK_MAX=4096`.
#ifndef A_STK_MAX
#define A_STK_MAX (1 << 18)
#endif

// Pushes an owned value.
static inline void a_push (AVal v) {
    if (a_top >= A_STK_MAX) {
        a_stk_overflow();
    }
    a_put(&a_stk[a_top++], v);
}

// Pushes a borrowed value.
static inline void a_pushc (AVal v) {
    a_inc(v);
    a_push(v);
}

// Pushes the value of a slot, emptying it.
static inline void a_pushm (AVal* src) {
    a_push(*src);
    *src = a_nil();
}

// Releases all values from `top` up.
static inline void a_settop (int top) {
    while (a_top > top) {
        a_dec(a_stk[--a_top]);
    }
}

// Moves the first result at `base` (or nil) into a slot and releases
// the others.
static inline void a_ret1 (AVal* dst, int base) {
    if (a_top > base) {
        a_set(dst, a_stk[base]);
        a_stk[base] = a_nil();
    } else {
        a_clr(dst);
    }
    a_settop(base);
}

// Moves the top value into a slot.
static inline void a_pop (AVal* dst) {
    a_set(dst, a_stk[--a_top]);
}

// Makes the top `n` values exactly `want`: drops the extra ones, or
// completes with nils.
static inline void a_adj (int n, int want) {
    for (; n>want; n--) {
        a_dec(a_stk[--a_top]);
    }
    for (; n<want; n++) {
        a_push(a_nil());
    }
}

// Shifts the top `n` values up, opening `k` empty positions below.
static inline void a_open (int n, int k) {
    if (a_top + k > A_STK_MAX) {
        a_stk_overflow();
    }
    for (int i=a_top-1; i>=a_top-n; i--) {
        a_put(&a_stk[i+k], a_stk[i]);
    }
    for (int i=a_top-n; i<a_top-n+k; i++) {
        a_stk[i] = a_nil();
    }
    a_top += k;
}

// Fills an opened position with a borrowed value.
static inline void a_putc (int i, AVal v) {
    a_inc(v);
    a_stk[i] = v;
}

// Fills an opened position with the value of a slot, emptying it.
static inline void a_putm (int i, AVal* src) {
    a_put(&a_stk[i], *src);
    *src = a_nil();
}

///////////////////////////////////////////////////////////////////////////////
// PAYLOAD
///////////////////////////////////////////////////////////////////////////////

// Releases the payload.
void a_pay_clear (void);

// Appends an owned value.
void a_pay_add (AVal v);

// Appends a borrowed value.
static inline void a_pay_addc (AVal v) {
    a_inc(v);
    a_pay_add(v);
}

// Appends the value of a slot, emptying it.
static inline void a_pay_addm (AVal* src) {
    a_pay_add(*src);
    *src = a_nil();
}

// Moves value `i` of the payload (or nil) into a slot.
void a_pay_take (AVal* dst, int i);

// Moves the top `n` values of the stack into the payload, replacing
// it.
void a_pay_pull (int n);

// Moves the payload onto the stack. Returns the number of values.
int a_pay_push (void);

// A payload set aside while other code runs (defers, catch tests), with
// the `par :any` of a pending A_JOIN (`a_join_key`), which the other
// code may change (sdl-pingus, atmos#135).
typedef struct APay {
    AVal* v;
    int   n;
    int   cap;
    void* key;
} APay;

// Moves the payload into `s`, leaving it empty.
void a_pay_save (APay* s);

// Releases the payload and moves `s` back.
void a_pay_restore (APay* s);

// Releases a saved payload.
void a_pay_drop (APay* s);

// The values of a test of `if` and `match` (multi M9): the top n values
// of the stack, kept in *dst; their count; the value i (borrowed), or nil.
void a_vals_pack (AVal* dst, int n);
int  a_vals_n    (AVal vs);
AVal a_vals_at   (AVal vs, int i);

// Tests the pending error against the condition of a catch:
//  - true: any error
//  - false: none
//  - function: called with the thrown values; catches if its first
//    result holds, and the other results replace the thrown values
//  - otherwise: the first thrown value `??` the condition
// Sets `ok`. Fails if the function fails.
AStatus a_catch (AVal cnd, int* ok);

///////////////////////////////////////////////////////////////////////////////
// STRINGS
///////////////////////////////////////////////////////////////////////////////

// A string is a mutable buffer of bytes, by reference, with the API of a
// vector (atmos-strings #2b, #14d): `s@i` is a byte, an integer 0 to 255
// (#4). It is not interned: two strings are the same only if they are the
// same object (`raw.equal`); `==` on a string is an error (#12b), and `??`
// compares contents (#13). A literal is one frozen object per site
// (atmos-const#20), and `&s` freezes a string held by one reference
// (#18b): a frozen string refuses every write.
// A tag (`:x`) is a type of its own, A_TAG, with the same layout: the
// name with no colon, interned and immutable, so `:x` and "x" are
// different values.
// Contents are NUL-terminated for C interop; `s` is valid until the next
// write into the string.

typedef struct AStr {
    AObj     hdr;
    // a tag: of the name; a string: of its identity, fixed at its birth
    // (a string key is matched by identity, atmos#88)
    uint32_t hash;
    uint32_t len;
    // bytes that `s` holds, the NUL excluded
    uint32_t cap;
    uint8_t  frozen;
    // `buf`, or a buffer of its own once the string grows
    char*    s;
    char     buf[];
} AStr;

// The text of a tag lives in the registry (atmos-tag#12): the object of
// its name, by its code (val.c).
AStr* a_tag_ostr (uint32_t code);

// The bytes of a string, or the name of a tag (borrowed).
static inline AStr* a_bytes_of (AVal v) {
    return (A_TYPE5(v.type) == A_TYPE5(A_TAG)) ?
        a_tag_ostr((uint32_t)(uintptr_t) v.u.o) : (AStr*) v.u.o;
}
#define A_BYTES_OF(v) a_bytes_of(v)

// A new mutable string (a value of type `bytes`) with the given contents
// (owned); with `s` NULL, `len` bytes to be filled by who calls. Named
// a_strz/a_str before atmos#109a: a string is a key by identity (atmos#88),
// so a key or a name made in C is a tag, `a_tagz`, and `a_bytesz` is only
// for text.
AVal a_bytes  (const char* s, size_t len);
AVal a_bytesz (const char* s);
// A literal: one frozen object per site, A_KONST, immune to the pin.
AVal a_str_lit (const char* s, size_t len);
// Two strings with the same contents: the pointer inline, the length and
// the bytes out of line (str.c).
int a_str_eq_x (AStr* x, AStr* y);
static inline int a_str_eq (AVal a, AVal b) {
    return A_BYTES_OF(a)==A_BYTES_OF(b) || a_str_eq_x(A_BYTES_OF(a), A_BYTES_OF(b));
}

static inline int a_str_frozen (AVal v) {
    return A_BYTES_OF(v)->frozen;
}

// Makes room for `n` more bytes in the mutable string `x`.
void a_str_grow (AStr* x, size_t n);

// Appends bytes to the mutable string `x`.
void a_str_add (AStr* x, const char* s, size_t n);

// The 64-bit FNV-1a of the bytes (str.c): `to.tag(s, :hash)` names a
// tag by it, and the intern table takes its low 32 bits.
uint64_t a_hash64 (const char* s, size_t len);

// Interned tag with the given name, with no colon (owned).
AVal a_tagn (const char* s, size_t len);
AVal a_tagz (const char* s);
AVal a_gtagn (const char* s, size_t len);
AVal a_gtagz (const char* s);
// a goto tag (atmos#231): `::x::`, its name at s+2 with len-4 bytes
#define A_GTAG_IS(v) ((v).type==A_TAG_GOTO)
#define A_TAG_OF(v) a_bytes_of(v)

// A tag is static (atmos-tag#12): the value holds the code of the tag in
// place of a pointer, with no heap and no count; two tags are the same
// tag when their codes are.
#define A_TAG_CODE(v) ((uint32_t)(uintptr_t)(v).u.o)
static inline AVal a_tagv (uint32_t code, int gto) {
    AVal v;
    v.type = gto ? A_TAG_GOTO : A_TAG;
    v.u.o  = (AObj*)(uintptr_t) code;
    return v;
}

// The tag named by a C string that may be NULL, which gives nil (owned).
static inline AVal a_tagzn (const char* s) {
    return (s == NULL) ? a_nil() : a_tagz(s);
}

// A string or a tag: both hold bytes.
static inline int a_istext (AVal v) {
    return v.type==A_BYTES || v.type >> 3 == A_TAG >> 3;
}

// A C number as an integer or as a float, according to its type.
#define a_number(x) _Generic((x),                                   \
    float: a_num, double: a_num, long double: a_num,                \
    default: a_int)(x)

// A C string that may be NULL, which gives nil (owned).
static inline AVal a_bytesn (const char* s) {
    return (s == NULL) ? a_nil() : a_bytesz(s);
}

///////////////////////////////////////////////////////////////////////////////
// TABLES
///////////////////////////////////////////////////////////////////////////////

// One mutable table type with an array part and a hash part.
//
// Array part: keys `0..an-1`. Its last element is never nil, so `an`
// is always a border: `t@(an-1)` is not nil and `t@(an)` is nil.
//
// Hash part: dense entries in insertion order, plus an open
// addressing index into them. A deleted entry leaves a tombstone,
// compacted on rehash.

typedef struct AEnt {
    AVal k;
    AVal v;
} AEnt;

typedef struct ATab {
    AObj     hdr;
    AVal*    arr;
    uint32_t an;
    uint32_t acap;
    AEnt*    ents;
    uint32_t en;
    uint32_t ecap;
    uint32_t elive;
    // frozen (atmos-const): nothing writes into it; it takes the padding
    // before `idx`
    uint8_t  frozen;
    // frozen or finalized (A_FIN): a write takes the slow path, with one
    // test in the fast one (atmos-const#22)
    uint8_t  slow;
    int32_t* idx;
    uint32_t icap;
} ATab;

#define A_TABLE_OF(v) ((ATab*)(v).u.o)

// The states of `frozen` (data#7): 0 mutable; frozen by data.freeze,
// written again after data.unfreeze of its root (A_FROZEN_ROOT, the value
// given to data.freeze; A_FROZEN, a value inside it); A_CONST, born so (a
// literal, `&[...]`, a library, a string of to.string), never written.
#define A_FROZEN      1
#define A_CONST       2
#define A_FROZEN_ROOT 3

// Nothing writes into it: frozen or a constant.
static inline int a_is_frozen (AVal v) {
    return (v.type==A_TABLE && A_TABLE_OF(v)->frozen) ||
           (v.type==A_BYTES && A_BYTES_OF(v)->frozen);
}

// New empty table (owned).
AVal a_tab (void);

// Value of a key (borrowed), or nil.
AVal a_tab_get (ATab* t, AVal k);

// Assigns a key, which must be neither nil nor NaN. Nil deletes it.
void a_tab_set (ATab* t, AVal k, AVal v);

// Iteration: array part, then hash part in insertion order.
// Starts with `*pos == 0`. Returns 0 at the end.
int a_tab_next (ATab* t, uint32_t* pos, AVal* k, AVal* v);

// Position of the iteration right after key `k`, or its start if nil.
// Returns 0 if the table has no such key.
int a_tab_after (ATab* t, AVal k, uint32_t* pos);

// t@k
static inline AStatus a_index (AVal* dst, AVal t, AVal k);
// The general case of `a_index`.
AStatus a_index_x (AVal* dst, AVal t, AVal k);

// set t@k = v
static inline AStatus a_setindex (AVal t, AVal k, AVal v);
// The general case of `a_setindex`.
AStatus a_setindex_x (AVal t, AVal k, AVal v);

// #v
AStatus a_len (AVal* dst, AVal v);

// t@#  (last element)
AStatus a_index_last (AVal* dst, AVal t);

// set t@# = v
AStatus a_setindex_last (AVal t, AVal v);

// set t@+ = v  (append)
AStatus a_setindex_next (AVal t, AVal v);
AStatus a_out_next (AVal* k, AVal t);

// :X [...], :X (t): the tag of a table (atmos-lang#180: a prototype
// gets its tag in its header, as `func :X (...)`)
AStatus a_tag (AVal t, AVal tag);

// Moves the top `n` values of the stack into the keys `i, i+1, ...`,
// in a constructor: an unpinned table takes its floor from them, and a
// pinned one fails on a value that it cannot hold.
AStatus a_tab_fill (AVal t, int i, int n);

// Sets a key of a table, which was checked: a value that a pinned
// table owned in that key is retired (`a_retire`).
void a_tab_put (ATab* t, AVal k, AVal v);

// Arguments that wait in a table: those of a task spawned by an
// await, and the extra ones of a variadic task. The table keeps their
// number, since they may be nil.
//  - pack: moves the top `n` values of the stack into the table
//  - unpack: pushes them back, and returns how many
void a_args_pack (AVal t, int n);
int  a_args_unpack (AVal t);

///////////////////////////////////////////////////////////////////////////////
// FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

struct AFunc;

// Arguments are `argv[0..argc)`, on the value stack. The function
// pushes its results and returns a status.
typedef AStatus (*AFn) (struct AFunc* self, int argc, AVal* argv);

struct AProto;

// A function, or a task prototype (type A_TASK, with `task` set).
typedef struct AFunc {
    AObj hdr;
    AFn  fn;
    const struct AProto* task;
    int  ncap;
    // closed (atmos-const#8a, atmos-threads#4c.1): every capture and every
    // global it reaches is a `val` with a constant (data#16); set by the compiler and by the
    // libraries. Only a closed function enters a constant table. It
    // takes the padding before `caps`, with `step`.
    uint8_t closed;
    // a step of `iter` (liter.c): a native iterator whose call needs
    // nothing of a_call (no line, no depth, no abort to check), which
    // another stage of `iter` calls directly
    uint8_t step;
    AVal caps[];
} AFunc;

#define A_FUNCTION_OF(v) ((AFunc*)(v).u.o)

// New function with `ncap` empty captures (owned).
AVal a_func (AFn fn, int ncap);

// A closure is born with its floor at the deepest block among its
// captures. Called once they are set.
void a_func_scope (AVal f);

// A slice (atmos-slices): positions `off` to `off+cap-1` of a base
// vector, a table or bytes, with no copy. It has the layout of a
// function with three captures (`caps[0]` the base, `caps[1]` and
// `caps[2]` integers), so that the rules of memory treat it as a closure
// over its base: it holds the base by a count, and does not leave the
// block of a pinned base (#4).
#define A_SLICE_BASE(v) (A_FUNCTION_OF(v)->caps[0])
#define A_SLICE_OFF(v)  (A_FUNCTION_OF(v)->caps[1].u.i)
#define A_SLICE_CAP(v)  (A_FUNCTION_OF(v)->caps[2].u.i)
// The kind of its base, kept when the slice itself is finalized and its
// captures cleared: 1 for bytes (in the field `closed`, unused by a slice).
#define A_SLICE_IS_BYTES(v) ((v).type==A_SLICE_BYTES)

// New slice of `base` (a table or bytes, borrowed), from position `off`,
// with `cap` positions (owned).
AVal a_slice (AVal base, int64_t off, int64_t cap);


// A new table or bytes with the elements of a slice now (owned), for the
// functions that read a vector.
AVal a_slice_copy (AVal v);


// a_bytes_c(v, &s): the text of the bytes `v` for C, ended by a NUL, in `*s` (borrowed:
// valid while `v` is): an error for a slice of bytes, which has no NUL of
// its own (atmos-slices#115a), for dead bytes, and for any other value.
// A native that reads text from a value that it has not checked uses it
// instead of `A_BYTES_OF(v)->s`.
// a_bytes_c_x gives its error.
AStatus a_bytes_c_x (AVal v);

// a_text(v): the same text, as an expression, for native code, where the
// variable `AStatus st` is in scope (atmos-slices#120a). On a value that is
// not live bytes, it sets `st` to the error of a_bytes_c, unless `st` holds
// one already, and gives "": the C around it goes on with an empty text, and
// the native raises right after its literal. `$x:text` in a native literal
// is `a_text($x)`.
// a_text_x is its slow path.
const char* a_text_x (AVal v, AStatus* st);
#define a_text(v) a_text_st((v), &st)

// a_cint(v, "x") and a_cnum(v, "x"): the number `v` as a C integer (AInt)
// and as a C float (AFloat), for native code, where `AStatus st` is in
// scope (atmos#160). `x` is the name of the argument, for the error. A
// float given to a_cint is truncated toward zero, as `(AInt)` does in C,
// and is an error when it does not fit (an infinity, a NaN, or too large).
// On a value that is not a number, they set `st` to the error, unless `st`
// holds one already, and give 0, as a_text does. `$x:int` and `$x:number`
// in a native literal are `a_cint($x, "x")` and `a_cnum($x, "x")`.
// a_cint_x and a_cnum_x are their slow paths.
AInt   a_cint_x (AVal v, const char* x, AStatus* st);
AFloat a_cnum_x (AVal v, const char* x, AStatus* st);
#define a_cint(v,x) a_cint_st((v), (x), &st)
#define a_cnum(v,x) a_cnum_st((v), (x), &st)

// a_cptr(v, "x"): the pointer `v` (atmos#224) as a C `void*`, for native
// code, as a_cint: on a value that is not a pointer, it sets `st` to the
// error, unless `st` holds one already, and gives NULL. `$x:pointer` in a
// native literal is `a_cptr($x, "x")`. a_cptr_x is its slow path.
void* a_cptr_x (AVal v, const char* x, AStatus* st);
#define a_cptr(v,x) a_cptr_st((v), (x), &st)


// A captured mutable variable lives in a box, shared by the function
// that declares it and by the closures that capture it.
typedef struct ABox {
    AObj hdr;
    AVal v;
} ABox;

#define A_BOX_OF(x) ((ABox*)(x).u.o)

// New box holding nil (owned).
AVal a_box (void);

// The value in the box `*b`, or a nil with no box (a declaration that
// was not reached).
static inline AVal* a_box_ref (AVal* b) {
    static AVal NIL;
    if (b->type != A_BOX) {
        NIL.type = A_NIL;
        return &NIL;
    }
    return &A_BOX_OF(*b)->v;
}

///////////////////////////////////////////////////////////////////////////////
// NATIVES
///////////////////////////////////////////////////////////////////////////////

// A native box holds a C pointer, with a finalizer that runs exactly
// once: when the box is closed, when it is released, or when its pin
// block ends. The kind tells boxes of different C types apart: it is
// compared by address.

typedef struct ANat {
    AObj        hdr;
    void*       ptr;
    void      (*fin) (void*);
    const char* kind;
    // values that it holds (`a_nat_holds`), each with a reference
    AVal*       holds;
    int         nholds;
    // natives that hold it and are not closed yet: its close waits
    // for them, so that a child is always finalized before its parent
    int         nheld;
    // the task whose block pinned it, with a reference (NULL: unpinned):
    // who awaits at it lives there (events A8)
    struct ANode* own;
    uint8_t     pending;
    uint8_t     closed;
} ANat;

#define A_NATIVE_OF(v) ((ANat*)(v).u.o)

// New box (owned). The finalizer may be NULL.
AVal a_nat (void* ptr, void (*fin)(void*), const char* kind);

// The value is a box of the given kind. The kinds are compared by
// address first and then by text: the same literal may have two
// addresses (C does not promise one), as when the C compiler splits the
// program in partitions (`-flto`) and does not merge the literals
// (`-fsanitize=address`).
static inline int a_nat_is (AVal v, const char* kind) {
    if (v.type != A_NATIVE_RESOURCE) {
        return 0;
    }
    const char* k = A_NATIVE_OF(v)->kind;
    if (k == kind) {
        return 1;
    }
    if (k==NULL || kind==NULL) {
        return 0;
    }
    while (*k!='\0' && *k==*kind) {
        k++;
        kind++;
    }
    return *k == *kind;
}

// The pointer of a box, or NULL once it is closed.
static inline void* a_nat_ptr (AVal v) {
    return A_NATIVE_OF(v)->ptr;
}

// Runs the finalizer now, unless it has run.
void a_nat_close (AVal v);

// Pushes the extra arguments of a variadic function: those from
// position `npar` on. Returns how many.
static inline int a_dots (int argc, AVal* argv, int npar) {
    for (int i=npar; i<argc; i++) {
        a_pushc(argv[i]);
    }
    return (argc > npar) ? argc-npar : 0;
}

// Calls `f` with the arguments at `[base,a_top)`.
// On success, the results replace the arguments at `[base,a_top)`.
// Otherwise, the stack is unwound to `base`.
AStatus a_call (AVal f, int base);

// A call expanded in place failed at the line `lin` (inline): the trace
// gives it, as `a_call` does.
void a_call_trace (int lin);

///////////////////////////////////////////////////////////////////////////////
// TASKS
///////////////////////////////////////////////////////////////////////////////

struct ATask;
struct ATrail;
typedef struct APatt APatt;

// Why a task is resumed:
//  - R_START: first execution
//  - R_EVENT: an emit matched its await; the results are the payload
//  - R_EXIT:  a child delivered a non-local exit, raised at its await
//  - R_ABORT: it unwinds from its await
//  - R_LATE:  a task it waited for has ended; it goes on with the exit
//             of a block
typedef enum {
    R_START, R_EVENT, R_EXIT, R_ABORT, R_LATE
} AKind;

// A trail is a line of execution of a task: its body, or a transparent
// block nested in it (a branch of a `par`, a `spawn {...}`, the block
// of a `mute on`). A transparent block has no identity: it shares
// the frame of its task, and its state lives inside that frame. The
// trails of a prototype are known at compile time, and so is their
// tree: a block that spawns another is its parent.

// Generated: runs a trail from its resumption point until it awaits
// (A_AWAIT) or terminates (any other status).
typedef AStatus (*AResume) (struct ATask* t, struct ATrail* tr, AKind k);

// Static description of a trail.
typedef struct ATrailD {
    AResume resume;
    // tree of trails: parent, first child, and next sibling (-1 for
    // none). Siblings are in source order.
    int16_t up;
    int16_t kid;
    int16_t next;
    // nesting level of its outermost block: 0 for the body of the task
    int16_t level;
} ATrailD;

// Static description of a task prototype.
typedef struct AProto {
    // slots of the frame; parameters take the first ones, then a
    // table with the extra arguments, if variadic
    int nslots;
    int npar;
    int dots;
    // trails: the first one is the body
    int ntrails;
    const ATrailD* trails;
    // labels (atmos-goto), for `data.path`
    int nlabels;
    const struct ALabelD* labels;
    // a block, `pin t = spawn {...}` or `spawn @p {...}`: `pub` inside it is
    // its owner
    int own;
} AProto;

// New task prototype with `ncap` empty captures (owned).
AVal a_task (const AProto* p, int ncap);

// Node of the task tree: a task or a pool. A node owns one reference
// to each child, in spawn order.
typedef struct ANode {
    AObj   hdr;
    // place among the tasks of its pool: the children of a pool are in
    // the order of `ord`, except while the pool is traversed (pool order)
    int64_t ord;
    struct ANode*  up;
    struct ANode** dns;
    int    ndns;
    int    cdns;
    // traversals in progress: children are only removed at zero
    int    trav;
    uint8_t dirty;
    // terminated task, or released pool
    uint8_t dead;
    // its block is being left, but waits before aborting it: emits
    // skip the subtree meanwhile
    uint8_t doomed;
    // muted off: emits skip the subtree, unless a filter matches
    uint8_t muted;
    struct APatt** filt;
    int    nfilt;
    // trail of the parent task that spawned the node
    uint16_t trail;
    // in the list of the nodes that were dropped
    uint8_t  dropq;
    // a `set :out` took its reference out of its block: who awaits at it
    // may be anywhere
    uint8_t  out;
    // a task of a pool in its first step: not yet in the pool for a loop,
    // `#ts` and `emit @ts` (pool order, the author A.2)
    uint8_t  fresh;
} ANode;

typedef enum {
    T_RUNNING, T_SUSPENDED, T_DONE
} TStatus;

typedef enum {
    TR_OFF, TR_RUNNING, TR_SUSPENDED
} TRStatus;

// State of a trail that few trails need, allocated on demand.
typedef struct ATrailX {
    // pending exit of a block that waits: status, payload, and values
    // on the stack
    AStatus  wst;
    APay     wpay;
    AVal*    wstk;
    int      wn;
    // the trail that waits for this one to end
    struct ATrail* waiter;
    // exit that a child delivered while the trail was running, which
    // it takes when control returns to it
    AStatus  pst;
    APay     ppay;
    // `mute on`: tag of the events that mute the trail, and the
    // filters that pass while it is muted
    AVal     mtag;
    struct APatt** filt;
    int      nfilt;
    // `stage` (A_STAGE) or `solo` (A_SOLO): its pattern (none: all)
    uint8_t  gkind;
    struct APatt** gfilt;
    int      ngfilt;
    // the nodes of the patterns of its awaits, reused (no spawn)
    struct APatt* pa;
    int      npa;
    const void* pa_site;
    // a stage: the solos that it holds, the most recent last
    struct ATrail** gs;
    int      gn;
    // a solo: its stage, and the trails and nodes from the solo up
    // to it (the stage excluded), which an emit it captures follows
    struct ATrail* gup;
    void**   gpath;
    int      gpn;
    // `context`: the functions that set and restore the state, and
    // what `enter` returned while the context is applied
    uint8_t  ctx;
    AVal     enter;
    AVal     leave;
    AVal     cval;
    // the value it is bound to (`context X, ...`): its identity
    AVal     cobj;
    // `context <P>`: applied only for the emits that match the filter,
    // matched once per emit (`ctime`: the time of the last match)
    struct APatt** cfilt;
    int      ncfilt;
    uint32_t ctime;
    uint8_t  cpass;
} ATrailX;

#define A_STAGE 1
#define A_SOLO      2

// Pattern of an await: a single leaf, or a tree. The value is what
// the leaf compares to: a tag, a table, a task, a pool, a duration.
typedef struct ARoot {
    uint8_t kind;
    // the task was spawned by the pattern, which aborts it at the end
    uint8_t own;
    // `await @place pat`: it counts among the awaits of a place
    uint8_t at;
    // it counts among the awaits that may see the end of any task (1),
    // or it is registered at the task it awaits (2) (tend)
    uint8_t aw;
    AVal    v;
    // `await @place pat` (events E12): `v` is the place, `pat` the
    // pattern of the event, and `seen` the tasks of the pool at which it
    // happened (`await :all @ts pat`)
    AVal    pat;
    AVal    seen;
    union {
        // duration: time left, in whole units
        int64_t clk;
        // trails that must terminate
        struct { int32_t lo; int32_t n; } trs;
        // tree
        struct APatt* p;
    } u;
} ARoot;

typedef struct ATrail {
    // the await in course
    ARoot    root;
    ATrailX* x;
    // emit counter when the current await was established
    uint32_t time;
    // number of children of the task when the trail started: places
    // the trail among the tasks and pools that its parent spawned
    uint32_t rank;
    int32_t  pc;
    // depth of the block of the current await
    int32_t  adepth;
    // upper bound of `mindepth` among the tasks it spawned
    int32_t  conf;
    // tasks and pools it spawned that are still children of the task
    uint32_t nkids;
    // position among the trails of the task
    uint16_t idx;
    uint8_t  status;
    // abort requested while running: unwinds when control returns
    // (1: requested, 2: unwinding)
    uint8_t  aborted;
    // suspended in the exit of a block, until a task of the block that
    // is running below in the C stack unwinds
    uint8_t  waiting;
    // its block is being left, but waits before aborting it: emits
    // skip the trail meanwhile
    uint8_t  doomed;
    // muted off: emits skip the trail, unless a filter matches
    uint8_t  muted;
    // an exit of a child is pending
    uint8_t  pend;
    // a goto chose its resumption point (`pc`): it starts there
    // (atmos-goto)
    uint8_t  go;
    // the last label that it passed, plus one (0: none), for `data.path`
    int16_t  lab;
} ATrail;

// Frame of a task: its trails, then its slots. It is freed when the
// task terminates.
typedef struct AFrame {
    struct ATask* task;
    int    n;
    int    nt;
    ATrail trs[];
} AFrame;

// Task instance. The frame is freed at termination; the header lives
// while referenced, so `await t` and `t.x` keep working.
typedef struct ATask {
    ANode    node;
    const AProto* desc;
    AFunc*   proto;
    AFrame*  frame;
    AVal*    L;
    // trails of the frame (NULL after termination)
    ATrail*  trs;
    // of the body
    uint8_t  status;
    // who awaits its end (tend): 0 no one, 1 the trail `aw_i` of
    // `aw_t` alone, 2 more (or unknown)
    uint8_t  aw;
    int32_t  aw_i;
    struct ATask* aw_t;
    // the block that owns the task ended (it is out of scope): its fields
    // and its final value are gone
    uint8_t  gone;
    // it ended, and not by the end of its body: `:done.aborted`
    uint8_t  cut;
    // an `abort` names it, and tells its end to who awaits it: 1 when it
    // ends, later than the `abort` (it was running), 2 with the `abort`
    uint8_t  tell;
    // depth of the body block
    int      depth;
    // depth of the deepest pinned argument: the task cannot leave it
    int      mindepth;
    // the body of a module (`import`): ends with the block of its
    // import, after what started later
    int      mod;
    // the table of the fields (`t.x`), made on the first write
    AVal     fields;
    // its final values (multi M3): the value itself, or with `nret>1`
    // an internal table of them, which is pinned and released as one
    AVal     ret;
    int      nret;
    // pool it was spawned in, for identification only
    struct ATasks* pool;
    // of a `pin t = spawn {...}` block: the task that `pub` is inside it,
    // the running task at the spawn (one reference)
    struct ATask*  owner;
    // the tasks of a pool that were not freed yet, alive or not
    struct ATask*  zprev;
    struct ATask*  znext;
} ATask;

// The task of a trail.
#define A_TRAIL_TASK(tr)                                            \
    (((AFrame*)((char*)((tr) - (tr)->idx) - offsetof(AFrame,trs)))->task)

// Pool of tasks, with an optional limit (-1 for none).
typedef struct ATasks {
    ANode node;
    int   max;
    // the order of its tasks (pool order): `f(new, old)` tells whether
    // a new task goes before an old one (nil: at the end)
    AVal  f;
    // the least and the greatest `ord` given, and the last one
    int64_t lo;
    int64_t hi;
    int64_t last;
    // a task took its place while the pool was traversed: its children
    // are put in the order of `ord` when the traversals end
    uint8_t unsorted;
    // its tasks that were not freed yet, alive or not: what they hold
    // in their fields is released with the pool
    struct ATask* all;
    // `context X, tasks()`, `solo, tasks()`, `stage, tasks()`: a trail
    // that holds the context of the pool, or makes it a solo or a stage
    struct ATrail* ctx;
    // `await :any ts`, `:all ts`, `:all @ts`: the end of its tasks is an
    // emit to all (tend)
    uint8_t awaited;
} ATasks;

#define A_TASK_OF(v)  ((ATask*)(v).u.o)
#define A_TASKS_OF(v) ((ATasks*)(v).u.o)

// Innermost running task (NULL outside the program), and its trail
// that is running.
extern A_TLS struct ATask*  a_cur;
extern A_TLS struct ATrail* a_trl;

// The running trail was aborted by what it just did: it must unwind.
AStatus a_chk_aborted (AStatus st);

// The pool of a `spawn @p`: an error if `p` is nil.
AStatus a_spawn_pool (AVal pool);

// spawn :L T(...): the tag of the next instance, 0 for that of its
// prototype; the spawn takes it (and clears it) before anything else
// (atmos#216).
extern A_TLS uint32_t a_spawn_tg;

// spawn T(...): arguments at `[base,a_top)`. The pool is nil for none;
// a full pool gives nil.
AStatus a_spawn (AVal* dst, AVal proto, AVal pool, int base);

// The same, with no pool, for a spawn whose task is pinned by the
// block of the spawn: a statement, or the value of a `pin`. The task
// is pinned from birth, so that it owns what it stores in its fields
// already in its first run.
AStatus a_spawn_pin (AVal* dst, AVal proto, int base);

// Starts the body of a module, pinned to the block of its import.
AStatus a_spawn_mod (AVal* dst, AVal proto, int base);

// The same, for a spawn whose task goes to a field of the table `h`:
// if the table is pinned, the task is pinned with it from birth.
AStatus a_spawn_in (AVal* dst, AVal proto, int base, AVal h);

// spawn {...}, a branch of a par: starts trail `i` of the task, a
// transparent block.
AStatus a_trail_spawn (struct ATask* t, int i);
AStatus a_trail_solo  (struct ATask* t, int i, int kind, struct APatt** fs, int n);
// solo [<P>], spawn T(...)  stage [<P>], tasks(): the task or the pool
// created by the next `a_spawn` or `a_tasks` is a solo or a stage
// (`kind`); takes over the `n` filters.
AStatus a_solo_bind (int kind, struct APatt** fs, int n);

// End of the block that started trail `i`, if it is still active: it
// is aborted. As `a_pin_end`, the trail `me` that executes the block
// may have to wait: `a_trail_doom` is then its `a_pin_doom`.
int  a_trail_end (struct ATrail* me, int i, AStatus* st, int base);
void a_trail_doom (struct ATask* t, int i);

// mute P on :T {...}: events `:T [true]` and `:T [false]` mute and
// unmute trail `i` from now on. Takes over the filters (`!P`).
void a_trail_mute (struct ATask* t, int i, AVal tag, APatt** fs, int n);
// context X {...}: binds trail `i` to the context value X, before it
// starts. X is `:Context [enter=f, leave=g]`: `tag`, `ken` and `klv`
// are the tag and the two keys.
AStatus a_trail_context_val (struct ATask* t, int i, AVal v, AVal tag,
                             AVal ken, AVal klv);
// context X, spawn T(...)  context X, tasks(): binds the task or the pool created
// by the next `a_spawn` or `a_tasks`; takes over the `n` filters.
AStatus a_ctx_bind (AVal v, AVal tag, AVal ken, AVal klv,
                    struct APatt** fs, int n);
// context <P> ...: takes over the `n` filters
AStatus a_trail_context_filt (struct ATask* t, int i, struct APatt** fs, int n);
// enter F, leave F in the block of the context in trail `i`: `enter`
// applies it from now on; `a_ctx_end` leaves it (if applied) and drops
// both, with the defers of the block.
AStatus a_ctx_enter (struct ATask* t, int i, AVal f);
AStatus a_ctx_leave (struct ATask* t, int i, AVal f);
AStatus a_ctx_end   (struct ATask* t, int i);

// GOTO (atmos-goto)
//
// A label of a function, in its static table: its name (with no colon),
// the trail whose function has its code and its resumption point there,
// its block, the label of the level that holds the block (-1: none) with
// its element in it, the number of elements of the level that it names
// (0: none), the first trail of those elements when they are trails (-1:
// none), the label before the loop with names whose body holds it (-1:
// none), and whether it may be entered from outside its block.
typedef struct ALabelD {
    const char* name;
    int16_t trail;
    int16_t pc;
    int16_t blk;
    int16_t up;
    int16_t elem;
    int16_t n;
    int16_t kid;
    int16_t esc;
    // its position among the statements of its block
    int16_t ord;
    uint8_t enter;
    // marked `::x:: -> emit`: an event when crossed (atmos-goto G15)
    uint8_t emit;
} ALabelD;

// goto v: `v` is nil (no jump), or the path of a jump. `reach` has the
// labels that may be its first one, and ends with -1. On success, the
// payload holds the jump, to the block of the first label, and the
// status is A_GOTO; `t` is NULL in a function.
AStatus a_goto (struct ATask* t, AVal v, const ALabelD* ls, int nls,
                const int16_t* reach);

// The pending A_GOTO lands in the block `blk`.
int a_goto_is (int blk);

// Lands the pending A_GOTO: the other trails of the path take their
// resumption points; returns that of the trail that lands.
int a_goto_land (struct ATask* t);

// data.path(t): the path of a goto to where the task `t` is, from the last
// label that each of its trails passed (owned); nil if none.
AStatus a_task_path (AVal t, AVal* out);
int     a_task_state (ATask* t);
int     a_task_cut   (ATask* t);     // ended, not by the end of its body
int     a_task_muted (ATask* t);
AStatus a_task_at (AVal t, AVal p, const char* op, int* ok);

// The trail `tr` of `t` passes the label `lab-1`: its last label, and an
// event at the task for who awaits at it (events P4).
AStatus a_label (struct ATask* t, struct ATrail* tr, int lab);

// Identity of the `par :any` whose branch raised the pending A_JOIN.
extern A_TLS void* a_join_key;

// tasks(n, f)
AStatus a_tasks (AVal* dst, AVal max, AVal f);

// vector.sort(ts, f) of a pool (pool order): its tasks are inserted
// again, in their order, by `f` (nil: the function of the pool).
AStatus a_tasks_sort (AVal ts, AVal f);

// Number of live tasks in a pool.
int a_tasks_len (struct ATasks* ts);

// Next live task of a pool from position `pos`, which advances, or
// NULL at the end.
struct ATask* a_tasks_next (struct ATasks* ts, int* pos);

// The same for a loop of the program, whose body may spawn and abort
// tasks of the pool: `pos` is the least `ord` of the next task to visit,
// and not an index, which changes when dead tasks leave.
struct ATask* a_tasks_iter (struct ATasks* ts, int64_t* pos);

// Table with the live tasks of a pool (owned).
AVal a_tasks_tab (AVal ts);

// mute <P> t(b): `b` mutes; the `n` filters (`!P`) are taken over.
AStatus a_mute (AVal t, AVal mute, APatt** fs, int n);

// abort(t)
AStatus a_abort (AVal v);

// emit @to (evt): `to` is nil for the default target.
AStatus a_emit (AVal to, AVal evt);

// The final values of a task: the top `n` values of the stack, or the
// payload with `n<0` (multi M3).
void a_task_ret (struct ATask* t, int n);

// emit @to e, v1, v2: the values on the stack from `base` (multi M1).
AStatus a_emit_n (AVal to, int base);

// Await patterns are built from the leaves up, then handed to
// `a_await`. Values are borrowed; operands are taken over.

// Value: boolean, tag, table, or task.
APatt* a_pt_val (AVal v);

// T(...): spawns the prototype with the arguments in a table.
APatt* a_pt_spawn (AVal proto, AVal args);

// `await P -> f` (atmos-await): `base` with the function that pulls the
// pipes at each event that it matches (`$evstep`)
APatt* a_pt_pipe (APatt* base, AVal f);

// :any ts  /  :all ts
APatt* a_pt_pool (int all, AVal ts);

// await @place pat  /  await :any @ts pat  /  await :all @ts pat (events
// E12): an event emitted at the place (`emit @place e`) that `pat` takes.
APatt* a_pt_at (AVal place, AVal pat);
APatt* a_pt_pool_at (int all, AVal ts, AVal pat);

// !p
APatt* a_pt_not (APatt* a);

// p && q  /  p || q
APatt* a_pt_bin (int and, APatt* a, APatt* b);

// Establishes an await, taking over the pattern. Returns A_OK if it
// is satisfied at once (results in the payload), or A_AWAIT if the
// trail must suspend.
AStatus a_await (struct ATrail* tr, APatt* p);

// The same for a single value (borrowed), with no pattern to build.
AStatus a_await_val (struct ATrail* tr, AVal v);

// Awaits the termination of the `n` trails of the task from `lo` on.
AStatus a_await_trails (struct ATrail* tr, int lo, int n);

// Status a trail continues with after it is resumed at an await.
AStatus a_resumed (struct ATrail* tr, AKind k);

// The running task with an identity (owned), or nil.
AVal a_me (void);
struct ATask* a_pub_task (void);

// pin x = v: the value becomes owned by the block being executed,
// which finalizes it on exit, along with the unpinned values it holds.
// It must be unpinned: not pinned yet. Numbers, strings, and the like
// are not pinned.
//
// `pinned` in the header of a value:
//  - 0: unpinned, with its floor in `depth` (0 if it has none)
//  - 1: pinned by a declaration, in the block `depth`
//  - 2: pinned by the value that holds it, in the block `depth`
//  - 3: a task or pool that was finalized
//  - 4: retired: it left the place that owned it (`a_retire`)
AStatus a_pin (AVal* slot);

// unpin t[k], unpin x: the value leaves the place, which is left with
// `nil`, and goes to `dst` with no owner, along with what it holds
// (atmos-pin#39). Only a value with no other reference: what it holds
// that is referenced elsewhere stays pinned, and keeps it in the
// block. Not a task or a pool.
AStatus a_unpin (AVal* dst, AVal t, AVal k);
AStatus a_unpin_var (AVal* dst, AVal* slot, const char* op);

// val x = v: a variable only refers to a value that has an owner. A
// unpinned value must be declared with `pin`.
AStatus a_chk_unpinned (AVal v);

static inline AStatus a_chk (AVal v) {
#ifdef ATM_PIN_UNCHECKED
    (void) v; return A_OK;
#endif
    if (!A_DYN(v) || v.u.o->pinned) {
        return A_OK;
    }
    return a_chk_unpinned(v);
}

// A name of the block `d` (a `val`, a `var`, a parameter, a loop
// variable, a declaration of a `where`) holds `v`. An unpinned value gets
// its ceiling there, if that block is outer than the one it had, and so
// do the unpinned values it holds: it may only be pinned at its ceiling or
// outside, so that no name sees it finalized. An unpinned value stored in a
// unpinned one that has a ceiling gets it too.
void a_ceil (AVal v, int d, uint32_t lin);

// A parameter of the running task holds `v`, at the depth `d` of its
// body. A value that already has a name comes from who spawned the
// task, which may end before the task does (a task of a pool of an
// outer block): the depth of the body says nothing to that name. The
// ceiling is then the block that ends the task, so that only a holder
// there, or outside, which outlives both names, may adopt the value.
void a_name_arg (AVal v, int d);

static inline void a_name (AVal v, int d) {
#ifdef ATM_PIN_UNCHECKED
    (void) v; (void) d; return;
#endif
#ifdef ATM_THREAD
    // a thread has no pin
    if (a_thr != NULL) {
        return;
    }
#endif
    if (A_DYN(v) && !v.u.o->pinned && d>0) {
        if (v.u.o->ceil==0 || d<v.u.o->ceil) {
            a_ceil(v, d, a_lin);
        }
    }
}

// The names `vs[0..n)` of the block `d` end: an unpinned value that only
// they held loses its ceiling. The slots of a block are its names and its
// temporaries, and most hold no value with a ceiling: the test is made
// here, before any call.
void a_unname_x (AVal* vs, int n, int d);

static inline void a_unname (AVal* vs, int n, int d) {
#ifdef ATM_PIN_UNCHECKED
    (void) vs; (void) n; (void) d; return;
#endif
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return;
    }
#endif
    for (int i=0; i<n; i++) {
        AVal v = vs[i];
        if (A_DYN(v) && v.type!=A_BOX && !v.u.o->pinned &&
            v.u.o->ceil!=0 && (int)v.u.o->ceil>=d)
        {
            a_unname_x(&vs[i], 1, d);
        }
    }
}

// set x = v, with `x` a pin of the block `d`: the new value is pinned
// there, deep, as by a declaration, and the old one is released (see
// `a_retire`). A value that already has an owner is refused.
AStatus a_pin_set (AVal* slot, AVal v, int d);

// The value `old`, owned by a place of the block `d` (a pin, a field of
// a pinned table, a field of a pinned task), left that place: the
// reference passes to the runtime. It is finalized when its last other
// reference goes (at once, if there is none), and at the latest when the
// place `key` ends, where a cycle is broken. Until then it stays
// confined to the block. A retired value has `pinned` 4.
void a_retire (AVal old, int d, const void* key);

// The place `key` ends (a slot of a `pin`, a table, a task; NULL for
// all): what left it and is still alive, in practice a cycle, is
// finalized. And a holder freed before its block ends.
extern int a_nrets;
void a_ret_end (const void* key);
void a_ret_forget (AObj* o);

// x = v, in a `where`: pins the value if it is unpinned.
static inline AStatus a_pin_opt (AVal* slot) {
    if (!A_DYN(*slot) || slot->u.o->pinned) {
        return A_OK;
    }
    return a_pin(slot);
}

// The value becomes owned by the runtime, outside all blocks, along
// with what it holds: a function or a table of a library.
void a_own (AVal v);

// End of the block of a pin, if the value is still pinned there.
// First, tasks and pools are aborted, along with the defers of the
// block, in reverse order.
//
// A task that is running cannot be aborted at once: it is below in
// the C stack, in the call that led to this exit, and only unwinds
// when control returns to it. The block must not go on before that,
// or its remaining defers would run before those of the task. So the
// trail `me`, which executes the block, saves the pending exit `*st`
// with the values on the stack from `base` on, and the function
// returns 1: `me` must suspend, and call `a_pin_end` again when it is
// resumed. A block of a function (`me` is NULL) never waits.
int a_pin_end (ATrail* me, AVal* slot, AStatus* st, int base);

// The trail was resumed after the wait: restores the pending exit.
AStatus a_pin_resumed (ATrail* tr);

// End of the outermost block of a trail: aborts the tasks and pools it
// spawned that nobody pinned. They belong to no block, so they end
// here, after all the finalizers of the trail. It waits like
// `a_pin_end`, and `a_orph_doom` is its `a_pin_doom`.
int  a_orph_end (ATrail* me, AStatus* st, int base);
void a_orph_doom (ATrail* me);

// The block of the pin waits before it gets to abort this value. From
// the moment the block is left, its tasks execute nothing but their
// finalization: a suspended one no longer reacts to events, and one
// that is running unwinds when control returns to it.
void a_pin_doom (AVal* slot);

// Then, data is released, so that no code ever sees it empty:
//  - table: entries released
//  - function: captures released
//  - native: finalizer called
//  - task, pool: fields released
// So is, before it, each value that it holds and that was pinned with
// it.
void a_pin_clr (AVal* slot);

// Releases all entries of a table.
void a_tab_clear (ATab* t);

// Depth of the block of a value: the block where it is pinned, or the
// floor of an unpinned one (the deepest block of what it holds). Zero if
// the value is free to go anywhere.
int a_pdepth (AVal v);

// Raises the pin of a value that already has an owner: "invalid
// assignment : unexpected pinned value : table pinned at f:10".
AStatus a_err_owned (AVal v);

// Raises the escape of `v`: "invalid escape : table pinned at f:10",
// with its type and the line of the pin that confines it.
AStatus a_err_pinned (AVal v);

// The state of data (a table, a function, a native value) that its block
// finalized: it was cleared, and what still refers to it (a name
// outside the block, which got it through a place written with `set
// :out`) may not use it: "invalid access : finalized table pinned at
// f:10".
#define A_FIN 6

// A constant table (atmos-const, #17a; data#7, data#15): what `&[...]`
// makes, born so, never written. What it holds is static or a constant:
// nil, booleans, numbers, tags, constant strings, constant tables and
// frozen functions. The mark is `frozen` A_CONST in the table (its
// padding).
//  - A literal, `&[...]` of literals only, is one object per site, built
//    once (#20): it belongs to the program, as a tag, and a pin only refers
//    to it (#21). It also has `pinned` A_KONST and depth 0 (8: 5 and 7 are
//    transient states of an adoption, task.c).
//  - A constructor with computed entries (`&[f()]`) makes a new table at
//    each evaluation: it is dynamic, and follows the pin as any table (#14,
//    #15a).
#define A_KONST 8


// "constant" or "frozen", for an error on a value that nothing writes
static inline const char* a_frozen_name (AVal v) {
    int f = (v.type == A_TABLE) ? A_TABLE_OF(v)->frozen : A_BYTES_OF(v)->frozen;
    return (f == A_CONST) ? "constant" : "frozen";
}
// "invalid set : constant table" (or frozen)
AStatus a_err_frozen (AVal t);
// "invalid set : constant bytes" (or frozen)
AStatus a_err_frozen_str (AVal s);

// Seals the table `t`, which a constructor `&[...]` just filled, as a
// constant, after a check that each entry is static or a constant (data#15):
// `lit` for a literal (A_KONST, no block), else a table made at run time,
// which keeps its floor and may be pinned.
AStatus a_freeze_new (AVal t, int lit);

// data.freeze(v) (data#7, data#13, data#16): a mutable table or string
// becomes frozen in place, with what it holds, if it is an exclusive tree
// (each table or string in it held by one reference; `extra` more for the
// root, the references of the call); constants inside stay constants.
// Static values, constants and frozen values (a root or a part) are left
// as they are.
AStatus a_freeze (AVal v, int extra);

// data.unfreeze(v): the inverse, on the same exclusive tree; only the root
// of a freeze is accepted (a part of a frozen value is refused), and a
// constant is refused.
AStatus a_unfreeze (AVal v, int extra);

// The exclusive tree of a value (tab.c): one walk for data.freeze,
// data.unfreeze, `move` and `share`.
#define A_TREE_FREEZE   0
#define A_TREE_UNFREEZE 1
#define A_TREE_LEND     2
#define A_TREE_OWN      3
AStatus a_tree_chk (const char* op, AVal v, int rc, int mode,
                    void (*add)(AObj*, void*), void* ctx);

// &e (#65, data#11): `v` is static or a constant, else an error; nothing
// changes.
AStatus a_frozen_chk (AVal v);

// The tables of the libraries, sealed with no check (atmos-const#3a).
void a_freeze_lib (AVal t);

AStatus a_err_fin (AVal v);

static inline int a_is_fin (AVal v) {
#ifdef ATM_PIN_UNCHECKED
    (void) v; return 0;
#endif
    // in a thread, a value of the program is never dead: its block may
    // end while the thread reads it (a frozen value, not emptied), and
    // the thread does not read what the program writes (atmos-threads#11)
    return A_DYN(v) && !A_THR_FOREIGN(v.u.o) && v.u.o->pinned==A_FIN;
}

// The length of a slice now: its positions that the base still has (#3).
// Inline: the readers of `vector` take it per element.
static inline int64_t a_slice_len (AVal v) {
    AVal b = A_SLICE_BASE(v);
    int64_t n = (b.type == A_BYTES) ? (int64_t) A_BYTES_OF(b)->len
                                  : (int64_t) A_TABLE_OF(b)->an;
    n -= A_SLICE_OFF(v);
    if (n < 0) {
        return 0;
    }
    return (n < A_SLICE_CAP(v)) ? n : A_SLICE_CAP(v);
}

// An error if the slice, or its base, is dead (its block ended).
static inline AStatus a_slice_chk (AVal v) {
    // the slice itself pinned and finalized, then its base
    if (a_is_fin(v)) {
        return a_err_fin(v);
    }
    AVal b = A_SLICE_BASE(v);
    return a_is_fin(b) ? a_err_fin(b) : A_OK;
}

// See a_bytes_c_x (atmos-slices#115a).
static inline AStatus a_bytes_c (AVal v, const char** s) {
    if (v.type==A_BYTES && v.u.o->pinned!=A_FIN) {
        *s = A_BYTES_OF(v)->s;
        return A_OK;
    }
    return a_bytes_c_x(v);
}

// See a_text (atmos-slices#120a).
static inline const char* a_text_st (AVal v, AStatus* st) {
    if (v.type==A_BYTES && v.u.o->pinned!=A_FIN) {
        return A_BYTES_OF(v)->s;
    }
    return a_text_x(v, st);
}

// See a_cint (atmos#160).
static inline AInt a_cint_st (AVal v, const char* x, AStatus* st) {
    if (v.type == A_NUMBER_INTEGER) {
        return v.u.i;
    }
    return a_cint_x(v, x, st);
}

// See a_cnum (atmos#160).
static inline AFloat a_cnum_st (AVal v, const char* x, AStatus* st) {
    if (v.type == A_NUMBER_FLOAT) {
        return v.u.n;
    }
    return a_cnum_x(v, x, st);
}

// See a_cptr (atmos#224).
static inline void* a_cptr_st (AVal v, const char* x, AStatus* st) {
    if (v.type == A_NATIVE_POINTER) {
        return A_PTR_OF(v);
    }
    return a_cptr_x(v, x, st);
}

// set :out place = v: a place of an outer block refers to a task or a
// pool of an inner one, with no check of an escape and no adoption. The
// place is never reset: when the block of the task ends, the task is
// dead, and the reference stays valid.
AStatus a_out_chk (AVal v);
AStatus a_out_tab (AVal t, AVal k, AVal v);

static inline int a_same (AVal a, AVal b) {
    return a.type==b.type && (a.type<A_TAG || a.u.o==b.u.o);
}

// A pinned value may only be stored where it cannot outlive its pin
// block: here, into something that lives at depth `d`.
static inline AStatus a_chk_store (AVal v, int d) {
#ifdef ATM_PIN_UNCHECKED
    (void) v; (void) d; return A_OK;
#endif
    if (A_DYN(v) && a_pdepth(v)>d) {
        return a_err_pinned(v);
    }
    return A_OK;
}

// A value is stored in the holder `h`, which only accepts a value of
// its own block or of an outer one: of its pin block, or of its floor
// while it is unpinned. An unpinned holder that only one reference
// (its name) refers to accepts a value of an inner block, and its floor
// rises there, up to its ceiling. An unpinned value stored in a pinned holder is pinned
// with it, in the same block, along with the unpinned values it holds.
AStatus a_hold (AObj* h, AVal v);

// A pool hides its tasks (atmos-pin#40): a place refers to a task of a
// pool only with `set :out`, which does not come here.
AStatus a_err_hidden (AVal v);
static inline AStatus a_chk_hidden (AVal v) {
    if (v.type==A_XTASK && A_TASK_OF(v)->pool!=NULL) {
        return a_err_hidden(v);
    }
    return A_OK;
}

static inline AStatus a_chk_tab (ATab* t, AVal v) {
    if (!A_DYN(v)) {
        return A_OK;
    }
    if (a_chk_hidden(v) != A_OK) {
        return A_ERROR;
    }
#ifdef ATM_THREAD
    // a value of a shared box stays in it, and one enters it as a copy
    // (P1): for every store of a dynamic value in a table, also those of
    // the natives. The objects of a box follow no pin.
    if (A_SHR_IS(&t->hdr) || A_SHR_IS(v.u.o)) {
        return a_shr_chk(&t->hdr, v);
    }
    // a thread has no pin
    if (a_thr != NULL) {
        return A_OK;
    }
#endif
#ifdef ATM_PIN_OFF
    return A_OK;
#endif
    return a_hold(&t->hdr, v);
}

// The place of a key that exists in a table, found with no search: an
// integer inside the array part, or a string or tag that is the first of its
// chain in the hash part, as the same object (a tag is interned; a string
// key is matched by identity, atmos#88). NULL otherwise: the general case
// decides.
static inline AVal* a_tab_place (ATab* t, AVal k) {
    if (k.type == A_NUMBER_INTEGER) {
        if ((AUInt)k.u.i < t->an) {
            return &t->arr[k.u.i];
        }
    } else if ((k.type==A_BYTES || k.type >> 3 == A_TAG >> 3) && t->elive>0) {
        int32_t e = t->idx[A_BYTES_OF(k)->hash & (t->icap - 1)];
        // the key "tag" is never an entry, a removed entry has a nil key,
        // and a dead key a nil value (atmos-iter#45a)
        if (e>=0 && t->ents[e].k.type==k.type &&
            t->ents[e].k.u.o==k.u.o
            && t->ents[e].v.type!=A_NIL) {
            return &t->ents[e].v;
        }
    }
    return NULL;
}

// t[k]: a table and a key that has a place are read here.
static inline AStatus a_index (AVal* dst, AVal t, AVal k) {
    if (t.type==A_TABLE && !a_is_fin(t)) {
        AVal* p = a_tab_place(A_TABLE_OF(t), k);
        if (p != NULL) {
            a_cpy(dst, *p);
            return A_OK;
        }
    }
    return a_index_x(dst, t, k);
}

// t.x: `x` is expected at the entry `i`, where the constructor of `t` puts
// it: a constant table, or the table of a module.
static inline AStatus a_index_at (AVal* dst, AVal t, AVal k, uint32_t i) {
    if (t.type==A_TABLE && !a_is_fin(t)) {
        ATab* x = A_TABLE_OF(t);
        if (i<x->en && x->ents[i].k.u.o==k.u.o &&
            x->ents[i].k.type==k.type && x->ents[i].v.type!=A_NIL)
        {
            a_cpy(dst, x->ents[i].v);
            return A_OK;
        }
    }
    return a_index_x(dst, t, k);
}

// t[k] = v: a number or a boolean that replaces a value that is not a
// table or a task is written here: there is nothing to check, to hold
// or to retire, and the shape of the table does not change.
static inline AStatus a_setindex (AVal t, AVal k, AVal v) {
    // neither finalized nor frozen: one test (atmos-const#22)
    if (t.type==A_TABLE && v.type>=A_BOOLEAN && v.type<A_TAG &&
        !A_TABLE_OF(t)->slow) {
        AVal* p = a_tab_place(A_TABLE_OF(t), k);
        if (p!=NULL && !A_DYN(*p)) {
            a_set(p, v);
            return A_OK;
        }
    }
    return a_setindex_x(t, k, v);
}

#if A_SITES
// t.x, by the entry `*c`, where this place of the program found `x` before:
// in this table, or in another one with the same constructor. The entry is
// checked, so that `*c` may be anything.
typedef uint16_t ASite;

// The general cases: a search, which updates `*c`.
AStatus a_index_find (AVal* dst, AVal t, AVal k, ASite* c);
AStatus a_setindex_find (AVal t, AVal k, AVal v, ASite* c);

static inline AVal* a_site_place (ATab* t, AVal k, uint32_t i) {
    if (i<t->en && t->ents[i].k.u.o==k.u.o && t->ents[i].k.type==k.type &&
        t->ents[i].v.type!=A_NIL)
    {
        return &t->ents[i].v;
    }
    return NULL;
}

static inline AStatus a_index_site (AVal* dst, AVal t, AVal k, ASite* c) {
    if (t.type==A_TABLE && !a_is_fin(t)) {
        AVal* p = a_site_place(A_TABLE_OF(t), k, *c);
        if (p != NULL) {
            a_cpy(dst, *p);
            return A_OK;
        }
    }
    return a_index_find(dst, t, k, c);
}

// as `a_setindex`
static inline AStatus a_setindex_site (AVal t, AVal k, AVal v, ASite* c) {
    if (t.type==A_TABLE && v.type>=A_BOOLEAN && v.type<A_TAG &&
        !A_TABLE_OF(t)->slow) {
        AVal* p = a_site_place(A_TABLE_OF(t), k, *c);
        if (p!=NULL && !A_DYN(*p)) {
            a_set(p, v);
            return A_OK;
        }
    }
    return a_setindex_find(t, k, v, c);
}

#define A_SITES_DCL(n) static ASite atm_S[n];
#else
#define a_index_site(d,t,k,c)    a_index(d, t, k)
#define a_setindex_site(t,k,v,c) a_setindex(t, k, v)
#define A_SITES_DCL(n)
#endif

// Birth: an unpinned value that is being constructed takes its floor from
// the values it is born with (the fields of a constructor, the
// operands of a concatenation). A pinned one is checked by the store.
static inline void a_born (AVal x, AVal v) {
#ifdef ATM_PIN_UNCHECKED
    (void) x; (void) v; return;
#endif
#ifdef ATM_THREAD
    // a thread has no pin: it does not read the depth of a value of the
    // program
    if (a_thr != NULL) {
        return;
    }
#endif
    if (A_DYN(v) && !x.u.o->pinned) {
        int p = a_pdepth(v);
        if (p > (int)x.u.o->depth) {
            x.u.o->depth = p;
            x.u.o->lin   = v.u.o->lin;
        }
    }
}

// A field of a table that C is constructing, as a field of a
// constructor: an unpinned table takes its floor from the key and the
// value, so that it may hold values that are pinned in the program
// (an event with the handle of a control). A plain `a_setindex` into
// an unpinned table accepts them only while nothing else refers to the
// table (`a_hold`).
static inline AStatus a_tab_field (AVal t, AVal k, AVal v) {
    a_born(t, k);
    a_born(t, v);
    return a_setindex(t, k, v);
}

// A native holds another value, as a child resource holds its parent:
// the value must last at least as long as the native. A binding
// declares it right after it creates the native, which is then born
// with its floor in the block of the value. The native keeps a
// reference to the value, which is pinned with it if it is unpinned, and
// leaves a block with it. A native that is held is only finalized
// after those that hold it. Fails for a native that is already pinned
// outside the block of the value.
AStatus a_nat_holds (AVal nat, AVal v);

// A block with pins is being left, with status `st`. What it gives to
// the outer block is transferred: values pinned in the block are
// unpinned and flow out as unpinned values, along with what they hold.
// The values are `vs[0..n)` if the block ends normally, or else the
// payload of the exit. Fails for a task that is confined to the block.
AStatus a_blk_xfer (AStatus st, AVal* vs, int n);

// Then, the tasks confined to the block that were left unpinned are
// aborted, since nothing else would end them before the block does:
// they hold values pinned in it. It comes before the finalizers of
// the block, and waits like `a_pin_end`.
int a_conf_end (ATrail* me, AStatus* st, int base);

// An unpinned task or pool that is dropped is aborted: one that nobody
// pinned and that no value refers to any longer. The generated code
// calls it at the end of a statement and of a block, with the pending
// exit of the block, if any. Returns the status to go on with.
extern A_TLS int a_ndrop;
AStatus a_drop_flush (AStatus st);

// Sets the table of the fields of a task (`t.x`), made on the first write.
AStatus a_fields_set (ATask* t, AVal v);
void a_pt_arena (ATrail* tr, int n);
struct APatt* a_pt_reuse (ATrail* tr, const void* site, int n);
AStatus a_pub_set (AVal v);

// Starts the main chunk as a task, with the program arguments: runs
// it until it suspends or terminates.
AStatus a_main (const AProto* p);

// Microseconds to the nearest timer (a lower bound), or -1 if none.
double a_clock_next (void);

// A whole number of units of time from a number: an integer, or a float
// with no fraction. Otherwise an error of `what` ("await", "emit").
AStatus a_clk_whole (AVal v, const char* what, int64_t* out);

///////////////////////////////////////////////////////////////////////////////
// OPERATIONS
///////////////////////////////////////////////////////////////////////////////

typedef enum {
    A_ADD, A_SUB, A_MUL, A_DIV, A_IDIV, A_MOD
} AArith;

// Slow path of arithmetic: computes or raises.
AStatus a_arith (AArith op, AVal* dst, AVal a, AVal b);

// Integers wrap on overflow; a mix of integer and float is float.
#define A_ARITH_FAST(name, OP, op)                                  \
    static inline AStatus name (AVal* dst, AVal a, AVal b) {        \
        if (a.type==A_NUMBER_INTEGER && b.type==A_NUMBER_INTEGER) {                       \
            AUInt x = (AUInt) a.u.i;                                \
            AUInt y = (AUInt) b.u.i;                                \
            a_set(dst, a_int((AInt)(x op y)));                      \
            return A_OK;                                            \
        }                                                           \
        if (a.type==A_NUMBER_FLOAT && b.type==A_NUMBER_FLOAT) {                       \
            a_set(dst, a_num(a.u.n op b.u.n));                      \
            return A_OK;                                            \
        }                                                           \
        return a_arith(OP, dst, a, b);                              \
    }

A_ARITH_FAST(a_add, A_ADD, +)
A_ARITH_FAST(a_sub, A_SUB, -)
A_ARITH_FAST(a_mul, A_MUL, *)

// a / b: always float
static inline AStatus a_div (AVal* dst, AVal a, AVal b) {
    if (a.type==A_NUMBER_FLOAT && b.type==A_NUMBER_FLOAT) {
        a_set(dst, a_num(a.u.n / b.u.n));
        return A_OK;
    }
    return a_arith(A_DIV, dst, a, b);
}

static inline AStatus a_idiv (AVal* dst, AVal a, AVal b) {
    return a_arith(A_IDIV, dst, a, b);
}

static inline AStatus a_mod (AVal* dst, AVal a, AVal b) {
    return a_arith(A_MOD, dst, a, b);
}

// Compares two numbers exactly: -1, 0, 1, or 2 if unordered (NaN).
int a_num_cmp (AVal a, AVal b);

// raw.equal(a, b): by value for nil, booleans, and numbers; by identity
// for objects, strings included (atmos-strings #12b). `1 == 1.0` holds.
static inline int a_eq (AVal a, AVal b) {
    if (a.type != b.type) {
        return a_isnum(a) && a_isnum(b) && a_num_cmp(a,b)==0;
    }
    switch (a.type) {
        case A_NIL:  return 1;
        case A_BOOLEAN: return a.u.b == b.u.b;
        case A_NUMBER_INTEGER:  return a.u.i == b.u.i;
        case A_NUMBER_FLOAT:  return a.u.n == b.u.n;
        default:     return a.u.o == b.u.o;
    }
}

// a == b, a != b (`neg`): `a_eq`, by identity for every dynamic value,
// strings included (atmos#105c, back to atmos-strings #8a).
static inline AStatus a_eqop (AVal* dst, AVal a, AVal b, int neg) {
    a_set(dst, a_bool(a_eq(a,b) != neg));
    return A_OK;
}

// Slow path of comparisons: strings, or raises.
AStatus a_less (int eq, AVal* dst, AVal a, AVal b);

// a < b
static inline AStatus a_lt (AVal* dst, AVal a, AVal b) {
    if (a.type==A_NUMBER_INTEGER && b.type==A_NUMBER_INTEGER) {
        a_set(dst, a_bool(a.u.i < b.u.i));
        return A_OK;
    }
    if (a.type==A_NUMBER_FLOAT && b.type==A_NUMBER_FLOAT) {
        // as C: false if either is NaN
        a_set(dst, a_bool(a.u.n < b.u.n));
        return A_OK;
    }
    return a_less(0, dst, a, b);
}

// a <= b
static inline AStatus a_le (AVal* dst, AVal a, AVal b) {
    if (a.type==A_NUMBER_INTEGER && b.type==A_NUMBER_INTEGER) {
        a_set(dst, a_bool(a.u.i <= b.u.i));
        return A_OK;
    }
    if (a.type==A_NUMBER_FLOAT && b.type==A_NUMBER_FLOAT) {
        // as C: false if either is NaN
        a_set(dst, a_bool(a.u.n <= b.u.n));
        return A_OK;
    }
    return a_less(1, dst, a, b);
}

// a ++ b: two strings concatenate into a new mutable one (a string with
// any other value is an error, atmos-strings #16b); tables merge, with the
// vector part of `b` appended and its other keys favored.
AStatus a_cat (AVal* dst, AVal a, AVal b);
// set a ++= b, with `a` a mutable table or mutable bytes: in place.
AStatus a_cat_set (AVal a, AVal b);
// a <++ b: `b` into `a`, a mutable table or mutable bytes, in place; gives
// `a`. a ++> b: `a` into `b`, in place, before what it has; gives `b`. A
// table goes into a table as in `a ++ b`; any other iterable, as its
// members (atmos#131a, atmos-concat 1B).
AStatus a_cat_in (AVal* dst, AVal a, AVal b);
AStatus a_cat_pre (AVal* dst, AVal a, AVal b);
// The members of `xs` in walk order, keys ignored, each one owned, in a
// new array (std.c); freed by atm_members_free.
AStatus atm_members (const char* op, AVal xs, AVal** vs, size_t* n);
void    atm_members_free (AVal* vs, size_t n);

// The module `is` (atmos-libs#14a, atmos-sub): `is.deep` and `<=` of
// tags, and the rest defined with them.
int a_deep     (AVal a, AVal b);  // is.deep: deep equality
int a_is_type  (AVal v, AVal t);  // is.type: `type(v) <= t`
int a_is_tag   (AVal v, AVal t);  // is.tag: `tag(v) <= t`
int a_is_under (AVal a, AVal b);  // is.under: structural subtype

// v ?? x: is.type(v, x) || is.tag(v, x) || is.under(v, x)
int a_is (AVal v, AVal x);
AStatus a_isop (AVal* dst, AVal v, AVal x, int neg);
// is.match(v, x): `v ?? x`, also at `::void::` and goto tags
AStatus a_match (int* ok, AVal v, AVal x);
// is.order(a, b): `:lt`, `:eq`, `:gt` or nil (owned)
AVal a_order (AVal a, AVal b);

// is.in(v, t): `v` is a value or a non-numeric key of a table, a task
// of a pool, or a number in a range.
AStatus a_in (AVal* dst, AVal v, AVal t);

// Advances an iteration, with the cursor in `pos` (initially nil):
//  - table: its pairs, array part first
//  - number n: 0..n-1
//  - number a, with `lim` b: a..b
//  - nil: 0, 1, ...
//  - pool: its tasks
//  - function: f(), its results, until the first is nil
// A table or a string give `k, v`; the others give only `k`
// (atmos-iter#79a). Sets `k` to nil at the end.
AStatus a_next_slow (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v);

// A step of a loop with three names or more (atmos-iter#53d): as
// `a_next`, and the values after the second that the step gives (a
// function) stay on the stack, `*nx` of
// them. `a_next_bind` moves them into the `n` slots `xs` (nil for those
// missing) and drops the rest. A loop with one or two names keeps
// `a_next`, which drops them.
AStatus a_next_x_slow (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v, int* nx);
void    a_next_bind (int nx, int n, AVal** xs);

// The counted loops over integers, `loop i in n` and `loop i in (a,b)`,
// with no call. A range with a step, `(a,b,s)`, takes the slow path.
static inline AStatus a_next (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v) {
    if (it.type==A_NUMBER_INTEGER && step.type==A_NIL && (lim.type==A_NIL || lim.type==A_NUMBER_INTEGER)) {
        AInt p = (pos->type == A_NUMBER_INTEGER) ? pos->u.i : 0;
        AInt x;
        int end;
        if (lim.type == A_NIL) {
            // 0..n-1
            x   = p;
            end = (p >= it.u.i);
        } else {
            // a..b-1 (atmos-slices#14b)
            x   = (AInt) ((AUInt)it.u.i + (AUInt)p);
            end = (x >= lim.u.i);
        }
        // one value (atmos-iter#79a); the key only ever held an integer
        // or nil in this walk, nothing to release
        a_put(k, end ? a_nil() : a_int(x));
        *pos = a_int((AInt) ((AUInt)p + 1));
        return A_OK;
    }
    return a_next_slow(it, lim, step, pos, k, v);
}

// A step of a loop with one name (the coder knows it): over integers,
// the value is not written, since nobody reads it.
static inline AStatus a_next1 (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v) {
    if (it.type==A_NUMBER_INTEGER && step.type==A_NIL && (lim.type==A_NIL || lim.type==A_NUMBER_INTEGER)) {
        AInt p = (pos->type == A_NUMBER_INTEGER) ? pos->u.i : 0;
        AInt x;
        int end;
        if (lim.type == A_NIL) {
            x   = p;
            end = (p >= it.u.i);
        } else {
            x   = (AInt) ((AUInt)it.u.i + (AUInt)p);
            end = (x >= lim.u.i);
        }
        a_put(k, end ? a_nil() : a_int(x));
        *pos = a_int((AInt) ((AUInt)p + 1));
        return A_OK;
    }
    return a_next_slow(it, lim, step, pos, k, v);
}

// The element of a step `k, v` of a collection: its value if it has
// one, else its key (a pool, a number).
static inline AVal a_elem (AVal k, AVal v) {
    return (v.type != A_NIL) ? v : k;
}

// The member of a step `k, v` over `it`: of an iterator, its first value
// (atmos-iter#77a); of a collection, its element.
static inline AVal a_member (AVal it, AVal k, AVal v) {
    return (it.type == A_FUNCTION) ? k : a_elem(k, v);
}

// The tag `:todo` (atmos-iter#89): a step `nil, :todo` of an iterator is
// "no value yet"; a loop, `run` and the sinks pull again, and a pipe
// passes it on.
extern AVal atm_tag_todo;

// The tags of the functions of `iter` (atmos-iter#98): `:iter.source`,
// `:iter.pipe`, `:iter.pipe.sink`, and a_iter_tag to give one to a new
// function of a kind.
enum { A_ITER_SOURCE, A_ITER_PIPE, A_ITER_SINK, A_ITER_N };
extern AVal atm_tag_iter[A_ITER_N];
void a_iter_tag (AVal f, int kind);

// Whether the results at `base` are `nil, :todo`.
static inline int a_is_todo (int base) {
    return a_top>base+1 && a_stk[base].type==A_NIL &&
           a_stk[base+1].type >> 3 == A_TAG >> 3 && a_stk[base+1].u.o==atm_tag_todo.u.o;
}

// Whether a step over `it` may give more than two values: a function.
static inline int a_next_many (AVal it) {
    return it.type == A_FUNCTION;
}

// A step that may give more than two values (see a_next_x_slow); the
// others keep the path of a_next (atmos-lang#95).
static inline AStatus a_next_x (AVal it, AVal lim, AVal step, AVal* pos, AVal* k, AVal* v, int* nx) {
    if (a_next_many(it)) {
        return a_next_x_slow(it, lim, step, pos, k, v, nx);
    }
    *nx = 0;
    return a_next(it, lim, step, pos, k, v);
}

// String representation, as `print` shows it (owned).
AVal a_tostring (AVal v);

// -a
AStatus a_neg (AVal* dst, AVal a);

// Bitwise operations on integers. A float with an integral value is
// accepted. `>>` is arithmetic; a shift of 64 or more gives 0 (or
// -1), and a negative one shifts the other way.
typedef enum {
    A_BAND, A_BOR, A_BXOR, A_SHL, A_SHR
} ABit;

AStatus a_bit (ABit op, AVal* dst, AVal a, AVal b);

// ~a
AStatus a_bnot (AVal* dst, AVal a);

// !a
static inline void a_not (AVal* dst, AVal a) {
    a_set(dst, a_bool(!a_truthy(a)));
}

// Name of the type of a value: "nil", "number", ...
// The name of the type of `v`: `type(v)` and `??` read it.
const char* a_typename_raw (AVal v);
// The type of `v` in an error message: its name, and the tag of a
// function with one (`function :iter.pipe.sink`, atmos-iter#98).
const char* a_typename (AVal v);
const char* a_typename_sub (AVal v);
void a_typename_quit (void);
int a_is_dead (AVal v);

// The test of a_is_dead, inline for `??` (atmos-slices#11g).
static inline int a_is_dead_i (AVal v) {
    // in a thread, a value of the program is never dead (a_is_fin)
    if (!A_DYN(v) || A_THR_FOREIGN(v.u.o)) {
        return 0;
    }
    switch (v.type) {
        case A_XTASK:
            return A_TASK_OF(v)->gone;
        case A_TASKS:
            return ((ANode*)v.u.o)->dead || v.u.o->pinned==3;
        case A_SLICE_BYTES: case A_SLICE_TABLE:
            // finalized itself, or its base (atmos-slices#11g)
            return v.u.o->pinned==A_FIN ||
                   (A_DYN(A_SLICE_BASE(v)) && A_SLICE_BASE(v).u.o->pinned==A_FIN);
        default:
            return v.u.o->pinned == A_FIN;
    }
}

// Writes a number as `print` shows it: an integer as `5`, a float with
// 14 significant digits and always as a float (`5.0`).
int a_num_fmt (char* buf, size_t n, AVal v);

///////////////////////////////////////////////////////////////////////////////
// STDLIB
///////////////////////////////////////////////////////////////////////////////

extern AVal atm_g_print;
extern AVal atm_g_type;
extern AVal atm_g_tag;
extern AVal atm_g_tostring;
extern AVal atm_g_tostringf;
extern AVal atm_g_tonumber;
extern AVal atm_g_to;
extern AVal atm_g_import;   // $import, internal (atmos-libs#30a)
extern AVal atm_g_slice;    // $slice, internal: t@(i, j)
extern AVal atm_g_evsrc;    // $evsrc, internal: await P -> f
extern AVal atm_g_evstep;   // $evstep, internal: await P -> f
extern AVal atm_g_evget;    // $evget, internal: await P -> f
extern AVal atm_g_thread;      // $thread, internal: thread () {...}
extern AVal atm_g_thread_ret;  // $thread_ret, internal
extern AVal atm_g_lock, atm_g_lock_call, atm_g_lock_out, atm_g_unlock;
extern AVal atm_g_lock_cond, atm_g_lock_emit, atm_g_unshare;
extern AVal atm_g_assert;
extern AVal atm_g_is;
extern AVal atm_g_data;
extern AVal atm_g_math;
extern AVal atm_g_bit;
extern AVal atm_g_env;      // $env, internal (atmos-envs#18)
extern AVal atm_g_string;
extern AVal atm_g_vector;
extern AVal atm_g_os;
extern AVal atm_g_io;
extern AVal atm_g_iter;
extern AVal atm_g_open;

// The standard module `i`, in the order of `$import`, built at its first
// call (atmos-libs#30a).
AVal atm_std_mod (int i);

// `v` as a string through the open function `tostring` (owned).
AStatus a_tostring_open (AVal v, AVal* out);
// `v` as a string by the native `raw.to.string`, no clause at any depth.
AStatus a_tostring_raw (AVal v, AVal* out);
extern AVal atm_g_raw;
extern AVal atm_g_super;
extern AVal atm_g_super_task;
extern AVal atm_g_G;

// A function with clauses (`func f (x :T)`): the clause that a call
// chooses by its arguments, borrowed in `out`, or an error if none
// applies. A value that is not such a function is returned as it is.
AStatus a_clause_pick (AVal f, int argc, AVal* argv, AVal* out);

// Whether `f` is a function with clauses.
int a_clause_is (AVal f);

// Deep string representation: tables as `:Tag [v, k=v]`, with sorted
// keys (owned). Fails on keys that are neither numbers nor strings.
AStatus a_deepstring (AVal v, AVal* out);
AStatus a_deepstring_raw (AVal v, AVal* out);

// Deep copy of tables. Fails on a pinned value that is not a table.
AStatus a_xcopy (AVal* dst, AVal v);

///////////////////////////////////////////////////////////////////////////////
// DRIVER
///////////////////////////////////////////////////////////////////////////////

// An environment drives the program from its own loop:
//
//     atm_init(argc, argv);
//     st = atm_main();
//     while (st==A_OK && atm_alive()) {
//         <wait for input or for atm_next() microseconds>
//         st = atm_emit(evt);     // or atm_step(ms)
//     }
//     if (st == A_OK) st = atm_stop();
//     if (st != A_OK) a_error_dump();
//     atm_quit();

void atm_init (int argc, char** argv);
void atm_quit (void);

// Generated: runs the main chunk until it suspends or terminates.
AStatus atm_main (void);

// Generated: releases the constants and the top-level variables.
void atm_free (void);

// External event, with the global target.
AStatus atm_emit (AVal evt);

// The same, with `n` values: the head `vs[0]`, which the patterns match,
// and the rest, which go along to who matches it (multi M1).
AStatus atm_emit_n (const AVal* vs, int n);

// External event to one task or pool (and what it holds), with no
// traversal of the rest of the program. An exit that the task raises
// goes to who holds it, as in a broadcast, and not to the caller.
AStatus atm_emit_to (AVal to, AVal evt);
AStatus atm_emit_to_n (AVal to, const AVal* vs, int n);

// Advances the clock, in milliseconds.
AStatus atm_step (uint32_t ms);

// Microseconds to the nearest timer, or -1 if none.
double atm_next (void);

// The main chunk is still pending.
int atm_alive (void);

// Aborts the main chunk.
AStatus atm_stop (void);

// One step of the built-in clock (clock.c). `alone`: sleeps until the
// nearest timer and delivers the time elapsed, and `*end` tells that no
// timer can awake the program. Not alone (with secondaries): sleeps at
// most 1 ms and delivers the whole units elapsed. It is the driver of a
// program with no environment, and of `--env=clock` with no `sleep`.
AStatus atm_clock_step (int alone, int* end);

// The environments with `sleep` (envs.c, atmos-envs#10): the loop that
// the generic main runs when the primary has `sleep`; the wake of the
// primary, which anyone may call (another thread, an interrupt); and
// the descriptors that a primary that waits on descriptors waits on
// (those of the secondaries, and one of the runtime by which the wake
// reaches it). Returns how many it wrote.
AStatus atm_env_loop (AStatus st);
void    atm_env_wake (void);
int     atm_env_fds  (int* fds, int n);

// One round of the environments with a given time, as the loop runs it
// after a sleep (#22): each `step.pre(dt)`, the time `dt` (units of the
// clock, emitted if > 0), each `step.pos()`. `*end` tells that one gave
// true. For a program built with -t, where no loop runs (a test that
// steps the frames itself), and for the loop of a primary with no
// `sleep` (dt 0); not to be called from inside a step.
AStatus atm_env_round (AInt dt, int* end);

// The program was built with -t (the compiler defines it): the generic
// main runs no loop, and an await still pending at the end of the main
// chunk ends the program silently.
extern int atm_test_mode;

// The built-in clock as an environment (`--env=clock`): a new table,
// primary only, whose `sleep` waits on the descriptors of the
// secondaries; it has no `step` (envs.c).
AVal atm_env_clock (void);

// Environments registered by the compiler (the last value of each
// environment file, atmos-envs#18), in order: the first is the
// primary. The generic `main` (src/runtime/main.c), used when the program
// defines none, drives them:
//
//     atm_init; atm_main
//     while alive: each `step()`, in order (true ends the program)
//     atm_stop
//     atm_quit: the variables of the program are released, then each
//     `quit()`, in reverse, also after an error
//
// With no environment, it lets the time pass by the clock. With one
// environment with no `step`, it returns after `atm_main`, and the host
// emits (a browser).
#define ATM_ENVS_MAX 8
extern AVal atm_envs[ATM_ENVS_MAX];
extern int  atm_nenvs;

// The `quit` of each environment, in reverse order, called by
// `atm_quit` (in `atm_free`) after the variables of the program are
// released, so that a handle that a global holds is closed before its
// library: a `quit` sees the variables of the program as nil.
void atm_env_quit (void);

// Around the `step` of an environment: an error of `atm_emit` or
// `atm_emit_to` from C inside it (a callback of a library, which
// ignores the status) is kept, the emits that follow fail at once, and
// `atm_step_end` gives it as the status of the step.
void    atm_step_begin  (void);
AStatus atm_step_end    (AStatus st);
AStatus atm_step_chk    (AStatus st);
int     atm_step_failed (void);

#endif
