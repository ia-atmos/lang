#!/usr/bin/env python3
# Checks that doc/guide.md and tst/guide/ agree, with three markers:
#   - `<!-- tst/guide/NAME.atm -->` and then a fenced block: a visible
#     program, NAME.atm
#   - `<!-- tst/guide/NAME.atm` ... `-->`: a hidden program, NAME.atm
#     (e.g., the fragments of a section joined)
#   - `<!-- tst/guide/NAME.out` ... `-->`: the hidden output, NAME.out
# Every NAME.atm has a program and an output in the guide; and the
# paragraph just before a visible program ends with a colon (the step
# player of env-web splits the text of the steps by that).
import os, re, sys

here = os.path.dirname(os.path.abspath(__file__))
guide = open(os.path.join(here, '..', '..', 'doc', 'guide.md')).read()

vis = re.compile(r'<!-- tst/guide/([0-9a-z.-]+)\.atm -->\s*```\n(.*?)\n```', re.S)
hid = re.compile(r'<!-- tst/guide/([0-9a-z.-]+)\.atm\n(.*?)\n-->', re.S)
out = re.compile(r'<!-- tst/guide/([0-9a-z.-]+)\.out\n(.*?)\n-->', re.S)

fail = 0

# compares each block of the guide with its file
def check (ext, found):
    global fail
    names = set()
    for name, txt in found:
        names.add(name)
        path = os.path.join(here, name + '.' + ext)
        want = open(path).read().rstrip('\n') if os.path.exists(path) else None
        if txt != want:
            print('FAIL: doc/guide.md differs from tst/guide/%s.%s' % (name, ext))
            fail += 1
    return names

atms = check('atm', vis.findall(guide) + hid.findall(guide))
outs = check('out', out.findall(guide))

for name in sorted(atms - outs):
    print('FAIL: tst/guide/%s.atm has no output in doc/guide.md' % name)
    fail += 1

lines = guide.split('\n')
for i, l in enumerate(lines):
    # the colon only before a visible program
    if l.startswith('<!-- tst/guide/') and l.endswith('.atm -->'):
        j = i - 1
        while j >= 0 and lines[j].strip() == '':
            j -= 1
        if not lines[j].rstrip().endswith(':'):
            print('FAIL: the paragraph before %s does not end with a colon' % l)
            fail += 1

for f in sorted(os.listdir(here)):
    if f.endswith('.atm') and f[:-4] not in atms:
        print('FAIL: tst/guide/%s is not in doc/guide.md' % f)
        fail += 1

print('guide: %d examples, %d differences' % (len(atms), fail))
sys.exit(1 if fail else 0)
