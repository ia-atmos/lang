#!/usr/bin/env python3
"""Migrates Atmos sources from the bitwise operators to the module `bit`
(atmos#214).

Usage, from the root of a port:
    python3 -I mig-bit.py [--apply] [dir ...]

With no --apply it only reports. A given file is migrated; below each
given directory (default `.`), it does not walk `.git`, `build`, vendored code (`deps`, `ext`), nor
another repository (a submodule: a directory with a `.git`, or a path of
`.gitmodules`); these are listed as not walked, and a directory given as an
argument is always walked. For each .atm file that uses a bitwise operator:
  - rewrites, by the precedence of the operators that are removed,
        a & b    as  bit.and(a, b)       ~a       as  bit.not(a)
        a | b    as  bit.or(a, b)        a << n   as  bit.shl(a, n)
        a ^ b    as  bit.xor(a, b)       a >> n   as  bit.shr(a, n)
        set x &= e  as  set x = bit.and(x, e)  (and |=, ^=, <<=, >>=)
    keeping the text of the operands; the parentheses that only grouped
    an operand are dropped (`(a & 1) == 0` is `bit.and(a, 1) == 0`);
  - adds `bit` to the imports when the file does not import it: to the
    first line that imports standard modules (`import math, string`), or
    as a new line `import bit` before the first statement after the
    leading comments;
  - SKIPS a file that declares a name `bit` (a variable, a function, a
    parameter): there, `import bit` is a compile error, and the file needs
    a rename by hand. Also skipped, and listed, an operator whose operands
    it cannot delimit (a `set ... &=` whose destination is evaluated twice
    is rewritten, and listed).
A `<<`/`>>` of an await pattern (`<<:X || :Y> && :Z>`) and a `&` that is
a constant (`&[1]`, `&x` at the start of an expression) are not operators
here and stay. The tokens are those of the compiler (src/compiler/lexer.c):
comments, strings, bytes and natives are not touched.
"""
import os
import re
import sys

STD = {"math", "string", "vector", "iter", "io", "os", "to", "is", "data", "bit"}

OPS = [
    "#", "=", "=>", "==", "!=", ">", "<", ">=", "<=", "||", "&&",
    "+", "-", "*", "/", "//", "%", "!", "++", "<++", "++>",
    "&", "|", "^", "~", "<<", ">>",
    "+=", "-=", "*=", "/=", "//=", "%=", "++=",
    "&=", "|=", "^=", "<<=", ">>=", "&&=", "||=",
    "??", "!?", "->", "-->", "<-", "<--",
]
OPCS = set("+-*/%><=|&?!#~^")
SYMS = set("{}()[],\\@")
KEYS = set("""abort await break catch context defer do else emit escape false
func if ifs import in lock loop match move mute nil on par pin return set
share skip solo spawn stage super Super task tasks test thread throw true
unpin unshare until val var watching where with while""".split())

FUNCS = {"&": "bit.and", "|": "bit.or", "^": "bit.xor",
         "<<": "bit.shl", ">>": "bit.shr", "~": "bit.not"}

# binary levels, from the weakest (src/compiler/parser.c, LEVELS, before
# atmos#214); 0 stands for every operator weaker than `|`
LEVEL = {
    "||": 0, "&&": 0, "==": 0, "!=": 0, "??": 0, "!?": 0,
    "<": 0, "<=": 0, ">": 0, ">=": 0,
    "|": 1, "^": 2, "&": 3, "<<": 4, ">>": 4,
    "++": 5, "<++": 5, "++>": 5, "+": 6, "-": 6,
    "*": 7, "/": 7, "//": 7, "%": 7,
}
PREFIX = {"-", "!", "#", "~", "&"}
LITKEYS = {"nil", "true", "false"}


class Tk:
    __slots__ = ("tag", "str", "a", "b", "sep", "lin")

    def __init__(self, tag, s, a, b, sep, lin):
        self.tag, self.str, self.a, self.b, self.sep, self.lin = tag, s, a, b, sep, lin

    def __repr__(self):
        return "%s:%r" % (self.tag, self.str)


class LexErr(Exception):
    pass


def lex(src):
    """The tokens of the compiler, with their offsets [a, b) and `sep`
    (a counter of the newlines and semicolons read so far)."""
    out = []
    i, n = 0, len(src)
    sep, lin = 1, 1

    def adv(j):
        nonlocal sep, lin
        seg = src[i:j]
        sep += seg.count("\n") + seg.count(";")
        lin += seg.count("\n")

    while i < n:
        c = src[i]
        if c.isspace():
            adv(i + 1); i += 1
        elif c == ";":
            j = i
            while j < n and src[j] == ";":
                j += 1
            k = j - i
            if k == 1:
                adv(j); i = j
            elif k == 2:
                e = src.find("\n", j)
                e = n if e < 0 else e
                adv(e); i = e
            else:
                # ;;; ... ;;; nests with longer delimiters
                stk = [k]
                p = j
                while stk:
                    q = src.find(";;;", p)
                    if q < 0:
                        raise LexErr("unterminated comment")
                    r = q
                    while r < n and src[r] == ";":
                        r += 1
                    m = r - q
                    if m >= stk[-1]:
                        if m == stk[-1]:
                            stk.pop()
                        else:
                            stk.append(m)
                    p = r
                adv(p); i = p
        elif c in SYMS:
            adv(i + 1)
            out.append(Tk("sym", c, i, i + 1, sep, lin)); i += 1
        elif c == ".":
            j = i + 3 if src.startswith("...", i) else i + 1
            adv(j)
            out.append(Tk("sym", src[i:j], i, j, sep, lin)); i = j
        elif c in OPCS:
            m = 1
            while m < 3 and i + m < n and src[i + m] in OPCS:
                m += 1
            while m > 0 and src[i:i + m] not in OPS:
                m -= 1
            if m == 0:
                raise LexErr("invalid operator at %d" % lin)
            adv(i + m)
            out.append(Tk("op", src[i:i + m], i, i + m, sep, lin)); i += m
        elif c == ":":
            j = i + 1
            while j < n and (src[j].isalnum() or src[j] in "_."):
                j += 1
            adv(j)
            out.append(Tk("tag", src[i:j], i, j, sep, lin)); i = j
        elif c.isalpha() or c == "_":
            j = i + 1
            while j < n and (src[j].isalnum() or src[j] == "_"):
                j += 1
            w = src[i:j]
            adv(j)
            out.append(Tk("key" if w in KEYS else "id", w, i, j, sep, lin)); i = j
        elif c.isdigit():
            j = i + 1
            while j < n and (src[j].isalnum() or src[j] == "."):
                j += 1
            hexa = src[i:i + 2] in ("0x", "0X")
            for k in range(i + 1, j):
                if src[k] == ".":
                    d = src[k + 1] if k + 1 < n else ""
                    if not (d in "0123456789abcdefABCDEF" if hexa else d.isdigit()) or d == "":
                        j = k
                        break
            if any(x in src[i:j] for x in "eEpP") and not hexa or \
               (hexa and any(x in src[i:j] for x in "pP")):
                while j < n and (src[j].isalnum() or src[j] in ".-+"):
                    j += 1
            adv(j)
            out.append(Tk("num", src[i:j], i, j, sep, lin)); i = j
        elif c in "`\"'":
            j = i
            while j < n and src[j] == c:
                j += 1
            k = j - i
            if k == 2:
                e = j
            elif k == 1:
                e = j
                while True:
                    if e >= n or src[e] == "\n":
                        raise LexErr("unterminated string at %d" % lin)
                    if src[e] == "\\" and c != "`":
                        e += 2
                        continue
                    if src[e] == c:
                        e += 1
                        break
                    e += 1
            else:
                e = j
                while True:
                    q = src.find(c * k, e)
                    if q < 0:
                        raise LexErr("unterminated string at %d" % lin)
                    r = q
                    while r < n and src[r] == c:
                        r += 1
                    if r - q == k:
                        e = r
                        break
                    e = r
            adv(i + 1)
            s0 = sep
            l0 = lin
            adv_to = e
            seg = src[i + 1:adv_to]
            sep += seg.count("\n") + seg.count(";")
            lin += seg.count("\n")
            out.append(Tk("nat" if c == "`" else "str", src[i:e], i, e, s0, l0)); i = e
        else:
            raise LexErr("invalid character at %d" % lin)
    out.append(Tk("eof", "", n, n, sep, lin))
    return out


class Fail(Exception):
    pass


class Doc:
    def __init__(self, src):
        self.src = src
        self.t = lex(src)
        self.match = {}
        stk = []
        for k, x in enumerate(self.t):
            if x.tag == "sym" and x.str in "([{":
                stk.append(k)
            elif x.tag == "sym" and x.str in ")]}":
                if stk:
                    o = stk.pop()
                    self.match[o] = k
                    self.match[k] = o

    def tk(self, k):
        return self.t[k]

    def ends_operand(self, k):
        x = self.t[k]
        if x.tag == "op" and x.str in ("#", "+") and k > 0 and \
                self.t[k - 1].str == "@" and self.t[k - 1].b == x.a:
            # t@#  t@+
            return True
        return x.tag in ("id", "num", "str", "nat", "tag") or \
            (x.tag == "key" and x.str in LITKEYS) or \
            (x.tag == "sym" and x.str in (")", "]", "}", "..."))

    def binary(self, k):
        """Whether the operator at k is binary: its left operand ends on
        the same line, before it."""
        x = self.t[k]
        if x.tag != "op" or x.str not in LEVEL:
            return False
        return k > 0 and self.t[k - 1].sep == x.sep and self.ends_operand(k - 1)

    # forward: [k, ret) is one operand

    def group(self, k):
        if k not in self.match:
            raise Fail("unbalanced")
        return self.match[k] + 1

    def primary(self, k):
        x = self.t[k]
        if x.tag in ("num", "str", "nat", "id"):
            return k + 1
        if x.tag == "key" and x.str in LITKEYS:
            return k + 1
        if x.tag == "sym" and x.str == "...":
            return k + 1
        if x.tag == "tag":
            k += 1
            y = self.t[k]
            if y.sep == x.sep and y.str == "[":
                return self.group(k)
            if y.sep == x.sep and y.str == "&" and self.t[k + 1].str == "[":
                return self.group(k + 1)
            return k
        if x.tag == "sym" and x.str in "([":
            return self.group(k)
        if x.tag == "op" and x.str == "&" and self.t[k + 1].str == "[":
            return self.group(k + 1)
        if x.tag == "sym" and x.str == "\\":
            # \op  \x {...}  \(a,b) {...}  \:T ... {...}
            k += 1
            if self.t[k].tag == "op":
                return k + 1
            while self.t[k].str != "{":
                if self.t[k].str in "([":
                    k = self.group(k)
                elif self.t[k].tag in ("id", "tag"):
                    k += 1
                else:
                    raise Fail("lambda")
            return self.group(k)
        if x.tag == "key" and x.str in ("ifs", "do", "match"):
            # ifs {...}  do {...}  match e {...}
            j = k + 1
            while self.t[j].str != "{":
                if self.t[j].str in "([":
                    j = self.group(j)
                elif self.t[j].tag == "eof" or self.t[j].str in ("}", ")", "]"):
                    raise Fail(x.str)
                else:
                    j += 1
            return self.group(j)
        if x.tag == "key" and x.str == "func":
            k += 1
            while self.t[k].str != "{":
                if self.t[k].str == "(":
                    k = self.group(k)
                elif self.t[k].tag in ("id", "tag") or self.t[k].str == ".":
                    k += 1
                else:
                    raise Fail("func")
            return self.group(k)
        raise Fail("operand '%s'" % x.str)

    def postfix(self, k, pipes=True):
        while True:
            x = self.t[k]
            p = self.t[k - 1]
            if x.tag == "sym" and x.str == "(" and x.sep == p.sep:
                k = self.group(k)
            elif x.tag == "op" and x.str == "&" and x.sep == p.sep and \
                    self.t[k + 1].str == "[" and self.t[k + 1].sep == x.sep:
                k = self.group(k + 1)
            elif x.tag == "sym" and x.str == ".":
                k += 2
            elif x.tag == "sym" and x.str == "@":
                k += 1
                y = self.t[k]
                if y.str == "(":
                    k = self.group(k)
                elif y.tag == "op" and y.str in ("#", "+", "-"):
                    k += 1
                    if self.t[k].tag == "num" and self.t[k].sep == y.sep and \
                            self.t[k].a == y.b:
                        k += 1
                else:
                    k += 1
            elif pipes and x.tag == "op" and x.str == "->":
                k = self.postfix(self.primary(k + 1), pipes=False)
            elif pipes and x.tag == "op" and x.str == "<-":
                k = self.unary(k + 1)
            else:
                return k

    def unary(self, k, pipes=True):
        while self.t[k].tag == "op" and self.t[k].str in PREFIX and \
                not (self.t[k].str == "&" and self.t[k + 1].str == "["):
            k += 1
        return self.postfix(self.primary(k), pipes)

    def right(self, k, lvl):
        """The right operand of a binary operator of level `lvl`."""
        k = self.unary(k)
        while True:
            x = self.t[k]
            if x.tag == "op" and LEVEL.get(x.str, -1) > lvl and \
                    not (x.str == "&" and x.sep != self.t[k - 1].sep):
                k = self.unary(k + 1)
            else:
                return k

    def expr(self, k):
        """A whole expression with binary operators of any level."""
        k = self.unary(k)
        while True:
            x = self.t[k]
            if x.tag == "op" and x.str in LEVEL and \
                    not (x.str == "&" and x.sep != self.t[k - 1].sep):
                k = self.unary(k + 1)
            elif x.tag == "op" and x.str in ("-->", "<--"):
                k = self.unary(k + 1)
            else:
                return k

    # backward: the first token of the left operand of the operator at op

    def left(self, op, lvl):
        k = op - 1
        while True:
            x = self.t[k]
            if x.tag == "sym" and x.str in ")]}":
                k = self.match.get(k, None)
                if k is None:
                    raise Fail("unbalanced")
            # k is the first token of a piece of the operand: may the
            # token before it continue the operand?
            if k == 0:
                return 0
            p = self.t[k - 1]
            cur = self.t[k]
            # an operator of the operand takes the operand before it
            if cur.tag == "op" and (cur.str in ("->", "<-") or
                                    (cur.str in LEVEL and self.binary(k))):
                k -= 1
                continue
            # a lambda, `\(v) {...}`, `\x {...}`, `\{...}`, `\:T x {...}`
            if cur.tag == "sym" and cur.str == "{":
                j = k - 1
                if self.t[j].str == ")" and j in self.match:
                    j = self.match[j] - 1
                elif self.t[j].tag == "id":
                    j -= 1
                if self.t[j].tag == "tag":
                    j -= 1
                if self.t[j].str == "\\":
                    k = j
                    continue
                if self.t[j].str == "func":
                    k = j
                    continue
                return k
            call = cur.tag == "sym" and cur.str == "(" and cur.sep == p.sep
            sfx = cur.tag == "sym" and cur.str in ("@", ".")
            if p.sep != cur.sep and not sfx and \
                    not (p.tag == "op" and LEVEL.get(p.str, -1) > lvl and p.str != "&"):
                # a line break: the operand ends, unless an operator
                # that binds more strongly ends the line before
                return k
            if p.tag == "op":
                if p.str in ("->", "<-"):
                    k -= 1
                    continue
                if p.str in LEVEL and self.binary(k - 1):
                    if LEVEL[p.str] > lvl:
                        k -= 1
                        continue
                    return k
                if p.str in PREFIX:
                    k -= 1
                    continue
                return k
            if p.tag == "sym" and p.str in ("@", "."):
                k -= 1
                continue
            if p.tag == "sym" and p.str in (")", "]", "}"):
                # `f(x)(y)`, `(t)@i`, `(t).x`
                if call or sfx:
                    k -= 1
                    continue
                return k
            if p.tag in ("id", "num", "str", "nat", "tag") or \
                    (p.tag == "key" and p.str in LITKEYS):
                # `f(x)`, `t@i`, `x.f`, `:T [...]`
                if call or sfx or (p.tag == "tag" and cur.str == "[" and cur.sep == p.sep):
                    k -= 1
                    continue
                return k
            return k


def strip(doc, a, b):
    """The text of tokens [a, b), without parentheses that only group."""
    t = doc.t
    if t[a].str == "(" and doc.match.get(a) == b - 1:
        try:
            # `(a, b)` is a list: a comma of the group itself stays
            if doc.expr(a + 1) == b - 1:
                return strip(doc, a + 1, b - 1)
        except Fail:
            pass
    return doc.src[t[a].a:t[b - 1].b]


def is_pattern_shift(doc, k):
    """`<<`/`>>` of a nested await pattern, not an operator."""
    x = doc.t[k]
    if x.str == "<<":
        nx = doc.t[k + 1]
        return nx.tag == "tag" or nx.str in ("!", "<")
    if x.str == ">>":
        pv = doc.t[k - 1]
        return pv.tag == "tag" or pv.str == ">" or not doc.binary(k)
    return False


def next_site(doc):
    """The next operator to rewrite: `~` (the last), then the binary ones
    from the strongest, the leftmost first; then a compound `set`."""
    t = doc.t
    nots = [k for k, x in enumerate(t) if x.tag == "op" and x.str == "~"]
    if nots:
        return ("~", nots[-1])
    for ops in (("<<", ">>"), ("&",), ("^",), ("|",)):
        for k, x in enumerate(t):
            if x.tag == "op" and x.str in ops and doc.binary(k) and \
                    not is_pattern_shift(doc, k) and \
                    not (x.str == "&" and t[k + 1].str == "[" and t[k + 1].sep == x.sep):
                return ("bin", k)
    for k, x in enumerate(t):
        if x.tag == "op" and x.str in ("&=", "|=", "^=", "<<=", ">>="):
            return ("set", k)
    return None


def rewrite_once(doc, site, skip):
    kind, k = site
    t, src = doc.t, doc.src
    x = t[k]
    if kind == "~":
        e = doc.unary(k + 1, pipes=False)
        arg = strip(doc, k + 1, e)
        return src[:x.a] + "bit.not(" + arg + ")" + src[t[e - 1].b:]
    if kind == "bin":
        lvl = LEVEL[x.str]
        a = doc.left(k, lvl)
        e = doc.right(k + 1, lvl)
        la = strip(doc, a, k)
        rb = strip(doc, k + 1, e)
        # a line break after the operator stays, after the comma
        gap = src[x.b:t[k + 1].a]
        gap = gap if "\n" in gap else " "
        return src[:t[a].a] + "%s(%s,%s%s)" % (FUNCS[x.str], la, gap, rb) + src[t[e - 1].b:]
    # set dst op= e
    s = k - 1
    while s >= 0 and not (t[s].tag == "key" and t[s].str == "set"):
        s -= 1
    if s < 0 or t[s].sep != x.sep:
        raise Fail("compound")
    dst = src[t[s + 1].a:t[k - 1].b]
    if any(y.str == "," for y in t[s + 1:k]):
        raise Fail("compound list")
    e = doc.expr(k + 1)
    val = src[t[k + 1].a:t[e - 1].b]
    op = x.str[:-1]
    skip.append(("twice", x.lin, "set %s %s= ..." % (dst, op)))
    return src[:x.a] + "= %s(%s, %s)" % (FUNCS[op], dst, val) + src[t[e - 1].b:]


def unparen(src):
    """`(bit.and(a, b))` where the parentheses only group: the call."""
    while True:
        doc = Doc(src)
        t = doc.t
        done = True
        for k, x in enumerate(t):
            if x.str != "(" or x.tag != "sym" or k + 4 >= len(t):
                continue
            if not (t[k + 1].str == "bit" and t[k + 2].str == "." and
                    t[k + 3].str in ("and", "or", "xor", "not", "shl", "shr") and
                    t[k + 4].str == "("):
                continue
            c = doc.match.get(k + 4)
            if c is None or doc.match.get(k) != c + 1:
                continue
            p = t[k - 1] if k > 0 else None
            ok = p is None or p.sep != x.sep or \
                (p.tag == "sym" and p.str in ("(", "[", ",", "{")) or \
                (p.tag == "op" and p.str in LEVEL and doc.binary(k - 1)) or \
                (p.tag == "op" and p.str in ("-", "!", "#", "=", "=>",
                    "+=", "-=", "*=", "/=", "//=", "%=", "++=")) or \
                (p.tag == "key" and p.str in ("if", "until", "while", "return"))
            if not ok:
                continue
            src = src[:x.a] + src[t[k + 1].a:t[c].b] + src[t[c + 1].b:]
            done = False
            break
        if done:
            return src


def decl_bit(src):
    """Lines that declare a name `bit`."""
    doc = Doc(src)
    t = doc.t
    out = []
    for k, x in enumerate(t):
        if x.tag != "id" or x.str != "bit":
            continue
        p = t[k - 1] if k > 0 else None
        nx = t[k + 1]
        if nx.str == ".":
            continue
        if p is not None and p.str in (".", "@"):
            continue
        if p is not None and (p.str in ("val", "var", "pin", "func", "task", ",", "(", "\\", "loop")):
            if p.str in (",", "("):
                # a parameter, or `val a, bit = ...`: look back to the
                # head of the list
                j = k - 1
                while j >= 0 and t[j].sep == x.sep and t[j].str not in ("val", "var", "pin", "func", "task", "\\", "loop", "{", "="):
                    j -= 1
                if j < 0 or t[j].str not in ("val", "var", "pin", "func", "task", "\\", "loop"):
                    continue
            out.append(x.lin)
    return out


IMPORT = re.compile(r"^(\s*import\s+)([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)(\s*(?:;.*)?)$")


def imports_bit(lines):
    for line in lines:
        m = IMPORT.match(line)
        if m and "bit" in [x.strip() for x in m.group(2).split(",")]:
            return True
    return False


def add_import(lines):
    for i, line in enumerate(lines):
        m = IMPORT.match(line)
        if m:
            mods = [x.strip() for x in m.group(2).split(",")]
            if all(x in STD for x in mods):
                lines[i] = m.group(1) + m.group(2) + ", bit" + m.group(3)
                return
    i = 0
    while i < len(lines) and (lines[i].strip() == "" or lines[i].lstrip().startswith(";;")):
        i += 1
    lines.insert(i, "import bit")


def has_ops(doc):
    t = doc.t
    for k, x in enumerate(t):
        if x.tag != "op":
            continue
        if x.str in ("~", "&=", "|=", "^=", "<<=", ">>="):
            return True
        if x.str in ("|", "^", "<<", ">>", "&") and doc.binary(k) and \
                not is_pattern_shift(doc, k) and \
                not (x.str == "&" and t[k + 1].str == "[" and t[k + 1].sep == x.sep):
            return True
    return False


def migrate(src):
    """(new source, number of rewritten operators, notes)."""
    notes = []
    n = 0
    while True:
        doc = Doc(src)
        site = next_site(doc)
        if site is None:
            break
        try:
            src = rewrite_once(doc, site, notes)
        except Fail as e:
            raise Fail("line %d: '%s': %s" % (doc.t[site[1]].lin, doc.t[site[1]].str, e))
        n += 1
        if n > 100000:
            raise Fail("no progress")
    if n > 0:
        src = unparen(src)
    return src, n, notes


def walk(top, notwalked):
    if os.path.isfile(top):
        yield top
        return
    for d, ds, fs in os.walk(top):
        keep = []
        for x in sorted(ds):
            p = os.path.join(d, x)
            if x in (".git", "build", "deps", "ext") or \
                    os.path.exists(os.path.join(p, ".git")):
                notwalked.append(p)
            else:
                keep.append(x)
        ds[:] = keep
        for f in sorted(fs):
            if f.endswith(".atm"):
                yield os.path.join(d, f)


def submodules(top):
    p = os.path.join(top, ".gitmodules")
    if not os.path.exists(p):
        return set()
    out = set()
    for line in open(p, encoding="utf-8"):
        m = re.match(r"\s*path\s*=\s*(.+?)\s*$", line)
        if m:
            out.add(os.path.normpath(os.path.join(top, m.group(1))))
    return out


def main(argv):
    apply = "--apply" in argv
    dirs = [a for a in argv if a != "--apply"] or ["."]
    total = 0
    files = 0
    skipped = []
    failed = []
    notes = []
    notwalked = []
    for top in dirs:
        subs = submodules(top)
        for p in walk(top, notwalked):
            if any(os.path.normpath(p).startswith(s + os.sep) for s in subs):
                continue
            src = open(p, encoding="utf-8").read()
            if not re.search(r"[&|^~]|<<|>>", src):
                continue
            try:
                if not has_ops(Doc(src)):
                    continue
            except LexErr as e:
                failed.append((p, "lexer: %s" % e))
                continue
            decl = decl_bit(src)
            if decl:
                skipped.append((p, decl))
                continue
            try:
                new, n, ns = migrate(src)
            except (Fail, LexErr) as e:
                failed.append((p, str(e)))
                continue
            lines = new.split("\n")
            if not imports_bit(lines):
                add_import(lines)
            new = "\n".join(lines)
            total += n
            files += 1
            for kind, lin, what in ns:
                notes.append((p, lin, what))
            print("%s: %d" % (p, n))
            if apply:
                open(p, "w", encoding="utf-8").write(new)
    print("rewritten: %d operators in %d files%s" % (total, files, "" if apply else " (report only: --apply to write)"))
    for p, lin, what in notes:
        print("CHECK %s:%d: %s (the destination is evaluated twice)" % (p, lin, what))
    for p, decl in skipped:
        print("SKIPPED %s: declares 'bit' at line %s: rename it by hand" % (p, ", ".join(map(str, decl))))
    for p, why in failed:
        print("FAILED %s: %s" % (p, why))
    for p in notwalked:
        print("not walked: %s" % p)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
