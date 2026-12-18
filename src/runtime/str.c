// Interned strings.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "atmos.h"

// Weak intern table: open addressing with linear probing. A string
// leaves the table when its last reference is released.

static AStr** TAB = NULL;
static size_t CAP = 0;
static size_t CNT = 0;

// With threads (atmos-threads#8.2): the table is shared by the program
// and its threads, under a mutex, and a tag is never released (one more
// reference, its own), so that a thread finds it with no count of its
// own (a thread does not write the header of a value of the program).
#ifdef ATM_THREAD
#include <pthread.h>
static pthread_mutex_t TMX = PTHREAD_MUTEX_INITIALIZER;
#define T_LOCK()   pthread_mutex_lock(&TMX)
#define T_UNLOCK() pthread_mutex_unlock(&TMX)
#else
#define T_LOCK()
#define T_UNLOCK()
#endif

// The 64-bit FNV-1a of the bytes: fixed across runs, builds and
// platforms. `to.tag(s, :hash)` names a tag by all of it; the intern
// table takes its low 32 bits.
uint64_t a_hash64 (const char* s, size_t len) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i=0; i<len; i++) {
        h = (h ^ (unsigned char)s[i]) * 1099511628211ull;
    }
    return h;
}

static uint32_t hash (const char* s, size_t len) {
    return (uint32_t) a_hash64(s, len);
}

static void insert (AStr* s) {
    size_t i = s->hash & (CAP - 1);
    while (TAB[i] != NULL) {
        i = (i + 1) & (CAP - 1);
    }
    TAB[i] = s;
}

static void grow (void) {
    AStr** old = TAB;
    size_t cap = CAP;
    CAP = (CAP == 0) ? 64 : CAP*2;
    TAB = calloc(CAP, sizeof(AStr*));
    for (size_t i=0; i<cap; i++) {
        if (old[i] != NULL) {
            insert(old[i]);
        }
    }
    free(old);
}

// An interned string or tag: the two kinds share the table, and equal
// contents of different kinds are different objects.
static AVal intern_ (const char* s, size_t len, uint8_t type);

static AVal intern (const char* s, size_t len, uint8_t type) {
    T_LOCK();
    AVal v = intern_(s, len, type);
    T_UNLOCK();
    return v;
}

static AVal intern_ (const char* s, size_t len, uint8_t type) {
    if ((CNT+1)*2 > CAP) {
        grow();
    }
    uint32_t h = hash(s, len);
    size_t i = h & (CAP - 1);
    while (TAB[i] != NULL) {
        AStr* x = TAB[i];
        if (x->hash==h && x->len==len && x->hdr.type==type &&
            !memcmp(x->s,s,len)) {
            if (!A_THR_FOREIGN(&x->hdr)) {
                x->hdr.rc++;
            }
            return a_obj(&x->hdr);
        }
        i = (i + 1) & (CAP - 1);
    }

    AStr* x = malloc(sizeof(AStr) + len + 1);
    x->s      = x->buf;
    x->cap    = len;
    x->frozen = A_CONST;
    x->hdr.rc     = 1;
    x->hdr.type   = type;
    x->hdr.pinned = 0;
    x->hdr.depth  = 0;
    x->hdr.lin    = 0;
    x->hdr.ceil   = 0;
    x->hdr.clin   = 0;
    x->hdr.tag    = 0;
    x->hash = h;
    x->len  = len;
    memcpy(x->s, s, len);
    x->s[len] = '\0';
    TAB[i] = x;
    CNT++;
#ifdef ATM_THREAD
    // its own reference: never released (see TMX); a thread does not
    // count the one that it gets
    x->hdr.rc = A_THR_FOREIGN(&x->hdr) ? 1 : 2;
#endif
    return a_obj(&x->hdr);
}

// A string is not interned (atmos-pin#38): each one made at run time is a
// mutable object of its own (atmos-strings #2b), which follows the pin as a
// table does. Its hash is of its identity: it is a key by identity
// (atmos#88), and its contents change.
AVal a_bytes (const char* s, size_t len) {
    static A_TLS uint32_t ids = 0;
    AStr* x = malloc(sizeof(AStr) + len + 1);
    x->hdr.rc     = 1;
    x->hdr.type   = A_BYTES;
    x->hdr.pinned = 0;
    x->hdr.depth  = 0;
    x->hdr.lin    = 0;
    x->hdr.ceil   = 0;
    x->hdr.clin   = 0;
    x->hdr.tag    = 0;
    x->hash   = (++ids) * 2654435761u;
    x->len    = len;
    x->cap    = len;
    x->frozen = 0;
    x->s      = x->buf;
    if (s != NULL) {
        memcpy(x->s, s, len);
    }
    x->s[len] = '\0';
    A_THR_NEW(&x->hdr);
    return a_obj(&x->hdr);
}

// A literal of the program: one frozen object per site, which belongs to
// no block (atmos-const#20, #21): a pin only refers to it, as to a tag.
AVal a_str_lit (const char* s, size_t len) {
    AVal v = a_bytes(s, len);
    v.u.o->pinned = A_KONST;
    A_BYTES_OF(v)->frozen = A_CONST;
    return v;
}

__attribute__((noinline))
int a_str_eq_x (AStr* x, AStr* y) {
    return x->len==y->len && !memcmp(x->s, y->s, x->len);
}

void a_str_grow (AStr* x, size_t n) {
    size_t need = (size_t)x->len + n;
    if (need <= x->cap) {
        return;
    }
    size_t cap = (x->cap < 8) ? 8 : x->cap;
    while (cap < need) {
        cap *= 2;
    }
    if (x->s == x->buf) {
        char* s = malloc(cap + 1);
        memcpy(s, x->buf, x->len + 1);
        x->s = s;
    } else {
        x->s = realloc(x->s, cap + 1);
    }
    x->cap = cap;
}

void a_str_add (AStr* x, const char* s, size_t n) {
    // the bytes may be of `x` itself (`set s ++= s`), which may move
    if (s>=x->s && s<=x->s+x->len) {
        size_t off = s - x->s;
        a_str_grow(x, n);
        s = x->s + off;
    } else {
        a_str_grow(x, n);
    }
    memmove(x->s + x->len, s, n);
    x->len += n;
    x->s[x->len] = '\0';
}

AVal a_bytesz (const char* s) {
    return a_bytes(s, strlen(s));
}

AVal a_tagn (const char* s, size_t len) {
    // a tag has a plain name (atmos#174): a name from C that is not one
    // stops the program, as a stack overflow does (to.tag(s, :hash)
    // gives a tag for any text)
    if (!a_tag_isname(s, len)) {
        fflush(stdout);
        fprintf(stderr, "==> ERROR:\n==> invalid tag : expected a name (letters, digits, _ and .) : got '%.*s'\n",
            (int) len, s);
        exit(1);
    }
    // a tag is never collected: the registry holds its name
    AVal t = intern(s, len, A_TAG);
    return a_tagv(a_tag_reg((AStr*) t.u.o), 0);
}

AVal a_tagz (const char* s) {
    return a_tagn(s, strlen(s));
}

// A goto tag (atmos#231 G7): `::x::`, of a label name. It is a tag with
// its colons in the text, so it is never equal to `:x` (a plain name has
// no colon).
AVal a_gtagn (const char* s, size_t len) {
    char  small[64];
    char* b = (len+4 <= sizeof(small)) ? small : malloc(len + 4);
    memcpy(b, "::", 2);
    memcpy(b+2, s, len);
    memcpy(b+2+len, "::", 2);
    AVal t = intern(b, len+4, A_TAG_GOTO);
    uint32_t code = a_tag_reg((AStr*) t.u.o);
    if (b != small) {
        free(b);
    }
    return a_tagv(code, 1);
}

AVal a_gtagz (const char* s) {
    return a_gtagn(s, strlen(s));
}

// Removes the string from the table, shifting back the entries that
// follow it in the same probe sequence.
void a_str_free (AStr* s) {
    if (s->hdr.type == A_BYTES) {
        // not interned; its own buffer, once it grew
        if (s->s != s->buf) {
            free(s->s);
        }
        return;
    }
    T_LOCK();
    size_t i = s->hash & (CAP - 1);
    while (TAB[i] != s) {
        i = (i + 1) & (CAP - 1);
    }
    size_t j = i;
    while (1) {
        j = (j + 1) & (CAP - 1);
        if (TAB[j] == NULL) {
            break;
        }
        size_t k = TAB[j]->hash & (CAP - 1);
        int between = (i <= j) ? (i<k && k<=j) : (i<k || k<=j);
        if (!between) {
            TAB[i] = TAB[j];
            i = j;
        }
    }
    TAB[i] = NULL;
    CNT--;
    T_UNLOCK();
}

void a_str_quit (void) {
    free(TAB);
    TAB = NULL;
    CAP = 0;
    CNT = 0;
}
