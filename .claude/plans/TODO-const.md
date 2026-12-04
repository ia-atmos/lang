# TODO of the session `atmos-const` (was `atmos-table`)

Constants (first, constant tables, which do not exist today). Opened 2026-12-02 by
`atmos-threads` on the author's request. Material: `261202-table.md`
(branch `threads`). Prototype: branch `const` (was `table`), cut from main d4bbb91.

## Index of items

| Item | Title | State |
|---|---|---|
| `#1` | Syntax of a constant constructor | decided 2026-12-02: `#1a`, `&[...]` |
| `#2` | Deep or shallow (was `atmos-threads#4f`, moved 2026-12-02) | decided 2026-12-02: `#2a`, deep |
| `#3` | Library tables built constant (was `atmos-threads#4e`, moved 2026-12-02) | decided 2026-12-02: `#3a`, the 8 tables constant, `_G` mutable |
| `#4` | Value of an imported module constant or not (with `atmos-import`) | decided 2026-12-02: `#4a`, the module decides (`&[...]` or `[...]`) |
| `#5` | A constant table has no block, counted as a string | decided 2026-12-02: `#5a`, no block |
| `#6` | A literal constant table built once | decided 2026-12-02: `#6a`, once per site |
| `#7` | Equality and interning of constant tables | decided 2026-12-02: `#7a`, identity |
| `#9` | A `[...]` written inside `&[...]` is constant too | decided 2026-12-02: `#9a`, yes |
| `#10` | `&e` before any expression, checked | decided 2026-12-02: `#10a` |
| `#11` | A sign (`&`) or a keyword (`const`) | decided 2026-12-03 in atmos (atmos#75 "4"): `#11b`, `&`; copy stays `*` (threads#4h) |
| `#12` | Rename the session to `atmos-const` | done 2026-12-02 (the author: "renomeie a sessao"); branch `const`, file `TODO-const.md` |
| `#13` | `tag(k, :T)` on a constant (#180) | decided 2026-12-03: `#13a`, error; the tag only at construction |
| `#14` | Line between a static constant and a frozen value | answered 2026-12-04 with neither option: static = immediates and tags only; all else dynamic and follows the pin, strings and `&[...]` included (see below) |
| `#18` | #6a under the new split: a literal `&[...]` follows the pin | decided 2026-12-04: `#18a`; replaced the same day by #20 (per site) and #21 (3.3) |
| `#19` | `==` of `"..."` and `&[...]` | the author 2026-12-04: identity only ("apenas se for o mesmo objeto mesmo"); for strings, atmos-strings#12b stands: `==` with a string operand is an error, identity by `raw.equal`, content by `??` |
| `#20` | Literals `"..."` and `&[...]` one object per site | the author 2026-12-04: "parece a melhor solucao por local" (revisits #18a; with atmos-strings and atmos-pin) |
| `#21` | The pin of a literal frozen per site (`&[...]`, `"..."`) | decided 2026-12-04: 3.3, a pin only refers to it; the literal belongs to the program, as a tag (replaces #18a) |
| `#15` | `&t` of a pinned tree: keeps the pin, or an error | decided 2026-12-04: `#15a`, freezes in place and keeps the pin (writes error, escape error, finalized with its block) |
| `#16` | A pinned frozen value passed into a thread | the author 2026-12-04 leans `#16b` (the thread holds the block of the value), "não faz diferença agora": deferred to atmos-threads (threads on hold); does not block step 3 |
| `#17` | Vocabulary: "constante" vs "congelado" (atmos#81) | decided 2026-12-04: `#17a`, "congelado/frozen" for all `&` makes (tables, strings, functions; "fechada" becomes "frozen function"); section "Frozen Values"; errors `invalid set : frozen table`, `invalid freeze : ...` |
| `#8` | One meaning for `&`: refuse open functions in `&[...]` | decided 2026-12-02: `#8a`, refuse; no "closed" bit |

## What exists (main d4bbb91)

- Every table is mutable. `val` forbids rebinding the name, not
  writing the contents (manual, "Local Variables").
- The author (2026-12-02): constancy belongs in the constructor, not in
  the declaration, "pq val significa outra coisa parecida".
- Measured by `atmos-lang` (see the material): a `konst` byte in the
  padding of `ATab`, writes enter at `a_setindex`/`a_setindex_x`, plus
  `lvector.c` and `a_tag`; cost +0.6% to +3.5% on write loops, near
  zero if folded with "finalized" into one "no write" byte.

## #1: syntax

Free prefixes: unary `&` (only binary today), a new keyword. Taken:
`#` (length: `#[1,2]` is valid), `!` (not), `-`, `~`.

| Option | Example | With a tag |
|---|---|---|
| a. `&[...]` | `val k = &[1, 2, 3]` | `:Pos &[x=1]` |
| b. keyword `const [...]` | `val k = const [1, 2, 3]` | `const :Pos [x=1]` |
| c. function `freeze(t)` | `val k = freeze([1, 2, 3])` | `freeze(:Pos [x=1])` |

Recommended: a. Short, constructor-level as the author wants, and the
same sign as `&` of threads (passed by reference, so immutable). c
freezes an existing table, which is not a constructor and makes deep
checks run on tables that already have names.

## Moved from atmos-threads (2026-12-02)

The author: "#4e e f movem pra lá?". `#4e` became `#3`, `#4f` became
`#2`. What threads needs: a deep constant table passes by `&` as a
string does; if shallow is also chosen, tell `atmos-threads` which form
is the deep one.

## #2: deep or shallow

| Option | Meaning |
|---|---|
| a. deep | every entry (key and value) is nil, a boolean, a number, a tag, a string, a constant table, or a function with no captures; checked once at the end of the constructor, one type test per entry |
| b. shallow | only the entries of the table itself are fixed; an entry may be a mutable table |
| c. both | `&[...]` deep, another form shallow |

Recommended: a. Only a deep one passes by `&` into a thread, it is
acyclic (no cycle search), and it is the one that can be built once
for a literal. A shallow one protects little: `k.cfg.x = 1` still works.
Error, at the end of the constructor:
`invalid constant : mutable table at @2` (the key of the bad entry).

## #3: library tables

Found in main d4bbb91 (`std.c`, `lstring.c`, `lvector.c`, `los.c`,
`lio.c`): `math`, `string`, `vector`, `os`, `io`, `iter`, `atmos`, `X`
hold only C functions with no captures, plus two numbers in `math`
(`pi`, `huge`). All qualify as deep constants with no change of
contents. `_G` is the writable table of the program
(`set _G.debug = true` in the manual) and stays mutable.

| Option | Meaning |
|---|---|
| a. constant | the 8 tables above built constant; `_G` mutable |
| b. mutable | as today; `&math` is refused in a thread |

Recommended: a. Nothing in tests, ports or doc writes into them
(`atmos-lang`), and `&math` passes into a thread with no copy.
Error on a write: `set math.pi = 3` raises `invalid set : constant table`.

## Note from atmos-threads (2026-12-02): a "closed" bit

"A function with no captures" (#2a) may still read top-level globals,
which are C globals, not captures (`var n = 0`, `func f () { n }`).
`atmos-threads#4c.1` lets a function into a thread only if it reaches
`val` globals passable by `&`. So `&[f=f]` stays a valid constant
table, but must not pass into a thread. Plan: while the constructor
visits each entry, also record a "closed" bit (every function entry
closed in the `#4c.1` sense, a per-function flag of the compiler, and
every nested constant table closed). A thread checks it in O(1). No new
restriction on constant tables outside threads. For the implementation.

## #4: the value of a module

Manual, "Import": the value of a module is the value of the end of its
body, usually a table of exports (`[area=area]`); the example
`counter.atm` returns `cnt`, a table it keeps writing (`cnt.n`).
Top-level names of a module are C globals, so its functions have no
captures and `&[area=area]` is already a valid constant.

| Option | Meaning |
|---|---|
| a. as written | the module decides: ending with `&[area=area]` gives a constant; `[...]` stays mutable |
| b. forced | `import` makes the value constant; `counter.atm` breaks (`cnt` holds a counter that changes) |

Recommended: a. No new rule, `counter.atm` keeps working, and a module
that wants to be shared with threads writes `&[...]`. Optional later:
the manual shows the export table as `&[area=area]`.

## #5: no block

A string is a value type and belongs to no block (manual, "Types &
Values"). A deep constant table is acyclic (#2a) and its functions have
no captures, so counts alone reclaim it at the right point: it needs
neither a block nor a pin.

| Option | Meaning |
|---|---|
| a. no block | as a string: no escape check, may leave any block, may go anywhere; `pin k = &[...]` is allowed and means `val` |
| b. as any table | it belongs to a block, escapes are checked, a cycle cannot exist anyway |

Recommended: a. Removes the escape checks on every store of a constant,
lets a function return `&[...]` built inside it with no pin, and makes
the passage by `&` into a thread the same as a string's.
Open point for a: a function with no captures inside a constant also
leaves its block; it holds nothing of that block, so it is safe.

## Note from atmos-import (2026-12-02)

No conflict with #4a. The value of a module is a hidden top-level
`val $mod` (`atm_V_<mod>` in its C unit), read by every `import`; a
top-level `func` is a `val` (main 556a41c) with no captures, so
`&[area=area]` fits the rule of #2a with nothing on the import side.

## #6: a literal built once

A literal constant: `&[...]` whose keys and values are all known at
compile time (numbers, strings, tags, nil, booleans, nested literal
constants, top-level functions).

| Option | Meaning |
|---|---|
| a. once per site | built at the start of the program (or at its first evaluation), every evaluation returns the same table |
| b. at every evaluation | as a mutable table today |

Recommended: a. A `&[...]` in a loop or a function called per frame
costs nothing after the first time. With #5a the table lives until the
program ends, as a string literal. Observable only through identity:
two evaluations of the same site give tables that are `==` (see #7).

## #5b (2026-12-02)

The author doubted #5a ("Posso ter &[x] com x sendo local. Não poderia
escapar"). Answer: `&[x]` stores the value of `x`, and #2a refuses
every value tied to a block. The author: `#5b1`, "ok pq só guarda
constantes". #5a stands. One nuance told him: a function with no
captures may read a `var` global; globals outlive every block, so no
escape, and threads use the "closed" bit for it.

## #6a, how (told to the author)

Per site, a static C variable (`static AVal K_n`), nil at start. The
site tests it: nil, it builds the table, marks it constant, keeps one
count for the runtime; otherwise it returns it. Freed at the end of the
program. Lazy, so top-level functions in the literal are already
initialized. Per site only: no interning across sites (that is #7).

## #7: equality and interning

Today `==` on tables is identity; `X.eq` compares deeply.

| Option | `&[1] == &[1]` (two sites) | Cost |
|---|---|---|
| a. identity | `false`; same site `true` (#6a) | none |
| b. intern literals | `true` for two literals, but `&[x]` with `x=1` vs `&[1]` `false` | a table of literals per program, across modules |
| c. by contents, as a string | always `true` | `==` walks both; as a key, a hash of the contents |

Recommended: a. b makes `==` depend on how a table was built; c is
coherent with "as a string" but makes every key lookup with a
constant table walk it, and `X.eq` already gives deep equality.

## #8: one meaning for `&` (the author, 2026-12-02)

The author, after the "closed" bit was explained: "me parece que seria
melhor ter um comportamento único para & e recusar abertas, não?"

| Option | Meaning |
|---|---|
| a. refuse open | a function entry of `&[...]` must be closed (`atmos-threads#4c.1`); no bit; every constant passes into a thread |
| b. keep the bit | `&[f=f]` with `f` open is a constant, refused only by a thread |

Recommended: a. One rule: `&` means "can go anywhere", threads
included. The check stays one test per entry (the flag of the function
is computed by the compiler). What it refuses: a constant holding a
function that reads a `var` global, `_G`, or a mutable table global,
e.g. the export table of a module with state (`counter.atm`), which
then stays `[...]`. Error: `invalid constant : open function at @f`.
Depends on threads: a function with a native literal (`` `...` ``) is
opaque; whether it counts as closed is `atmos-threads#4c`'s rule.

## The "closed" flag (from atmos-threads, 2026-12-02)

Not on any branch; to be written on `table` and reused by threads. Rule
(`atmos-threads#4c.1`): a function is closed when it has no captures and
every global it names is a `val` whose value is passable by `&` (an
immediate, a string, a constant table, a closed function), recursively:
a fixpoint over the top-level functions. Open point for the compiler: a
`val` whose initializer is not visibly constant (`val m = import "x"`,
`val k = f()`) is unknown at compile time. A function with a native
literal: `atmos-threads#4g`, recommended there "not closed".

## #10: `&e` (the author, 2026-12-02)

The author, on `val k = f()` unknown to the compiler: "não seria o caso
de permitir & antes de qq expressão e isso ser verificado?"

| Option | Meaning |
|---|---|
| a. `&e`, checked | unary `&` on any expression: on a constructor it builds a constant (`&[...]`, #9a inside); on anything else it checks at run time that the value is passable (immediate, string, constant table, closed function) and raises `invalid constant : mutable table` otherwise. The compiler then knows `val k = &f()` is constant, for the closed flag |
| b. only `&[...]` | as decided in #1a; `val k = f()` makes a function that names `k` open |

Recommended: a. The check is O(1) (the constant bit of a table, the
closed flag of a function; no walk, constancy is already deep), it is
the same `&` as `thread (&x)` of threads, and it closes the gap of
`import` and calls (`val geo = &import "geo.atm"`). Parsing: unary `&`
joins `-`, `!`, `#`, `~` (`starts_expr` in `parser.c`), the same
line rules as unary `-`.

## #11: sign or keyword (the author, 2026-12-02)

The author: "Em dúvida se ficaremos com & e * ou se mudamos pra
keywords". `*` (copy into a thread) is of `atmos-threads`; here only
the sign of a constant.

| Option | Example |
|---|---|
| a. keyword `const` | `const [[0,1],[1,0]]`, `const import "geo.atm"`, `thread (const math)` |
| b. sign `&` | `&[[0,1],[1,0]]`, `&import "geo.atm"`, `thread (&math)` |

Recommended: a. With #10a it is an operator on any expression, not a
mark on brackets, and a word reads better there (`&import`, `&f()`).
In C, the language of the audience and the target, `&x` is the address
of a mutable place, the opposite of a constant (only Rust reads `&` as
shared and immutable). `&` and `*` are also binary operators, so a
unary use at the start of a line depends on the line rules. `const` is
free (no keyword, no name in tests or examples). Against: longer
inside an argument list of a thread.

## Native literals (atmos-threads#4g, 2026-12-02)

The author: "#4g aberta, não pode ser fechada certo?". A function with a
native literal in its body, or reaching one through the functions it
names, is open: it enters neither a constant nor a thread. If #11 makes
the constant a keyword, `atmos-threads#4h` asks whether the copy `*`
becomes one too (recommended there `copy`).

## From atmos-iter, via atmos (atmos#69, 2026-12-03)

Decided there: `#30a` one polymorphic `next(x, k)`, extensible at run
time (so `next` and `tostring` reach mutable dispatch: not closed in
the #8a sense); `#31d`/`#32a` a constant package `raw` with the native
form of each such built-in (`raw.next`, `raw.tostring`), which passes
by `&` into a thread. For this session: `raw` is built constant as the
tables of #3a. The C functions of the runtime count as closed (implied
by #3a); only a native literal of a program is open (atmos-threads#4g).

## Plan of the author for new features (atmos#71/#73, 2026-12-03)

Map: `261203-features.md` on main. Integration branch `lang-next`;
this session is step 5, after oo-open, next, atmos-iter and atmos-libs.
Do not implement yet. Points raised to `atmos`:
- Blocking: #11 only.
- #3a names `atmos` and `X`, which atmos-envs and atmos-libs #2d
  remove. The rule stands as "every library table or module of the
  runtime (with `raw`, `to`), not `_G`"; the list follows libs.
- #180: `tag(k, :T)` on a constant changes it; proposed an error, the
  tag given only at construction (`:Pos &[...]`). Item #13.
- `next` open (atmos-iter #30a): if `loop ... in` calls the global
  `next`, every function with such a loop is open and cannot enter a
  constant (#8a). To check with atmos-iter and atmos-threads.
- Mutable strings (atmos-strings #2b, on hold) would take strings out
  of the entries of a constant, or need them frozen.

## Loops in closed code (the author, via atmos, 2026-12-03)

"Claro que dentro de threads pode ser percorrido diferente, basta
documentar" (`261203-features.md` §7, main 2fb0d67). A `loop ... in`
inside a thread walks with `raw.next`, so an implicit loop does not
make a function open for #8a; only an explicit call of `next` or `to.*`
does. The manual must say that in a thread and in a constant a loop
walks natively, ignoring a `next` clause.

## #11b and the line rule (2026-12-03)

The author chose `&` (rejected: `const`, `$`, `freeze(...)`, `frozen`,
`[| |]`), concerned with `f()` on one line and `&[...]` on the next
read as `f() & [...]`. He asked that a leading `&` be unary "as `-`
is", with a test and a line in the manual.
Found on main (d4bbb91 build): `-` is NOT handled that way today.
`val x = 10` newline `-1` gives `x == 9`; `val y = 6` newline `& 3`
gives `y == 2` (`check_level` in `parser.c` does not look at lines).
No `.atm` in tst/exs starts a line with a binary `&`. Plan: a `&` that
starts a line is unary (binary `&` stays on the line of its left
operand), with a test and the manual; `-` is left as it is (not ours).

## #13: tag on a constant

| Option | Meaning |
|---|---|
| a. error | `tag(k, :T)` on a constant raises `invalid tag : constant table`; the tag goes at construction, `:Pos &[x=1]` |
| b. allowed | the tag is in the header, not an entry, so it may change |

Recommended: a. A constant is shared (threads, literals built once,
#6a): changing its tag changes it for everyone, and a thread may read
it at the same time.

## Implementation (step 5 of atmos#73, 2026-12-04)

Branch `const` rebased on lang-next bcc5b24. What is where:
- Runtime: `A_KONST` (8) in `AObj.pinned` (5 and 7 are transient states
  of an adoption), depth 0: no block (#5a), and a write tests
  `pinned < A_FIN` once for "finalized or constant". `a_konst` seals at
  the end of the constructor (deep check, functions owned by the
  runtime so no `pin` finalizes them later), `a_konst_chk` for `&e`,
  `a_konst_lib` for the libraries. Guards: `a_setindex_x`, `a_out_tab`,
  `a_tag`, `a_settag` (`tag(k,:T)`), `vector.*`. `a_pin`/`a_pin_set` of a
  constant only refer to it. `AFunc.closed` in the padding before
  `caps`. Library functions (`field`), `print`, `type`, `tag`,
  `assert` are closed; `next`, `into.*` (open, ncap 2) are not.
- Libraries constant: math, string, vector, os, io, iter, raw (and
  raw.into), into, is, data. Not `_G`, not `atmos` (to go with envs).
- A write of the same function a key holds is accepted: `var func
  into.string (v :Vec)` compiles to `set into.string = $open(...)`,
  which gives back the same open function.
- Compiler: unary `&` (parser `UNOS`, `starts_expr`); a `&` that starts
  a line is never binary (`check_level`); `&[...]`, `&:X [...]`,
  `:X &[...]` mark the table and its directly written constructors
  (#9a); other `&e` is `E_UNO` with `a_konst_chk`. Closed functions:
  resolver records global names per function (`grefs`) and native
  literals (`nat`), then a greatest fixpoint (`closed_all`); a global
  is a constant if builtin (not next, into, _G, atmos, clause helpers),
  or a `val`/`pin` (not `var`, not redefined) whose definition is a
  literal, a constant constructor, `&e`, or a closed function.
- #6a: a constant of literals only is cached in a `static AVal` per
  site. Loops: `atm_next_clause` returns nil for a constant.
- Tests: cases konst-01..07, ast konst-1. Manual: "Constant Tables",
  operators, operations, precedence, memory management.

## Pending: rename of atmos#79 (2026-12-04)

`data` -> `xval`, `into` -> `xto` (`raw.into` -> `raw.xto`), `is` ->
`xis`, done by atmos-libs on lang-next, merged before `const`. When it
lands: merge lang-next into `const`; rename in `std.c` (list of
`a_konst_lib`, `raw.into` key), `resolver.c` (`builtin_konst`: `into`
-> `xto`), the manual section and the tests konst-03.
Done 2026-12-04: lang-next d77b489 merged into `const`; names switched
(std.c `a_konst_lib` list and `raw.xto`, resolver `builtin_konst`,
manual, konst-03).

## Merged (2026-12-04)

`const` 100f16b merged into lang-next as 53e1986 by atmos-lang (ASAN
green, test-cfgs 48). callgrind vs lang-next d77b489: call +0.28%, prt
+0.05%, lpt +0.01%, str/lnx 0; a write bench (field and index writes,
300k steps) 0.00%. Port scan: no file changes state.

## Constant against frozen (from atmos-strings #22, via atmos, 2026-12-04)

The author (atmos-strings, 2026-12-04): "essa é a confusao sobre
constante vs congelado. um valor congelado continua sendo dinamico e
portanto deve seguir as regras do pin ... 2. entendo que tags devem ser
imunes ao pin 3. mas strings e &[...] nao deveriam ser". Also decided
there: atmos-strings#18b (`&e` freezes a string in place when it is the
only reference, else an error) and #20a (the same for a table that is a
tree held by one reference).

What changes in `const` as merged (lang-next 53e1986):
- #5a narrows: only a static constant has no block (a tag, a literal
  string, a constructor of literals only, the library tables); it is the
  one object of its site (#6a) and a pin must not finalize it. A frozen
  value (`&[f()]`, `&(a ++ b)`, `&t`) is born unpinned, with the floor
  of its entries, and follows the pin as a table: `pin k = &[f()]` is
  finalized with its block, `set G.k = k` is an escape.
- The flag moves out of `AObj.pinned` for frozen values: a pinned
  frozen table has `pinned` 1 or 2. A byte `konst` in the padding of
  ATab (offset 60; ATab stays 80 bytes) marks "no write"; static ones
  keep A_KONST (depth 0). The write fast path tests two things again.
- The compiler already separates both (`konst_lit`); `a_konst` would
  seal a frozen table without moving it to depth 0, and owning its
  functions only if it is static.
- `&t` (#20a) freezes in place: a tree held once, every entry freezable.
- Threads: a pinned frozen value passed by `&` could be finalized by its
  block while the thread reads it (atmos-threads).
- Vocabulary (atmos#81): "constante" static, "congelado" frozen.

Questions sent to `atmos` (#14 to #17), one at a time.

## #14, the author's answer (2026-12-04)

"* estático: somente valores não dinâmicos (nil,true,number,etc). a
única exceção são as tags (lang-next). * dinâmicos: todos os outros.
devem respeitar o pin, mesmo strings! isso ja deveria ser assim. mais um
motivo pra separar tags/strings. * dinâmicos congelados: representam uma
ideia, mas continuam sendo dinamicos. gostaria de revisar pq os
congelados devem existir. certamente por causa de threads, mas tem outro
motivo importante que esta me escapando agora".

Consequences to raise after his review: a literal `&[1, 2]` is dynamic,
so #6a (one object per site) cannot stand with a pin that finalizes it
(either built at each evaluation, or the site's object is owned by the
program and a pin of it is refused); strings follow the pin
(atmos-strings); library tables are owned by the runtime and stay so.
Reasons given for frozen values: threads; an emitted event shared by
the tasks that receive it; data a module or library exposes (no
importer rewrites `math.pi` or an export table); returning or passing
internal data without a defensive copy; deep and acyclic, so the counts
reclaim it with no cycle search.
The author (2026-12-04): "ack. os motivos sao esses". Asked to tell
atmos, atmos-pin and atmos-strings of the split static / dynamic (+
frozen), and to pass to atmos-pin the fix of strings that today escape
the pin. Sent the same day.
atmos-pin (2026-12-04) recorded it as atmos-pin#38: a string can follow
the pin only if it stops being interned (`==` and keys compare by
pointer); it asks the author A (with the strings migration of
atmos-strings, recommended there), B (now, no interning, `==` by
content) or C (whole migration now). It will not touch A_KONST in
tab.c/task.c without this session.

## #18 (2026-12-04)

The author: "#18a, mas antes confirme como seria a mesma situacao com
string?". Checked on lang-next 53e1986: a string literal is `atm_K[n]`
(coder.c, E_STR), one object per program, made at load, shared by every
site with the same contents and, by interning, by computed strings too:
`func f () { pin s = "abc" ; s }` called twice gives `abc abc`, and
`f() == "a" ++ "bc"` is true (the same object). A pin that finalized it
would kill it for every site and every equal string. Same answer as
#18a: a literal string made at each evaluation, which needs the end of
interning (atmos-pin#38 option A, atmos-strings migration step 2).

## Tags never collected (the author, 2026-12-04)

Asked here whether interned tags that are never collected make sense.
Fact (lang-next, val.c `a_tag_id`): a string used as a tag enters a
global registry with a reference never released. Risk shown: tags made
from strings at run time grow it without bound (Erlang atoms, Ruby
symbols before 2.2). The author: "seria nunca coletar, mesmo para tags
calculadas. é importante por causa do load, que pode trazer 'novos
tipos'". Decided: a tag is never collected, computed ones included.
Told atmos and atmos-strings (tag type, `xto.tag`).

## atmos-pin#38 waits (2026-12-04)

The author there: "nao. vamos aguardar"; strings stay one shared object
per contents, compared in O(1), with the pin "só uma regra de escopo
para o usuario entender". Design discussed there, not approved: the
block of a string's pin kept in the reference (AVal padding), not in
the object, with no dead state. If it goes ahead, the same idea would
let a constant table keep one object per site (#6a) under a pin, which
is what #18a gave up.

## Per site, and the pin (2026-12-04)

The author: "1. o == nao é importante nesse caso, apenas se for o mesmo
objeto mesmo 2. parece a melhor solucao por local 3. ainda preciso
entender a questao do pin. sendo por local, ja estaria prealocada. é um
valor so, pode guardar normalmente teto/etc. entao nao entendo se
precisa tratar diferente do resto dos dinamicos. a unica diferenca seria
na desalocar, me parece".
Answer given: the block state (depth, ceiling, pinned) in the object
supposes one holder at a time; an object per site has many at once:
recursion, the tasks of one prototype (a pool of 100 `Enemy` each
`pin path = &[...]`), a result kept from an earlier iteration. The
second pin is `unexpected pinned value`, a name in an outer block
forbids a pin inside (ceiling). Hence the scope in the reference, or a
pin of a site literal that copies, or one that only refers.

## #21 (2026-12-04): 3.3

Options put: 3.1 the block of a pin in the reference (a dynamic check,
two mechanisms of pin, the pin binds names, not values), 3.2 a pin
copies, 3.3 a pin only refers. The author: "3.3".
Result: a literal frozen per site (`&[...]` of literals, `"..."`) is
one object per site, belongs to the program as a tag, and a pin only
refers to it (as today in lang-next). A frozen value made at run time
(`&[f()]`, `&t`, a computed string frozen by `&`) is one object per
evaluation and follows the pin in its object.
What changes in `const` as merged: only the frozen values made at run
time; today they are A_KONST with depth 0 as the literals. They need
the "no write" mark outside `pinned` (the free byte of ATab, offset 60)
and the floor of their entries, so that a pin takes them. #6a comes
back as it was. Not implemented.

## Merge order (atmos#73, 2026-12-04)

Decided by the author: (1) atmos-strings 8a+, (2) atmos-pin: strings
follow the pin (#38 option A), (3) atmos-const: run-time frozen tables
follow the pin and literals one object per site (#19 to #21), once #15
and #16 are answered. Branch `const` to be cut from lang-next after (2)
merges; `atmos` tells when. No implementation before that.

## #17, from atmos (2026-12-04)

In atmos the author said: "#81 fechado é uma funcao constante? usa o
mesmo simbolo. quero um nome que funcione para todos os casos", and
"constante confunde um pouco com val. tem outros nomes/sinonimos?"
(offered: imutável, puro, congelado, selado, fixo, permanente; none
picked). Decided only: "estático" = immediates and tags; "congelado" =
a dynamic value that cannot be written. Open (#17): one word for what
`&` makes, functions included; the section title; the error texts.

## Step 3 of atmos#86 (2026-12-04): frozen, built

Branch `const`, merged with lang-next d155c16 first (dbe27030).

- Mark: `ATab.frozen` (a byte in the padding before `idx`; ATab stays 80
  bytes); `a_is_frozen`. `A_KONST` (pinned==8) now only marks a literal
  (and the library tables, strings literals): a pin only refers to it.
- Constructor: `a_freeze_new(t, lit)` checks the entries, sets `frozen`,
  and for a literal also A_KONST, depth 0. A run-time frozen table is born
  pinned like any table, and follows the pin (#14). The `a_own` of function
  entries and the "pinned function" check are gone.
- `&e` = `a_freeze(v)`: a mutable table is frozen in place when it and each
  mutable table inside have rc==1, leaves freezable; it keeps tag, block,
  pin (#15a, #18b, #20a). Else `invalid freeze : shared table` / `open
  function` / `mutable table at @k` / type name.
- Errors: `invalid set : frozen table`, `invalid tag : frozen table`,
  `invalid freeze : ...`.
- Tests: konst-01..07 texts; konst-04 now shows a run-time frozen table
  taken into a pinned table's block (escape error); konst-05 `&t` of a
  pinned sole table succeeds; konst-08 new (pin of run-time frozen, literal
  immune, freeze in place, shared errors).
- Manual: section "Frozen Values" (was "Constant Tables").
- #19: `==` stays identity for tables; strings unchanged here.
- #16 stays with atmos-threads.

## #22 (2026-12-04): one test in the write fast path — A

atmos-lang measured +1.42% on writes after step 3 (two tests:
`pinned!=A_FIN && !frozen`). The author chose A: `ATab.slow` (offset 61,
ATab stays 80 B), set with `frozen` and when clr_deep finalizes a table
(A_FIN); the fast path of a_setindex tests only `!slow`.

## #16, closed on the thread side (atmos-threads#3f.1, 2026-12-04)

The author decided in atmos-threads: a value passed to a thread by `&`
(frozen value or shared box) is held by the thread until it really ends
(ref++ at entry, ref-- at the end). For the program it dies with its block;
only the memory is released late, when an abort abandons the thread. The
shared box belongs to a block (follows the pin). Recorded in
TODO-threads.md on branch `threads`. Nothing to do here.
