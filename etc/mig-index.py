#!/usr/bin/env python3
"""Migrates Atmos sources from the indexing with `@` to `[...]` (atmos-index,
lang .claude/plans/261221-index.md, step 2 of #10).

Usage, from the root of a port:
    python3 -I mig-index.py [--apply] [--ext .atm,.md] [path ...]

With no --apply it only reports the counts. A path is a file or a
directory (default `.`); below a directory it does not walk `.git`,
`build`, vendored code (`deps`, `ext`), nor another repository (a
submodule). By default only `.atm` files are taken; `--ext .atm,.md` also
takes Markdown, where only fenced code blocks and inline code spans are
rewritten. Outside comments, strings and native code, it rewrites:
  - an index, `@` right after a value (a name, a number, `)`, `]`, `}`,
    `"`, or another index): `t@i` -> `t[i]`, `t@0` -> `t[0]`, `t@:x` ->
    `t[:x]`, `t@(e)` -> `t[e]`, `t@(i, j)` -> `t[i, j]`, `t@#` -> `t[#]`,
    `t@+` -> `t[+]`, `("abc")@1` -> `("abc")[1]`; `t@0.x` -> `t[0].x`;
  - a computed key of a constructor, `@` after `[` or `,` inside `[...]`:
    `[@k=v]` -> `[.[k]=v]`, `[@(e)=v]` -> `[.[e]=v]`, `[@:t=v]` ->
    `[.[:t]=v]`;
  - a call with a table and no parentheses, `f [..]` (a value, a space,
    and `[` in the same line): `f [..]` -> `f([..])`, also `await f [x]`,
    `spawn T [x]`; `:X [..]` (a tag) and `f &[..]` stay.
A place keeps its `@`: `spawn @ts`, `emit @t`, `await @t`, `on @b`,
`:any @ts`, `<@t ...>`, `!@t` (a `@` after a space or a symbol that is not
a value).
It REPORTS each `@` it does not take as an index nor as a key nor as a
place (none is expected), with the file and the line.
"""
import os
import re
import sys

KEYS = {
    "abort", "await", "break", "catch", "context", "defer", "do", "else",
    "emit", "escape", "false", "func", "goto", "if", "ifs", "import", "in",
    "lock", "loop", "match", "monitor", "move", "mute", "nil", "on", "par",
    "pin", "pub", "return", "set", "skip", "solo", "spawn", "stage", "super",
    "Super", "task", "tasks", "test", "thread", "throw", "true",
    "unmonitor", "unpin", "until", "val", "var", "watching", "where", "with",
    "while",
}
# keywords that are values: a `[` after them in the same line is an index
VALS = {"pub", "nil", "true", "false"}
IDC = re.compile(r"[A-Za-z0-9_]")
SKIP_DIRS = {".git", "build", "deps", "ext", "node_modules"}


def run_of(src, i, c):
    j = i
    while j < len(src) and src[j] == c:
        j += 1
    return j - i


def quoted_end(src, i):
    """The index after the string or native that starts at `i`."""
    c = src[i]
    n = run_of(src, i, c)
    if n == 2:
        return i + 2
    if n == 1:
        j = i + 1
        while j < len(src) and src[j] != c and src[j] != "\n":
            if src[j] == "\\" and c != "`":
                j += 1
            j += 1
        return j + 1
    j = i + n
    while j < len(src):
        if src[j] == c:
            m = run_of(src, j, c)
            if m == n:
                return j + m
            j += m
        else:
            j += 1
    return j


def comment_end(src, i):
    """The index after the comment that starts at `i` (`;;` or `;;;`)."""
    n = run_of(src, i, ";")
    if n >= 3:
        j = src.find(";" * n, i + n)
        while j >= 0 and run_of(src, j, ";") != n:
            j = src.find(";" * n, j + run_of(src, j, ";"))
        return len(src) if j < 0 else j + n
    j = src.find("\n", i)
    return len(src) if j < 0 else j


def char_end(src, i):
    """A byte literal `'c'`, `'\\n'`: the index after it, or None."""
    if src[i] != "'":
        return None
    if i + 2 < len(src) and src[i + 1] == "\\" and src[i + 3:i + 4] == "'":
        return i + 4
    if i + 2 < len(src) and src[i + 1] not in "'\n" and src[i + 2] == "'":
        return i + 3
    return None


def mask(src):
    """A copy of `src` with comments, strings, natives and byte literals
    blanked (newlines kept), so that offsets match."""
    out = list(src)
    i = 0
    n = len(src)
    while i < n:
        c = src[i]
        if c == ";" and src.startswith(";;", i):
            j = comment_end(src, i)
        elif c in "\"`":
            j = quoted_end(src, i)
            # the quotes stay, so that `"abc"@1` is seen as after a value
            for k in range(i + 1, min(j, n) - 1):
                if out[k] != "\n":
                    out[k] = " "
            i = j
            continue
        elif c == "'" and char_end(src, i) is not None:
            j = char_end(src, i)
            for k in range(i + 1, j - 1):
                out[k] = " "
            out[i] = out[j - 1] = "'"
            i = j
            continue
        else:
            i += 1
            continue
        for k in range(i, min(j, n)):
            if out[k] != "\n":
                out[k] = " "
        i = j
    return "".join(out)


def match_close(m, i):
    """`m[i]` is `(` or `[`: the index of its match in the masked text."""
    op = m[i]
    cl = ")" if op == "(" else "]"
    d = 0
    for j in range(i, len(m)):
        if m[j] in "([{":
            d += 1
        elif m[j] in ")]}":
            d -= 1
            if d == 0:
                return j if m[j] == cl else None
    return None


def word_before(m, i):
    """The word that ends right before `i` (spaces skipped), or ''."""
    j = i - 1
    while j >= 0 and m[j] in " \t":
        j -= 1
    k = j
    while k >= 0 and IDC.match(m[k]):
        k -= 1
    return m[k + 1:j + 1], k


def operand(m, i):
    """The operand of an `@` at `i - 1`: (end, kind) or None. Kinds:
    'paren' (the parentheses are dropped), 'plain' (taken as is)."""
    if i >= len(m):
        return None
    c = m[i]
    if c == "(":
        j = match_close(m, i)
        return None if j is None else (j + 1, "paren")
    if c in "#+":
        return (i + 1, "plain")
    if c == '"':
        j = m.find('"', i + 1)
        return None if j < 0 else (j + 1, "plain")
    if c == ":":
        j = i + 1
        while j < len(m) and (IDC.match(m[j]) or m[j] == "."):
            j += 1
        # a trailing dot is not part of the tag
        while m[j - 1] == ".":
            j -= 1
        return (j, "plain")
    if c.isdigit():
        j = i
        if m.startswith(("0x", "0X"), i):
            j = i + 2
            while j < len(m) and re.match(r"[0-9A-Fa-f_]", m[j]):
                j += 1
            return (j, "plain")
        while j < len(m) and (m[j].isdigit() or m[j] == "_"):
            j += 1
        # a dot belongs to the number only before a digit (`t@0.x`)
        if j + 1 < len(m) and m[j] == "." and m[j + 1].isdigit():
            j += 1
            while j < len(m) and m[j].isdigit():
                j += 1
        return (j, "plain")
    if IDC.match(c):
        j = i
        while j < len(m) and IDC.match(m[j]):
            j += 1
        return (j, "plain")
    return None


def innermost(m, i):
    """The innermost open bracket before `i`, or ''."""
    d = {")": "(", "]": "[", "}": "{"}
    st = []
    for k in range(i):
        ch = m[k]
        if ch in "([{":
            st.append(ch)
        elif ch in ")]}":
            if st and st[-1] == d[ch]:
                st.pop()
    return st[-1] if st else ""


def prev_sym(m, i):
    """The last non-space character before `i`, across lines, and its
    index."""
    j = i - 1
    while j >= 0 and m[j] in " \t\r\n":
        j -= 1
    return (m[j] if j >= 0 else ""), j


def value_end(m, j):
    """Whether the character at `j` ends a value: a name that is not a
    keyword (or a keyword that is a value), a number, `)`, `]`, `}`, a
    string or a byte literal."""
    if j < 0:
        return False
    c = m[j]
    if c in ")]}\"'":
        return True
    if IDC.match(c):
        w, k = word_before(m, j + 1)
        # back over a dotted name: `:X.Y` is a tag, `t.x` a value
        b = j
        while b >= 0 and (IDC.match(m[b]) or m[b] == "."):
            b -= 1
        if b >= 0 and m[b] == ":":
            return False  # a tag
        if k >= 0 and m[k] == "." and not (k >= 1 and m[k - 1] == "."):
            return True  # a field: `t.loop`
        if w in KEYS and w not in VALS:
            return False
        return True
    return False


def rewrite(src, rep, prose=False, md=False):
    """Rewrites a source of Atmos; `rep(kind, offset, text)` gets each
    change and each `@` left unexplained."""
    edits = []  # (start, end, text)
    m = mask(src)
    n = len(m)
    # 1. `@`: index, key, or place
    for i in range(n):
        if m[i] != "@":
            continue
        if md and re.match(r"@[0-9a-f]{7,40}\b", m[i:i + 42]):
            # a commit in prose, `lang@5b25d89`
            continue
        if i + 1 < n and m[i + 1] in " \t":
            # `t @ (e)`: an index with spaces (a place has no space)
            p, pj = prev_sym(m, i)
            k = i + 1
            while k < n and m[k] in " \t":
                k += 1
            op = operand(m, k)
            if pj >= 0 and m[pj] != "\n" and "\n" not in m[pj:i] and \
               value_end(m, pj) and op is not None:
                j, kind = op
                inner = src[k + 1:j - 1] if kind == "paren" else src[k:j]
                edits.append((pj + 1, j, "[" + inner + "]", "index",
                              src[pj + 1:j]))
            else:
                rep("unknown", i, src[i:i + 12])
            continue
        before = m[i - 1] if i > 0 else ""
        is_val = (before != "" and before not in " \t\r\n" and
                  value_end(m, i - 1)) or before in "#+"
        if before in "#+":
            # `t@#@1`, `t@+@1`: only after an index
            is_val = i >= 2 and m[i - 2] == "@"
        op = operand(m, i + 1)
        if is_val:
            if op is None:
                rep("unknown", i, src[i:i + 12])
                continue
            j, kind = op
            inner = src[i + 2:j - 1] if kind == "paren" else src[i + 1:j]
            edits.append((i, j, "[" + inner + "]", "index", src[i:j]))
            continue
        p, pj = prev_sym(m, i)
        if p in "[," and innermost(m, i) == "[" and op is not None:
            j, kind = op
            k = j
            while k < n and m[k] in " \t":
                k += 1
            if k < n and m[k] == "=" and m[k + 1:k + 2] != "=":
                inner = src[i + 2:j - 1] if kind == "paren" else src[i + 1:j]
                edits.append((i, j, ".[" + inner + "]", "key", src[i:j]))
                continue
        # a place: after a keyword, a tag, a space, `(`, `<`, `!`, `|`
        w, _ = word_before(m, i)
        if before in " \t\r\n(<!|" or w in KEYS:
            continue
        rep("unknown", i, src[i:i + 12])
    # 2. `f [..]`: a call with a table and no parentheses
    for i in range(1, n):
        if m[i] != "[" or m[i - 1] not in " \t":
            continue
        j = i - 1
        while j >= 0 and m[j] in " \t":
            j -= 1
        if j < 0 or m[j] == "\n":
            continue
        if m[j] == "&":
            continue
        if not value_end(m, j) or m[j] in "}\"'":
            # `}`: a block; a string or a byte is not a prefix
            continue
        if md and re.fullmatch(r"[A-Z][A-Z0-9_]*", word_before(m, j + 1)[0]) \
                and re.fullmatch(r"[A-Z][A-Z0-9_ .|-]*", m[i + 1:match_close(m, i) or i + 1] or "-"):
            # a usage line in prose, `FRAMES [ORDERS]`
            continue
        if prose and m[j] == "]":
            # a signature in prose, `[path: string,] [rect: Rect]`
            continue
        if IDC.match(m[j]) and m[j].isdigit():
            w, k = word_before(m, j + 1)
            if w.isdigit() or re.fullmatch(r"\d[\w.]*", w or ""):
                continue
        k = match_close(m, i)
        if k is None:
            rep("unknown", i, src[j:i + 12])
            continue
        if m[i + 1:k].lstrip()[:1] in (",", "<"):
            # a signature in prose, `f(a [, b])`, `[<options>]`
            continue
        if prose and re.search(r"\w: ", src[i + 1:k]):
            # a signature in prose, `draw [rect: Rect]`
            continue
        edits.append((j + 1, i, "(", "call", src[j:k + 1].split("\n")[0]))
        edits.append((k + 1, k + 1, ")", None, j + 1))
    # an edit inside a replaced range waits for the next pass
    spans = [(s, e) for (s, e, t, k, x) in edits if e > s]
    keep = []
    for ed in edits:
        s, e = ed[0], ed[1]
        inside = any(a < s < b or a < e < b or (a < s and e <= b) or
                     (a <= s and e < b)
                     for (a, b) in spans if (a, b) != (s, e))
        if not inside:
            keep.append(ed)
    # a call keeps its `(` and its `)` together
    opens = {ed[0] for ed in keep if ed[3] == "call"}
    closes = {ed[4] for ed in keep if ed[3] is None}
    keep = [ed for ed in keep
            if not (ed[3] == "call" and ed[0] not in closes) and
            not (ed[3] is None and ed[4] not in opens)]
    out = src
    for s, e, t, k, x in sorted(keep, key=lambda y: (y[0], y[1]),
                                reverse=True):
        out = out[:s] + t + out[e:]
        if k is not None:
            rep(k, s, x)
    return out


def rewrite_all(src, rep, prose=False, md=False):
    """Passes until nothing changes: an index inside an index."""
    for _ in range(16):
        new = rewrite(src, rep, prose, md)
        if new == src:
            return new
        src = new
    return src


FENCE = re.compile(r"^(\s*)(`{3,}|~{3,})(.*)$")


def rewrite_md(src, rep):
    """Only fenced code blocks (`atmos`, `atm`, or none) and inline code
    spans of Markdown."""
    lines = src.split("\n")
    out = []
    i = 0
    while i < len(lines):
        f = FENCE.match(lines[i])
        if f:
            fence = f.group(2)
            lang = f.group(3).strip()
            j = i + 1
            while j < len(lines) and not lines[j].strip().startswith(fence):
                j += 1
            body = "\n".join(lines[i + 1:j])
            # a grammar (`x´ quotes) is not code
            if lang in ("", "atmos", "atm", "ceu") and "\u00b4" not in body:
                body = rewrite_all(body, rep, md=True)
            out.append(lines[i])
            if j > i + 1:
                out.extend(body.split("\n"))
            if j < len(lines):
                out.append(lines[j])
            i = j + 1
            continue
        out.append(re.sub(r"`([^`\n]+)`",
                          lambda mm: "`" + rewrite_all(mm.group(1), rep, True, True) + "`",
                          lines[i]))
        i += 1
    return "\n".join(out)


def files(paths, exts):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for root, dirs, fs in os.walk(p):
            keep = []
            for d in dirs:
                full = os.path.join(root, d)
                if d in SKIP_DIRS or os.path.exists(os.path.join(full, ".git")):
                    print("not walked:", full)
                    continue
                keep.append(d)
            dirs[:] = sorted(keep)
            for f in sorted(fs):
                if os.path.splitext(f)[1] in exts:
                    yield os.path.join(root, f)


def main(argv):
    apply = "--apply" in argv
    exts = {".atm"}
    paths = []
    it = iter(argv)
    for a in it:
        if a == "--apply":
            continue
        if a == "--ext":
            exts = set(next(it).split(","))
            continue
        paths.append(a)
    if not paths:
        paths = ["."]
    tot = {"index": 0, "key": 0, "call": 0, "unknown": 0}
    changed = 0
    for path in files(paths, exts):
        src = open(path, encoding="utf-8", errors="surrogateescape").read()
        cnt = {"index": 0, "key": 0, "call": 0, "unknown": 0}

        def rep(kind, off, text, src=src, path=path, cnt=cnt):
            cnt[kind] += 1
            if kind == "unknown":
                ln = src.count("\n", 0, off) + 1 if off < len(src) else 0
                print("%s:%d: unknown: %s" % (path, ln, text.split("\n")[0]))
        if path.endswith(".md"):
            new = rewrite_md(src, rep)
        else:
            new = rewrite_all(src, rep)
        for k in tot:
            tot[k] += cnt[k]
        if new != src:
            changed += 1
            if apply:
                with open(path, "w", encoding="utf-8",
                          errors="surrogateescape") as fh:
                    fh.write(new)
    print("files changed: %d (%s); index %d, key %d, call %d, unknown %d" % (
        changed, "applied" if apply else "dry run", tot["index"], tot["key"],
        tot["call"], tot["unknown"]))
    return 1 if tot["unknown"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
