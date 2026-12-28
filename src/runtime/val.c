// Values, memory, value stack, calls, and arithmetic.

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "atmos.h"

A_TLS AVal* a_stk = NULL;
A_TLS int   a_top = 0;

A_TLS AVal* a_pay   = NULL;
A_TLS int   a_pay_n = 0;

static A_TLS int  PAY_CAP = 0;
static A_TLS char ERR[512];

A_TLS int a_lin = 0;
A_TLS int a_depth = 0;

// Trace of the pending error: the line that raised it, and the lines
// of the calls and of the awaits it has crossed (innermost first). An
// await is kept as `-lin-1`.
#define TRACE_MAX 32
static A_TLS int TRACE_THROW = 0;
static A_TLS int TRACE_CALLS[TRACE_MAX];
static A_TLS int TRACE_N = 0;
static A_TLS int TRACE_MORE = 0;

// "invalid escape : table pinned at f:10": the type of the value, and
// the line of the pin that confines it, if known.
static AVal err_pinned (AVal v) {
    char buf[512];
    const char* type = (v.type == A_XTASK) ? "task" :
                       (v.type == A_TASKS) ? "pool" :
                       (v.type == A_BOX)   ? "variable" : a_typename(v);
    uint32_t lin = (A_DYN(v)) ? v.u.o->lin : 0;
    if (!A_DYN(v)) {
        snprintf(buf, sizeof(buf), "invalid escape : pinned value");
    } else if (lin == 0) {
        snprintf(buf, sizeof(buf), "invalid escape : pinned %s", type);
    } else {
        snprintf(buf, sizeof(buf), "invalid escape : %s pinned at %s:%d",
            type, atm_files[A_LIN_FILE(lin)], (int)A_LIN_LINE(lin));
    }
    return a_bytesz(buf);
}

///////////////////////////////////////////////////////////////////////////////
// STATUS
///////////////////////////////////////////////////////////////////////////////

AStatus a_throw (void) {
    TRACE_THROW = a_lin;
    TRACE_N = 0;
    TRACE_MORE = 0;
    // an error unwinds the pin blocks before it is caught
    for (int i=0; i<a_pay_n; i++) {
        if (A_DYN(a_pay[i]) && a_pdepth(a_pay[i])>0) {
            AVal msg = err_pinned(a_pay[i]);
            a_pay_clear();
            a_pay_add(msg);
            break;
        }
    }
    return A_ERROR;
}

AStatus a_err_owned (AVal v) {
    uint32_t lin = v.u.o->lin;
    const char* type = (v.type == A_XTASK) ? "task" :
                       (v.type == A_TASKS) ? "pool" : a_typename(v);
    if (lin == 0) {
        return a_error("invalid assignment : unexpected pinned value");
    }
    return a_error(
        "invalid assignment : unexpected pinned value : %s pinned at %s:%d",
        type, atm_files[A_LIN_FILE(lin)], (int)A_LIN_LINE(lin));
}

AStatus a_err_hidden (AVal v) {
    (void) v;
    return a_error("invalid assignment : task of a pool : expected set :out");
}

AStatus a_err_pinned (AVal v) {
    AVal msg = err_pinned(v);
    AStatus st = a_error("%s", A_BYTES_OF(msg)->s);
    a_dec(msg);
    return st;
}

AStatus a_err_fin (AVal v) {
    const char* type = (v.type == A_XTASK) ? "task" :
                       (v.type == A_TASKS) ? "pool" : a_typename(v);
    uint32_t lin = v.u.o->lin;
    if (lin == 0) {
        return a_error("invalid access : void %s", type);
    }
    return a_error("invalid access : void %s pinned at %s:%d",
        type, atm_files[A_LIN_FILE(lin)], (int)A_LIN_LINE(lin));
}

AStatus a_escape (void) {
    TRACE_THROW = a_lin;
    TRACE_N = 0;
    TRACE_MORE = 0;
    return A_ESCAPE;
}

int a_escape_is (AVal tag) {
    return a_is((a_pay_n > 0) ? a_pay[0] : a_nil(), tag);
}

AStatus a_escape_err (void) {
    // keeps the line of the escape
    a_pay_add(a_nil());
    for (int i=a_pay_n-1; i>0; i--) {
        a_put(&a_pay[i], a_pay[i-1]);
    }
    a_pay[0] = a_bytesz("invalid escape : no matching block");
    return A_ERROR;
}

AStatus a_error (const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(ERR, sizeof(ERR), fmt, ap);
    va_end(ap);
    a_pay_clear();
    a_pay_add(a_bytesz(ERR));
    return a_throw();
}

// The pending error of a thread, kept for the program (thread.c).
void a_err_save (AErr* e) {
    e->isval = (a_pay_n>0 && !A_DYN(a_pay[0]));
    e->val   = e->isval ? a_pay[0] : a_nil();
    snprintf(e->msg, sizeof(e->msg), "%s", a_error_msg());
    e->thr  = TRACE_THROW;
    e->n    = (TRACE_N < A_ERR_TRACE) ? TRACE_N : A_ERR_TRACE;
    e->more = TRACE_MORE || (TRACE_N > A_ERR_TRACE);
    memcpy(e->calls, TRACE_CALLS, e->n * sizeof(int));
}

AStatus a_err_load (const AErr* e) {
    a_pay_clear();
    if (e->isval) {
        a_pay_addc(e->val);
    } else {
        a_pay_add(a_bytesz(e->msg));
    }
    TRACE_THROW = e->thr;
    TRACE_N     = e->n;
    TRACE_MORE  = e->more;
    memcpy(TRACE_CALLS, e->calls, e->n * sizeof(int));
    return A_ERROR;
}

static void fq_free (void);

// The interpreter of a thread: a value stack of its own (thread.c).
int a_state_new (void) {
    a_stk = malloc(A_STK_MAX * sizeof(AVal));
    a_top = 0;
    return a_stk != NULL;
}

void a_state_free (void) {
    a_settop(0);
    free(a_stk);
    a_stk = NULL;
    a_pay_clear();
    free(a_pay);
    a_pay = NULL;
    PAY_CAP = 0;
    fq_free();
}

const char* a_error_msg (void) {
    if (a_pay_n == 0) {
        return "";
    }
    AVal s = a_tostring(a_pay[0]);
    snprintf(ERR, sizeof(ERR), "%s", A_BYTES_OF(s)->s);
    a_dec(s);
    return ERR;
}

// The trace of an error, set aside while other code runs.
typedef struct ATrace {
    int thr, n, more;
    int calls[TRACE_MAX];
} ATrace;
static ATrace STEP_TRACE;

// Errors of `atm_emit` from C during the step of an environment (the
// callbacks of a library, which ignore the status): the first one is
// kept, and is the status of the step when it returns.
static int     STEP_IN  = 0;
static AStatus STEP_ST  = A_OK;
static APay    STEP_PAY;

void atm_step_begin (void) {
    STEP_IN = 1;
    STEP_ST = A_OK;
}

AStatus atm_step_end (AStatus st) {
    STEP_IN = 0;
    if (STEP_ST == A_OK) {
        return st;
    }
    // The first error is the status of the step, also when the step
    // gives one: usually the same error, whose payload was set aside
    // here, and which would otherwise show with no message (sdl-flare,
    // 2026-12-11).
    a_pay_restore(&STEP_PAY);
    TRACE_THROW = STEP_TRACE.thr;
    TRACE_N     = STEP_TRACE.n;
    TRACE_MORE  = STEP_TRACE.more;
    memcpy(TRACE_CALLS, STEP_TRACE.calls, sizeof(TRACE_CALLS));
    st = STEP_ST;
    STEP_ST = A_OK;
    return st;
}

AStatus atm_step_chk (AStatus st) {
    if (STEP_IN && st!=A_OK && STEP_ST==A_OK) {
        STEP_ST = st;
        a_pay_save(&STEP_PAY);
        STEP_TRACE.thr  = TRACE_THROW;
        STEP_TRACE.n    = TRACE_N;
        STEP_TRACE.more = TRACE_MORE;
        memcpy(STEP_TRACE.calls, TRACE_CALLS, sizeof(TRACE_CALLS));
    }
    return st;
}

int atm_step_failed (void) {
    return STEP_IN && STEP_ST!=A_OK;
}

// The pending error crosses the await at line `lin`: the task that
// awaited another one that raised it.
void a_trace_await (int lin) {
    if (TRACE_N < TRACE_MAX) {
        TRACE_CALLS[TRACE_N++] = -lin - 1;
    } else {
        TRACE_MORE = 1;
    }
}

void a_error_dump (void) {
    fflush(stdout);
    fprintf(stderr, "==> ERROR:\n");
    if (TRACE_MORE) {
        fprintf(stderr, " |  ...\n");
    }
    for (int i=TRACE_N-1; i>=0; i--) {
        int awt = (TRACE_CALLS[i] < 0);
        int lin = awt ? -TRACE_CALLS[i]-1 : TRACE_CALLS[i];
        // a call from C, with no line (the `step` of an environment)
        if (A_LIN_LINE(lin) == 0) {
            continue;
        }
        fprintf(stderr, " |  %s:%d (%s)\n",
            atm_files[A_LIN_FILE(lin)], A_LIN_LINE(lin),
            awt ? "await" : "call");
    }
    fprintf(stderr, " v  %s:%d (throw)\n",
        atm_files[A_LIN_FILE(TRACE_THROW)], A_LIN_LINE(TRACE_THROW));
    fprintf(stderr, "==> ");
    // a table shows as its constructor (`:E [msg="..."]`), if it can be
    // written so; the payload is set aside, since a dump that fails
    // raises an error of its own
    APay pay;
    a_pay_save(&pay);
    for (int i=0; i<pay.n; i++) {
        char* txt = (pay.v[i].type == A_TABLE) ? a_dump_text(pay.v[i]) : NULL;
        const char* sep = (i > 0) ? ", " : "";
        if (txt != NULL) {
            // long data is cut
            fprintf(stderr, "%s%.200s%s", sep, txt,
                (strlen(txt) > 200) ? " ..." : "");
            free(txt);
        } else {
            AVal s = a_tostring(pay.v[i]);
            fprintf(stderr, "%s%s", sep, A_BYTES_OF(s)->s);
            a_dec(s);
        }
    }
    a_pay_restore(&pay);
    fprintf(stderr, "\n");
}

///////////////////////////////////////////////////////////////////////////////
// PAYLOAD
///////////////////////////////////////////////////////////////////////////////

void a_pay_clear (void) {
    while (a_pay_n > 0) {
        a_dec(a_pay[--a_pay_n]);
    }
}

void a_pay_add (AVal v) {
    if (a_pay_n == PAY_CAP) {
        PAY_CAP = (PAY_CAP == 0) ? 8 : PAY_CAP*2;
        a_pay = realloc(a_pay, PAY_CAP * sizeof(AVal));
    }
    a_put(&a_pay[a_pay_n++], v);
}

void a_pay_take (AVal* dst, int i) {
    if (i < a_pay_n) {
        a_set(dst, a_pay[i]);
        a_pay[i] = a_nil();
    } else {
        a_clr(dst);
    }
}

void a_pay_pull (int n) {
    a_pay_clear();
    for (int i=a_top-n; i<a_top; i++) {
        a_pay_add(a_stk[i]);
    }
    a_top -= n;
}

int a_pay_push (void) {
    int n = a_pay_n;
    for (int i=0; i<n; i++) {
        a_push(a_pay[i]);
    }
    a_pay_n = 0;
    return n;
}

void a_pay_save (APay* s) {
    s->v   = a_pay;
    s->n   = a_pay_n;
    s->cap = PAY_CAP;
    s->key = a_join_key;
    a_pay   = NULL;
    a_pay_n = 0;
    PAY_CAP = 0;
}

void a_pay_restore (APay* s) {
    a_pay_clear();
    free(a_pay);
    a_pay   = s->v;
    a_pay_n = s->n;
    PAY_CAP = s->cap;
    a_join_key = s->key;
}

void a_pay_drop (APay* s) {
    for (int i=0; i<s->n; i++) {
        a_dec(s->v[i]);
    }
    free(s->v);
}

// The values of a test of `if` and `match` (multi M9): the top n values
// of the stack go to an internal table in *dst, with their count at -1.
void a_vals_pack (AVal* dst, int n) {
    AVal tb = a_tab();
    ATab* t = A_TABLE_OF(tb);
    for (int i=0; i<n; i++) {
        a_tab_set(t, a_int(i), a_stk[a_top-n+i]);
    }
    a_tab_set(t, a_int(-1), a_int(n));
    a_settop(a_top - n);
    a_clr(dst);
    *dst = tb;
}

int a_vals_n (AVal vs) {
    return (int) a_tab_get(A_TABLE_OF(vs), a_int(-1)).u.i;
}

AVal a_vals_at (AVal vs, int i) {
    return a_tab_get(A_TABLE_OF(vs), a_int(i));
}

AStatus a_catch (AVal cnd, int* ok) {
    if (cnd.type == A_BOOLEAN) {
        *ok = cnd.u.b;
        return A_OK;
    }
    if (cnd.type != A_FUNCTION) {
        *ok = a_is((a_pay_n > 0) ? a_pay[0] : a_nil(), cnd);
        return A_OK;
    }

    // the function may use the payload itself
    int base = a_top;
    for (int i=0; i<a_pay_n; i++) {
        a_pushc(a_pay[i]);
    }
    APay saved;
    a_pay_save(&saved);
    AStatus st = a_call(cnd, base);
    if (st != A_OK) {
        a_pay_drop(&saved);
        return st;
    }
    *ok = (a_top > base) && a_truthy(a_stk[base]);
    if (*ok) {
        a_pay_drop(&saved);
        a_pay_pull(a_top - base - 1);
        a_settop(base);
    } else {
        a_settop(base);
        a_pay_restore(&saved);
    }
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// MEMORY
///////////////////////////////////////////////////////////////////////////////

void a_str_free (AStr* s);
void a_tab_free (ATab* t);
void a_node_free (ANode* n);

// Releases nest as deep as the data: past FDEPTH_MAX levels of tables,
// a table waits in a queue, released by the outermost table in a loop,
// so that a deep chain of tables (a list of 300k nodes) does not
// overflow the C stack (review D-L5).
#define FDEPTH_MAX 1000
static A_TLS int    FDEPTH = 0;
static A_TLS AObj** FQ    = NULL;
static A_TLS int    FQN   = 0;
static A_TLS int    FQCAP = 0;

static void fq_free (void) {
    free(FQ);
    FQ = NULL;
    FQCAP = 0;
}

void a_free (AObj* o) {
    if (FDEPTH>=FDEPTH_MAX && o->type==A_TABLE) {
        if (FQN == FQCAP) {
            FQCAP = (FQCAP == 0) ? 64 : FQCAP*2;
            FQ = realloc(FQ, FQCAP * sizeof(AObj*));
        }
        FQ[FQN++] = o;
        return;
    }
    // no place written with `set :out` keeps a freed value
    // what left this holder and is still alive is no longer its
    // (a thread first: `a_nrets` is the program's)
    if (
#ifdef ATM_THREAD
        a_thr==NULL &&
#endif
        a_nrets>0 && o->type>=A_NATIVE_RESOURCE) {
        a_ret_forget(o);
    }
    switch (o->type) {
        case A_BYTES:
        case A_TAG: case A_TAG_GOTO:
            a_str_free((AStr*) o);
            break;
        case A_TABLE:
            FDEPTH++;
            a_tab_free((ATab*) o);
            FDEPTH--;
            free(o);
            if (FDEPTH==0 && FQN>0) {
                while (FQN > 0) {
                    a_free(FQ[--FQN]);
                }
            }
            return;
        case A_XTASK:
        case A_TASKS:
            a_node_free((ANode*) o);
            break;
        case A_SLICE_BYTES: case A_SLICE_TABLE:
            // its one capture that is an object (the others are numbers)
            a_dec(((AFunc*)o)->caps[0]);
            break;
        case A_TASK:
        case A_FUNCTION: {
            AFunc* f = (AFunc*) o;
            for (int i=0; i<f->ncap; i++) {
                a_dec(f->caps[i]);
            }
            break;
        }
        case A_BOX:
            a_dec(((ABox*)o)->v);
            break;
        case A_NATIVE_RESOURCE:
            a_nat_close(a_obj(o));
            if (((ANat*)o)->own != NULL) {
                a_dec(a_obj(&((ANat*)o)->own->hdr));
            }
            break;
        default:
            break;
    }
    free(o);
}

void a_stk_overflow (void) {
    fprintf(stderr, "==> ERROR:\n==> stack overflow\n");
    exit(1);
}

///////////////////////////////////////////////////////////////////////////////
// FUNCTIONS
///////////////////////////////////////////////////////////////////////////////

AVal a_func (AFn fn, int ncap) {
    AFunc* f = malloc(sizeof(AFunc) + ncap*sizeof(AVal));
    f->hdr.rc     = 1;
    f->hdr.type   = A_FUNCTION;
    f->hdr.pinned = 0;
    f->hdr.depth  = 0;
    f->hdr.lin    = 0;
    f->hdr.ceil   = 0;
    f->hdr.clin   = 0;
    f->hdr.tag    = 0;
    f->fn   = fn;
    f->task = NULL;
    f->ncap = ncap;
    f->closed = 0;
    f->step   = 0;
    a_nils(f->caps, ncap);
    A_THR_NEW(&f->hdr);
    return a_obj(&f->hdr);
}

AVal a_slice (AVal base, int64_t off, int64_t cap) {
    // a closure with 3 captures, built at once: `vector.slices` makes one
    // per piece
    AFunc* f = malloc(sizeof(AFunc) + 3*sizeof(AVal));
    f->hdr.rc     = 1;
    f->hdr.type   = A_SLICE;
    f->hdr.pinned = 0;
    f->hdr.ceil   = 0;
    f->hdr.clin   = 0;
    f->hdr.tag    = 0;
    f->fn     = NULL;
    f->task   = NULL;
    f->ncap   = 3;
    f->step   = 0;
    a_inc(base);
    f->caps[0] = base;
    f->caps[1] = a_int(off);
    f->caps[2] = a_int(cap);
    f->closed  = (base.type == A_BYTES);
    // its subtype, by its base (atmos-tag#10a)
    f->hdr.type = f->closed ? A_SLICE_BYTES : A_SLICE_TABLE;
    // its floor is the block of its base, as a closure's (#4): the one
    // capture that is an object, a table or bytes (a_pdepth of either is
    // its depth)
    int d = A_DYN(base) ? (int) base.u.o->depth : 0;
    f->hdr.depth = d;
    f->hdr.lin   = (d > 0) ? base.u.o->lin : 0;
    A_THR_NEW(&f->hdr);
    return a_obj(&f->hdr);
}

// The error of a_bytes_c.
AStatus a_bytes_c_x (AVal v) {
    if (v.type != A_BYTES) {
        if (v.type >> 3 == A_SLICE >> 3) {
            return a_error("invalid text : expected bytes : got %s (a copy is data.copy(s))",
                a_typename_sub(v));
        }
        return a_error("invalid text : expected bytes : got %s",
            a_typename(v));
    }
    return a_err_fin(v);
}

const char* a_text_x (AVal v, AStatus* st) {
    if (v.type==A_BYTES && v.u.o->pinned!=A_FIN) {
        return A_BYTES_OF(v)->s;
    }
    if (*st == A_OK) {
        // the first error stays: a second one would replace its payload
        *st = a_bytes_c_x(v);
    }
    return "";
}

// The errors of a_cint and a_cnum: the first error stays, as in a_text_x.
static void cnum_err (AVal v, const char* x, AStatus* st) {
    if (*st == A_OK) {
        *st = a_error("invalid argument '%s' : expected number : got %s",
            x, a_typename(v));
    }
}

AInt a_cint_x (AVal v, const char* x, AStatus* st) {
    if (v.type == A_NUMBER_INTEGER) {
        return v.u.i;
    }
    if (v.type == A_NUMBER_FLOAT) {
        double d = (double) v.u.n;
        // truncated toward zero, it fits if -A_INT_LIM-1 < d < A_INT_LIM
        // (with 64 bits, -A_INT_LIM-1 rounds to -A_INT_LIM, which fits)
        if ((d >= -A_INT_LIM || d > -A_INT_LIM-1) && d < A_INT_LIM) {
            return (AInt) d;
        }
        if (*st == A_OK) {
            char buf[64];
            a_num_fmt(buf, sizeof(buf), v);
            *st = a_error("invalid argument '%s' : integer out of range : got %s",
                x, buf);
        }
        return 0;
    }
    cnum_err(v, x, st);
    return 0;
}

AFloat a_cnum_x (AVal v, const char* x, AStatus* st) {
    if (v.type == A_NUMBER_FLOAT) {
        return v.u.n;
    }
    if (v.type == A_NUMBER_INTEGER) {
        return (AFloat) v.u.i;
    }
    cnum_err(v, x, st);
    return 0;
}

void* a_cptr_x (AVal v, const char* x, AStatus* st) {
    if (*st == A_OK) {
        *st = a_error("invalid argument '%s' : expected native.pointer : got %s",
            x, a_typename(v));
    }
    return NULL;
}

AVal a_slice_copy (AVal v) {
    AVal b = A_SLICE_BASE(v);
    int64_t off = A_SLICE_OFF(v);
    int64_t n   = a_slice_len(v);
    if (b.type == A_BYTES) {
        return a_bytes(A_BYTES_OF(b)->s + off, (size_t) n);
    }
    AVal t = a_tab();
    ATab* x = A_TABLE_OF(b);
    for (int64_t i=0; i<n; i++) {
        a_tab_set(A_TABLE_OF(t), a_int(i), x->arr[off + i]);
    }
    return t;
}

AVal a_task (const AProto* p, int ncap) {
    AVal v = a_func(NULL, ncap);
    v.type = A_TASK;
    v.u.o->type = A_TASK;
    A_FUNCTION_OF(v)->task = p;
    return v;
}

AVal a_box (void) {
    ABox* b = malloc(sizeof(ABox));
    b->hdr.rc     = 1;
    b->hdr.type   = A_BOX;
    // it belongs to the block that declares its variable
    b->hdr.pinned = 1;
    b->hdr.depth  = a_depth;
    b->hdr.lin    = a_lin;
    b->hdr.ceil   = 0;
    b->hdr.clin   = 0;
    b->hdr.tag    = 0;
    b->v = a_nil();
    A_THR_NEW(&b->hdr);
    return a_obj(&b->hdr);
}

AVal a_nat (void* ptr, void (*fin)(void*), const char* kind) {
    ANat* n = malloc(sizeof(ANat));
    n->hdr.rc     = 1;
    n->hdr.type   = A_NATIVE_RESOURCE;
    n->hdr.pinned = 0;
    n->hdr.depth  = 0;
    n->hdr.lin    = 0;
    n->hdr.ceil   = 0;
    n->hdr.clin   = 0;
    n->hdr.tag    = 0;
    n->ptr  = ptr;
    n->fin  = fin;
    n->kind = kind;
    n->holds   = NULL;
    n->nholds  = 0;
    n->nheld   = 0;
    n->own     = NULL;
    n->pending = 0;
    n->closed  = 0;
    A_THR_NEW(&n->hdr);
    return a_obj(&n->hdr);
}

///////////////////////////////////////////////////////////////////////////////
// TAGS
///////////////////////////////////////////////////////////////////////////////

// The registry: TAGS[i] is the tag of index i (i>0), with a
// reference, in the order of registration. Every tag is registered when
// it is made, so no tag is ever collected, computed ones included
// (atmos-const, the author 2026-12-04: "seria nunca coletar, mesmo para
// tags calculadas"). TEXTS[i] is its text (`:x`, `:"a b"`), made at the
// first conversion and kept, so that a tag converts with no allocation.
// KIDS[i] counts its children so far.
//
// A tag is known by its CODE (atmos-tag#7, #8b): its place in the
// hierarchy as groups of bits, read from the high bits down, 16/8/5/3
// (a root, then three levels). The tag's own header and the header of
// every object it tags hold the code; CODES maps a code to the index
// in the registry, a table of Atmos (the author 2026-12-18). The types
// have the root and the first level zero, so that the code of a type is
// one byte, 5 bits of type and 3 of subtype (atmos-tag#10a).
static AStr**   TAGS  = NULL;       // the name of each tag, by index
static AVal*    TEXTS = NULL;
static uint32_t* KIDS = NULL;
static uint32_t NTAGS = 1;
static uint32_t CTAGS = 0;
static ATab*    CODES = NULL;

// With threads (atmos-threads#8.2): the registry is written under a
// mutex, and CODES (which may grow) is read under it too; TAGS never
// moves (a capacity fixed at its start), and the code of a tag is
// published last (release / acquire).
#ifdef ATM_THREAD
#include <pthread.h>
// recursive: a registration registers its parent (`a_tagn` registers
// what it makes)
static pthread_mutex_t TGMX;
static pthread_once_t  TGONCE = PTHREAD_ONCE_INIT;
static void tg_init (void) {
    pthread_mutexattr_t at;
    pthread_mutexattr_init(&at);
    pthread_mutexattr_settype(&at, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&TGMX, &at);
    pthread_mutexattr_destroy(&at);
}
#define TG_CAP (1u << 16)
#define TG_LOCK()   (pthread_once(&TGONCE, tg_init), pthread_mutex_lock(&TGMX))
#define TG_UNLOCK() pthread_mutex_unlock(&TGMX)
#define TG_GET(o)    __atomic_load_n(&(o)->tag, __ATOMIC_ACQUIRE)
#define TG_SET(o, n) __atomic_store_n(&(o)->tag, (n), __ATOMIC_RELEASE)
#else
#define TG_LOCK()
#define TG_UNLOCK()
#define TG_GET(o)    ((o)->tag)
#define TG_SET(o, n) ((o)->tag = (n))
#endif

// The types and their codes (atmos-tag#10a, #16): the code of a type is
// the byte of its values (AType).
static const struct { const char* name; uint32_t code; } TYPES[] = {
    { "nil",             A_NIL },
    { "boolean",         A_BOOLEAN },
    { "number",          A_NUMBER },
    { "number.integer",  A_NUMBER_INTEGER },
    { "number.float",    A_NUMBER_FLOAT },
    { "bytes",           A_BYTES },
    { "tag",             A_TAG },
    { "tag.goto",        A_TAG_GOTO },
    { "table",           A_TABLE },
    { "function",        A_FUNCTION },
    { "task",            A_TASK },
    { "xtask",           A_XTASK },
    { "tasks",           A_TASKS },
    { "native",          A_NATIVE_TYPE },
    { "native.resource", A_NATIVE_RESOURCE },
    { "native.pointer",  A_NATIVE_POINTER },
    { "slice",           A_SLICE },
    { "slice.bytes",     A_SLICE_BYTES },
    { "slice.table",     A_SLICE_TABLE },
    { "box",             A_BOX }
};
#define NTYPES (sizeof(TYPES) / sizeof(TYPES[0]))

uint32_t a_tag_id (AVal s) {
    return (s.type >> 3 == A_TAG >> 3) ? A_TAG_CODE(s) : 0;
}

// The index in the registry of a code (0 for none).
static uint32_t code_idx (uint32_t c) {
    if (c==0 || CODES==NULL) {
        return 0;
    }
    AVal i = a_tab_get(CODES, a_int(c));
    return (i.type == A_NUMBER_INTEGER) ? (uint32_t) i.u.i : 0;
}

static void tag_full (const char* what, AStr* p, uint32_t n) {
    fflush(stdout);
    fprintf(stderr, "==> ERROR:\n==> invalid tag : too many %s under %s%s : %u\n",
        what, (p == NULL) ? "the root" : ":", (p == NULL) ? "" : p->s,
        (unsigned) n);
    exit(1);
}

// The code of the next child `x` of the tag of code `p` (0 for a root):
// in the group under the lowest one of `p` that is not zero.
static uint32_t tag_child (AStr* x, uint32_t p) {
    uint32_t pi = code_idx(p);
    uint32_t n  = ++KIDS[pi];
    AStr*    pt = TAGS[pi];
    if (p == 0) {
        if (n >= (1u << 16)) {
            tag_full("tags", pt, n);
        }
        return n << 16;
    }
    if (p & 0x7u) {
        fflush(stdout);
        fprintf(stderr, "==> ERROR:\n==> invalid tag : more than 4 levels : %s\n",
            x->s);
        exit(1);
    }
    uint32_t shift = (p & 0xF8u) ? 0 : (p & 0xFF00u) ? 3 : (p < 256) ? 0 : 8;
    uint32_t width = (p & 0xF8u) ? 3 : (p & 0xFF00u) ? 5 : (p < 256) ? 3 : 8;
    if (n >= (1u << width)) {
        tag_full("tags", pt, n);
    }
    return p | (n << shift);
}

static uint32_t tag_reg_ (AStr* x);
static uint32_t BOOT_TYPE = 0;      // the code of a type at its boot
extern uint32_t a_tag_k_clock, a_tag_k_task, a_tag_k_parent, a_tag_k_global;

static void tag_boot (void) {
    static int boot = 0;
    if (boot) {
        return;
    }
    boot = 1;
    TAGS  = malloc(sizeof(AStr*));      // index 0: no tag
    TEXTS = malloc(sizeof(AVal));
    KIDS  = malloc(sizeof(uint32_t));
    TAGS[0]  = NULL;
    TEXTS[0] = a_nil();
    KIDS[0]  = 0;
    CTAGS = 1;
    CODES = A_TABLE_OF(a_tab());
    // the types first, at their codes (the bytes of their values)
    for (size_t k=0; k<NTYPES; k++) {
        BOOT_TYPE = TYPES[k].code;
        a_tagz(TYPES[k].name);
    }
    BOOT_TYPE = 0;
    // the tags that the runtime compares on hot paths, by their codes
    a_tag_k_clock  = A_TAG_CODE(a_tagz("clock"));
    a_tag_k_task   = A_TAG_CODE(a_tagz("task"));
    a_tag_k_parent = A_TAG_CODE(a_tagz("parent"));
    a_tag_k_global = A_TAG_CODE(a_tagz("global"));
}

uint32_t a_tag_k_clock, a_tag_k_task, a_tag_k_parent, a_tag_k_global;

uint32_t a_tag_reg (AStr* x) {
    if (x->hdr.tag != 0) {
        return TG_GET(&x->hdr);
    }
    TG_LOCK();
    tag_boot();
    uint32_t code = tag_reg_(x);
    TG_UNLOCK();
    return code;
}

static uint32_t tag_reg_ (AStr* x) {
    if (x->hdr.tag != 0) {
        return x->hdr.tag;
    }
    // the parent first, which gives the place of its code
    uint32_t ty = BOOT_TYPE;
    uint32_t parent = 0;
    const char* dot = NULL;
    for (uint32_t k=x->len; k>0; k--) {
        if (x->s[k-1] == '.') {
            dot = x->s + k - 1;
            break;
        }
    }
    if (dot != NULL) {
        BOOT_TYPE = 0;
        AVal p = a_tagn(x->s, dot - x->s);  // registers it
        parent = A_TAG_CODE(p);
        BOOT_TYPE = ty;
    }
    if (x->hdr.tag != 0) {
        return x->hdr.tag;
    }
    if (NTAGS == CTAGS) {
#ifdef ATM_THREAD
        if (CTAGS > 1) {
            fflush(stdout);
            fprintf(stderr, "==> ERROR:\n==> too many tags : %u with threads\n",
                (unsigned) TG_CAP);
            exit(1);
        }
        CTAGS = TG_CAP;
#else
        CTAGS = (CTAGS < 64) ? 64 : 2*CTAGS;
#endif
        TAGS  = realloc(TAGS,  CTAGS * sizeof(AStr*));
        TEXTS = realloc(TEXTS, CTAGS * sizeof(AVal));
        KIDS  = realloc(KIDS,  CTAGS * sizeof(uint32_t));
    }
    uint32_t code;
    if (ty != 0) {
        // a type, at its code; a subtype counts among its parent's children
        code = ty;
        if (parent != 0) {
            KIDS[code_idx(parent)]++;
        }
    } else {
        code = tag_child(x, parent);
    }
    TAGS[NTAGS]  = x;                   // its interned name, never freed
    TEXTS[NTAGS] = a_nil();
    KIDS[NTAGS]  = 0;
    a_tab_set(CODES, a_int(code), a_int(NTAGS));
    NTAGS++;
    TG_SET(&x->hdr, code);
    return code;
}

uint32_t a_type_code (AVal v) {
    return v.type;
}

#if defined(__SANITIZE_ADDRESS__) || defined(ATM_CHECK)
void a_invalid (void) {
    fflush(stdout);
    fprintf(stderr, "==> ERROR:\n==> invalid value : memory never written (atmos-tag#16)\n");
    abort();
}
#endif

AStr* a_tag_ostr (uint32_t code) {
    TG_LOCK();
    AStr* x = TAGS[code_idx(code)];
    TG_UNLOCK();
    return x;
}

AVal a_tag_str (uint32_t id) {
    if (id == 0) {
        return a_nil();
    }
    AStr* x = a_tag_ostr(id);
    return a_tagv(id, x->hdr.type == A_TAG_GOTO);
}

int a_tag_isname (const char* s, size_t n) {
    for (size_t i=0; i<n; i++) {
        unsigned char c = (unsigned char) s[i];
        if (!(isalnum(c) || c=='_' || c=='.')) {
            return 0;
        }
    }
    return 1;
}

AVal a_tag_text (AVal t) {
    uint32_t code = a_tag_id(t);
    TG_LOCK();
    uint32_t id = code_idx(code);
    if (TEXTS[id].type == A_NIL) {
        AStr* x = TAGS[id];
        if (x->s[0] == ':') {
            // a goto tag is its text (atmos#231)
            TEXTS[id] = a_str_lit(x->s, x->len);
            TEXTS[id].u.o->clin = 0;
            AVal r = TEXTS[id];
            TG_UNLOCK();
            return r;
        }
        // every name is plain (atmos#174): the colon and the name
        char  small[64];
        char* s = (x->len+1 <= sizeof(small)) ? small : malloc(x->len + 1);
        s[0] = ':';
        memcpy(s+1, x->s, x->len);
        TEXTS[id] = a_str_lit(s, x->len + 1);
        // of the program, also when a thread makes it: no thread counts
        // it (a mark of a thread would make it "its own" for every thread)
        TEXTS[id].u.o->clin = 0;
        if (s != small) {
            free(s);
        }
    }
    AVal r = TEXTS[id];
    TG_UNLOCK();
    return r;
}

AVal a_tagof (AVal v) {
    switch (v.type) {
        case A_TABLE: case A_FUNCTION: case A_TASK: case A_XTASK: case A_TASKS:
            return a_tag_str(v.u.o->tag);
        case A_NATIVE_RESOURCE: {
            // its C kind, registered at the first read
            ANat* n = A_NATIVE_OF(v);
            if (n->hdr.tag==0 && n->kind!=NULL) {
                AVal k = a_tagz(n->kind);
                uint32_t id = a_tag_id(k);
                a_dec(k);
#ifdef ATM_THREAD
                // a native of the program: a thread does not write it
                if (A_THR_FOREIGN(&n->hdr)) {
                    return a_tag_str(id);
                }
#endif
                n->hdr.tag = id;
            }
            return a_tag_str(n->hdr.tag);
        }
        default:
            return a_nil();
    }
}

AStatus a_settag (AVal v, AVal tag) {
    if (tag.type >> 3 != A_TAG >> 3 && tag.type!=A_NIL) {
        return a_error("invalid tag : expected tag or nil : got %s",
            a_typename(tag));
    }
    switch (v.type) {
        case A_TABLE: case A_XTASK: case A_TASKS:
            if (a_is_fin(v)) {
                return a_err_fin(v);
            }
            // a frozen table gets its tag in its constructor, `:X &[...]`
            // (atmos-const#13a)
            if (a_is_frozen(v)) {
                return a_error("invalid tag : %s table", a_frozen_name(v));
            }
            v.u.o->tag = a_tag_id(tag);
            return A_OK;
        case A_FUNCTION: case A_TASK:
            return a_error("invalid tag : a %s keeps the tag of its creation",
                a_typename_raw(v));
        default:
            return a_error("invalid tag : unexpected %s", a_typename(v));
    }
}

void a_nat_close (AVal v) {
    ANat* n = A_NATIVE_OF(v);
    if (n->closed) {
        return;
    }
    // a native that holds it is still open: it closes first
    if (n->nheld > 0) {
        n->pending = 1;
        return;
    }
    n->closed = 1;
    if (n->ptr!=NULL && n->fin!=NULL) {
        n->fin(n->ptr);
    }
    n->ptr = NULL;
    // what it held is released, and closed if it waited for this
    AVal* hs = n->holds;
    int   k  = n->nholds;
    n->holds  = NULL;
    n->nholds = 0;
    for (int i=0; i<k; i++) {
        if (hs[i].type == A_NATIVE_RESOURCE) {
            ANat* p = A_NATIVE_OF(hs[i]);
            p->nheld--;
            if (p->pending && p->nheld==0) {
                a_nat_close(hs[i]);
            }
        }
        a_dec(hs[i]);
    }
    free(hs);
}

// Nested calls in progress: bounded to protect the C stack.
#define A_CALLS_MAX 5000
static A_TLS int CALLS = 0;

void a_call_trace (int lin) {
    if (TRACE_N < TRACE_MAX) {
        TRACE_CALLS[TRACE_N++] = lin;
    } else {
        TRACE_MORE = 1;
    }
}

AStatus a_call (AVal f, int base) {
    if (f.type != A_FUNCTION) {
        a_settop(base);
        return a_error("invalid call : expected function : got %s",
            a_typename(f));
    }
    if (a_is_fin(f)) {
        a_settop(base);
        return a_err_fin(f);
    }
    if (CALLS >= A_CALLS_MAX) {
        a_settop(base);
        return a_error("stack overflow");
    }

    // the function must outlive its own call
    a_inc(f);
    int argc  = a_top - base;
    int lin   = a_lin;
    int depth = a_depth;
    CALLS++;
    AStatus st = ((AFunc*)f.u.o)->fn((AFunc*)f.u.o, argc, &a_stk[base]);
    CALLS--;
    a_lin   = lin;
    a_depth = depth;
    a_dec(f);

    // the call aborted the running task: it unwinds
    st = a_chk_aborted(st);

    if (st != A_OK) {
        if (st == A_ERROR) {
            if (TRACE_N < TRACE_MAX) {
                TRACE_CALLS[TRACE_N++] = lin;
            } else {
                TRACE_MORE = 1;
            }
        }
        a_settop(base);
        return st;
    }

    // slides the results down over the arguments
    int nret = a_top - (base + argc);
    for (int i=0; i<argc; i++) {
        a_dec(a_stk[base+i]);
    }
    for (int i=0; i<nret; i++) {
        a_put(&a_stk[base+i], a_stk[base+argc+i]);
    }
    a_top = base + nret;
    return A_OK;
}

///////////////////////////////////////////////////////////////////////////////
// OPERATIONS
///////////////////////////////////////////////////////////////////////////////

const char* a_typename_raw (AVal v) {
    switch (v.type) {
        case A_NIL:   return "nil";
        case A_BOOLEAN:  return "boolean";
        case A_NUMBER_INTEGER:   return "number";
        case A_NUMBER_FLOAT:   return "number";
        case A_BYTES:   return "bytes";
        case A_TAG: case A_TAG_GOTO:   return "tag";
        case A_TABLE:   return "table";
        case A_FUNCTION:  return "function";
        case A_TASK:  return "task";
        case A_XTASK: return "xtask";
        case A_TASKS: return "tasks";
        case A_NATIVE_RESOURCE:   return "native";
        case A_NATIVE_POINTER:   return "native";
        case A_SLICE_BYTES: case A_SLICE_TABLE: return "slice";
        case A_BOX:   return "box";
    }
    return "?";
}

// The names `function :<tag>` of the tagged functions seen in errors,
// made once each (atmos-iter#98); past the cache, `function`.
#define FUNC_NAMES 64
static struct {
    uint32_t id;
    char*    s;
} FUNC_NAME[FUNC_NAMES];

// Frees the names of the cache, at the end.
void a_typename_quit (void) {
    for (int i=0; i<FUNC_NAMES; i++) {
        free(FUNC_NAME[i].s);
        FUNC_NAME[i].id = 0;
        FUNC_NAME[i].s  = NULL;
    }
}

const char* a_typename (AVal v) {
    if (v.type == A_NATIVE_POINTER) {
        return "native.pointer";
    }
    if (v.type!=A_FUNCTION || v.u.o->tag==0) {
        return a_typename_raw(v);
    }
    uint32_t id = v.u.o->tag;
#ifdef ATM_THREAD
    // the cache is the program's: a thread writes the name in a buffer of
    // its own
    if (a_thr != NULL) {
        static A_TLS char buf[96];
        AVal t = a_tag_str(id);
        snprintf(buf, sizeof(buf), "function :%s", A_TAG_OF(t)->s);
        return buf;
    }
#endif
    for (int i=0; i<FUNC_NAMES; i++) {
        if (FUNC_NAME[i].id == id) {
            return FUNC_NAME[i].s;
        }
        if (FUNC_NAME[i].id == 0) {
            AVal t = a_tag_str(id);
            size_t n = A_TAG_OF(t)->len + 16;
            char* s = malloc(n);
            snprintf(s, n, "function :%s", A_TAG_OF(t)->s);
            FUNC_NAME[i].id = id;
            FUNC_NAME[i].s  = s;
            return s;
        }
    }
    return "function";
}

// A value whose block ended: a task that left its scope, a pool that
// its block ended, data that its block finalized. The reference stays
// valid, and a use of its content is an error.
int a_is_dead (AVal v) {
    // a task that terminated keeps its fields and its final value while it
    // is in scope: only out of it is it dead
    return a_is_dead_i(v);
}

// The name of the type with its subtype: the state of a task
// (`xtask.running`, `xtask.suspended`, `xtask.done` when it terminated
// in scope); a value whose block ended is `dead.<kind>` (`dead.table`,
// `dead.xtask` for a task out of scope, atmos-slices#11g), under `:dead`;
// a number is `number.integer` or `number.float` (atmos-libs#18a).
// The name of the type with its subtype, which is constant (atmos-tag#9):
// a number is `number.integer` or `number.float` (atmos-libs#18a), a
// slice `slice.bytes` or `slice.table` (atmos-slices#10), a goto tag
// `tag.goto`. A void value keeps its type (`v ?? ::void::`, is.void).
const char* a_typename_sub (AVal v) {
    uint32_t c = a_type_code(v);
    for (size_t k=0; k<NTYPES; k++) {
        if (TYPES[k].code == c) {
            return TYPES[k].name;
        }
    }
    return a_typename_raw(v);
}

static const char* ARITH[] = { "+", "-", "*", "/", "//", "%" };

AVal a_numi (double n) {
    if (n==floor(n) && n>=-A_INT_LIM && n<A_INT_LIM) {
        return a_int((AInt) n);
    }
    return a_num(n);
}

int a_toint (AVal v, int64_t* i) {
    if (v.type == A_NUMBER_INTEGER) {
        *i = v.u.i;
        return 1;
    }
    if (v.type == A_NUMBER_FLOAT) {
        AVal x = a_numi(v.u.n);
        if (x.type == A_NUMBER_INTEGER) {
            *i = x.u.i;
            return 1;
        }
    }
    return 0;
}

// An integer against a float, with no loss of precision.
static int cmp_id (AInt i, double d) {
    if (d != d) {
        return 2;
    }
    if (d >= A_INT_LIM) {
        return -1;
    }
    if (d < -A_INT_LIM) {
        return 1;
    }
    AInt t = (AInt) d;
    if (i != t) {
        return (i < t) ? -1 : 1;
    }
    double frac = d - (double)t;
    return (frac > 0) ? -1 : (frac < 0) ? 1 : 0;
}

int a_num_cmp (AVal a, AVal b) {
    if (a.type==A_NUMBER_INTEGER && b.type==A_NUMBER_INTEGER) {
        return (a.u.i < b.u.i) ? -1 : (a.u.i > b.u.i);
    }
    if (a.type==A_NUMBER_FLOAT && b.type==A_NUMBER_FLOAT) {
        if (a.u.n!=a.u.n || b.u.n!=b.u.n) {
            return 2;
        }
        return (a.u.n < b.u.n) ? -1 : (a.u.n > b.u.n);
    }
    if (a.type == A_NUMBER_INTEGER) {
        return cmp_id(a.u.i, b.u.n);
    }
    int c = cmp_id(b.u.i, a.u.n);
    return (c == 2) ? 2 : -c;
}

// Integer arithmetic wraps on overflow.
static AStatus arith_int (AArith op, AVal* dst, AInt x, AInt y) {
    AUInt ux = (AUInt) x;
    AUInt uy = (AUInt) y;
    AInt r = 0;
    switch (op) {
        case A_ADD: r = (AInt)(ux + uy); break;
        case A_SUB: r = (AInt)(ux - uy); break;
        case A_MUL: r = (AInt)(ux * uy); break;
        case A_IDIV:
        case A_MOD:
            if (y == 0) {
                return a_error("invalid operation '%s' : division by zero",
                    ARITH[op]);
            }
            // the only overflow: the minimum integer by -1
            if (y == -1) {
                r = (op == A_IDIV) ? (AInt)(0 - ux) : 0;
            } else {
                r = (op == A_IDIV) ? x / y : x % y;
            }
            break;
        default:
            break;
    }
    a_set(dst, a_int(r));
    return A_OK;
}

AStatus a_arith (AArith op, AVal* dst, AVal a, AVal b) {
    if (!a_isnum(a) || !a_isnum(b)) {
        AVal x = !a_isnum(a) ? a : b;
        return a_error("invalid operation '%s' : expected number : got %s",
            ARITH[op], a_typename(x));
    }
    if (a.type==A_NUMBER_INTEGER && b.type==A_NUMBER_INTEGER && op!=A_DIV) {
        return arith_int(op, dst, a.u.i, b.u.i);
    }
    AFloat x = a_float(a);
    AFloat y = a_float(b);
    AFloat r = 0;
    switch (op) {
        case A_ADD:  r = x + y;                 break;
        case A_SUB:  r = x - y;                 break;
        case A_MUL:  r = x * y;                 break;
        case A_DIV:  r = x / y;                 break;
        // as in C: truncation, and the sign of the dividend
        case A_IDIV: r = A_RF(trunc)(x / y);    break;
        case A_MOD:  r = A_RF(fmod)(x, y);      break;
    }
    a_set(dst, a_num(r));
    return A_OK;
}

AStatus a_neg (AVal* dst, AVal a) {
    if (a.type == A_NUMBER_INTEGER) {
        a_set(dst, a_int((AInt)(0 - (AUInt)a.u.i)));
        return A_OK;
    }
    if (a.type != A_NUMBER_FLOAT) {
        return a_error("invalid operation '-' : expected number : got %s",
            a_typename(a));
    }
    a_set(dst, a_num(-a.u.n));
    return A_OK;
}

static const char* BITS[] = { "bit.and", "bit.or", "bit.xor", "bit.shl", "bit.shr" };

// Argument of a bitwise operation, `bit.and` (atmos#214), as an integer.
static AStatus bit_int (const char* op, AVal v, int64_t* i) {
    if (!a_isnum(v)) {
        return a_error("invalid argument to '%s' : expected number : got %s",
            op, a_typename(v));
    }
    if (!a_toint(v, i)) {
        return a_error("invalid argument to '%s' : expected integer", op);
    }
    return A_OK;
}

static AInt shl (AInt x, AInt n);

// Arithmetic shift to the right.
static AInt shr (AInt x, AInt n) {
    if (n < 0) {
        return (n == A_INT_MIN) ? 0 : shl(x, -n);
    }
    if (n >= A_INT_BITS) {
        return (x < 0) ? -1 : 0;
    }
    return (x < 0) ? ~(~x >> n) : x >> n;
}

static AInt shl (AInt x, AInt n) {
    if (n < 0) {
        return (n == A_INT_MIN) ? ((x < 0) ? -1 : 0) : shr(x, -n);
    }
    if (n >= A_INT_BITS) {
        return 0;
    }
    return (AInt)((AUInt)x << n);
}

AStatus a_bit (ABit op, AVal* dst, AVal a, AVal b) {
    int64_t x64 = 0;
    int64_t y64 = 0;
    if (bit_int(BITS[op],a,&x64)!=A_OK || bit_int(BITS[op],b,&y64)!=A_OK) {
        return A_ERROR;
    }
    AInt x = (AInt) x64;
    AInt y = (AInt) y64;
    AInt r = 0;
    switch (op) {
        case A_BAND: r = x & y;     break;
        case A_BOR:  r = x | y;     break;
        case A_BXOR: r = x ^ y;     break;
        case A_SHL:  r = shl(x, y); break;
        case A_SHR:  r = shr(x, y); break;
    }
    a_set(dst, a_int(r));
    return A_OK;
}

AStatus a_bnot (AVal* dst, AVal a) {
    int64_t x = 0;
    if (bit_int("bit.not", a, &x) != A_OK) {
        return A_ERROR;
    }
    a_set(dst, a_int((AInt)~x));
    return A_OK;
}

AStatus a_less (int eq, AVal* dst, AVal a, AVal b) {
    if (a_isnum(a) && a_isnum(b)) {
        // any comparison with NaN is false
        int c = a_num_cmp(a, b);
        a_set(dst, a_bool(c!=2 && (eq ? c<=0 : c<0)));
        return A_OK;
    }
    if (a.type >> 3 == A_TAG >> 3 && b.type >> 3 == A_TAG >> 3) {
        // by dot prefix: `:a.b <= :a`, `:a.b < :a` strict; unrelated tags
        // are false both ways (atmos-sub S1)
        int u = a_tag_under(a, b);
        a_set(dst, a_bool(eq ? u : (u && !a_eq(a, b))));
        return A_OK;
    }
    if ((a.type==A_BYTES || a.type==A_SLICE_BYTES) &&
        (b.type==A_BYTES || b.type==A_SLICE_BYTES))
    {
        // only numbers and tags: the order of texts is `is.order`
        // (atmos-sub S8)
        return a_error("invalid comparison : %s with %s : "
            "use is.order", a_typename(a), a_typename(b));
    }
    return a_error("invalid comparison : %s with %s",
        a_typename(a), a_typename(b));
}

AVal a_tostring (AVal v) {
    char buf[64];
    switch (v.type) {
        case A_NIL:
            return a_bytesz("nil");
        case A_BOOLEAN:
            return a_bytesz(v.u.b ? "true" : "false");
        case A_NUMBER_INTEGER:
        case A_NUMBER_FLOAT:
            a_num_fmt(buf, sizeof(buf), v);
            return a_bytesz(buf);
        case A_BYTES:
            a_inc(v);
            return v;
        case A_SLICE_BYTES: case A_SLICE_TABLE:
            // a slice of bytes is text, as its bytes (atmos-slices)
            if (A_SLICE_BASE(v).type==A_BYTES && !a_is_fin(A_SLICE_BASE(v))) {
                return a_slice_copy(v);
            }
            snprintf(buf, sizeof(buf), "%s: %p", a_typename(v), (void*)v.u.o);
            return a_bytesz(buf);
        case A_TAG: case A_TAG_GOTO: {
            // a tag shows with its colon (atmos#80), kept with the tag
            AVal r = a_tag_text(v);
            a_inc(r);
            return r;
        }
        default:
            snprintf(buf, sizeof(buf), "%s: %p",
                a_typename(v), (void*)v.u.o);
            return a_bytesz(buf);
    }
}

int a_num_fmt (char* buf, size_t n, AVal v) {
    if (v.type == A_NUMBER_INTEGER) {
        return snprintf(buf, n, "%lld", (long long)v.u.i);
    }
#ifdef ATM_FLOAT_32
    // the fewest digits that give the float back
    int len = 0;
    for (int p=6; p<=9; p++) {
        len = snprintf(buf, n, "%.*g", p, (double)v.u.n);
        if (strtof(buf, NULL) == v.u.n) {
            break;
        }
    }
#else
    int len = snprintf(buf, n, "%.14g", v.u.n);
#endif
    // a float always looks like a float
    if (strspn(buf, "-0123456789") == (size_t)len) {
        len += snprintf(buf+len, n-len, ".0");
    }
    return len;
}

///////////////////////////////////////////////////////////////////////////////
// DRIVER
///////////////////////////////////////////////////////////////////////////////

void atm_std_init (void);
void atm_std_quit (void);
void a_str_quit (void);
void a_task_init (int argc, char** argv);
void a_task_quit (void);

void atm_init (int argc, char** argv) {
    a_stk = malloc(A_STK_MAX * sizeof(AVal));
    if (a_stk == NULL) {
        fprintf(stderr, "atmos : not enough memory for the stack "
            "(%lu bytes) : build with a smaller A_STK_MAX\n",
            (unsigned long) (A_STK_MAX * sizeof(AVal)));
        exit(1);
    }
    a_top = 0;
    atm_std_init();
    a_task_init(argc, argv);
}

void atm_quit (void) {
#ifdef ATM_THREAD
    if (atm_thr_quit()) {
        // a thread stuck in C may still read the values of the program:
        // they are left to the system, and only the environments quit
        atm_env_quit();
        return;
    }
#endif
    a_task_quit();
    // also calls the `quit` of the environments (`atm_env_quit`)
    atm_free();
    atm_std_quit();
    a_settop(0);
    free(a_stk);
    a_stk = NULL;
    a_pay_clear();
    free(a_pay);
    a_pay = NULL;
    PAY_CAP = 0;
    a_str_quit();
}
