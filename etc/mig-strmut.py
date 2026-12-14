#!/usr/bin/env python3
"""Migrates Atmos sources from the mutable string literal `*"..."` to
`data.copy("...")` (lang data-main, data#4, data#19).

Usage, from the root of a port:
    python3 -I mig-strmut.py [--apply] [dir ...]

With no --apply it only reports. Below each given directory (default
`.`), it does not walk `.git`, `build`, vendored code (`deps`, `ext`), nor
another repository (a submodule: a directory with a `.git`, or a path of
`.gitmodules`); these are listed as not walked, and a directory given as an
argument is always walked. For each .atm file:
  - replaces each `*"..."` (a prefix `*` before a string literal, outside
    comments, strings and native code) with `data.copy("...")`;
  - adds `data` to the imports when the file does not import it: to the
    first line that imports standard modules (`import math, string`), or as
    a new line `import data` before the first statement after the leading
    comments;
  - SKIPS a file that declares a local named `data` (a variable, a
    parameter, a loop variable), which would hide the module: it needs a
    rename by hand. These are listed with the lines of the declarations and
    of the literals;
  - REPORTS each freeze `&(e)` (data#11: `&(e)` only checks a constant
    now; a freeze is `data.freeze(x)`, a constant with computed entries is
    `&[e1, e2]`): these need a change by hand, which the script does not
    make.
"""
import os
import re
import sys

STD = {"math", "string", "vector", "iter", "io", "os", "to", "is", "data"}
KEYS = {
    "abort", "await", "break", "catch", "context", "defer", "do", "else",
    "emit", "escape", "func", "if", "ifs", "import", "in", "loop", "match",
    "mute", "on", "par", "pin", "return", "set", "skip", "solo", "spawn",
    "stage", "super", "Super", "task", "tasks", "test", "thread", "throw",
    "unpin", "until", "val", "var", "watching", "where", "with", "while",
}
IMPORT = re.compile(r"^(\s*import\s+)([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)(\s*(?:;.*)?)$")
LOCAL = [
    re.compile(r"\b(?:val|var|pin)\b[^=\n]*?(?<![\w.])data\b(?!\s*\.)"),
    re.compile(r"\b(?:func|task)\b[^(\n]*\(([^)]*)\)"),
    re.compile(r"\\\s*\(([^)]*)\)"),
    re.compile(r"\bloop\b[^{\n]*?(?<![\w.])data\b(?!\s*\.)[^{\n]*\bin\b"),
]
PARAM = re.compile(r"(?<![\w.])data\b(?!\s*\.)")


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
    """The index after the comment that starts at `i` (`;;` or more)."""
    n = run_of(src, i, ";")
    if n == 2:
        j = src.find("\n", i)
        return len(src) if j < 0 else j
    stk = [n]
    j = i + n
    while j < len(src) and stk:
        if src[j] == ";":
            m = run_of(src, j, ";")
            if m > 2 and m == stk[-1]:
                stk.pop()
            elif m > 2 and m > stk[-1]:
                stk.append(m)
            j += m
        else:
            j += 1
    return j


def scan(src):
    """The `*"..."` literals as (start, end of the literal, line) and the
    `&(` freezes as (index, line)."""
    muts, freezes = [], []
    operand = False
    i = 0
    n = len(src)
    while i < n:
        c = src[i]
        if c == ";" and run_of(src, i, ";") >= 2:
            i = comment_end(src, i)
        elif c in "\"'`":
            i = quoted_end(src, i)
            operand = True
        elif c.isspace() or c == ";":
            i += 1
        elif c.isalpha() or c == "_":
            j = i
            while j < n and (src[j].isalnum() or src[j] == "_"):
                j += 1
            operand = src[i:j] not in KEYS
            i = j
        elif c.isdigit():
            j = i
            while j < n and (src[j].isalnum() or src[j] in "._"):
                j += 1
            operand = True
            i = j
        elif c == ":" and i+1 < n and (src[i+1].isalpha() or src[i+1] == "_"):
            j = i + 1
            while j < n and (src[j].isalnum() or src[j] in "_."):
                j += 1
            operand = True
            i = j
        elif c in ")]}":
            operand = True
            i += 1
        elif c == "*" and not operand:
            j = i + 1
            while j < n and src[j] in " \t":
                j += 1
            if j < n and src[j] in "\"'":
                e = quoted_end(src, j)
                muts.append((i, j, e, src.count("\n", 0, i) + 1))
                i = e
                operand = True
            else:
                i += 1
                operand = False
        elif c == "&" and src[i+1:i+2] == "&":
            i += 2
            operand = False
        elif c == "&" and not operand:
            j = i + 1
            while j < n and src[j] in " \t":
                j += 1
            if j < n and src[j] == "(":
                freezes.append((i, src.count("\n", 0, i) + 1))
            i += 1
            operand = False
        else:
            i += 1
            operand = False
    return muts, freezes


def code_part(line):
    i = line.find(";;")
    return line if i < 0 else line[:i]


def local_lines(lines):
    out = []
    for n, line in enumerate(lines, 1):
        c = code_part(line)
        if LOCAL[0].search(c) or LOCAL[3].search(c):
            out.append(n)
            continue
        for rx in (LOCAL[1], LOCAL[2]):
            m = rx.search(c)
            if m and PARAM.search(m.group(1)):
                out.append(n)
                break
    return out


def imports_data(lines):
    for line in lines:
        m = IMPORT.match(line)
        if m and "data" in [x.strip() for x in m.group(2).split(",")]:
            return True
    return False


def add_import(lines):
    for i, line in enumerate(lines):
        m = IMPORT.match(line)
        if m:
            mods = [x.strip() for x in m.group(2).split(",")]
            if all(x in STD for x in mods):
                lines[i] = m.group(1) + m.group(2) + ", data" + m.group(3)
                return
    i = 0
    while i < len(lines) and (lines[i].strip() == "" or lines[i].lstrip().startswith(";;")):
        i += 1
    lines.insert(i, "import data")


VENDOR = {"deps", "ext"}


def gitmodules(root):
    r = set()
    try:
        with open(os.path.join(root, ".gitmodules"), encoding="utf-8") as h:
            for l in h:
                m = re.match(r"\s*path\s*=\s*(.+?)\s*$", l)
                if m:
                    r.add(os.path.normpath(os.path.join(root, m.group(1))))
    except OSError:
        pass
    return r


def files(roots):
    for root in roots:
        if os.path.isfile(root):
            yield root
            continue
        subs = gitmodules(root)
        for d, ds, fs in os.walk(root):
            keep = []
            for x in sorted(ds):
                q = os.path.join(d, x)
                if x in (".git", "build"):
                    continue
                if (x in VENDOR or os.path.exists(os.path.join(q, ".git"))
                        or os.path.normpath(q) in subs):
                    print("not walked: %s (vendored or a submodule)" % q)
                    continue
                keep.append(x)
            ds[:] = keep
            for f in sorted(fs):
                if f.endswith(".atm"):
                    yield os.path.join(d, f)


def main():
    args = [a for a in sys.argv[1:] if a != "--apply"]
    apply = "--apply" in sys.argv[1:]
    done, skipped, frozen = [], [], []
    for p in files(args or ["."]):
        with open(p, encoding="utf-8", newline="") as h:
            src = h.read()
        muts, freezes = scan(src)
        for _, lin in freezes:
            frozen.append((p, lin))
        if not muts:
            continue
        lits = [m[3] for m in muts]
        lines = src.split("\n")
        has = imports_data(lines)
        if not has:
            loc = local_lines(lines)
            if loc:
                skipped.append((p, loc, lits))
                continue
        out = []
        k = 0
        for (i, j, e, _) in muts:
            out.append(src[k:i])
            out.append("data.copy(" + src[j:e] + ")")
            k = e
        out.append(src[k:])
        new = "".join(out).split("\n")
        if not has:
            add_import(new)
        done.append((p, len(muts), not has))
        if apply:
            with open(p, "w", encoding="utf-8", newline="") as h:
                h.write("\n".join(new))
    verb = "changed" if apply else "would change"
    for p, n, imp in done:
        print("%s: %d literal(s)%s" % (p, n, ", + import data" if imp else ""))
    print("%s %d literals in %d files (%d get `import data`)"
          % (verb, sum(d[1] for d in done), len(done), sum(1 for d in done if d[2])))
    for p, loc, lits in skipped:
        print("SKIPPED %s: a local `data` at line(s) %s; *\"...\" at %s"
              % (p, ",".join(map(str, loc)), ",".join(map(str, lits))))
    for p, lin in frozen:
        print("BY HAND %s:%d: a freeze &(e) (use &[...] with computed entries,"
              " data.freeze(x), or a plain table)" % (p, lin))
    return 1 if (skipped or frozen) else 0


if __name__ == "__main__":
    sys.exit(main())
