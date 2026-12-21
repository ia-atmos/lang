// Atmos compiler: labels and gotos (atmos-goto).
//
// Checks where labels and gotos are, and fills the tables of their
// functions: each label with its block, the level statement that holds
// the block, and whether it may be entered from outside; each goto with
// the labels that may be the first of its path.
//
// A label `::x::` names the statement that follows it, when that
// statement holds blocks (a level). A path goes from a label that the
// goto sees (of its block, or of an enclosing one) into the blocks of
// the levels: `:x [:a, :y [:b, true]]`, one element per block.

#include <stdlib.h>
#include <string.h>

#include "atmc.h"

// A block being walked.
typedef struct LBlk {
    List* es;
    // enclosing block of the same function, and the index of the
    // statement that holds this one in it (NULL: the body of the
    // function)
    struct LBlk* upb;
    int   hold;
    // the label of the level that holds it, and its element in it (-1:
    // none, -2: a level with no label before it, atmos-goto G14)
    int   up;
    int   elem;
    // index in `lblks` of the function, or -1 if it holds no label
    int   id;
    // the body of a loop with names after a label: that label (-1: none)
    int   esc;
} LBlk;

static Proto* P = NULL;

// Why a label or a goto is refused here, or NULL.
static const char* NO = NULL;

static void walk (Expr* e);
static void walk_block (Expr* blk, LBlk* upb, int hold, int up, int elem);
static void chk_gotos (void);

static void walk_list (List* l) {
    for (int i=0; i<l->n; i++) {
        walk(l->v[i]);
    }
}

// `await @t ::x::` where the prototype of `t` is known: the awaits to
// check once every function has its labels (atmos-goto G16).
static Patt** MUTE = NULL;
static Proto** MUTE_P = NULL;
static int NMUTE = 0;

// The prototype of the task that `t` holds, when the compiler knows it:
// `val t = spawn T()` or `pin t = spawn T()`, with `T` a name with a
// single definition.
static Proto* task_of (Expr* t) {
    while (t->tag == E_PARENS) {
        t = t->u.parens.e;
    }
    if (t->tag!=E_ACC || t->var==NULL) {
        return NULL;
    }
    Var* v = t->var;
    if ((v->kind!=V_VAL && v->kind!=V_PIN) || v->pmut || v->init==NULL) {
        return NULL;
    }
    Expr* s = v->init;
    while (s->tag == E_PARENS) {
        s = s->u.parens.e;
    }
    if (s->tag != E_SPAWN) {
        return NULL;
    }
    Expr* f = s->u.spawn.f;
    while (f->tag == E_PARENS) {
        f = f->u.parens.e;
    }
    if (f->tag==E_ACC && f->var!=NULL && !f->var->redef) {
        f = f->var->def;
    }
    if (f==NULL || f->tag!=E_PROTO || !f->u.proto.task) {
        return NULL;
    }
    return f->proto;
}

static void chk_mutes (void) {
    for (int i=0; i<NMUTE; i++) {
        Expr* g = MUTE[i]->e;
        Proto* p = MUTE_P[i];
        for (int j=0; j<p->nlabels; j++) {
            Expr* l = p->labels[j].e;
            if (l->tk.len>0 && !strcmp(l->tk.str, g->tk.str) &&
                !l->u.label.emit)
            {
                err(g->tk, "invalid await : ::%s:: emits nothing",
                    g->tk.str);
            }
        }
    }
}

static void walk_patt (Patt* p) {
    if (p == NULL) {
        return;
    }
    if (p->kind==PT_AT && p->e!=NULL && p->e->tag==E_GTAG && p->at!=NULL) {
        Proto* tp = task_of(p->at);
        if (tp != NULL) {
            MUTE   = realloc(MUTE,   (NMUTE+1) * sizeof(Patt*));
            MUTE_P = realloc(MUTE_P, (NMUTE+1) * sizeof(Proto*));
            MUTE[NMUTE]   = p;
            MUTE_P[NMUTE] = tp;
            NMUTE++;
        }
    }
    walk(p->e);
    walk(p->at);
    walk_list(&p->args);
    walk_patt(p->a);
    walk_patt(p->b);
    walk(p->pipe);
}

// A block that is not a statement of a level, nor of a statement (in an
// expression, a defer, a lambda): its labels and gotos are refused.
static void walk_no (Expr* blk, const char* no) {
    if (blk == NULL) {
        return;
    }
    const char* o = NO;
    NO = (o != NULL) ? o : no;
    walk_block(blk, NULL, -1, -1, 0);
    NO = o;
}

// `::done::` as the last statement of the body of a task is the end of
// the task written by hand, which is already its last label: it goes.
// Anywhere else, it is reserved.
static void done_last (Proto* p, Expr* blk) {
    if (p==NULL || !p->task || blk==NULL || blk->tag!=E_BLOCK) {
        return;
    }
    List* es = &blk->u.block.es;
    if (es->n == 0) {
        return;
    }
    Expr* x = es->v[es->n-1];
    if (x->tag==E_LABEL && !x->u.label.emit && !strcmp(x->tk.str,"done")) {
        es->n--;
    }
}

// A function: its labels are its own.
static void walk_fun (Proto* p, Expr* blk) {
    done_last(p, blk);
    Proto* o = P;
    const char* no = NO;
    P  = p;
    NO = NULL;
    walk_block(blk, NULL, -1, -1, 0);
    chk_gotos();
    P  = o;
    NO = no;
}

///////////////////////////////////////////////////////////////////////////////
// STATEMENTS
///////////////////////////////////////////////////////////////////////////////

// A statement that declares (atmos-goto D8, D19): a jump forward does
// not skip it, unless to a label that ends its block. `strong`: a jump
// back does not cross it either (only `val` and `var` may be declared
// again, as the next step of a loop does).
static int declares (Expr* s, int strong) {
    switch (s->tag) {
        case E_DCL:
            return !strong || !strcmp(s->tk.str, "pin");
        case E_SET:
            // func f () {...}
            return s->u.set.proto && !strong;
        case E_DEFER:
        case E_SPAWN_BLK:
        case E_IMPORT:
        case E_CTX_FN:
            return 1;
        case E_SPAWN:
            // a spawn statement: its block owns the task
            return s->u.spawn.pool == NULL;
        default:
            return 0;
    }
}

// Only labels after `i`.
static int ends (List* es, int i) {
    for (int k=i+1; k<es->n; k++) {
        if (es->v[k]->tag != E_LABEL) {
            return 0;
        }
    }
    return 1;
}

// A label at `i` may be entered from outside its block.
static int enterable (List* es, int i) {
    if (ends(es, i)) {
        return 1;
    }
    for (int k=0; k<i; k++) {
        if (declares(es->v[k], 0)) {
            return 0;
        }
    }
    return 1;
}

// A label at `j` may be reached from the statement at `i` of the same
// block, which holds a goto.
static int reachable (List* es, int j, int i) {
    if (j > i) {
        if (ends(es, j)) {
            return 1;
        }
        for (int k=i+1; k<j; k++) {
            if (declares(es->v[k], 0)) {
                return 0;
            }
        }
        return 1;
    } else {
        for (int k=j+1; k<i; k++) {
            if (declares(es->v[k], 1)) {
                return 0;
            }
        }
        return 1;
    }
}

// The level of a statement: the statement itself, or the source of a
// declaration or of an assignment to names. NULL if it is no level.
static Expr* level_of (Expr* s) {
    if (s->tag==E_DCL && s->u.dcl.set!=NULL && strcmp(s->tk.str,"pin")) {
        s = s->u.dcl.set;
    } else if (s->tag==E_SET && !s->u.set.proto && s->u.set.op==NULL &&
               !s->u.set.out)
    {
        for (int i=0; i<s->u.set.dsts.n; i++) {
            if (s->u.set.dsts.v[i]->tag != E_ACC) {
                return NULL;
            }
        }
        s = s->u.set.src;
    }
    switch (s->tag) {
        case E_DO:
        case E_IFS:
        case E_CATCH:
        case E_PAR:
        case E_MUTE_ON:
        case E_SOLO:
        case E_CONTEXT:
        case E_SPAWN_BLK:
            return s;
        case E_LOOP:
            return (s->u.loop.n==0 && s->u.loop.itr==NULL) ? s : NULL;
        default:
            return NULL;
    }
}

// The number of elements of a level: one per branch of a `par`, one for
// the others.
static int level_n (Expr* s) {
    if (s->tag==E_PAR && !s->u.par.watch) {
        return s->u.par.blks.n;
    }
    return 1;
}

// The blocks of a level statement, as elements, with the rest of the
// statement walked as expressions.
static void walk_level (Expr* s, LBlk* b, int i, int up) {
    switch (s->tag) {
        case E_DO:
            walk_block(s->u.xdo.blk, b, i, up, 0);
            break;
        case E_IFS:
            walk(s->u.ifs.head);
            for (int k=0; k<s->u.ifs.n; k++) {
                Case* c = &s->u.ifs.cases[k];
                walk(c->cnd);
                if (c->body->tag == E_BLOCK) {
                    walk_block(c->body, b, i, up, 0);
                } else {
                    walk(c->body);
                }
            }
            break;
        case E_CATCH:
            walk(s->u.xcatch.cnd);
            walk_block(s->u.xcatch.blk, b, i, up, 0);
            break;
        case E_LOOP:
            walk_block(s->u.loop.blk, b, i, up, 0);
            break;
        case E_PAR:
            if (s->u.par.watch) {
                // the pattern, then the body: the element
                walk_block(s->u.par.blks.v[0], b, i, -1, 0);
                walk_block(s->u.par.blks.v[1], b, i, up, 0);
            } else {
                for (int k=0; k<s->u.par.blks.n; k++) {
                    walk_block(s->u.par.blks.v[k], b, i, up, k);
                }
            }
            break;
        case E_MUTE_ON:
            for (int k=0; k<s->u.mute_on.nf; k++) {
                walk_patt(s->u.mute_on.fs[k]);
            }
            walk_block(s->u.mute_on.blk, b, i, up, 0);
            break;
        case E_SOLO:
            for (int k=0; k<s->u.solo.nf; k++) {
                walk_patt(s->u.solo.fs[k]);
            }
            walk_block(s->u.solo.blk, b, i, up, 0);
            break;
        case E_CONTEXT:
            walk_patt(s->u.context.patt);
            walk(s->u.context.pair);
            walk_block(s->u.context.blk, b, i, up, 0);
            break;
        case E_SPAWN_BLK:
            walk_block(s->u.sblk.blk, b, i, up, 0);
            break;
        default:
            break;
    }
}

// A statement of a block that is no level: a loop with names keeps its
// own state, so its body is entered only from inside. The label before
// it is optional (atmos-goto G14): `id`, or -2 for none.
static void walk_stmt (Expr* s, LBlk* b, int i, int id) {
    if (s->tag == E_LOOP) {
        walk(s->u.loop.itr);
        walk_block(s->u.loop.blk, b, i, (id == -2) ? -2 : -3, 0);
    } else {
        walk(s);
    }
}

///////////////////////////////////////////////////////////////////////////////
// LABELS AND GOTOS
///////////////////////////////////////////////////////////////////////////////

static Label* lab (int i) {
    return &P->labels[i];
}

static int lab_is (int i, const char* name) {
    return !strcmp(lab(i)->e->tk.str, name);
}

// A label that the compiler gives to a level with no label before it
// (atmos-goto G14): it has no name, and no path names it.
static int lab_anon (int i) {
    return lab(i)->e->tk.str[0] == '\0';
}

// The label `i` is in a level with no label before it, at any depth.
static int lab_nolab (int i) {
    int x = i;
    while (x >= 0) {
        if (lab_anon(x)) {
            return 1;
        }
        x = (lab(x)->up >= 0) ? lab(x)->up : lab(x)->esc;
    }
    return 0;
}

static int lab_new (Expr* x, int blk, int up, int elem, int esc, int ord) {
    P->labels = realloc(P->labels, (P->nlabels+1) * sizeof(Label));
    Label* l = &P->labels[P->nlabels];
    memset(l, 0, sizeof(Label));
    l->e     = x;
    l->blk   = blk;
    l->up    = up;
    l->elem  = elem;
    l->esc   = esc;
    l->ord   = ord;
    l->kid   = -1;
    return P->nlabels++;
}

// The label of the level that holds block `b`, or -1: with no label
// before the level (-2), one with no name, made once, so that the labels
// inside it have their levels all the same (atmos-goto G14).
static int lab_level (LBlk* b) {
    if (b->up != -2) {
        return b->up;
    }
    Expr* s  = b->upb->es->v[b->hold];
    Expr* lv = level_of(s);
    Expr* o  = (lv != NULL) ? lv : s;           // or a loop with names
    if (o->lab1 > 0) {
        return o->lab1 - 1;
    }
    int up = lab_level(b->upb);
    Expr* x = calloc(1, sizeof(Expr));
    x->tag = E_LABEL;
    x->tk  = s->tk;
    x->tk.str = "";
    x->tk.len = 0;
    int id = lab_new(x, b->upb->id, up, b->upb->elem, b->upb->esc, b->hold);
    lab(id)->enter = 1;
    lab(id)->hold  = 1;
    lab(id)->n     = (lv != NULL) ? level_n(lv) : 0;
    x->u.label.id = id;
    o->lab1 = id + 1;
    return id;
}

// The label of the function named `name`, or -1 (names are unique:
// atmos#231 G13).
static int lab_named (const char* name) {
    for (int i=0; i<P->nlabels; i++) {
        if (lab_is(i, name)) {
            return i;
        }
    }
    return -1;
}

// A label of the element `elem` of the level of label `up`.
static int lab_elem (int up, int elem, const char* name) {
    for (int i=0; i<P->nlabels; i++) {
        if (lab(i)->up==up && lab(i)->elem==elem && lab_is(i,name)) {
            return i;
        }
    }
    return -1;
}

// The goto tag of a literal path (atmos#231 G11): `::x::`, or the head of
// a pair `[::x::, [...]]`, or NULL; `*es` gets the table of elements.
static Expr* path_head (Expr* v, Expr** es) {
    *es = NULL;
    if (v->tag == E_GTAG) {
        return v;
    }
    if (v->tag != E_TABLE) {
        return NULL;
    }
    int n = v->u.table.vs.n;
    for (int k=0; k<n; k++) {
        if (v->u.table.ks.v[k] != NULL) {
            return NULL;
        }
    }
    if (n<1 || n>2 || v->u.table.vs.v[0]->tag!=E_GTAG) {
        return NULL;
    }
    if (n == 2) {
        *es = v->u.table.vs.v[1];
    }
    return v->u.table.vs.v[0];
}

// A literal path, checked as the runtime would.
static void chk_path (Expr* v, int x) {
    Expr* es;
    path_head(v, &es);
    if (es == NULL) {
        return;
    }
    if (es->tag!=E_TABLE && es->tag!=E_ACC && es->tag!=E_CALL &&
        es->tag!=E_INDEX && es->tag!=E_PARENS)
    {
        err(es->tk, "invalid goto : expected a table of elements");
    }
    if (lab(x)->n == 0) {
        err(v->tk, "invalid goto : unexpected elements for ::%s::",
            lab(x)->e->tk.str);
    }
    if (es->tag != E_TABLE) {
        return;
    }
    int n = es->u.table.vs.n;
    for (int k=0; k<n; k++) {
        if (es->u.table.ks.v[k] != NULL) {
            err(es->tk, "invalid goto : ::%s:: expects %d element%s",
                lab(x)->e->tk.str, lab(x)->n, (lab(x)->n==1) ? "" : "s");
        }
    }
    if (n != lab(x)->n) {
        err(es->tk, "invalid goto : ::%s:: expects %d element%s",
            lab(x)->e->tk.str, lab(x)->n, (lab(x)->n==1) ? "" : "s");
    }
    for (int k=0; k<n; k++) {
        Expr* el = es->u.table.vs.v[k];
        Expr* ee;
        Expr* h = path_head(el, &ee);
        if (el->tag==E_BOOL && !strcmp(el->tk.str,"true")) {
            continue;
        } else if (h == NULL) {
            if (el->tag==E_BOOL || el->tag==E_NIL || el->tag==E_NUM ||
                el->tag==E_STR || el->tag==E_TABLE || el->tag==E_TAG ||
                el->tag==E_TAGGED)
            {
                err(el->tk, "invalid goto : expected a goto tag or true");
            }
            continue;
        }
        const char* nm = h->tk.str;
        int j = lab_elem(x, k, nm);
        if (j < 0) {
            int o = lab_named(nm);
            if (o>=0 && lab_nolab(o)) {
                err(h->tk, "invalid goto : ::%s:: is in a level with no label",
                    nm);
            }
            err(h->tk, "invalid goto : unknown label ::%s::", nm);
        }
        if (!lab(j)->enter) {
            err(h->tk, "invalid goto : ::%s:: is out of reach", nm);
        }
        chk_path(el, j);
    }
}

static void walk_goto (Expr* e, LBlk* b, int i) {
    if (NO != NULL) {
        err(e->tk, "invalid goto : unexpected %s", NO);
    }
    if (P == NULL) {
        err(e->tk, "invalid goto : expected the body of a function");
    }
    P->gotos = realloc(P->gotos, (P->ngotos+1) * sizeof(Goto));
    Goto* g = &P->gotos[P->ngotos];
    memset(g, 0, sizeof(Goto));
    g->e = e;
    e->u.xgoto.id = P->ngotos++;
    // the labels that it may reach first: of its block, and of the
    // enclosing ones (atmos-goto D17, D18)
    int pos = i;
    for (LBlk* x=b; x!=NULL; pos=x->hold, x=x->upb) {
        for (int j=0; j<x->es->n; j++) {
            Expr* l = x->es->v[j];
            if (l->tag==E_LABEL && reachable(x->es, j, pos)) {
                g->reach = realloc(g->reach, (g->nreach+1) * sizeof(int));
                g->reach[g->nreach++] = l->u.label.id;
            }
        }
    }
    walk(e->u.xgoto.e);
}

// The literal paths of the gotos of the function, once its labels are
// all known.
static void chk_gotos (void) {
    for (int i=0; i<P->ngotos; i++) {
        Goto* g = &P->gotos[i];
        Expr* v = g->e->u.xgoto.e;
        if (v->tag==E_TAG || v->tag==E_TAGGED) {
            // a tag only comes as data (atmos#231 G5)
            err(v->tk, "invalid goto : expected a goto tag");
        }
        Expr* es;
        Expr* h = path_head(v, &es);
        if (h == NULL) {
            if (v->tag==E_TABLE || v->tag==E_BOOL || v->tag==E_NUM ||
                v->tag==E_STR)
            {
                err(v->tk, "invalid goto : expected a goto tag");
            }
            continue;
        }
        const char* nm = h->tk.str;
        int x = -1;
        for (int k=0; k<g->nreach; k++) {
            if (lab_is(g->reach[k], nm)) {
                x = g->reach[k];
            }
        }
        if (x < 0) {
            int o = lab_named(nm);
            if (o>=0 && lab_nolab(o)) {
                err(h->tk, "invalid goto : ::%s:: is in a level with no label",
                    nm);
            }
            if (o >= 0) {
                err(h->tk, "invalid goto : ::%s:: is out of reach", nm);
            }
            err(h->tk, "invalid goto : unknown label ::%s::", nm);
        }
        chk_path(v, x);
    }
}

static void walk_block (Expr* blk, LBlk* upb, int hold, int up, int elem) {
    List* es = &blk->u.block.es;
    // -3: the body of a loop with names, after a label, which no path
    // enters
    // the label before the statement that holds it
    int holder = -1;
    if (upb!=NULL && hold>=1 && upb->es->v[hold-1]->tag==E_LABEL) {
        holder = upb->es->v[hold-1]->u.label.id;
    }
    LBlk b = { es, upb, hold, (up == -3) ? -1 : up, elem, -1,
               (up == -3) ? holder : -1 };

    // the labels first, so that a goto sees those after it
    for (int i=0; i<es->n; i++) {
        if (es->v[i]->tag == E_LABEL) {
            es->v[i]->u.label.id = -1;
        }
    }
    for (int i=0; i<es->n; i++) {
        Expr* x = es->v[i];
        if (x->tag != E_LABEL) {
            continue;
        }
        if (NO != NULL) {
            err(x->tk, "invalid label : unexpected %s", NO);
        }
        // the end of a task is its last label (atmos-goto D29)
        // and `::void::` the state of a value whose block ended
        if (!strcmp(x->tk.str, "done")) {
            err(x->tk, "invalid label : 'done' is reserved : "
                "only as the last statement of a task");
        }
        if (!strcmp(x->tk.str, "void")) {
            err(x->tk, "invalid label : '%s' is reserved", x->tk.str);
        }
        if (P == NULL) {
            err(x->tk, "invalid label : expected the body of a function");
        }
        if (upb!=NULL && hold>=1 && upb->es->v[hold-1]->tag==E_LABEL) {
            lab(upb->es->v[hold-1]->u.label.id)->hold = 1;
        }
        // unique in its whole task or function (atmos#231 G13), so that
        // `t ?? ::x::` names one label
        for (int k=0; k<P->nlabels; k++) {
            if (lab_is(k, x->tk.str)) {
                err(x->tk, "invalid label : '%s' is already declared",
                    x->tk.str);
            }
        }
        if (b.id < 0) {
            P->lblks = realloc(P->lblks, (P->nlblks+1) * sizeof(List*));
            P->lblks[P->nlblks] = es;
            b.id = P->nlblks++;
        }
        // in a level with no label before it, the label of the level is
        // one with no name; in the body of a loop with names, the label
        // that the path gives
        int lu  = (up == -3) ? -1 : up;
        int esc = b.esc;
        if (up == -2) {
            if (level_of(upb->es->v[hold]) != NULL) {
                lu = lab_level(&b);
            } else {
                lu  = -1;
                esc = lab_level(&b);
            }
        }
        int id = lab_new(x, b.id, lu, elem, esc, i);
        lab(id)->enter = enterable(es, i);
        x->u.label.id = id;
    }

    for (int i=0; i<es->n; i++) {
        Expr* s = es->v[i];
        if (s->tag == E_LABEL) {
            continue;
        }
        if (s->tag == E_GOTO) {
            walk_goto(s, &b, i);
            continue;
        }
        // the label before it names it
        int id = -2;
        if (i>0 && es->v[i-1]->tag==E_LABEL) {
            id = es->v[i-1]->u.label.id;
        }
        Expr* lv = level_of(s);
        if (lv == NULL) {
            walk_stmt(s, &b, i, id);
            continue;
        }
        if (id >= 0) {
            lab(id)->n = level_n(lv);
            lv->lab1 = id + 1;
        }
        if (lv != s) {
            // the declaration or the assignment of the level
            if (s->tag == E_SET) {
                walk_list(&s->u.set.dsts);
            }
        }
        walk_level(lv, &b, i, (NO == NULL) ? id : -1);
    }
}

///////////////////////////////////////////////////////////////////////////////
// EXPRESSIONS
///////////////////////////////////////////////////////////////////////////////

static void walk (Expr* e) {
    if (e == NULL) {
        return;
    }
    switch (e->tag) {
        case E_NIL: case E_BOOL: case E_NUM: case E_STR: case E_TAG:
        case E_GTAG: case E_NAT: case E_CLK: case E_DOTS: case E_ACC: case E_ME:
            break;
        case E_INDEX:
            walk(e->u.index.t);
            walk(e->u.index.idx);
            break;
        case E_TABLE:
            for (int i=0; i<e->u.table.vs.n; i++) {
                walk(e->u.table.ks.v[i]);
                walk(e->u.table.vs.v[i]);
            }
            break;
        case E_TAGGED:
            walk(e->u.tagged.e);
            break;
        case E_UNO:
            walk(e->u.uno.e);
            walk(e->u.uno.mv);
            break;
        case E_BIN:
            walk(e->u.bin.e1);
            walk(e->u.bin.e2);
            break;
        case E_CALL:
            walk(e->u.call.f);
            walk_list(&e->u.call.es);
            break;
        case E_PARENS:
            walk(e->u.parens.e);
            break;
        case E_LIST:
            walk_list(&e->u.list.es);
            break;
        case E_WHERE:
            walk(e->u.where.e);
            walk_list(&e->u.where.dcls);
            break;
        case E_DCL:
            walk(e->u.dcl.set);
            break;
        case E_SET:
            walk_list(&e->u.set.dsts);
            walk(e->u.set.src);
            break;
        case E_BLOCK:
            // a block in an expression
            walk_no(e, "enclosing block");
            break;
        case E_DO:
            walk(e->u.xdo.blk);
            break;
        case E_DEFER:
            walk_no(e->u.defer.blk, "defer");
            break;
        case E_IFS:
            walk(e->u.ifs.head);
            for (int i=0; i<e->u.ifs.n; i++) {
                walk(e->u.ifs.cases[i].cnd);
                walk(e->u.ifs.cases[i].body);
            }
            break;
        case E_LOOP:
            walk(e->u.loop.itr);
            walk(e->u.loop.blk);
            break;
        case E_CATCH:
            walk(e->u.xcatch.cnd);
            walk(e->u.xcatch.blk);
            break;
        case E_PROTO:
            if (e->u.proto.inl || e->proto==NULL) {
                // a lambda of an if/ifs/match, expanded in place
                walk_no(e->u.proto.blk, "lambda");
            } else {
                walk_fun(e->proto, e->u.proto.blk);
            }
            break;
        case E_SPAWN:
            walk(e->u.spawn.pool);
            walk(e->u.spawn.f);
            walk_list(&e->u.spawn.args);
            walk(e->u.spawn.ctx);
            walk_patt(e->u.spawn.cpat);
            walk_patt(e->u.spawn.gpat);
            break;
        case E_SPAWN_BLK:
            walk(e->u.sblk.blk);
            break;
        case E_IMPORT:
            if (e->u.import.blk != NULL) {
                walk_fun(e->proto, e->u.import.blk);
            }
            break;
        case E_TASKS:
            walk(e->u.tasks.n);
            walk(e->u.tasks.f);
            walk(e->u.tasks.ctx);
            walk_patt(e->u.tasks.cpat);
            walk_patt(e->u.tasks.gpat);
            break;
        case E_EMIT:
            walk(e->u.emit.to);
            walk(e->u.emit.e);
            break;
        case E_AWAIT:
            walk_patt(e->u.await.p);
            break;
        case E_MUTE:
            walk(e->u.mute.t);
            walk_list(&e->u.mute.args);
            for (int i=0; i<e->u.mute.nf; i++) {
                walk_patt(e->u.mute.fs[i]);
            }
            break;
        case E_MUTE_ON:
            for (int i=0; i<e->u.mute_on.nf; i++) {
                walk_patt(e->u.mute_on.fs[i]);
            }
            walk(e->u.mute_on.blk);
            break;
        case E_SOLO:
            for (int i=0; i<e->u.solo.nf; i++) {
                walk_patt(e->u.solo.fs[i]);
            }
            walk(e->u.solo.blk);
            break;
        case E_CONTEXT:
            walk_patt(e->u.context.patt);
            walk(e->u.context.pair);
            walk(e->u.context.blk);
            break;
        case E_CTX_FN:
            walk(e->u.ctxfn.f);
            break;
        case E_PAR:
            walk_list(&e->u.par.blks);
            break;
        case E_LABEL:
        case E_GOTO:
            // only as statements of a block, which `walk_block` takes
            break;
    }
}

void labels_main (Expr* prog) {
    walk_fun(PROTO_MAIN, prog);
    chk_mutes();
}
