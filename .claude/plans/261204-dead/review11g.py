#!/usr/bin/env python3
# atmos-slices#11g: a one-time review of dead values.
#
# Lists, per file and line, every form whose meaning changed when a dead
# value got the type `dead.<kind>` (lang-next, branch dead). It changes
# nothing: each line is a site to read and, if needed, rewrite by hand:
#
#   gone      :xtask.dead.gone -> :dead.xtask
#   xtask     :xtask.dead: a task that terminated in scope is now
#                 :xtask.done, one out of its scope :dead.xtask; a test of
#                 "it is over" is now `t ?? :xtask.done || t ?? :dead`
#   kind      :table.dead, :bytes.dead, ... -> :dead.table, :dead.bytes, ...
#   own-tag   a tag of the program named :dead or :dead.*: `==` and `??`
#                 between tags are unchanged (a tag is never dead), but
#                 `v ?? :dead` over a reference now also holds for any dead
#                 value; rename it if such a test exists
#   string    "xtask.dead" and the like in a string (a comparison with
#                 xto.string(type(v)))
#
# Not found: `v ?? :table` (or :bytes, :tasks, :xtask) over a value that
# may be dead, which is now false for it.
#
# Usage: review11g.py <file or dir>...    (prints `file:line: kind: code`)
import sys, os, re
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '261204-exclusive'))
from review14 import mask, files

KINDS = 'table|bytes|function|task|tasks|native'

def review(src):
    m = mask(src)
    out = []
    lines = src.split('\n')
    def put(pos, kind, note):
        ln = src.count('\n', 0, pos) + 1
        code = ' '.join(lines[ln-1].split())
        if len(code) > 100: code = code[:97] + '...'
        out.append((ln, kind, code, note))
    for mo in re.finditer(r'(?<![\w.]):xtask\.dead\.gone\b', m):
        put(mo.start(), 'gone', 'now :dead.xtask')
    for mo in re.finditer(r'(?<![\w.]):xtask\.dead\b(?!\.gone)', m):
        put(mo.start(), 'xtask', 'terminated in scope: :xtask.done; out of scope: :dead (both: "it is over")')
    for mo in re.finditer(r'(?<![\w.]):(' + KINDS + r')\.dead\b', m):
        put(mo.start(), 'kind', 'now :dead.' + mo.group(1))
    for mo in re.finditer(r'(?<![\w.]):dead\b', m):
        put(mo.start(), 'own-tag', 'a tag :dead of the program: unchanged between tags; over a reference, ?? :dead holds for dead values')
    # strings: in the source, where the mask blanked them
    for mo in re.finditer(r'"[^"\n]*\b(xtask\.dead(\.gone)?|(' + KINDS + r')\.dead)\b[^"\n]*"', src):
        if m[mo.start()+1:mo.end()-1].strip() == '':
            put(mo.start(), 'string', 'a type name in a string')
    return sorted(set(out))

if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.stderr.write('usage: review11g.py <file or dir>...\n'); sys.exit(2)
    total = {}
    for f in files(sys.argv[1:]):
        src = open(f, encoding='utf-8', errors='surrogateescape').read()
        for line, kind, code, note in review(src):
            total[kind] = total.get(kind, 0) + 1
            print('%s:%d: %s: %s    ;; %s' % (f, line, kind, code, note))
    sys.stderr.write('review11g: %s\n' % (', '.join('%s %d' % kv for kv in sorted(total.items())) or 'nothing'))
