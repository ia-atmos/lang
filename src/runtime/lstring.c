// Library `string`: bytes read as text (atmos-libs#20a). The operations
// of sequences, for bytes and tables alike, are in `vector`.

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "lib.h"

AVal atm_g_string = A_NIL_INIT;

static AStatus str_case (int up, int argc, AVal* argv) {
    const char* s;
    int64_t n;
    if (arg_text(argc, argv, 0, up ? "upper" : "lower", &s, &n) != A_OK) {
        return A_ERROR;
    }
    char* r = malloc(n + 1);
    for (int64_t i=0; i<n; i++) {
        unsigned char c = (unsigned char) s[i];
        r[i] = up ? toupper(c) : tolower(c);
    }
    a_push(a_bytes(r, n));
    free(r);
    return A_OK;
}

// string.upper(s) / string.lower(s)
static AStatus str_upper (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return str_case(1, argc, argv);
}

static AStatus str_lower (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return str_case(0, argc, argv);
}


// to.stringf(fmt, ...): as `printf`, with the conversions
// `%d %i %x %X %o %c` (integers), `%f %e %g` (numbers), `%s` (any
// value, as `to.string`, but a tag by its name), `%t` (a tag, with its
// colon), and `%%`. Flags, width, and precision are accepted. It was
// `string.format` (atmos-threads, 2026-12-13): `to.stringf` is open (the
// clauses of `to.string` apply to `%s`), `raw.to.stringf` is native.
static AStatus stringf_x (int raw, int argc, AVal* argv) {
    // the format: bytes or a slice of bytes, in place
    const char* f;
    int64_t fn;
    if (arg_text(argc, argv, 0, "stringf", &f, &fn) != A_OK) {
        return A_ERROR;
    }
    Buf b = { NULL, 0, 0 };
    int n = 1;
    AStatus st = A_OK;
    const char* p   = f;
    const char* end = f + fn;
    while (p<end && st==A_OK) {
        if (*p != '%') {
            buf_add(&b, p++, 1);
            continue;
        }
        p++;
        if (p<end && *p=='%') {
            buf_add(&b, p++, 1);
            continue;
        }

        // %[flags][width][.precision]conv
        char spec[32];
        size_t k = 0;
        spec[k++] = '%';
        while (p<end && strchr("-+ #0123456789.",*p)!=NULL && k<20) {
            spec[k++] = *p++;
        }
        char conv = (p < end) ? *p++ : '\0';
        if (conv=='\0' || strchr("diuxXocfeEgGst",conv)==NULL) {
            st = a_error("invalid format : unexpected conversion '%%%c'",
                conv ? conv : ' ');
            break;
        }
        if (n >= argc) {
            st = a_error("invalid format : missing argument");
            break;
        }
        AVal v = argv[n++];

        char  small[128];
        char* out = small;
        int   len = 0;
        if (strchr("diuxXoc", conv) != NULL) {
            int64_t i;
            if (!a_toint(v, &i)) {
                st = a_error("invalid format : expected integer : got %s",
                    a_isnum(v) ? "float" : a_typename(v));
                break;
            }
            if (conv == 'c') {
                spec[k++] = 'c';
                spec[k] = '\0';
                len = snprintf(small, sizeof(small), spec, (int)i);
                // a width past the buffer (review D-L3): written whole
                if (len >= (int) sizeof(small)) {
                    out = malloc(len + 1);
                    snprintf(out, len+1, spec, (int)i);
                }
            } else {
                spec[k++] = 'l';
                spec[k++] = 'l';
                spec[k++] = conv;
                spec[k] = '\0';
                len = snprintf(small, sizeof(small), spec, (long long)i);
                // a width past the buffer (review D-L3): written whole
                if (len >= (int) sizeof(small)) {
                    out = malloc(len + 1);
                    snprintf(out, len+1, spec, (long long)i);
                }
            }
        } else if (conv=='s' && v.type >> 3 == A_TAG >> 3) {
            // %s of a tag: its name, with no colon (atmos-libs#28a)
            spec[k++] = 's';
            spec[k] = '\0';
            const char* name = A_TAG_OF(v)->s;
            len = snprintf(NULL, 0, spec, name);
            out = malloc(len + 1);
            snprintf(out, len+1, spec, name);
        } else if (conv=='s' || conv=='t') {
            // %s as to.string; %t a tag as to.string, with its colon
            if (conv=='t' && v.type >> 3 != A_TAG >> 3) {
                st = a_error("invalid format : expected tag : got %s",
                    a_typename(v));
                break;
            }
            spec[k++] = 's';
            spec[k] = '\0';
            AVal s;
            st = raw ? a_tostring_raw(v, &s) : a_tostring_open(v, &s);
            if (st != A_OK) {
                break;
            }
            len = snprintf(NULL, 0, spec, A_BYTES_OF(s)->s);
            out = malloc(len + 1);
            snprintf(out, len+1, spec, A_BYTES_OF(s)->s);
            a_dec(s);
        } else {
            if (!a_isnum(v)) {
                st = a_error("invalid format : expected number : got %s",
                    a_typename(v));
                break;
            }
            spec[k++] = conv;
            spec[k] = '\0';
            len = snprintf(NULL, 0, spec, a_dbl(v));
            out = malloc(len + 1);
            snprintf(out, len+1, spec, a_dbl(v));
        }
        buf_add(&b, out, (len < 0) ? 0 : (size_t)len);
        if (out != small) {
            free(out);
        }
    }
    if (st != A_OK) {
        free(b.s);
        return st;
    }
    a_push(buf_val(&b));
    return A_OK;
}

AStatus atm_tostringf (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return stringf_x(0, argc, argv);
}

AStatus atm_raw_tostringf (AFunc* self, int argc, AVal* argv) {
    (void) self;
    return stringf_x(1, argc, argv);
}

// string.compare(a, b): the order of two texts, byte by byte unsigned,
// a prefix first: `:lt`, `:eq` or `:gt` (atmos-idioms, the author,
// 2026-12-18). Only numbers are ordered by `<`.
static AStatus str_compare (AFunc* self, int argc, AVal* argv) {
    (void) self;
    const char* x;
    const char* y;
    int64_t nx, ny;
    if (arg_text(argc, argv, 0, "compare", &x, &nx) != A_OK ||
        arg_text(argc, argv, 1, "compare", &y, &ny) != A_OK)
    {
        return A_ERROR;
    }
    int64_t n = (nx < ny) ? nx : ny;
    int c = memcmp(x, y, (size_t)n);
    if (c == 0) {
        c = (nx > ny) - (nx < ny);
    }
    a_push(a_tagz((c < 0) ? "lt" : (c > 0) ? "gt" : "eq"));
    return A_OK;
}

void atm_lib_string_init (void) {
    atm_g_string = a_tab();
    field(atm_g_string, "compare", str_compare);
    field(atm_g_string, "lower",  str_lower);
    field(atm_g_string, "upper",  str_upper);
}

void atm_lib_string_quit (void) {
    a_clr(&atm_g_string);
}
