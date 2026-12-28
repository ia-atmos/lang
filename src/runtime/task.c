// Tasks: tree, spawn, resume, emit, await, abort.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "atmos.h"

A_TLS ATask*  a_cur = NULL;
A_TLS ATrail* a_trl = NULL;
A_TLS void*   a_join_key = NULL;

// Root of the task tree.
static ATasks ROOT;

// Emit counter: a task only reacts to emits that start after its
// current await was established.
static uint32_t TIME = 1;

// Clock: time to the nearest timer (a lower bound, reported by the
// timers themselves), and what is left of the current tick after the
// piece in progress.
// Time is a whole number of units (microseconds, or milliseconds with
// ATM_CLOCK_MS), in 64 bits whatever the integers of the program: no
// fraction is ever waited for or emitted, so timers count down exactly.
#define CLK_NONE INT64_MAX
static int64_t CLK_MIN  = CLK_NONE;
// An `await :clock` is pending (atmos-envs#20): the next deadline is one
// unit, so that the environment delivers the time as soon as it can. It
// is cleared at each tick and set again by the leaves that start after
// it; it never splits a tick, which goes whole to a `:clock`.
static int     CLK_TICK = 0;
static int64_t CLK_LATE = 0;

AStatus a_clk_whole (AVal v, const char* what, int64_t* out) {
    if (v.type == A_NUMBER_INTEGER) {
        *out = (int64_t) v.u.i;
        return A_OK;
    }
    double d = a_dbl(v);
    if (v.type!=A_NUMBER_FLOAT || d!=floor(d) || d!=d ||
        d>=9223372036854775808.0 || d<-9223372036854775808.0)
    {
        return a_error("invalid %s : expected a whole number of units of time : got %s",
            what, (v.type==A_NUMBER_FLOAT) ? "a fraction" : a_typename(v));
    }
    *out = (int64_t) d;
    return A_OK;
}

// Main chunk, and the program arguments.
static ATask* MAIN = NULL;
static int    ARGC = 0;
static char** ARGV = NULL;

// Exit that a child delivers to a trail resumed with R_EXIT.
static AStatus EXIT = A_OK;

// Resumes in course, from the innermost: each keeps the trail that
// led to it and the depth of the block that trail was in.
typedef struct RFrame {
    ATrail* from;
    int     depth;
    struct RFrame* up;
} RFrame;

static RFrame* RSTK = NULL;

static AStatus node_abort (ANode* n);
static void    pin_deep (AVal v, int d, int how);
static void    clr_deep (AVal v, uint32_t d);
static void    clr_task (ATask* t, uint32_t d);
static int     clr_held (AVal x, uint32_t d);
static int     unpin_rec (AVal v, int d);
static int     UNPIN_ALL;
static void    pool_task_end (ATask* t, uint32_t d);
static int     adopt_ok (AVal v, int d, int root);
static void    pin_kid  (AVal v, int d);
static AStatus adopt_err (const char* what);
static void    adopt_end (void);
static void    evt_own (AVal evt);
static AStatus trail_abort (ATask* t, ATrail* tr);
static AStatus trail_resume (ATask* t, ATrail* tr, AKind k);
static void    wait_set (ATrail* tr, AStatus st);
static void    exit_park (ATask* t, ATrail* tr, AStatus st);
static void    trail_stop (ATask* t, ATrail* tr);
static void    node_stop (ANode* n);
static int     trail_bdepth (ATask* t, int i);
static ATrailX* trail_x (ATrail* tr);
static AStatus emit_top   (ANode* n, AVal evt);
static AStatus emit_node  (ANode* n, uint32_t time, AVal evt);
static AStatus emit_node0  (ANode* n, uint32_t time, AVal evt);
static AStatus emit_node1  (ANode* n, uint32_t time, AVal evt);
static AStatus emit_trail0 (ATask* t, ATrail* tr, uint32_t time, AVal evt);
static AStatus emit_trail1 (ATask* t, ATrail* tr, uint32_t time, AVal evt);

// The running trail was affected by what it just did: it was aborted,
// or a child exited. It is told only once: from then on it unwinds,
// and its defers execute normally.
AStatus a_chk_aborted (AStatus st) {
    ATrail* tr = a_trl;
    if (st!=A_OK || tr==NULL) {
        return st;
    }
    if (tr->aborted == 1) {
        tr->aborted = 2;
        return A_ABORT;
    }
    if (tr->pend && tr->aborted==0) {
        tr->pend = 0;
        a_pay_restore(&tr->x->ppay);
        tr->x->ppay.v   = NULL;
        tr->x->ppay.n   = 0;
        tr->x->ppay.cap = 0;
        return tr->x->pst;
    }
    return st;
}

#define chk_aborted a_chk_aborted

///////////////////////////////////////////////////////////////////////////////
// PATTERNS
///////////////////////////////////////////////////////////////////////////////

// A pattern is a tree. Most awaits have a single leaf, which then
// lives inside the trail, with no allocation: an `ARoot` is a leaf, or
// points to a tree.

typedef enum {
    PK_NONE,
    // value, classified when the await starts
    PK_VAL,
    // never (`await true` is gone, 2026-12-20)
    PK_FALSE,
    // event ?? value
    PK_IS,
    // termination of a task
    PK_TASK,
    // duration / any clock tick
    PK_CLK, PK_TICK,
    // :any ts / :all ts
    PK_ANY, PK_ALL,
    // termination of trails `lo` to `lo+n-1` of the awaiting task
    PK_TRAILS,
    // end of a thread, by its handle (thread.c)
    PK_THR,
    // `@place pat`, `:any @ts pat`, `:all @ts pat` (events E12)
    PK_AT, PK_ANYAT, PK_ALLAT,

    // from here on, not a leaf

    // an `ARoot` that points to a tree
    PK_HEAP,
    // T(...): becomes PK_TASK when the await starts
    PK_SPAWN,
    // !p / p && q / p || q
    PK_NOT, PK_AND, PK_OR,
    // `await p -> pipes` (atmos-await): `p`, and a function that pulls
    // the pipes, first with no event when the await starts, then at each
    // event that `p` matches; it holds when they give a step or end
    PK_PIPE
} PKind;

struct APatt {
    // kind, and value, task, prototype, or function of the pipes
    ARoot  r;
    // arguments of a spawn
    AVal   args;
    APatt* a;
    APatt* b;
    // &&: operands already satisfied, and their first results
    int    da;
    int    db;
    AVal   ra;
    AVal   rb;
    // in the arena of a trail: not freed
    int    inl;
};

// The nodes of the next pattern come from the arena of the trail, which
// it keeps from one await to the next.
static A_TLS APatt* PT_AR = NULL;
static A_TLS int    PT_AN = 0;
static A_TLS int    PT_REUSE = 0;

static void pa_drop (ATrailX* x) {
    if (x->pa_site != NULL) {
        for (int i=0; i<x->npa; i++) {
            a_dec(x->pa[i].r.v);
        }
        x->pa_site = NULL;
    }
}

void a_pt_arena (ATrail* tr, int n) {
    ATrailX* x = trail_x(tr);
    pa_drop(x);
    if (x->npa < n) {
        free(x->pa);
        x->pa  = malloc(n * sizeof(APatt));
        x->npa = n;
    }
    PT_AR = x->pa;
    PT_AN = n;
}

APatt* a_pt_reuse (ATrail* tr, const void* site, int n) {
    ATrailX* x = trail_x(tr);
    if (x->pa_site == site) {
        return &x->pa[n-1];
    }
    a_pt_arena(tr, n);
    for (int i=0; i<n; i++) {
        x->pa[i].r.v = a_nil();
    }
    x->pa_site = site;
    PT_REUSE = 1;
    return NULL;
}

// Memory set to zero is no value (atmos-tag#16): the values of a root of
// an await, made zero, are nil.
static void root_nil (ARoot* r) {
    r->v    = a_nil();
    r->pat  = a_nil();
    r->seen = a_nil();
}

static APatt* patt_new (PKind kind) {
    APatt* p;
    if (PT_AN > 0) {
        p = PT_AR++;
        PT_AN--;
        memset(p, 0, sizeof(APatt));
        p->inl = 1 + PT_REUSE;
    } else {
        p = calloc(1, sizeof(APatt));
    }
    root_nil(&p->r);
    p->args = a_nil();
    p->ra   = a_nil();
    p->rb   = a_nil();
    p->r.kind = kind;
    return p;
}

APatt* a_pt_val (AVal v) {
    APatt* p = patt_new(PK_VAL);
    p->r.v = v;
    a_inc(v);
    return p;
}

APatt* a_pt_spawn (AVal proto, AVal args) {
    APatt* p = patt_new(PK_SPAWN);
    p->r.v  = proto;
    p->args = args;
    a_inc(proto);
    a_inc(args);
    return p;
}

APatt* a_pt_pipe (APatt* base, AVal f) {
    APatt* p = patt_new(PK_PIPE);
    p->a = base;
    p->r.v = f;
    a_inc(f);
    return p;
}

APatt* a_pt_pool (int all, AVal ts) {
    APatt* p = patt_new(all ? PK_ALL : PK_ANY);
    p->r.v = ts;
    a_inc(ts);
    return p;
}

APatt* a_pt_at (AVal place, AVal pat) {
    APatt* p = patt_new(PK_AT);
    p->r.v   = place;
    p->r.pat = pat;
    a_inc(place);
    a_inc(pat);
    return p;
}

APatt* a_pt_pool_at (int all, AVal ts, AVal pat) {
    APatt* p = patt_new(all ? PK_ALLAT : PK_ANYAT);
    p->r.v   = ts;
    p->r.pat = pat;
    a_inc(ts);
    a_inc(pat);
    return p;
}

// The awaits of a place in course: with none, an emit at a place has no
// second traversal (events E12).
static int NAT = 0;

// The place of the emit being traversed (nil for none), and which of its
// traversals: 0, the target, as with no place; 1, the subtree of the
// owner of the place, in which only an await at the place awakes; 2, the
// same for a label that the task at the place passed (events P4). A
// trail that awaited after the first (`EVT_T1`) does not awake.
static AVal     EVT_AT = A_NIL_INIT;
static int      EVT_PH = 0;
// The place of the first traversal of an emit at a task or a pool, which
// the second one skips (atmos-lang, the author 2026-12-18: "3.4")
static ANode*   EVT_SKIP = NULL;
// The tasks of pools in their first step (pool order, A.2): with none, an
// emit at a pool skips nothing.
static int      NFRESH = 0;
static uint32_t EVT_T1 = 0;

// The values after the head of the event (multi M1): they go along to
// who matches the head, as the values of a `throw`.
static AVal*    EVT_RS = NULL;
static int      EVT_RN = 0;
// the values after the head that the next emit takes (`a_emit_n`)
static AVal*    NEXT_RS = NULL;
static int      NEXT_RN = 0;

// The values of the event that a pattern matched: the head, then the
// rest (multi M2).
static void pay_evt (AVal evt) {
    a_pay_clear();
    a_pay_addc(evt);
    for (int i=0; i<EVT_RN; i++) {
        a_pay_addc(EVT_RS[i]);
    }
}

// The label that the task `LAB_T` passes now, in `a_label`: the statement
// that it names did not start, and the trails of its elements are not
// those of this time.
static ATask* LAB_T = NULL;
static int    LAB_L = -1;

// The goto tag of a path (atmos#231 G11): the tag itself, or the head of
// a pair `[::x::, elements]`; NULL if `v` is no path. `*es` gets the
// second item of a pair (nil if none).
static AStr* path_head (AVal v, AVal* es) {
    *es = a_nil();
    if (A_GTAG_IS(v)) {
        return A_TAG_OF(v);
    }
    if (v.type != A_TABLE) {
        return NULL;
    }
    ATab* tb = A_TABLE_OF(v);
    if (tb->elive!=0 || tb->an<1 || tb->an>2 || !A_GTAG_IS(tb->arr[0])) {
        return NULL;
    }
    if (tb->an == 2) {
        *es = tb->arr[1];
    }
    return A_TAG_OF(tb->arr[0]);
}

// The label `l` has the name of the goto tag `s` (`::x::`).
static int goto_is (const ALabelD* l, AStr* s) {
    // a label with no name (atmos-goto G14) is no goto tag
    return l->name[0]!='\0' && strlen(l->name)==s->len-4 &&
           !memcmp(l->name, s->s+2, s->len-4);
}

static int path_done (AStr* s) {
    return s->len==8 && !memcmp(s->s, "::done::", 8);
}

// The path `q` names labels of the task `t` (atmos#231 G3), with the
// number of elements of their levels.
static AStatus at_chk (ATask* t, AVal q, const char* op, int top) {
    AVal qe;
    AStr* h = path_head(q, &qe);
    if (h == NULL) {
        return a_error("invalid %s : expected a goto tag", op);
    }
    const ALabelD* ls = t->desc->labels;
    int x = -1;
    for (int i=0; i<t->desc->nlabels; i++) {
        if (goto_is(&ls[i], h)) {
            x = i;
            if (qe.type!=A_TABLE || (uint32_t)ls[i].n==A_TABLE_OF(qe)->an) {
                break;
            }
        }
    }
    if (x < 0) {
        if (top && qe.type==A_NIL && path_done(h)) {
            return A_OK;
        }
        return a_error("invalid %s : %.*s is no label of the task", op,
            (int)h->len, h->s);
    }
    if (qe.type == A_NIL) {
        return A_OK;
    }
    if (qe.type != A_TABLE) {
        return a_error("invalid %s : expected a table of elements", op);
    }
    ATab* tb = A_TABLE_OF(qe);
    if (ls[x].n == 0) {
        return a_error("invalid %s : unexpected elements for ::%s::", op,
            ls[x].name);
    }
    if (tb->an!=(uint32_t)ls[x].n || tb->elive!=0) {
        return a_error("invalid %s : ::%s:: expects %d element%s", op,
            ls[x].name, ls[x].n, (ls[x].n == 1) ? "" : "s");
    }
    for (uint32_t k=0; k<tb->an; k++) {
        AVal e = tb->arr[k];
        if (e.type==A_BOOLEAN && e.u.b) {
            continue;
        }
        AStatus st = at_chk(t, e, op, 0);
        if (st != A_OK) {
            return st;
        }
    }
    return A_OK;
}

// The path `p` (of `data.at`) holds the path `q` at any depth (atmos#231
// G1, G10): a label of `p` is the head of `q`, and each element of `q`
// that is not `true` holds in that element of the label.
static int path_has (AVal p, AVal q) {
    AVal pe, qe;
    AStr* ph = path_head(p, &pe);
    AStr* qh = path_head(q, &qe);
    if (ph==NULL || qh==NULL) {
        return 0;
    }
    if (ph == qh) {
        int ok = 1;
        if (qe.type == A_TABLE) {
            ATab* qt = A_TABLE_OF(qe);
            ATab* pt = (pe.type == A_TABLE) ? A_TABLE_OF(pe) : NULL;
            for (uint32_t k=0; ok && k<qt->an; k++) {
                AVal e = qt->arr[k];
                if (e.type==A_BOOLEAN && e.u.b) {
                    continue;
                }
                ok = (pt!=NULL && k<pt->an && path_has(pt->arr[k], e));
            }
        }
        if (ok) {
            return 1;
        }
    }
    if (pe.type == A_TABLE) {
        ATab* pt = A_TABLE_OF(pe);
        for (uint32_t k=0; k<pt->an; k++) {
            if (path_has(pt->arr[k], q)) {
                return 1;
            }
        }
    }
    return 0;
}

static AVal path_trail (ATask* t, int i);

// path_trail for `data.at(t, p)`: the labels where the task is, also
// those that may not be entered, which a goto does not restore
static int PATH_NOW = 0;

// The last label of trail `i`, or -1: a label in the body of a loop with
// names gives the label before the loop. A trail that ended keeps its
// last label while the level that started it runs, as the end of a branch
// of a `par :all` (as `data.at` gives it).
static int trail_lab (ATask* t, int i) {
    const ALabelD* ls = t->desc->labels;
    int l = abs(t->trs[i].lab) - 1;
    while (l>=0 && ls[l].esc>=0) {
        l = ls[l].esc;
    }
    if (l<0 || t->trs[i].status!=TR_OFF) {
        return l;
    }
    int x = l;
    while (ls[x].up>=0 && ls[ls[x].up].trail==i) {
        x = ls[x].up;
    }
    int h = ls[x].up;
    if (h<0 || ls[h].kid<0 || i<ls[h].kid || i>=ls[h].kid+ls[h].n) {
        return -1;
    }
    for (int k=0; k<ls[h].n; k++) {
        if (t->trs[ls[h].kid+k].status != TR_OFF) {
            return l;
        }
    }
    return -1;
}

// A label with no name: the compiler gave it to a level with no label
// before it (atmos-goto G14), and no path names it.
static int lab_anon (const ALabelD* l) {
    return l->name[0] == '\0';
}

// The task `t` is at the label `s`: the last label of a running trail, or
// a label of a level that holds it, at any depth, with or without labels
// before the levels between them (atmos-goto G14).
static int lab_now (ATask* t, AStr* s) {
    const ALabelD* ls = t->desc->labels;
    for (int i=0; i<t->desc->ntrails; i++) {
        for (int x=trail_lab(t,i); x>=0; x=ls[x].up) {
            if (goto_is(&ls[x], s)) {
                return 1;
            }
        }
    }
    return 0;
}

// A running trail of `t` is at a label in a level with no label before
// it, at any depth: no path names it (atmos-goto G14).
static int path_cut (ATask* t) {
    if (t->status==T_DONE || t->node.dead || t->trs==NULL) {
        return 0;
    }
    const ALabelD* ls = t->desc->labels;
    for (int i=0; i<t->desc->ntrails; i++) {
        for (int x=trail_lab(t,i); x>=0; x=ls[x].up) {
            if (lab_anon(&ls[x])) {
                return 1;
            }
        }
    }
    return 0;
}

// The task `t` is at the path `q` now (atmos#231 G1, G4): a task that
// ended is at `::done::` only.
static int at_now (ATask* t, AVal q) {
    AVal qe;
    AStr* h = path_head(q, &qe);
    if (h == NULL) {
        return 0;
    }
    if (t->status==T_DONE || t->node.dead) {
        return qe.type==A_NIL && path_done(h);
    }
    if (t->trs==NULL || t->desc->nlabels==0) {
        return 0;
    }
    if (qe.type == A_NIL) {
        return lab_now(t, h);
    }
    PATH_NOW = 1;
    AVal p = path_trail(t, 0);
    PATH_NOW = 0;
    int ok = path_has(p, q);
    a_dec(p);
    return ok;
}

// `t ?? ::x::` and `data.at(t, p)` (atmos#231 G1, G9, G10).
AStatus a_task_at (AVal v, AVal q, const char* op, int* ok) {
    if (v.type != A_XTASK) {
        return a_error("invalid %s : expected task : got %s", op,
            a_typename(v));
    }
    ATask* t = A_TASK_OF(v);
    if (t->gone) {
        // a void task is done (atmos-pin#40: a task of a pool is void at
        // its end, and `until a ?? ::done::` stops on it)
        if (q.type >> 3 == A_TAG >> 3 && A_TAG_OF(q)->len==8 &&
            !memcmp(A_TAG_OF(q)->s, "::done::", 8))
        {
            *ok = 1;
            return A_OK;
        }
        // out of its scope (atmos-tag#9, the author: an error)
        return a_error("invalid %s : unexpected void task", op);
    }
    if (at_chk(t, q, op, 1) != A_OK) {
        return A_ERROR;
    }
    if (!strcmp(op,"at") && path_cut(t)) {
        return a_error("invalid path : incomplete path");
    }
    *ok = at_now(t, q);
    return A_OK;
}

// The pattern of an await at a task is a label: a goto tag (atmos#231).
static int at_lab (AVal p) {
    return A_GTAG_IS(p);
}

// An await at a label of `t` that emits nothing: the label has no mark
// `::x:: -> emit` (atmos-goto G16, the author: an error at run time where
// the compiler cannot tell).
static AStatus at_mute (ATask* t, AVal p) {
    AStr* h = A_TAG_OF(p);
    const ALabelD* ls = t->desc->labels;
    for (int i=0; i<t->desc->nlabels; i++) {
        if (goto_is(&ls[i], h) && !ls[i].emit) {
            return a_error("invalid await : ::%s:: emits nothing",
                ls[i].name);
        }
    }
    return A_OK;
}

// The label `l` is a label of the name `s`, or in the blocks of the
// statement of one.
static int lab_under (const ALabelD* ls, int l, AStr* s) {
    for (; l>=0; l=ls[l].up) {
        if (goto_is(&ls[l], s)) {
            return 1;
        }
    }
    return 0;
}

// The task `x` of a pool passes `:all @ts pat`: the event happened at it,
// or it is at the label (atmos#231 G6).
static int at_all_pass (ARoot* r, ATask* x) {
    if (r->seen.type!=A_NIL &&
        a_tab_get(A_TABLE_OF(r->seen), a_obj(&x->node.hdr)).type!=A_NIL)
    {
        return 1;
    }
    return at_lab(r->pat) && at_now(x, r->pat);
}

// A value that holds nothing as a place, by the rule of a native value
// (events A8): a native, a table (vectors too) and mutable bytes
// (atmos#230).
static int at_val (AVal v) {
    return v.type==A_NATIVE_RESOURCE || v.type==A_TABLE || v.type==A_BYTES;
}

// A constant may be one value for every instance of its code (a literal
// is made once per site): as a place, it would join unrelated awaits
// (atmos#230). A value frozen at run time is a place: only its identity
// counts.
static AStatus at_val_chk (AVal v, const char* op) {
    if ((v.type==A_TABLE || v.type==A_BYTES) &&
        (v.u.o->pinned==A_KONST ||
         (v.type==A_TABLE && A_TABLE_OF(v)->frozen==A_CONST) ||
         (v.type==A_BYTES && A_BYTES_OF(v)->frozen==A_CONST)))
    {
        return a_error("invalid %s : unexpected constant", op);
    }
    return A_OK;
}

// END OF A TASK (tend)
// The end of a task is an emit to the subtree of its owner. Most ends
// are awaited by one trail, or by none: then the emit goes only along the
// path to that trail, or does not happen. An await that may see the end
// of any task is counted (AW_ANY: `await true`, `!p`, a type), and an
// await of a pool marks it (`awaited`); with any of them, and for a task
// with a tag that some await named before (AW_TAGS), which `await :X` may
// see, the end is an emit to all, as before.
static int AW_ANY = 0;
// the roots of the tags that the awaits named so far, by the low bits of
// their codes: a bit that is off says that no one awaits a tag under it
static uint32_t AW_TAGS[8];
#define AW_ROOT(c) (((c) >> 16) & 255)
#define AW_TAG_ON(c)  (AW_TAGS[AW_ROOT(c)>>5] |= 1u << (AW_ROOT(c)&31))
#define AW_TAG_IS(c)  ((c)!=0 && (AW_TAGS[AW_ROOT(c)>>5]>>(AW_ROOT(c)&31) & 1))
// the trail that starts an await, and registers at the tasks it awaits
static ATrail* AW_TR = NULL;
// the path of an emit of an end awaited by one trail (task_end_emit)
static uint32_t ONLY_TIME = 0;
static ATask*   ONLY_W  = NULL;
static ANode**  ONLY_NS = NULL;
static int      ONLY_NN = 0;
static int*     ONLY_TS = NULL;
static int      ONLY_TN = 0;
// or, for `emit @ts` while a task of `ts` is in its first step, the pool
// whose tasks in their first step the traversal at ONLY_TIME skips (pool
// order, A.2)
static ANode*   ONLY_FRESH = NULL;

static void aw_count (ARoot* r) {
    if (!r->aw) {
        r->aw = 1;
        AW_ANY++;
    }
}

// The leaf awaits the end of task `x`.
static void aw_reg (ARoot* r, ATask* x) {
    if (r->aw) {
        return;
    }
    r->aw = 2;
    if (x->aw==0 && AW_TR!=NULL) {
        x->aw   = 1;
        x->aw_t = A_TRAIL_TASK(AW_TR);
        x->aw_i = AW_TR->idx;
    } else {
        x->aw = 2;
    }
}

__attribute__((noinline)) static void aw_free (ARoot* r) {
    if (r->aw == 1) {
        AW_ANY--;
    } else if (A_TASK_OF(r->v)->aw == 1) {
        // the one that awaited alone: now no one
        A_TASK_OF(r->v)->aw = 0;
    }
    r->aw = 0;
}

// Counts an await at a place, once.
static void at_count (ARoot* r) {
    if (!r->at) {
        r->at = 1;
        NAT++;
    }
}

// `await :all @ts pat`: it holds when the event happened at every task
// of the pool that is alive (an empty pool holds).
static void at_all_chk (ARoot* r, int* done) {
    ATasks* ts = A_TASKS_OF(r->v);
    int pos = 0;
    ATask* x;
    while ((x = a_tasks_next(ts, &pos)) != NULL) {
        if (!at_all_pass(r, x)) {
            return;
        }
    }
    a_pay_clear();
    *done = 1;
}

// The second traversal of an emit at a place: `EVT_AT` is the place. A
// label passed gives no value (events E4).
static void at_match (ARoot* r, AVal evt, int* done) {
    int lab = (EVT_PH == 2);
    switch (r->kind) {
        case PK_AT:
            if (EVT_AT.u.o != r->v.u.o) {
                break;
            }
            if (lab) {
                // any label of the task: the test again, since a goto
                // may land in the label without passing it
                if (r->u.trs.lo>=0 && at_now(A_TASK_OF(r->v), r->pat)) {
                    a_pay_clear();
                    *done = 1;
                }
            } else if (r->u.trs.lo<0 && a_is(evt, r->pat)) {
                if (lab) {
                    a_pay_clear();
                } else {
                    pay_evt(evt);
                }
                *done = 1;
            }
            break;
        case PK_ANYAT:
        case PK_ALLAT:
            // at a task of the pool, not at the pool itself
            if (EVT_AT.type!=A_XTASK ||
                A_TASK_OF(EVT_AT)->pool!=A_TASKS_OF(r->v) ||
                A_TASK_OF(EVT_AT)->node.fresh)
            {
                break;
            }
            if (lab) {
                // `:any` is event only: the task reaches the path as it
                // passes this label (events E6)
                ATask* x = A_TASK_OF(EVT_AT);
                AVal es;
                AStr* h = path_head(r->pat, &es);
                if (h==NULL || (r->kind==PK_ANYAT &&
                    (!lab_under(x->desc->labels,LAB_L,h) ||
                     !at_now(x,r->pat))))
                {
                    break;
                }
            } else if (at_lab(r->pat) || !a_is(evt,r->pat)) {
                break;
            }
            if (r->kind == PK_ANYAT) {
                // the task first (events E4), then the event
                a_pay_clear();
                a_pay_addc(EVT_AT);
                if (lab) {
                    a_pay_add(a_nil());
                } else {
                    a_pay_addc(evt);
                    for (int i=0; i<EVT_RN; i++) {
                        a_pay_addc(EVT_RS[i]);
                    }
                }
                *done = 1;
            } else {
                if (!lab) {
                    if (r->seen.type == A_NIL) {
                        r->seen = a_tab();
                    }
                    a_tab_set(A_TABLE_OF(r->seen), EVT_AT, a_bool(1));
                }
                at_all_chk(r, done);
            }
            break;
        default:
            break;
    }
}

static int is_at (int kind) {
    return kind==PK_AT || kind==PK_ANYAT || kind==PK_ALLAT;
}

// A leaf that awaits at a place is no longer pending.
static inline __attribute__((always_inline)) void at_free (ARoot* r) {
    if (r->aw) {
        aw_free(r);
    }
    if (r->at) {
        r->at = 0;
        NAT--;
    }
    a_dec(r->pat);
    a_dec(r->seen);
    r->pat  = a_nil();
    r->seen = a_nil();
}

APatt* a_pt_not (APatt* a) {
    APatt* p = patt_new(PK_NOT);
    p->a = a;
    return p;
}

APatt* a_pt_bin (int and, APatt* a, APatt* b) {
    APatt* p = patt_new(and ? PK_AND : PK_OR);
    p->a = a;
    p->b = b;
    return p;
}

// Aborts the tasks the pattern spawned.
static void patt_stop (APatt* p) {
    if (p == NULL) {
        return;
    }
    if (p->r.kind==PK_TASK && p->r.own) {
        node_abort((ANode*)p->r.v.u.o);
    }
    patt_stop(p->a);
    patt_stop(p->b);
}

static void patt_free (APatt* p) {
    if (p == NULL) {
        return;
    }
    if (p->inl == 2) {
        // a reused shape: only the state of the await goes
        patt_free(p->a);
        patt_free(p->b);
        at_free(&p->r);
        a_dec(p->ra);
        a_dec(p->rb);
        p->ra = a_nil();
        p->rb = a_nil();
        return;
    }
    patt_stop(p);
    patt_free(p->a);
    patt_free(p->b);
    at_free(&p->r);
    a_dec(p->r.v);
    a_dec(p->args);
    a_dec(p->ra);
    a_dec(p->rb);
    if (!p->inl) {
        free(p);
    }
}

// Releases the pattern of an await that is over. The trail is free to
// await again meanwhile, since the abort of a spawned task runs code.
static void root_free (ARoot* root) {
    ARoot r = *root;
    root->kind = PK_NONE;
    root->own  = 0;
    root->at   = 0;
    root->v    = a_nil();
    root->pat  = a_nil();
    root->seen = a_nil();
    if (r.kind == PK_HEAP) {
        patt_free(r.u.p);
    } else if (r.kind != PK_NONE) {
        at_free(&r);
        if (r.kind==PK_TASK && r.own) {
            node_abort((ANode*)r.v.u.o);
        }
        a_dec(r.v);
    }
}

static void pay1 (AVal v) {
    a_pay_clear();
    a_pay_addc(v);
}

// The result of the await of a task: its final value (events E4: the
// task is not repeated). A task that the pattern itself spawned
// (`await T()`) gives its value away, as a call does: nobody else has the
// task, and the value comes out with no other reference, so that it may
// be pinned.
// The final values of a task, as a function gives them (multi M3).
static void pay_rets (ATask* t) {
    if (t->nret <= 1) {
        a_pay_addc(t->ret);
        return;
    }
    ATab* tb = A_TABLE_OF(t->ret);
    for (int i=0; i<t->nret; i++) {
        a_pay_addc(a_tab_get(tb, a_int(i)));
    }
}

// A task of a pool is void at its end (atmos-pin#40): its final values
// are moved to who awaits it, unpinned, as from a block.
static int unpin_rec (AVal v, int d);

static void pay_task (AVal t, int own) {
    a_pay_clear();
    ATask* x = A_TASK_OF(t);
    if (x->pool!=NULL && A_DYN(x->ret) && x->ret.u.o->pinned==2) {
        unpin_rec(x->ret, (int)x->ret.u.o->depth);
    }
    if (own && x->nret<=1) {
        a_pay_add(x->ret);
        x->ret = a_nil();
    } else {
        pay_rets(x);
        if (own) {
            // the table goes: the values come out with no other reference
            a_clr(&x->ret);
            x->nret = 0;
        }
    }
}

// The results of `await :any ts`: the task that terminated, then its
// final values (events E4, multi M3).
static void pay_any (AVal t) {
    a_pay_clear();
    a_pay_addc(t);
    ATask* x = A_TASK_OF(t);
    if (x->pool!=NULL && A_DYN(x->ret) && x->ret.u.o->pinned==2) {
        unpin_rec(x->ret, (int)x->ret.u.o->depth);
    }
    pay_rets(x);
}

// The final values of a task, from the top `n` values of the stack, or
// from the payload with `n<0` (a `return`).
void a_task_ret (ATask* t, int n) {
    int pay = (n < 0);
    AVal* vs = pay ? a_pay : &a_stk[a_top-n];
    if (pay) {
        n = a_pay_n;
    }
    a_clr(&t->ret);
    if (n <= 1) {
        t->ret  = (n == 1) ? vs[0] : a_nil();
        t->nret = n;
        if (n == 1) {
            a_inc(t->ret);
        }
    } else {
        AVal tb = a_tab();
        for (int i=0; i<n; i++) {
            a_tab_set(A_TABLE_OF(tb), a_int(i), vs[i]);
        }
        t->ret  = tb;
        t->nret = n;
    }
    if (pay) {
        a_pay_clear();
    } else {
        a_settop(a_top - n);
    }
}

// Calls a predicate on the n values of the payload. The result is the
// first value returned (owned).
static AStatus pred (AVal f, int n, AVal* res) {
    int base = a_top;
    for (int i=0; i<n; i++) {
        a_pushc(a_pay[i]);
    }
    if (f.type==A_FUNCTION && A_FUNCTION_OF(f)->step) {
        // `await P -> f` (atmos-await): the native pull of the pipes,
        // which gives a boolean, called directly (see AFunc.step)
        AFunc* g = A_FUNCTION_OF(f);
        AStatus st = g->fn(g, n, &a_stk[base]);
        *res = (st==A_OK && a_top>base+n) ? a_stk[a_top-1] : a_nil();
        a_settop(base);
        return st;
    }
    // a plain predicate (`P until c`) runs code that may use the
    // payload, as a `return` in a function that it calls: the values of
    // the event stay aside meanwhile (sdl-flare, 2026-12-20)
    APay sv;
    a_pay_save(&sv);
    AStatus st = a_call(f, base);
    if (st != A_OK) {
        a_pay_drop(&sv);
        return st;
    }
    *res = a_nil();
    a_ret1(res, base);
    a_pay_restore(&sv);
    return A_OK;
}

// The base of a PK_PIPE was satisfied with the values in the payload
// (none for a pull with no event): the pipes pull them, as the values of
// a source of `iter` (multi M5), and the pattern holds if they give a step
// or end (the await takes the step with `$evget`). The payload stays.
static AStatus patt_pred (APatt* p, int* done) {
    AVal res;
    AStatus st = pred(p->r.v, a_pay_n, &res);
    if (st != A_OK) {
        return st;
    }
    *done = a_truthy(res);
    if (!*done) {
        a_pay_clear();
    }
    a_dec(res);
    return A_OK;
}

static AStatus patt_start (APatt* p, int* done);

// The `n` trails of a task from `lo` on have all terminated.
static int trails_off (ATask* t, int lo, int n) {
    for (int i=lo; i<lo+n; i++) {
        if (t->trs[i].status != TR_OFF) {
            return 0;
        }
    }
    return 1;
}

// A timer expires with how late it is, or reports the time it still
// needs.
static void leaf_clk (ARoot* r, int* done) {
    if (r->u.clk <= 0) {
        pay1(a_int((AInt)(CLK_LATE - r->u.clk)));
        *done = 1;
    } else if (r->u.clk < CLK_MIN) {
        CLK_MIN = r->u.clk;
    }
}

// Establishes a leaf once. Sets `done` if it is satisfied before any
// event, with the results in the payload.
static AStatus leaf_start1 (ARoot* r, int* done) {
    *done = 0;
    switch (r->kind) {
        case PK_VAL:
            if (r->v.type!=A_XTASK && a_is_dead(r->v)) {
                // a dead value returns at once, with itself
                // (atmos-slices#11g); a dead task gives its value below
                pay1(r->v);
                *done = 1;
                break;
            }
            switch (r->v.type) {
                case A_BOOLEAN:
                    // `await true` is gone (the author, 2026-12-20)
                    if (r->v.u.b) {
                        return a_error("invalid await : unexpected true");
                    }
                    r->kind = PK_FALSE;
                    break;
                case A_TABLE:
                    r->kind = PK_IS;
                    break;
                case A_BYTES:
                    r->kind = PK_IS;
                    break;
                case A_TAG: case A_TAG_GOTO: {
                    // a tag is its code (atmos-tag#12): no look up of its
                    // name on every await
                    if (A_TAG_CODE(r->v) == a_tag_k_clock) {
                        r->kind = PK_TICK;
                        return leaf_start1(r, done);
                    }
                    r->kind = PK_IS;
                    // a type (its code below 256) may be the type of a
                    // task, and a tag the one of a task
                    if (A_TAG_CODE(r->v) < 256) {
                        aw_count(r);
                    } else {
                        AW_TAG_ON(A_TAG_CODE(r->v));
                    }
                    break;
                }
                case A_NUMBER_INTEGER:
                case A_NUMBER_FLOAT:
                    r->kind = PK_CLK;
                    return leaf_start1(r, done);
                case A_XTASK:
                    r->kind = PK_TASK;
                    return leaf_start1(r, done);
                case A_NIL:
                    return a_error("invalid await : invalid event pattern");
                case A_TASKS:
                    return a_error("invalid await : unexpected tasks pool");
                case A_FUNCTION:
                    return a_error("invalid await : unexpected function");
#ifdef ATM_THREAD
                case A_NATIVE_RESOURCE:
                    if (a_thr_is(r->v) || a_shr_is(r->v)) {
                        r->kind = PK_THR;
                        return leaf_start1(r, done);
                    }
                    return a_error("invalid await : unexpected %s",
                        a_typename(r->v));
#endif
                default:
                    return a_error("invalid await : unexpected %s",
                        a_typename(r->v));
            }
            break;

        case PK_CLK:
            // a timer counts down from its full duration
            {
                AStatus st = a_clk_whole(r->v, "await", &r->u.clk);
                if (st != A_OK) {
                    return st;
                }
            }
            leaf_clk(r, done);
            break;

        case PK_TICK:
            CLK_TICK = 1;
            break;

        case PK_TASK:
            if (A_TASK_OF(r->v)->status == T_DONE) {
                pay_task(r->v, r->own);
                *done = 1;
            } else {
                aw_reg(r, A_TASK_OF(r->v));
            }
            break;

        case PK_ANY:
        case PK_ALL:
            if (r->v.type != A_TASKS) {
                return a_error("invalid await : expected tasks pool");
            }
            // the end of its tasks emits to all (tend)
            A_TASKS_OF(r->v)->awaited = 1;
            // a dead pool returns at once, as a drained one
            // (atmos-slices#11g): no task, no value
            if (a_is_dead(r->v)) {
                a_pay_clear();
                *done = 1;
                break;
            }
            // a pool that is already empty has drained: `:all` gives
            // nothing (events E9)
            if (r->kind==PK_ALL && a_tasks_len(A_TASKS_OF(r->v))==0) {
                a_pay_clear();
                *done = 1;
            }
            break;

        case PK_TRAILS:
            *done = trails_off(a_cur, r->u.trs.lo, r->u.trs.n);
            if (*done) {
                a_pay_clear();
            }
            break;

        case PK_AT:
            if (r->v.type!=A_XTASK && r->v.type!=A_TASKS && !at_val(r->v)) {
                return a_error("invalid await : expected task, pool, "
                    "native.resource, table, or bytes : got %s", a_typename(r->v));
            }
            if (at_val_chk(r->v, "await") != A_OK) {
                return A_ERROR;
            }
            r->u.trs.lo = -1;
            if (at_lab(r->pat)) {
                // a label of the task: it is at it now, or when it
                // crosses it; the end does not count (atmos#231 G6)
                if (r->v.type != A_XTASK) {
                    return a_error("invalid await : expected task : got %s",
                        a_typename(r->v));
                }
                ATask* x = A_TASK_OF(r->v);
                // `await @t ::done::` is `await t` (atmos-goto R5)
                if (A_GTAG_IS(r->pat) && path_done(A_TAG_OF(r->pat))) {
                    a_dec(r->pat);
                    r->pat  = a_nil();
                    r->kind = PK_TASK;
                    return leaf_start1(r, done);
                }
                if (at_chk(x, r->pat, "await", 1) != A_OK) {
                    return A_ERROR;
                }
                if (at_mute(x, r->pat) != A_OK) {
                    return A_ERROR;
                }
                r->u.trs.lo = 0;
                if (at_now(x, r->pat)) {
                    a_pay_clear();
                    *done = 1;
                    break;
                }
            }
            at_count(r);
            break;

        case PK_ANYAT:
        case PK_ALLAT:
            if (r->v.type != A_TASKS) {
                return a_error("invalid await : expected tasks pool");
            }
            if (r->kind == PK_ALLAT) {
                // the end of its tasks emits to all (tend)
                A_TASKS_OF(r->v)->awaited = 1;
            }
            if (at_lab(r->pat)) {
                // the tasks of the pool now (atmos-goto G16)
                ATasks* ts = A_TASKS_OF(r->v);
                int pos = 0;
                ATask* x;
                while ((x = a_tasks_next(ts, &pos)) != NULL) {
                    if (at_mute(x, r->pat) != A_OK) {
                        return A_ERROR;
                    }
                }
            }
            at_count(r);
            // a pool that is empty, or dead, holds at once, and so does
            // one whose tasks are all at the label
            if (r->kind == PK_ALLAT) {
                if (a_is_dead(r->v)) {
                    a_pay_clear();
                    *done = 1;
                } else {
                    at_all_chk(r, done);
                }
            }
            break;

#ifdef ATM_THREAD
        case PK_THR:
            if (a_thr_ended(r->v)) {
                pay1(r->v);
                *done = 1;
            }
            break;
#endif

        default:
            break;
    }
    return A_OK;
}

// Establishes a leaf.
static AStatus leaf_start (ARoot* r, int* done) {
    return leaf_start1(r, done);
}

static void leaf_match1 (ARoot* r, ATask* t, AVal evt, int* done);

// Tests an event against a leaf.
static void leaf_match (ARoot* r, ATask* t, AVal evt, int* done) {
    leaf_match1(r, t, evt, done);
}

// Tests an event against a leaf once. Sets `done` if it is satisfied,
// with the results in the payload.
static void leaf_match1 (ARoot* r, ATask* t, AVal evt, int* done) {
    *done = 0;
    // the second traversal of an emit at a place awakes only who awaits
    // at the place (events E12); the first one, inside the place, awakes
    // them too, so that the second one skips it
    if (EVT_PH) {
        if (is_at(r->kind)) {
            at_match(r, evt, done);
        }
        return;
    }
    if (EVT_AT.type!=A_NIL && is_at(r->kind)) {
        at_match(r, evt, done);
        return;
    }
    switch (r->kind) {
        case PK_IS:
            if (a_is(evt, r->v)) {
                pay_evt(evt);
                *done = 1;
            }
            break;

        case PK_TASK:
            if (a_eq(evt, r->v)) {
                pay_task(r->v, r->own);
                *done = 1;
            }
            break;

        case PK_CLK:
            if (a_isnum(evt)) {
                // a tick is always whole (emit_tick)
                r->u.clk -= (int64_t) a_dbl(evt);
                leaf_clk(r, done);
            }
            break;

        case PK_TICK:
            if (a_isnum(evt)) {
                a_pay_clear();
                a_pay_addc(evt);
                a_pay_add(a_int((AInt)CLK_LATE));
                *done = 1;
            }
            break;

        case PK_ALLAT:
            // a task of the pool terminated: it leaves the pool
            // (one that ended in its first step never was in it)
            if (evt.type==A_XTASK && A_TASK_OF(evt)->pool==A_TASKS_OF(r->v) &&
                !A_TASK_OF(evt)->node.fresh)
            {
                at_all_chk(r, done);
            }
            break;

        case PK_ANY:
        case PK_ALL:
            // a task of the pool terminated (and it was the last one)
            // (one that ended in its first step never was in it)
            if (evt.type==A_XTASK && A_TASK_OF(evt)->pool==A_TASKS_OF(r->v) &&
                !A_TASK_OF(evt)->node.fresh)
            {
                if (r->kind == PK_ANY) {
                    pay_any(evt);
                    *done = 1;
                } else if (a_tasks_len(A_TASKS_OF(r->v)) == 0) {
                    a_pay_clear();
                    *done = 1;
                }
            }
            break;

#ifdef ATM_THREAD
        case PK_THR:
            // the handle itself, emitted by the loop (atm_thr_drain)
            if (evt.type==A_NATIVE_RESOURCE && evt.u.o==r->v.u.o) {
                pay1(evt);
                *done = 1;
            }
            break;
#endif

        case PK_TRAILS:
            // a trail of the task terminated (and it was the last one)
            if (evt.type==A_XTASK && A_TASK_OF(evt)->desc==NULL &&
                trails_off(t,r->u.trs.lo,r->u.trs.n))
            {
                a_pay_clear();
                *done = 1;
            }
            break;

        default:
            break;
    }
}

// Starts an until/while again after its predicate rejected the base.
static AStatus patt_again (APatt* p) {
    int done = 0;
    patt_stop(p->a);
    AStatus st = patt_start(p->a, &done);
    // a base that is satisfied at once waits for the next event
    a_pay_clear();
    return st;
}

// Establishes a pattern once. Sets `done` if it is satisfied before
// any event, with the results in the payload.
static AStatus patt_start1 (APatt* p, int* done) {
    AStatus st = A_OK;
    *done = 0;
    switch (p->r.kind) {
        case PK_SPAWN: {
            // the task runs inside the awaiting task (a function may
            // have clauses that are tasks: `a_spawn` chooses)
            if (p->r.v.type!=A_TASK && !a_clause_is(p->r.v)) {
                return a_error("invalid spawn : expected task prototype");
            }
            int base = a_top;
            a_args_unpack(p->args);
            AVal t = a_nil();
            st = a_spawn(&t, p->r.v, a_nil(), base);
            a_set(&p->r.v, t);
            p->r.kind = PK_TASK;
            // no task, if the spawn failed before it was created (as
            // with a prototype that was finalized, or with no clause
            // for the arguments)
            p->r.own  = (t.type != A_NIL);
            if (st != A_OK) {
                return st;
            }
            return leaf_start1(&p->r, done);
        }

        case PK_PIPE:
            // the pipes may give a step with no event: a pull first; a
            // plain predicate (`P until c`) tests events only
            a_pay_clear();
            if (p->r.v.type==A_FUNCTION && A_FUNCTION_OF(p->r.v)->step) {
                st = patt_pred(p, done);
                if (st!=A_OK || *done) {
                    return st;
                }
            }
            st = patt_start(p->a, done);
            if (st==A_OK && *done) {
                st = patt_pred(p, done);
                if (st==A_OK && !*done) {
                    st = patt_again(p);
                }
            }
            break;

        case PK_NOT:
            // `!p` does not see the end of a task awaited by one trail,
            // or by none (the author, 2026-12-20)
            st = patt_start(p->a, done);
            *done = 0;
            a_pay_clear();
            break;

        case PK_AND:
            st = patt_start(p->a, &p->da);
            if (st==A_OK && p->da) {
                a_pay_take(&p->ra, 0);
            }
            if (st == A_OK) {
                st = patt_start(p->b, &p->db);
            }
            if (st==A_OK && p->db) {
                a_pay_take(&p->rb, 0);
            }
            if (st==A_OK && p->da && p->db) {
                a_pay_clear();
                a_pay_addc(p->ra);
                a_pay_addc(p->rb);
                *done = 1;
            }
            break;

        case PK_OR:
            st = patt_start(p->a, done);
            if (st==A_OK && !*done) {
                st = patt_start(p->b, done);
            }
            break;

        default:
            return leaf_start1(&p->r, done);
    }
    return st;
}

// Starts a pattern, again or for the first time.
static AStatus patt_run (APatt* p, int* done) {
    p->da = 0;
    p->db = 0;
    return patt_start1(p, done);
}

// Establishes a pattern. Sets `done` if it is satisfied before any
// event, with the results in the payload.
static AStatus patt_start (APatt* p, int* done) {
    return patt_run(p, done);
}

static AStatus patt_match1 (APatt* p, AVal evt, int* done);

// Tests an event against a pattern. Sets `done` if it is satisfied,
// with the results in the payload.
static AStatus patt_match (APatt* p, AVal evt, int* done) {
    return patt_match1(p, evt, done);
}

static AStatus patt_match1 (APatt* p, AVal evt, int* done) {
    AStatus st = A_OK;
    *done = 0;
    switch (p->r.kind) {
        case PK_PIPE:
            st = patt_match(p->a, evt, done);
            if (st==A_OK && *done) {
                st = patt_pred(p, done);
                if (st==A_OK && !*done) {
                    st = patt_again(p);
                }
            }
            return st;

        case PK_NOT:
            // the second traversal of an emit at a place is not another
            // event (events E12)
            if (EVT_PH) {
                return A_OK;
            }
            st = patt_match(p->a, evt, done);
            if (st != A_OK) {
                return st;
            }
            if (*done) {
                // the operand matched: it starts again
                *done = 0;
                patt_stop(p->a);
                st = patt_start(p->a, done);
                *done = 0;
                a_pay_clear();
                return st;
            }
            pay_evt(evt);
            *done = 1;
            return A_OK;

        case PK_AND:
            if (!p->da) {
                st = patt_match(p->a, evt, &p->da);
                if (st==A_OK && p->da) {
                    a_pay_take(&p->ra, 0);
                }
            }
            if (st==A_OK && !p->db) {
                st = patt_match(p->b, evt, &p->db);
                if (st==A_OK && p->db) {
                    a_pay_take(&p->rb, 0);
                }
            }
            if (st==A_OK && p->da && p->db) {
                a_pay_clear();
                a_pay_addc(p->ra);
                a_pay_addc(p->rb);
                *done = 1;
            }
            return st;

        case PK_OR:
            st = patt_match(p->a, evt, done);
            if (st==A_OK && !*done) {
                st = patt_match(p->b, evt, done);
            }
            return st;

        default:
            leaf_match1(&p->r, a_cur, evt, done);
            return A_OK;
    }
}

///////////////////////////////////////////////////////////////////////////////
// TREE
///////////////////////////////////////////////////////////////////////////////

// The tree has tasks and pools as nodes. A task keeps its children in
// spawn order, each with the trail that spawned it. The trails of a
// task form a static tree of their own, with siblings in source order,
// which is also the order they start in. The children of a trail are
// then its nested trails and the nodes it spawned, merged in the order
// they started: a trail keeps how many children the task had by then.

static void node_init (ANode* n, AType type) {
    memset(n, 0, sizeof(ANode));
    n->hdr.rc   = 1;
    n->hdr.type = type;
}

// The `ord` of the tasks of a pool (pool order, below).
#define ORD0     ((int64_t)1 << 62)
#ifndef ORD_GAP     // small in a test, to renumber often
#define ORD_GAP  ((int64_t)1 << 32)
#define ORD_STEP ((int64_t)256)
#endif

static void pool_renum (ATasks* ts, ANode* t, int64_t before);

// Appends a child, spawned by the running trail if the parent is the
// running task. Takes over one reference.
static void node_add (ANode* up, ANode* n) {
    if (up->ndns == up->cdns) {
        up->cdns = (up->cdns == 0) ? 4 : up->cdns*2;
        up->dns  = realloc(up->dns, up->cdns * sizeof(ANode*));
    }
    up->dns[up->ndns++] = n;
    n->up = up;
    if (up->hdr.type == A_TASKS) {
        // at the end: `pool_place` moves it by the function of the pool
        ATasks* ts = (ATasks*) up;
        if (up->ndns == 1 && ts->hi == 0) {
            n->ord = ts->lo = ts->hi = ORD0;
        } else if (ts->hi > INT64_MAX-ORD_GAP) {
            // out of numbers: the tasks take the first ones again
            n->ord = INT64_MAX;
            pool_renum(ts, NULL, 0);
        } else {
            n->ord = ts->hi += ORD_GAP;
        }
        ts->last = n->ord;
    }
    if (up == (ANode*)a_cur) {
        n->trail = a_trl->idx;
        a_trl->nkids++;
    }
}

static void pool_sort (ATasks* ts);

// Removes the dead children, releasing them.
static void node_sweep (ANode* n) {
    ATrail* trs = (n->hdr.type == A_XTASK) ? ((ATask*)n)->trs : NULL;
    int nt = (trs != NULL) ? ((ATask*)n)->desc->ntrails : 0;
    int k = 0;
    for (int i=0; i<n->ndns; i++) {
        ANode* dn = n->dns[i];
        if (dn->dead) {
            if (trs != NULL) {
                trs[dn->trail].nkids--;
                // the trails that started after it move back along
                // with the children that did
                for (int j=1; j<nt; j++) {
                    if (trs[j].rank > (uint32_t)k) {
                        trs[j].rank--;
                    }
                }
            }
            dn->up = NULL;
            a_dec(a_obj(&dn->hdr));
        } else {
            n->dns[k++] = dn;
        }
    }
    n->ndns  = k;
    n->dirty = 0;
    if (n->hdr.type==A_TASKS && ((ATasks*)n)->unsorted) {
        pool_sort((ATasks*)n);
    }
}

// A child died: it leaves now, or when the traversals end.
static void node_died (ANode* n) {
    n->dead = 1;
    ANode* up = n->up;
    if (up != NULL) {
        up->dirty = 1;
        if (up->trav == 0) {
            node_sweep(up);
        }
    }
}

static void node_trav (ANode* n, int inc) {
    n->trav += inc;
    if (n->trav==0 && n->dirty) {
        // also a pool whose tasks wait for their order (pool_sort)
        node_sweep(n);
    }
}

// The order of the tasks of a pool (pool order, the author 2026-12-21):
// each task has an `ord`, and the children of a pool are kept in the
// order of `ord`. A new task goes at the end, or before the first task
// `old` for which `f(new, old)` is true. Numbers are spread, so that a
// task takes its place without renumbering the others; when there is no
// room, all are numbered again (a loop over the pool in progress then
// goes on from an undefined place, as after a sort).

static int ord_cmp (const void* a, const void* b) {
    int64_t x = (*(ANode* const*)a)->ord;
    int64_t y = (*(ANode* const*)b)->ord;
    return (x < y) ? -1 : (x > y);
}

// The children of the pool in the order of `ord`, unless it is traversed.
static void pool_sort (ATasks* ts) {
    if (ts->node.trav > 0) {
        // when the traversals end (node_trav, node_sweep)
        ts->unsorted = 1;
        ts->node.dirty = 1;
        return;
    }
    if (ts->unsorted) {
        // stable: no two tasks have the same `ord`
        ANode** dns = ts->node.dns;
        for (int i=1; i<ts->node.ndns; i++) {
            ANode* x = dns[i];
            int j = i;
            while (j>0 && dns[j-1]->ord>x->ord) {
                dns[j] = dns[j-1];
                j--;
            }
            dns[j] = x;
        }
        ts->unsorted = 0;
    }
}

// Numbers the tasks of the pool again, in their order; `t`, if given,
// goes before the first other one whose `ord` is at least `before` (0:
// keeps its own).
static void pool_renum (ATasks* ts, ANode* t, int64_t before) {
    int n = ts->node.ndns;
    ANode** v = malloc((n+1) * sizeof(ANode*));
    memcpy(v, ts->node.dns, n * sizeof(ANode*));
    qsort(v, n, sizeof(ANode*), ord_cmp);
    if (t!=NULL && before!=0) {
        int k = 0;
        for (int i=0; i<n; i++) {
            if (v[i] != t) {
                v[k++] = v[i];
            }
        }
        int at = k;
        for (int i=0; i<k; i++) {
            if (v[i]->ord >= before) {
                at = i;
                break;
            }
        }
        memmove(&v[at+1], &v[at], (k-at) * sizeof(ANode*));
        v[at] = t;
    }
    for (int i=0; i<n; i++) {
        v[i]->ord = ORD0 + (int64_t)i*ORD_GAP;
    }
    ts->lo = ORD0;
    ts->hi = ORD0 + (int64_t)(n-1)*ORD_GAP;
    free(v);
    ts->unsorted = 1;
    pool_sort(ts);
}

// `f(new, old)` of the pool.
static AStatus pool_before (AVal f, ANode* x, ANode* y, int* yes) {
    int base = a_top;
    a_pushc(a_obj(&x->hdr));
    a_pushc(a_obj(&y->hdr));
    AStatus st = a_call(f, base);
    if (st != A_OK) {
        return st;
    }
    *yes = (a_top > base) && a_truthy(a_stk[base]);
    a_settop(base);
    return A_OK;
}

// The live tasks of the pool but `t`, in their order (owned array).
static ANode** pool_list (ATasks* ts, ANode* t, int* n) {
    ANode** v = malloc((ts->node.ndns+1) * sizeof(ANode*));
    int k = 0;
    for (int i=0; i<ts->node.ndns; i++) {
        ANode* x = ts->node.dns[i];
        if (x!=t && !x->dead && !x->fresh) {
            v[k++] = x;
        }
    }
    if (ts->unsorted) {
        qsort(v, k, sizeof(ANode*), ord_cmp);
    }
    *n = k;
    return v;
}

// The new task `t`, at the end of the pool since its spawn, takes its
// place by the function of the pool when its first step ends (the
// author, A.2: `f` sees it initialized).
static AStatus pool_place (ATasks* ts, ATask* t) {
    if (ts->f.type == A_NIL) {
        return A_OK;
    }
    ANode* me = &t->node;
    node_trav(&ts->node, 1);
    int n;
    ANode** v = pool_list(ts, me, &n);
    for (int i=0; i<n; i++) {
        a_inc(a_obj(&v[i]->hdr));
    }
    AStatus st = A_OK;
    int64_t R = 0;
    for (int i=0; i<n && st==A_OK; i++) {
        if (v[i]->dead) {
            continue;
        }
        int yes = 0;
        st = pool_before(ts->f, me, v[i], &yes);
        if (st==A_OK && yes) {
            R = v[i]->ord;
            break;
        }
    }
    for (int i=0; i<n; i++) {
        a_dec(a_obj(&v[i]->hdr));
    }
    free(v);
    if (st==A_OK && R!=0 && !me->dead && me->up==&ts->node) {
        // between the greatest `ord` below R and R
        int64_t L = 0;
        for (int i=0; i<ts->node.ndns; i++) {
            ANode* x = ts->node.dns[i];
            if (x!=me && !x->fresh && x->ord<R && x->ord>L) {
                L = x->ord;
            }
        }
        int64_t o = 0;
        if (L == 0) {
            o = (R > ORD_GAP) ? R-ORD_GAP : R/2;
        } else if (R-L >= 2) {
            int64_t h = (R-L) / 2;
            int64_t d = (h < ORD_STEP) ? h : ORD_STEP;
            if (L == ts->last) {
                // after the one placed before: room for the next ones
                o = L + d;
            } else if (R == ts->last) {
                o = R - d;
            } else {
                o = L + h;
            }
        }
        if (o <= L) {
            pool_renum(ts, me, R);
        } else {
            me->ord = o;
            if (o < ts->lo) {
                ts->lo = o;
            }
            ts->unsorted = 1;
            ts->node.dirty = 1;
        }
        ts->last = me->ord;
    }
    node_trav(&ts->node, -1);
    return st;
}


// Releases the mute state of a node.
static void node_unmute (ANode* n) {
    for (int i=0; i<n->nfilt; i++) {
        patt_free(n->filt[i]);
    }
    free(n->filt);
    n->filt  = NULL;
    n->nfilt = 0;
    n->muted = 0;
}

static ATrailX* trail_x (ATrail* tr) {
    if (tr->x == NULL) {
        tr->x = calloc(1, sizeof(ATrailX));
        // memory set to zero is no value (atmos-tag#16)
        tr->x->mtag  = a_nil();
        tr->x->enter = a_nil();
        tr->x->leave = a_nil();
        tr->x->cval  = a_nil();
        tr->x->cobj  = a_nil();
    }
    return tr->x;
}

// The solos registered in a stage, in all stages: with none, an emit
// pays nothing for stage and solo.
static int NSOLO = 0;

// A solo that ends leaves the stack of its stage; a stage that ends
// leaves its solos without one (they end with it, in its block).
static void solo_off (ATrail* tr, ATrailX* x) {
    if (x->gkind == A_SOLO && x->gup != NULL && x->gup->x != NULL) {
        ATrailX* u = x->gup->x;
        for (int i=0; i<u->gn; i++) {
            if (u->gs[i] == tr) {
                memmove(&u->gs[i], &u->gs[i+1], (u->gn-i-1) * sizeof(ATrail*));
                u->gn--;
                NSOLO--;
                break;
            }
        }
    } else if (x->gkind == A_STAGE) {
        for (int i=0; i<x->gn; i++) {
            if (x->gs[i]->x != NULL) {
                x->gs[i]->x->gup = NULL;
            }
        }
        NSOLO -= x->gn;
    }
    for (int i=0; i<x->ngfilt; i++) {
        patt_free(x->gfilt[i]);
    }
    free(x->gfilt);
    free(x->gs);
    free(x->gpath);
}

///////////////////////////////////////////////////////////////////////////////
// CONTEXT
///////////////////////////////////////////////////////////////////////////////

// A context is a trail whose `enter` runs before code that lives in its
// subtree runs, and whose `leave` runs before code outside runs again.
// The contexts applied now, from the outermost: the switch is lazy, so
// two trails of the same context resumed in a row pay nothing between
// them, and a subtree in which nothing awakes pays nothing at all.

#define CTX_MAX 64
static ATrail* CTX[CTX_MAX];
static int     NCTX = 0;
// contexts alive: with none, and none applied, the hooks cost nothing
static int     LIVE = 0;
// running `enter` or `leave`: `emit` and `spawn` are errors there
static int     INCTX = 0;
// set by the traversal of an emit just before it resumes a trail: the
// switch back to the resumer waits for the end of the traversal
static int     LAZY = 0;

#define CTX_ON() (LIVE>0 || NCTX>0)

// The emit being traversed, for the filters of `context <P>`: time 0
// outside an emit (a spawn, an abort from code), where they never pass.
static uint32_t EVT_TIME = 0;
static AVal     EVT_VAL = A_NIL_INIT;
// the time of the emit that delivers `:mute [b]` (atmos#222): what is
// muted inside gets nothing, whatever its pattern
static uint32_t MUTE_TIME = 0;

static AStatus filt_start (APatt** fs, int n);
static AStatus filt_pass  (APatt** fs, int n, AVal evt, int* pass);

// Whether a context applies to the emit being traversed.
static int ctx_pass (ATrailX* x) {
    if (x->ncfilt == 0) {
        return 1;
    }
    if (EVT_TIME == 0) {
        return 0;
    }
    if (x->ctime != EVT_TIME) {
        // the match clears the payload: keep the one being delivered
        // (the value of a task that ended, of an await)
        APay pay;
        a_pay_save(&pay);
        int pass = 0;
        if (filt_pass(x->cfilt, x->ncfilt, EVT_VAL, &pass) != A_OK) {
            pass = 0;
        }
        a_pay_restore(&pay);
        x->ctime = EVT_TIME;
        x->cpass = pass;
    }
    return x->cpass;
}

// Two trails are the same context if they are the same trail, or if
// they are bound to the same value (`context X, ...`).
static int ctx_same (ATrail* a, ATrail* b) {
    if (a == b) {
        return 1;
    }
    AVal x = a->x->cobj;
    AVal y = b->x->cobj;
    return x.type==A_TABLE && y.type==A_TABLE && x.u.o==y.u.o;
}

// Adds a context to the chain, unless it passes no event now or its
// value is already there.
static int ctx_add (ATrail* tr, ATrail** out, int n) {
    if (!ctx_pass(tr->x)) {
        return n;
    }
    for (int k=0; k<n; k++) {
        if (ctx_same(out[k], tr)) {
            return n;
        }
    }
    if (n < CTX_MAX) {
        out[n++] = tr;
    }
    return n;
}

// The contexts around trail `i` of task `t`, from the innermost.
static int ctx_chain (ATask* t, int i, ATrail** out) {
    int n = 0;
    while (t != NULL) {
        if (t->trs != NULL) {
            const ATrailD* ds = t->desc->trails;
            for (int j=i; j>=0; j=ds[j].up) {
                ATrail* tr = &t->trs[j];
                if (tr->x!=NULL && tr->x->ctx && tr->status!=TR_OFF) {
                    n = ctx_add(tr, out, n);
                }
            }
        }
        // where the task lives: the trail of the task that holds it, or
        // that holds its pool
        ANode* nd = &t->node;
        t = NULL;
        while (nd->up != NULL) {
            i  = nd->trail;
            nd = nd->up;
            if (nd->hdr.type == A_XTASK) {
                t = (ATask*) nd;
                break;
            }
            // a pool bound to a context: `context X, tasks()`
            if (nd->hdr.type == A_TASKS) {
                ATrail* tr = ((ATasks*)nd)->ctx;
                if (tr!=NULL && tr->x!=NULL && tr->x->ctx) {
                    n = ctx_add(tr, out, n);
                }
            }
        }
    }
    return n;
}

static AStatus ctx_call (AVal f, AVal arg, int has, AVal* res) {
    int base = a_top;
    if (has) {
        a_pushc(arg);
    }
    INCTX++;
    AStatus st = a_call(f, base);
    INCTX--;
    if (st != A_OK) {
        return st;
    }
    AVal r = a_nil();
    a_ret1(&r, base);
    if (res != NULL) {
        *res = r;
    } else {
        a_dec(r);
    }
    return A_OK;
}

// Leaves the applied contexts down to `n` of them, innermost first.
static AStatus ctx_leave (int n) {
    AStatus ret = A_OK;
    while (NCTX > n) {
        ATrailX* x = CTX[--NCTX]->x;
        AVal v = x->cval;
        x->cval = a_nil();
        AStatus st = A_OK;
        if (x->leave.type != A_NIL) {
            st = ctx_call(x->leave, v, 1, NULL);
        }
        a_dec(v);
        if (ret == A_OK) {
            ret = st;
        }
    }
    return ret;
}

// Applies the contexts around trail `i` of task `t` (none for NULL).
static AStatus ctx_switch (ATask* t, int i) {
    ATrail* ch[CTX_MAX];
    int n = (t == NULL) ? 0 : ctx_chain(t, i, ch);
    // common prefix, from the outermost
    int p = 0;
    while (p<NCTX && p<n && ctx_same(CTX[p],ch[n-1-p])) {
        p++;
    }
    AStatus ret = ctx_leave(p);
    for (int k=p; k<n && ret==A_OK; k++) {
        ATrail* tr = ch[n-1-k];
        ATrailX* x = tr->x;
        CTX[NCTX++] = tr;
        AStatus st = ctx_call(x->enter, a_nil(), 0, &x->cval);
        if (st != A_OK) {
            NCTX--;
            ret = st;
        }
    }
    return ret;
}

// Back to the contexts of the code that runs now.
static AStatus ctx_here (void) {
    if (!CTX_ON()) {
        return A_OK;
    }
    return ctx_switch(a_cur, (a_trl == NULL) ? 0 : a_trl->idx);
}

// The functions of a context value, `:Context [enter=f, leave=g]`
// (`leave` is optional).
static AStatus ctx_val (AVal v, AVal tag, AVal ken, AVal klv,
                        AVal* en, AVal* lv)
{
    if (v.type!=A_TABLE || !a_is(v, tag)) {
        return a_error("invalid context : expected :Context : got %s",
            a_typename(v));
    }
    *en = a_nil();
    *lv = a_nil();
    if (a_index(en, v, ken) != A_OK) {
        return A_ERROR;
    }
    if (a_index(lv, v, klv) != A_OK) {
        a_dec(*en);
        return A_ERROR;
    }
    if (en->type!=A_FUNCTION || (lv->type!=A_FUNCTION && lv->type!=A_NIL)) {
        AStatus st = a_error("invalid context : expected function : got %s",
            a_typename(en->type!=A_FUNCTION ? *en : *lv));
        a_dec(*en);
        a_dec(*lv);
        return st;
    }
    return A_OK;
}

// context X {...}: trail `i` is bound to the value X.
AStatus a_trail_context_val (ATask* t, int i, AVal v, AVal tag, AVal ken,
                             AVal klv)
{
    AVal en, lv;
    if (ctx_val(v, tag, ken, klv, &en, &lv) != A_OK) {
        return A_ERROR;
    }
    ATrailX* x = trail_x(&t->trs[i]);
    x->ctx   = 1;
    x->enter = en;
    x->leave = lv;
    x->cval  = a_nil();
    a_cpy(&x->cobj, v);
    LIVE++;
    return A_OK;
}

// context X, spawn T(...)  context X, tasks(): the binding waits for the task
// or the pool created next.
static struct {
    int     on;
    AVal    obj, enter, leave;
    APatt** filt;
    int     nfilt;
} PEND;

static void ctx_pend_clear (void) {
    if (!PEND.on) {
        return;
    }
    PEND.on = 0;
    a_dec(PEND.obj);
    a_dec(PEND.enter);
    a_dec(PEND.leave);
    for (int i=0; i<PEND.nfilt; i++) {
        patt_free(PEND.filt[i]);
    }
    free(PEND.filt);
    PEND.filt  = NULL;
    PEND.nfilt = 0;
}

AStatus a_ctx_bind (AVal v, AVal tag, AVal ken, AVal klv, APatt** fs, int n) {
    ctx_pend_clear();
    AVal en, lv;
    if (ctx_val(v, tag, ken, klv, &en, &lv) != A_OK) {
        for (int i=0; i<n; i++) {
            patt_free(fs[i]);
        }
        return A_ERROR;
    }
    PEND.on    = 1;
    PEND.enter = en;
    PEND.leave = lv;
    PEND.obj   = a_nil();
    a_cpy(&PEND.obj, v);
    if (n > 0) {
        PEND.filt = malloc(n * sizeof(APatt*));
        memcpy(PEND.filt, fs, n * sizeof(APatt*));
        PEND.nfilt = n;
    }
    return A_OK;
}

// The pending binding goes to a trail: the root of a task, or the one
// that stands for a pool.
static AStatus ctx_pend_take (ATrail* tr) {
    ATrailX* x = trail_x(tr);
    x->ctx   = 1;
    x->enter = PEND.enter;
    x->leave = PEND.leave;
    x->cobj  = PEND.obj;
    x->cval  = a_nil();
    x->cfilt  = PEND.filt;
    x->ncfilt = PEND.nfilt;
    x->ctime  = 0;
    x->cpass  = 0;
    PEND.on    = 0;
    PEND.filt  = NULL;
    PEND.nfilt = 0;
    LIVE++;
    return (x->ncfilt > 0) ? filt_start(x->cfilt, x->ncfilt) : A_OK;
}

AStatus a_trail_context_filt (ATask* t, int i, APatt** fs, int n) {
    ATrailX* x = trail_x(&t->trs[i]);
    x->cfilt  = malloc((n > 0 ? n : 1) * sizeof(APatt*));
    memcpy(x->cfilt, fs, n * sizeof(APatt*));
    x->ncfilt = n;
    x->ctime  = 0;
    x->cpass  = 0;
    return filt_start(x->cfilt, x->ncfilt);
}

static AStatus ctx_fn_chk (const char* op, AVal f) {
    if (f.type != A_FUNCTION) {
        return a_error("invalid %s : expected function : got %s",
            op, a_typename(f));
    }
    return A_OK;
}

AStatus a_ctx_enter (ATask* t, int i, AVal f) {
    if (ctx_fn_chk("enter", f) != A_OK) {
        return A_ERROR;
    }
    ATrailX* x = trail_x(&t->trs[i]);
    if (x->ctx) {
        return a_error("invalid enter : context already entered");
    }
    x->ctx = 1;
    a_cpy(&x->enter, f);
    x->cval = a_nil();
    LIVE++;
    // from here on, the code of the block runs inside
    return ctx_here();
}

AStatus a_ctx_leave (ATask* t, int i, AVal f) {
    if (ctx_fn_chk("leave", f) != A_OK) {
        return A_ERROR;
    }
    ATrailX* x = trail_x(&t->trs[i]);
    if (x->leave.type != A_NIL) {
        return a_error("invalid leave : context already has a leave");
    }
    a_cpy(&x->leave, f);
    return A_OK;
}

static void ctx_drop (ATrail* tr);

AStatus a_ctx_end (ATask* t, int i) {
    ATrail* tr = &t->trs[i];
    ATrailX* x = tr->x;
    if (x == NULL) {
        return A_OK;
    }
    AStatus st = A_OK;
    if (x->ctx) {
        for (int k=0; k<NCTX; k++) {
            if (CTX[k] == tr) {
                st = ctx_leave(k);
                break;
            }
        }
        ctx_drop(tr);
    } else {
        a_dec(x->leave);
        x->leave = a_nil();
    }
    return st;
}

// A context trail ends: left if applied, with those inside it.
static void ctx_drop (ATrail* tr) {
    for (int k=0; k<NCTX; k++) {
        if (CTX[k] == tr) {
            ctx_leave(k);
            break;
        }
    }
    ATrailX* x = tr->x;
    a_dec(x->enter);
    a_dec(x->leave);
    a_dec(x->cval);
    a_dec(x->cobj);
    x->cobj  = a_nil();
    x->enter = a_nil();
    x->leave = a_nil();
    x->cval  = a_nil();
    x->ctx   = 0;
    LIVE--;
}

// The filters of a context trail, whether it was entered or not.
static void ctx_filt_free (ATrailX* x) {
    for (int i=0; i<x->ncfilt; i++) {
        patt_free(x->cfilt[i]);
    }
    free(x->cfilt);
    x->cfilt  = NULL;
    x->ncfilt = 0;
}

static AStatus ctx_chk (const char* op) {
    if (INCTX > 0) {
        return a_error("invalid %s : inside enter or leave of a context", op);
    }
    return A_OK;
}

// Releases the state of a trail, which becomes inactive.
static void trail_off (ATrail* tr) {
    if (tr->root.kind != PK_NONE) {
        root_free(&tr->root);
    }
    if (tr->x!=NULL && tr->x->ctx) {
        ctx_drop(tr);
    }
    if (tr->x != NULL) {
        a_dec(tr->x->leave);
        tr->x->leave = a_nil();
        ctx_filt_free(tr->x);
    }
    ATrailX* x = tr->x;
    if (x != NULL) {
        tr->x = NULL;
        for (int i=0; i<x->nfilt; i++) {
            patt_free(x->filt[i]);
        }
        free(x->filt);
        solo_off(tr, x);
        a_dec(x->mtag);
        a_pay_drop(&x->wpay);
        a_pay_drop(&x->ppay);
        for (int i=0; i<x->wn; i++) {
            a_dec(x->wstk[i]);
        }
        free(x->wstk);
        pa_drop(x);
        free(x->pa);
        free(x);
    }
    tr->pend    = 0;
    tr->status  = TR_OFF;
    tr->aborted = 0;
    tr->waiting = 0;
    tr->doomed  = 0;
    tr->muted = 0;
}

// Releases the frame of a task that terminated.
static void frame_free (ATask* t) {
    AFrame* f = t->frame;
    if (f == NULL) {
        return;
    }
    AVal* L = t->L;
    t->frame = NULL;
    t->L     = NULL;
    t->trs   = NULL;
    for (int i=0; i<f->nt; i++) {
        trail_off(&f->trs[i]);
    }
    a_clrs(L, f->n);
    free(f);
}

static void clr_deep (AVal v, uint32_t d);

static void task_free_held (ATask* t, AVal x) {
    if (A_DYN(x) && x.type!=A_XTASK && x.type!=A_TASKS &&
        x.u.o->pinned==2 && x.u.o->rc>1)
    {
        if (t->pool != NULL) {
            // the pool owns it until it ends, as with a task it holds
            a_inc(x);
            a_retire(x, x.u.o->depth, &t->pool->node.hdr);
        } else {
            clr_deep(x, x.u.o->depth);
        }
    }
}

void a_node_free (ANode* n) {
    node_unmute(n);
    if (n->hdr.type == A_XTASK) {
        ATask* t = (ATask*) n;
        frame_free(t);
        if (t->proto != NULL) {
            a_dec(a_obj(&t->proto->hdr));
        }
        // its fields and its final value, if they are pinned with it and
        // something else still refers to them (a place of a `set :out`),
        // end with its pool, as if it still held them
        task_free_held(t, t->fields);
        task_free_held(t, t->ret);
        a_dec(t->fields);
        a_dec(t->ret);
        if (t->owner != NULL) {
            ATask* o = t->owner;
            t->owner = NULL;
            a_dec(a_obj(&o->node.hdr));
        }
        if (t->pool != NULL) {
            // leaves the list of the pool
            if (t->zprev != NULL) {
                t->zprev->znext = t->znext;
            } else {
                t->pool->all = t->znext;
            }
            if (t->znext != NULL) {
                t->znext->zprev = t->zprev;
            }
        }
    } else if (n->hdr.type == A_TASKS) {
        a_dec(((ATasks*)n)->f);
        ((ATasks*)n)->f = a_nil();
        if (((ATasks*)n)->ctx != NULL) {
            trail_off(((ATasks*)n)->ctx);
            free(((ATasks*)n)->ctx);
            ((ATasks*)n)->ctx = NULL;
        }
        // the tasks that outlive the pool no longer refer to it
        ATask* t = ((ATasks*)n)->all;
        while (t != NULL) {
            ATask* nxt = t->znext;
            t->pool  = NULL;
            t->zprev = NULL;
            t->znext = NULL;
            t = nxt;
        }
    }
    free(n->dns);
}

// Depth of the block that a task or pool is attached to: its pin
// block, or the block of the spawn while it is not pinned.
static int node_adepth (ANode* n) {
    if (n->hdr.type==A_XTASK && ((ATask*)n)->pool!=NULL) {
        // a task in a pool follows the pin of the pool
        return node_adepth(&((ATask*)n)->pool->node);
    } else if (n->hdr.pinned) {
        return n->hdr.depth;
    } else if (n->hdr.type == A_XTASK) {
        return ((ATask*)n)->depth - 1;
    } else {
        return 0;
    }
}

// `n` is the running task or one of its ancestors.
static int is_up (ANode* n) {
    for (ANode* x=(ANode*)a_cur; x!=NULL; x=x->up) {
        if (x == n) {
            return 1;
        }
    }
    return 0;
}

// Iteration over the children of a trail, in the order they started.
// The task must be under traversal meanwhile, so that its children
// keep their positions. Children that start meanwhile may or may not
// be visited.
typedef struct KIt {
    ATask* t;
    int    up;
    int    cnt;
    int    k;
    int    j;
} KIt;

static void kit_init (KIt* it, ATask* t, ATrail* tr) {
    it->t   = t;
    it->up  = tr->idx;
    it->cnt = t->node.ndns;
    it->k   = (tr->nkids > 0) ? 0 : it->cnt;
    it->j   = t->desc->trails[tr->idx].kid;
}

// Next child: 1 for a trail, 2 for a node, 0 at the end.
static int kit_next (KIt* it, ATrail** tr, ANode** n) {
    ATask* t = it->t;
    if (t->trs == NULL) {
        // the task terminated meanwhile
        return 0;
    }
    while (it->k<it->cnt && t->node.dns[it->k]->trail!=it->up) {
        it->k++;
    }
    while (it->j>=0 && t->trs[it->j].status==TR_OFF) {
        it->j = t->desc->trails[it->j].next;
    }
    int hk = (it->k < it->cnt);
    if (it->j>=0 && (!hk || t->trs[it->j].rank<=(uint32_t)it->k)) {
        *tr = &t->trs[it->j];
        it->j = t->desc->trails[it->j].next;
        return 1;
    }
    if (hk) {
        *n = t->node.dns[it->k++];
        return 2;
    }
    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// MUTE
///////////////////////////////////////////////////////////////////////////////

// Whether a mute covers trail `i` of `t`: the trail, a trail above it,
// or a node above it (the task included).
static int mute_on_trail (ATask* t, int i) {
    while (1) {
        if (t->trs[i].muted) {
            return 1;
        }
        if (i > 0) {
            i = t->desc->trails[i].up;
            continue;
        }
        ANode* nd = &t->node;
        while (1) {
            if (nd->muted) {
                return 1;
            }
            i  = nd->trail;
            nd = nd->up;
            if (nd == NULL) {
                return 0;
            }
            if (nd->hdr.type == A_XTASK) {
                t = (ATask*) nd;
                break;
            }
        }
    }
}

// Whether a mute above node `n` covers it (`n` excluded).
static int mute_above_node (ANode* n) {
    int i = n->trail;
    for (ANode* nd=n->up; nd!=NULL; nd=nd->up) {
        if (nd->hdr.type == A_XTASK) {
            return mute_on_trail((ATask*)nd, i);
        }
        if (nd->muted) {
            return 1;
        }
        i = nd->trail;
    }
    return 0;
}

// Whether a mute above trail `i` of `t` covers it (the trail excluded).
static int mute_above_trail (ATask* t, int i) {
    if (i > 0) {
        return mute_on_trail(t, t->desc->trails[i].up);
    }
    return t->node.muted || mute_above_node(&t->node);
}

// The children of a trail, in the order they started, for an abort that
// ends them in the reverse order (atmos#154): a trail (kind 1) or a node
// (kind 2). Returns how many; `*out` is `buf` or, past `nbuf`, an array the
// caller frees.
typedef struct KItem {
    int   kind;
    void* p;
} KItem;

static int kit_list (ATask* t, ATrail* tr, KItem* buf, int nbuf, KItem** out) {
    KIt it;
    kit_init(&it, t, tr);
    KItem* v = buf;
    int cap = nbuf;
    int n = 0;
    ATrail* c = NULL;
    ANode*  d = NULL;
    int kind;
    while ((kind = kit_next(&it,&c,&d)) != 0) {
        if (n == cap) {
            cap *= 2;
            KItem* w = malloc(cap * sizeof(KItem));
            memcpy(w, v, n * sizeof(KItem));
            if (v != buf) {
                free(v);
            }
            v = w;
        }
        v[n].kind = kind;
        v[n].p = (kind == 1) ? (void*) c : (void*) d;
        n++;
    }
    *out = v;
    return n;
}

///////////////////////////////////////////////////////////////////////////////
// RESUME
///////////////////////////////////////////////////////////////////////////////

// Termination of a transparent block: it has no identity and is not
// an event. Only what awaits it by structure goes on: its parent, if
// it awaits the trails of a `par :all` or of a `mute on` and this was
// the last one. The parent is resumed directly, with no emit.
static AStatus trail_wake (ATask* t, int idx) {
    int up = t->desc->trails[idx].up;
    if (up < 0) {
        return A_OK;
    }
    ATrail* p = &t->trs[up];
    if (p->status!=TR_SUSPENDED || p->waiting || p->doomed ||
        p->root.kind!=PK_TRAILS ||
        idx<p->root.u.trs.lo || idx>=p->root.u.trs.lo+p->root.u.trs.n ||
        !trails_off(t, p->root.u.trs.lo, p->root.u.trs.n))
    {
        return A_OK;
    }
    a_pay_clear();
    return trail_resume(t, p, R_EVENT);
}

// The end of task `t`, which is an emit of itself to the subtree of its
// owner `to`: to all, along the path to the one trail that awaits it, or
// to no one (see AW_ANY).
#define A_ONLY_MAX 32

// Whether someone else than who awaits `t` itself may see its end.
static int end_all (ATask* t) {
    return AW_ANY>0 || NSOLO!=0 || AW_TAG_IS(t->node.hdr.tag) ||
           (t->pool!=NULL && t->pool->awaited);
}

static AStatus task_end_emit (ATask* t, ANode* to) {
    AVal evt = a_obj(&t->node.hdr);
    if (t->aw==2 || end_all(t) || t->desc==NULL) {
        return emit_top(to, evt);
    }
    if (t->aw == 0) {
        return ctx_here();
    }
    // the one that awaits: its task, from the owner down
    ATask* w = t->aw_t;
    ANode* ns[A_ONLY_MAX];
    int    ts[A_ONLY_MAX];
    int nn = 0;
    int tn = 0;
    ANode* x = &w->node;
    while (x!=NULL && nn<A_ONLY_MAX) {
        ns[nn++] = x;
        if (x == to) {
            break;
        }
        x = x->up;
    }
    if (x==NULL && to!=&ROOT.node) {
        // out of the subtree of the owner: the emit does not reach it
        return ctx_here();
    }
    for (int j=t->aw_i; j>=0 && tn<A_ONLY_MAX; j=w->desc->trails[j].up) {
        ts[tn++] = j;
    }
    if (nn==A_ONLY_MAX || tn==A_ONLY_MAX) {
        return emit_top(to, evt);
    }
    uint32_t otime = ONLY_TIME;
    ATask*   ow  = ONLY_W;
    ANode**  ons = ONLY_NS;
    int      onn = ONLY_NN;
    int*     ots = ONLY_TS;
    int      otn = ONLY_TN;
    ANode*   ofr = ONLY_FRESH;
    ONLY_FRESH = NULL;
    ONLY_W  = w;
    ONLY_NS = ns;
    ONLY_NN = nn;
    ONLY_TS = ts;
    ONLY_TN = tn;
    // the time of the traversal (emit_top_at)
    ONLY_TIME = TIME + 1;
    AStatus st = emit_top(to, evt);
    ONLY_TIME = otime;
    ONLY_FRESH = ofr;
    ONLY_W  = ow;
    ONLY_NS = ons;
    ONLY_NN = onn;
    ONLY_TS = ots;
    ONLY_TN = otn;
    return st;
}

// ENDS TO TELL (the author, 2026-12-28)
// The end of a body is told at once (trail_end). An abort is silent, but
// for two cases, which wait here until all that ends with the task ended:
// - a task that an `abort` names, itself or by its pool;
// - a task that a `set :out` took out of its block, itself or its pool:
//   who awaits it may be out of what ends.
// An entry holds one reference to the task and one to `own`, from which
// its end is told (NULL for the root).
typedef struct AEnd {
    ATask* t;
    ANode* own;
} AEnd;
static AEnd* ENDS  = NULL;
static int   NENDS = 0;
static int   CENDS = 0;
// the ends of blocks in progress: the first one tells
static int   ENDING = 0;

#define END_OUT(t) ((t)->node.out || ((t)->pool!=NULL && (t)->pool->node.out))

static void ends_add (ATask* t, ANode* own) {
    if (NENDS == CENDS) {
        CENDS = (CENDS == 0) ? 8 : CENDS*2;
        ENDS  = realloc(ENDS, CENDS * sizeof(AEnd));
    }
    if (END_OUT(t) || own==&ROOT.node) {
        own = NULL;
    }
    a_inc(a_obj(&t->node.hdr));
    if (own != NULL) {
        a_inc(a_obj(&own->hdr));
    }
    ENDS[NENDS++] = (AEnd) { t, own };
}

// Tells the ends from the entry `from` on, in the order they came. The
// pending exit `st` is set aside meanwhile, and replaced if who awaits
// exits itself, as by a defer.
static AStatus ends_tell (int from, AStatus st) {
    int n = NENDS - from;
    if (n == 0) {
        return st;
    }
    // who awakes may abort other tasks: the entries leave the list first
    AEnd  buf[4];
    AEnd* es = (n <= 4) ? buf : malloc(n * sizeof(AEnd));
    memcpy(es, ENDS+from, n * sizeof(AEnd));
    NENDS = from;
    for (int i=0; i<n; i++) {
        ATask* t   = es[i].t;
        ANode* own = es[i].own;
        if (own==NULL || !own->dead) {
            APay pay;
            a_pay_save(&pay);
            AStatus st2 = task_end_emit(t, (own != NULL) ? own : &ROOT.node);
            if (st2 == A_OK) {
                a_pay_restore(&pay);
            } else {
                a_pay_drop(&pay);
                st = st2;
            }
        }
        a_dec(a_obj(&t->node.hdr));
        if (own != NULL) {
            a_dec(a_obj(&own->hdr));
        }
    }
    if (es != buf) {
        free(es);
    }
    return st;
}

// The trail terminated with `st`. Returns the status its resumer
// continues with.
static AStatus trail_end (ATask* t, ATrail* tr, AStatus st) {
    // the result of a transparent block arrives in the payload: its
    // destination, if any, already has it
    if (tr->idx>0 && st==A_OK) {
        a_pay_clear();
    }
    if (tr->root.kind != PK_NONE) {
        root_free(&tr->root);
    }

    // its blocks already ended what it started: these are leftovers,
    // such as a pool that was never pinned
    if (tr->nkids>0 || t->desc->trails[tr->idx].kid>=0) {
        node_trav(&t->node, 1);
        KItem buf[16];
        KItem* ks;
        int nk = kit_list(t, tr, buf, 16, &ks);
        for (int i=nk-1; i>=0 && t->trs!=NULL; i--) {
            if (ks[i].kind == 1) {
                trail_abort(t, (ATrail*) ks[i].p);
            } else {
                ANode* n = (ANode*) ks[i].p;
                node_abort(n);
                if (n->hdr.type==A_TASKS && !n->dead) {
                    node_died(n);
                }
            }
        }
        if (ks != buf) {
            free(ks);
        }
        node_trav(&t->node, -1);
    }

    ATrail* w = (tr->x != NULL) ? tr->x->waiter : NULL;
    int idx = tr->idx;
    trail_off(tr);

    if (idx > 0) {
        // a transparent block
        switch (st) {
            case A_OK:
                st = trail_wake(t, idx);
                break;
            case A_ABORT:
                st = A_OK;
                break;
            default:
                break;
        }
    } else {
        // the task itself: the frame goes, the header stays
        t->status = T_DONE;
        frame_free(t);
        // its final value is kept by the task: pinned with it, if unpinned
        {
            ANode* o = (t->pool != NULL) ? &t->pool->node : &t->node;
            int d = node_adepth(&t->node);
            if (o->hdr.pinned && a_pdepth(t->ret)<=d) {
                pin_kid(t->ret, d);
            }
        }
        a_dec(a_obj(&t->proto->hdr));
        t->proto = NULL;

        // owner: the enclosing task (beyond its pool)
        ANode* own = t->node.up;
        if (own!=NULL && own->hdr.type==A_TASKS) {
            own = own->up;
        }
        node_died(&t->node);
        t->cut = (st != A_OK);

        // a task of a pool has the scope of its life (atmos-pin#40): it
        // is void from its end, which delivers it void; its fields go
        // now, its final values once they are delivered
        if (t->pool != NULL) {
            t->gone = 1;
            pool_task_end(t, (uint32_t) node_adepth(&t->node));
        }

        if (st == A_OK) {
            // termination is an emit of the task itself to the subtree of
            // its owner, or to all if a `set :out` took it out of its block
            st = task_end_emit(t,
                (own==NULL || END_OUT(t)) ? &ROOT.node : own);
        } else {
            int from = NENDS;
            if ((t->tell || END_OUT(t)) && (t->aw!=0 || end_all(t))) {
                ends_add(t, own);
            }
            if (st == A_ABORT) {
                st = A_OK;
                if (ENDING == 0) {
                    // it was running when it was aborted, and ends only
                    // now, when control returns to it
                    st = ends_tell(from, st);
                }
            }
        }
        // its final values, delivered: they go with it
        if (t->pool != NULL) {
            clr_task(t, (uint32_t) node_adepth(&t->node));
        }
    }

    // a block waited for this trail to go on with its exit: an exit of
    // the trail replaces the pending one, as if it had ended in time
    if (w != NULL) {
        if (st != A_OK) {
            wait_set(w, st);
        }
        st = trail_resume(A_TRAIL_TASK(w), w, R_LATE);
    }
    return st;
}

// Nested resumes in progress (a task that spawns a task that spawns...):
// bounded to protect the C stack, as the calls of functions (review D-L6).
#define A_NEST_MAX 5000
static int NEST = 0;

static AStatus trail_resume (ATask* t, ATrail* tr, AKind k) {
    ATask*  ptask  = a_cur;
    ATrail* ptrail = a_trl;
    AVal me = a_obj(&t->node.hdr);
    a_inc(me);
    a_cur = t;
    a_trl = tr;
    tr->status = TR_RUNNING;
    if (tr->idx == 0) {
        t->status = T_RUNNING;
    }
    int lin = a_lin;
    // the contexts of the trail; back to those of the resumer at the
    // end, unless the traversal of an emit resumes it (then at the end
    // of the traversal)
    int lazy = LAZY;
    LAZY = 0;
    AStatus cst = A_OK;
    if (CTX_ON()) {
        cst = ctx_switch(t, tr->idx);
        if (cst!=A_OK && k==R_EVENT) {
            // raised at the await of the trail
            EXIT = cst;
            k = R_EXIT;
            cst = A_OK;
        }
    }
    RFrame rf = { ptrail, a_depth, RSTK };
    RSTK = &rf;
    NEST++;
    AStatus st = t->desc->trails[tr->idx].resume(t, tr, k);
    NEST--;
    RSTK = rf.up;
    a_lin   = lin;
    a_depth = rf.depth;
    a_cur = ptask;
    a_trl = ptrail;
    if (!lazy && CTX_ON()) {
        AStatus st2 = ctx_switch(ptask, (ptrail == NULL) ? 0 : ptrail->idx);
        if (cst == A_OK) {
            cst = st2;
        }
    }
    if (st == A_AWAIT) {
        tr->status = TR_SUSPENDED;
        if (tr->idx == 0) {
            t->status = T_SUSPENDED;
        }
        st = A_OK;
    } else {
        st = trail_end(t, tr, st);
    }
    if (st == A_OK) {
        // an error in `enter` or `leave` is raised in the resumer
        st = cst;
    }
    a_dec(me);
    return st;
}

///////////////////////////////////////////////////////////////////////////////
// ABORT
///////////////////////////////////////////////////////////////////////////////

// Replaces the exit that a waiting trail keeps: the payload becomes
// the current one.
static void wait_set (ATrail* tr, AStatus st) {
    ATrailX* x = trail_x(tr);
    a_pay_drop(&x->wpay);
    for (int i=0; i<x->wn; i++) {
        a_dec(x->wstk[i]);
    }
    free(x->wstk);
    x->wstk = NULL;
    x->wn   = 0;
    a_pay_save(&x->wpay);
    x->wst = st;
}

// Children first, in the order they started, then the trail itself: a
// suspended trail unwinds now; a running one, when control returns to
// it.
static AStatus trail_abort (ATask* t, ATrail* tr) {
    if (tr->status == TR_OFF) {
        return A_OK;
    }
    AStatus st = A_OK;
    if (tr->nkids>0 || t->desc->trails[tr->idx].kid>=0) {
        node_trav(&t->node, 1);
        // in the reverse order of their start, as a normal end (atmos#154)
        KItem buf[16];
        KItem* ks;
        int nk = kit_list(t, tr, buf, 16, &ks);
        for (int i=nk-1; st==A_OK && i>=0 && t->trs!=NULL; i--) {
            // a module is left to the block that pins it, which ends it
            // in its turn, as the trail unwinds: what the rest of the
            // program declared after it may still use it
            ANode* n = (ANode*) ks[i].p;
            if (ks[i].kind!=1 && n->hdr.type==A_XTASK && ((ATask*)n)->mod) {
                continue;
            }
            st = (ks[i].kind == 1) ? trail_abort(t, (ATrail*) ks[i].p) : node_abort(n);
        }
        if (ks != buf) {
            free(ks);
        }
        node_trav(&t->node, -1);
        if (t->trs==NULL || tr->status==TR_OFF) {
            return st;
        }
    }

    if (tr->waiting) {
        // already leaving a block: goes on as an abort
        if (tr->x->wst != A_ABORT) {
            wait_set(tr, A_ABORT);
        }
    } else if (tr->status == TR_SUSPENDED) {
        AStatus st2 = trail_resume(t, tr, R_ABORT);
        if (st == A_OK) {
            st = st2;
        }
    } else if (tr->status==TR_RUNNING && !tr->aborted) {
        // unwinds when control returns to it
        tr->aborted = 1;
    }
    return st;
}

static AStatus node_abort (ANode* n) {
    if (n->dead) {
        return A_OK;
    }
    AStatus st = A_OK;
    AVal me = a_obj(&n->hdr);
    a_inc(me);
    if (n->hdr.type == A_XTASK) {
        ATask* t = (ATask*) n;
        if (t->trs != NULL) {
            st = trail_abort(t, &t->trs[0]);
        }
    } else {
        node_trav(n, 1);
        // every task is aborted, even after a defer that throws (review
        // D-L2), as the spawns of a block: the last thrown is caught
        // in the reverse order of their start (atmos#154)
        int cnt = n->ndns;
        for (int i=cnt-1; i>=0; i--) {
            AStatus st2 = node_abort(n->dns[i]);
            if (st == A_OK) {
                st = st2;
            }
        }
        node_trav(n, -1);
    }
    a_dec(me);
    return st;
}

AStatus a_abort (AVal v) {
    if (ctx_chk("abort") != A_OK) {
        return A_ERROR;
    }
    if (v.type!=A_XTASK && v.type!=A_TASKS) {
        return a_error("invalid abort : expected task");
    }
    ANode* n = (ANode*) v.u.o;
    if (n->dead) {
        return chk_aborted(A_OK);
    }
    // who awaits a task that the `abort` names awakes after all that ends
    // with it, inside the `abort`, as if its body had ended with no value
    if (v.type == A_XTASK) {
        ((ATask*)n)->tell = 2;
    } else {
        for (int i=0; i<n->ndns; i++) {
            ((ATask*)n->dns[i])->tell = 2;
        }
    }
    int from = NENDS;
    a_inc(v);
    ENDING++;
    AStatus st = node_abort(n);
    ENDING--;
    // the ones that are running end when control returns to them
    if (v.type == A_XTASK) {
        ((ATask*)n)->tell = !n->dead;
    } else {
        for (int i=0; i<n->ndns; i++) {
            ATask* t = (ATask*) n->dns[i];
            t->tell = (t->tell==2 && !t->node.dead);
        }
    }
    st = ends_tell(from, st);
    a_dec(v);
    return chk_aborted(st);
}

///////////////////////////////////////////////////////////////////////////////
// EMIT
///////////////////////////////////////////////////////////////////////////////

// Starts the filters of a node or trail that was muted off.
static AStatus filt_start (APatt** fs, int n) {
    AStatus st = A_OK;
    ATrail* aw = AW_TR;
    AW_TR = NULL;
    for (int i=0; i<n && st==A_OK; i++) {
        int done = 0;
        st = patt_start(fs[i], &done);
        a_pay_clear();
    }
    AW_TR = aw;
    return st;
}

// What is muted off only reacts to events that match a filter,
// which then starts again.
static AStatus filt_pass (APatt** fs, int n, AVal evt, int* pass) {
    AStatus st = A_OK;
    *pass = 0;
    for (int i=0; i<n && st==A_OK; i++) {
        int done = 0;
        st = patt_match(fs[i], evt, &done);
        if (st==A_OK && done) {
            *pass = 1;
            patt_stop(fs[i]);
            ATrail* aw = AW_TR;
            AW_TR = NULL;
            st = patt_start(fs[i], &done);
            AW_TR = aw;
        }
        a_pay_clear();
    }
    return st;
}

// An emit that a solo captures: while it traverses the subtree of the
// stage, it only follows the path down to the solo (the trails on
// the path do not awake), and then the whole subtree of the solo. The
// path is a copy: the solo may end in the middle of the emit. A nested
// emit has its own time, so it is not affected.
typedef struct ACap {
    uint32_t time;
    ATrail*  g;
    void**   path;
    int      n;
    int      in;
} ACap;
static ACap CAP = { 0, NULL, NULL, 0, 0 };

// Whether the emit at `time` is captured, outside the solo.
static inline int cap_out (uint32_t time) {
    return CAP.g!=NULL && CAP.time==time && !CAP.in;
}

// Whether the emit at `time` skips a child (a trail or a node). With no
// capture going on, it costs one load and one test.
static int cap_skip_ (uint32_t time, void* p);
static inline int cap_skip (uint32_t time, void* p) {
    return CAP.g!=NULL && cap_skip_(time, p);
}
static int cap_skip_ (uint32_t time, void* p) {
    if (!cap_out(time)) {
        return 0;
    }
    for (int i=0; i<CAP.n; i++) {
        if (CAP.path[i] == p) {
            return 0;
        }
    }
    return 1;
}

// The emit reaches a stage: the most recent of its solos whose
// patterns match the event, if the stage's match too, captures it.
// A stage or solo with no pattern takes every event.
static AStatus solo_pass (ATrailX* x, AVal evt, int* pass) {
    if (x->ngfilt == 0) {
        *pass = 1;
        return A_OK;
    }
    return filt_pass(x->gfilt, x->ngfilt, evt, pass);
}

static AStatus cap_find (ATrail* tr, AVal evt, uint32_t time) {
    ATrailX* x = tr->x;
    int pass = 0;
    AStatus st = solo_pass(x, evt, &pass);
    for (int k=x->gn-1; st==A_OK && pass && k>=0; k--) {
        ATrailX* g = x->gs[k]->x;
        int p = 0;
        st = solo_pass(g, evt, &p);
        if (st==A_OK && p) {
            CAP.time = time;
            CAP.g    = x->gs[k];
            CAP.n    = g->gpn;
            CAP.in   = 0;
            CAP.path = malloc((g->gpn > 0 ? g->gpn : 1) * sizeof(void*));
            memcpy(CAP.path, g->gpath, g->gpn * sizeof(void*));
            break;
        }
    }
    return st;
}

// The event is `:T [b]` for the tag of a `mute on`: `b` mutes.
static int mute_evt (AVal mtag, AVal evt, int* on) {
    if (mtag.type==A_NIL || evt.type!=A_TABLE) {
        return 0;
    }
    AVal tag = a_tag_str(A_TABLE_OF(evt)->hdr.tag);
    AVal b = a_tab_get(A_TABLE_OF(evt), a_int(0));
    if (b.type!=A_BOOLEAN || !a_is_under(tag, mtag)) {
        return 0;
    }
    *on = !b.u.b;
    return 1;
}

// The traversal of an emit is compiled twice, with C (capture) a
// constant: 0 when no solo is registered, so that it pays nothing for
// stage and solo, and 1 otherwise. An emit picks one when it starts.
#define A_INLINE static inline __attribute__((always_inline))
#define EMIT_TRAIL(C) ((C) ? emit_trail1 : emit_trail0)
#define EMIT_NODE(C)  ((C) ? emit_node1  : emit_node0)

// tend: the end of a task awaited by one trail is an emit only along
// the path to it: the nodes from the owner down to its task (ONLY_NS),
// and the trails of its task from the body down to it (ONLY_TS). The
// other trails on the way are traversed, not their tasks. Only the
// traversal at ONLY_TIME: the emits of the reactions go everywhere.

static int only_node (ANode* n) {
    if (ONLY_FRESH != NULL) {
        return !(n->fresh && n->up==ONLY_FRESH);
    }
    for (int i=0; i<ONLY_NN; i++) {
        if (ONLY_NS[i] == n) {
            return 1;
        }
    }
    return 0;
}

static int only_trail (ATask* t, int j) {
    if (t != ONLY_W) {
        return 1;
    }
    for (int i=0; i<ONLY_TN; i++) {
        if (ONLY_TS[i] == j) {
            return 1;
        }
    }
    return 0;
}

// The trail is still there to be muted or unmuted, after a reaction.
static int trail_live (ATask* t, ATrail* tr) {
    return t->trs!=NULL && tr->status!=TR_OFF && !tr->doomed && tr->x!=NULL;
}

static AStatus mute_deliver (ANode* n, ATask* t, ATrail* tr, int b, int C);

// The children of a trail, in the order they started.
A_INLINE AStatus emit_kids (ATask* t, ATrail* tr, uint32_t time, AVal evt,
                            const int C) {
    AStatus st = A_OK;
    if (tr->nkids == 0) {
        // only nested trails, which keep their places
        const ATrailD* ds = t->desc->trails;
        for (int j=ds[tr->idx].kid; j>=0 && st==A_OK; j=ds[j].next) {
            if (C && cap_skip(time, &t->trs[j])) {
                continue;
            }
            if (time==ONLY_TIME && !only_trail(t,j)) {
                continue;
            }
            st = EMIT_TRAIL(C)(t, &t->trs[j], time, evt);
            if (t->trs == NULL) {
                break;
            }
        }
        return st;
    }
    node_trav(&t->node, 1);
    KIt it;
    kit_init(&it, t, tr);
    ATrail* c = NULL;
    ANode*  n = NULL;
    int kind;
    while (st==A_OK && (kind = kit_next(&it,&c,&n))!=0) {
        if (C && cap_skip(time, (kind == 1) ? (void*)c : (void*)n)) {
            continue;
        }
        if (time==ONLY_TIME &&
            ((kind == 1) ? !only_trail(t,c->idx) : !only_node(n))) {
            continue;
        }
        st = (kind == 1) ? EMIT_TRAIL(C)(t, c, time, evt)
                         : EMIT_NODE(C)(n, time, evt);
    }
    node_trav(&t->node, -1);
    return st;
}

// Traverses the subtree of a trail: its children in order, then the
// trail itself at its await.

// A solo and a stage change how the emit goes on below them (C only).
A_INLINE AStatus emit_trail_g (ATask* t, ATrail* tr, uint32_t time, AVal evt,
                               const int C) {
    if (tr->status==TR_OFF || tr->doomed) {
        return A_OK;
    }
    AStatus st = A_OK;
    ACap save;
    if (C) {
        save = CAP;
        if (cap_out(time) && tr==CAP.g) {
            CAP.in = 1;
        } else if (tr->x!=NULL && tr->x->gkind==A_STAGE && tr->x->gn>0 &&
                   !cap_out(time)) {
            st = cap_find(tr, evt, time);
            if (st != A_OK) {
                goto out;
            }
        }
    }
    int pass = 1;
    if (tr->muted) {
        if (time == MUTE_TIME) {
            pass = 0;
        } else {
            st = filt_pass(tr->x->filt, tr->x->nfilt, evt, &pass);
        }
    }

    if (st==A_OK && pass) {
        if (tr->nkids>0 || t->desc->trails[tr->idx].kid>=0) {
            st = emit_kids(t, tr, time, evt, C);
            if (t->trs == NULL) {
                goto out;
            }
        }
        if (st != A_OK) {
            // a child exited
            if (tr->waiting) {
                // leaving a block: replaces the pending exit
                wait_set(tr, st);
                st = A_OK;
            } else if (tr->status == TR_SUSPENDED) {
                // raised at the await of the parent
                EXIT = st;
                LAZY = 1;
                st = trail_resume(t, tr, R_EXIT);
            } else if (tr->status == TR_RUNNING) {
                // the parent is on the C stack
                exit_park(t, tr, st);
                st = A_OK;
            }
        } else if (tr->status==TR_SUSPENDED && !tr->waiting &&
                   tr->time<(EVT_PH ? EVT_T1 : time) &&
                   !(C && cap_out(time))) {
            int done = 0;
            if (tr->root.kind == PK_HEAP) {
                // predicates run in the context of the awaiting trail
                int depth = a_depth;
                ATask*  ptask  = a_cur;
                ATrail* ptrail = a_trl;
                a_cur   = t;
                a_trl   = tr;
                a_depth = tr->adepth;
                if (CTX_ON()) {
                    st = ctx_switch(t, tr->idx);
                }
                if (st == A_OK) {
                    st = patt_match(tr->root.u.p, evt, &done);
                }
                a_cur   = ptask;
                a_trl   = ptrail;
                a_depth = depth;
            } else {
                leaf_match(&tr->root, t, evt, &done);
            }
            if (st != A_OK) {
                EXIT = st;
                LAZY = 1;
                st = trail_resume(t, tr, R_EXIT);
            } else if (done) {
                LAZY = 1;
                st = trail_resume(t, tr, R_EVENT);
            }
        }
    }

    // `mute on`, after the trail has seen the event: a trail
    // muted on receives a zero tick, which awakes `await(true)` and
    // lets its timers report again, then `:mute [false]`; a trail muted
    // receives `:mute [true]` before (atmos#222), only if no other mute
    // covers it (the event of a mute toggles no trail)
    int on;
    if (st==A_OK && time!=MUTE_TIME && !EVT_PH && t->trs!=NULL && tr->x!=NULL &&
        tr->status!=TR_OFF && mute_evt(tr->x->mtag,evt,&on))
    {
        int me = !mute_above_trail(t, tr->idx);
        if (on && tr->muted) {
            tr->muted = 0;
            st = EMIT_TRAIL(C)(t, tr, ++TIME, a_int(0));
            if (st==A_OK && me && trail_live(t,tr) && !tr->muted) {
                st = mute_deliver(NULL, t, tr, 0, C);
            }
        } else if (!on && !tr->muted) {
            if (me) {
                st = mute_deliver(NULL, t, tr, 1, C);
            }
            if (st==A_OK && trail_live(t,tr) && !tr->muted) {
                tr->muted = 1;
                st = filt_start(tr->x->filt, tr->x->nfilt);
            }
        }
    }

out:
    if (C) {
        if (CAP.path != save.path) {
            free(CAP.path);
        }
        CAP = save;
    }
    return st;
}

// Traverses the subtree of a node.
A_INLINE AStatus emit_node_g (ANode* n, uint32_t time, AVal evt, const int C) {
    if (n->dead || n->doomed || (EVT_PH==1 && n==EVT_SKIP)) {
        return A_OK;
    }
    AVal me = a_obj(&n->hdr);
    a_inc(me);

    AStatus st = A_OK;
    // a pool that is a solo or a stage (`solo, tasks()`), as a trail is
    ACap save;
    ATrail* g = NULL;
    if (C && n->hdr.type==A_TASKS) {
        g = ((ATasks*)n)->ctx;
        if (g!=NULL && g->x!=NULL && g->x->gkind!=0) {
            save = CAP;
            if (cap_out(time) && g==CAP.g) {
                CAP.in = 1;
            } else if (g->x->gkind==A_STAGE && g->x->gn>0 && !cap_out(time)) {
                st = cap_find(g, evt, time);
            }
        } else {
            g = NULL;
        }
    }
    int pass = 1;
    if (st==A_OK && n->muted) {
        if (time == MUTE_TIME) {
            pass = 0;
        } else {
            st = filt_pass(n->filt, n->nfilt, evt, &pass);
        }
    }
    if (st==A_OK && pass) {
        if (n->hdr.type == A_XTASK) {
            ATask* t = (ATask*) n;
            if (t->trs != NULL) {
                st = EMIT_TRAIL(C)(t, &t->trs[0], time, evt);
            }
        } else {
            node_trav(n, 1);
            int cnt = n->ndns;
            for (int i=0; i<cnt && st==A_OK; i++) {
                if (C && cap_skip(time, n->dns[i])) {
                    continue;
                }
                if (time==ONLY_TIME && !only_node(n->dns[i])) {
                    continue;
                }
                st = EMIT_NODE(C)(n->dns[i], time, evt);
            }
            node_trav(n, -1);
        }
    }
    if (C && g!=NULL) {
        if (CAP.path != save.path) {
            free(CAP.path);
        }
        CAP = save;
    }

    a_dec(me);
    return st;
}

static AStatus emit_trail0 (ATask* t, ATrail* tr, uint32_t time, AVal evt) {
    return emit_trail_g(t, tr, time, evt, 0);
}
static AStatus emit_trail1 (ATask* t, ATrail* tr, uint32_t time, AVal evt) {
    return emit_trail_g(t, tr, time, evt, 1);
}
static AStatus emit_node0 (ANode* n, uint32_t time, AVal evt) {
    return emit_node_g(n, time, evt, 0);
}
static AStatus emit_node1 (ANode* n, uint32_t time, AVal evt) {
    return emit_node_g(n, time, evt, 1);
}

// An emit starts the traversal with capture only if a solo exists.
static AStatus emit_node (ANode* n, uint32_t time, AVal evt) {
    return EMIT_NODE(NSOLO != 0)(n, time, evt);
}

AStatus a_mute (AVal t, AVal mute, APatt** fs, int n) {
    AStatus st = ctx_chk("mute");
    ANode* x = (ANode*) t.u.o;
    // `mute t(true)` silences, `mute t(false)` gives the events back
    AVal on = a_bool(mute.type==A_BOOLEAN && !mute.u.b);
    if (st != A_OK) {
        // inside enter or leave of a context
    } else if (t.type!=A_XTASK && t.type!=A_TASKS) {
        st = a_error("invalid mute : expected task");
    } else if (mute.type != A_BOOLEAN) {
        st = a_error("invalid mute : expected bool argument");
    } else if (on.u.b && n>0) {
        st = a_error("invalid mute : unexpected pattern");
    } else if (on.u.b && !x->muted) {
        st = a_error("invalid mute : expected muted task");
    } else if (!on.u.b && x->muted) {
        st = a_error("invalid mute : expected unmuted task");
    }
    if (st != A_OK) {
        for (int i=0; i<n; i++) {
            patt_free(fs[i]);
        }
        return st;
    }

    // `:mute [b]` only for a mute that changes whether the task is
    // covered (atmos#222)
    int me = !mute_above_node(x);
    if (on.u.b) {
        // a zero tick awakes `await(true)` and lets the timers report
        node_unmute(x);
        uint32_t otime = EVT_TIME;
        AVal     oval  = EVT_VAL;
        AVal     oat   = EVT_AT;
        int      oph   = EVT_PH;
        int      orn   = EVT_RN;
        EVT_TIME = ++TIME;
        EVT_VAL  = a_int(0);
        EVT_AT   = a_nil();
        EVT_PH   = 0;
        EVT_RN   = 0;
        st = emit_node(x, EVT_TIME, EVT_VAL);
        EVT_TIME = otime;
        EVT_VAL  = oval;
        EVT_AT   = oat;
        EVT_PH   = oph;
        EVT_RN   = orn;
        if (st==A_OK && me && !x->dead && !x->doomed && !x->muted) {
            st = mute_deliver(x, NULL, NULL, 0, NSOLO!=0);
        }
        AStatus st2 = ctx_here();
        return chk_aborted((st == A_OK) ? st2 : st);
    }
    if (me) {
        // before the task is silenced, which then still hears it
        st = mute_deliver(x, NULL, NULL, 1, NSOLO!=0);
        if (st == A_OK) {
            st = ctx_here();
        }
        if (st==A_OK && x->muted && !x->dead && !x->doomed) {
            // a reaction muted it
            st = a_error("invalid mute : expected unmuted task");
        }
        if (st!=A_OK || x->dead || x->doomed) {
            // a reaction ended or aborted it: it is muted all the same,
            // with nothing to silence, for a `mute t(false)` to come
            for (int i=0; i<n; i++) {
                patt_free(fs[i]);
            }
            if (st == A_OK) {
                x->muted = 1;
            }
            return chk_aborted(st);
        }
    }
    x->filt = malloc((n > 0 ? n : 1) * sizeof(APatt*));
    memcpy(x->filt, fs, n * sizeof(APatt*));
    x->nfilt = n;
    x->muted = 1;
    st = filt_start(x->filt, x->nfilt);
    return chk_aborted(st);
}

// Delivers `:mute [b]` to a node `n`, or else to trail `tr` of `t` (inside
// the traversal `C` of an emit), skipping what is muted inside it.
static AStatus mute_deliver (ANode* n, ATask* t, ATrail* tr, int b, int C) {
    AVal e = a_tab();
    A_TABLE_OF(e)->hdr.tag = a_tag_id(a_tagz("mute"));
    a_tab_set(A_TABLE_OF(e), a_int(0), a_bool(b));
    evt_own(e);
    uint32_t otime = EVT_TIME;
    AVal     oval  = EVT_VAL;
    uint32_t omute = MUTE_TIME;
    AVal     oat   = EVT_AT;
    int      oph   = EVT_PH;
    int      orn   = EVT_RN;
    EVT_TIME  = ++TIME;
    EVT_VAL   = e;
    MUTE_TIME = EVT_TIME;
    EVT_AT    = a_nil();
    EVT_PH    = 0;
    EVT_RN    = 0;
    AStatus st = (n != NULL) ? emit_node(n, EVT_TIME, e)
                             : EMIT_TRAIL(C)(t, tr, EVT_TIME, e);
    EVT_TIME  = otime;
    EVT_VAL   = oval;
    MUTE_TIME = omute;
    EVT_AT    = oat;
    EVT_PH    = oph;
    EVT_RN    = orn;
    a_dec(e);
    return st;
}

void a_trail_mute (ATask* t, int i, AVal tag, APatt** fs, int n) {
    ATrail* tr = &t->trs[i];
    if (tr->status == TR_OFF) {
        // the block has already terminated
        for (int j=0; j<n; j++) {
            patt_free(fs[j]);
        }
        return;
    }
    ATrailX* x = trail_x(tr);
    a_cpy(&x->mtag, tag);
    x->filt = malloc((n > 0 ? n : 1) * sizeof(APatt*));
    memcpy(x->filt, fs, n * sizeof(APatt*));
    x->nfilt = n;
}

// The nearest stage above a solo (`me`, or NULL for a check): from
// trail `i` of `t`, or from the node `nd` (as a pool), up the tree. A
// task or a pool may be a stage itself (`stage, spawn`, `stage,
// tasks()`). With `ppath`, also the path down to the solo. NULL: none.
static ATrail* stage_find (ATrail* me, ATask* t, int i, ANode* nd,
                           void*** ppath, int* pk)
{
    int cap = 0;
    int k   = 0;
    void** path = NULL;
    #define SOLO_PUSH(p) do {                                   \
        if (ppath != NULL) {                                    \
            if (k == cap) {                                     \
                cap  = (cap == 0) ? 8 : cap*2;                  \
                path = realloc(path, cap * sizeof(void*));      \
            }                                                   \
            path[k++] = (p);                                    \
        }                                                       \
    } while (0)
    ATrail* up = NULL;
    while (up == NULL) {
        if (nd == NULL) {
            ATrail* tr = &t->trs[i];
            if (tr!=me && tr->x!=NULL && tr->x->gkind==A_STAGE) {
                up = tr;
                break;
            }
            SOLO_PUSH(tr);
            if (i > 0) {
                i = t->desc->trails[i].up;
                continue;
            }
            nd = &t->node;
        }
        SOLO_PUSH(nd);
        i  = nd->trail;
        nd = nd->up;
        if (nd == NULL) {
            free(path);
            return NULL;
        }
        if (nd->hdr.type == A_XTASK) {
            t  = (ATask*) nd;
            nd = NULL;
        } else if (nd->hdr.type == A_TASKS) {
            ATrail* g = ((ATasks*)nd)->ctx;
            if (g!=NULL && g!=me && g->x!=NULL && g->x->gkind==A_STAGE) {
                up = g;
            }
        }
    }
    #undef SOLO_PUSH
    if (ppath != NULL) {
        *ppath = path;
        *pk    = k;
    }
    return up;
}

// A solo registers in the nearest stage above it, with the path down to
// it: from trail `i` of `t` (`me`), or from the pool `from` (`me` is its
// trail).
static AStatus solo_up (ATrail* me, ATask* t, int i, ANode* from) {
    void** path = NULL;
    int k = 0;
    ATrail* up = stage_find(me, t, i, from, &path, &k);
    if (up == NULL) {
        return a_error("invalid solo : expected enclosing stage");
    }
    ATrailX* x = me->x;
    x->gpath = path;
    x->gpn   = k;
    x->gup   = up;
    ATrailX* u = up->x;
    u->gs = realloc(u->gs, (u->gn+1) * sizeof(ATrail*));
    u->gs[u->gn++] = me;
    NSOLO++;
    return A_OK;
}

// solo, spawn T(...): whether a stage is above the task to be created
// in `up` (a pool, or the current task).
static int solo_can (ANode* up) {
    if (up->hdr.type == A_TASKS) {
        ATrail* g = ((ATasks*)up)->ctx;
        if (g!=NULL && g->x!=NULL && g->x->gkind==A_STAGE) {
            return 1;
        }
        return stage_find(NULL, NULL, 0, up, NULL, NULL) != NULL;
    } else if (up->hdr.type==A_XTASK && a_trl!=NULL) {
        return stage_find(NULL, (ATask*)up, a_trl->idx, NULL, NULL, NULL) != NULL;
    }
    return 0;
}

// The kind and the filters of a solo or a stage (takes them over).
static AStatus solo_set (ATrail* me, int kind, APatt** fs, int n) {
    ATrailX* x = trail_x(me);
    x->gkind  = kind;
    x->gfilt  = malloc((n > 0 ? n : 1) * sizeof(APatt*));
    memcpy(x->gfilt, fs, n * sizeof(APatt*));
    x->ngfilt = n;
    return filt_start(x->gfilt, x->ngfilt);
}

// `stage P {...}` and `solo P {...}`, before the block starts. A solo
// takes the nearest stage above it, in the tree of tasks.
AStatus a_trail_solo (ATask* t, int i, int kind, APatt** fs, int n) {
    ATrail* me = &t->trs[i];
    AStatus st = solo_set(me, kind, fs, n);
    if (st!=A_OK || kind==A_STAGE) {
        return st;
    }
    return solo_up(me, t, i, NULL);
}

// solo [<P>], spawn T(...)  stage [<P>], tasks(): the binding waits for
// the task or the pool created next.
static struct {
    int     kind;           // 0: none
    APatt** filt;
    int     nfilt;
} GPEND;

static void solo_pend_clear (void) {
    for (int i=0; i<GPEND.nfilt; i++) {
        patt_free(GPEND.filt[i]);
    }
    free(GPEND.filt);
    GPEND.kind  = 0;
    GPEND.filt  = NULL;
    GPEND.nfilt = 0;
}

AStatus a_solo_bind (int kind, APatt** fs, int n) {
    solo_pend_clear();
    GPEND.kind = kind;
    if (n > 0) {
        GPEND.filt = malloc(n * sizeof(APatt*));
        memcpy(GPEND.filt, fs, n * sizeof(APatt*));
        GPEND.nfilt = n;
    }
    return A_OK;
}

// The task (trail 0 of `t`) or the pool (`from`, whose trail is `me`)
// takes the pending binding.
static AStatus solo_take (ATrail* me, ATask* t, ANode* from) {
    int kind = GPEND.kind;
    AStatus st = solo_set(me, kind, GPEND.filt, GPEND.nfilt);
    free(GPEND.filt);       // the filters themselves are taken over
    GPEND.kind  = 0;
    GPEND.filt  = NULL;
    GPEND.nfilt = 0;
    if (st!=A_OK || kind==A_STAGE) {
        return st;
    }
    return solo_up(me, t, 0, from);
}

static int emit_depth (ANode* n);
static ANode* pin_owner (int d);

// The owner of a place: who holds the task or the pool, beyond a pool
// (the root for none). A native value holds nothing: who awaits at it
// holds its reference, in the block that pins it, of the task that owns
// it (events A8); unpinned, or with that task ended, anywhere.
// A table or bytes, the same (atmos#230): the task whose block holds its
// depth, among the ancestors of who emits, which holds its reference.
// A place that a `set :out` took out of its block, or that a module
// holds, may be awaited anywhere: the root.
static ANode* at_owner (AVal at) {
    if (at.type == A_NATIVE_RESOURCE) {
        ANode* own = A_NATIVE_OF(at)->own;
        return (own!=NULL && !own->dead) ? own : &ROOT.node;
    }
    if (at.type==A_TABLE || at.type==A_BYTES) {
        ANode* own = at.u.o->pinned ? pin_owner((int)at.u.o->depth) : NULL;
        return (own != NULL) ? own : &ROOT.node;
    }
    ANode* n = (ANode*)at.u.o;
    ANode* own = n->up;
    if (own!=NULL && own->hdr.type==A_TASKS) {
        if (own->out) {
            return &ROOT.node;
        }
        own = own->up;
    }
    if (n->out || own==NULL ||
        (own->hdr.type==A_XTASK && ((ATask*)own)->mod))
    {
        return &ROOT.node;
    }
    return own;
}

// Whether a pinned event may reach the subtree of the owner of its place,
// as an emit to it would (see `emit_chk`). Otherwise it reaches only the
// inside of the place.
static int at_reach (ANode* own, AVal evt, AVal at) {
#ifdef ATM_PIN_UNCHECKED
    (void) own; (void) evt; (void) at; return 1;
#endif
    int p = a_pdepth(evt);
    if (p == 0) {
        return 1;
    }
    // who awaits at a native value holds its reference: in its block
    if (at_val(at)) {
        int q = a_pdepth(at);
        if (q>0 && p<=q) {
            return 1;
        }
    }
    if (own == &ROOT.node) {
        return MAIN!=NULL && p<=MAIN->depth;
    }
    if (emit_depth(own) >= p) {
        return 1;
    }
    // the running task or an ancestor, with the event pinned in the
    // outermost block of its body
    if (own->hdr.type==A_XTASK && ((ATask*)own)->depth==p) {
        for (ANode* x=(a_cur!=NULL ? &a_cur->node : NULL); x!=NULL; x=x->up) {
            if (x == own) {
                return 1;
            }
        }
    }
    return 0;
}

// An emit traverses the tree, and then the code that emitted goes on in
// its own contexts. An emit at a place (a value: a task or a pool) then
// traverses the subtree of the owner of the place, for who awaits at it
// (events E12): only when someone awaits at a place.
static AStatus emit_top_at (ANode* n, AVal evt, AVal at) {
    uint32_t otime = EVT_TIME;
    AVal     oval  = EVT_VAL;
    AVal     oat   = EVT_AT;
    int      oph   = EVT_PH;
    uint32_t ot1   = EVT_T1;
    AVal*    ors   = EVT_RS;
    int      orn   = EVT_RN;
    // the rest of the values goes with this emit only
    EVT_RS   = NEXT_RS;
    EVT_RN   = NEXT_RN;
    NEXT_RS  = NULL;
    NEXT_RN  = 0;
    EVT_TIME = ++TIME;
    EVT_VAL  = evt;
    EVT_AT   = a_nil();
    EVT_PH   = 0;
    // a place that ended is not a place
    ANode* own = NULL;
    int live = (at.type == A_NATIVE_RESOURCE) ? !A_NATIVE_OF(at)->closed :
               at_val(at) ? !a_is_dead_i(at) :
               (at.type != A_NIL) && !((ANode*)at.u.o)->dead;
    if (live) {
        a_inc(at);
        own = at_owner(at);
        if (own != &ROOT.node) {
            a_inc(a_obj(&own->hdr));
        }
    }
    // a native value holds nothing: no first traversal; the first one
    // also awakes who awaits at the place inside it
    ANode* oskip = EVT_SKIP;
    EVT_SKIP = NULL;
    EVT_AT   = live ? at : a_nil();
    // `emit @ts`: a task in its first step is not yet in the pool (pool
    // order, A.2); only this traversal skips it
    uint32_t otm = ONLY_TIME;
    ATask*   ow  = ONLY_W;
    ANode*   ofr = ONLY_FRESH;
    int fr = (NFRESH>0 && live && at.type==A_TASKS);
    if (fr) {
        ONLY_TIME  = EVT_TIME;
        ONLY_W     = NULL;
        ONLY_FRESH = (ANode*) at.u.o;
    }
    AStatus st = (n == NULL) ? A_OK : emit_node(n, EVT_TIME, evt);
    if (fr) {
        ONLY_TIME  = otm;
        ONLY_W     = ow;
        ONLY_FRESH = ofr;
    }
    int reach = (own!=NULL && NAT>0 && at_reach(own,evt,at));
    for (int i=0; reach && i<EVT_RN; i++) {
        reach = at_reach(own, EVT_RS[i], at);
    }
    if (st==A_OK && reach) {
        EVT_T1   = EVT_TIME;
        EVT_TIME = ++TIME;
        EVT_AT   = at;
        EVT_PH   = 1;
        EVT_SKIP = n;
        st = emit_node(own, EVT_TIME, evt);
    }
    EVT_SKIP = oskip;
    if (own != NULL) {
        if (own != &ROOT.node) {
            a_dec(a_obj(&own->hdr));
        }
        a_dec(at);
    }
    EVT_TIME = otime;
    EVT_VAL  = oval;
    EVT_AT   = oat;
    EVT_PH   = oph;
    EVT_T1   = ot1;
    EVT_RS   = ors;
    EVT_RN   = orn;
    AStatus st2 = ctx_here();
    return (st == A_OK) ? st2 : st;
}

static AStatus emit_nat (AVal to, AVal evt, AVal* rs, int rn);

static AStatus emit_top (ANode* n, AVal evt) {
    return emit_top_at(n, evt, a_nil());
}

// Target of an emit: :task (default), :parent, :global, a task or
// pool, or a number of levels up.
// `anc`: the target is the running task or an ancestor.

static AStatus emit_to (ANode** ret, AVal to, int* anc) {
    ANode* n = (a_cur != NULL) ? &a_cur->node : &ROOT.node;
    double lvl = 0;
    *anc = 0;

    if (to.type == A_NIL) {
        // no one: `emit @x` with `x` nil
        *ret = NULL;
        return A_OK;
    } else if (at_val(to)) {
        // a native value is a place that holds nothing (events A8), and
        // so are a table and bytes (atmos#230)
        *ret = NULL;
        return at_val_chk(to, "emit");
    } else if (to.type==A_XTASK || to.type==A_TASKS) {
        *ret = (ANode*) to.u.o;
        // the running task or an ancestor, given by value: as by level
        // (`emit @(task) e` is `emit e`)
        for (ANode* x=n; x!=NULL; x=x->up) {
            if (x == *ret) {
                *anc = 1;
                break;
            }
        }
        return A_OK;
    } else if (a_isnum(to)) {
        lvl = a_dbl(to);
    } else if (to.type >> 3 == A_TAG >> 3 && A_TAG_CODE(to)==a_tag_k_task) {
        // no target is the task; `@pub` is its place (events E14)
        return a_error("invalid emit : unexpected :task");
    } else if (to.type >> 3 == A_TAG >> 3 && A_TAG_CODE(to)==a_tag_k_parent) {
        lvl = 1;
    } else if (to.type >> 3 == A_TAG >> 3 && A_TAG_CODE(to)==a_tag_k_global) {
        *ret = &ROOT.node;
        return A_OK;
    } else {
        return a_error("invalid emit : invalid target");
    }

    // pools count
    for (; lvl>0; lvl--) {
        n = n->up;
        if (n == NULL) {
            return a_error("invalid emit : invalid target");
        }
    }
    *ret = n;
    *anc = 1;
    return A_OK;
}

// A tick is split in pieces, each ending at the nearest timer, so
// timers expire in order within a single tick.
static AStatus emit_tick (int64_t us) {
    AStatus st = A_OK;
    int64_t late = CLK_LATE;
    do {
        int64_t d = (CLK_MIN < us) ? CLK_MIN : us;
        us -= d;
        // the timers report again, and so does a `:clock`
        CLK_MIN  = CLK_NONE;
        CLK_TICK = 0;
        CLK_LATE = us;
        st = emit_top(&ROOT.node, a_int((AInt)d));
    } while (st==A_OK && us>0);
    CLK_LATE = late;
    return st;
}

// A tick given as a value: whole units only.
static AStatus emit_tick_v (AVal evt, const char* what) {
    int64_t us;
    AStatus st = a_clk_whole(evt, what, &us);
    if (st != A_OK) {
        return st;
    }
    return emit_tick(us);
}

// Depth of the outermost block of a trail.
static int trail_bdepth (ATask* t, int i) {
    return t->depth + t->desc->trails[i].level;
}

// A pinned event only reaches tasks that live inside its pin block.
//
// Who emits is inside that block, since it holds the value, and it can
// only name a target that is attached to a block around it, since a
// reference to a task or pool is confined to the block that owns it.
// So the two blocks are in the same chain of blocks, that of who
// emits, where depths compare: the target must be attached at the
// depth of the pin block or deeper.
//
// One more case is valid: the running task or an ancestor (a target
// given by `:task`, `:parent`, or a number of levels), with the value
// pinned in the outermost block of its body, which all of its trails
// are inside. And a value pinned in the outermost block of the
// program reaches all tasks.

// Depth of the block that ends a target.
static int emit_depth (ANode* n) {
    if (n->hdr.type==A_XTASK && ((ATask*)n)->pool!=NULL) {
        // a task in a pool follows the pool
        return emit_depth(&((ATask*)n)->pool->node);
    } else if (n->hdr.pinned) {
        return n->hdr.depth;
    } else if (n->hdr.type==A_XTASK && n->up!=NULL &&
               n->up->hdr.type==A_XTASK)
    {
        // an unpinned task ends with the outermost block of the trail
        // that spawned it
        return trail_bdepth((ATask*)n->up, n->trail);
    } else {
        return 0;
    }
}

static AStatus emit_chk (ANode* n, AVal evt, int anc) {
#ifdef ATM_PIN_UNCHECKED
    (void) n; (void) evt; (void) anc; return A_OK;
#endif
    int p = a_pdepth(evt);
    if (p == 0) {
        return A_OK;
    }
    if (n == &ROOT.node) {
        return (MAIN!=NULL && p<=MAIN->depth) ? A_OK : a_err_pinned(evt);
    }
    if (emit_depth(n) >= p) {
        return A_OK;
    }
    if (anc && n->hdr.type==A_XTASK && ((ATask*)n)->depth==p) {
        return A_OK;
    }
    // A pool that only names hold ends with the outermost of them (its
    // ceiling), unless it leaves. An event that it receives is then held
    // as an argument of a spawn: the receivers cannot leave the block of
    // the event (their `mindepth`), nor can the pool (its floor).
    ANode* m = n;
    if (m->hdr.type==A_XTASK && ((ATask*)m)->pool!=NULL) {
        m = &((ATask*)m)->pool->node;
    }
    if (m->hdr.type==A_TASKS && !m->hdr.pinned &&
        m->hdr.ceil!=0 && p<=(int)m->hdr.ceil)
    {
        if (p > (int)m->hdr.depth) {
            m->hdr.depth = p;
            m->hdr.lin   = evt.u.o->lin;
        }
        if (n == m) {
            for (ATask* t=((ATasks*)m)->all; t!=NULL; t=t->znext) {
                if (t->mindepth < p) {
                    t->mindepth = p;
                    t->node.hdr.lin = evt.u.o->lin;
                }
            }
        } else if (((ATask*)n)->mindepth < p) {
            ((ATask*)n)->mindepth = p;
            n->hdr.lin = evt.u.o->lin;
        }
        return A_OK;
    }
    return a_err_pinned(evt);
}

static AStatus emit_vals (AVal to, AVal evt, AVal* rs, int rn);

AStatus a_emit (AVal to, AVal evt) {
    return emit_vals(to, evt, NULL, 0);
}

// The values of the event are on the stack from `base`: the head, which
// the patterns match, and the rest, which go along (multi M1).
AStatus a_emit_n (AVal to, int base) {
    int n = a_top - base;
    AVal evt = (n > 0) ? a_stk[base] : a_nil();
    int rn = (n > 1) ? n-1 : 0;
    AVal fix[4];
    AVal* rs = (rn <= 4) ? fix : malloc(rn * sizeof(AVal));
    for (int i=0; i<rn; i++) {
        rs[i] = a_stk[base+1+i];
        a_inc(rs[i]);
    }
    AStatus st = emit_vals(to, evt, rs, rn);
    for (int i=0; i<rn; i++) {
        a_dec(rs[i]);
    }
    if (rs != fix) {
        free(rs);
    }
    return st;
}

static AStatus emit_nat (AVal to, AVal evt, AVal* rs, int rn);

static AStatus emit_vals (AVal to, AVal evt, AVal* rs, int rn) {
    ANode* n = NULL;
    int anc = 0;
#ifdef ATM_THREAD
    // a function that a lock calls: tasks would run inside the lock, and
    // the event could take a value of the box out of it (atmos-threads#3)
    if (a_shr_held) {
        return a_error("invalid lock : unexpected emit");
    }
    // a thread has no tasks: an emit there would reach nobody (#1)
    if (a_thr != NULL) {
        return a_error("invalid emit : unexpected thread");
    }
#endif
    AStatus st = ctx_chk("emit");
    if (st != A_OK) {
        return st;
    }
    st = emit_to(&n, to, &anc);
    if (st != A_OK) {
        return st;
    }
    if (at_val(to)) {
        return chk_aborted(emit_nat(to, evt, rs, rn));
    }
    if (n == NULL) {
        return A_OK;
    }
    if (a_isnum(evt)) {
        // time passes for the whole program
        if (n != &ROOT.node) {
            return a_error("invalid emit : expected global");
        }
        // the values after a time are ignored: time gives results of its
        // own (multi M7)
        return chk_aborted(emit_tick_v(evt, "emit"));
    }
    // the rest follows the rules of the event itself (multi)
    if (emit_chk(n,evt,anc) != A_OK) {
        return A_ERROR;
    }
    for (int i=0; i<rn; i++) {
        if (emit_chk(n,rs[i],anc) != A_OK) {
            return A_ERROR;
        }
    }
    evt_own(evt);
    for (int i=0; i<rn; i++) {
        evt_own(rs[i]);
    }
    // a value is a place: who awaits at it also sees the event (events
    // E12, E16); a tag or a number is a reach
    AVal at = (to.type==A_XTASK || to.type==A_TASKS) ? to : a_nil();
    NEXT_RS = rs;
    NEXT_RN = rn;
    return chk_aborted(emit_top_at(n, evt, at));
}

// An event at a native value (events A8): only who awaits at it, in the
// whole program. A pinned event may not leave the block of the value,
// whose reference who awaits holds.
static AStatus nat_chk (AVal to, AVal v) {
#ifndef ATM_PIN_UNCHECKED
    int p = a_pdepth(v);
    int q = a_pdepth(to);
    if (p>0 && !(q>0 && p<=q) && emit_chk(&ROOT.node,v,0)!=A_OK) {
        return A_ERROR;
    }
#endif
    (void) to; (void) v;
    return A_OK;
}

static AStatus emit_nat (AVal to, AVal evt, AVal* rs, int rn) {
    if (a_isnum(evt)) {
        return a_error("invalid emit : expected global");
    }
    if (nat_chk(to, evt) != A_OK) {
        return A_ERROR;
    }
    for (int i=0; i<rn; i++) {
        if (nat_chk(to, rs[i]) != A_OK) {
            return A_ERROR;
        }
    }
    evt_own(evt);
    for (int i=0; i<rn; i++) {
        evt_own(rs[i]);
    }
    NEXT_RS = rs;
    NEXT_RN = rn;
    return emit_top_at(NULL, evt, to);
}

double a_clock_next (void) {
    if (CLK_TICK) {
        return (CLK_MIN < 1) ? (double)CLK_MIN : 1;
    }
    return (CLK_MIN < CLK_NONE) ? (double)CLK_MIN : -1;
}

///////////////////////////////////////////////////////////////////////////////
// SPAWN
///////////////////////////////////////////////////////////////////////////////

int a_tasks_len (ATasks* ts) {
    int n = 0;
    for (int i=0; i<ts->node.ndns; i++) {
        n += !ts->node.dns[i]->dead && !ts->node.dns[i]->fresh;
    }
    return n;
}

// The tasks that count in the limit: also the ones in their first step.
static int pool_count (ATasks* ts) {
    int n = 0;
    for (int i=0; i<ts->node.ndns; i++) {
        n += !ts->node.dns[i]->dead;
    }
    return n;
}

ATask* a_tasks_next (ATasks* ts, int* pos) {
    while (*pos < ts->node.ndns) {
        ANode* n = ts->node.dns[(*pos)++];
        if (!n->dead && !n->fresh) {
            return (ATask*) n;
        }
    }
    return NULL;
}

ATask* a_tasks_iter (ATasks* ts, int64_t* pos) {
    ANode** dns = ts->node.dns;
    if (ts->unsorted) {
        // traversed meanwhile: the live one with the least `ord` from
        // `pos`
        ANode* m = NULL;
        for (int i=0; i<ts->node.ndns; i++) {
            ANode* x = dns[i];
            if (!x->dead && !x->fresh && x->ord>=*pos &&
                (m==NULL || x->ord<m->ord))
            {
                m = x;
            }
        }
        *pos = (m != NULL) ? m->ord+1 : INT64_MAX;
        return (ATask*) m;
    }
    // the children are in the order of `ord`: first one from `pos`
    int lo = 0;
    int hi = ts->node.ndns;
    while (lo < hi) {
        int mid = lo + (hi-lo)/2;
        if (dns[mid]->ord < *pos) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    for (; lo<ts->node.ndns; lo++) {
        if (!dns[lo]->dead && !dns[lo]->fresh) {
            *pos = dns[lo]->ord + 1;
            return (ATask*) dns[lo];
        }
    }
    *pos = INT64_MAX;
    return NULL;
}

AStatus a_tasks_sort (AVal v, AVal f) {
    if (a_is_dead(v)) {
        return a_err_fin(v);
    }
    ATasks* ts = A_TASKS_OF(v);
    if (f.type == A_NIL) {
        f = ts->f;
    }
    if (f.type == A_NIL) {
        // `\{false}`: the pool as it is
        return A_OK;
    }
    a_inc(v);
    a_inc(f);
    node_trav(&ts->node, 1);
    int n;
    ANode** v0 = pool_list(ts, NULL, &n);
    ANode** v1 = malloc((n+1) * sizeof(ANode*));
    for (int i=0; i<n; i++) {
        a_inc(a_obj(&v0[i]->hdr));
    }
    // each one, in the current order, goes before the first one placed
    // for which `f(new, old)` is true
    AStatus st = A_OK;
    int k = 0;
    for (int i=0; i<n && st==A_OK; i++) {
        int at = k;
        for (int j=0; j<k; j++) {
            int yes = 0;
            st = pool_before(f, v0[i], v1[j], &yes);
            if (st!=A_OK || yes) {
                at = j;
                break;
            }
        }
        if (st == A_OK) {
            memmove(&v1[at+1], &v1[at], (k-at) * sizeof(ANode*));
            v1[at] = v0[i];
            k++;
        }
    }
    if (st == A_OK) {
        // the others (dead, or spawned meanwhile) after them, in their
        // order
        int m = ts->node.ndns;
        ANode** w = malloc((m+1) * sizeof(ANode*));
        memcpy(w, ts->node.dns, m * sizeof(ANode*));
        qsort(w, m, sizeof(ANode*), ord_cmp);
        int64_t o = ORD0;
        for (int i=0; i<k; i++) {
            if (v1[i]->up == &ts->node) {
                v1[i]->ord = -1;
            }
        }
        for (int i=0; i<m; i++) {
            if (w[i]->ord != -1) {
                w[i]->ord = 0;
            }
        }
        for (int i=0; i<k; i++) {
            if (v1[i]->up == &ts->node) {
                v1[i]->ord = o;
                o += ORD_GAP;
            }
        }
        for (int i=0; i<m; i++) {
            if (w[i]->ord == 0) {
                w[i]->ord = o;
                o += ORD_GAP;
            }
        }
        free(w);
        ts->lo = ORD0;
        ts->hi = o - ORD_GAP;
        ts->last = ts->hi;
        ts->unsorted = 1;
        ts->node.dirty = 1;
    }
    for (int i=0; i<n; i++) {
        a_dec(a_obj(&v0[i]->hdr));
    }
    free(v0);
    free(v1);
    node_trav(&ts->node, -1);
    a_dec(f);
    a_dec(v);
    return st;
}

AVal a_tasks_tab (AVal ts) {
    AVal t = a_tab();
    int pos = 0;
    ATask* x;
    while ((x = a_tasks_next(A_TASKS_OF(ts), &pos)) != NULL) {
        a_tab_set(A_TABLE_OF(t), a_int(A_TABLE_OF(t)->an), a_obj(&x->node.hdr));
    }
    return t;
}

A_TLS uint32_t a_spawn_tg = 0;

// New task under `up`, with the arguments at `[base,a_top)`, and the tag
// `tg` (0: that of its prototype).
static ATask* task_new (AFunc* f, ANode* up, int base, uint32_t tg) {
    const AProto* p = f->task;
    ATask* t = calloc(1, sizeof(ATask));
    node_init(&t->node, A_XTASK);
    t->desc  = p;
    t->proto = f;
    a_inc(a_obj(&f->hdr));
    // born with the tag of its prototype (atmos-lang#180), or the one of
    // the spawn (atmos#216)
    t->node.hdr.tag = (tg != 0) ? tg : f->hdr.tag;
    t->frame = calloc(1, sizeof(AFrame) + p->ntrails*sizeof(ATrail) +
        p->nslots*sizeof(AVal));
    t->frame->task = t;
    t->frame->n    = p->nslots;
    t->frame->nt   = p->ntrails;
    t->trs = t->frame->trs;
    t->L   = (AVal*) (t->trs + p->ntrails);
    for (int i=0; i<p->ntrails; i++) {
        t->trs[i].idx = i;
        root_nil(&t->trs[i].root);
    }
    // memory set to zero is no value (atmos-tag#16)
    a_nils(t->L, p->nslots);
    t->fields = a_nil();
    t->ret    = a_nil();
    t->status = T_RUNNING;
    // a block: `pub` inside it is the task of the spawn (option B)
    if (p->own) {
        t->owner = a_pub_task();
        if (t->owner != NULL) {
            a_inc(a_obj(&t->owner->node.hdr));
        }
    }
    // a task is confined like its prototype, if it is a closure
    t->mindepth = a_pdepth(a_obj(&f->hdr));
    // the line of what confines it, for the message of an escape
    t->node.hdr.lin = f->hdr.lin;

    // parameters, then a table with the extra arguments
    int argc = a_top - base;
    for (int i=0; i<p->npar && i<argc; i++) {
        a_cpy(&t->L[i], a_stk[base+i]);
    }
    if (p->dots) {
        // the extra arguments wait in a table
        int n = (argc > p->npar) ? argc-p->npar : 0;
        t->L[p->npar] = a_tab();
        for (int i=0; i<n; i++) {
            a_pushc(a_stk[base+p->npar+i]);
        }
        a_args_pack(t->L[p->npar], n);
    }
    // a task that receives pinned arguments cannot leave their blocks
    for (int i=0; i<argc; i++) {
        int d = a_pdepth(a_stk[base+i]);
        if (d > t->mindepth) {
            t->mindepth = d;
            t->node.hdr.lin = a_stk[base+i].u.o->lin;
        }
    }
    a_settop(base);

    node_add(up, &t->node);
    return t;
}

// The task being spawned is pinned by its block from birth.
static int SPAWN_PIN = 0;

static int SPAWN_DEPTH = 0;

// A thread has no tasks (#1), and a lock runs none: also in a function
// that they call. Tested before any state of the program is touched.
#ifdef ATM_THREAD
#define SPAWN_NO(base)                                              \
    if (a_thr!=NULL || a_shr_held) {                                \
        a_spawn_tg = 0;                                             \
        a_settop(base);                                             \
        return a_error("invalid spawn : unexpected %s",             \
            (a_thr != NULL) ? "thread" : "lock");                   \
    }
#else
#define SPAWN_NO(base)
#endif

AStatus a_spawn_pin (AVal* dst, AVal proto, int base) {
    SPAWN_NO(base)
    SPAWN_PIN = 1;
    AStatus st = a_spawn(dst, proto, a_nil(), base);
    SPAWN_PIN = 0;
    return st;
}

// The body of a module (`import`): pinned to the block of the import,
// and as deep as the main chunk, since its top-level names are those of
// the program and it only ends with it.
static int SPAWN_MOD = 0;

AStatus a_spawn_mod (AVal* dst, AVal proto, int base) {
    SPAWN_NO(base)
    SPAWN_PIN = 1;
    SPAWN_MOD = 1;
    AStatus st = a_spawn(dst, proto, a_nil(), base);
    SPAWN_PIN = 0;
    SPAWN_MOD = 0;
    return st;
}

AStatus a_spawn_in (AVal* dst, AVal proto, int base, AVal h) {
    SPAWN_NO(base)
    if (h.type==A_TABLE && h.u.o->pinned) {
        SPAWN_PIN   = 2;
        SPAWN_DEPTH = h.u.o->depth;
    }
    AStatus st = a_spawn(dst, proto, a_nil(), base);
    SPAWN_PIN = 0;
    return st;
}

AStatus a_spawn_pool (AVal pool) {
    if (pool.type == A_NIL) {
        return a_error("invalid spawn : expected tasks pool : got nil");
    }
    return A_OK;
}

static AStatus spawn_ (AVal* dst, AVal proto, AVal pool, int base) {
    uint32_t tg = a_spawn_tg;
    a_spawn_tg = 0;
    if (ctx_chk("spawn") != A_OK) {
        a_settop(base);
        return A_ERROR;
    }
    if (NEST >= A_NEST_MAX) {
        a_settop(base);
        return a_error("stack overflow");
    }
    // a task with clauses: the one chosen by the arguments
    if (proto.type == A_FUNCTION) {
        AStatus st = a_clause_pick(proto, a_top-base, &a_stk[base], &proto);
        if (st != A_OK) {
            a_settop(base);
            return st;
        }
    }
    if (proto.type != A_TASK) {
        a_settop(base);
        return a_error("invalid spawn : expected task prototype");
    }

    if (a_is_fin(proto)) {
        a_settop(base);
        return a_err_fin(proto);
    }
    ANode* up = (a_cur != NULL) ? &a_cur->node : &ROOT.node;
    if (pool.type == A_TASKS) {
        ATasks* ts = A_TASKS_OF(pool);
        // a pool that its block ended takes no more tasks
        if (ts->node.dead || pool.u.o->pinned==3) {
            a_settop(base);
            return a_err_fin(pool);
        }
        up = &ts->node;
        // the task lives as long as the pool: so must its prototype
        // and its arguments
        AObj* po = pool.u.o;
        // a block is part of its owner: the pool must be inside the owner,
        // to end with it (the author, 2026-12-27)
        AVal own = a_nil();
        if (A_FUNCTION_OF(proto)->task->own && a_pub_task()!=NULL) {
            ANode* o = &a_pub_task()->node;
            ANode* n = &ts->node;
            while (n!=NULL && n!=o) {
                n = n->up;
            }
            if (n == NULL) {
                a_settop(base);
                return a_error("invalid spawn : the pool is outside the task "
                    "of the block; use a named task");
            }
            own = a_obj(&o->hdr);
        }
        if (po->pinned) {
            if (a_chk_store(proto, po->depth) != A_OK) {
                a_settop(base);
                return A_ERROR;
            }
            for (int i=base; i<a_top; i++) {
                if (a_chk_store(a_stk[i], po->depth) != A_OK) {
                    a_settop(base);
                    return A_ERROR;
                }
            }
        } else {
            // An unpinned pool takes its floor from what its tasks
            // hold, as a constructor from its fields, up to the block
            // of the names that hold it (its ceiling), where it is
            // checked.
            AVal x;
            for (int i=base-2; i<a_top; i++) {
                x = (i >= base) ? a_stk[i] : (i == base-1) ? proto : own;
                if (x.type == A_NIL) {
                    continue;
                }
                int p = a_pdepth(x);
                if (po->ceil!=0 && p>po->ceil) {
                    a_err_pinned(x);
                    a_settop(base);
                    return A_ERROR;
                }
                if (p > (int)po->depth) {
                    po->depth = p;
                    po->lin   = x.u.o->lin;
                }
            }
        }
        if (ts->max>=0 && pool_count(ts)>=ts->max) {
            a_settop(base);
            a_clr(dst);
            return A_OK;
        }
    } else if (pool.type != A_NIL) {
        a_settop(base);
        return a_error("invalid spawn : expected tasks pool");
    }

    if (GPEND.kind==A_SOLO && !solo_can(up)) {
        // checked before the task exists
        a_settop(base);
        return a_error("invalid solo : expected enclosing stage");
    }
    ATask* t = task_new(A_FUNCTION_OF(proto), up, base, tg);
    if (a_trl!=NULL && t->mindepth>a_trl->conf) {
        a_trl->conf = t->mindepth;
    }
    // the body is one deeper than the block the task is attached to
    t->depth = a_depth + 1;
    if (SPAWN_MOD) {
        t->depth = MAIN->depth;
        t->mod   = 1;
        SPAWN_MOD = 0;
    }
    if (SPAWN_PIN == 1) {
        // pinned from birth, in the block of the spawn
        t->node.hdr.pinned = 1;
        t->node.hdr.depth  = a_depth;
        t->node.hdr.lin    = a_lin;
    } else if (SPAWN_PIN == 2) {
        // pinned from birth with the table that will hold it, whose
        // block aborts it
        t->node.hdr.pinned = 2;
        t->node.hdr.depth  = SPAWN_DEPTH;
        t->node.hdr.lin    = a_lin;
        if (a_trl!=NULL && a_trl->conf<SPAWN_DEPTH) {
            a_trl->conf = SPAWN_DEPTH;
        }
    }
    SPAWN_PIN = 0;
    // a task in a pool is owned by the pool
    if (pool.type == A_TASKS) {
        t->node.hdr.pinned = 1;
        t->node.hdr.depth  = pool.u.o->depth;
        t->pool = A_TASKS_OF(pool);
        t->znext = t->pool->all;
        if (t->znext != NULL) {
            t->znext->zprev = t;
        }
        t->pool->all = t;
        if (pool.u.o->pinned) {
            t->depth = pool.u.o->depth + 1;
        }
    }
    a_cpy(dst, a_obj(&t->node.hdr));
    if (PEND.on) {
        // context X, spawn T(...): the task lives in the context
        AStatus st = ctx_pend_take(&t->trs[0]);
        if (st != A_OK) {
            return st;
        }
    }
    if (GPEND.kind != 0) {
        // solo, spawn T(...)  stage, spawn T(...): the task itself
        AStatus st = solo_take(&t->trs[0], t, NULL);
        if (st != A_OK) {
            return st;
        }
    }
    if (t->pool == NULL) {
        return chk_aborted(trail_resume(t, &t->trs[0], R_START));
    }
    // a task enters its pool when its first step ends, at the place that
    // `f` gives, so that `f` sees it initialized; one that ends in it
    // never enters (the author, A.2)
    AVal me = a_obj(&t->node.hdr);
    a_inc(me);
    t->node.fresh = 1;
    NFRESH++;
    AStatus st = chk_aborted(trail_resume(t, &t->trs[0], R_START));
    NFRESH--;
    t->node.fresh = 0;
    if (st==A_OK && !t->node.dead && t->pool!=NULL &&
        t->node.up==&t->pool->node)
    {
        st = pool_place(t->pool, t);
    }
    a_dec(me);
    return st;
}

AStatus a_spawn (AVal* dst, AVal proto, AVal pool, int base) {
    SPAWN_NO(base)
    AStatus st = spawn_(dst, proto, pool, base);
    ctx_pend_clear();
    solo_pend_clear();
    return st;
}

AStatus a_trail_spawn (ATask* t, int i) {
    ATrail* tr = &t->trs[i];
    tr->rank = t->node.ndns;
    tr->conf = 0;
    if (tr->go) {
        // a goto chose where it starts (atmos-goto)
        tr->go = 0;
    } else {
        tr->pc = 0;
    }
    tr->lab = 0;
    return chk_aborted(trail_resume(t, tr, R_START));
}

///////////////////////////////////////////////////////////////////////////////
// GOTO (atmos-goto)
///////////////////////////////////////////////////////////////////////////////

static AStatus goto_unknown (const ALabelD* ls, int nls, AStr* s) {
    for (int i=0; i<nls; i++) {
        if (goto_is(&ls[i], s)) {
            return a_error("invalid goto : ::%s:: is out of reach", ls[i].name);
        }
    }
    return a_error("invalid goto : unknown label %.*s", (int)s->len, s->s);
}

// The elements of the level of label `x`, from the path `v` (atmos#231
// G11).
static AStatus goto_down (const ALabelD* ls, int nls, int x, AVal v,
                          int16_t* pcs)
{
    AVal es;
    path_head(v, &es);
    if (es.type == A_NIL) {
        return A_OK;
    }
    const ALabelD* l = &ls[x];
    if (es.type != A_TABLE) {
        return a_error("invalid goto : expected a table of elements");
    }
    if (l->n == 0) {
        return a_error("invalid goto : unexpected elements for ::%s::",
            l->name);
    }
    ATab* t = A_TABLE_OF(es);
    if (t->an!=(uint32_t)l->n || t->elive!=0) {
        return a_error("invalid goto : ::%s:: expects %d element%s", l->name,
            l->n, (l->n == 1) ? "" : "s");
    }
    for (int k=0; k<l->n; k++) {
        AVal e = t->arr[k];
        if (e.type==A_BOOLEAN && e.u.b) {
            continue;
        }
        AVal ee;
        AStr* s = path_head(e, &ee);
        if (s == NULL) {
            return a_error("invalid goto : expected a goto tag or true");
        }
        int j = -1;
        for (int i=0; i<nls; i++) {
            if (ls[i].up==x && ls[i].elem==k && goto_is(&ls[i],s)) {
                j = i;
                break;
            }
        }
        if (j < 0) {
            return a_error("invalid goto : unknown label %.*s",
                (int)s->len, s->s);
        }
        if (!ls[j].enter) {
            return a_error("invalid goto : ::%s:: is out of reach",
                ls[j].name);
        }
        // the deepest label of a trail is where it goes
        pcs[ls[j].trail] = ls[j].pc;
        AStatus st = goto_down(ls, nls, j, e, pcs);
        if (st != A_OK) {
            return st;
        }
    }
    return A_OK;
}

AStatus a_goto (ATask* t, AVal v, const ALabelD* ls, int nls,
                const int16_t* reach)
{
    if (v.type == A_NIL) {
        return A_OK;
    }
    AVal es;
    AStr* s = path_head(v, &es);
    if (s == NULL) {
        return a_error("invalid goto : expected a goto tag");
    }
    int x = -1;
    for (int i=0; reach[i]>=0; i++) {
        if (goto_is(&ls[reach[i]], s)) {
            x = reach[i];
            break;
        }
    }
    if (x < 0) {
        return goto_unknown(ls, nls, s);
    }
    int ntrs = (t == NULL) ? 1 : t->desc->ntrails;
    int16_t* pcs = malloc(ntrs * sizeof(int16_t));
    for (int i=0; i<ntrs; i++) {
        pcs[i] = 0;
    }
    pcs[ls[x].trail] = ls[x].pc;
    AStatus st = goto_down(ls, nls, x, v, pcs);
    if (st != A_OK) {
        free(pcs);
        return st;
    }
    // the payload: the block, the resumption point of the trail that
    // lands, and the other trails with theirs
    a_pay_clear();
    a_pay_add(a_int(ls[x].blk));
    a_pay_add(a_int(pcs[ls[x].trail]));
    for (int i=0; i<ntrs; i++) {
        if (i!=ls[x].trail && pcs[i]!=0) {
            a_pay_add(a_int(i));
            a_pay_add(a_int(pcs[i]));
        }
    }
    free(pcs);
    return A_GOTO;
}

// The path of the elements of label `l`, if the trails of its statement
// are running; its goto tag alone otherwise (atmos#231 G11).
static AVal path_lab (ATask* t, int l, AVal sub) {
    const ALabelD* ls = t->desc->labels;
    AVal tg = a_gtagz(ls[l].name);
    AVal es = a_nil();
    if (sub.type != A_NIL) {
        es = a_tab();
        a_tab_set(A_TABLE_OF(es), a_int(0), sub);
        a_dec(sub);
    } else if (ls[l].kid >= 0) {
        int on = 0;
        for (int k=0; k<ls[l].n; k++) {
            on = on || (t->trs[ls[l].kid+k].status != TR_OFF);
        }
        if (on) {
            es = a_tab();
            for (int k=0; k<ls[l].n; k++) {
                AVal e = path_trail(t, ls[l].kid + k);
                a_tab_set(A_TABLE_OF(es), a_int(k),
                    (e.type == A_NIL) ? a_bool(1) : e);
                a_dec(e);
            }
        }
    }
    if (es.type == A_NIL) {
        return tg;
    }
    AVal v = a_tab();
    a_tab_set(A_TABLE_OF(v), a_int(0), tg);
    a_tab_set(A_TABLE_OF(v), a_int(1), es);
    a_dec(tg);
    a_dec(es);
    return v;
}

// The path of trail `i`, from its last label up to the label of the
// statement that started it (or the body): nil if none.
static AVal path_trail (ATask* t, int i) {
    const ALabelD* ls = t->desc->labels;
    // negative: the statement after that label ended (see `lab_pos`)
    int l = abs(t->trs[i].lab) - 1;
    while (l>=0 && ls[l].esc>=0) {
        // in the body of a loop with names: the label before the loop
        l = ls[l].esc;
    }
    if (l < 0) {
        return a_nil();
    }
    // the labels from it up to the top of the trail
    int n = 0;
    int cs[64];
    for (int x=l; x>=0 && ls[x].trail==i && n<64; x=ls[x].up) {
        cs[n++] = x;
    }
    // a label that may not be entered ends the path at the level above
    // it: that level runs again from its start
    int lo = 0;
    for (int j=n-1; j>=0; j--) {
        int top = (j == n-1);
        if (!PATH_NOW && !ls[cs[j]].enter && !(top && ls[cs[j]].up<0)) {
            if (top) {
                return a_nil();         // the trail starts again
            }
            lo = j + 1;
            break;
        }
    }
    AVal v = a_nil();
    for (int j=lo; j<n; j++) {
        v = path_lab(t, cs[j], v);
    }
    return v;
}

// The state of a task, read from the resume stack (atmos, 2026-12-20):
// 0 running (a trail of the task runs the current code), 1 stacked (a
// trail of the task resumed what runs now, and waits for it to return),
// 2 awaiting, 3 done. Any trail counts, not only the first.
int a_task_state (ATask* t) {
    if (t->status==T_DONE || t->node.dead) {
        return 3;
    }
    if (a_cur == t) {
        return 0;
    }
    for (RFrame* rf=RSTK; rf!=NULL; rf=rf->up) {
        if (rf->from!=NULL && A_TRAIL_TASK(rf->from)==t) {
            return 1;
        }
    }
    return 2;
}

int a_task_cut (ATask* t) {
    return t->cut;
}

// Whether a mute covers the task: on the task, its pool, an enclosing
// task, or a `mute on` block above it.
int a_task_muted (ATask* t) {
    return t->node.muted || mute_above_node(&t->node);
}

AStatus a_task_path (AVal v, AVal* out) {
    if (v.type != A_XTASK) {
        return a_error("invalid path : expected task : got %s",
            a_typename(v));
    }
    ATask* t = A_TASK_OF(v);
    if (t->status==T_DONE || t->node.dead) {
        // the end of a task is its last label (atmos-goto D29)
        *out = a_gtagz("done");
        return A_OK;
    }
    if (t->trs==NULL || t->desc->nlabels==0) {
        *out = a_nil();
        return A_OK;
    }
    if (path_cut(t)) {
        return a_error("invalid path : incomplete path");
    }
    *out = path_trail(t, 0);
    return A_OK;
}

AStatus a_label (ATask* t, ATrail* tr, int lab) {
    tr->lab = lab;
    // who awaits at a label of the body of a task (events P4), and at a
    // path through it (P5): only when someone awaits at a place
    const ALabelD* ld = &t->desc->labels[lab-1];
    if (NAT==0 || INCTX>0) {
        return A_OK;
    }
    AVal at = a_obj(&t->node.hdr);
    ANode* own = at_owner(at);
    AVal evt = a_gtagz(ld->name);
    uint32_t otime = EVT_TIME;
    AVal     oval  = EVT_VAL;
    AVal     oat   = EVT_AT;
    int      oph   = EVT_PH;
    uint32_t ot1   = EVT_T1;
    ATask*   olt   = LAB_T;
    int      oll   = LAB_L;
    LAB_T = t;
    LAB_L = lab - 1;
    a_inc(at);
    if (own != &ROOT.node) {
        a_inc(a_obj(&own->hdr));
    }
    int      orn   = EVT_RN;
    EVT_TIME = ++TIME;
    EVT_T1   = EVT_TIME;
    EVT_VAL  = evt;
    EVT_AT   = at;
    EVT_PH   = 2;
    EVT_RN   = 0;
    AStatus st = emit_node(own, EVT_TIME, evt);
    EVT_TIME = otime;
    EVT_VAL  = oval;
    EVT_AT   = oat;
    EVT_PH   = oph;
    EVT_RN   = orn;
    EVT_T1   = ot1;
    LAB_T    = olt;
    LAB_L    = oll;
    if (own != &ROOT.node) {
        a_dec(a_obj(&own->hdr));
    }
    a_dec(at);
    a_dec(evt);
    AStatus st2 = ctx_here();
    return chk_aborted((st == A_OK) ? st2 : st);
}

int a_goto_is (int blk) {
    return a_pay_n>=2 && a_pay[0].type==A_NUMBER_INTEGER && a_pay[0].u.i==blk;
}

int a_goto_land (ATask* t) {
    int pc = (int) a_pay[1].u.i;
    for (int i=2; i+1<a_pay_n; i+=2) {
        ATrail* tr = &t->trs[a_pay[i].u.i];
        tr->pc = (int32_t) a_pay[i+1].u.i;
        tr->go = 1;
    }
    a_pay_clear();
    return pc;
}

AStatus a_tasks (AVal* dst, AVal max, AVal f) {
#ifdef ATM_THREAD
    if (a_thr!=NULL || a_shr_held) {
        return a_error("invalid tasks : unexpected %s",
            (a_thr != NULL) ? "thread" : "lock");
    }
#endif
    if (max.type!=A_NIL && !a_isnum(max)) {
        ctx_pend_clear();
        solo_pend_clear();
        return a_error("invalid tasks limit : expected number");
    }
    if (f.type!=A_NIL && f.type!=A_FUNCTION) {
        ctx_pend_clear();
        solo_pend_clear();
        return a_error("invalid tasks order : expected function : got %s",
            a_typename(f));
    }
    ATasks* ts = calloc(1, sizeof(ATasks));
    node_init(&ts->node, A_TASKS);
    ts->max = a_isnum(max) ? (int)a_dbl(max) : -1;
    a_cpy(&ts->f, f);
    node_add((a_cur != NULL) ? &a_cur->node : &ROOT.node, &ts->node);
    a_cpy(dst, a_obj(&ts->node.hdr));
    if (PEND.on || GPEND.kind!=0) {
        // a trail that stands for the pool in the chains
        ts->ctx = calloc(1, sizeof(ATrail));
        root_nil(&ts->ctx->root);
        ts->ctx->status = TR_SUSPENDED;
    }
    AStatus st = A_OK;
    if (PEND.on) {
        // context X, tasks()
        st = ctx_pend_take(ts->ctx);
    }
    if (st==A_OK && GPEND.kind!=0) {
        // solo, tasks()  stage, tasks(): the pool as a whole, even empty
        st = solo_take(ts->ctx, NULL, &ts->node);
    }
    solo_pend_clear();
    return st;
}

///////////////////////////////////////////////////////////////////////////////
// AWAIT
///////////////////////////////////////////////////////////////////////////////

// The await was satisfied at once, or failed: the results must
// survive the abort of the tasks that the pattern spawned.
static void root_drop (ARoot* r) {
    APay pay;
    a_pay_save(&pay);
    root_free(r);
    a_pay_restore(&pay);
}

AStatus a_await (ATrail* tr, APatt* p) {
    PT_AN = 0;
    PT_REUSE = 0;
    ARoot r;
    memset(&r, 0, sizeof(r));
    root_nil(&r);
    r.kind = PK_HEAP;
    r.u.p  = p;
    if (tr->aborted) {
        root_free(&r);
        return A_ABORT;
    }
    tr->time   = TIME;
    tr->adepth = a_depth;
    int done = 0;
    ATrail* aw = AW_TR;
    AW_TR = tr;
    AStatus st = patt_start(p, &done);
    AW_TR = aw;
    st = chk_aborted(st);
    if (st!=A_OK || done) {
        root_drop(&r);
        return st;
    }
    if (p->r.kind < PK_HEAP) {
        // a single leaf moves into the trail
        r = p->r;
        p->r.aw = 0;
        a_dec(p->args);
        if (!p->inl) {
            free(p);
        }
    }
    tr->root = r;
    return A_AWAIT;
}

// Awaits on a leaf.
static AStatus await_leaf (ATrail* tr, ARoot* r) {
    if (tr->aborted) {
        root_free(r);
        return A_ABORT;
    }
    tr->time   = TIME;
    tr->adepth = a_depth;
    int done = 0;
    ATrail* aw = AW_TR;
    AW_TR = tr;
    AStatus st = leaf_start(r, &done);
    AW_TR = aw;
    st = chk_aborted(st);
    if (st!=A_OK || done) {
        root_drop(r);
        return st;
    }
    tr->root = *r;
    return A_AWAIT;
}

AStatus a_await_val (ATrail* tr, AVal v) {
    ARoot r;
    memset(&r, 0, sizeof(r));
    root_nil(&r);
    r.kind = PK_VAL;
    r.v    = v;
    a_inc(v);
    return await_leaf(tr, &r);
}

AStatus a_await_trails (ATrail* tr, int lo, int n) {
    ARoot r;
    memset(&r, 0, sizeof(r));
    root_nil(&r);
    r.kind = PK_TRAILS;
    r.u.trs.lo = lo;
    r.u.trs.n  = n;
    return await_leaf(tr, &r);
}

AStatus a_resumed (ATrail* tr, AKind k) {
    // the payload (results or exit) must survive the abort of the
    // tasks the pattern spawned
    root_drop(&tr->root);
    switch (k) {
        case R_ABORT: return A_ABORT;
        case R_EXIT:
            // the error of an awaited task crosses this await
            if (EXIT == A_ERROR) {
                a_trace_await(a_lin);
            }
            return EXIT;
        default:      return A_OK;
    }
}

///////////////////////////////////////////////////////////////////////////////
// ME / FIELDS / PIN
///////////////////////////////////////////////////////////////////////////////

// The task that `pub` is: the running one, or, in a `pin t = spawn {...}`
// block, its owner (option B, the author, 2026-12-20).
ATask* a_pub_task (void) {
    ATask* t = a_cur;
    if (t!=NULL && t->owner!=NULL) {
        // set at the spawn, already past the blocks above
        t = t->owner;
    }
    return t;
}

AVal a_me (void) {
    ATask* t = a_pub_task();
    if (t == NULL) {
        return a_nil();
    }
    AVal v = a_obj(&t->node.hdr);
    a_inc(v);
    return v;
}

// set pub = v: a table replaces the fields of the running task whole, and
// nil clears them (atmos#229)
AStatus a_pub_set (AVal v) {
    ATask* t = a_pub_task();
    if (t == NULL) {
        return a_error("invalid set : expected task : got nil");
    }
    if (a_is_dead(a_obj(&t->node.hdr))) {
        // the owner of a block whose pool left it
        return a_err_fin(a_obj(&t->node.hdr));
    }
    if (v.type!=A_TABLE && v.type!=A_NIL) {
        return a_error("invalid set : expected table : got %s",
            a_typename(v));
    }
    return a_fields_set(t, v);
}

AStatus a_fields_set (ATask* t, AVal v) {
    // the fields are visible wherever the task is, and lasts as long
    int d = node_adepth(&t->node);
    if (a_chk_store(v, d) != A_OK) {
        return A_ERROR;
    }
    // an unpinned value is pinned with the task, if it is pinned
    ANode* own = (t->pool != NULL) ? &t->pool->node : &t->node;
    if (own->hdr.pinned) {
        if (!adopt_ok(v, d, 0)) {
            return adopt_err("pin");
        }
        pin_kid(v, d);
        adopt_end();
    } else if (own->hdr.ceil != 0) {
        a_ceil(v, own->hdr.ceil, own->hdr.clin);
    }
    AVal old = t->fields;
    a_inc(v);
    t->fields = v;
    if (A_DYN(old) && old.u.o->pinned==2 && (int)old.u.o->depth==d &&
        !(old.type==v.type && old.u.o==v.u.o))
    {
        a_retire(old, d, &t->node.hdr);
    } else {
        a_dec(old);
    }
    return A_OK;
}

// The task whose blocks hold the depth `d`: the running one or one of
// its ancestors (NULL: none, as in a thread).
static ANode* pin_owner (int d) {
    for (ANode* x=(a_cur!=NULL ? &a_cur->node : NULL); x!=NULL; x=x->up) {
        if (x->hdr.type==A_XTASK && ((ATask*)x)->depth<=d) {
            return x;
        }
    }
    return NULL;
}

// The owner of a native value: the task whose block pins it.
static void nat_own (ANat* n, ANode* own) {
    if (own != NULL) {
        a_inc(a_obj(&own->hdr));
    }
    if (n->own != NULL) {
        a_dec(a_obj(&n->own->hdr));
    }
    n->own = own;
}

// An unpinned value becomes pinned in the block `d`, along with the unpinned
// values it holds: by a declaration (`how` is 1) or by the value that
// holds it (2).
static void pin_deep (AVal v, int d, int how) {
#ifdef ATM_PIN_OFF
    // only a task or a pool is pinned, and not what it holds
    if (v.type!=A_XTASK && v.type!=A_TASKS) {
        return;
    }
#endif
    if (!A_DYN(v) || v.type==A_BOX || v.u.o->pinned) {
        return;
    }
    AObj* o = v.u.o;
    switch (v.type) {
        case A_TABLE: {
            o->pinned = how;
            o->depth  = d;
            o->lin    = a_lin;
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                pin_kid(k, d);
                pin_kid(x, d);
            }
            break;
        }
        case A_FUNCTION:
        case A_SLICE_BYTES: case A_SLICE_TABLE:
        case A_TASK: {
            o->pinned = how;
            o->depth  = d;
            o->lin    = a_lin;
            AFunc* f = A_FUNCTION_OF(v);
            for (int i=0; i<f->ncap; i++) {
                pin_kid(f->caps[i], d);
            }
            break;
        }
        case A_XTASK:
        case A_TASKS: {
            ANode* n = (ANode*) o;
            // the running task and its ancestors outlive the block
            if (is_up(n)) {
                return;
            }
            o->pinned = how;
            o->depth  = d;
            o->lin    = a_lin;
#ifndef ATM_PIN_OFF
            if (v.type == A_XTASK) {
                pin_kid(A_TASK_OF(v)->fields, d);
                pin_kid(A_TASK_OF(v)->ret, d);
            } else {
                for (ATask* t=A_TASKS_OF(v)->all; t!=NULL; t=t->znext) {
                    pin_kid(t->fields, d);
                    pin_kid(t->ret, d);
                }
                pin_kid(A_TASKS_OF(v)->f, d);
            }
#endif
            // held by data: the block of the holder aborts it
            if (how==2 && n->up!=NULL && n->up->hdr.type==A_XTASK) {
                ATask* up = (ATask*) n->up;
                if (up->trs!=NULL && up->trs[n->trail].conf<d) {
                    up->trs[n->trail].conf = d;
                }
            }
            break;
        }
        case A_NATIVE_RESOURCE: {
            o->pinned = how;
            o->depth  = d;
            o->lin    = a_lin;
            ANat* n = A_NATIVE_OF(v);
            nat_own(n, pin_owner(d));
            for (int i=0; i<n->nholds; i++) {
                pin_kid(n->holds[i], d);
            }
            break;
        }
        default:
            o->pinned = how;
            o->depth  = d;
            o->lin    = a_lin;
            break;
    }
}

// A value that a pinned value holds, in the block `d`: an unpinned one
// with no name is pinned with it. One with a name is only referenced:
// a name already keeps it, and it may no longer be pinned inside `d`.
static void pin_kid (AVal v, int d) {
#ifdef ATM_PIN_OFF
    // a task or a pool held by data still ends with the block of the
    // holder; nothing else is pinned
    if (v.type==A_XTASK || v.type==A_TASKS) {
        pin_deep(v, d, 2);
    }
    return;
#endif
    if (A_DYN(v) && v.type!=A_BOX && !v.u.o->pinned &&
        v.u.o->ceil!=0 && d>(int)v.u.o->ceil)
    {
        // the holder is inside the block of the name
        return;
    }
    pin_deep(v, d, 2);
}

AStatus a_nat_holds (AVal nat, AVal v) {
    a_born(nat, v);
    if (a_chk_store(v, (int)nat.u.o->depth) != A_OK) {
        return A_ERROR;
    }
    if (A_DYN(v)) {
        ANat* n = A_NATIVE_OF(nat);
        n->holds = realloc(n->holds, (n->nholds+1) * sizeof(AVal));
        n->holds[n->nholds++] = v;
        a_inc(v);
        if (v.type == A_NATIVE_RESOURCE) {
            A_NATIVE_OF(v)->nheld++;
        }
    }
    if (nat.u.o->pinned) {
        if (!adopt_ok(v, nat.u.o->depth, 0)) {
            return adopt_err("pin");
        }
        pin_kid(v, nat.u.o->depth);
        adopt_end();
    }
    return A_OK;
}


void a_name_arg (AVal v, int d) {
#ifdef ATM_PIN_UNCHECKED
    (void) v; (void) d; return;
#endif
    if (!A_DYN(v) || v.u.o->pinned) {
        return;
    }
    if (a_cur!=NULL && v.u.o->ceil!=0) {
        int e = emit_depth(&a_cur->node);
        if (e < 1) {
            e = 1;
        }
        if (e < d) {
            d = e;
        }
    }
    a_name(v, d);
}

void a_ceil (AVal v, int d, uint32_t lin) {
    if (!A_DYN(v) || v.type==A_BOX || v.u.o->pinned) {
        return;
    }
    AObj* o = v.u.o;
    if (o->ceil!=0 && o->ceil<=d) {
        return;
    }
    o->ceil = (d < 0xFFFF) ? d : 0xFFFF;
    A_CLIN_SET(o, lin);
    // Only the value itself: what it holds is protected by its count.
    // A value held by others than its holder (rc > 1) is not adopted
    // with it (`adopt_rec`, `pin_kid`), and one held only by it goes
    // with it.
}

// The names of the block `d` end: what only they held loses that
// ceiling, deep.
static void ceil_up (AVal v, int d, uint32_t lin) {
    (void) lin;
    if (!A_DYN(v) || v.type==A_BOX || v.u.o->pinned) {
        return;
    }
    AObj* o = v.u.o;
    if (o->ceil==0 || o->ceil<d) {
        return;
    }
    o->ceil = 0;
}

// set :out place = v: only a task or a pool may be referred to from an
// outer place. The place keeps it with no check of an escape and no
// adoption; when its block ends it is dead, and the reference stays
// valid.
AStatus a_out_chk (AVal v) {
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return a_error("invalid set :out : unexpected thread");
    }
#endif
    if (v.type!=A_XTASK && v.type!=A_TASKS) {
        return a_error("invalid set :out : expected task or pool : got %s",
            a_typename(v));
    }
    // a block must own it (a pin, a pool, a spawn statement): the scope
    // that the place refers into. An unpinned one is a plain value, and
    // goes to the place with a plain `set`.
    if (v.u.o->pinned==0 && !(v.type==A_XTASK && A_TASK_OF(v)->pool!=NULL)) {
        return a_error("invalid set :out : expected pinned %s",
            (v.type == A_XTASK) ? "task" : "pool");
    }
    // who awaits at it may be out of its block
    ((ANode*)v.u.o)->out = 1;
    return A_OK;
}

void a_unname_x (AVal* vs, int n, int d) {
    for (int i=0; i<n; i++) {
        ceil_up(vs[i], d, 0);
    }
}

// An unpinned value, and the unpinned values it holds, may be adopted in the
// block `d` only if it is their ceiling or an outer block: the names
// that hold them must not see them finalized.
static AObj*  ADOPT_BAD = NULL;
static int    ADOPT_SHARED = 0;

// The values that a pin adopts, found by a visit. Each one gets the
// number of references that come to it from the others (`in`): a value
// that has more references than those is also held elsewhere (by a name,
// whose ceiling no longer reaches what that name holds, or by a table of
// another owner), and so it is only referenced, with all it holds. The
// value at the top may also have one reference from where it is going
// (the variable of the pin, or the temporary of a store).
typedef struct AdoptV {
    AObj*    o;
    uint32_t clin;      // saved: the index of the value meanwhile
    int      in;
    int      ext;
} AdoptV;

static AdoptV* ADOPT_VIS = NULL;
static int     ADOPT_N   = 0;
static int     ADOPT_CAP = 0;
// the values left marked (7) as not adopted, until `adopt_end`
static AObj**  ADOPT_EXT   = NULL;
static int     ADOPT_NEXT  = 0;
static int     ADOPT_CEXT  = 0;

#define ADOPT_SEEN 5
#define ADOPT_OUT  7

static int adopt_rec (AVal v, int d, int top);

static int adopt_data (AObj* o) {
    return o->type==A_TABLE || o->type==A_FUNCTION || o->type >> 3 == A_SLICE >> 3 || o->type==A_TASK;
}

// The values that `v` refers to, for `f`.
static void adopt_kids (AVal v, void (*f)(AVal)) {
    switch (v.type) {
        case A_TABLE: {
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                f(k);
                f(x);
            }
            break;
        }
        case A_FUNCTION:
        case A_SLICE_BYTES: case A_SLICE_TABLE:
        case A_TASK: {
            AFunc* fn = A_FUNCTION_OF(v);
            for (int i=0; i<fn->ncap; i++) {
                f(fn->caps[i]);
            }
            break;
        }
        case A_XTASK:
            f(A_TASK_OF(v)->fields);
            f(A_TASK_OF(v)->ret);
            break;
        case A_NATIVE_RESOURCE: {
            ANat* n = A_NATIVE_OF(v);
            for (int i=0; i<n->nholds; i++) {
                f(n->holds[i]);
            }
            break;
        }
        default:
            break;
    }
}

static int*    ADOPT_STK   = NULL;
static int     ADOPT_NSTK  = 0;
static int     ADOPT_CSTK  = 0;

static void adopt_out (AVal v) {
    if (!A_DYN(v) || v.type==A_BOX || v.u.o->pinned!=ADOPT_SEEN) {
        return;
    }
    AdoptV* x = &ADOPT_VIS[v.u.o->clin];
    if (x->ext) {
        return;
    }
    x->ext = 1;
    if (ADOPT_NSTK == ADOPT_CSTK) {
        ADOPT_CSTK = (ADOPT_CSTK == 0) ? 16 : ADOPT_CSTK*2;
        ADOPT_STK = realloc(ADOPT_STK, ADOPT_CSTK * sizeof(int));
    }
    ADOPT_STK[ADOPT_NSTK++] = v.u.o->clin;
}

// `root`: the value itself is adopted, as by `pin x = v`, and it is an
// error if it is held elsewhere; else it is only held, and then it may
// be only referenced. Leaves the values that are not adopted marked:
// `adopt_end` unmarks them, after the pin.
static int adopt_ok (AVal v, int d, int root) {
    ADOPT_N = 0;
    int ok = adopt_rec(v, d, root);
    int n = ADOPT_N;
    if (ok && n>0) {
        // held elsewhere: more references than those from the others
        for (int i=0; i<n; i++) {
            AdoptV* x = &ADOPT_VIS[i];
            int own = (i == 0) ? 1 : 0;
            // a named value: its names count too, and its ceiling
            // decides (`adopt_rec`)
            if (adopt_data(x->o) && x->o->ceil==0 && x->o->rc-x->in-own>0) {
                if (i==0 && root) {
#ifndef ATM_PIN_UNCHECKED
                    ADOPT_BAD = x->o;
                    ADOPT_SHARED = 1;
                    ok = 0;
                    break;
#else
                    continue;
#endif
                }
                adopt_out(a_obj(x->o));
            }
        }
        // and what they hold, with them
        while (ok && ADOPT_NSTK>0) {
            int j = ADOPT_STK[--ADOPT_NSTK];
            adopt_kids(a_obj(ADOPT_VIS[j].o), adopt_out);
        }
        ADOPT_NSTK = 0;
    }
    ADOPT_NEXT = 0;
    for (int i=0; i<n; i++) {
        AdoptV* x = &ADOPT_VIS[i];
        A_CLIN_SET(x->o, x->clin);
        if (ok && x->ext) {
            x->o->pinned = ADOPT_OUT;
            if (ADOPT_NEXT == ADOPT_CEXT) {
                ADOPT_CEXT = (ADOPT_CEXT == 0) ? 16 : ADOPT_CEXT*2;
                ADOPT_EXT = realloc(ADOPT_EXT, ADOPT_CEXT * sizeof(AObj*));
            }
            ADOPT_EXT[ADOPT_NEXT++] = x->o;
        } else {
            x->o->pinned = 0;
        }
    }
    return ok;
}

static void adopt_end (void) {
    for (int i=0; i<ADOPT_NEXT; i++) {
        if (ADOPT_EXT[i]->pinned == ADOPT_OUT) {
            ADOPT_EXT[i]->pinned = 0;
        }
    }
    ADOPT_NEXT = 0;
}

static int adopt_rec (AVal v, int d, int top) {
    if (!A_DYN(v) || v.type==A_BOX) {
        return 1;
    }
    AObj* o = v.u.o;
    // already visited (a cycle, or a value held twice)
    if (o->pinned == ADOPT_SEEN) {
        ADOPT_VIS[o->clin].in++;
        return 1;
    }
    // pinned
    if (o->pinned) {
        return 1;
    }
    // a named value that is held by a holder inside the block of its
    // name is only referenced
    if (!top && o->ceil!=0 && d>(int)o->ceil) {
        return 1;
    }
    if (o->ceil!=0 && d>o->ceil) {
        ADOPT_BAD = o;
        return 0;
    }
    if (ADOPT_N == ADOPT_CAP) {
        ADOPT_CAP = (ADOPT_CAP == 0) ? 16 : ADOPT_CAP*2;
        ADOPT_VIS = realloc(ADOPT_VIS, ADOPT_CAP * sizeof(AdoptV));
    }
    // the first one is the value that goes to its owner
    ADOPT_VIS[ADOPT_N] = (AdoptV) { o, o->clin, (ADOPT_N==0) ? 0 : 1, 0 };
    A_CLIN_SET(o, ADOPT_N++);
    o->pinned = ADOPT_SEEN;
    switch (v.type) {
        case A_TABLE: {
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                if (!adopt_rec(k,d,0) || !adopt_rec(x,d,0)) {
                    return 0;
                }
            }
            return 1;
        }
        case A_FUNCTION:
        case A_SLICE_BYTES: case A_SLICE_TABLE:
        case A_TASK: {
            AFunc* f = A_FUNCTION_OF(v);
            for (int i=0; i<f->ncap; i++) {
                if (!adopt_rec(f->caps[i], d, 0)) {
                    return 0;
                }
            }
            return 1;
        }
        case A_XTASK:
            return adopt_rec(A_TASK_OF(v)->fields, d, 0) &&
                   adopt_rec(A_TASK_OF(v)->ret, d, 0);
        case A_NATIVE_RESOURCE: {
            ANat* n = A_NATIVE_OF(v);
            for (int i=0; i<n->nholds; i++) {
                if (!adopt_rec(n->holds[i], d, 0)) {
                    return 0;
                }
            }
            return 1;
        }
        default:
            return 1;
    }
}

// "invalid pin : table named at f:10"
static AStatus adopt_err (const char* what) {
    AObj* o = ADOPT_BAD;
    AVal v = a_obj(o);
    const char* type = (v.type == A_XTASK) ? "task" :
                       (v.type == A_TASKS) ? "pool" : a_typename(v);
    if (ADOPT_SHARED) {
        ADOPT_SHARED = 0;
        return a_error("invalid %s : shared %s", what, type);
    }
    uint32_t lin = o->clin;
    return a_error("invalid %s : %s named at %s:%d", what, type,
        atm_files[A_LIN_FILE(lin)], (int)A_LIN_LINE(lin));
}

AStatus a_hold (AObj* h, AVal v) {
#ifdef ATM_PIN_OFF
    (void) h; (void) v; return A_OK;
#endif
#ifndef ATM_PIN_UNCHECKED
    int p = a_pdepth(v);
    if (p > (int)h->depth) {
        // An unpinned holder that only its name refers to may receive a
        // value of an inner block: its floor rises there, up to its
        // ceiling. With another reference, a value that holds it took
        // the old floor at its birth, and could leave with it.
        if (!h->pinned && h->rc==1 && (h->ceil==0 || p<=(int)h->ceil)) {
            h->depth = p;
            h->lin   = v.u.o->lin;
        } else if (MAIN!=NULL && p<=MAIN->depth) {
            // A value of the top level of the program or of a module
            // lives until the end of the program: it confines nothing, and
            // a holder shared with names (a parameter) may take it
            // (sdl-flare, 2026-12-10).
        } else {
            return a_err_pinned(v);
        }
    }
#endif
    if (h->pinned) {
        if (!adopt_ok(v, h->depth, 0)) {
            return adopt_err("pin");
        }
        pin_kid(v, h->depth);
        adopt_end();
    } else if (h->ceil != 0) {
        // the names of the holder see it too
        a_ceil(v, h->ceil, h->clin);
    }
    return A_OK;
}

void a_func_scope (AVal f) {
    AFunc* fn = A_FUNCTION_OF(f);
    int d = 0;
    uint32_t lin = 0;
    for (int i=0; i<fn->ncap; i++) {
        int p = a_pdepth(fn->caps[i]);
        if (p > d) {
            d = p;
            lin = fn->caps[i].u.o->lin;
        }
    }
    // unpinned, with its floor at the deepest block of its captures
    fn->hdr.depth = d;
    fn->hdr.lin   = lin;
}

int a_pdepth (AVal v) {
    if (!A_DYN(v)) {
        return 0;
    }
    // the block of a pinned value, or the floor of an unpinned one
    int d = (int) v.u.o->depth;
    if (v.type == A_XTASK) {
        ATask* t = A_TASK_OF(v);
        // a terminated task holds nothing and needs no owner
        if (t->node.dead || t->status==T_DONE) {
            return 0;
        }
        // a task in a pool follows the pin of the pool
        if (t->pool != NULL) {
            d = node_adepth(&t->pool->node);
        } else if (!v.u.o->pinned) {
            // An unpinned task has its floor from birth: the outermost
            // block of the trail that spawned it, which aborts it at
            // its end if nobody pins it.
            ANode* up = t->node.up;
            d = 0;
            if (up!=NULL && up->hdr.type==A_XTASK) {
                d = trail_bdepth((ATask*)up, t->node.trail);
            }
        }
        if (t->mindepth > d) {
            d = t->mindepth;
        }
    }
    return d;
}

AStatus a_pin (AVal* slot) {
#ifdef ATM_THREAD
    // a thread has no pin (atmos-threads#1): also in a function that it
    // calls
    if (a_thr != NULL) {
        return a_error("invalid pin : unexpected thread");
    }
#endif
    AVal v = *slot;
    if (!A_DYN(v)) {
        return A_OK;
    }
    // taking the running task or an ancestor would abort upwards
    if ((v.type==A_XTASK || v.type==A_TASKS) && is_up((ANode*)v.u.o)) {
        return a_error("invalid assignment : unexpected parent task");
    }
    // a literal belongs to no block (atmos-const#21): `pin k = &[...]`
    // is a `val`
    if (v.u.o->pinned == A_KONST) {
        return A_OK;
    }
    if (v.u.o->pinned) {
        return a_err_owned(v);
    }
    // an unpinned value is pinned at its floor or deeper, and at its
    // ceiling or outer
#ifndef ATM_PIN_UNCHECKED
    if (a_pdepth(v) > a_depth) {
        return a_err_pinned(v);
    }
#endif
#ifndef ATM_PIN_OFF
    if (!adopt_ok(v, a_depth, 1)) {
        return adopt_err("pin");
    }
#endif
    pin_deep(v, a_depth, 1);
    adopt_end();
    return A_OK;
}

// UNPIN (atmos-pin#39)

// `v` leaves the value that held it in the block `d`: it is unpinned if
// the holder pinned it there and nothing else refers to it, along with
// what it holds on the same terms. Returns its floor: the deepest block
// of what stays pinned. A task or a pool stays with the block.
// The final values of a task of a pool that ends leave it whole, also
// what its fields refer to (atmos-pin#40): `pool_task_end` set apart what
// is shared, so what remains has no other reference.
static int UNPIN_ALL = 0;

static int unpin_rec (AVal v, int d) {
    if (!A_DYN(v)) {
        return 0;
    }
    AObj* o = v.u.o;
    if (o->pinned!=2 || (int)o->depth!=d || (o->rc!=1 && !UNPIN_ALL) ||
        v.type==A_BOX || v.type==A_XTASK || v.type==A_TASKS)
    {
        return a_pdepth(v);
    }
    o->pinned = 0;
    int m = 0;
    if (v.type == A_TABLE) {
        uint32_t pos = 0;
        AVal k, x;
        while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
            int mk = unpin_rec(k, d);
            int mx = unpin_rec(x, d);
            m = (mk > m) ? mk : m;
            m = (mx > m) ? mx : m;
        }
    } else if (v.type==A_FUNCTION || v.type >> 3 == A_SLICE >> 3 || v.type==A_TASK) {
        AFunc* f = A_FUNCTION_OF(v);
        for (int i=0; i<f->ncap; i++) {
            int mc = unpin_rec(f->caps[i], d);
            m = (mc > m) ? mc : m;
        }
    } else if (v.type == A_NATIVE_RESOURCE) {
        ANat* n = A_NATIVE_OF(v);
        nat_own(n, NULL);
        for (int i=0; i<n->nholds; i++) {
            int mh = unpin_rec(n->holds[i], d);
            m = (mh > m) ? mh : m;
        }
    }
    o->depth = m;
    return m;
}

// The value of a place that leaves it: the place must be its only
// reference. A task or a pool stays.
static AStatus unpin_chk (AVal v, const char* op) {
    if (!A_DYN(v) || v.u.o->pinned==A_KONST) {
        return A_OK;
    }
    if (v.type==A_XTASK || v.type==A_TASKS) {
        return a_error("invalid %s : expected data : got %s", op,
            v.type==A_XTASK ? "task" : "pool");
    }
    int32_t n = 1;
#ifdef ATM_THREAD
    // the reference of the loop that emits the handle (atmos-threads)
    if (v.u.o == a_shr_emitting) {
        n++;
    }
#endif
#ifdef ATM_THREAD
    // a monitor: who waits in it holds its handle too, and wakes with
    // an error once it is closed (the author, 2026-12-19)
    if (a_shr_is(v)) {
        return A_OK;
    }
#endif
    if (v.u.o->rc != n) {
        return a_error("invalid %s : value with more than one reference", op);
    }
    return A_OK;
}

static void unpin_do (AVal v) {
    if (!A_DYN(v) || v.u.o->pinned==A_KONST || v.u.o->pinned==0) {
        return;
    }
    // a declaration (1) or a holder (2) pinned it
    v.u.o->pinned = 2;
    unpin_rec(v, (int)v.u.o->depth);
}

AStatus a_unpin (AVal* dst, AVal t, AVal k) {
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return a_error("invalid unpin : unexpected thread");
    }
#endif
    if (t.type != A_TABLE) {
        return a_error("invalid unpin : expected table : got %s",
                       a_typename(t));
    }
    if (a_is_dead(t)) {
        return a_err_fin(t);
    }
    if (a_is_frozen(t)) {
        return a_error("invalid unpin : %s table", a_frozen_name(t));
    }
    // the general read: a_tab_place gives NULL also for a key that is
    // not the first of its chain (review D-L1)
    AVal v = a_tab_get(A_TABLE_OF(t), k);
    if (v.type == A_NIL) {
        a_set(dst, a_nil());
        return A_OK;
    }
    if (unpin_chk(v, "unpin") != A_OK) {
        return A_ERROR;
    }
    unpin_do(v);
    // the field gives its reference to `dst`
    a_inc(v);
    AStatus st = a_setindex(t, k, a_nil());
    if (st != A_OK) {
        a_dec(v);
        return st;
    }
    a_set(dst, v);
    return A_OK;
}

// `op` names the statement in errors: "unpin", or "unmonitor" (atmos-threads)
AStatus a_unpin_var (AVal* dst, AVal* slot, const char* op) {
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return a_error("invalid %s : unexpected thread", op);
    }
#endif
    AVal v = *slot;
    if (unpin_chk(v, op) != A_OK) {
        return A_ERROR;
    }
    unpin_do(v);
    // the variable gives its reference to `dst`
    *slot = a_nil();
    a_set(dst, v);
    return A_OK;
}

// Transfer of `v` out of the block being left, to the block `d` that
// encloses it. What `v` holds from the block leaves with it: data
// (tables, closures with their captured variables, natives), tasks,
// and pools. What leaves becomes unpinned in the outer block, which may
// pin it again.
//
// A value belongs to the block being left if its depth is greater
// than `d`: it is pinned there, or it is unpinned with its floor there.
// It cannot be deeper, since the blocks inside have ended.

#define XFER UINT32_MAX     // depth of a value being transferred

// Something held by what leaves cannot leave: a task with arguments
// pinned in the block, or a task of a pool that stays.
static int XFER_OK;
static AVal XFER_BAD = A_NIL_INIT;

// Pools of the block with a task that leaves: they must leave too.
static ATasks** XFER_PS = NULL;
static int      XFER_NPS = 0;

static int xfer_mark (AVal v, int d);

static int xfer_mark_task (ATask* t, int d) {
    int m1 = xfer_mark(t->fields, d);
    int m2 = xfer_mark(t->ret, d);
    return (m1 > m2) ? m1 : m2;
}

// Marks what leaves. Returns the deepest block among the values that
// stay but are still held by what leaves.
static int xfer_mark (AVal v, int d) {
    if (!A_DYN(v)) {
        return 0;
    }
    AObj* o = v.u.o;
    if (o->depth == XFER) {
        return 0;
    }
    if (v.type == A_XTASK) {
        ATask* t = A_TASK_OF(v);
        int live = (!t->node.dead && t->status!=T_DONE);
        if (t->pool != NULL) {
            // it stays with its pool, which must not end before what
            // leaves
            AObj* p = &t->pool->node.hdr;
            if ((int)p->depth <= d) {
                return p->depth;
            }
            if (live && p->depth!=XFER) {
                XFER_PS = realloc(XFER_PS, (XFER_NPS+1) * sizeof(ATasks*));
                XFER_PS[XFER_NPS++] = t->pool;
            }
            return 0;
        }
        if (o->pinned && (int)o->depth<=d) {
            return o->depth;
        }
        // a pinned value never leaves its block
        if (live && o->pinned) {
            XFER_OK  = 0;
            XFER_BAD = v;
            return 0;
        }
        // unpinned, or terminated
        if (live && t->mindepth>d) {
            XFER_OK  = 0;
            XFER_BAD = v;
            return 0;
        }
        // it remains attached to the trail that spawned it
        int m = 0;
        ANode* up = t->node.up;
        if (live && up!=NULL && up->hdr.type==A_XTASK) {
            m = trail_bdepth((ATask*)up, t->node.trail);
            if (m > d) {
                m = 0;
            }
        }
        o->depth = XFER;
        int mt = xfer_mark_task(t, d);
        return (mt > m) ? mt : m;
    }
    if ((int)o->depth <= d) {
        // it stays: pinned outside, or unpinned with a floor outside
        return o->depth;
    }
    // a pinned value never leaves its block, except a captured
    // variable, with the closure that leaves
    if (o->pinned && v.type!=A_BOX) {
        XFER_OK  = 0;
        XFER_BAD = v;
        return 0;
    }
    o->depth = XFER;
    int m = 0;
    if (v.type == A_TASKS) {
        for (ATask* t=A_TASKS_OF(v)->all; t!=NULL; t=t->znext) {
            if (!t->node.dead && t->status!=T_DONE && t->mindepth>d) {
                XFER_OK  = 0;
                XFER_BAD = a_obj(&t->node.hdr);
            }
            int mt = xfer_mark_task(t, d);
            m = (mt > m) ? mt : m;
        }
    } else if (v.type == A_TABLE) {
        uint32_t pos = 0;
        AVal k, x;
        while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
            int mk = xfer_mark(k, d);
            int mx = xfer_mark(x, d);
            m = (mk > m) ? mk : m;
            m = (mx > m) ? mx : m;
        }
    } else if (v.type==A_FUNCTION || v.type >> 3 == A_SLICE >> 3 || v.type==A_TASK) {
        AFunc* f = A_FUNCTION_OF(v);
        for (int i=0; i<f->ncap; i++) {
            int mc = xfer_mark(f->caps[i], d);
            m = (mc > m) ? mc : m;
        }
    } else if (v.type == A_BOX) {
        // a captured variable leaves with its closure
        m = xfer_mark(A_BOX_OF(v)->v, d);
    } else if (v.type == A_NATIVE_RESOURCE) {
        ANat* n = A_NATIVE_OF(v);
        for (int i=0; i<n->nholds; i++) {
            int mh = xfer_mark(n->holds[i], d);
            m = (mh > m) ? mh : m;
        }
    }
    return m;
}

// What was marked either leaves (`ok`), unpinned and with its floor at
// the block `m` of what it still holds, or goes back to the block.
static void xfer_set (AVal v, int ok, int m, int d) {
    if (!A_DYN(v) || v.u.o->depth!=XFER) {
        return;
    }
    AObj* o = v.u.o;
    if (v.type==A_XTASK || v.type==A_TASKS) {
        // the destination must pin it again
        if (ok) {
            o->pinned = 0;
            o->depth  = 0;
        } else {
            o->depth = o->pinned ? d+1 : 0;
        }
        if (v.type == A_XTASK) {
            xfer_set(A_TASK_OF(v)->fields, ok, m, d);
            xfer_set(A_TASK_OF(v)->ret, ok, m, d);
        } else {
            for (ATask* t=A_TASKS_OF(v)->all; t!=NULL; t=t->znext) {
                xfer_set(t->fields, ok, m, d);
                xfer_set(t->ret, ok, m, d);
            }
        }
        return;
    }
    if (ok) {
        // a captured variable keeps belonging to a block: the floor
        o->pinned = (v.type == A_BOX);
        o->depth  = m;
    } else {
        o->depth = d+1;
    }
    if (v.type == A_BOX) {
        xfer_set(A_BOX_OF(v)->v, ok, m, d);
    } else if (v.type == A_TABLE) {
        uint32_t pos = 0;
        AVal k, x;
        while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
            xfer_set(k, ok, m, d);
            xfer_set(x, ok, m, d);
        }
    } else if (v.type==A_FUNCTION || v.type >> 3 == A_SLICE >> 3 || v.type==A_TASK) {
        AFunc* f = A_FUNCTION_OF(v);
        for (int i=0; i<f->ncap; i++) {
            xfer_set(f->caps[i], ok, m, d);
        }
    } else if (v.type == A_NATIVE_RESOURCE) {
        ANat* n = A_NATIVE_OF(v);
        for (int i=0; i<n->nholds; i++) {
            xfer_set(n->holds[i], ok, m, d);
        }
    }
}

// What the block of the trail still holds, from the depth of the block
// in: sets `doomed` from `a` to `b`.
static void blk_doom (ATask* t, ATrail* tr, int a, int b) {
    const ATrailD* ds = t->desc->trails;
    for (int j=ds[tr->idx].kid; j>=0; j=ds[j].next) {
        ATrail* c = &t->trs[j];
        if (c->status!=TR_OFF && c->doomed==a && trail_bdepth(t,j)-1>=a_depth) {
            c->doomed = b;
        }
    }
    for (int i=0; i<t->node.ndns; i++) {
        ANode* n = t->node.dns[i];
        if (!n->dead && n->doomed==a && n->trail==tr->idx &&
            node_adepth(n)>=a_depth)
        {
            n->doomed = b;
        }
    }
}

// The block of the running trail ends, and all that ended in it so far is
// told to who awaits it out of the block: what the block still holds is
// ending too, and does not awake.
static AStatus blk_tell (AStatus st) {
    if (NENDS==0 || ENDING>0) {
        return st;
    }
    ATask*  t  = a_cur;
    ATrail* tr = a_trl;
    if (tr == NULL) {
        return ends_tell(0, st);
    }
    // doomed for now: a defer of the block may still emit to them
    blk_doom(t, tr, 0, 2);
    a_inc(a_obj(&t->node.hdr));
    node_trav(&t->node, 1);
    st = ends_tell(0, st);
    if (t->trs != NULL) {
        blk_doom(t, tr, 2, 0);
    }
    node_trav(&t->node, -1);
    a_dec(a_obj(&t->node.hdr));
    return st;
}

// Aborts a task or pool at the end of its block. The abort runs
// defers: the pending exit is set aside meanwhile.
static AStatus blk_abort (ANode* n, AStatus st) {
    APay pay;
    a_pay_save(&pay);
    ENDING++;
    AStatus st2 = node_abort(n);
    ENDING--;
    if (st2 == A_OK) {
        a_pay_restore(&pay);
    } else {
        a_pay_drop(&pay);
        st = st2;
    }
    return blk_tell(st);
}

AStatus a_blk_xfer (AStatus st, AVal* vs, int n) {
#ifdef ATM_THREAD
    // a thread has no pin: nothing of its blocks is pinned in them
    if (a_thr != NULL) {
        return st;
    }
#endif
    int d = a_depth - 1;
    if (st != A_OK) {
        vs = a_pay;
        n  = a_pay_n;
    }
    // all or nothing
    XFER_OK  = 1;
    XFER_BAD = a_nil();
    XFER_NPS = 0;
    int m = 0;
    for (int i=0; i<n; i++) {
        int mi = xfer_mark(vs[i], d);
        m = (mi > m) ? mi : m;
    }
    for (int i=0; i<XFER_NPS; i++) {
        if (XFER_PS[i]->node.hdr.depth != XFER) {
            XFER_OK  = 0;
            XFER_BAD = a_obj(&XFER_PS[i]->node.hdr);
        }
    }
    for (int i=0; i<n; i++) {
        xfer_set(vs[i], XFER_OK, m, d);
    }
    if (!XFER_OK) {
        st = a_err_pinned(XFER_BAD);
    }
    return st;
}

// DROP

// of each interpreter (atmos-threads): a thread, which has no task, never
// sees the drops of the program (every statement tests `a_ndrop`)
A_TLS int a_ndrop = 0;
static A_TLS ANode** DROPS = NULL;
static A_TLS int     CDROPS = 0;

// The tree has the only reference left to the node.
static int node_dropped (ANode* n) {
    if (n->up==NULL || n->dead) {
        return 0;
    }
    // a declaration owns it, or its pool does
    if (n->hdr.pinned==1 || n->hdr.pinned==3) {
        return 0;
    }
    return 1;
}

// RETIRE

// The values that left the place that owned them and are still alive:
// the list holds one reference to each. The key is the place: the slot
// of a `pin`, or the table or task whose field it left. They
// are finalized when the place is: at the end of its block.
typedef struct {
    AObj*       o;
    int         d;
    const void* key;
    int         prev, next;     // the chain of the same key, or free
} ARet;
static ARet* RETS  = NULL;
static int   CRETS = 0;
static int   FRETS = -1;        // free entries
int a_nrets = 0;                // entries in use
#define NRETS a_nrets

// A map from a pointer to an entry (open addressing; empty: NULL): one
// by place (the first entry of its chain), one by value.
typedef struct { const void* p; int e; } PSlot;
typedef struct { PSlot* v; int c; int n; } PMap;
#define PMAP_DEL ((const void*)1)
static PMap RETS_K = { NULL, 0, 0 };
static PMap RETS_O = { NULL, 0, 0 };

static uint32_t pmap_hash (const void* p) {
    uintptr_t x = (uintptr_t) p;
    x ^= x >> 17;
    x *= 0x9E3779B1u;
    return (uint32_t) (x ^ (x >> 15));
}

static int pmap_slot (PMap* m, const void* p) {
    uint32_t k = m->c - 1;
    uint32_t i = pmap_hash(p) & k;
    int del = -1;
    while (m->v[i].p != NULL) {
        if (m->v[i].p == p) {
            return i;
        }
        if (m->v[i].p==PMAP_DEL && del<0) {
            del = i;
        }
        i = (i + 1) & k;
    }
    return (del >= 0) ? del : (int)i;
}

// The entry of `p`, or -1.
static int pmap_get (PMap* m, const void* p) {
    if (m->c == 0) {
        return -1;
    }
    int i = pmap_slot(m, p);
    return (m->v[i].p == p) ? m->v[i].e : -1;
}

static void pmap_put (PMap* m, const void* p, int e) {
    if ((m->n+1)*2 > m->c) {
        PSlot* old = m->v;
        int    n   = m->c;
        m->c = (n == 0) ? 64 : n*2;
        m->v = calloc(m->c, sizeof(PSlot));
        m->n = 0;
        for (int i=0; i<n; i++) {
            if (old[i].p!=NULL && old[i].p!=PMAP_DEL) {
                m->v[pmap_slot(m, old[i].p)] = old[i];
                m->n++;
            }
        }
        free(old);
    }
    int i = pmap_slot(m, p);
    if (m->v[i].p == NULL) {
        m->n++;
    }
    m->v[i].p = p;
    m->v[i].e = e;
}

static void pmap_del (PMap* m, const void* p) {
    if (m->c == 0) {
        return;
    }
    int i = pmap_slot(m, p);
    if (m->v[i].p == p) {
        m->v[i].p = PMAP_DEL;
    }
}

static void pmap_free (PMap* m) {
    free(m->v);
    m->v = NULL;
    m->c = 0;
    m->n = 0;
}

// A task of a pool that ends (atmos-pin#40): what it holds with the pin of
// the block of the pool (`d`) is either its own, which goes now (its
// fields) or leaves with its final values, or shared with somebody else
// in the block, which is retired to the pool and ends with it, as before.
// The pin does not say who holds a value, so the references are counted:
// a value is its own if all of them come from the task (its two slots) or
// from what it holds, and from nothing that is shared.
typedef struct { AObj* o; int in; int ext; } AHeld;
static AHeld* HELD  = NULL;
static int    NHELD = 0;
static int    CHELD = 0;
static PMap   HELD_M = { NULL, 0, 0 };

static int held_in (AVal v, uint32_t d) {
    return A_DYN(v) && v.type!=A_BOX && v.type!=A_XTASK && v.type!=A_TASKS &&
           v.u.o->pinned==2 && v.u.o->depth==d;
}

static void held_kids (AVal v, void (*f)(AVal, uint32_t), uint32_t d) {
    switch (v.type) {
        case A_TABLE: {
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                f(k, d);
                f(x, d);
            }
            break;
        }
        case A_FUNCTION:
        case A_SLICE_BYTES: case A_SLICE_TABLE:
        case A_TASK: {
            AFunc* fn = A_FUNCTION_OF(v);
            for (int i=0; i<fn->ncap; i++) {
                f(fn->caps[i], d);
            }
            break;
        }
        case A_NATIVE_RESOURCE: {
            ANat* n = A_NATIVE_OF(v);
            for (int i=0; i<n->nholds; i++) {
                f(n->holds[i], d);
            }
            break;
        }
        default:
            break;
    }
}

static void held_count (AVal v, uint32_t d) {
    if (!held_in(v, d)) {
        return;
    }
    int e = pmap_get(&HELD_M, v.u.o);
    if (e >= 0) {
        HELD[e].in++;
        return;
    }
    if (NHELD == CHELD) {
        CHELD = (CHELD == 0) ? 16 : CHELD*2;
        HELD = realloc(HELD, CHELD * sizeof(AHeld));
    }
    HELD[NHELD] = (AHeld) { v.u.o, 1, 0 };
    pmap_put(&HELD_M, v.u.o, NHELD);
    NHELD++;
    held_kids(v, held_count, d);
}

static void held_ext (AVal v, uint32_t d) {
    if (!held_in(v, d)) {
        return;
    }
    int e = pmap_get(&HELD_M, v.u.o);
    if (e<0 || HELD[e].ext) {
        return;
    }
    HELD[e].ext = 1;
    held_kids(v, held_ext, d);
}

// The usual case: each value that the task holds has one reference, the
// one from the task or from another of them, and is all its own.
static int held_tree (AVal v, uint32_t d) {
    if (!held_in(v, d)) {
        return 1;
    }
    if (v.u.o->rc != 1) {
        return 0;
    }
    switch (v.type) {
        case A_TABLE: {
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                if ((A_DYN(x) && !held_tree(x, d)) ||
                    (A_DYN(k) && !held_tree(k, d)))
                {
                    return 0;
                }
            }
            return 1;
        }
        case A_BYTES:
            return 1;
        default:
            return 0;
    }
}

static void pool_task_end (ATask* t, uint32_t d) {
    // nothing that it holds: nothing to do
    if (!A_DYN(t->fields) && !A_DYN(t->ret)) {
        return;
    }
    if (held_tree(t->fields, d) && held_tree(t->ret, d)) {
        goto OWN;
    }
    NHELD = 0;
    held_count(t->fields, d);
    held_count(t->ret, d);
    // shared: another reference, or reached from a shared one
    int n = NHELD;
    for (int i=0; i<n; i++) {
        if (!HELD[i].ext && (int)HELD[i].o->rc > HELD[i].in) {
            held_ext(a_obj(HELD[i].o), d);
        }
    }
    // the shared ones end with the pool
    for (int i=0; i<n; i++) {
        if (HELD[i].ext) {
            AVal x = a_obj(HELD[i].o);
            a_inc(x);
            a_retire(x, (int)d, &t->pool->node.hdr);
        }
    }
    pmap_free(&HELD_M);
    NHELD = 0;
OWN:
    // its own final values leave it, also what of its fields they refer
    // to: only the task referred to them
    if (A_DYN(t->ret) && t->ret.u.o->pinned==2) {
        UNPIN_ALL = 1;
        unpin_rec(t->ret, (int)t->ret.u.o->depth);
        UNPIN_ALL = 0;
    }
    // its own fields go now
    if (clr_held(t->fields, d)) {
        clr_deep(t->fields, d);
    }
    a_clr(&t->fields);
}

// Takes the entry `i` out of its chain and of the maps, and frees it.
static ARet ret_take (int i) {
    ARet r = RETS[i];
    if (r.prev >= 0) {
        RETS[r.prev].next = r.next;
    } else if (r.next >= 0) {
        pmap_put(&RETS_K, r.key, r.next);
    } else {
        pmap_del(&RETS_K, r.key);
    }
    if (r.next >= 0) {
        RETS[r.next].prev = r.prev;
    }
    pmap_del(&RETS_O, r.o);
    RETS[i].o    = NULL;
    RETS[i].next = FRETS;
    FRETS = i;
    NRETS--;
    return r;
}

static void ret_release (AObj* o);

static void ret_add (AObj* o, int d, const void* key) {
    if (FRETS < 0) {
        int n = CRETS;
        CRETS = (n == 0) ? 8 : n*2;
        RETS  = realloc(RETS, CRETS * sizeof(ARet));
        for (int i=CRETS-1; i>=n; i--) {
            RETS[i].o    = NULL;
            RETS[i].next = FRETS;
            FRETS = i;
        }
    }
    int i = FRETS;
    FRETS = RETS[i].next;
    int h = pmap_get(&RETS_K, key);
    RETS[i] = (ARet) { o, d, key, -1, h };
    if (h >= 0) {
        RETS[h].prev = i;
    }
    pmap_put(&RETS_K, key, i);
    pmap_put(&RETS_O, o, i);
    NRETS++;
}

void a_retire (AVal old, int d, const void* key) {
    if (!A_DYN(old)) {
        a_dec(old);
        return;
    }
    AObj* o = old.u.o;
    if (old.type==A_XTASK || old.type==A_TASKS) {
        // as a task held by pinned data: it is aborted when its last
        // other reference goes, or at the end of the block
        ANode* n = (ANode*) o;
        if (o->pinned != 3) {
            o->pinned = 2;
            o->depth  = d;
            if (n->up!=NULL && n->up->hdr.type==A_XTASK) {
                ATask* up = (ATask*) n->up;
                if (up->trs!=NULL && up->trs[n->trail].conf<d) {
                    up->trs[n->trail].conf = d;
                }
            }
        }
        a_dec(old);
        return;
    }
    if (o->pinned == 4) {
        // already retired: the list holds it
        a_dec(old);
        return;
    }
    o->pinned = 4;
    o->depth  = d;
    ret_add(o, d, key);
    // nobody else refers to it: at once
    if (o->rc == 1) {
        ret_release(o);
    }
}

// The values pinned with a retired one, and that only it refers to, are
// retired with it, so that a cycle among them is broken when the place
// ends at the latest. One that something else refers to (another holder
// of the block) is left alone.
static void ret_children (AVal v, int d, const void* key) {
    #define RET_KID(x) \
        if (A_DYN((x)) && (x).type!=A_XTASK && (x).type!=A_TASKS && \
            (x).u.o->pinned==2 && (int)(x).u.o->depth==d && \
            (x).u.o->rc==1) { \
            a_inc(x); a_retire(x, d, key); \
        }
    if (v.type == A_TABLE) {
        uint32_t pos = 0;
        AVal k, x;
        while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
            RET_KID(k);
            RET_KID(x);
        }
    } else if (v.type==A_FUNCTION || v.type >> 3 == A_SLICE >> 3 || v.type==A_TASK) {
        AFunc* f = A_FUNCTION_OF(v);
        for (int i=0; i<f->ncap; i++) {
            RET_KID(f->caps[i]);
        }
    } else if (v.type == A_NATIVE_RESOURCE) {
        ANat* n = A_NATIVE_OF(v);
        for (int i=0; i<n->nholds; i++) {
            RET_KID(n->holds[i]);
        }
    }
    #undef RET_KID
}

static const void* ret_remove (AObj* o) {
    int i = pmap_get(&RETS_O, o);
    if (i < 0) {
        return NULL;
    }
    return ret_take(i).key;
}

// The list has the last reference: the value goes now.
static void ret_release (AObj* o) {
    AVal v = a_obj(o);
    int d = o->depth;
    const void* key = ret_remove(o);
    o->pinned = 0;
    o->depth  = 0;
    ret_children(v, d, key);
    a_dec(v);
}

static void ret_end_one (ARet r) {
    AVal v = a_obj(r.o);
    if (r.o->pinned==4 && (int)r.o->depth==r.d) {
        r.o->pinned = 2;
        clr_deep(v, r.d);
    }
    a_dec(v);
}

// The place `key` ends (NULL: all of them): what left it and is still
// alive, in practice a cycle, is finalized as a pin of its block.
void a_ret_end (const void* key) {
    if (key == NULL) {
        // all of them: the list may change at each one
        while (NRETS > 0) {
            for (int i=0; i<CRETS; i++) {
                if (RETS[i].o != NULL) {
                    ret_end_one(ret_take(i));
                    break;
                }
            }
        }
        return;
    }
    int i;
    while ((i = pmap_get(&RETS_K, key)) >= 0) {
        ret_end_one(ret_take(i));
    }
}

// The holder `o` is freed before its block ends: what left it and is
// still referred to is no longer owned by a place, and stays confined
// to its block by its floor.
void a_ret_forget (AObj* o) {
    int i;
    while ((i = pmap_get(&RETS_K, o)) >= 0) {
        ARet r = ret_take(i);
        if (r.o->pinned == 4) {
            r.o->pinned = 0;
        }
        a_dec(a_obj(r.o));
    }
}

AStatus a_pin_set (AVal* slot, AVal v, int d) {
#ifdef ATM_THREAD
    // a thread has no pin (atmos-threads#1): also in a function that it
    // calls
    if (a_thr != NULL) {
        return a_error("invalid pin : unexpected thread");
    }
#endif
    // a literal belongs to no block (atmos-const#21): the slot only
    // refers to it
    if (A_DYN(v) && v.u.o->pinned!=A_KONST) {
        // the same value again
        if (slot->type==v.type && slot->u.o==v.u.o) {
            return A_OK;
        }
        if (v.u.o->pinned) {
            return a_err_owned(v);
        }
        if ((v.type==A_XTASK || v.type==A_TASKS) && is_up((ANode*)v.u.o)) {
            return a_error("invalid assignment : unexpected parent task");
        }
#ifndef ATM_PIN_UNCHECKED
        if (a_pdepth(v) > d) {
            return a_err_pinned(v);
        }
#endif
#ifndef ATM_PIN_OFF
        if (!adopt_ok(v, d, 1)) {
            return adopt_err("pin");
        }
#endif
        pin_deep(v, d, 1);
        adopt_end();
    }
    AVal old = *slot;
    a_inc(v);
    *slot = v;
    if (A_DYN(old) && old.u.o->pinned==1 && (int)old.u.o->depth==d) {
        a_retire(old, d, slot);
    } else {
        a_dec(old);
    }
    return A_OK;
}

void a_dropped (AObj* o) {
    if (o->type!=A_XTASK && o->type!=A_TASKS) {
        // a retired value: the list has the last reference
        ret_release(o);
        return;
    }
    ANode* n = (ANode*) o;
    if (n->dropq || !node_dropped(n)) {
        return;
    }
    if (a_ndrop == CDROPS) {
        CDROPS = (CDROPS == 0) ? 8 : CDROPS*2;
        DROPS  = realloc(DROPS, CDROPS * sizeof(ANode*));
    }
    n->dropq = 1;
    n->hdr.rc++;
    DROPS[a_ndrop++] = n;
}

AStatus a_drop_flush (AStatus st) {
    while (a_ndrop > 0) {
        ANode* n = DROPS[--a_ndrop];
        n->dropq = 0;
        // somebody may have taken it meanwhile
        if (n->hdr.rc==2 && node_dropped(n)) {
            st = blk_abort(n, st);
            if (n->hdr.type==A_TASKS && !n->dead) {
                node_died(n);
            }
            st = chk_aborted(st);
        }
        // the reference of the list: it does not count as a drop
        if (--n->hdr.rc == 0) {
            a_free(&n->hdr);
        }
    }
    return st;
}

static void a_drop_quit (void) {
    free(DROPS);
    DROPS  = NULL;
    CDROPS = 0;
    a_ndrop = 0;
}

AStatus a_chk_unpinned (AVal v) {
    if (v.type==A_XTASK || v.type==A_TASKS) {
        // the running task and its ancestors outlive the current
        // scope, and a terminated task needs no owner
        if (is_up((ANode*)v.u.o)) {
            return A_OK;
        }
        if (v.type==A_XTASK && A_TASK_OF(v)->status==T_DONE) {
            return A_OK;
        }
    }
    return a_error("invalid assignment : expected pinned value");
}

void a_own (AVal v) {
    pin_deep(v, 0, 1);
}

// An event that is emitted is shared by the tasks that receive it,
// which may keep it after the emit: no block can own it. An unpinned one
// becomes owned by the runtime, at its floor, and is released when
// nobody refers to it.
static void evt_own (AVal evt) {
    if (A_DYN(evt) && evt.type!=A_XTASK && evt.type!=A_TASKS) {
        pin_deep(evt, a_pdepth(evt), 1);
    }
}

// A value held by the one that is being released, and pinned with it.
static int clr_held (AVal x, uint32_t d) {
    return A_DYN(x) && x.u.o->pinned==2 && x.u.o->depth==d;
}

static void clr_deep (AVal v, uint32_t d);

// What a task that ended holds: its fields and its final value.
static void clr_task (ATask* t, uint32_t d) {
    // the task leaves its scope: its fields and final value go
    t->gone = 1;
    if (NRETS > 0) {
        a_ret_end(&t->node.hdr);
    }
    if (clr_held(t->fields, d)) {
        clr_deep(t->fields, d);
    }
    if (clr_held(t->ret, d)) {
        clr_deep(t->ret, d);
    }
    a_clr(&t->fields);
    a_clr(&t->ret);
}

static void clr_deep (AVal v, uint32_t d) {
    AObj* o = v.u.o;
    if (NRETS > 0) {
        a_ret_end(o);
    }
    // each value once: a task or pool stays as finalized (3), not to be
    // pinned again, and so does data (A_FIN), which may no longer be
    // used by what still refers to it
    if (v.type==A_XTASK || v.type==A_TASKS) {
        o->pinned = 3;
    } else {
        o->pinned = A_FIN;
        o->depth  = 0;
        if (v.type==A_TABLE && !A_TABLE_OF(v)->frozen) {
            A_TABLE_OF(v)->slow = 1;
        }
    }
    // a frozen value is dead, but not emptied (atmos-threads#11): its
    // contents go with its counts, so that a thread that holds it reads
    // them until it ends. It holds no resource and forms no cycle. What
    // it holds in this block dies with it, as with any value.
    if (a_is_frozen(v) || (v.type==A_FUNCTION && A_FUNCTION_OF(v)->closed)) {
        if (v.type == A_TABLE) {
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                if (clr_held(k, d)) {
                    clr_deep(k, d);
                }
                if (clr_held(x, d)) {
                    clr_deep(x, d);
                }
            }
        }
        return;
    }
    switch (v.type) {
        case A_TABLE: {
            uint32_t pos = 0;
            AVal k, x;
            while (a_tab_next(A_TABLE_OF(v), &pos, &k, &x)) {
                if (clr_held(k, d)) {
                    clr_deep(k, d);
                }
                if (clr_held(x, d)) {
                    clr_deep(x, d);
                }
            }
            a_tab_clear(A_TABLE_OF(v));
            break;
        }
        case A_FUNCTION:
        case A_SLICE_BYTES: case A_SLICE_TABLE:
        case A_TASK: {
            AFunc* f = A_FUNCTION_OF(v);
            for (int i=0; i<f->ncap; i++) {
                if (clr_held(f->caps[i], d)) {
                    clr_deep(f->caps[i], d);
                }
            }
            a_clrs(f->caps, f->ncap);
            break;
        }
        case A_NATIVE_RESOURCE: {
            // what it holds is released after it
            ANat* n = A_NATIVE_OF(v);
            int   k = n->nholds;
            AVal* hs = malloc((k+1) * sizeof(AVal));
            for (int i=0; i<k; i++) {
                hs[i] = n->holds[i];
                a_inc(hs[i]);
            }
            a_nat_close(v);
            for (int i=0; i<k; i++) {
                if (clr_held(hs[i], d)) {
                    clr_deep(hs[i], d);
                }
                a_dec(hs[i]);
            }
            free(hs);
            break;
        }
        case A_XTASK: {
            // only after it ended
            ATask* t = A_TASK_OF(v);
            if (t->trs == NULL) {
                clr_task(t, d);
            }
            break;
        }
        case A_TASKS: {
            ATask* t = A_TASKS_OF(v)->all;
            while (t != NULL) {
                // the release may free the next ones: one at a time
                AVal ref = a_obj(&t->node.hdr);
                a_inc(ref);
                if (t->trs == NULL) {
                    clr_task(t, d);
                }
                ATask* nxt = (t->pool != NULL) ? t->znext : NULL;
                a_dec(ref);
                t = nxt;
            }
            break;
        }
    }
}

void a_pin_clr (AVal* slot) {
#ifdef ATM_THREAD
    if (a_thr != NULL) {
        return;
    }
#endif
    if (NRETS > 0) {
        a_ret_end(slot);
    }
    AVal v = *slot;
    // only what is still pinned in this very block
    if (!A_DYN(v) || v.u.o->pinned!=1 || v.u.o->depth!=(uint32_t)a_depth) {
        return;
    }
    clr_deep(v, a_depth);
}

// A child exits to a trail that is running. The trail is below in the
// C stack, in a call that led to the exit: it takes the exit when
// control returns to it, and then leaves the block it is in. So what
// that block started stops at once, as when a block waits to end:
// suspended tasks no longer react, and running ones unwind when
// control returns to them, before it returns to the trail.
static void exit_park (ATask* t, ATrail* tr, AStatus st) {
    if (tr->pend) {
        // only the first exit counts
        a_pay_clear();
        return;
    }
    ATrailX* x = trail_x(tr);
    tr->pend = 1;
    x->pst = st;
    a_pay_save(&x->ppay);

    // depth of the block the trail is in: kept by the resume that its
    // call led to
    int depth = -1;
    for (RFrame* rf=RSTK; rf!=NULL; rf=rf->up) {
        if (rf->from == tr) {
            depth = rf->depth;
            break;
        }
    }
    if (depth < 0) {
        return;
    }
    const ATrailD* ds = t->desc->trails;
    for (int j=ds[tr->idx].kid; j>=0; j=ds[j].next) {
        ATrail* c = &t->trs[j];
        if (c->status!=TR_OFF && trail_bdepth(t,j)-1>=depth) {
            c->doomed = 1;
            trail_stop(t, c);
        }
    }
    for (int i=0; i<t->node.ndns && tr->nkids>0; i++) {
        ANode* n = t->node.dns[i];
        if (!n->dead && n->trail==tr->idx && node_adepth(n)>=depth) {
            n->doomed = 1;
            node_stop(n);
        }
    }
}

// A trail has not ended after its abort: it is running below in the C
// stack, or it waits for one that is.
static int trail_late (ATrail* tr) {
    return tr->status==TR_RUNNING || (tr->status!=TR_OFF && tr->waiting);
}

// A trail in a subtree that has not ended after the abort of the
// subtree.
static ATrail* late_of (ANode* n) {
    if (n->hdr.type == A_XTASK) {
        ATask* t = (ATask*) n;
        if (n->dead || t->trs==NULL) {
            return NULL;
        }
        return trail_late(&t->trs[0]) ? &t->trs[0] : NULL;
    }
    for (int i=0; i<n->ndns; i++) {
        ATrail* tr = late_of(n->dns[i]);
        if (tr != NULL) {
            return tr;
        }
    }
    return NULL;
}

// Marks the trails in a subtree that are running, to unwind when
// control returns to them.
static void trail_stop (ATask* t, ATrail* tr) {
    if (tr->status == TR_OFF) {
        return;
    }
    if (tr->status==TR_RUNNING && !tr->aborted) {
        tr->aborted = 1;
    }
    KIt it;
    kit_init(&it, t, tr);
    ATrail* c = NULL;
    ANode*  n = NULL;
    int kind;
    while ((kind = kit_next(&it,&c,&n)) != 0) {
        if (kind == 1) {
            trail_stop(t, c);
        } else {
            node_stop(n);
        }
    }
}

static void node_stop (ANode* n) {
    if (n->dead) {
        return;
    }
    if (n->hdr.type == A_XTASK) {
        ATask* t = (ATask*) n;
        if (t->trs != NULL) {
            trail_stop(t, &t->trs[0]);
        }
        return;
    }
    for (int i=0; i<n->ndns; i++) {
        node_stop(n->dns[i]);
    }
}

void a_pin_doom (AVal* slot) {
    AVal v = *slot;
    if ((v.type!=A_XTASK && v.type!=A_TASKS) ||
        !v.u.o->pinned || v.u.o->depth!=(uint32_t)a_depth)
    {
        return;
    }
    ANode* n = (ANode*) v.u.o;
    n->doomed = 1;
    node_stop(n);
}

void a_trail_doom (ATask* t, int i) {
    ATrail* tr = &t->trs[i];
    if (tr->status == TR_OFF) {
        return;
    }
    tr->doomed = 1;
    trail_stop(t, tr);
}

// The trail suspends the exit of a block until `late` ends. It keeps
// the pending exit meanwhile.
static void wait_for (ATrail* me, ATrail* late, AStatus st, int base) {
    trail_x(late)->waiter = me;
    ATrailX* x = trail_x(me);
    if (me->pend) {
        // an exit of a child arrived meanwhile: it replaces this one
        me->pend = 0;
        a_pay_clear();
        a_pay_restore(&x->ppay);
        x->ppay.v   = NULL;
        x->ppay.n   = 0;
        x->ppay.cap = 0;
        st = x->pst;
    }
    me->waiting = 1;
    x->wst = st;
    a_pay_save(&x->wpay);
    x->wn   = a_top - base;
    x->wstk = malloc((x->wn + 1) * sizeof(AVal));
    memcpy(x->wstk, a_stk+base, x->wn * sizeof(AVal));
    a_top = base;
}

int a_conf_end (ATrail* me, AStatus* st, int base) {
    ATask*  t  = a_cur;
    ATrail* tr = a_trl;
    if (t==NULL || tr->conf<a_depth) {
        return 0;
    }
    int any = 0;
    for (int i=0; i<t->node.ndns; i++) {
        ANode* c = t->node.dns[i];
        if (c->dead || c->trail!=tr->idx || c->hdr.pinned==1) {
            continue;
        }
        if (c->hdr.pinned == 2) {
            // held by data that is pinned in this block
            if (c->hdr.depth != (uint32_t)a_depth) {
                continue;
            }
        } else {
            // unpinned, and holding values pinned in this block
            if (c->hdr.type != A_XTASK) {
                continue;
            }
            ATask* x = (ATask*) c;
            if (x->status==T_DONE || x->mindepth<a_depth) {
                continue;
            }
        }
        // the node may leave the tree when it dies
        AVal ref = a_obj(&c->hdr);
        a_inc(ref);
        *st = blk_abort(c, *st);
        any = 1;
        ATrail* late = late_of(c);
        if (late==NULL && c->hdr.type==A_TASKS && !c->dead) {
            node_died(c);
        }
        int dead = c->dead;
        a_dec(ref);
        if (late != NULL) {
            // running below in the C stack: the block waits for it,
            // if it can; otherwise it unwinds when control returns
            if (me != NULL) {
                wait_for(me, late, *st, base);
                return 1;
            }
        } else if (dead) {
            // the abort may rearrange the tree: scan again
            i = -1;
        }
    }
    tr->conf = a_depth - 1;
    if (any) {
        *st = chk_aborted(*st);
    }
    return 0;
}

int a_orph_end (ATrail* me, AStatus* st, int base) {
    ATask* t = A_TRAIL_TASK(me);
    for (int i=0; i<t->node.ndns; i++) {
        ANode* n = t->node.dns[i];
        if (n->dead || n->trail!=me->idx) {
            continue;
        }
        // the node may leave the tree when it dies
        AVal ref = a_obj(&n->hdr);
        a_inc(ref);
        *st = blk_abort(n, *st);
        ATrail* late = late_of(n);
        if (late != NULL) {
            a_dec(ref);
            wait_for(me, late, *st, base);
            return 1;
        }
        if (n->hdr.type==A_TASKS && !n->dead) {
            node_died(n);
        }
        int dead = n->dead;
        a_dec(ref);
        if (dead) {
            // the abort may rearrange the tree: scan again
            i = -1;
        }
    }
    // what ended by an error of its own
    *st = blk_tell(*st);
    *st = chk_aborted(*st);
    return 0;
}

void a_orph_doom (ATrail* me) {
    ATask* t = A_TRAIL_TASK(me);
    for (int i=0; i<t->node.ndns; i++) {
        ANode* n = t->node.dns[i];
        if (!n->dead && !n->hdr.pinned && n->trail==me->idx) {
            n->doomed = 1;
            node_stop(n);
        }
    }
}

int a_pin_end (ATrail* me, AVal* slot, AStatus* st, int base) {
#ifdef ATM_THREAD
    // a pin refused in a thread (a_pin) left nothing
    if (a_thr != NULL) {
        return 0;
    }
#endif
    AVal v = *slot;
    // only what is still pinned in this very block
    if (!A_DYN(v) || !v.u.o->pinned || v.u.o->depth!=(uint32_t)a_depth) {
        return 0;
    }

    // data is released later, by `a_pin_clr`
    if (v.type!=A_XTASK && v.type!=A_TASKS) {
        return 0;
    }
    ANode* n = (ANode*) v.u.o;
    *st = blk_abort(n, *st);

    // the block waits for what could not be aborted yet
    ATrail* late = (me != NULL) ? late_of(n) : NULL;
    if (late != NULL) {
        wait_for(me, late, *st, base);
        return 1;
    }

    // a pool leaves the tree with its block
    if (n->hdr.type==A_TASKS && !n->dead) {
        node_died(n);
    }
    *st = chk_aborted(*st);
    return 0;
}

int a_trail_end (ATrail* me, int i, AStatus* st, int base) {
    ATask*  t  = A_TRAIL_TASK(me);
    ATrail* tr = &t->trs[i];
    // a block that ends before it starts the trail (atmos-goto)
    tr->go = 0;
    if (tr->status == TR_OFF) {
        return 0;
    }
    // the abort runs defers: the pending exit is set aside meanwhile
    APay pay;
    a_pay_save(&pay);
    ENDING++;
    AStatus st2 = trail_abort(t, tr);
    ENDING--;
    if (st2 == A_OK) {
        a_pay_restore(&pay);
    } else {
        a_pay_drop(&pay);
        *st = st2;
    }
    *st = blk_tell(*st);
    // the block waits for what could not be aborted yet
    if (trail_late(tr)) {
        wait_for(me, tr, *st, base);
        return 1;
    }
    *st = chk_aborted(*st);
    return 0;
}

AStatus a_pin_resumed (ATrail* tr) {
    ATrailX* x = tr->x;
    tr->waiting = 0;
    for (int i=0; i<x->wn; i++) {
        a_push(x->wstk[i]);
    }
    free(x->wstk);
    x->wstk = NULL;
    x->wn   = 0;
    a_pay_restore(&x->wpay);
    x->wpay.v   = NULL;
    x->wpay.n   = 0;
    x->wpay.cap = 0;
    return x->wst;
}

///////////////////////////////////////////////////////////////////////////////
// MAIN
///////////////////////////////////////////////////////////////////////////////

AStatus a_main (const AProto* p) {
    node_init(&ROOT.node, A_TASKS);
    ROOT.max = -1;
    TIME = 1;
    CLK_MIN  = CLK_NONE;
    CLK_TICK = 0;
    CLK_LATE = 0;

    // the program arguments are the `...` of the main chunk
    AVal proto = a_task(p, 0);
    int base = a_top;
    for (int i=1; i<ARGC; i++) {
        a_push(a_bytesz(ARGV[i]));
    }
    MAIN = task_new(A_FUNCTION_OF(proto), &ROOT.node, base, 0);
    MAIN->depth = 1;
    // owned by the runtime, outside all blocks
    MAIN->node.hdr.pinned = 1;
    a_inc(a_obj(&MAIN->node.hdr));
    a_dec(proto);
    return trail_resume(MAIN, &MAIN->trs[0], R_START);
}

///////////////////////////////////////////////////////////////////////////////
// DRIVER
///////////////////////////////////////////////////////////////////////////////

void a_task_init (int argc, char** argv) {
    ARGC = argc;
    ARGV = argv;
    MAIN = NULL;
    a_cur = NULL;
    a_trl = NULL;
}

void a_task_quit (void) {
    a_drop_flush(A_OK);
    if (MAIN != NULL) {
        // what it holds may refer to it
        clr_task(MAIN, 0);
        a_ret_end(NULL);
        a_dec(a_obj(&MAIN->node.hdr));
        MAIN = NULL;
        node_sweep(&ROOT.node);
        free(ROOT.node.dns);
        ROOT.node.dns = NULL;
    }
    a_drop_flush(A_OK);
    a_drop_quit();
    free(ADOPT_VIS);
    ADOPT_VIS = NULL;
    ADOPT_CAP = 0;
    free(RETS);
    RETS  = NULL;
    FRETS = -1;
    pmap_free(&RETS_K);
    pmap_free(&RETS_O);
    a_nrets = 0;
    CRETS = 0;
}

int atm_alive (void) {
    return MAIN!=NULL && MAIN->status!=T_DONE;
}

AStatus atm_stop (void) {
    if (!atm_alive()) {
        return A_OK;
    }
    // the program ends: no one is told
    ENDING++;
    AStatus st = node_abort(&MAIN->node);
    ENDING--;
    return st;
}

AStatus atm_emit (AVal evt) {
    return atm_emit_n(&evt, 1);
}

AStatus atm_emit_n (const AVal* vs, int n) {
    if (atm_step_failed()) {
        return A_ERROR;
    }
    AVal evt = (n > 0) ? vs[0] : a_nil();
    AVal* rs = (AVal*) vs + 1;
    int   rn = (n > 1) ? n-1 : 0;
    if (a_isnum(evt)) {
        // the values after a time are ignored (see emit_vals)
        return atm_step_chk(emit_tick_v(evt, "emit"));
    }
    evt_own(evt);
    for (int i=0; i<rn; i++) {
        evt_own(rs[i]);
    }
    NEXT_RS = rs;
    NEXT_RN = rn;
    return atm_step_chk(emit_top(&ROOT.node, evt));
}

#ifdef ATM_THREAD
AStatus a_emit_thread (ATask* own, AVal h) {
    if (atm_step_failed()) {
        return A_ERROR;
    }
    // a shared box: to the whole program (who awaits it is not known)
    return atm_step_chk(emit_top((own != NULL) ? &own->node : &ROOT.node, h));
}
#endif

// The task that holds a node, beyond its pool, and the trail of that
// task which spawned it. NULL for the main chunk.
static ATask* node_holder (ANode* n, int* i) {
    ANode* x = n;
    do {
        *i = x->trail;
        x  = x->up;
    } while (x!=NULL && x->hdr.type!=A_XTASK);
    return (ATask*) x;
}

static AStatus emit_to1 (AVal to, AVal evt, AVal* rs, int rn);

AStatus atm_emit_to (AVal to, AVal evt) {
    return atm_emit_to_n(to, &evt, 1);
}

AStatus atm_emit_to_n (AVal to, const AVal* vs, int n) {
    if (atm_step_failed()) {
        return A_ERROR;
    }
    AVal evt = (n > 0) ? vs[0] : a_nil();
    return atm_step_chk(emit_to1(to, evt, (AVal*)vs+1, (n > 1) ? n-1 : 0));
}

static AStatus emit_to1 (AVal to, AVal evt, AVal* rs, int rn) {
    int nat = at_val(to);
    if (!nat && to.type!=A_XTASK && to.type!=A_TASKS) {
        return a_error("invalid emit : expected task, pool, native.resource, "
            "table, or bytes");
    }
    if (nat && at_val_chk(to, "emit")!=A_OK) {
        return A_ERROR;
    }
    if (a_isnum(evt)) {
        return a_error("invalid emit : expected global");
    }
    // a native value holds nothing: the emit starts at its owner, the
    // task whose block pins it, and what leaves the owner goes up as
    // what leaves a target task (env-uv#35)
    ANode* n = nat ? at_owner(to) : (ANode*) to.u.o;
    if (!nat) {
        evt_own(evt);
        for (int i=0; i<rn; i++) {
            evt_own(rs[i]);
        }
    }

    // Who holds the target, and who holds them, up to the main chunk,
    // each with the trail that spawned the one below. The chain is
    // taken before the emit: a task that ends leaves the tree, and the
    // emit may end any of them (the target ends, which awakes its
    // parent, which raises).
    typedef struct { ATask* t; int i; } Hold;
    Hold  fix[8];           // deeper trees go to the heap
    int   nh  = 0;
    int   cap = 8;
    Hold* hs  = fix;
    for (ANode* x=n; ; ) {
        int i = 0;
        ATask* t = node_holder(x, &i);
        if (t == NULL) {
            break;
        }
        if (nh == cap) {
            cap *= 2;
            if (hs == fix) {
                hs = malloc(cap * sizeof(Hold));
                memcpy(hs, fix, sizeof(fix));
            } else {
                hs = realloc(hs, cap * sizeof(Hold));
            }
        }
        hs[nh].t = t;
        hs[nh].i = i;
        nh++;
        a_inc(a_obj(&t->node.hdr));
        x = &t->node;
    }

    // who awaits at the place also sees it (events E12)
    a_inc(to);
    AStatus st;
    if (nat) {
        st = emit_nat(to, evt, rs, rn);
    } else {
        NEXT_RS = rs;
        NEXT_RN = rn;
        st = emit_top_at(n, evt, to);
    }
    a_dec(to);

    // An exit that leaves the target did not pass through who holds
    // it, since the emit started at the target. It is delivered as a
    // broadcast does: raised in the trail that spawned the target, and
    // upwards while nobody handles it. A holder that the emit ended is
    // skipped.
    for (int k=0; k<nh && st!=A_OK; k++) {
        ATask* t = hs[k].t;
        int    i = hs[k].i;
        while (t->trs != NULL) {
            ATrail* tr = &t->trs[i];
            if (tr->waiting) {
                // leaving a block: replaces the pending exit
                wait_set(tr, st);
                st = A_OK;
            } else if (tr->status == TR_SUSPENDED) {
                // raised at its await
                EXIT = st;
                st = trail_resume(t, tr, R_EXIT);
            } else if (tr->status == TR_RUNNING) {
                // it is on the C stack
                exit_park(t, tr, st);
                st = A_OK;
            }
            if (st==A_OK || t->trs==NULL || i==0) {
                break;
            }
            i = t->desc->trails[i].up;
        }
    }
    for (int k=0; k<nh; k++) {
        a_dec(a_obj(&hs[k].t->node.hdr));
    }
    if (hs != fix) {
        free(hs);
    }
    return st;
}

AStatus atm_step (uint32_t ms) {
    return emit_tick((int64_t)ms * 1000 / A_CLOCK_US);
}

double atm_next (void) {
    return a_clock_next();
}
