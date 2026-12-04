// Runtime unit test: strings (not interned, equal by content, atmos-pin#38)
// and tags (interned).

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "atmos.h"

const char* atm_files[] = { "test" };

void atm_free (void) {
}

int main (void) {
    atm_init(0, NULL);

    // equal contents are two objects, equal by content
    AVal a = a_strz("hello");
    AVal b = a_str("hello world", 5);
    assert(a.type == A_STR);
    assert(a.u.o != b.u.o);
    assert(a_eq(a, b));
    assert(a.u.o->rc == 1);
    assert(A_STR_OF(a)->len == 5);
    assert(!strcmp(A_STR_OF(a)->s, "hello"));

    AVal c = a_strz("world");
    assert(!a_eq(c, a));

    // embedded NUL and the empty string
    AVal z1 = a_str("a\0b", 3);
    AVal z2 = a_str("a\0c", 3);
    assert(!a_eq(z1, z2));
    AVal e = a_strz("");
    assert(A_STR_OF(e)->len == 0);

    // a released string can be created again
    a_dec(a);
    a_dec(b);
    AVal d = a_strz("hello");
    assert(d.u.o->rc == 1);

    // a tag is interned apart from the string with the same bytes
    AVal t1 = a_tagz("hello");
    AVal t2 = a_tagn("hello!", 5);
    assert(t1.type == A_TAG);
    assert(t1.u.o == t2.u.o);
    assert(t1.u.o != d.u.o);
    assert(!a_eq(t1, d));
    assert(!strcmp(A_TAG_OF(t1)->s, "hello"));
    a_dec(t1);
    a_dec(t2);

    // a literal is a constant, equal by content to a string
    AVal l = a_str_lit("hello", 5);
    assert(l.u.o->pinned == A_KONST);
    assert(a_eq(l, d));
    a_dec(l);

    // many strings: equal by content
    enum { N = 5000 };
    static AVal vs[N];
    char buf[32];
    for (int i=0; i<N; i++) {
        snprintf(buf, sizeof(buf), "s%d", i);
        vs[i] = a_strz(buf);
    }
    for (int i=0; i<N; i++) {
        snprintf(buf, sizeof(buf), "s%d", i);
        AVal x = a_strz(buf);
        assert(a_eq(x, vs[i]));
        a_dec(x);
    }
    for (int i=0; i<N; i+=2) {
        a_dec(vs[i]);
    }
    for (int i=1; i<N; i+=2) {
        snprintf(buf, sizeof(buf), "s%d", i);
        AVal x = a_strz(buf);
        assert(a_eq(x, vs[i]));
        a_dec(x);
        a_dec(vs[i]);
    }

    a_dec(c);
    a_dec(d);
    a_dec(e);
    a_dec(z1);
    a_dec(z2);
    atm_quit();
    puts("ok");
    return 0;
}
