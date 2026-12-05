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
# Usage: stdmods.py [-n] files...   (-n: count only, changes nothing)
import sys, re
import os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                '..', '261204-exclusive'))
from review14 import mask

MODS = ['math', 'string', 'vector', 'iter', 'io', 'os', 'to', 'is', 'data']
REN = {'xto': 'to', 'xis': 'is', 'xval': 'data'}
# the names of the libraries before #30a: `to`, `is` and `data` were free,
# so they count only as `xto`, `xis` and `xval`
OLD = ['math', 'string', 'vector', 'iter', 'io', 'os', 'xto', 'xis', 'xval']
# `m.f` or `m` as a value (`loop k, v in math`, `type(xto)`): not a field
# `x.m`, a tag `:m`, a key `m = ...`
USE = re.compile(r'(?<![\w.$:])(' + '|'.join(OLD) + r')(?!\w)(?!\s*=[^=])')
RENR = re.compile(r'(?<![\w$])(xto|xis|xval)(?!\w)')

def rewrite(src):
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
    out = list(src); nren = 0
    for x in reversed(list(RENR.finditer(m))):
        out[x.start():x.end()] = REN[x.group(1)]
        nren += 1
    src = ''.join(out)
    if used:
        src = 'import ' + ', '.join(used) + ' ; ' + src
    return src, nren, nuse, used

if __name__ == '__main__':
    args = sys.argv[1:]
    dry = '-n' in args
    args = [a for a in args if a != '-n']
    tf = tr = tu = 0
    for f in args:
        s = open(f, encoding='utf-8').read()
        t, nr, nu, used = rewrite(s)
        if t != s:
            tf += 1; tr += nr; tu += nu
            if not dry: open(f, 'w', encoding='utf-8').write(t)
    print('files %d, renames %d, uses %d' % (tf, tr, tu))
