# Adaptations of the reference cases to this language, applied by
# `tst/extract.py`.
#
#   idx     literal indexes move to base 0: `@1` and `@(1)` become
#           `@0` and `@(0)`
#   ops     `print(a OP b)` becomes a call, for the operators that
#           became functions
#   sub     textual replacements, in order
#   last    the program ends with a `spawn`, which is now an error: it
#           gets a `nil` after it
#   accept  the output differs from the reference by design, for the
#           given reason
#
# A case that is only rewritten must still give the output that the
# reference expects.
#
# Since the tag type (atmos-strings#1b, atmos#80), a tag is not a string
# and shows with its colon: `print(:x)` gives `:x`, where the reference
# gives `x`. The outputs of the golden cases that print a tag differ
# from the reference by that colon only, and are not listed one by one.
#
# Since strings are vectors of bytes (atmos-strings #4), a literal in single
# quotes is a byte, an integer: every string in single quotes of the
# reference is written in double quotes (`squote`), in every case, and the
# cases are not listed one by one.

BASE0 = 'indexes start at 0'
MSG   = 'the error has another message'
DEAD  = 'a terminated task needs no owner'
TYPE  = 'tasks and pools have their own types'
LAST  = 'a spawn is not the last statement of its block'
VALF  = 'a func or task inside a block takes val (atmos-lang#166)'
TWICE = 'a name is declared once at the top level (atmos-lang#166)'

CTOR  = 'a constructor as an index is a compile error (atmos-strings#11a)'
CAT   = 'a string concatenates only with a string (atmos-strings#16b)'
# `==` with a constructor as an operand is a compile error
# (atmos-strings#8a): the identity of two constructors by `raw.equal`
EQCTOR = [
    ('print([] ==  [])', 'print(raw.equal([], []))'),
    ('print([] !=  [])', 'print(!raw.equal([], []))'),
    ('print([]  ==  [])', 'print(raw.equal([], []))'),
    ('print([1] !=  [1])', 'print(!raw.equal([1], [1]))'),
    ('print([[],[]] ==  [[],[]])', 'print(raw.equal([[],[]], [[],[]]))'),
    ('print([[],[]] !=  [[],[]])', 'print(!raw.equal([[],[]], [[],[]]))'),
]

# vector push and pop written with explicit positions
PUSH = [('t@(#t) = nil', 't@(#t-1) = nil'), ('#t+1', '#t')]

IDX = { 'idx': True }
END = { 'last': True }

ADAPT = {
    '0008': { 'ops': True },
    '0009': { 'ops': True },
    '0010': { 'sub': [('(2 ** 3) ** 2', 'math.pow(math.pow(2,3), 2)')] },
    '0021': { 'accept': 'an expression may be a statement' },
    '0039': { 'accept': MSG },
    '0043': { 'accept': 'val is immutable, also in a multiple declaration' },
    '0046': { 'accept': BASE0 },
    '0047': { 'accept': MSG },
    '0048': { 'sub': [('([1])@([])', '([1])@(xval.copy([]))')],
              'how': CTOR },
    '0049': { 'sub': [('(([1])@1)@1', '(([0])@0)@0')] },
    '0050': { 'sub': [('(([1])@1)', '(([0])@0)')] },
    '0055': { 'sub': PUSH + [('t@1', 't@0')] },
    '0056': { 'sub': PUSH },
    '0057': { 'sub': PUSH },
    '0058': { 'sub': PUSH + [('t@(2)', 't@(1)')] },
    '0060': { 'sub': PUSH },
    '0061': { 'sub': PUSH + [('t@1', 't@0'), ('t@(2)', 't@(1)'), ('t@3', 't@2')] },
    '0063': { 'sub': [('t@(#t)', 't@(#t+1)')], 'accept': BASE0 },
    '0077': { 'sub': [('func g ()', 'val func g ()')] },
    '0078': { 'sub': [('func g ()', 'val func g ()')] },
    '0105': { 'accept': BASE0 },
    '0106': { 'accept': BASE0 },
    '0112': { 'accept': BASE0 },
    '0113': { 'accept': BASE0 },
    '0121': { 'accept': 'break is lexical' },
    '0131': { 'accept': MSG },
    '0164': { 'accept': TYPE },
    '0171': { 'sub': [("'table'", "'xtask'")] },
    '0172': { 'sub': [("'table'", "'xtask'")] },
    '0178': END,
    '0180': END,
    '0182': { 'sub': [('task T (v)', 'val task T (v)')], 'how': VALF },
    '0183': { 'sub': [('task T (v)', 'val task T (v)'), ('b ?? :xtask.done', 'b ?? ::done::')], 'how': VALF },
    '0202': { 'accept': MSG },
    '0203': { 'accept': MSG },
    '0216': { 'accept': MSG },
    '0223': { 'ops': True },
    '0224': { 'ops': True },
    '0225': { 'ops': True },
    '0226': { 'ops': True },
    '0227': { 'ops': True },
    '0185': { 'sub': [('"A" ++ v', '"A" ++ xto.string(v)'),
                      ('"B" ++ v', '"B" ++ xto.string(v)')],
              'how': CAT },
    '0228': { 'ops': True, 'sub': EQCTOR },
    '0229': { 'ops': True, 'sub': EQCTOR },
    '0230': { 'ops': True, 'sub': EQCTOR },
    '0231': { 'ops': True },
    '0232': { 'ops': True },
    '0235': { 'sub': PUSH },
    '0241': { 'ops': True, 'accept': '?? compares tables field by field' },
    '0242': { 'ops': True },
    '0243': { 'accept': 'a tag is a tag or nil (atmos-tag#3a, atmos-strings#1b)' },
    '0244': { 'sub': [('(\\===)(', 'X.eq(')] },
    '0253': END,
    '0254': END,
    '0255': { 'idx': True, 'last': True },
    '0262': { 'accept': MSG },
    '0263': END,
    '0277': { 'sub': [('print(co)', 'print(type(co))')], 'accept': DEAD },
    '0281': { 'accept': DEAD },
    '0282': { 'sub': [('spawn U()', 'pin u = spawn U()\n            u')],
              'how': LAST },
    '0294': IDX,
    '0295': IDX,
    '0297': IDX,
    '0299': IDX,
    '0300': IDX,
    '0301': IDX,
    '0303': IDX,
    '0304': { 'sub': [('e@(1)', 'e@(0)'), ('it@1', 'it@0')],
              'accept': 'catch does not stop a return' },
    '0305': IDX,
    '0306': IDX,
    '0307': IDX,
    '0308': IDX,
    '0309': IDX,
    '0310': IDX,
    '0313': IDX,
    '0314': IDX,
    '0315': IDX,
    '0316': IDX,
    '0317': IDX,
    '0318': IDX,
    '0319': IDX,
    '0321': { 'sub': [("type(e)!='table'", "type(e)==:tag")] },
    '0323': IDX,
    '0327': IDX,
    '0328': IDX,
    '0335': END,
    '0336': END,
    '0337': { 'sub': [('var t1\n        pin t1', 'pin t1')], 'how': TWICE },
    '0338': { 'accept': DEAD },
    '0348': { 'sub': [("'table'", "'xtask'")] },
    '0356': IDX,
    '0357': END,
    '0368': END,
    '0379': END,
    '0415': { 'accept': 'a type is constant: no state of a task (atmos-tag#9)' },
    '0423': END,
    '0425': { 'accept': TYPE },
    '0437': { 'accept': 'a type is constant: no state of a task (atmos-tag#9)' },
    '0438': { 'sub': [('atmos.gc()', ''),
                      ('await((xto.string(n)))', 'await(xto.tag(xto.string(n), true))')],
              'accept': 'a terminated task leaves its pool at once' },
    '0444': IDX,
    '0458': END,
    '0459': END,
    '0460': END,
    '0462': { 'accept': 'the error points to the expression' },
    '0475': { 'last': True,
              'accept': 'await combinators follow the precedence of C' },
    '0478': END,
    '0479': END,
    '0484': END,
    '0489': { 'accept': BASE0 },
}

###############################################################################

import re

OPS = {
    '**':  'math.pow(%s, %s)',
    '===': 'X.eq(%s, %s)',
    '=!=': 'X.neq(%s, %s)',
    '=>=': 'X.gte(%s, %s)',
    '=<=': 'X.lte(%s, %s)',
    '?>':  'X.xin(%s, %s)',
    '!>':  'X.nin(%s, %s)',
}

def ops (src):
    def one (m):
        a, op, b = m.group(1), m.group(2), m.group(3)
        return 'print(' + (OPS[op] % (a.strip(), b.strip())) + ')'
    pat = r'print\((.*?) (\*\*|===|=!=|=>=|=<=|\?>|!>) (.*)\)'
    return '\n'.join(re.sub(pat, one, l, count=1) for l in src.split('\n'))

def idx (src):
    src = re.sub(r'@\((\d+)\)', lambda m: '@(%d)' % (int(m.group(1))-1), src)
    return re.sub(r'@(\d+)', lambda m: '@%d' % (int(m.group(1))-1), src)

# The strings in single quotes, in double quotes (atmos-strings #4).
# Comments, strings in double quotes and natives are kept.
def squote (src):
    out = []; i = 0; n = len(src)
    while i < n:
        c = src[i]
        if src.startswith(';;', i):
            e = src.find('\n', i)
            e = n if e < 0 else e
            out.append(src[i:e]); i = e; continue
        if c in '"`':
            j = i
            while j < n and src[j] == c: j += 1
            d = src[i:j]
            if len(d) == 1:
                k = j
                while k < n and src[k] != c and src[k] != '\n':
                    if src[k] == '\\' and c == '"': k += 1
                    k += 1
                k += 1
            elif len(d) == 2:
                k = j
            else:
                k = src.find(d, j)
                k = n if k < 0 else k + len(d)
            out.append(src[i:k]); i = k; continue
        if c == "'":
            j = i
            while j < n and src[j] == "'": j += 1
            d = src[i:j]
            if len(d) == 2:
                out.append('""'); i = j; continue
            if len(d) > 2:
                k = src.find(d, j)
                k = n if k < 0 else k
                out.append('"""' + src[j:k] + '"""'); i = k + len(d); continue
            k = j
            while k < n and src[k] != "'" and src[k] != '\n':
                if src[k] == '\\': k += 1
                k += 1
            body = src[j:k].replace("\\'", "'").replace('"', '\\"')
            out.append('"' + body + '"'); i = k + 1; continue
        out.append(c); i += 1
    return ''.join(out)

# Returns the adapted source, how it was rewritten (or None), and the
# reason to accept another output (or None).
def adapt (num, src):
    src = squote(src)
    a = ADAPT.get(num)
    if a is None:
        return src, None, None
    how = []
    if a.get('idx'):
        src = idx(src)
        how.append(BASE0)
    if a.get('ops'):
        src = ops(src)
        how.append('operators that became functions')
    for old, new in a.get('sub', []):
        src = src.replace(old, new)
    if a.get('sub') and not how:
        how.append(a.get('how', 'rewritten'))
    if a.get('last'):
        last = src.rstrip().split('\n')[-1]
        ind  = last[:len(last)-len(last.lstrip())]
        src  = src.rstrip() + '\n' + ind + 'nil\n    '
        how.append(LAST)
    return src, ', '.join(how) or None, a.get('accept')
