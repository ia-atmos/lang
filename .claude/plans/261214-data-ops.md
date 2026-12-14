# The operations on data: pairs, effects, properties

Session `atmos-data`, branch `data`. Asked by the author on 2026-12-14:
all the operations that change what a value is or who owns it, looked at
together, as pairs. This page is the final state after his decisions
data#1 to data#20 (his words are in `TODO-data.md`). The appendix keeps
the picture of the code before them.

Status, 2026-12-14:

- **On main** (branch `data-main`, head 334f2613, merged by the author):
  the three states of mutability, `&[...]` with computed entries, `&e`
  as a check only, `data.freeze` / `data.unfreeze`, the frozen closure,
  the end of the sign `*`. Reviewed here on src/ and by small programs;
  "ran" below means run on that head.
- **To do on `threads`** (atmos-threads, after its rebase on main):
  `move`, the lists, the lock, `await unshare`. Marked PENDING below;
  nothing of it was run.
- The ports are being migrated by atmos-lang.

## 1. The picture in one table

The points of the author: (1) the pair, (2) the goal, (3) syntax or
not, (4) exclusive tree, (5) the effect, (6) what it touches inside,
(7) an example, (8) **only because of threads?**, (9) the properties.

| # | Pair | Form | Syntax? | Exclusive tree? | **Only threads?** | Status |
|---|---|---|---|---|---|---|
| 1 | pin / unpin | `pin x = e` / `unpin x` | keywords: a declaration; a place emptied | no / the root only | **no** | unchanged |
| 2 | freeze / unfreeze | `data.freeze(x)` / `data.unfreeze(x)` | functions | yes / yes, and only a root | **yes**: kept for one case | on main |
| 3 | constant: constructor and check | `&[...]`, `"abc"` / `&e` | the constructor yes; the check is the same sign | no | **no** | on main |
| 4 | share / unshare | `share x` / `await unshare s` | keywords: a place emptied; an await | yes / by invariant | **yes** | `await`: PENDING |
| 5 | lock: in / out | `lock s (k, &cfg, move item) {...}` / last expression static or `move e` | keyword: a body | yes for `move` | **yes** | PENDING |
| 6 | move: in / out | `move x` in a list / `move e` on a last expression | keyword: a place emptied | yes in / by construction out | between owners **yes**; inside the program it is `unpin` | PENDING |
| 7 | lend / take back | `&x` in a list, around it `data.freeze` / `data.unfreeze` | a sign in the list | no (the value is frozen or a constant) | **yes** | PENDING for a frozen value |
| 8 | copy (no pair) | `data.copy(v)` | function | no | **no** | unchanged, the only copy |
| 9 | `set :out` (no pair) | `set :out p = t` | keyword | no | **no** | unchanged |

The sign `*` is gone: no `*"..."`, no copy by a sign; `*` is only the
product, also at the start of a line (on main).

New words: the keyword `move`; the functions `data.freeze` and
`data.unfreeze`. `data` needs `import data`, also for
`data.copy("")`, the mutable string.

## 2. The concepts

**Value, place, owner.** A place holds a value: a variable, a field,
the `pub` of a task, a temporary. An owner reclaims a dynamic value: a
block (pinned), nobody yet (unpinned, by its counts), the program (a
literal), a thread, a shared value. A name does not own.

**In place.** Freeze, unfreeze, move, share and unshare change the
state or the owner of the value itself: the same object. Copy makes new
objects.

**Exclusive tree.** An operation in place is only safe if nothing
outside reaches a part of the value that changes: the root has one
reference (its place), each table or string inside has one (its holder
inside the tree), so no name, field, closure or slice outside points
into it. What does not change may be shared: a constant inside any
tree; a frozen value inside a tree that moves.

Who checks it:

| Operation | Root | Inside | Where |
|---|---|---|---|
| `data.freeze(x)` | one reference, plus the one of the call | each mutable or frozen table and string: one reference; constants as they are; an open function, a native, a slice refused | `exclusive_chk`, tab.c (main) |
| `data.unfreeze(x)` | the same, and `x` is the ROOT of a freeze | the same | the same walk |
| `share x` | one reference, not pinned | each table and string: one reference; no frozen or constant value (a copy is explicit) | `share_chk`, thread.c |
| `move x`, in | one reference | each mutable table and string: one reference | PENDING |
| `move e`, out of a thread | made by the thread | no count: all is the thread's, by its mark | `res_deep`, `adopt`, thread.c |
| `unshare s` | the handle: one reference; no thread holds it | no count: by invariant | thread.c |
| `unpin x` | one reference | none: a part with another reference stays pinned | `unpin_chk`, task.c |

A count proves exclusivity because references are counted, with two
known exceptions, which shaped the design:

- A global, and now a captured `val`, that a frozen function reads is
  not a counted reference to the value. So what a frozen function may
  read is a CONSTANT, which never changes state; a frozen value is not
  one (data#7).
- A function adds the reference of its own call, so the count cannot
  tell "a name plus the call" from "a holder plus the call". So
  `data.unfreeze` takes only the root of a freeze, by a mark, not by
  the count (found in the review of `data-main`).

## 3. The properties of a value (point 9)

| Property | Values | Stored in |
|---|---|---|
| Kind | static (nil, boolean, number, tag) / dynamic (string, table, function, native, slice, task, pool) | the type |
| Mutability | mutable / frozen / constant; a function: open / frozen | `frozen` of tables and strings: 0, `A_FROZEN` (inside), `A_FROZEN_ROOT`, `A_CONST`; `closed` of functions |
| Owner | the program / nobody yet / a block / a thread / a shared value | `pinned` (0, 1, 2, `A_KONST`), `depth`; `clin` (`A_THR_MARK`, `A_SHR_BOX \| id`) |
| Life | live / retired / dead | `pinned == A_FIN`, the list of retired values |
| Aliasing | one reference or several; exclusive tree or not | `rc` (tested, not a state) |
| Tag | none / a tag | `tag` |

The three states of mutability:

| State | How it is born | Written again? | A frozen function reads it by name | `&x` in a list | `&e` |
|---|---|---|---|---|---|
| mutable | `[...]`, `data.copy(v)`, `a ++ b` and the operations | (it is) | no | no | error |
| frozen | `data.freeze(x)`: in place, deep | yes: `data.unfreeze(x)` on its root | no | yes | error |
| constant | `&[...]`, `"abc"`, a result of `to.string`, the libraries | never | yes | yes | passes |

- A constant is born, never made. `&[e1, e2]` evaluates its entries and
  checks that each is static or a constant: with literals only, one
  object per site, of the program; with computed entries, a new table
  at each evaluation, which follows the pin. No object changes state.
- A computed string is mutable; it enters a constant as
  `&[to.string(a ++ b)]` (`to.string` gives a constant copy).
- Frozen is deep, and a constant inside a frozen value stays a
  constant.
- A frozen function: no native code, calls no open function, and every
  name that it reaches, a global read by name or a captured local, is
  a `val` declared with a known constant (a literal, `&[...]`, a frozen
  function, an `&` expression).

Where each state may live (the columns Thread and Shared value are
the design; they wait for `threads` and were not run):

| | Unpinned | Pinned (block) | Program | Thread | Shared value |
|---|---|---|---|---|---|
| Mutable | `[1]` | `pin t = [1]` | no | made in a thread | after `share` |
| Frozen | `data.freeze(x)` | `pin` then `data.freeze` | no | `data.freeze` in a thread | no |
| Constant | `&[x]` | `pin k = &[x]` | `&[1]`, `"a"`, the libraries | `&[x]` in a thread | no |

The transitions:

```
              data.freeze(x)  [tree]
   MUTABLE --------------------------------> FROZEN          CONSTANT
      ^    <--------------------------------   |            (born so,
      |      data.unfreeze(x) [tree, root]     |             never left)
      +----------------------------------------+-----------------+
                  data.copy(v): a new mutable value

              pin, a store into a pinned place
   UNPINNED -------------------------------> PINNED (block)
     ^  ^   <-------------------------------    |
     |  |        unpin x  [root]                | end of the block
     |  |                                       v
     |  |                                     DEAD
     |  |   share x [tree]
     |  +---------------------------------> SHARED VALUE
     |      <---------------------------------   ^  |  lock: move in /
     |        await unshare s [invariant]        +--+  move out
     |
     |      move e, result  [by construction]
     +-------------------------------------  THREAD
            ----------------------------->
              move x, list  [tree]
```

| Operation | From | To | Requires | Leaves behind |
|---|---|---|---|---|
| `pin x = e` | unpinned | pinned | no owner yet; inside its window | |
| `unpin x` | pinned | unpinned | the root with one reference; data | nil |
| `data.freeze(x)` | mutable | frozen, `x` its root | exclusive tree; no open function, native, slice | the same place; a frozen, constant or static `x`: nothing happens |
| `data.unfreeze(x)` | frozen, a root | mutable | exclusive tree; a constant or a part is an error | the same place; a mutable or static `x`: nothing happens |
| `&[...]` | (new) | constant | each entry static or a constant | |
| `&e` | static or constant | the same | | |
| `data.copy(v)` | any data | (new) mutable, unpinned | no cycle | the original |
| `share x` | mutable, unpinned, of the program | of a new shared value | exclusive tree; nothing frozen or constant inside; not in a thread | nil |
| `await unshare s` | of the shared value | mutable, unpinned, of the program | awaits the threads that hold it; one reference to the handle | nil, a closed handle |
| `move x`, list of a thread | mutable, of the program | of the thread | exclusive tree | nil |
| `move e`, result of a thread | of the thread | of the program, unpinned | no open function, native, slice inside | the thread ends |
| `move x`, list of a lock | mutable, of who runs | of the shared value | exclusive tree | nil |
| `move e`, value of a lock | of the shared value | of who runs | a field emptied, or a value just made | nil in the field |
| `&x`, list | frozen or constant | the same, read | | released at the end |
| end of a block | pinned | dead | | references outside see `dead.<kind>` |

## 4. The pairs

### 4.1 `pin` / `unpin` (unchanged)

Lexical memory: `pin` gives a value to a block, which reclaims it at
its end, cycles included, and confines it; `unpin x` takes it out of
its place (a `pin` variable or a field, left with nil), the only way
out with no copy. Keywords. **Not because of threads**; a thread has
neither.

```
val t = do {
    pin t1 = [1, [2]]
    unpin t1                ;; without it: invalid escape
}
```

### 4.2 `data.freeze` / `data.unfreeze` (on main; ran)

A value that nothing writes, deep, for a time. It exists for one case
(the author, data#13): data built at run time that several threads
read at the same time with no copy, and that is written again
afterwards. Functions (data#16): they do not empty a place, and the
compiler does not need to see them, since a frozen value is not a
constant. They give `x`. Outside the pair they do nothing (data#20):
a freeze of a frozen, constant or static value; an unfreeze of a
mutable or static one. Errors: an alias (`invalid freeze : shared
table`), a constant (`invalid unfreeze : constant table`), a part
(`invalid unfreeze : part of a frozen value`).

```
import data
var map = load()
data.freeze(map)
par {
    val a = thread (&map) { astar(map, 1) }
} with {
    val b = thread (&map) { astar(map, 2) }
}
data.unfreeze(map)          ;; the threads ended: one reference
set map@0 = 1
```

**Only because of threads.** With none it only protects a value from
writes for a time. During the lend the count protects: the program
holds a reference for each thread, so the unfreeze is refused until
the last one ends (PENDING: `&x` of a frozen value in a list).

### 4.3 The constant: `&[...]`, `"abc"`, and the check `&e` (on main; ran)

What may be read by anyone, for ever: frozen functions, modules,
threads. Born so (data#11, data#15). `&e`, with or without
parentheses, checks that a value is static or a constant, and is that
value; on a `val` it tells the compiler that a frozen function may
read the name. **Not because of threads.**

```
val dirs = &[[0,1], [1,0]]              ;; one per site
val T    = &[r=colors.red@0, s=math.sin(0)]   ;; entries checked
val k    = &T                           ;; checked
&[a ++ b]                               ;; ERROR: mutable bytes at @0
```

### 4.4 `share` / `await unshare` (`await`: PENDING)

One mutable value that the program and its threads change together,
under a mutex. `share x` moves a value into a new shared value (`x` is
left with nil; a `pin` gives its value by `share unpin t`).
`await unshare s` moves it back, once no thread holds it, and closes
it; the wait is written (data#17). Keywords. **Only because of
threads.**

```
var cnt = [n=0]
pin s = share cnt                       ;; cnt == nil
thread (&s) { lock s () { set s.n = s.n + 1 } ; 1 }
val v = await unshare s                 ;; v == [n=1], s == nil
```

### 4.5 `lock`: in / out (PENDING)

The body reaches only `s` and its list, and calls only frozen
functions. What is made inside a lock belongs to the shared value
(data#3). In: `k` static, `&cfg` read, `move item`. Out: the last
expression is static, or `move e`. **Only because of threads.**

```
lock s (move item) { set s.l@+ = item ; set s.l@+ = [1, 2] }
val best = lock s () { move s.best }            ;; s.best == nil
val copy = lock s () { move data.copy(s.best) }
```

### 4.6 `move` (PENDING)

A change of owner with no copy: one value before, the same one after,
and the place left empty. A keyword (data#2, data#6), in the list and
on the last expression of a thread and of a lock. A copy enters by a
declaration before (data#14). Inside one program the move is `unpin`,
and it is enough: **between owners, only because of threads**.

```
var big = [1, 2, 3]
val r = thread (move big) {     ;; big == nil in the program
    set big@0 = 10              ;; the thread owns it
    move big                    ;; back, no copy
}
val c = data.copy(t)
thread (move c) { ... }         ;; a copy enters
```

Inside: on the way in, the exclusive tree, nil in the place, and
`clin = A_THR_MARK` on each object (an object of a thread: the thread
counts it, and never writes the header of any other). On the way out,
`adopt` clears the mark and adds the references to values of the
program that the thread did not count.

### 4.7 Copy, and `set :out` (unchanged)

`data.copy(v)`: deep, everything mutable (constants inside included),
a tree (sharing inside is not kept), a cycle is an error (data#5,
data#8). It is the only copy, and the mutable string:
`data.copy("abc")`. **Not because of threads.**

`set :out p = t`: a place of an outer block refers to a task or a pool
of an inner one, with no ownership; it sees a dead value after the
block. **Not because of threads.**

Transitions that no operation names: dead (the block of a pinned value
ends), retire (a pinned place is overwritten), drop (the last
reference of an unpinned value), emit (shared by the tasks that
receive it), the end of a thread, the end of a shared value.

## 5. The borders

| Border | In | Out |
|---|---|---|
| a block | `pin`, a store into a pinned place | `unpin x` |
| a thread | the list: `n` static; `&x` a constant or a frozen value; `move x` | the last expression: static; `&e`; `move e` |
| a lock | the list: `k`; `&cfg`; `move item`. What is made inside is the shared value's | the last expression: static; `move e` |
| a shared value | `share x` | `await unshare s` |

`thread (...) {...}` needs no `await`: a block that suspends is not
written with `await`; an expression that suspends is (data#17,
data#18).

## 6. The decisions

| Item | Decision |
|---|---|
| data#1 | a keyword per operation that needs syntax (revised by data#16 for freeze and unfreeze) |
| data#2 | the move is `move x`, in the list and on the last expression of a thread |
| data#3 | what is made inside a lock is the shared value's; its borders use `move` |
| data#4 | the sign `*` goes completely; `*` is only the product |
| data#5 | the copy is only `data.copy(v)` |
| data#6 | the name `move`, with no measure of the ports |
| data#7 | two states beside mutable: frozen and constant; a constant is never unfrozen |
| data#8 | `data.copy` as it was: deep, all mutable, a tree |
| data#9 | both the move into a thread and the lend exist |
| data#10 | a closure whose captures are `val`s with a known constant is a frozen function |
| data#11 | no value of run time becomes a constant; `&(e)` as a freeze goes |
| data#12 | `&x` in a list takes a constant or a frozen value |
| data#13 | freeze and unfreeze stay, for one case: a map read by several threads |
| data#14 | a copy enters a thread by a declaration before, then `move c` |
| data#15 | `&[...]` takes computed entries, each checked; the table is born a constant |
| data#16 | `data.freeze(x)` and `data.unfreeze(x)` are functions |
| data#17 | `await unshare s` is required |
| data#18 | `thread () {...}` needs no `await` |
| data#19 | `data.copy("")` needs `import data` |
| data#20 | outside the pair, freeze and unfreeze do nothing |

Confirmed by the author in atmos-lang (reported by `atmos`): the
results of `to.string` are constants; `&[a ++ b]` is an error.

## 7. What is left

- atmos-threads, on `threads` after its rebase on main: `move` (keyword,
  lists, results, the mark on the way in), `&x` of a frozen value, the
  lock (the mark at the allocation inside it, `move` at its borders),
  `await unshare`, the end of `*t` and `*e`; then its tests.
- One walk for "exclusive tree" shared by `data.freeze`, `share` and
  `move` in, with what is accepted inside as a parameter (today
  `exclusive_chk` on main, `share_chk` on `threads`).
- A frozen closure that a thread still runs after the block of its
  captures ended (as a dead frozen table: its contents go with its last
  reference).
- A part of a frozen value whose root is gone stays frozen until a new
  freeze takes it in (accepted).
- Not reviewed by this session on `data-main`: the text of the manual,
  `etc/mig-strmut.py`, the tests one by one.

# Appendix: the code before the decisions

The picture written on 2026-12-14, from the code of `threads` at
034dafd, before any decision: `&(e)` froze in place, `*"..."` and the
signs `*t` / `*e` existed, and there was one frozen state. Status
words: EXISTS, OTHER (another spelling), PROPOSED. Kept as the record
of where the discussion started; the sections above replace it.

## A.0. The picture in one table

| # | Pair | Status | Syntax needed? | Exclusive tree? | **Only threads?** |
|---|---|---|---|---|---|
| 1 | `pin` / `unpin` | EXISTS / EXISTS | yes / yes (a place) | no / root only | **no** |
| 2 | freeze / unfreeze | OTHER `&(e)` / PROPOSED | no / see #7 | yes / yes | **no** / **yes, in practice** |
| 3 | `&[...]` / `*"..."`, and the check `&e` | EXISTS | yes (literals) / no (check) | no | **no** |
| 4 | `share` / `unshare` | EXISTS / EXISTS | yes today (a place) | yes / by invariant | **yes** |
| 5 | `lock`: enter / leave | EXISTS | yes (a body) | no (copies) | **yes** |
| 6 | copy (no pair) | EXISTS `data.copy`; OTHER `*e` at the borders | no | no | **no** (`*e`: yes) |
| 7 | move: in / out | OTHER (inside `unpin`, `share`, `unshare`, result `*e`); move in: PROPOSED | only where a place is emptied | yes | inside the program: **no** (it is `unpin`); across a border: **yes** |
| 8 | lend / take back (`&x` in a list) | EXISTS (lend, frozen only) | a sign in the list | no | **yes** |
| 9 | `set :out` (no pair) | EXISTS | yes | no | **no** |

## A.1. The concepts

**Value, place, owner.** A *place* is what holds a value: a variable, a
field of a table, the `pub` of a task, a temporary of an expression. An
*owner* is who reclaims a dynamic value: a block (the value is *pinned*),
nobody yet (*unpinned*: its counts reclaim it), the program (a literal),
a thread, a shared box. A name (`val`, `var`, a parameter) is a place
that does not own.

**In place.** Freeze, unfreeze, move, share and unshare change the state
or the owner of the value itself: no new object, the same identity.
Copy makes new objects and changes nothing of the original.

**Exclusive tree (point 4).** An operation in place is only safe if
nothing outside still reaches a mutable part of the value. Otherwise the
alias outside would see the change behind its back: write into a frozen
value, or reach the value of a thread or of a box with no lock. The
condition:

- the root has exactly one reference, the one of its place;
- each mutable object inside has exactly one reference, the one from
  its holder inside the tree;
- so the value is a tree (no sharing inside, no cycle), and no name,
  field, closure or slice outside points into it;
- a frozen or static value inside may be referenced from anywhere: it is
  not written, so sharing it is harmless (whether the operation accepts
  it is another matter: `share` refuses it).

Example: `val in = [2] ; val t = [1, in]`: `t` is not exclusive (`in`
reaches a part); `&(t)` gives `invalid freeze : shared table`.

A count of one proves exclusivity because every reference is counted.
The exception: a thread does not count a value of the program (it never
writes a foreign header); the program holds that reference for it until
the thread is freed.

**What each walk of the runtime really checks today:**

| Walk | Where | Root | Inside | Accepts inside | Refuses |
|---|---|---|---|---|---|
| `freeze_chk` | tab.c, `&(e)` | `rc == 1` | every mutable table `rc == 1`, deep; a mutable string `rc == 1` | static, frozen string/table/function | shared table/bytes, open function, native, task, slice; depth > max |
| `share_chk` | thread.c, `share e` | `rc == 1`, not pinned, not of a box | every table and string `rc == 1`, not pinned, deep | static; a frozen string as a KEY only | any frozen value (the copy is explicit), function, native, slice, task |
| the adoption of a result `*e` | thread.c, `res_deep` then `adopt` | made by the thread (its mark) | NO count is checked: every object is the thread's by its mark, or frozen | sharing and aliases INSIDE the value (a graph, not a tree: `*[a, a]` arrives with `r@0 == r@1`) | an open function, a native, a slice, a box; a mutable value of the program |
| `unpin_chk` | task.c, `unpin x` | `rc == 1` | nothing: `unpin_rec` unpins each part that has one reference, and leaves the others pinned | everything | a task, a pool; a field of a frozen table |
| `unshare` | thread.c | the handle `rc == 1` (through `unpin_chk`), no thread holds the box | nothing: the box is exclusive by invariant (stores are checked at `a_chk_tab`, the ways out of a lock are gated) | | |

So three different answers to one question: a full walk of counts
(freeze, share); no counts, by construction (a thread result, a box);
root only, with the rest handled lazily (unpin: the part with another
reference stays pinned, and the value then fails to leave its block
with `invalid escape`).

## A.2. The pairs

### A.2.1 `pin` / `unpin` (EXISTS / EXISTS)

1. Pair: `pin x = e` (also a `pin` parameter, `pin var`, and a store
   into a pinned value, which pins by holder) / `unpin x`, `unpin t.k`.
2. Goal: lexical memory. `pin` gives the value to a block, which
   reclaims it at its end, cycles included, and confines it. `unpin`
   takes it back out: the only way a pinned value leaves its block with
   no copy.
3. Syntax: yes, both. `pin` declares; `unpin` acts on a place, which it
   leaves with nil (a function receives a value, not a place). Today the
   place is a `pin` variable or a field; a `val` or `var` is a compile
   error (`invalid unpin : expected pin variable`).
4. Exclusive tree: `pin` no (it checks the owner and the window of the
   value, not the counts). `unpin` the root only (table above).
5. Effect: `pin`: unpinned -> pinned in the block, deep. `unpin`: the
   place gets nil; the value is unpinned, with the parts that only it
   refers to; mutability and identity do not change.
6. Inside: `pinned` (0, 1 by a declaration, 2 by a holder), `depth`,
   `lin`; `a_pin`/`pin_deep`, `a_hold`; `a_unpin`, `a_unpin_var`,
   `unpin_rec`.
7. Example (runs today):
   ```
   val t = do {
       pin t1 = [1, [2]]
       unpin t1                ;; without it: invalid escape
   }
   pin u = [a=[1], b=[2]]
   val a = unpin u.a           ;; a == [1], u == [b=[2]]
   ```
8. **Not because of threads.** It is the memory model of the language;
   a thread has neither (`invalid pin : unexpected thread`).

Around this pair, with no keyword of their own: a store into a pinned
place moves an unpinned value in (`a_hold`: the inverse of
`unpin t.k`); an assignment over a `pin var` or a pinned field
*retires* the old value (`a_retire`: it lives until its last reference,
at the latest the end of the block).

### A.2.2 freeze / unfreeze (OTHER `&(e)` / PROPOSED)

1. Pair: freeze in place, today `&(e)` / unfreeze in place, which does
   not exist. Today the only way back to a mutable value is a copy
   (`data.copy(f)`, deep, mutable, literal strings included).
2. Goal: freeze makes a value that nothing may write, deep: it can be
   shared with no care (among tasks, modules, frozen functions, and
   threads with no copy and no lock). Unfreeze gives the writing back
   when the sharing is over.
3. Syntax: freeze acts on the value only (its place keeps it, now
   frozen): a function can do it. Unfreeze: see #7, it is not as free
   as freeze. Position 2 of the author takes the freeze out of `&`.
4. Exclusive tree: yes for both. Freeze: an alias would hold a
   "mutable" value that refuses writes. Unfreeze: an alias would hold a
   "frozen" value that changes; this is the dangerous direction (a
   thread reads it with no lock; a frozen function reaches it by a
   global name, which is not a counted reference of the function).
5. Effect: mutable -> frozen (or back), the same object, deep; the tag,
   the block and the pin stay.
6. Inside: the bit `frozen` of each table and string of the tree
   (`freeze_chk` then `freeze_set`). Unfreeze would clear the same bits
   after the same walk. It must refuse: a literal (`A_KONST`: one object
   per site, of the program); the tables of the libraries; a frozen
   function. A part of a frozen value: the probes suggest that the
   single count already refuses it (a part has the reference of its
   holder plus the one of whoever reads it: `&(g@0)` is refused today
   for that reason), so the mark proposed by `atmos-threads` may not be
   needed; to verify when implementing.
7. Example (the first three lines run today; the last is PROPOSED):
   ```
   var big = [1, 2, 3]
   val fz  = &(big)                        ;; in place: big == fz
   val sum = thread (&fz) { fz@0 + fz@1 }  ;; read with no copy
   ;; unfreeze: no spelling yet; today only data.copy(fz)
   ```
8. Freeze: **not because of threads** (it is on main: constants,
   frozen functions, `&import`). Unfreeze: **yes, in practice**: its
   mechanism needs no thread, but its one strong use is the idea of the
   author, lend a big value to a thread for reading and take it back;
   with no thread it only undoes a freeze, which is rare.

### A.2.3 The constructors `&[...]` / `*"..."`, and the check `&e` (EXISTS)

1. Pair: the default of each literal is reversed by a sign: a table
   constructor is mutable, `&[...]` is frozen; a string literal is
   frozen, `*"..."` is mutable. The check `&e` has no pair (nothing
   needs "checked mutable").
2. Goal: values that are born in the state wanted, with no operation
   and no check of counts. `&e` documents and verifies, where a frozen
   value is required (a global that a frozen function reads).
3. Syntax: yes for the literals (the compiler builds `&[...]` once per
   site and accepts only literals inside). The check could be a
   function, but the compiler reads `&` on a global declaration to know
   that a frozen function may reach it: syntax, or a function known to
   the compiler.
4. Exclusive tree: no. A new value has no alias; a check changes
   nothing.
5. Effect: `&[...]`: one frozen table of the program per site, with no
   block (`pin` only refers to it). `*"..."`: a new mutable string at
   each evaluation, unpinned. `&e`: the same value, or an error.
6. Inside: `a_freeze_new(t, lit)`, `pinned = A_KONST`; `a_frozen_chk`.
7. Example (runs today):
   ```
   val dirs = &[[0,1], [1,0]]      ;; frozen, one per site
   val s    = *"abc"               ;; mutable, new each time
   val c    = &dirs                ;; checked
   ```
8. **Not because of threads.** Open with them: `*` as a prefix at the
   start of a line (#4).

### A.2.4 `share` / `unshare` (EXISTS / EXISTS)

1. Pair: `share x` / `unshare s`.
2. Goal: one mutable value that the program and its threads change
   together, under a mutex. `share` moves a value into a new box;
   `unshare` moves it back out and closes the box.
3. Syntax today: yes, both empty a place. `share x`: a `var` is left
   with nil; a `pin` gives its value by `share unpin t`; `share [...]`
   takes a temporary. `unshare s`: `s` is a `pin`, left with nil, by
   the path of `unpin`. If the taking is always written `unpin`
   (`data.share(unpin t)`), `share` could be a function (#1).
4. Exclusive tree: `share` yes (`share_chk`), and stricter than freeze:
   no frozen value inside (a box holds nothing of outside). `unshare`:
   no walk of counts; the box is exclusive by invariant, the handle has
   one reference, and no thread holds it (it awaits them).
5. Effect: `share`: mutable, unpinned, of the program -> of the box;
   the result is the handle (a native). `unshare`: of the box ->
   mutable, unpinned, of the program; the handle is closed.
6. Inside: `clin = A_SHR_BOX | id`, `pinned = 2`, `depth = 0` on each
   object (`marks`); a mutex per box; `unshare` clears them and sets
   `closed`.
7. Example (runs today):
   ```
   var cnt = [n=0]
   pin s = share cnt               ;; cnt == nil
   thread (&s) { lock s () { set s.n = s.n + 1 } ; 1 }
   val v = unshare s               ;; v == [n=1], s == nil
   ```
8. **Only because of threads.** With one thread of control a mutable
   value needs no box.

### A.2.5 `lock`: what enters / what leaves (EXISTS)

1. Pair: the two borders of `lock s (list) { body }`: in, by the list
   and by `*e` in the body; out, by the value of the block.
2. Goal: reach the value of a box, under its mutex, with nothing of the
   box left outside and nothing of outside left in the box.
3. Syntax: yes: a body with its own scope (only `s` and the list, only
   frozen functions), checked by the compiler.
4. Exclusive tree: no: every crossing is static, frozen (in, read
   only) or a deep copy.
5. Effect, in: `k` static; `&cfg` frozen, read; `*item` a deep copy
   that becomes the box's; in the body `set s.x = *e` the same (also
   for a constructor: `*[1, 2]`). Out: a static value, or `*e`, a deep
   copy of the program; a `throw` or an `escape` carries only static
   values and strings not of the box. There is no move, in or out.
6. Inside: `copy_deep`, `marks`, `a_shr_chk` at every store into a
   table, `$lock_call`, `$lock_out`.
7. Example (runs today):
   ```
   val item = [5]
   lock s (*item) { set s.l@+ = item }     ;; a copy enters
   val c = lock s () { *s }                ;; a copy leaves
   lock s () { set s.l@+ = [1] }           ;; ERROR: enters only as a copy '*'
   ```
8. **Only because of threads.**

### A.2.6 copy (EXISTS as `data.copy`; OTHER as `*e` at the borders; no pair)

1. Pair: none. Its dual is the move: copy leaves two values, move
   leaves one.
2. Goal: a second value, independent of the first, mutable.
3. Syntax: no: it acts on a value and returns a value.
4. Exclusive tree: no: the original is not touched.
5. Effect: new objects, mutable, unpinned, of who copies; the tag is
   kept.
6. Inside, three different copies today:

   | Copy | Depth | Frozen inside | Sharing inside | Function inside | Cycle |
   |---|---|---|---|---|---|
   | `data.copy(v)` | deep | copied as mutable | lost (a tree: `[a, a]` gives two copies) | by reference | error |
   | `*t` in the list of a thread (`copy_flat`) | one level | by reference | | frozen: by reference | a mutable table inside is an error |
   | `*e` of a lock, in and out (`copy_deep`) | deep | copied as mutable | lost | error | depth limit |

   Also shallow, with no name: `[] ++ t`, `*"" ++ s`.
7. Example (runs today):
   ```
   import data
   val f = :T &[1, "s", [2]]
   val c = data.copy(f)            ;; :T [1, "s", [2]], all mutable
   ```
8. **Not because of threads** (`data.copy` is on main). The sign `*e`
   for a copy exists only at the borders of threads and locks.

### A.2.7 move: in / out (OTHER; the move into a thread is PROPOSED)

1. Pair: move in / move out, per border:

   | Border | In | Out |
   |---|---|---|
   | a block | a store into a pinned place; `pin x = e` | `unpin x` |
   | a box | `share x` | `unshare s` |
   | a thread | none (only the copy `*t`) | the result `*e` |
   | a lock | none (only a copy) | none (only a copy) |

2. Goal: a big mutable value changes owner with no copy.
3. Syntax: a move empties the place it leaves, so its source needs
   syntax (today: `unpin x`, `share x`, `unshare s`); the result of a
   thread needs none in principle (the thread ends, nothing is left to
   empty), today it is the sign `*e`.
4. Exclusive tree: yes in general. The result of a thread gets it for
   free (everything the thread made is its own, and it ends).
5. Effect: the owner changes; mutability and identity stay; the place
   left is nil.
6. Inside: a block: `pinned`/`depth`. A box: the mark in `clin`. A
   thread: `clin = A_THR_MARK` on what it makes; `adopt` clears it and
   adds the references to values of the program that the thread did
   not count.
7. Example (runs today; the move in is missing):
   ```
   val t = [1, *"a"]
   val r = thread (*t) {           ;; a COPY of t enters
       *[t, [1, 2, 3]]             ;; the result MOVES to the program
   }
   ```
8. Inside one program, **not because of threads**: it is `unpin`, and
   it is enough (inside one owner an alias of a mutable value is fine).
   Between owners (program, thread, box), **only because of threads**.

### A.2.8 lend / take back: `&x` in a list (EXISTS for frozen values)

1. Pair: the entry of `&x` in the list of a thread or of a lock / the
   end of the thread or of the lock, when the reference is released.
   For a box (`&s` to a thread): hold / release, and `unshare` awaits
   the release.
2. Goal: the other side reads the same value, with no copy, for a
   bounded time.
3. Syntax: a sign in the list; the compiler requires it (a bare name is
   static only), so the sharing shows in the text.
4. Exclusive tree: no: the value is already frozen.
5. Effect: none on the value. The idea of the author for the move
   (position 3) is this pair extended to a mutable value: freeze at the
   entry, unfreeze at the exit. The thread reads and cannot write in
   place; the exit needs the unfreeze of 2.2, with its conditions.
6. Inside: the program keeps a reference for the thread until it is
   freed; `holds` of a box.
7. Example: the one of 2.2.
8. **Only because of threads.**

### A.2.9 `set :out`, and the transitions with no keyword

`set :out p = t` (EXISTS, no pair, **not threads**): a place of an
outer block refers to a task or a pool of an inner one, with no
ownership; the place is never reset, and sees a dead value after the
block. Only tasks and pools (`invalid set :out : expected task or
pool : got table`).

Transitions that no operation of the program names:

| Transition | When | Effect |
|---|---|---|
| dead | the block of a pinned value ends | a mutable value is emptied, type `dead.<kind>`, uses are errors; a frozen one keeps its contents until its last reference |
| retire | a pinned place is overwritten | the old value waits for its last reference, at the latest the end of the block |
| drop | the last reference of an unpinned value goes | reclaimed at once |
| emit | `emit e` | the value is shared by the tasks that receive it, by counts |
| end of a thread | | what it made and did not return is freed; what it held of the program is released |
| end of a box | its handle goes with no `unshare` | its tables are emptied (a cycle), its value freed |

A tag (`:T [...]`, `tag(v, :T)`) is not ownership nor mutability; it is
kept by freeze, copy and move, and a frozen table gets it only in its
constructor.

## A.3. Syntax or function: the criterion

An operation needs syntax when one of these holds:

- it empties or declares a **place** (`pin`, `unpin`, and today `share`,
  `unshare`): a function receives a value;
- the **compiler** must see it (the literals; `&` on a global for the
  frozen functions; the signs of a list);
- it has a **body** with rules of scope (`thread`, `lock`).

By this criterion: copy and freeze are functions; share, unshare, move
and unfreeze take their value from a place, so either each is syntax,
or one syntactic taker (`unpin`, extended to `var`) feeds functions:
`data.share(unpin t)`, `data.unfreeze(unpin f)`. This was data#1: the
author chose a keyword for each.

## A.4. The properties of a value (point 9)

A value has, in the end, six independent properties:

| Property | Values | Stored in |
|---|---|---|
| Kind | static (nil, boolean, number, tag) / dynamic (string, table, function, native, slice, task, pool) | the type |
| Mutability | mutable / frozen (deep); for a function: open / frozen | `frozen` of tables and strings; `closed` of functions |
| Owner | the program (a literal, a library) / nobody yet (unpinned) / a block (pinned) / a thread / a box | `pinned` (0, 1, 2, `A_KONST`), `depth`; `clin` (`A_THR_MARK`, `A_SHR_BOX \| id`) |
| Life | live / retired / dead | `pinned == A_FIN`, the list of retired values |
| Aliasing | one reference / several; exclusive tree or not | `rc` (tested, not a state) |
| Tag | none / a tag | `tag` |

Static values have none of the others. The combinations that exist for
data (strings and tables):

| | Unpinned | Pinned (block) | Program (literal) | Thread | Box |
|---|---|---|---|---|---|
| Mutable | `[1]`, `*"a"` | `pin t = [1]` | none | made in a thread | after `share` |
| Frozen | `&([x])` | `pin k = &([x])` | `&[1]`, `"a"` | `&(t)` in a thread | none (refused) |

The transitions:

```
                       &(e)  [tree]
   MUTABLE  ---------------------------------->  FROZEN
      ^      <----------------------------------    |
      |        unfreeze [tree]  (PROPOSED)          |  data.copy, *e
      +---------------------------------------------+  (a new value)

                 pin, store in a pinned place
   UNPINNED ---------------------------------->  PINNED (block)
      ^  ^   <----------------------------------    |
      |  |      unpin [root]                        | end of the block
      |  |                                          v
      |  |                                        DEAD
      |  |   share [tree]
      |  +----------------------------------->   BOX   (lock: copies in/out)
      |      <-----------------------------------
      |         unshare [by invariant]
      |
      |      result *e [by construction]
      +--------------------------------------   THREAD
             ------------------------------->
               move in (PROPOSED) ; today only a copy *t
```

| Operation | From | To | Requires | Leaves behind |
|---|---|---|---|---|
| `pin x = e` | unpinned | pinned | no owner yet; inside its window | |
| `unpin x` | pinned | unpinned | the root with one reference; data | nil |
| `&(e)` | mutable | frozen | exclusive tree; no open function, native, slice | the same place, frozen |
| unfreeze (PROPOSED) | frozen | mutable | exclusive tree; not a literal, not a library | #7 |
| `&[...]` | (new) | frozen, of the program | literals only | |
| `*"..."` | (new) | mutable, unpinned | | |
| `&e` | static or frozen | the same | | |
| `data.copy(v)` | any data | (new) mutable, unpinned | no cycle | the original |
| `share x` | mutable, unpinned, of the program | of a new box | exclusive tree; no frozen value inside; not in a thread | nil |
| `unshare s` | of the box | mutable, unpinned, of the program | no thread holds the box; one reference to the handle | nil, a closed box |
| `lock`, `*x` in | any data | a deep copy, of the box | tables and strings only | the original |
| `lock`, `*e` out | of the box | a deep copy, of the program | tables and strings only | the original |
| thread, `*t` in | data of the program | a flat copy, of the thread | no mutable table inside | the original |
| thread, `&k` in | frozen | the same, read | | |
| thread, result `*e` | of the thread | of the program, unpinned | no open function, native, slice inside | the thread ends |
| thread, result `&e` | frozen | the same (adopted, if the thread made it) | | |
| end of a block | pinned | dead | | references outside see `dead.<kind>` |
