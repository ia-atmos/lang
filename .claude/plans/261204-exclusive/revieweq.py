#!/usr/bin/env python3
# atmos#124c: a one-time review of == and != that may compare strings.
#
# Since #105c, == and != compare strings by identity, not by contents: two
# texts with the same characters made apart are not ==. A string literal
# in == is a compile error (#123a points to ??), but two non-literal texts
# compile and compare false (sdl-pingus finding 1: `it.id == o.id`, a door
# that never opened). The compiler cannot point to them, so this script
# lists them for a review by hand. It changes nothing.
#
# Each == / != is listed unless one of its operands is obviously not a
# string: a literal (number, string, nil, true, false), a tag, a length
# `#x`, arithmetic, `me`, or a call of math.*, tonumber, tag, type,
# xval.type, xtask.*. The rest is listed, over-listing on purpose:
#
#   likely  an operand looks like text: a field or name such as id, name,
#           key, path, text, file, msg (also as a suffix: level_name), a
#           result of string.*, vector.slice, xto.string, tostring, io.*,
#           a slice `@(`, or a ++
#   maybe   anything else (most are numbers or tables; check the types)
#
# For each one that compares texts, write `a ?? b` (`!(a ?? b)` for !=).
#
# Usage: revieweq.py [--likely] <file or dir>...
#   --likely  list only the likely ones (the counts still show both)
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from review14 import mask, files

NOTE = 'identity since #105c: use ?? for content'

EQ = re.compile(r'(?<![=!<>+\-*/%&|^~?])(==|!=)(?!=)')

KW = set('if else until while loop return set val var pin await watching every '
         'emit throw break skip in do catch toggle spawn with when match where '
         'test func task print'.split())
# boundaries of an operand of == (C precedence: lower or equal)
BOUND = re.compile(r'&&|\|\||\?\?|!\?|=>|==|!=|<=|>=|(?<![-=<>])[<>](?![=>])|'
                   r'(?<![=!<>+\-*/%&|^~?:])=(?![=>])|,|;|(?<![&])&(?![&])|'
                   r'(?<![|])\|(?![|])|\^')

STRNAME = re.compile(r'(^|_)(id|ids|name|names|key|path|text|txt|str|s|msg|'
                     r'message|file|fname|filename|title|label|word|line|'
                     r'prefix|suffix|ext|cmd|url|lang|image)$', re.I)
STRCALL = re.compile(r'(?<![\w.])(string\.\w+|vector\.slice|xto\.string|'
                     r'tostring|io\.\w+|xval\.copy)\s*\(|@\(|\+\+')
NOTSTR_CALL = re.compile(r'^(math\.\w+|tonumber|tag|type|xval\.type|xtask\.\w+|'
                         r'xtag\.\w+|vector\.find|iter\.count)\s*\(')
NUM = re.compile(r'^-?(\d[\w.]*|\.\d+)$')

def top(t):
    d = 0; o = []
    for c in t:
        if c in '([{': d += 1; o.append(' ')
        elif c in ')]}': d -= 1; o.append(' ')
        else: o.append(c if d == 0 else ' ')
    return ''.join(o)

def words_cut(t, left):
    # cut at a keyword at the top level: keep the part next to the operator
    tt = top(t)
    ks = [m for m in re.finditer(r'(?<![\w.:])([a-z]+)(?![\w.(])', tt)
          if m.group(1) in KW]
    if not ks: return t
    return t[ks[-1].end():] if left else t[:ks[0].start()]

def left_operand(m, p):
    ls = m.rfind('\n', 0, p) + 1
    seg = m[ls:p]
    # after the last unmatched opener
    st = []
    for i, c in enumerate(seg):
        if c in '([{': st.append(i)
        elif c in ')]}' and st: st.pop()
    a = st[-1] + 1 if st else 0
    seg = seg[a:]
    tt = top(seg)
    bs = list(BOUND.finditer(tt))
    if bs: seg = seg[bs[-1].end():]
    return words_cut(seg, True).strip()

def right_operand(m, p):
    le = m.find('\n', p); le = len(m) if le < 0 else le
    seg = m[p:le]
    d = 0; e = len(seg); seen = False
    for i, c in enumerate(seg):
        if c in '([{':
            if c == '{' and d == 0 and seen: e = i; break
            d += 1
        elif c in ')]}':
            if d == 0: e = i; break
            d -= 1
        elif not c.isspace():
            seen = True
    seg = seg[:e]
    tt = top(seg)
    b = BOUND.search(tt)
    if b: seg = seg[:b.start()]
    return words_cut(seg, False).strip()

def strip_parens(t):
    while t.startswith('(') and t.endswith(')'):
        d = 0
        for i, c in enumerate(t):
            if c == '(': d += 1
            elif c == ')':
                d -= 1
                if d == 0 and i < len(t) - 1: return t
        t = t[1:-1].strip()
    return t

def obvious(t):
    # not a string, or a string literal (a compile error since #123a)
    t = strip_parens(t)
    if t == '': return True
    if t[0] in '"\'`': return True
    if NUM.match(t) or t in ('nil', 'true', 'false', 'me'): return True
    if re.match(r'^:[\w.]', t) or t.startswith('#'): return True
    if t.startswith('!'): return True
    tt = top(t).replace('++', '  ')
    if re.search(r'[-+*/%]', tt[1:] if tt[:1] == '-' else tt): return True
    if t.startswith('-'): return True
    if NOTSTR_CALL.match(t): return True
    return False

def likely(t):
    if STRCALL.search(t): return True
    t = strip_parens(t)
    # the last name of a field chain, without an index or a call
    mm = re.search(r'([A-Za-z_]\w*)\s*$', re.sub(r'(@\w+|@\(.*\)|\(.*\))\s*$', '', t))
    return bool(mm and STRNAME.search(mm.group(1)))

def review(path, src):
    m = mask(src)
    out = []
    for e in EQ.finditer(m):
        a = left_operand(m, e.start())
        b = right_operand(m, e.end())
        if obvious(a) or obvious(b): continue
        k = 'likely' if likely(a) or likely(b) else 'maybe'
        ln = m.count('\n', 0, e.start()) + 1
        out.append((k, ln, '%s %s %s' % (a, e.group(1), b)))
    return out

if __name__ == '__main__':
    args = sys.argv[1:]
    only = '--likely' in args
    args = [a for a in args if a != '--likely']
    if not args:
        sys.stderr.write('usage: revieweq.py [--likely] <file or dir>...\n'); sys.exit(2)
    n = {'likely': 0, 'maybe': 0}; lines = []
    for f in files(args):
        try: src = open(f, encoding='utf-8', errors='replace').read()
        except OSError: continue
        for k, ln, txt in review(f, src):
            n[k] += 1
            if k == 'likely' or not only:
                lines.append('%s:%d: %s: %s    ;; %s' % (f, ln, k, txt, NOTE))
    print('revieweq: likely %d, maybe %d' % (n['likely'], n['maybe']))
    for l in lines: print(l)
