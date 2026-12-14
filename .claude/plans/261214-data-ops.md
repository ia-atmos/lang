# The operations on data: pairs, effects, properties (2026-12-14)

Session `atmos-data`, branch `data` (from `threads` at 034dafd). Asked by
the author: all the operations that change what a value is or who owns
it, looked at together, as pairs, before anything else is implemented.
Nothing here is decided: section 5 lists the open questions.

Each pair answers the points of the author:
(1) the pair, (2) the goal, (3) syntax or function, (4) exclusive tree,
(5) the effect, (6) what it touches inside, (7) a minimal example,
(8) **only because of threads?**. Section 4 is point 9, the properties.

Status of each operation:

- **EXISTS**: in the code of this branch, under this spelling.
- **OTHER**: exists, under another spelling or only inside another
  operation.
- **PROPOSED**: not in the code.

Every "today" below was read in the code and run on this branch (the
programs are small; the outputs quoted are the real ones). Threads need
`[ atm=[thread=true] ]` in the `.cfg`.

## 0. The picture in one table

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

## 1. The concepts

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

## 2. The pairs

### 2.1 `pin` / `unpin` (EXISTS / EXISTS)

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

### 2.2 freeze / unfreeze (OTHER `&(e)` / PROPOSED)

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

### 2.3 The constructors `&[...]` / `*"..."`, and the check `&e` (EXISTS)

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

### 2.4 `share` / `unshare` (EXISTS / EXISTS)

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

### 2.5 `lock`: what enters / what leaves (EXISTS)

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

### 2.6 copy (EXISTS as `data.copy`; OTHER as `*e` at the borders; no pair)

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

### 2.7 move: in / out (OTHER; the move into a thread is PROPOSED)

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

### 2.8 lend / take back: `&x` in a list (EXISTS for frozen values)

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

### 2.9 `set :out`, and the transitions with no keyword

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

## 3. Syntax or function: the criterion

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

## 4. The properties of a value (point 9)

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

## 5. Open questions (to the author, one at a time)

Numbered `data#N`; decided ones are marked. `data#1` to `data#6` are the ones
carried from the discussion on `threads`; `data#7` on came from writing
this page.

- **data#1** DECIDED (the author, 2026-12-14, "2"): a keyword per
  operation, as `share x` today. Not chosen: one syntactic taker
  (`unpin`, extended to `var`) feeding functions of `data`.
- **data#2** DECIDED (the author, 2026-12-14, "1"): the keyword
  `move x`, in the list of a thread and on its last expression.
- **data#3** DECIDED (the author, 2026-12-14, "1"): what is made
  inside a lock belongs to the shared value; the borders of a lock use
  `move` (in the list; `move e` on the last expression).
- **data#4** DECIDED (the author, 2026-12-14): the sign `*` goes
  completely, the constructor `*"..."` included (a mutable string is
  `data.copy("abc")`); `*` is only the product.
- **data#5** DECIDED (the author, 2026-12-14, "1"): the copy is only
  the function `data.copy(v)`, no keyword. The sign `*` is to be
  discussed again (with data#4).
- **data#6** DECIDED (the author, 2026-12-14, "2"): the new keyword is
  `move`, with no measure of the ports.
- **data#7** DECIDED (the author, 2026-12-14): two states, constant
  and frozen. A constant (a literal, or a value declared with `&`) is
  never unfrozen, and is what a frozen function reads by name; a frozen
  value (by `freeze x`) is unfrozen in place, in any place. So the
  property "Mutability" of section 4 has three values: mutable, frozen,
  constant, with one more bit in the object. Sections 2.2, 2.3 and 4
  describe the code of today, with one frozen state.
- **data#8** DECIDED (the author, 2026-12-14, "1"): `data.copy` as
  today: everything copied, deep, all mutable; a tree; a cycle is an
  error. It is the only copy.
- **data#9** DECIDED (the author, 2026-12-14, "1"): both: the move
  into a thread (it owns and writes; back by the result), and the lend
  as freeze, `&x`, unfreeze (read only), with no mechanism of its own.

- **data#10** DECIDED (the author, 2026-12-14): a closure whose
  captures are all `val`s with a known frozen value is a frozen
  function; a global read by name and a captured local follow one rule
  (it changes atmos-const#8a and atmos-threads#4c.1). Found on the way:
  a capture refers to the box of the variable, not to its value, so it
  does not show in the count of the value; with frozen closures, any
  `val` may have a reader that the count does not see (data#7).

- **data#11** DECIDED (the author, 2026-12-14, "1"): no value of run
  time becomes a constant; a constant is only what the compiler sees.
  `&(e)` goes, `&e` checks a constant, and the literal `&[...]` accepts
  names of global constants.
- **data#12** DECIDED (the author, 2026-12-14, "1"): `&x` in the list
  of a thread or of a lock accepts a constant or a frozen value.
- **data#13** DECIDED (the author, 2026-12-14): `freeze` and
  `unfreeze` stay, with the note that they exist for one case only:
  data built at run time (a map for A*) that several threads read at
  the same time with no copy, and that the program writes again
  afterwards. Considered and not done: to remove the freeze of values
  of run time completely.

- **data#14** DECIDED (the author, 2026-12-14, "2"): a copy enters a
  thread by a declaration before (`val c = data.copy(t)`, then
  `thread (move c) {...}`); the list holds only names.

- **data#15** DECIDED (the author, 2026-12-14): the constructor
  `&[...]` accepts entries computed at run time, each checked to be
  static or a constant; the table is born a constant. It refines
  data#11: a constant is born, never made; a table filled by writes
  needs `freeze` and is not a constant.

- **data#16** DECIDED (the author, 2026-12-14, "1"): freeze and
  unfreeze are the functions `data.freeze(x)` and `data.unfreeze(x)`
  (it revises data#1 for these two); the only new keyword is `move`.

- **data#17** DECIDED (the author, 2026-12-14, "2"): `await unshare s`
  is required: the wait for the threads that hold the value is written.
- **data#18** DECIDED (the author, 2026-12-14, "1"): `thread () {...}`
  needs no `await`: a block that suspends is not written with `await`;
  an expression that suspends is.

Not a decision of the author, for the implementation: one walk in the
runtime for "exclusive tree" in place of `freeze_chk` and `share_chk`,
with the list of what is accepted inside as its parameter.

## 6. The design after the decisions (2026-12-14)

Sections 0 to 4 describe the code of today. This is what the decisions
data#1 to data#18 add up to. Nothing of it is implemented.

### Mutability: three states

| State | How it is born | Written again? | A frozen function reads it by name | In a list, `&x` |
|---|---|---|---|---|
| mutable | `[...]`, `data.copy(v)`, operations | (it is) | no | no |
| frozen | `data.freeze(x)`, in place, exclusive tree | yes: `data.unfreeze(x)`, in place, exclusive tree | no | yes |
| constant | `&[...]`, `"abc"`, the libraries, frozen functions | never | yes | yes |

- A constant is born, never made. `&[e1, e2]` evaluates its entries and
  checks that each is static or a constant: with literals only, one
  object per site; with computed entries, a new table at each
  evaluation. `&e` (with or without parentheses) only checks a constant.
  The freeze `&(e)` of today goes.
- `data.freeze` / `data.unfreeze` exist for one case: data built at run
  time that several threads read at the same time with no copy, and
  that is written again afterwards (a map for A*). During the lend the
  count protects: the program holds a reference for each thread.
- A frozen function: no native code, calls no open function, and every
  name that it reaches, a global read by name or a captured local, is a
  `val` declared with a known constant.

### The operations

| Operation | Form | Kind |
|---|---|---|
| lexical memory | `pin x = e` / `unpin x` | keywords (as today) |
| copy | `data.copy(v)`: deep, all mutable, a tree, a cycle is an error | function, the only copy |
| freeze / unfreeze | `data.freeze(x)` / `data.unfreeze(x)` | functions |
| move | `move x` | keyword, new |
| shared value | `share x` / `await unshare s` / `lock s (...) {...}` | keywords |
| thread | `thread (...) {...}`, no `await` | keyword |

The sign `*` goes completely: no `*"..."` (a mutable string is
`data.copy("abc")`), no copy by a sign; `*` is only the product, also at
the start of a line.

### The borders

| Border | In | Out |
|---|---|---|
| a thread | the list: `n` static; `&x` a constant or a frozen value; `move x` (exclusive tree, `x` left with nil). A copy: `val c = data.copy(t)` before, then `move c` | the last expression: static; `&e`; `move e` |
| a lock | the list, as a thread: `k`, `&cfg`, `move item`. What is made inside the lock is the shared value's (`set s.l@+ = [1, 2]`) | the last expression: static, or `move e` (`move s.best` empties the field; `move data.copy(s.best)` gives a copy) |
| a shared value | `share x` | `await unshare s` |
| a block | `pin`, a store into a pinned place | `unpin x` |

```
var map = load()
data.freeze(map)
par {
    val a = thread (&map) { astar(map, 1) }
} with {
    val b = thread (&map) { astar(map, 2) }
}
data.unfreeze(map)
set map@0 = 1
```

### What it changes in existing code

| Change | In this repository | In the 16 ports (atmos-lang) |
|---|---|---|
| `&(e)` goes | 13 test files, the manual | 3 sites (sdl-pingus 1, sdl-snkrx 2) |
| `*"..."` goes | 20 test files (30 uses), 12 in the manual | 16 sites in 9 files, 15 of them `*""` |
| `*` at the start of a line is the product again | | env-pico `exs/storm/physics.atm:81` compiles again |
| `move` is a keyword | 3 test files use the word | not measured (the author: no measure) |
| `*t`, `*e` at the borders go; `await unshare` | the tests `thread-*` | none (threads are not on main) |

Other sessions: atmos-const (#8a, #10, #20a: the frozen function, `&e`,
the freeze in place), atmos-strings (the mutable literal),
atmos-threads (#4c.1, the lists, the lock, the results).

### Notes for the implementation (not decisions)

- One walk for "exclusive tree" (`data.freeze`, `data.unfreeze`,
  `share`, `move` in), with what is accepted inside as a parameter.
- A function (`data.freeze`) must discount the reference of its own
  call; `&(g@0)` fails today for a similar reason.
- An object made inside a lock gets the mark of the shared value at its
  allocation.
- A frozen closure that a thread still runs after the block of its
  captures ended.
- `data.copy("")` needs `import data` (data#19, decided by the author:
  no exception): 18 of the 20 test files and 6 of the 9 files of the
  ports that use `*"..."` do not import it, and add the import when
  they migrate.
