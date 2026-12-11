#!/usr/bin/env python3
# atmos-slices#14b, atmos#110a: a one-time review of exclusive ends.
#
# Lists, per file and line, every form whose meaning changed when ranges
# and slices became exclusive of their end (lang-next cac4c86). It changes
# nothing: each line is a site to read and, if needed, rewrite by hand:
#
#   range        loop in (a, b), (a, b) -> iter.*, iter.*((a, b), ...)
#                    a..b inclusive before, a..b-1 now: (a, b) -> (a, b+1)
#   range-step   (a, b, s): s > 0 -> b+1, s < 0 -> b-1, a float s by hand
#   range-var    a loop or iter over a name that holds (a, b) in the file
#   iter-spread  iter.f(a, b, ...) with the range spread in the arguments
#   slice        vector.slice / string.sub with j: j -> j+1, j = -k ->
#                    -(k-1), j = -1 -> omitted
#   find         vector.find / string.find whose second result is used:
#                    it is now the end + 1
#   random       math.random(a, b): a..b-1 now -> (a, b+1)
#
# Usage: review14.py <file or dir>...    (prints `file:line: kind: code`)
# Directories are walked for *.atm, skipping .git, build, data, ext, deps.
import sys, os, re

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

def group(m, i):
    # m[i] == '(': the end (after ')') and the spans of the top-level args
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
FLT = re.compile(r'^-?(\d+\.\d*|\.\d+)$')
ITER = r'iter\.(find|filter|map|any|all|fold|min|max|sum|zip|take|skip)'

def review(path, src):
    m = mask(src)
    out = []
    def put(a, b, kind, note=''):
        line = src.count('\n', 0, a) + 1
        code = ' '.join(src[a:b].split())
        if len(code) > 100: code = code[:97] + '...'
        out.append((line, kind, code, note))
    def is_tuple(p):
        e, ar = group(m, p)
        if e is None or len(ar) not in (2, 3): return None, None
        txt = [src[x:y].strip() for x, y in ar]
        if any(t == '' or re.search(r'\bvoid\b', t) for t in txt): return None, None
        return e, txt
    def range_site(p, e, txt, ctx):
        if len(txt) == 3:
            st = txt[2]
            if FLT.match(st): put(p, e, 'range-step', ctx + 'float step: b+s only if (b-a) is a multiple of s')
            elif INT.match(st): put(p, e, 'range-step', ctx + ('b+1' if int(st) > 0 else 'b-1'))
            else: put(p, e, 'range-step', ctx + 'step of unknown sign')
        else:
            note = ctx.rstrip(': ')
            if re.search(r'#\s*[\w.@]+\s*-\s*1$', txt[1]): note = (note + '; ' if note else '') + 'ends at #x-1: probably (a, #x)'
            put(p, e, 'range', note)
    seen = set()
    # loops: `in (a, b [, s])`
    for mo in re.finditer(r'(?<![.\w])in\s*\(', m):
        p = mo.end() - 1
        e, txt = is_tuple(p)
        if e is None: continue
        seen.add(p); range_site(p, e, txt, '')
    # a tuple piped into iter: `(a, b) -> iter.*`, or the first argument of iter.*
    for mo in re.finditer(r'\(', m):
        p = mo.start()
        if p in seen: continue
        if p > 0 and re.match(r'[\w\])@]', m[p-1]): continue   # a call's arguments
        e, txt = is_tuple(p)
        if e is None: continue
        if re.match(r'\s*->\s*' + ITER, m[e:e+40]):
            seen.add(p); range_site(p, e, txt, 'piped into iter: ')
        elif re.search(ITER + r'\s*\(\s*$', m[max(0, p-30):p]):
            seen.add(p); range_site(p, e, txt, 'iter over a range: ')
    # names that hold a tuple in this file: `val r = (a, b)`
    held = {}
    for mo in re.finditer(r'\b(?:val|var|set|pin)\s+([A-Za-z_][\w.]*)\s*=\s*\(', m):
        e, txt = is_tuple(mo.end() - 1)
        if e is not None: held[mo.group(1)] = src.count('\n', 0, mo.start()) + 1
    if held:
        names = '|'.join(re.escape(k) for k in sorted(held, key=len, reverse=True))
        for mo in re.finditer(r'(?<![.\w])in\s+(' + names + r')\b(?!\s*[.(@\[])', m):
            put(mo.start(), mo.end(), 'range-var', 'holds a range (line %d)' % held[mo.group(1)])
        for mo in re.finditer(ITER + r'\s*\(\s*(' + names + r')\s*[,)]', m):
            put(mo.start(), mo.end(), 'range-var', 'holds a range (line %d)' % held[mo.group(2)])
    # calls
    for mo in re.finditer(r'(?<![\w.])(vector\.slice|string\.sub|vector\.find|string\.find|math\.random|' + ITER + r')\s*\(', m):
        fn = mo.group(1); p = mo.end() - 1
        e, ar = group(m, p)
        if e is None: continue
        txt = [src[x:y].strip() for x, y in ar]
        if fn in ('vector.slice', 'string.sub'):
            if len(ar) < 3: continue           # j defaults to the end: unchanged
            i, j = txt[1], txt[2]
            notes = []
            if i == j: notes.append('slice(s, i, i): one element, now (s, i, i+1)')
            if re.search(r'#\s*[\w.@]+\s*-\s*1$', j): notes.append('j = #s-1: now omit j')
            if j == '-1': notes.append('j = -1: now omit j')
            elif INT.match(j) and int(j) < -1: notes.append('j = %s: now %d' % (j, int(j) + 1))
            put(mo.start(), e, 'slice', '; '.join(notes))
        elif fn in ('vector.find', 'string.find'):
            before = m[max(0, mo.start()-200):mo.start()]
            stmt = before[before.rfind('\n')+1:]
            after = m[e:e+3]
            two = re.search(r'\b(val|var|set|pin)\s+[\w.]+\s*,\s*[\w.]+.*=\s*$', stmt)
            last_arg = re.search(r'[(,]\s*$', stmt) and re.match(r'\s*\)', after)
            ret = re.search(r'(=>|\breturn\s*\(?)\s*$', stmt) and not re.search(r'[=!<>]=?\s*$', stmt[:-2] if stmt.endswith('=>') else stmt)
            if two: put(mo.start(), e, 'find', 'second result kept: now end+1')
            elif last_arg: put(mo.start(), e, 'find', 'last argument of a call: both results passed, the second is now end+1')
            elif ret: put(mo.start(), e, 'find', 'returned: a caller may keep the second result')
        elif fn == 'math.random':
            if len(ar) == 2: put(mo.start(), e, 'random', 'a..b-1 now: (a, b+1)')
        else:
            # iter.f(a, b, ...): a range spread in the arguments
            arity = {'fold': 3, 'zip': 99, 'min': 2, 'max': 2, 'sum': 1}.get(mo.group(2), 2)
            if len(ar) > arity and not (m[ar[0][0]:ar[0][1]].strip().startswith('(')):
                put(mo.start(), e, 'iter-spread', 'the first two arguments may be a range')
    return sorted(set(out))

SKIP = {'.git', 'build', 'data', 'ext', 'deps'}
def files(args):
    for a in args:
        if os.path.isdir(a):
            for dp, dn, fn in os.walk(a):
                dn[:] = sorted(d for d in dn if d not in SKIP)
                for x in sorted(fn):
                    if x.endswith('.atm'): yield os.path.join(dp, x)
        else:
            yield a

if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.stderr.write('usage: review14.py <file or dir>...\n'); sys.exit(2)
    total = {}
    for f in files(sys.argv[1:]):
        src = open(f, encoding='utf-8', errors='surrogateescape').read()
        for line, kind, code, note in review(f, src):
            total[kind] = total.get(kind, 0) + 1
            print('%s:%d: %s: %s%s' % (f, line, kind, code, ('    ;; ' + note) if note else ''))
    sys.stderr.write('review14: %s\n' % (', '.join('%s %d' % kv for kv in sorted(total.items())) or 'nothing'))
