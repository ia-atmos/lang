#!/usr/bin/env python3
# Lists the places of a project whose meaning changed when ranges and
# random numbers came to exclude their end (atmos#196), for a review one
# by one. Before, `(a, b)` and `math.random(a, b)` included `b`, as Lua's
# math.random does; now `b` is excluded.
#
#   etc/review-ranges.py [dir-or-file ...]      (default: .)
#
# Each line is `file:line: kind: text`, with kind:
#   loop    `loop ... in (a, b [, s])`
#   range   `iter.range(a, b [, s])` or `(a, b [, s]) -> iter.range`
#   random  `math.random(a, b)`, `iter.random(seed, a, b)` or
#           `(seed, a, b) -> iter.random`
# A literal range or random with `b == a + 1` is marked "(one value)":
# `math.random(0, 1)` is always `0` now.
# It only reads the files; nothing is changed. A range kept in a variable
# and walked later (`val r = (0, n) ... loop i in r`) is not found.

import os, re, sys

def strip (line):
    # the code of a line, without its comment and with its strings blanked
    out = []
    i = 0
    q = None
    while i < len(line):
        c = line[i]
        if q:
            if c == '\\':
                out.append('  ')
                i += 2
                continue
            if c == q:
                q = None
                out.append(c)
            else:
                out.append(' ')
        elif c in '"\'':
            q = c
            out.append(c)
        elif line.startswith(';;', i):
            break
        else:
            out.append(c)
        i += 1
    return ''.join(out)

def group (src, i):
    # `src[i]` is '(': the arguments up to its ')' (top-level commas) and
    # the index after it, or None if it does not close in `src`
    depth = 0
    args = []
    start = i + 1
    for j in range(i, len(src)):
        c = src[j]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                args.append(src[start:j].strip())
                return args, j + 1
        elif c == ',' and depth == 1:
            args.append(src[start:j].strip())
            start = j + 1
    return None, None

INT = re.compile(r'^-?\d+$')

def one (a, b):
    return INT.match(a) and INT.match(b) and int(b) == int(a) + 1

def scan (path):
    try:
        lines = open(path, encoding='utf-8', errors='replace').read().split('\n')
    except OSError as e:
        print('%s: %s' % (path, e), file=sys.stderr)
        return []
    found = []
    for n, raw in enumerate(lines, 1):
        src = strip(raw)
        def add (kind, args, lo, hi):
            note = ''
            if lo is not None and one(lo, hi):
                note = ' (one value)'
            found.append('%s:%d: %s%s: %s' % (path, n, kind, note, raw.strip()))
        # loop ... in (a, b [, s])
        for m in re.finditer(r'\bloop\b[^{]*?\bin\s*\(', src):
            args, _ = group(src, m.end() - 1)
            if args and len(args) in (2, 3):
                add('loop', args, args[0], args[1])
        # iter.range(a, b [, s]) and iter.random(seed, a, b)
        for m in re.finditer(r'\biter\.(range|random)\s*\(', src):
            args, _ = group(src, m.end() - 1)
            if m.group(1) == 'range' and args and len(args) in (2, 3):
                add('range', args, args[0], args[1])
            elif m.group(1) == 'random' and args and len(args) == 3:
                add('random', args, args[1], args[2])
        # (a, b [, s]) -> iter.range  and  (seed, a, b) -> iter.random
        for m in re.finditer(r'->\s*iter\.(range|random)\b(?!\s*\()', src):
            k = m.start() - 1
            while k >= 0 and src[k] == ' ':
                k -= 1
            if k < 0 or src[k] != ')':
                continue
            depth = 0
            j = k
            while j >= 0:
                if src[j] in ')]}':
                    depth += 1
                elif src[j] in '([{':
                    depth -= 1
                    if depth == 0:
                        break
                j -= 1
            if j < 0:
                continue
            args, _ = group(src, j)
            if not args:
                continue
            if m.group(1) == 'range' and len(args) in (2, 3):
                add('range', args, args[0], args[1])
            elif m.group(1) == 'random' and len(args) == 3:
                add('random', args, args[1], args[2])
        # math.random(a, b)
        for m in re.finditer(r'\bmath\.random\s*\(', src):
            args, _ = group(src, m.end() - 1)
            if args and len(args) == 2:
                add('random', args, args[0], args[1])
    return found

def files (paths):
    for p in paths:
        if os.path.isdir(p):
            for root, dirs, fs in os.walk(p):
                dirs[:] = sorted(d for d in dirs if not d.startswith('.'))
                for f in sorted(fs):
                    if f.endswith('.atm'):
                        yield os.path.join(root, f)
        else:
            yield p

def main ():
    paths = sys.argv[1:] or ['.']
    total = 0
    for f in files(paths):
        for line in scan(f):
            print(line)
            total += 1
    print('%d to review' % total, file=sys.stderr)

if __name__ == '__main__':
    main()
