#!/usr/bin/env python3
# atmos-libs#30a, #31a (lang-next, atmos#134a): rewrites Atmos files for
# the standard modules. A library is a name only where a file imports it
# (`import math, vector`), and xto/xis/xval are to/is/data.
#  - xto/xis/xval -> to/is/data (code, not strings or comments; also
#    raw.xto -> raw.to)
#  - adds `import a, b ;` at the start of line 1, for the modules that the
#    file uses (`m.` or `m` as a value, outside strings and comments) and
#    does not import yet, so lines keep their numbers
# An environment and the program may both import a module (the same
# module again is allowed). A local named as a module (`to`, `data`,
# `is`) conflicts only in a file that imports that module (#178): rename
# the local there. Files outside the code (.out, messages) are not changed.
# Self-contained: a copy of this file alone runs.
#
# Usage: stdmods.py [-n] [--after-comment] files...
#   -n               count only, changes nothing
#   --after-comment  the imports go at the start of the first line of code,
#                    after the leading comments and blank lines (still no
#                    new line); by default, at the start of line 1
# All the .atm files of a repository (paths with spaces included):
#   git ls-files -z '*.atm' | xargs -0 python3 stdmods.py
import sys, re

def mask(s):
    # code with comments, strings, chars and native literals blanked
    out = list(s); i = 0; n = len(s)
    def blank(a, b):
        for k in range(a, b):
            if out[k] != '\n': out[k] = ' '
    while i < n:
        c = s[i]
        if c == ';' and s.startswith(';;', i):
            j = i
            while j < n and s[j] == ';': j += 1
            run = j - i
            if run >= 3:
                e = s.find(';' * run, j); e = n if e < 0 else e + run
            else:
                e = s.find('\n', i); e = n if e < 0 else e
            blank(i, e); i = e
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and s[j] != c and s[j] != '\n':
                j += 2 if s[j] == '\\' else 1
            blank(i + 1, min(j, n)); i = j + 1
        elif c == '`':
            j = i
            while j < n and s[j] == '`': j += 1
            run = j - i
            e = s.find('`' * run, j); e = n if e < 0 else e + run
            blank(i + 1, e - 1); i = e
        else:
            i += 1
    return ''.join(out)

MODS = ['math', 'string', 'vector', 'iter', 'io', 'os', 'to', 'is', 'data']
REN = {'xto': 'to', 'xis': 'is', 'xval': 'data'}
# the names of the libraries before #30a: `to`, `is` and `data` were free,
# so they count only as `xto`, `xis` and `xval`
OLD = ['math', 'string', 'vector', 'iter', 'io', 'os', 'xto', 'xis', 'xval']
# `m.f` or `m` as a value (`loop k, v in math`, `type(xto)`): not a field
# `x.m`, a tag `:m`, a key `m = ...`
USE = re.compile(r'(?<![\w.$:])(' + '|'.join(OLD) + r')(?!\w)(?!\s*=[^=])')
RENR = re.compile(r'(?<![\w$])(xto|xis|xval)(?!\w)')

# The offset of the first line of code: after the comments and blank
# lines that start the file (0 if there is none).
def first_code(src, m):
    pos = 0
    for line in m.splitlines(True):
        if line.strip() != '':
            return pos
        pos += len(line)
    return 0

def rewrite(src, after=False):
    m = mask(src)
    used = []; nuse = 0
    for x in USE.finditer(m):
        nuse += 1
        n = REN.get(x.group(1), x.group(1))
        if n not in used: used.append(n)
    # the modules that the file imports already (`import a, b`)
    have = set()
    for x in re.finditer(r'(?<![\w.$])import\s+([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)', m):
        have.update(y.strip() for y in x.group(1).split(','))
    used = [x for x in MODS if x in used and x not in have]
    at = first_code(src, m) if after else 0
    out = list(src); nren = 0
    for x in reversed(list(RENR.finditer(m))):
        out[x.start():x.end()] = REN[x.group(1)]
        nren += 1
        if x.start() < at:
            at += len(REN[x.group(1)]) - len(x.group(1))
    src = ''.join(out)
    if used:
        src = src[:at] + 'import ' + ', '.join(used) + ' ; ' + src[at:]
    return src, nren, nuse, used

if __name__ == '__main__':
    args = sys.argv[1:]
    dry = '-n' in args
    after = '--after-comment' in args
    args = [a for a in args if a not in ('-n', '--after-comment')]
    tf = tr = tu = 0
    for f in args:
        s = open(f, encoding='utf-8').read()
        t, nr, nu, used = rewrite(s, after)
        if t != s:
            tf += 1; tr += nr; tu += nu
            if not dry: open(f, 'w', encoding='utf-8').write(t)
    print('files %d, renames %d, uses %d' % (tf, tr, tu))
