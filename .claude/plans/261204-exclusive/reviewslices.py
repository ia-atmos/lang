#!/usr/bin/env python3
# atmos#116a: a one-time review of string.sub and vector.slice for slices.
#
# For each string.sub / vector.slice call, prints the slice form to write
# and the reason, with the exclusive end (#14b) applied. It changes
# nothing. A slice `s@(i, j)` is a view with no copy (atmos-slices#113a):
#
#   s@(i, j)            the result is only read on the spot: an operand of
#                       ++, a comparison, #, ??, a condition, or an
#                       argument of print, string.*, xto.*, tonumber,
#                       vector.find/split/join, iter.*
#   xval.copy(s@(i, j)) the result is kept: assigned, stored in a table,
#                       used as a key, or returned
#   check               an argument of another function: s@(i, j) if it
#                       only reads it, xval.copy(s@(i, j)) if it keeps it or
#                       is native (C)
#
# Ends: string.sub (main, both ends included) gets j+1, vector.slice
# (lang-next, #14b) keeps j; with no j, or j = -1 in string.sub, or j =
# #s-1 there, the end is `+`; j = -2 in string.sub is `#`.
#
# Usage: reviewslices.py <file or dir>...
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from review14 import mask, group, files

INT = re.compile(r'^-?\d+$')

ONSPOT = re.compile(r'(?<![\w.])(print|string\.\w+|xto\.\w+|tonumber|tostring|'
                    r'vector\.(find|split|join)|iter\.\w+|assert|error)\s*\($')

def top(t):
    # t with nested groups filled, to see its top level
    d = 0; o = []
    for c in t:
        if c in '([{': d += 1; o.append('x')
        elif c in ')]}': d -= 1; o.append('x')
        else: o.append(c if d == 0 else 'x')
    return ''.join(o)

def plus1(e):
    # e + 1, with a constant at its end folded: `i - 1` -> `i`, `k+1` -> `k + 2`
    t = e.strip()
    if INT.match(t): return str(int(t) + 1)
    tt = top(t)
    if re.search(r'[<>=&|]|\b(and|or|if)\b', tt): return '(' + t + ') + 1'
    mm = re.match(r'^(.*\S)\s*([-+])\s*(\d+)$', tt)
    if mm and not re.search(r'[*/%]\s*$', mm.group(1)):
        head = t[:len(mm.group(1))]
        v = int(mm.group(3)) * (1 if mm.group(2) == '+' else -1) + 1
        if v == 0: return head
        return head + (' + ' if v > 0 else ' - ') + str(abs(v))
    return t + ' + 1'

def form(fn, txt, base):
    s = base if re.match(r'^[\w.@]+$', base) else '(' + base + ')'
    i = txt[1].strip() if len(txt) > 1 else '0'
    if len(txt) < 3:
        return '%s@(%s, +)' % (s, i)
    j = txt[2].strip()
    if fn == 'string.sub':
        if j == '-1' or re.match(r'^#\s*' + re.escape(base) + r'\s*-\s*1$', j): return '%s@(%s, +)' % (s, i)
        if j == '-2': return '%s@(%s, #)' % (s, i)
        if INT.match(j) and int(j) < -2: return '%s@(%s, %d)' % (s, i, int(j) + 1)
        return '%s@(%s, %s)' % (s, i, plus1(j))
    # vector.slice: already exclusive
    if j == '-1': return '%s@(%s, #)' % (s, i)
    if re.match(r'^#\s*' + re.escape(base) + r'$', j): return '%s@(%s, +)' % (s, i)
    return '%s@(%s, %s)' % (s, i, j)

CMP = re.compile(r'(==|!=|<=|>=|\?\?|!\?|(?<![-=<>])<|(?<![-=<>])>)\s*$')

def context(m, a, e):
    # how the result at m[a:e] is used
    prev = m[:a].rstrip()
    after = m[e:].lstrip(' \t')
    line = prev[prev.rfind('\n')+1:]
    # the enclosing call or group
    d = 0; p = a - 1
    while p >= 0:
        c = m[p]
        if c in ')]}': d += 1
        elif c in '([{':
            if d == 0: break
            d -= 1
        p -= 1
    if prev.endswith('=>'):
        # a branch: the value of the whole `if`, on this line
        k = max(mo.start() for mo in re.finditer(r'\bif\b', line)) if re.search(r'\bif\b', line) else -1
        if k >= 0:
            how, why = context(m, len(prev) - len(line) + k, m.find('\n', a) if m.find('\n', a) >= 0 else len(m))
            return how, why + ' (through a branch)'
        return 'check', 'the value of a branch'
    if after.startswith('++') or prev.endswith('++'): return 'spot', 'an operand of ++ (a new string)'
    if re.match(r'(==|!=|<=|>=|\?\?|!\?|<(?![-=])|>)', after) or CMP.search(prev):
        return 'spot', 'compared'
    if re.search(r'#\s*\(?$', prev): return 'spot', 'its length'
    if re.match(r'\s*return\b', line): return 'kept', 'returned'
    if re.search(r'(?<![=!<>])=$', prev) and re.search(r'\b(val|var|set|pin)\b', line):
        return 'kept', 'assigned'
    if p >= 0 and m[p] == '[':
        return 'kept', 'stored in a table'
    if p >= 1 and m[p] == '(' and m[p-1] == '@':
        return 'kept', 'used as a key'
    if re.search(r'\b(if|until|while)\s*\(?$', prev): return 'spot', 'a condition'
    if p >= 0 and m[p] == '(':
        callee = m[max(0, p-60):p+1]
        if ONSPOT.search(callee): return 'spot', 'an argument of ' + ONSPOT.search(callee).group(1)
        mm = re.search(r'([\w.@]+)\s*\($', callee)
        if mm and not re.search(r'\b(if|until|while|return)\s*\($', callee):
            return 'check', 'an argument of %s: on the spot if it only reads it' % mm.group(1)
        # a group: the value of what encloses it
        return context(m, p, e + 1)
    # a statement alone: the last expression of a block is its value
    if line.strip() == '' and re.match(r'\s*\}', m[e:]):
        return 'kept', 'the last expression of a block (its value)'
    return 'check', 'context not recognized'

def review(src):
    m = mask(src)
    out = []
    for mo in re.finditer(r'(?<![\w.])(string\.sub|vector\.slice)\s*\(', m):
        fn = mo.group(1); p = mo.end() - 1
        e, ar = group(m, p)
        if e is None or not ar: continue
        txt = [src[x:y] for x, y in ar]
        base = txt[0].strip()
        f = form(fn, txt, base)
        how, why = context(m, mo.start(), e)
        # the copy of a slice is xval.copy (atmos#121b)
        sug = {'spot': f, 'kept': 'xval.copy(%s)' % f, 'check': '%s  or  xval.copy(%s)' % (f, f)}[how]
        line = src.count('\n', 0, mo.start()) + 1
        old = ' '.join(src[mo.start():e].split())
        out.append((line, how, old, sug, why))
    return out

if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.stderr.write('usage: reviewslices.py <file or dir>...\n'); sys.exit(2)
    total = {}
    for f in files(sys.argv[1:]):
        src = open(f, encoding='utf-8', errors='surrogateescape').read()
        for line, how, old, sug, why in review(src):
            total[how] = total.get(how, 0) + 1
            print('%s:%d: %s: %s  ->  %s    ;; %s' % (f, line, how, old, sug, why))
    sys.stderr.write('reviewslices: %s\n' % (', '.join('%s %d' % kv for kv in sorted(total.items())) or 'nothing'))
