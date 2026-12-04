#!/usr/bin/env python3
# atmos-slices#14b: count (and optionally rewrite) the sites of inclusive
# ends in Atmos sources, for exclusive ends.
#   rw14.py [--apply] <root> <repo>...      prints TSV: repo file line kind old new flag
import sys, os, re

APPLY = '--apply' in sys.argv
args = [a for a in sys.argv[1:] if a != '--apply']
ROOT, REPOS = args[0], args[1:]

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
                e = s.find(';' * run, j)
                e = n if e < 0 else e + run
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
            e = s.find('`' * run, j)
            e = n if e < 0 else e + run
            blank(i + 1, e - 1); i = e
        else:
            i += 1
    return ''.join(out)

def group(m, i):
    # m[i] == '(' : end index (after ')'), and top-level arg spans
    d = 0; args = []; a = i + 1
    for j in range(i, len(m)):
        c = m[j]
        if c in '([{': d += 1
        elif c in ')]}':
            d -= 1
            if d == 0:
                args.append((a, j)); return j + 1, args
        elif c == ',' and d == 1:
            args.append((a, j)); a = j + 1
    return None, None

INT = re.compile(r'^-?\d+$')
FLT = re.compile(r'^-?\d+\.\d*$|^-?\d*\.\d+$')

def top(t):
    # t with nested groups blanked
    d = 0; o = []
    for c in t:
        if c in '([{': d += 1; o.append('x')
        elif c in ')]}': d -= 1; o.append('x')
        else: o.append(c if d == 0 else 'x')
    return ''.join(o)

def plus(e, k):
    # e + k, simplified
    t = e.strip()
    if INT.match(t): return str(int(t) + k)
    tt = top(t)
    low = re.search(r'[<>=&|]|->|\b(and|or|if)\b', tt)
    mm = re.match(r'^(.*\S)\s*([-+])\s*(\d+)$', tt)
    if mm and not low:
        head = t[:len(mm.group(1))]
        v = int(mm.group(3)) * (1 if mm.group(2) == '+' else -1) + k
        if v == 0: return head
        return head + (' + ' if v > 0 else ' - ') + str(abs(v))
    if low: t = '(' + t + ')'
    return t + (' + ' if k > 0 else ' - ') + str(abs(k))

rows = []
def site(repo, f, src, m, kind, a, b, new, flag=''):
    line = src.count('\n', 0, a) + 1
    old = src[a:b]
    rows.append((repo, f, line, kind, ' '.join(old.split()), ' '.join(new.split()) if new is not None else '', flag))

def scan(repo, f, src):
    m = mask(src)
    edits = []   # (a, b, new)
    # 1. ranges: `in (a, b [, s])` and a tuple piped into iter: `(a, b) ->`
    for mo in re.finditer(r'(?<![.\w])in\s*\(|\(', m):
        p = mo.end() - 1
        is_in = mo.group(0) != '('
        e, ar = group(m, p)
        if e is None: continue
        if not is_in:
            if not re.match(r'\s*->\s*iter\.', m[e:e+40]): continue
            # skip if this paren is a call's args
            if p > 0 and re.match(r'[\w\])]', m[p-1]): continue
        if len(ar) not in (2, 3): continue
        txt = [src[x:y] for x, y in ar]
        if is_in and any(re.search(r'\bvoid\b|\*', t) for t in txt): continue
        kind = 'range'
        if len(ar) == 3:
            st = txt[2].strip()
            if INT.match(st):
                k = 1 if int(st) > 0 else -1
                new = plus(txt[1], k); flag = ''
                kind = 'range-step'
            else:
                k = None; flag = 'step not an integer literal: b+s if (b-a) is a multiple of s, by hand'
                kind = 'range-step'
                if FLT.match(st): flag = 'float step: ' + flag
            if k is None:
                site(repo, f, src, m, kind, p, e, None, flag); continue
        else:
            new = plus(txt[1], 1); flag = ''
        a1, b1 = ar[1]
        lead = re.match(r'\s*', src[a1:b1]).group(0)
        tail = re.search(r'\s*$', src[a1:b1]).group(0)
        newtxt = src[p:a1] + lead + new + tail + src[b1:e]
        site(repo, f, src, m, kind, p, e, newtxt, flag)
        edits.append((a1, b1, lead + new + tail))
    # 2. calls
    for mo in re.finditer(r'\b(vector\.slice|string\.sub|vector\.find|string\.find|math\.random|iter\.[a-z_]+)\s*\(', m):
        fn = mo.group(1); p = mo.end() - 1
        e, ar = group(m, p)
        if e is None: continue
        txt = [src[x:y] for x, y in ar]
        if fn in ('vector.slice', 'string.sub'):
            ren = 'vector.slice'
            if len(ar) < 3:
                site(repo, f, src, m, 'slice-rename', mo.start(), e, ren + src[p:e] if fn != ren else None,
                     '' if fn == ren else 'rename only'); 
                if fn != ren: edits.append((mo.start(), p, ren))
                continue
            j = txt[2].strip()
            a2, b2 = ar[2]
            if j == '-1':
                # omit j: cut ", j"
                cut = (ar[1][1], b2)
                newtxt = ren + src[p:cut[0]] + src[cut[1]:e]
                site(repo, f, src, m, 'slice', mo.start(), e, newtxt)
                edits.append((mo.start(), p, ren)); edits.append((cut[0], cut[1], ''))
            else:
                if INT.match(j) and int(j) < -1: nj = str(int(j) + 1)
                elif INT.match(j): nj = str(int(j) + 1)
                else: nj = plus(txt[2], 1)
                flag = ''
                lead = re.match(r'\s*', src[a2:b2]).group(0)
                newtxt = ren + src[p:a2] + lead + nj + src[b2:e]
                site(repo, f, src, m, 'slice', mo.start(), e, newtxt, flag)
                edits.append((mo.start(), p, ren)); edits.append((a2, b2, lead + nj))
        elif fn in ('vector.find', 'string.find'):
            ren = 'vector.find'
            # the second result kept: `val a, b = find(...)`, or as the last arg of a call
            before = m[max(0, mo.start()-120):mo.start()]
            lb = before.rfind('\n'); stmt = before[lb+1:]
            two = bool(re.search(r'\b(val|var|set)\s+\w+\s*,\s*\w+.*=\s*$', stmt)) \
                  or bool(re.search(r'\(\s*$|,\s*$', stmt) and not re.search(r'=\s*$', stmt) and re.match(r'\s*\)', m[e:e+3]))
            flag = 'second result kept: it becomes end+1' if two else ''
            site(repo, f, src, m, 'find', mo.start(), e, ren + src[p:e], flag)
            if fn != ren: edits.append((mo.start(), p, ren))
        elif fn == 'math.random':
            if len(ar) != 2: continue
            b = txt[1]; a2, b2 = ar[1]
            lead = re.match(r'\s*', b).group(0)
            tail = re.search(r'\s*$', b).group(0)
            nb = plus(b, 1)
            site(repo, f, src, m, 'random', mo.start(), e, fn + src[p:a2] + lead + nb + tail + src[b2:e])
            edits.append((a2, b2, lead + nb + tail))
        else:
            # iter.f(a, b, ...) with a range spread as the first two numbers
            if len(ar) >= 3 and fn in ('iter.find','iter.filter','iter.map','iter.any','iter.all','iter.min','iter.max'):
                site(repo, f, src, m, 'iter-spread', mo.start(), e, None, 'iter with a spread range, by hand')
    if APPLY and edits:
        edits.sort(key=lambda x: x[0], reverse=True)
        last = None
        for a, b, t in edits:
            if last is not None and b > last:
                sys.stderr.write('SKIPPED overlapping edit %s:%d\n' % (f, src.count('\n', 0, a) + 1)); continue
            src = src[:a] + t + src[b:]; last = a
    return src

SKIP = ('/data/', '/build/', '/.git/', '/ext/', '/deps/')
for repo in REPOS:
    base = os.path.join(ROOT, repo)
    for dp, dn, fn in os.walk(base):
        dn[:] = [d for d in dn if d not in ('.git', 'build', 'data', 'ext', 'deps')]
        for x in sorted(fn):
            if not x.endswith('.atm'): continue
            path = os.path.join(dp, x); rel = os.path.relpath(path, ROOT)
            src = open(path, encoding='utf-8', errors='surrogateescape').read()
            new = scan(repo, rel, src)
            if APPLY and new != src:
                open(path, 'w', encoding='utf-8', errors='surrogateescape').write(new)
for r in rows:
    print('\t'.join(str(x) for x in r))
