// Runtime unit test: strings (not interned, atmos-pin#38; mutable, the same
// by identity and equal by content, atmos-strings #2b, #12b) and tags
// (interned).

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "atmos.h"

const char* atm_files[] = { "test" };

void atm_free (void) {
}

int main (void) {
    atm_init(0, NULL);

    // equal contents are two objects, equal by content, not the same
    AVal a = a_bytesz("hello");
    AVal b = a_bytes("hello world", 5);
    assert(a.type == A_BYTES);
    assert(a.u.o != b.u.o);
    assert(!a_eq(a, b) && a_eq(a, a));
    assert(a_str_eq(a, b));
    assert(a.u.o->rc == 1);
    assert(A_BYTES_OF(a)->len == 5);
    assert(!strcmp(A_BYTES_OF(a)->s, "hello"));

    AVal c = a_bytesz("world");
    assert(!a_str_eq(c, a));

    // a mutable string grows in place, and stays NUL-terminated
    AVal g = a_bytesz("ab");
    assert(!a_str_frozen(g));
    for (int i=0; i<100; i++) {
        a_str_add(A_BYTES_OF(g), "cd", 2);
    }
    assert(A_BYTES_OF(g)->len == 202);
    assert(A_BYTES_OF(g)->s[202] == '\0');
    a_str_add(A_BYTES_OF(g), A_BYTES_OF(g)->s, A_BYTES_OF(g)->len);
    assert(A_BYTES_OF(g)->len == 404 && !memcmp(A_BYTES_OF(g)->s+202, "abcd", 4));
    a_dec(g);

    // embedded NUL and the empty string
    AVal z1 = a_bytes("a\0b", 3);
    AVal z2 = a_bytes("a\0c", 3);
    assert(!a_str_eq(z1, z2));
    AVal e = a_bytesz("");
    assert(A_BYTES_OF(e)->len == 0);

    // a released string can be created again
    a_dec(a);
    a_dec(b);
    AVal d = a_bytesz("hello");
    assert(d.u.o->rc == 1);

    // a tag is interned apart from the string with the same bytes
    AVal t1 = a_tagz("hello");
    AVal t2 = a_tagn("hello!", 5);
    assert(t1.type >> 3 == A_TAG >> 3);
    assert(t1.u.o == t2.u.o);
    assert(t1.u.o != d.u.o);
    assert(!a_eq(t1, d));
    assert(!strcmp(A_TAG_OF(t1)->s, "hello"));
    a_dec(t1);
    a_dec(t2);

    // a literal is frozen and constant, equal by content to a string
    AVal l = a_str_lit("hello", 5);
    assert(l.u.o->pinned == A_KONST);
    assert(a_str_frozen(l));
    assert(a_str_eq(l, d));
    a_dec(l);

    // many strings: equal by content
    enum { N = 5000 };
    static AVal vs[N];
    char buf[32];
    for (int i=0; i<N; i++) {
        snprintf(buf, sizeof(buf), "s%d", i);
        vs[i] = a_bytesz(buf);
    }
    for (int i=0; i<N; i++) {
        snprintf(buf, sizeof(buf), "s%d", i);
        AVal x = a_bytesz(buf);
        assert(a_str_eq(x, vs[i]));
        a_dec(x);
    }
    for (int i=0; i<N; i+=2) {
        a_dec(vs[i]);
    }
    for (int i=1; i<N; i+=2) {
        snprintf(buf, sizeof(buf), "s%d", i);
        AVal x = a_bytesz(buf);
        assert(a_str_eq(x, vs[i]));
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
