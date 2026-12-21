#!/bin/bash

# Checks the idioms of Atmos over a project's `*.atm`.
#
#   lang/tst/idioms.sh [--list] [PATH...]     (default PATH: .)
#
# The rules come from `.claude/plans/IDIOMS.md` (or $IDIOMS): every entry
# whose Rule is MUST and whose Signal is a regex. Each hit is printed as
# `file:line: <id>: <text>` and the script exits 1. A line opts out with
# a comment that names the entry and gives a reason, which a reviewer
# sees in the diff:
#
#   if x == ("on") { ... }      ;; idiom-ok tag-not-string: read from a file
#   if x == ("on") { ... }      ;; idiom-ok tag-not-string, content-with-qq: ...
#
# Comments are ignored when matching (single-line `;;` and multi-line
# `;;;`), and so is native C (`...` and ```...``` blocks), except for a
# rule whose Signal says "(over natives)", which reads only native C.
# Inside a string, every byte but letters, digits and `_` reads as `~`,
# so that a text such as "[w, h]" is not read as code, while a rule can
# still tell a name-like text ("play") from another ("a b").
# Directories named `.git` and `build` are skipped; give the source
# directories of a port as PATHs to skip its data.
#
# Do not run it over lang's `tst/cases`: they use the forbidden forms on
# purpose. `--list` prints the rules in use.

here="$(cd "$(dirname "$0")" && pwd)"
export IDIOMS="${IDIOMS:-$here/../.claude/plans/IDIOMS.md}"

exec python3 -I - "$@" <<'PY'
import os, re, sys

IDIOMS = os.environ["IDIOMS"]

def rules(path):
    """(id, regex) of every MUST entry of IDIOMS.md with a regex Signal."""
    out, cur = [], None
    for line in open(path, encoding="utf-8"):
        m = re.match(r"^- (Id|Rule|Signal): (.*)", line)
        if not m:
            continue
        key, val = m.groups()
        if key == "Id":
            cur = {"id": val.strip().strip("`")}
            out.append(cur)
        elif cur is not None:
            cur[key] = val.strip()
    res = []
    for e in out:
        if not e.get("Rule", "").startswith("MUST"):
            continue
        sig = re.match(r"^`([^`]+)`", e.get("Signal", ""))
        if not sig:
            continue                                # review only
        try:
            native = "(over natives)" in e.get("Signal", "")
            res.append((e["id"], re.compile(sig.group(1)), native))
        except re.error as err:
            sys.exit(f"idioms: {path}: bad Signal of {e['id']}: {err}")
    return res

CHR = re.compile(r"'(\\[^']*|[^'\\])'")

def code(lines):
    """Each line as (code, native): comments blanked; the text of natives
    (`...`, or a fence of n backquotes up to the next run of n) taken out
    of the code and kept apart, so that a rule over Atmos does not read C."""
    out, block, nat = [], None, None    # ";;;" run open; backquote run open
    for raw in lines:
        s, i, buf, cbuf, q = raw, 0, [], [], None
        while i < len(s):
            if block:
                j = s.find(block, i)
                if j < 0:
                    i = len(s)
                    break
                i = j + len(block)
                block = None
                continue
            c = s[i]
            if nat:                                 # inside a native
                if c == "`":
                    n = len(s[i:]) - len(s[i:].lstrip("`"))
                    i += n
                    if n == len(nat):
                        nat = None
                    else:
                        cbuf.append("`" * n)
                    continue
                cbuf.append(c); i += 1
                continue
            if q:                                   # inside "..."
                if c == "\\" and i + 1 < len(s):
                    buf.append("~~"); i += 2; continue
                if c == q:
                    q = None
                    buf.append(c)
                else:                               # a text is not code
                    buf.append(c if (c.isalnum() or c == "_") else "~")
                i += 1
                continue
            if c == '"':
                q = c; buf.append(c); i += 1; continue
            m = CHR.match(s, i)                     # a byte literal, '`' or '\\'
            if m:
                buf.append(m.group()); i = m.end(); continue
            if c == "`":
                n = len(s[i:]) - len(s[i:].lstrip("`"))
                nat = "`" * n; i += n
                if n >= 3:                          # ```:prelude.c: the rest is its tag
                    i = len(s)
                buf.append("``")                    # the native stays a value
                continue
            if s.startswith(";;", i):
                n = len(s[i:]) - len(s[i:].lstrip(";"))
                if n >= 3 and s[:i].strip() == "" and s[i+n:].strip() == "":
                    block = ";" * n                 # a line of ";;;" only
                break                               # rest is a comment
            buf.append(c); i += 1
        out.append(("".join(buf), "".join(cbuf)))
    return out

OK = re.compile(r";;\s*idiom-ok\s+([a-z0-9-]+(?:\s*,\s*[a-z0-9-]+)*)\s*:\s*\S")

def files(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for root, dirs, fs in os.walk(p):
            dirs[:] = sorted(d for d in dirs if d not in (".git", "build"))
            for f in sorted(fs):
                if f.endswith(".atm"):
                    yield os.path.join(root, f)

def main(args):
    rs = rules(IDIOMS)
    if args[:1] == ["--list"]:
        for id, rx, nat in rs:
            print(f"{id}\t{rx.pattern}" + ("\t(over natives)" if nat else ""))
        return 0
    hits = 0
    for f in files(args or ["."]):
        raw = open(f, encoding="utf-8", errors="replace").read().split("\n")
        for n, (r, (c, nc)) in enumerate(zip(raw, code(raw)), 1):
            oks = {i.strip() for m in OK.findall(r) for i in m.split(",")}
            for id, rx, nat in rs:
                if id not in oks and rx.search(nc if nat else c):
                    print(f"{f}:{n}: {id}: {r.strip()}")
                    hits += 1
    if hits:
        print(f"idioms: {hits} hit(s); see IDIOMS.md, or opt out with "
              f"';; idiom-ok <id>: <reason>'", file=sys.stderr)
    return 1 if hits else 0

sys.exit(main(sys.argv[1:]))
PY
