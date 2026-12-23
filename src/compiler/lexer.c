// Atmos compiler: lexer.
//
// Symbols, operators, tags, keywords, identifiers, numbers, clocks,
// strings, natives, and comments.

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "atmc.h"

static const char* SRC;
static size_t      LEN;
static size_t      I;
static int         LIN;
static int         SEP;
static int         END;

static const char* SYMS = "{}()[],\\@";

static const char* OPCS = "+-*/%><=|&?!#~^";

static const char* OPS[] = {
    "#",
    "=", "=>",
    "==", "!=",
    ">", "<", ">=", "<=",
    "||", "&&",
    "+", "-", "*", "/", "//", "%",
    "!",
    "++", "<++", "++>",
    // `&` is the constant prefix; the others are not operators of the
    // language (atmos#214), and the parser refuses them with the name of
    // their function in `bit`; `<<` and `>>` also nest await patterns
    "&", "|", "^", "~", "<<", ">>",
    "+=", "-=", "*=", "/=", "//=", "%=", "++=",
    "&=", "|=", "^=", "<<=", ">>=", "&&=", "||=",
    "??", "!?",
    "->", "-->", "<-", "<--",
    NULL
};

// The length of the longest operator.
#define OP_MAX 3

static const char* KEYS[] = {
    "abort", "await", "break", "catch", "context", "defer", "do", "else",
    "emit", "escape", "false", "func", "goto", "if", "ifs", "import", "in",
    "lock", "loop",
    "match", "monitor", "move", "mute", "nil", "on", "par", "pin", "pub",
    "return", "set",
    "skip", "solo", "spawn", "stage", "super", "Super", "task", "tasks",
    "test", "thread", "throw",
    "true", "unmonitor", "unpin", "until", "val", "var", "watching", "where",
    "with",
    "while",
    NULL
};

static const char* TAGS[] = {
    "sym", "op", "tag", "key", "id", "num", "clk", "nat", "str", "eof"
};

const char* lexer_tag (TkTag tag) {
    return TAGS[tag];
}

///////////////////////////////////////////////////////////////////////////////

static int contains (const char** set, const char* s, size_t n) {
    for (int i=0; set[i]!=NULL; i++) {
        if (strlen(set[i])==n && !strncmp(set[i],s,n)) {
            return 1;
        }
    }
    return 0;
}

// The source ends with an extra '\0', which yields the eof token.

static int read (void) {
    int c = (unsigned char) SRC[I];
    if (c == '\n') {
        LIN++;
        SEP++;
    } else if (c == ';') {
        SEP++;
    }
    I++;
    return c;
}

static void unread (void) {
    I--;
    int c = (unsigned char) SRC[I];
    if (c == '\n') {
        LIN--;
        SEP--;
    } else if (c == ';') {
        SEP--;
    }
}

static int is_c    (int c, int x) { return c == x; }
static int is_op   (int c, int x) { (void)x; return c && strchr(OPCS,c); }
static int is_tag  (int c, int x) { (void)x; return isalnum(c) || c=='_' || c=='.'; }
static int is_id   (int c, int x) { (void)x; return isalnum(c) || c=='_'; }
static int is_num  (int c, int x) { (void)x; return isalnum(c) || c=='.'; }
static int is_exp  (int c, int x) { (void)x; return isalnum(c) || c=='.' || c=='-' || c=='+'; }
static int is_eol  (int c, int x) { (void)x; return c=='\n' || c=='\0'; }
static int is_quo  (int c, int x) { return c=='\n' || c==x; }
static int is_esc  (int c, int x) { return c=='\n' || c==x || c=='\\'; }

// Consumes while `f` holds (or until, if `neg`).
// Returns the number of characters, or -1 at the end of the source.
static int read_while (int (*f)(int,int), int x, int neg) {
    int n = 0;
    while (1) {
        int c = read();
        int ok = f(c, x);
        if (neg ? ok : !ok) {
            break;
        }
        if (c == '\0') {
            return -1;
        }
        n++;
    }
    unread();
    return n;
}

static Tk mk (TkTag tag, const char* str, int len, int lin, int sep) {
    Tk tk;
    memset(&tk, 0, sizeof(tk));
    tk.tag = tag;
    tk.str = xstrndup(str, len);
    tk.len = len;
    tk.lin = lin;
    tk.sep = sep;
    tk.file = FILE_CUR;
    return tk;
}

///////////////////////////////////////////////////////////////////////////////

// ;; line comment
// ;;; multi-line comment ;;; (nests with longer delimiters)
// A comment is no separator: only its new lines count.
static int SEMI = 0;    // a `;` since the last token

static void comment (void) {
    size_t i0 = I - 1;
    int lin = LIN;
    int sep = SEP - 1;  // before its first `;`
    int n = 1 + read_while(is_c, ';', 0);
    if (n == 1) {
        // single ';': separator only
        SEMI = 1;
        return;
    }
    if (n == 2) {
        read_while(is_eol, 0, 1);
        SEP = sep;
        return;
    }

    int stk[64];
    int top = 0;
    while (1) {
        if (top>0 && stk[top-1]==n) {
            top--;
            if (top == 0) {
                break;
            }
        } else if (top < 64) {
            stk[top++] = n;
        }
        do {
            if (read_while(is_c, ';', 1) < 0) {
                err(mk(TK_SYM,SRC+i0,stk[0],lin,sep), "unterminated comment");
            }
            n = read_while(is_c, ';', 0);
        } while (!(n>2 && n>=stk[top-1]));
    }
    SEP = sep + (LIN - lin);
}

// Clock: digits+unit in descending order: day h min s ms us.
// Returns the duration in microseconds, or -1 if malformed.
static double clock (const char* s) {
    static const char*  US[] = { "day", "h", "min", "s", "ms", "us" };
    static const double VS[] = { 864e8, 36e8, 6e7, 1e6, 1e3, 1 };
    double ret = 0;
    int ok = 0;
    for (int u=0; u<6; u++) {
        const char* p = s;
        while (isdigit((unsigned char)*p)) {
            p++;
        }
        if (p == s) {
            continue;
        }
        if (*p == '.') {
            p++;
        }
        while (isdigit((unsigned char)*p)) {
            p++;
        }
        size_t n = strlen(US[u]);
        if (strncmp(p, US[u], n) != 0) {
            continue;
        }
        // "s" must not shadow a longer unit
        if (isalpha((unsigned char)p[n])) {
            continue;
        }
        ret += strtod(s, NULL) * VS[u];
        ok = 1;
        s = p + n;
    }
    return (ok && *s=='\0') ? ret : -1;
}

// Strings '...' "..." and natives `...`: a single delimiter is
// single-line, three or more are multi-line.
static Tk quoted (int c) {
    int lin = LIN;
    int sep = SEP;
    TkTag tag = (c == '`') ? TK_NAT : TK_STR;
    const char* what = (c == '`') ? "native" : "string";

    size_t i0 = I - 1;
    int n1 = 1 + read_while(is_c, c, 0);
    size_t v0 = I;
    size_t v1 = I;

    if (n1 == 2) {
        // empty
    } else if (n1 == 1) {
        // in a string, a backslash escapes the delimiter
        int end = 0;
        while (!end) {
            if (read_while((tag == TK_STR) ? is_esc : is_quo, c, 1) < 0) {
                err(mk(tag,SRC+i0,1,lin,sep), "unterminated %s", what);
            }
            end = (SRC[I] != '\\');
            if (!end) {
                read();
                if (SRC[I]!='\n' && SRC[I]!='\0') {
                    read();
                }
            }
        }
        if (SRC[I] != c) {
            err(mk(tag,SRC+I-1,1,lin,sep), "unterminated %s", what);
        }
        v1 = I;
        read();
    } else {
        while (1) {
            if (read_while(is_c, c, 1) < 0) {
                err(mk(tag,SRC+i0,n1,lin,sep), "unterminated %s", what);
            }
            v1 = I;
            int n2 = read_while(is_c, c, 0);
            if (n1 == n2) {
                break;
            }
        }
    }

    // what is inside is no separator of the tokens around
    SEP = sep;
    Tk tk = mk(tag, SRC+v0, v1-v0, lin, sep);
    tk.chr   = c;
    tk.multi = (n1 >= 3);
    return tk;
}

///////////////////////////////////////////////////////////////////////////////

Lex lexer_save (void) {
    Lex l = { FILENAME, FILE_CUR, SRC, LEN, I, LIN, SEP, END };
    return l;
}

void lexer_restore (Lex l) {
    FILENAME = l.file;
    FILE_CUR = l.idx;
    SRC = l.src;
    LEN = l.len;
    I   = l.i;
    LIN = l.lin;
    SEP = l.sep;
    END = l.end;
}

void lexer_init (const char* file, const char* src, size_t len) {
    if (NFILES == FILES_MAX) {
        fprintf(stderr, "atmos : too many source files\n");
        exit(1);
    }
    FILENAME = file;
    FILE_CUR = NFILES;
    FILES[NFILES++] = file;
    SRC = src;
    LEN = len;
    I   = 0;
    LIN = 1;
    SEP = 1;
    END = 0;
    // a NUL byte would end the source silently (review D-L11)
    const char* z = memchr(src, '\0', len);
    if (z != NULL) {
        int lin = 1;
        for (const char* c=src; c<z; c++) {
            lin += (*c == '\n');
        }
        err(mk(TK_SYM,"\\0",2,lin,1), "invalid character : NUL byte");
    }
}

static int lexer_token_ (Tk* tk) {
    while (!END && I<=LEN) {
        size_t i0 = I;
        int c = read();

        // spaces
        if (c!='\0' && isspace(c)) {
            continue;

        // comments
        } else if (c == ';') {
            comment();
            continue;

        // symbols:  {  (  ,  @  [  ]
        } else if (c!='\0' && strchr(SYMS,c)) {
            *tk = mk(TK_SYM, SRC+i0, 1, LIN, SEP);
            return 1;

        // symbols:  .  ...
        } else if (c == '.') {
            if (SRC[I]=='.' && SRC[I+1]=='.') {
                read();
                read();
                *tk = mk(TK_SYM, "...", 3, LIN, SEP);
            } else {
                *tk = mk(TK_SYM, ".", 1, LIN, SEP);
            }
            return 1;

        // operators:  +  >=  #
        } else if (is_op(c,0)) {
            // no operator is longer than OP_MAX: a long run of operator
            // characters is read in linear time (review D-L11)
            int n = 1;
            while (n<OP_MAX && is_op(SRC[I],0)) {
                read();
                n++;
            }
            int m = n;
            while (!contains(OPS, SRC+i0, m)) {
                if (m == 0) {
                    err(mk(TK_OP,SRC+i0,n,LIN,SEP), "invalid operator");
                }
                unread();
                m--;
            }
            *tk = mk(TK_OP, SRC+i0, m, LIN, SEP);
            return 1;

        // tags:  :X  :a.b.c
        } else if (c == ':') {
            if (SRC[I] == ':') {
                // `::x::`, a label (atmos-goto); `o::f()` was a method
                // call, which the parser refuses
                read();
                *tk = mk(TK_SYM, "::", 2, LIN, SEP);
            } else if (SRC[I] == '"') {
                // no tag has a quoted name: a text that is not a name
                // is a tag by its hash, `to.tag(s, :hash)` (atmos#174)
                err(mk(TK_TAG,SRC+i0,2,LIN,SEP), "invalid tag : expected a name (letters, digits, _ and .) : for any text, use to.tag(s, :hash)");
            } else {
                int n = 1 + read_while(is_tag, 0, 0);
                *tk = mk(TK_TAG, SRC+i0, n, LIN, SEP);
            }
            return 1;

        // keywords:  await  if
        // variables:  x  a_10
        } else if (isalpha(c) || c=='_') {
            int n = 1 + read_while(is_id, 0, 0);
            TkTag tag = contains(KEYS, SRC+i0, n) ? TK_KEY : TK_ID;
            *tk = mk(tag, SRC+i0, n, LIN, SEP);
            return 1;

        // numbers:  0xFF  10.1
        // clocks:   5s  300ms  2h30min
        } else if (isdigit(c)) {
            int n = 1 + read_while(is_num, 0, 0);
            // a dot belongs to the number only before a digit: `t@0.x`
            // is the field `x` of `t@0`
            {
                int hex = (n>1 && SRC[i0]=='0' && (SRC[i0+1]=='x' || SRC[i0+1]=='X'));
                for (int k=1; k<n; k++) {
                    int d = (unsigned char) SRC[i0+k+1];
                    if (SRC[i0+k]=='.' && !(hex ? isxdigit(d) : isdigit(d))) {
                        while (n > k) {
                            unread();
                            n--;
                        }
                        break;
                    }
                }
            }
            if (memchr(SRC+i0,'e',n) || memchr(SRC+i0,'E',n) ||
                memchr(SRC+i0,'p',n) || memchr(SRC+i0,'P',n))
            {
                n += read_while(is_exp, 0, 0);
            }
            *tk = mk(TK_NUM, SRC+i0, n, LIN, SEP);
            char* end;
            strtod(tk->str, &end);
            if (*end != '\0') {
                tk->clk = clock(tk->str);
                if (tk->clk < 0) {
                    err(*tk, "invalid number");
                }
                tk->tag = TK_CLK;
            }
            return 1;

        // natives:  `...`
        // strings:  "..."
        } else if (c=='`' || c=='"') {
            *tk = quoted(c);
            return 1;

        // bytes:  'c'  '\n'  '\x41'
        // the integer of one byte, with no type of its own; a string is
        // written between double quotes (atmos-strings #4)
        } else if (c == '\'') {
            Tk q = quoted(c);
            int n = q.len;
            char* b = (q.multi || q.len==0) ? (char*) q.str : str_decode(q, &n);
            if (q.multi || n!=1) {
                err(q, "invalid byte : expected one byte between single "
                       "quotes (a string is between double quotes)");
            }
            char* num = xalloc(8);
            snprintf(num, 8, "%d", (unsigned char) b[0]);
            *tk = mk(TK_NUM, num, strlen(num), q.lin, q.sep);
            return 1;

        // eof
        } else if (c == '\0') {
            *tk = mk(TK_EOF, "<eof>", 5, LIN, SEP);
            END = 1;
            return 1;

        // error
        } else {
            err(mk(TK_SYM,SRC+i0,1,LIN,SEP), "invalid character");
        }
    }
    return 0;
}

int lexer_token (Tk* tk) {
    SEMI = 0;
    int ret = lexer_token_(tk);
    tk->semi = SEMI;
    return ret;
}
