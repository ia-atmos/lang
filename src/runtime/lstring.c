// Library `string`: bytes read as text (atmos-libs#20a). The operations
// of sequences, for bytes and tables alike, are in `vector`.

#include <ctype.h>
#include <stdio.h>

#include "lib.h"

AVal atm_g_string;

// string.words(s): a vector with the pieces of `s` between blanks, each
// new bytes (atmos-libs#25a).
static AStatus str_words (AFunc* self, int argc, AVal* argv) {
    (void) self;
    if (arg(argc,argv,0).type == A_SLICE) {
        return atm_unsliced_x(str_words, self, argc, argv, 0);
    }
    AStr* s;
    if (arg_str(argc, argv, 0, "words", &s) != A_OK) {
        return A_ERROR;
    }
    AVal ret = a_tab();
    uint32_t i = 0;
    while (i < s->len) {
        while (i<s->len && isspace((unsigned char)s->s[i])) {
            i++;
        }
        uint32_t j = i;
        while (j<s->len && !isspace((unsigned char)s->s[j])) {
            j++;
        }
        if (j > i) {
            AVal p = a_bytes(s->s+i, j-i);
            a_tab_set(A_TAB_OF(ret), a_int(A_TAB_OF(ret)->an), p);
            a_dec(p);
        }
        i = j;
    }
    a_push(ret);
    return A_OK;
}

static AStatus str_case (int up, int argc, AVal* argv) {
    AStr* s;
    if (arg_str(argc, argv, 0, up ? "upper" : "lower", &s) != A_OK) {
        return A_ERROR;
    }
    char* r = malloc(s->len + 1);
    for (uint32_t i=0; i<s->len; i++) {
        unsigned char c = (unsigned char) s->s[i];
        r[i] = up ? toupper(c) : tolower(c);
    }
    a_push(a_bytes(r, s->len));
    free(r);
    return A_OK;
}

// string.upper(s) / string.lower(s)
static AStatus str_upper (AFunc* self, int argc, AVal* argv) {
    if (arg(argc,argv,0).type == A_SLICE) {
        return atm_unsliced_x(str_upper, self, argc, argv, 0);
    }
    return str_case(1, argc, argv);
}

static AStatus str_lower (AFunc* self, int argc, AVal* argv) {
    if (arg(argc,argv,0).type == A_SLICE) {
        return atm_unsliced_x(str_lower, self, argc, argv, 0);
    }
    return str_case(0, argc, argv);
}


// string.format(fmt, ...): as `printf`, with the conversions
// `%d %i %x %X %o %c` (integers), `%f %e %g` (numbers), `%s` (any
// value, as `xto.string`, but a tag by its name), `%t` (a tag, with its
// colon), and `%%`. Flags, width, and precision are accepted.
static AStatus str_format (AFunc* self, int argc, AVal* argv) {
    (void) self;
    // a slice of bytes as the format; as an argument of `%s`, a_tostring
    // reads it
    if (arg(argc,argv,0).type == A_SLICE) {
        return atm_unsliced_x(str_format, self, argc, argv, 0);
    }
    AStr* f;
    if (arg_str(argc, argv, 0, "format", &f) != A_OK) {
        return A_ERROR;
    }
    Buf b = { NULL, 0, 0 };
    int n = 1;
    AStatus st = A_OK;
    const char* p   = f->s;
    const char* end = f->s + f->len;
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
            } else {
                spec[k++] = 'l';
                spec[k++] = 'l';
                spec[k++] = conv;
                spec[k] = '\0';
                len = snprintf(small, sizeof(small), spec, (long long)i);
            }
        } else if (conv=='s' && v.type==A_TAG) {
            // %s of a tag: its name, with no colon (atmos-libs#28a)
            spec[k++] = 's';
            spec[k] = '\0';
            const char* name = A_TAG_OF(v)->s;
            len = snprintf(NULL, 0, spec, name);
            out = malloc(len + 1);
            snprintf(out, len+1, spec, name);
        } else if (conv=='s' || conv=='t') {
            // %s as xto.string; %t a tag as xto.string, with its colon
            if (conv=='t' && v.type!=A_TAG) {
                st = a_error("invalid format : expected tag : got %s",
                    a_typename(v));
                break;
            }
            spec[k++] = 's';
            spec[k] = '\0';
            AVal s;
            st = a_tostring_open(v, &s);
            if (st != A_OK) {
                break;
            }
            len = snprintf(NULL, 0, spec, A_STR_OF(s)->s);
            out = malloc(len + 1);
            snprintf(out, len+1, spec, A_STR_OF(s)->s);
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


void atm_lib_string_init (void) {
    atm_g_string = a_tab();
    field(atm_g_string, "format", str_format);
    field(atm_g_string, "lower",  str_lower);
    field(atm_g_string, "upper",  str_upper);
    field(atm_g_string, "words",  str_words);
}

void atm_lib_string_quit (void) {
    a_clr(&atm_g_string);
}
