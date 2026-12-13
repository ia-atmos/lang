#!/usr/bin/env python3
"""Migrates Atmos sources from string.format to to.stringf (lang print-open).

Usage, from the root of a port:
    python3 -I mig-stringf.py [--apply] [dir ...]

With no --apply it only reports. Below each given directory (default
`.`), it does not walk `.git`, `build`, vendored code (`deps`, `ext`), nor
another repository (a submodule: a directory with a `.git`, or a path of
`.gitmodules`); these are listed as not walked, and a directory given as an
argument is always walked. For each .atm file that uses `string.format`:
  - replaces `string.format` with `to.stringf`;
  - adds `to` to the imports when the file does not import it: to the first
    line that imports standard modules (`import math, string`), or as a new
    line `import to` before the first statement after the leading comments;
  - SKIPS a file that declares a local named `to` (a variable, a parameter,
    a loop variable): there, `import to` is a compile error ('to' hides the
    declaration), and the file needs a rename by hand. These are listed with
    the lines of the declarations and of the calls.
`string` may become unused; the compiler accepts it.
"""
import os
import re
import sys

STD = {"math", "string", "vector", "iter", "io", "os", "to", "is", "data"}
CALL = re.compile(r"(?<![\w.])string\.format\b")
IMPORT = re.compile(r"^(\s*import\s+)([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)(\s*(?:;.*)?)$")
LOCAL_TO = [
    re.compile(r"\b(?:val|var|pin)\b[^=\n]*?(?<![\w.])to\b(?!\s*\.)"),
    re.compile(r"\b(?:func|task)\b[^(\n]*\(([^)]*)\)"),
    re.compile(r"\\\s*\(([^)]*)\)"),
    re.compile(r"\bloop\b[^{\n]*?(?<![\w.])to\b(?!\s*\.)[^{\n]*\bin\b"),
]
PARAM_TO = re.compile(r"(?<![\w.])to\b(?!\s*\.)")


def code_part(line):
    """The line without a trailing ;; comment (strings are not parsed)."""
    i = line.find(";;")
    return line if i < 0 else line[:i]


def local_to_lines(lines):
    out = []
    for n, line in enumerate(lines, 1):
        c = code_part(line)
        if LOCAL_TO[0].search(c) or LOCAL_TO[3].search(c):
            out.append(n)
            continue
        for rx in (LOCAL_TO[1], LOCAL_TO[2]):
            m = rx.search(c)
            if m and PARAM_TO.search(m.group(1)):
                out.append(n)
                break
    return out


def imports_to(lines):
    for line in lines:
        m = IMPORT.match(line)
        if m and "to" in [x.strip() for x in m.group(2).split(",")]:
            return True
    return False


def add_import(lines):
    for i, line in enumerate(lines):
        m = IMPORT.match(line)
        if m:
            mods = [x.strip() for x in m.group(2).split(",")]
            if all(x in STD for x in mods):
                lines[i] = m.group(1) + m.group(2) + ", to" + m.group(3)
                return
    # no line of standard modules: a new line after the leading comments
    i = 0
    while i < len(lines) and (lines[i].strip() == "" or lines[i].lstrip().startswith(";;")):
        i += 1
    lines.insert(i, "import to")


VENDOR = {"deps", "ext"}


# The paths of the submodules of `.gitmodules` in the root, if any.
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


def main():
    args = [a for a in sys.argv[1:] if a != "--apply"]
    apply = "--apply" in sys.argv[1:]
    roots = args or ["."]
    done, skipped = [], []
    for root in roots:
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
                if not f.endswith(".atm"):
                    continue
                p = os.path.join(d, f)
                with open(p, encoding="utf-8", newline="") as h:
                    src = h.read()
                if not CALL.search(src):
                    continue
                lines = src.split("\n")
                calls = [n for n, l in enumerate(lines, 1) if CALL.search(l)]
                has_to = imports_to(lines)
                if not has_to:
                    loc = local_to_lines(lines)
                    if loc:
                        skipped.append((p, loc, calls))
                        continue
                new = [CALL.sub("to.stringf", l) for l in lines]
                if not has_to:
                    add_import(new)
                done.append((p, len(calls), not has_to))
                if apply:
                    with open(p, "w", encoding="utf-8", newline="") as h:
                        h.write("\n".join(new))
    n = sum(c for _, c, _ in done)
    print("%s %d calls in %d files (%d get `import to`)" % (
        "changed" if apply else "would change", n, len(done),
        sum(1 for _, _, a in done if a)))
    for p, loc, calls in skipped:
        print("SKIPPED %s: a local `to` at line(s) %s; string.format at %s"
              % (p, ",".join(map(str, loc)), ",".join(map(str, calls))))
    return 1 if skipped else 0


if __name__ == "__main__":
    sys.exit(main())
