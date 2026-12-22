# TODO: session `atmos-concat`

A study of `a ++ b`, `set a ++= b`, `a <++ b` and `a ++> b`: every pair of
operands, measured, and whether the four agree with each other. Asked by the
author on 2026-12-22 (from `pico-lessmilk`). Nothing was changed in the
compiler, the runtime or the manual. Items are `#N`, never reused.

Measured on lang `cde1aeb` (`main`, 2026-12-22): 441 pairs of operands for
each operator, and the special cases below.

## Summary

| | `a ++ b` | `set a ++= b` | `a <++ b` | `a ++> b` |
|---|---|---|---|---|
| changes | nothing, a new value | `a` | `a` | `b` |
| is | an expression | a statement | an expression, gives `a` | an expression, gives `b` |
| keys of the other side | kept, `b` wins | kept, `b` wins | ignored | ignored |
| other side | table, slice, pool; bytes with bytes | the same | any iterable but a number | any iterable but a number |
| tag of the other side | joins (two different: an error) | joins (two different: an error) | ignored | ignored |

So there are two operations under one name: `++` and `++=` *merge entries*,
`<++` and `++>` *append members*. On vectors with no other keys and no tag,
the four always agree.

## Decided

By the author, 2026-12-22, in `atmos-concat` ("1B 2A 3A"), over three
questions; not implemented yet, handed to `atmos-lang`:

- `1B`: #1B, and #3B with it: a table on the other side of `<++` and `++>`
  gives its entries, with keys and tag, as in `++`. This revises atmos#131a.
  `atmos-lang` counts the uses in the ports before the change.
- `B`, later the same day: on a repeated key, *what enters wins*, over the
  side that changes. In `<++`, `++=` and `++` it is `b` (`a ++ b` is a copy
  of `a` that `b` enters); in `a ++> b` it is `a`: `[x=100] ++> [x=1]` is
  `[x=100]`. It replaces "`b` wins in the three" of #1B. A repeated key in
  `++` is not an error. Tags: the rule of `++` in the four: the same tag, or
  the only one; two different are an error.
- `2A`: the defects #4 to #8 are corrected: #5A (an error on a slice and on a
  pool), #7A (`++>` gives what `++` gives,
  but for a key that both sides have, where `a` wins).
- `3A`: #10 one wording, #9A one line in the manual, #11 as it is.
- #2 stays as it is (2A of the item): only the hint in the error.

## Index

| # | Title | Kind | Recommended |
|---|---|---|---|
| #1 | `<++` and `++>` ignore the keys, `++` and `++=` keep them | design, reopens atmos#131a | 1B: keep the keys of a table |
| #2 | `<++` takes iterators and strings, `++` and `++=` do not | design, decided (atmos-oo#16a, strings#16b) | 2A: as now, with a hint in the error |
| #3 | The tag joins in `++` and `++=`, not in `<++` and `++>` | design | follows #1 |
| #4 | `set c ++= :B []` changes the tag of a constant | defect | fix |
| #5 | `set s ++= x` on a slice or a pool replaces it by a new table | defect (slice), undefined (pool) | an error in both |
| #6 | `++=` refuses a pinned value that `<++` accepts | defect | fix |
| #7 | Keys after a hole: `++>` and `++` lose a value | defect (`++>`), documented rule (`++`) | the same result in the four |
| #8 | A void table is empty for `++`; void bytes are still read | defect | fix |
| #9 | An error in the middle leaves the target half changed | remark | 9A: as now, documented |
| #10 | The same mistake has different messages | wording | one wording |
| #11 | Mixed chains change only the nearest operand | remark | as now |

## Inconsistencies

### #1 Keys: merge or append

```
val obj = [37, x=1, y=2] ; val dst = [x=100]
obj ++ dst              ;; [37, x=100, y=2]
set obj ++= dst         ;; [37, x=100, y=2]
obj <++ dst             ;; [37, 100, x=1, y=2]
dst ++> obj             ;; [100, 37, x=1, y=2]
```

It is inconsistent: the arrow should say only *which side changes*, but it
also changes *what is joined*. The mistake is silent: the values land in the
vector, with no error. "Keys ignored" was decided in atmos#131a, for the
case of an iterator, which has no keys; a table with keys came along.

- 1A: as now; the manual already tells the difference.
- 1B: a table on the other side gives its entries, as in `++`; an iterable
  that is not a table (an iterator, a string, a function) gives its members,
  as now. Then one law holds for tables: `a ++ b`, `a <++ b` and `a ++> b`
  have the same content, and the arrow only says where it is stored. In the
  three `b` wins, so `[x=100] ++> [x=1]` is `[x=1]`. Values with no keys are
  `a <++ iter.v(t)`, which works today (`[] <++ iter.v([x=5, y=6])` is
  `[5, 6]`). Vectors do not change. It breaks only a `<++` or `++>` whose
  other side is a table with keys.
- 1C: a table with keys on the other side is an error, that points to `++=`
  or `iter.v`.
- 1D: other names for `<++` and `++>`, without `++`.

Recommended: **1B**. 1C is the safer step if the ports do use the values
of a table with keys. The ports were not measured here: `atmos-lang` should
count the uses before a change.

### #2 What the other side may be

```
[1] <++ iter.v([5, 6])       ;; [1, 5, 6]
[1] ++ iter.v([5, 6])        ;; ERROR: unexpected function :iter.source
[1] <++ "ab"                 ;; [1, 97, 98]
[1] ++ "ab"                  ;; ERROR: unexpected bytes
s <++ ["c", 33]              ;; s is abc!
s ++ ["c", 33]               ;; ERROR
```

A difference, but decided: `++` joins values, not iterators (atmos-oo#16a),
and a string only with a string (atmos-strings#16b). `++=` follows `++`, by
the rule of `set x OP= e`.

- 2A: as now; the error of `++` and `++=` with an iterator points to `<++`.
- 2B: `++=` takes what `<++` takes (and then differs from `++`).

Recommended: **2A**.

### #3 Tags

```
:A [1] ++ :B [2]             ;; ERROR: different tags :A and :B
:A [1] <++ :B [2]            ;; :A [1, 2]
[1] ++ :A [2]                ;; :A [1, 2]
[1] <++ :A [2]               ;; [1, 2]
:A [1] ++> [2]               ;; [1, 2]
```

It follows from #1: members have no tag, entries of a table do.

- 3A: as now.
- 3B: with 1B, a table on the other side also brings its tag, with the rule
  and the error of `++`.

Recommended: **the same letter as #1** (3B with 1B, 3A otherwise). In all
cases, `:A` with `:A.B` is "different tags" in `++` (atmos-oo#16a as it is).

### #4 The tag of a constant changes (defect)

```
val k = func () { &[1] }
val c = k()
set c ++= :B []              ;; no error
print(k())                   ;; :B [1]   the constant itself changed
```

The same with `data.freeze`. The check of a frozen table is done by each
store, and `[]` has no entry to store, but the tag is still written
(`a_cat_set`, `src/runtime/ops.c`). For the same reason `set c ++= []` on a
constant table is silent, while `c <++ []`, and `++= ""` on a constant
string, are errors.

Recommended: check the target before anything, as `<++` does (`cat_dst`).

### #5 `++=` on a slice or a pool makes a new table

```
val base = [1, 2, 3]
var s = base[0, 2]
set s ++= [9]                ;; s is a new table [1, 2, 9], base unchanged
```

The manual (Slices) says that `set s ++= x` is an error. It is one only on
a `val`, with another message ("expected table or mutable variable : got
slice"). On a `var` or a field, the value of the slice is replaced by a
table. A pool in a `var` too: `set p ++= [9]` makes `p` a table. `<++` is an
error in both.

These are the only two cases in which `++=` rebinds the name: in all the
others it changes the value in place, or fails.

- 5A: an error in both, as `<++` ("a slice does not grow"). Then `++=`
  never rebinds, and its rule in the manual has no exception.
- 5B: as now, documented.

Recommended: **5A**.

### #6 `++=` refuses a pinned value that `<++` accepts (defect)

```
func f () {
    pin o = [9]
    val a = [1] ; set a[+] = o          ;; OK
    val b = [1] ; b <++ [o]             ;; OK
    val c = [1] ; set c ++= [o]         ;; ERROR: invalid escape
}
```

The manual says that a table that only its name refers to may receive `o`
(its floor rises), and that `++=` stores each entry as `set x[k] = v`. The
probable cause: `++=` reads its target into a temporary, which counts as a
second reference (`gen_set_op` and `gen_read`, `src/compiler/coder.c`).

Recommended: fix, so that it accepts what `<++` accepts.

### #7 A key after a hole

```
[7, 8, 9] ++> [1, 2, .[4]=5]     ;; [7, 8, 9, 1, 2]       the 5 is lost
[7, 8, 9] ++  [1, 2, .[4]=5]     ;; [7, 8, 9, 1, 5]       the 2 is lost
[1, 2] ++  [nil, 5]              ;; [1, 5]                the 2 is lost
[1, 2] <++ [nil, 5]              ;; [1, 2, 5]
```

`++>` contradicts the manual, which says that the other keys of `b` stay. In
`++` and `++=` it is the written rule (a key that is not in the vector of `b`
stays as it is, and wins), but a surprise when the hole is a `nil`.

- 7A: `++>` gives what `++` gives (key `4` wins). `++` as now, with the case
  of `nil` in the manual.
- 7B: all integer keys of `b` go in sequence, in the four: `[1, 2] ++ [nil,
  5]` is `[1, 2, 5]`, and nothing is lost.
- 7C: as now, documented.

Recommended: **7A**, the smallest change with one rule.

### #8 Void values (defect)

`v` is a table and `s` a string whose block ended (`v ?? ::void::`):

| Expression | Result |
|---|---|
| `v ++ [3]`, `[3] ++ v` | `[3]`: read as empty, no error |
| `set a ++= v`, `a <++ v`, `v ++> a` | ERROR: void table |
| `s ++ "x"`, `m ++= s`, `m <++ s` | ERROR: void bytes |
| `s ++> m`, `[1] <++ s` | the old bytes of `s`, no error |

The manual says that a use of what a void value held is an error. The last
row is wider than these operators: `loop _, c in s` reads the old bytes too.

Recommended: an error in all of them, the loop included.

### #9 An error in the middle

```
pin v = [1]
do {
    pin o = [9]
    catch true { [2, o, 3] ++> v }      ;; ERROR: invalid escape
}
print(v)                                ;; [2]: the 1 is lost
```

`++=` and `<++` leave `[1, 2]`: what was stored before the error stays. In
`++>` an element of `b` itself is lost. On bytes nothing changes on an error.

- 9A: as now, one line in the manual.
- 9B: check all members before the first store (a cost in each use).

Recommended: **9A**.

### #10 Messages

| Mistake | `++` | `++=` | `<++` and `++>` |
|---|---|---|---|
| a target that is not a table | unexpected nil | unexpected nil (on a `val`: expected table or mutable variable : got nil) | expected table or bytes : got nil |
| other side `nil` | unexpected nil | unexpected nil | expected iterable : got nil |
| a table with a number | unexpected number | unexpected number | unexpected number : use `set t[+] = v` ... |
| a string with a number | ... use `set s[+] = c` ... | the same | the same |
| a constant target | - | invalid set : constant table | the same |

`++=` names itself `++` in its errors. The order of the checks differs too:
with both sides wrong, `<++` and `++>` complain of the target, and `++=` of the
other side (`"ab" <++ 1` is "constant bytes", `++=` is "unexpected number").

Recommended: the wording `expected ... : got ...` in the four, each with its
own name, the hint of `set t[+] = v` also in `++` and `++=`, and the target
checked first.

### #11 Mixed chains (remark)

The four have one precedence and associate to the left. The results always
have the same content (`[1, 2, 3]` below), but what changes is only the
nearest operand:

| Expression | `a` | `b` | `c` |
|---|---|---|---|
| `a ++ b ++ c` | [1] | [2] | [3] |
| `a <++ b <++ c` | [1, 2, 3] | [2] | [3] |
| `a <++ b ++ c` | [1, 2] | [2] | [3] |
| `a <++ (b ++ c)` | [1, 2, 3] | [2] | [3] |
| `a ++ b <++ c` | [1] | [2] | [3] |
| `a ++> b ++> c` | [1] | [1, 2] | [1, 2, 3] |
| `a ++> b ++ c` | [1] | [1, 2] | [3] |
| `a ++> b <++ c` | [1] | [1, 2, 3] | [3] |
| `a <++ b ++> c` | [1, 2] | [2] | [1, 2, 3] |

The traps are `a <++ b ++ c` (`a` does not get `c`) and `a ++> b ++> c` (`b`
changes too). They follow from the rule, which is written in the manual.

Recommended: as now.

## What is consistent

- Vectors with no holes, no other keys and no tag: the same content in the
  four.
- Duplicate keys: `b` wins in `++` and `++=`. There are none in the others.
- `nil` as a value is no entry (`[x=1] ++ [x=nil]` is `[x=1]`): none of the
  four removes a key.
- A value with itself: `v ++ v`, `set v ++= v`, `v <++ v`, `v ++> v`, and `v`
  with a slice of itself, all work: the other side is read before the first
  store. With keys, #1 shows (`[1, 2, x=9]`: `++=` gives `[1, 2, 1, 2, x=9]`,
  `<++` gives `[1, 2, 1, 2, 9, x=9]`).
- `a ++ b` is always a new value, even with an empty side, and shallow.
- Places: `set ... ++=` and `<++` both work on a `val`, a `var`, a `pin`, a
  parameter, a field, an index and `t[#]`, and both fail on an absent field.
  Only `<++` takes a temporary (`f() <++ [2]`); `set f() ++= [2]` is a syntax
  error, as any `set`. `<++=` and `++>=` do not exist.
- The operands are evaluated once, from left to right.

One remark on "keys ignored": an iterator with two results gives its first
one as the member, so `[1] <++ iter.nv([x=5, y=6])` is `[1, :x, :y]`.

## The grid

Rows are `a`, columns are `b`. All of it was run, each pair with new values.

- `ok`: a result; `new`: `++=` replaced the value of the name (#5)
- `X`: unexpected TYPE; `N`: unexpected number, with a hint
- `T`: different tags; `C`: constant or frozen target
- `S`: a slice does not grow; `D`: expected table or bytes
- `I`: expected iterable; `B`: expected bytes or byte

The operands:

| Name | Value | Name | Value |
|---|---|---|---|
| vec | `[1, 2]` | pin | a pinned `[9]` |
| keys | `[x=1]` | slT | a slice of a table |
| mix | `[1, x=1]` | slB | a slice of bytes |
| [] | `[]` | pool | a pool with one task |
| tagA, tagB | `:A [1]`, `:B [2]` | iter | `iter.v([5, 6])` |
| mstr | `data.copy("ab")` | fun | a function that gives 1, 2 |
| lit | `"cd"` | num, flt | `3`, `1.5` |
| cst | `&[7]` | tag | `:x` |
| frz | `data.freeze([8])` | nil, bool | `nil`, `true` |

A task, a native and a task prototype are errors on both sides of `++` and
`<++` (not run for the other two).

### `a ++ b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
keys  ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mix   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
[]    ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagA  ok   ok   ok   ok   ok   T    X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagB  ok   ok   ok   ok   T    ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mstr  X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
lit   X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
cst   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
frz   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
pin   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
slT   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
slB   X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
pool  ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
iter  X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
fun   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
num   X    X    X    X    X    X    N    N    X    X    X    X    N    X    X    X    X    X    X    X    X
flt   X    X    X    X    X    X    N    N    X    X    X    X    N    X    X    X    X    X    X    X    X
tag   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
nil   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
bool  X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
```

### `set a ++= b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
keys  ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mix   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
[]    ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagA  ok   ok   ok   ok   ok   T    X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagB  ok   ok   ok   ok   T    ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mstr  X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
lit   X    X    X    X    X    X    C    C    X    X    X    X    C    X    X    X    N    N    X    X    X
cst   C    C    C    ok   C    C    X    X    C    C    C    C    X    C    X    X    X    X    X    X    X
frz   C    C    C    ok   C    C    X    X    C    C    C    C    X    C    X    X    X    X    X    X    X
pin   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
slT   new  new  new  new  new  new  X    X    new  new  new  new  X    new  X    X    X    X    X    X    X
slB   X    X    X    X    X    X    new  new  X    X    X    X    new  X    X    X    N    N    X    X    X
pool  new  new  new  new  new  new  X    X    new  new  new  new  X    new  X    X    X    X    X    X    X
iter  X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
fun   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
num   X    X    X    X    X    X    N    N    X    X    X    X    N    X    X    X    X    X    X    X    X
flt   X    X    X    X    X    X    N    N    X    X    X    X    N    X    X    X    X    X    X    X    X
tag   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
nil   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
bool  X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
```

### `a <++ b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
keys  ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
mix   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
[]    ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
tagA  ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
tagB  ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
mstr  ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   B    ok   ok   N    N    I    I    I
lit   C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C
cst   C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C
frz   C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C
pin   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
slT   S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S
slB   S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S
pool  D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
iter  D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
fun   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
num   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
flt   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
tag   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
nil   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
bool  D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
```

### `a ++> b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
keys  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
mix   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
[]    ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
tagA  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
tagB  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
mstr  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
lit   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
cst   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
frz   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
pin   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
slT   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
slB   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
pool  ok   ok   ok   ok   ok   ok   B    C    C    C    ok   S    S    D    D    D    D    D    D    D    D
iter  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
fun   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
num   N    N    N    N    N    N    N    C    C    C    N    S    S    D    D    D    D    D    D    D    D
flt   N    N    N    N    N    N    N    C    C    C    N    S    S    D    D    D    D    D    D    D    D
tag   I    I    I    I    I    I    I    C    C    C    I    S    S    D    D    D    D    D    D    D    D
nil   I    I    I    I    I    I    I    C    C    C    I    S    S    D    D    D    D    D    D    D    D
bool  I    I    I    I    I    I    I    C    C    C    I    S    S    D    D    D    D    D    D    D    D
```

### Results by kind of table

| `a`, `b` | `++` | `++=` | `<++` | `++>` |
|---|---|---|---|---|
| vec, vec | [1, 2, 1, 2] | the same | the same | the same |
| vec, keys | [1, 2, x=1] | the same | [1, 2, 1] | [1, 2, x=1] |
| keys, vec | [1, 2, x=1] | the same | the same | [1, 1, 2] |
| keys, keys | [x=1] | the same | [1, x=1] | [1, x=1] |
| mix, mix | [1, 1, x=1] | the same | [1, 1, 1, x=1] | [1, 1, 1, x=1] |
| vec, tagA | :A [1, 2, 1] | the same | [1, 2, 1] | :A [1, 2, 1] |
| tagA, vec | :A [1, 1, 2] | the same | the same | [1, 1, 2] |
| tagA, tagB | error | error | :A [1, 2] | :B [1, 2] |
| vec, mstr | error | error | [1, 2, 97, 98] | b is "\1\2ab" |
| mstr, vec | error | error | a is "ab\1\2" | [97, 98, 1, 2] |

## The grid after the decisions

Expected, not measured: nothing is implemented. Derived from the measured
grid by the rules of "Decided". `*` marks a pair whose class changes; the
results that change with the class still `ok` are in the table below.
The target is checked first (#10), so `++=` has the rows of `<++` for a
target that cannot change.

#### `a ++ b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
keys  ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mix   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
[]    ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagA  ok   ok   ok   ok   ok   T    X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagB  ok   ok   ok   ok   T    ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mstr  X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
lit   X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
cst   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
frz   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
pin   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
slT   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
slB   X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
pool  ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
iter  X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
fun   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
num   X    X    X    X    X    X    N    N    X    X    X    X    N    X    X    X    X    X    X    X    X
flt   X    X    X    X    X    X    N    N    X    X    X    X    N    X    X    X    X    X    X    X    X
tag   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
nil   X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
bool  X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X    X
```

#### `set a ++= b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
keys  ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mix   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
[]    ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagA  ok   ok   ok   ok   ok   T    X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
tagB  ok   ok   ok   ok   T    ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
mstr  X    X    X    X    X    X    ok   ok   X    X    X    X    ok   X    X    X    N    N    X    X    X
lit   C*   C*   C*   C*   C*   C*   C    C    C*   C*   C*   C*   C    C*   C*   C*   C*   C*   C*   C*   C*
cst   C    C    C    C*   C    C    C*   C*   C    C    C    C    C*   C    C*   C*   C*   C*   C*   C*   C*
frz   C    C    C    C*   C    C    C*   C*   C    C    C    C    C*   C    C*   C*   C*   C*   C*   C*   C*
pin   ok   ok   ok   ok   ok   ok   X    X    ok   ok   ok   ok   X    ok   X    X    X    X    X    X    X
slT   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*
slB   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*   S*
pool  D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
iter  D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
fun   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
num   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
flt   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
tag   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
nil   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
bool  D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*   D*
```

#### `a <++ b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
keys  ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
mix   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
[]    ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
tagA  ok   ok   ok   ok   ok   T*   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
tagB  ok   ok   ok   ok   T*   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
mstr  ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   B    ok   ok   N    N    I    I    I
lit   C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C
cst   C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C
frz   C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C    C
pin   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   ok   N    N    I    I    I
slT   S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S
slB   S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S    S
pool  D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
iter  D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
fun   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
num   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
flt   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
tag   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
nil   D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
bool  D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D    D
```

#### `a ++> b`

```
a \ b vec  keys mix  []   tagA tagB mstr lit  cst  frz  pin  slT  slB  pool iter fun  num  flt  tag  nil  bool
vec   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
keys  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
mix   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
[]    ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
tagA  ok   ok   ok   ok   ok   T*   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
tagB  ok   ok   ok   ok   T*   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
mstr  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
lit   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
cst   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
frz   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
pin   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
slT   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
slB   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
pool  ok   ok   ok   ok   ok   ok   B    C    C    C    ok   S    S    D    D    D    D    D    D    D    D
iter  ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
fun   ok   ok   ok   ok   ok   ok   ok   C    C    C    ok   S    S    D    D    D    D    D    D    D    D
num   N    N    N    N    N    N    N    C    C    C    N    S    S    D    D    D    D    D    D    D    D
flt   N    N    N    N    N    N    N    C    C    C    N    S    S    D    D    D    D    D    D    D    D
tag   I    I    I    I    I    I    I    C    C    C    I    S    S    D    D    D    D    D    D    D    D
nil   I    I    I    I    I    I    I    C    C    C    I    S    S    D    D    D    D    D    D    D    D
bool  I    I    I    I    I    I    I    C    C    C    I    S    S    D    D    D    D    D    D    D    D
```

### Results after the decisions

With a table on each side, `++=` and `<++` have the content of `a ++ b`, and
so does `++>`, but for a key that both sides have, where `a` wins:

| `a`, `b` | `++` and `++=` | `<++` now | `<++` after | `++>` now | `++>` after |
|---|---|---|---|---|---|
| [1, 2], [x=1] | [1, 2, x=1] | [1, 2, 1] | [1, 2, x=1] | [1, 2, x=1] | the same |
| [x=1], [1, 2] | [1, 2, x=1] | [1, 2, x=1] | the same | [1, 1, 2] | [1, 2, x=1] |
| [x=1], [x=2] | [x=2] | [2, x=1] | [x=2] | [1, x=2] | [x=1] |
| [1, 2], :A [1] | :A [1, 2, 1] | [1, 2, 1] | :A [1, 2, 1] | :A [1, 2, 1] | the same |
| :A [1], [1, 2] | :A [1, 1, 2] | :A [1, 1, 2] | the same | [1, 1, 2] | :A [1, 1, 2] |
| :A [1], :B [2] | error | :A [1, 2] | error | :B [1, 2] | error |
| [1, 2], [nil, 5] | [1, 5] | [1, 2, 5] | [1, 5] | [1, 2] | the same |

Two consequences:

- `dst ++> obj` writes over `obj`, as `obj <++ dst` does. With named keys
  only, the two do the same; they differ in the order of the vector. No
  operator fills in place only what `obj` does not have.
- `[1, 2] <++ [nil, 5]` starts to lose the `2`, as `++` does today: the key
  `1` of the other side is a key as any other.
