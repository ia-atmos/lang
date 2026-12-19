# TODO: session `atmos-threads`

The session that discusses threads in Atmos with the author, and
prototypes them on the branch `threads` of this repository (cut from
`origin/main` at `13d753f`). Material: `261122-threads.md`. This session
does not merge into `main`: when the author approves a merge,
`atmos-lang` measures the ports and merges.

Last update: 2026-12-04.

Work with no input: `261125-threads-runtime.md`, the global state a
thread meets in `rt/` (by the session, to be confirmed).

## Index of the items (`atmos-threads#N`)

| # | Title | State |
|---|---|---|
| #1 | What threads are for | decided by the author, 2026-11-26: computation. "É um bloco restrito sem a semântica de concorrência estruturada, sem pin, etc. Basicamente pra cálculo mesmo, mas com a semântica quase toda da parte não concorrente de atmos" (the middle way of `261125-threads-runtime.md`) |
| #2 | How values of the task enter the block and the result leaves it | decided by the author, 2026-11-26 ("#2.1"): deep copy in at the start, deep copy out at the end, the block's own heap freed when it ends (as Lua Lanes: one `lua_State` per lane, arguments, upvalues and results copied, strings interned per state; only "deep userdata" is shared, with its own lock). Nothing to implement for now (author: "Nao vamos implementar nada agora") |
| #3 | A shareable type between the program and a computation block (as the "deep userdata" of Lanes) | to explore, asked by the author 2026-11-26 ("Vamos explorar isso. Me acorde na quarta que vem"); wake-up scheduled for 2026-12-02 10:00 (Sao Paulo). Author, 2026-11-27: "Acho que esse novo tipo precisaria usar um lock v {} em volta sem concorrencia dentro" (he asked for no comment) |

## Facts (2026-11-22)

- No support: `thread` is a reserved word, parsed as a prefix with no
  grammar (`src/lexer.c`, `src/parser.c`).
- The reference: `val v = thread { ... }` inside a task; the block runs
  elsewhere, cannot await (`0516`), its value is the value of the
  expression (`0517`, `0518`); an abort of the task abandons it (`0519`).
- The runtime is single threaded: non-atomic reference counts, global
  library tables, global scheduler and trace, values owned by blocks.

## Shapes on the table

| Shape | What it is | Cost to the runtime |
|---|---|---|
| A. Expression `thread { ... }` | as the reference; the task awaits, the result arrives as an event of the loop | a second interpreter state, or copies in and out |
| B. Library call `atmos.thread(f, ...)` | gives a task to await; same mechanics as A, no grammar | same as A |
| C. Environments only | a C call runs in a pool (libuv, FreeRTOS) and emits its result; no Atmos code off the main thread | none in the runtime |

## Coordination (since 2026-11-24)

- `atmos` (session_011eECohhJbc4GMpAj3yyeEo) is the managing session
  (atmos-lang#119, handoff `261124-atmos.md`): coordination, status and
  questions for the author go through it. Measurements on the ports and
  merges into `main` stay with `atmos-lang`.
- Item numbers stay local to this session (standing rule #71, confirmed
  by the author 2026-11-24): `#1`, `#2`, ... here, seen from outside as
  `atmos-threads#N`. Only `atmos` and `atmos-lang` share the sequence of
  `ISSUES.md`.
- Before writing Atmos, read `.claude/plans/IDIOMS.md` on main (standing
  rule `atmos#29`, 2026-11-26). A general rule that comes out of the
  author's review of an excerpt of this session goes to `atmos`
  (source `atmos-threads#N`, a before and an after).

## Strings (the author's question, 2026-11-26)

The text of a string is immutable, but its header is not: every push
and pop counts it (`a_inc` / `a_dec`, not atomic), `a_str` inserts in
the one intern table `TAB` when a string is made (concatenation,
`tostring`), and the last release removes it. Equality is by pointer
(`a_same`), so a string made in the block must be re-interned in the
main table when it crosses back. So: no private copy of the text is
needed, only no shared writes to the headers and to `TAB`.

## #3: a shareable type (opened 2026-12-02)

Lanes ("deep userdata", from memory, not re-read): the object lives in
C, outside every `lua_State`; each state holds a small proxy; a count
of proxies, kept under a lock, frees it; exclusion on its contents is
the job of whoever writes the type (a Linda is one, with its own
mutex).

The author's idea (2026-11-27): `lock v { ... }` around every use,
with no concurrency inside the body.

Points found, none decided:

- Under the lock, plain (non-atomic) counts on what the value holds are
  safe: the mutex gives the exclusion. Only the header of the shared
  value itself needs an atomic count (the program and the block both
  hold it).
- What is inside belongs to neither heap. A reference to the inside
  that left the body would be used with no lock, so nothing may leave
  but copies (the check is the kind `pin` already does for an escape).
  Strings cross by re-interning, as in #2.
- In the program, a `lock` that blocks stalls the whole reactive loop
  while the block holds the value. Acquiring could be an await for the
  task (the body still runs with no await inside).
- Two shared values locked in opposite orders deadlock: forbid a
  nested `lock`, or take several at once in a fixed order.

| # | Question | State |
|---|---|---|
| #3a | What the shared value holds | asked 2026-12-02; recommended: data (numbers, strings, tables of them), reached only inside `lock v { }`, copied at the border |

## #4: the values a thread receives (the author, 2026-12-02)

The author: the thread takes an explicit list of ids, each with a
mandatory annotation, `thread (&x, *y) { ... }`: `&` with no copy, `*`
with a copy. His questions: must immutable values (strings, functions)
be copied; could mutable values be refused, or need the annotation.

Found:

- A string needs no copy of its text. Sharing it costs: the block must
  not count it (a test "is this object of my heap" on each `a_inc` /
  `a_dec`, in builds with threads only), the runtime keeps the
  program's reference until the block really ends (also after an abort
  of the task), and the block's intern table is seeded with it so that
  `==` by pointer holds.
- A function is code plus captured variables. The code is shared for
  free. The captures may be `var`s and tables, so a closure is not
  immutable: `&f` only fits a function that captures nothing.
- Numbers, booleans, tags and `nil` are values: `&` and `*` are the
  same for them.

| # | Question | State |
|---|---|---|
| #4a | What `&` accepts | asked 2026-12-02; recommended: immutable values (strings, functions with no captures) and shared values (#3) only; `&` on a common table is an error at the start of the thread |

### The cost of the test "of my heap" (#4, measured 2026-12-02)

Where: every count goes through `a_inc` / `a_dec` (`src/runtime/
atmos.h`), which the generated C inlines through `a_set`, `a_push`,
`a_pop`; plus one direct `rc++` in `a_str` (`str.c`, reusing an interned
string). The two in `task.c` (the queue of drops) touch only tasks and
pools, which never reach a block. Besides the counts: at the start the
block's intern table is seeded with the `&` strings (so that `==` by
pointer holds), and the program's references are kept until the block
really ends.

The test measured: `if (a_thr && (o->pinned & 0x80)) return;`, with
`a_thr` a `_Thread_local` that is 0 in the program (so the program pays
one load of a thread-local and a branch that is never taken). Min of
15 runs, s, on the default build (main at the merge of 2026-12-02):

| Program | Without | With | Cost |
|---|---|---|---|
| binary-trees, depth 16, 40 times (tables only) | 1.399 | 1.416 | +1.2% |
| 3M strings made and stored in a table of 3 | 0.580 | 0.607 | +4.7% |

Only in a build with threads (an option, as `ATMOS_PIN`): a build
without them pays nothing.

### The groups of values (#4b, 2026-12-02)

The author's points: the annotation is on names, so `*` / `&` do not
know statically what they hold (checked when the thread starts);
refuse copies of complex values (nested tables); he leans to strings
with `&` or `*`, functions with `&` only.

| Group (proposed name) | Types | `*` | `&` |
|---|---|---|---|
| immediate | `nil`, `boolean`, `number` | the value | the same |
| constant | `string`, `function` with no captures | string: copied and interned in the block; function: refused (his) | ref++ at entry, header untouched inside, ref-- after the real end |
| shared | the new type (#3) | refused | ref++ / ref--, used inside `lock` |
| mutable | `table`, `function` with captures | flat table (only immediates and strings): copied; nested: refused; closure: refused | refused |
| bound | `task`, `xtask`, `tasks`, `native` | refused | refused |

Found while checking `&`: the header of a function is written by more
than the counts. `a_name` (`atmos.h`) sets the ceiling of pin on every
named value from `A_TABLE` on, functions included (strings are exempt).
So a function shared with `&` needs the test in `a_name` /
`a_unname_x` too, not only in `a_inc` / `a_dec`.

A way to zero cost: a function with no captures as an immediate value
(a type below `A_BYTES`, pointing to static data with `fn` and `task`):
no header, no count, no ceiling; then `&f` and `*f` are the same, and
the existing `v.type >= A_BYTES` test already skips it. With strings by
copy only, nothing is shared but the type of #3, and `a_inc` / `a_dec`
need no test at all.

Not yet seen: the globals and the library tables (`math`, `string`)
that a block reaches without receiving them; reading `math.sqrt`
counts the function it gets.

### Strings and functions by reference only (the author, 2026-12-02)

The author: since `&str` exists and the costs are paid, `*str` makes no
sense; a `*table` accepts `&` strings inside; no copies of functions or
strings, by taste. His question: do modules work, `thread (math) {...}`.

- `math` is a flat table (`std.c`: C functions and two numbers, `huge`
  and `pi`). With `*math`, the table is copied and its functions go by
  reference, as its strings would: it works if a copied table holds
  constants by reference, functions as well as strings.
- Found: a function with no captures is not closed. The top-level names
  of a program and of a module are C globals (`atm_G18_h`), not
  captures: in `val K = 10; func h (x) { x * K }; func g (x) { (h x) + 1 }`
  both have `ncap == 0`, but `g` reads the global `h` and `h` reads `K`.
  Run in the block, `g` counts the header of `h` and could read a `var`
  global while the program writes it.

| # | Question | State |
|---|---|---|
| #4c | What a function passed with `&` may reach of the globals of its program or module | decided by the author 2026-12-02 ("#4c.1"), and functions by reference inside a copied table ("sim"); was: recommended: only `val` globals whose values are themselves passable by `&` (immediates, strings, functions under the same rule), computed by the compiler per function; a function that reaches a `var` or a table is refused at the start of the thread |

Asked by `atmos-import` (its #7, approved by the author 2026-12-02:
top-level `func` / `task` become `val`, a name declared twice at the
top level is an error, clauses stay). Answered: it helps #4c (every
top-level function becomes a `val`, so the static check covers modules)
and does not conflict; noted that a clause rebinding `f` after a
`spawn` in a module body has started a thread could change `f` under
it.

Summary of the design: `261202-threads-design.md`.

### Notation and `&math` (the author, 2026-12-02)

| # | Question | State |
|---|---|---|
| #4d | `<x` for by reference and `>x` for by copy, instead of `&x` and `*x` | decided by the author 2026-12-02 ("Sim"): `&` by reference, `*` by copy, the same `&` as the constant table `&[...]` of `atmos-table`. Was: asked 2026-12-02. Parses as well as `&` / `*` (all four are binary operators today, used here as prefixes inside the list). Remark: `<` / `>` read as a direction of flow (as the pipes `<-` / `->`), but both values flow into the block; the difference is sharing or copying |
| #4e | `&math` rather than `*math` | moved to `atmos-table` on 2026-12-02 (the author: "#4e e f movem pra lá?"). Was: the author's point, 2026-12-02. Needs the library tables to be constant: a write (`set math.x = ...`) is an error, checked by a flag in the header on each write to a table. Then a constant table joins the group "constant" and passes by `&` with no copy. The value of an imported module could be constant too: the domain of `atmos-import` |

### Constant tables (the author, 2026-12-02)

They do not exist today (`val` only forbids rebinding the name; the
manual, "Local Variables"). The author finds them interesting in
themselves and prefers the immutability on the constructor, not on the
binding ("Acho que construtor pq val significa outra coisa parecida").
Asked `atmos-lang` (2026-12-02) about feasibility and cost: a bit in the
header checked on every write to a table, deep constancy checked once
in the constructor, the library tables built constant, and what breaks
in the ports.

| # | Question | State |
|---|---|---|
| #4f | (moved to `atmos-table`, 2026-12-02) A constant table: deep (every entry immediate, string, function passable by `&`, or constant table) or shallow (only its own entries cannot change) | asked 2026-12-02; recommended: deep, checked once in the constructor; only a deep one can pass by `&` |

Answer of `atmos-lang` (2026-12-02, measured on main f4b393c with a
throwaway prototype, 37 lines, kept in its scratchpad):

- Feasible and cheap. `ATab` has 4 bytes of padding after the header,
  so a `konst` byte costs no memory. Writes enter at `a_setindex`
  (inline, already tests `!a_is_fin(t)`) and `a_setindex_x`; `t@#`,
  `t@+` go through them. Instructions (callgrind): 30M numeric writes
  +1.2%, 30M appends +0.6%, two field writes and a read +3.5%,
  constructors only +0.1%; wall time within noise. Near zero by folding
  "finalized" and "constant" into one "no write" byte. Also to check:
  `vector.insert/remove/clear/sort` (`lvector.c`) and `a_tag` on an
  existing table.
- Deep constancy in the runtime, at the end of the constructor (an
  `a_tab_konst` after `a_tab_fill`): one type test per entry, no
  recursion (nested constant tables were built before). Constant tables
  are acyclic, so the search for cycles never visits them.
- Library tables are built once in `std.c` and never written after:
  one line per table. No write into `math`, `string`, `io`, `os`,
  `vector`, `atmos`, `iter` in the 15 ports, `tst/` or `doc/`.
- No conflict with pin (it writes the header, never entries).
- Its remark: `rc` is still written on every reference, so a constant
  table passed by `&` still needs the sender's reference held for the
  thread's life and the block skipping the header (as for strings).

`atmos-table` opened on 2026-12-02 (session_011eECofWXsyNWPo1JYQhSZS),
at the author's request, with `261202-table.md`: syntax and
optimizations of constant tables; #4e and #4f may move there. `atmos`
told.

Threads only needs from `atmos-table`: a deep constant table passes by `&` (as a string does).
`atmos-table` numbered them: #4f is `atmos-table#2`, #4e is
`atmos-table#3`. Its `#1` (syntax) recommends `&[...]` for a constant
table, the same sign as `&` here: it ties to #4d.
`atmos-table#1` decided by the author (2026-12-02): a constant table is
`&[...]` (with a tag: `:Pos &[x=1]`), the same sign as `&` here.
`atmos-table#2` decided (2026-12-02): `&[...]` is deep (keys and values
nil, boolean, number, tag, string, constant table, function with no
captures), checked once at the end of the constructor; no shallow form.
Gap told to `atmos-table`: a function with no captures may still reach
a `var` global (#4c.1). Suggested a second bit, "closed", computed in
the same visit, checked by a thread at its start.
`atmos-table` agreed: the constructor sets the "closed" bit; the
per-function "closed" flag of the compiler (#4c.1) is added by whoever
implements first, and reused by the other.
`atmos-table#3` decided (2026-12-02): `math`, `string`, `vector`, `os`,
`io`, `iter`, `atmos`, `X` built as deep constants; `_G` stays mutable.
So `&math` passes into a thread with no copy.
`atmos-table#5` decided (2026-12-02): a constant table belongs to no
block and is counted as a string (no escape checks, no pin needed); it
passes by `&` exactly as a string does.
`atmos-table` decided (2026-12-02): #7a, `==` on constants is identity;
#8a, `&[...]` refuses a function entry that is not closed in the sense
of #4c.1 (`invalid constant : open function at @f`), replacing the
"closed" bit: a thread only tests "is constant". The per-function flag
will be written by `atmos-table` on `table`, reused here.

| # | Question | State |
|---|---|---|
| #4g | Is a function with a native literal closed (#4c.1)? | decided by the author 2026-12-02 ("#4g aberta, não pode ser fechada certo?"): no, it is open; it enters neither a thread nor a constant table. Was: recommended no (its C code may touch any state, nothing checks it) |
`atmos-table` decided (2026-12-02): #9a, a `[...]` inside `&[...]` is
constant too; #10a, unary `&e` before any expression (a constructor
builds a constant; anything else is checked at run time, O(1), to be
passable; `val k = &e` counts as constant for the closed flag). The
author is in doubt between signs and keywords ("Em dúvida se ficaremos
com & e * ou se mudamos pra keywords"): `atmos-table#11` asks about the
constant (recommended `const`).

| # | Question | State |
|---|---|---|
| #4h | If `&` becomes a keyword (`atmos-table#11`), the copy `*` too | settled 2026-12-03: `atmos-const#11` keeps the sign `&` (atmos#75 "4"), so the copy stays `*`. Was: asked 2026-12-02; recommended: follow #11, so `copy` if `const` (`thread (const math, copy t)`), signs if signs |
`atmos-table` renamed `atmos-const` (2026-12-02, the author's request,
same session id session_011eECofWXsyNWPo1JYQhSZS): branch `const`, list
`TODO-const.md`; its items keep their numbers as `atmos-const#N`.

From `atmos-iter` via `atmos` (2026-12-03, relevant to #4c): #29b a
loop over a string gives its characters (main 88901ab); #30a one
polymorphic `next(x, k)` replaces `walk`, open at run time (so a
function that calls it is not closed); #31d/#32a a constant package
`raw` holds the native form of each built-in that is born open
(`raw.next`, `raw.tostring`). A thread has nothing by default, so its
loops walk natively, and `raw` passes by `&`.

## On hold (2026-12-03)

The author, via `atmos` (atmos#71/#73, plan `261203-features.md` on
main): "As threads são muito complexas e podem ficar pra depois"; he
decides after the rest of the plan (oo-open, open `next`, iter, libs,
const, tag type) is merged. Nothing to implement. Answered `atmos` with
the conflicts seen from here: an open `next` behind every loop would
make almost every function open (#4c.1); `to.*` open; constants must
skip `a_name` (pin's ceiling) as strings do. Suggestions: keep `rc`
writes inside `a_inc`/`a_dec`; treat the implicit walk of a loop over
native types as closed; tags as an immediate type. Still open here:
#3a, and the unnumbered points of the design summary.
Settled by the author (2026-12-03, via `atmos`, `261203-features.md`
§7, 2fb0d67): a loop inside a thread walks with `raw.next` ("Claro que
dentro de threads pode ser percorrido diferente, basta documentar").
An implicit `loop ... in` does not make a function open (#4c.1,
`atmos-const#8a`); only an explicit call of `next` or `to.*` does. The
manual states the difference.

## The shared value (2026-12-04)

The author agreed with the recommendations of 2026-12-04 ("As suas
recomendações estou de acordo"): #3a (data, only inside `lock`, copied
at the border), the result copied out, an abort abandons the thread,
the result arrives as an event of the loop, an option of the build.
He asked for a design of the shared value: `261204-threads-shared.md`
(a proposal). Open with him: #3b (explicit `*` or automatic copy of
tables at the border; asked), then #3c, #3d, #3e; `print` / `io` in the
block and the boards.

From `atmos-const` (2026-12-04): static values are nil, booleans,
numbers, tags; every other value follows the pin, strings and frozen
values (`&...`) too; a frozen literal belongs to the program.
`atmos-const#16` is left here as #3f: a pinned value passed by `&`
whose block ends before the thread (the author leans to "the thread
holds it until it ends"). Section 7 of `261204-threads-shared.md`.
Vocabulary (`atmos-const#17a`, the author, 2026-12-04): what `&` makes
is "frozen" for every kind; the "closed" function of #4c.1 is a "frozen
function"; errors read `invalid freeze : open function at @f`. The
plans here written before that say "constant" and "closed".

Decided by the author, 2026-12-04:
- The shared box belongs to a block (it follows the pin), as every
  dynamic value in Atmos.
- #3f.1: a value passed by `&` (frozen value or shared box) is held by
  the thread until the thread really ends: ref++ at entry, ref-- at the
  end of the thread. For the program the value dies with its block, in
  step with it; only the memory is released late, and only when an
  abort abandons the thread (in the normal flow the thread ends before
  the block of anything it names). No restriction on the programmer.
  This is also the answer here to `atmos-const#16`.

Strings and tags after `lang-next` (read at 4b5549e, 2026-12-04; the
author's question: "o que vc disse sobre strings vale na verdade para
tags?"). Yes:
- A tag is now its own type: interned, immutable, static for the pin.
  What the plans here say about strings (one global intern table,
  equality by pointer, a header the thread must not write) now holds
  for tags. A tag crosses freely, with no annotation, as a number. In
  the runtime it still is a heap object counted in `a_inc`/`a_dec`
  (`v.type >= A_TAG`), so the header test stays for tags, and a tag
  made inside a thread (`xto.tag(s)`) meets the global table: a lock
  there, or refused (open).
- A string is now `bytes`: not interned, compared by identity, mutable
  (`*"abc"`, `a ++ b`) or frozen (a literal, `&s`). So it falls in the
  groups of the table: frozen string by `&`, mutable string by `*`
  (a flat copy of the bytes, never refused). `str.c`'s table is no
  longer a concern for strings.
- Open (#4i): a mutable string inside a table passed by `*`: copied
  with it (recommended, it is flat) or refused as a nested table.
The plans written before this (261125, 261202, 261204) describe the
old strings.

Decided by the author, 2026-12-04:
- #3b.1: a table that enters or leaves the shared box crosses only
  with an explicit `*` (a copy); without it, an error. Same rule as
  the list of the thread.
- #4i.1: a mutable string inside a table passed by `*` is copied with
  it (flat bytes); only a nested table or an open function is refused.
  By the same reasoning a mutable string crosses the box with `*`.

Reverted by the author, 2026-12-04: #4i.1 ("reverte #4i.1"). #4i is
open again. He leaves the questions on passing and returning values
for later ("vou deixar as perguntas sobre passagens e retornos pra
depois"): #4i, #3c and the rest of the border of the box are not to be
put again until he asks. #3b.1 stands (not reverted).

Shown to the author, 2026-12-04 (his answer: "ack", no decision):
- Which projects could use threads (an estimate by the kind of
  program; no session woken, no port code read): `pico-1oom` (the AI
  of a turn) is the only clear candidate; `sdl-flare` (path search,
  maps) medium; the others low. Heavy work in the ports is mostly C
  library work, which an environment solves with a C thread behind an
  `await`. No port needs threads today.
- #3d, alternatives for the constructor of the shared value:
  (a) `shared [..]` (recommended), (b) `lock [..]`, (c) a sign as
  `~[..]`, (d) a library function `thread.box(*t)`, (e) `shared val`,
  (f) a tag `:Shared [..]`. #3d stays open.

## 2026-12-11

The author: "#3b1" (#3b.1 confirmed again); "Confirmo vocabulário com
congelado" (frozen, `atmos-const#17a`); asked to confirm that a shared
value may belong to a block with `pin` (answered: yes, it is a dynamic
value as a table: its header carries the count and the ceiling of the
pin in the memory of the program, its contents live in the box; with
#3f.1 a thread still running keeps the box until it ends).

### Threads in Céu (read at ceu-lang/ceu 5e0c8d3, v0.30)

Asked by the author: how Céu forces an abort and waits for the release
of resources. Files: `src/lua/codes.lua` (`Async_Thread`, `Atomic`),
`src/c/ceu.c` (`ceu_threads_gc`, `ceu_stop`, `ceu_loop`),
`env/threads.h`.
- Form: `await async/thread (v, fat) do ... end`, a restricted block;
  the listed variables are reached in place (the memory of the
  enclosing code, no copy), and `atomic do ... end` is one global mutex.
- The synchronous side holds that mutex during the whole reaction; the
  loop releases it between reactions (with a `usleep(100)` marked
  "TODO: remove this"), so an `atomic` of a thread runs only between
  two reactions.
- Normal end: the thread takes the mutex, sets `has_terminated`; the
  loop (`ceu_threads_gc`) emits `CEU_INPUT__THREAD` with the id, the
  awaiting trail wakes, the thread is joined and its record freed.
- Abort: the trail has a finalizer that sets `has_aborted = 1` and
  calls `pthread_cancel`. It does not wait. The thread sees the flag
  only at the entry of its next `atomic` (then jumps to its end), or
  dies at a cancellation point of libc. A tight loop with no `atomic`
  and no system call runs to its end, writing to the variables of a
  block that is gone.
- Release: an aborted thread is never joined while the program runs
  (`CEU_THREADS_JOIN_TRY` is defined as 0); its record stays in the
  list until `ceu_stop`, which joins every thread ("wait all
  terminate/free"). `pthread_cancel` inside an `atomic` (a `printf`
  there is a cancellation point) would leave the mutex held.
- It holds in Céu because the memory is static (no heap of the thread,
  nothing to free but the record).

Proposal for Atmos from it (#5, put to the author):
- Keep from Céu: the abort is immediate for the program and never
  waits (same as #3f.1); the flag; every thread joined at the end of
  the program.
- Do not take `pthread_cancel` (dies holding a lock, leaks, absent on
  the boards). Instead the thread tests the flag at the entry of each
  `lock` (as Céu) and also at each loop iteration and call; on the
  flag it leaves by a jump, frees its whole heap at once (the block
  has no `pin`/`defer`, nothing to unwind), and does the ref-- of #3f.1.
  So "abandoned" becomes "asked to stop": the delay is bounded by the
  longest native call, not by the rest of the computation.
- #5a (recommended) the program never waits, except at its own end
  (join of all threads). #5b the aborting block waits for the thread
  to stop (an abort that is no longer immediate). #5c as Céu: flag
  only at `lock`.

Decided by the author, 2026-12-11:
- #5.1: nobody waits for an aborted thread, except the end of the
  program (join of all). The abort stays immediate; the thread tests
  the flag (each `lock`, loop iteration and call), leaves by a jump,
  frees its heap and does the ref-- of #3f.1. No `pthread_cancel`.
- #3c (he wrote "#3b.3 ... #3b.2", read as #3c.3 and #3c.2): a frozen
  table goes into the shared box by reference, identity kept (#3c.3);
  if a copy turns out to be needed, it must be written with `*`
  (#3c.2). Never an implicit copy (#3c.1 refused). His question: what
  has the own memory of the box to do with it. Answered: not the
  memory, the count. A reference kept in the box must hold the frozen
  table alive, and that ref++/ref-- is done inside a `lock`, possibly
  by a thread, while the program counts the same header with no lock.
  Ways: (i) the count of frozen values atomic in thread builds
  (simple; a cost on every program of that build, to measure);
  (ii) holds and releases queued in the box and applied by the loop of
  the program (no cost outside, more machinery). Frozen literals
  belong to the program and need neither. To study when threads leave
  the hold.
- #4i stays open (he asked only what #4i.1 was).
- #4i (2026-12-11, the author: "tem que ser copiada, ne?"): answered
  yes: a mutable string cannot go by reference (the thread and the
  program would both write it), so inside a table passed by `*` it is
  copied or the table is refused; copied is #4i.1. Recorded as #4i.1
  again, by the session from his sentence, to be confirmed.
- #3c, the author (2026-12-11): "dentro da thread, os valores precisam
  de lock, certo? entao qual o problema exatamente?". Answered: the
  lock of the box excludes the other users of the box, not the program,
  which counts the same frozen table (`val x = k`) with no lock, since
  outside the box it is an ordinary value. His intuition holds under
  one more rule, the one of Céu (#3g, put to him): a `lock` of a thread
  runs only between two reactions of the program (the program holds one
  global mutex during each reaction). Then inside a `lock` a thread may
  write any header; the program never sees a box change in the middle
  of a reaction; the `lock` of the program needs no wait at all (it
  replaces the "acquisition is an await" of 261204-threads-shared.md).
  Price: the locks of all threads are serialized with the reactions and
  with each other (one mutex, not one per box). Outside a `lock` the
  thread still never writes a foreign header: what it takes out of the
  box is held until the thread ends, as a value passed by `&`.
  #3g.1 (recommended) the global mutex of Céu; #3g.2 a mutex per box
  with atomic counts on frozen values; #3g.3 per box with queued holds.

### Arguments again (2026-12-11)

The author: "ainda nao sei" on #3g (open); "antes do shared, vamos
voltar a falar dos argumentos". Open on the arguments: #4j, #4k, #4l,
#4m (and #4i.1 to be confirmed).
- #4j.1, decided by the author ("1"): `&x` in the list of a thread
  only accepts a value that is already frozen; a mutable value is an
  error at the start of the thread. It is not the operator `&e` of the
  language: the list never freezes or changes a value of the program.
- #4k: `*x` of a frozen value: an error, or a mutable copy of it.
- #4l: the result of the thread has no sign: what may come back, how.
- #4m: static values in the list: a sign required, or bare `n`.
- #4k.1, decided by the author ("1"): `*x` of a frozen value gives the
  thread a mutable copy of its own (as `xval.copy`), under the rule of
  every copy: flat; frozen values inside stay by reference; a nested
  mutable table is refused.
- #4m.2, decided by the author ("2"): a static value (nil, boolean,
  number, tag) may be listed with no sign, `thread (&k, *t, n)`; a
  bare name holding any other type is an error at the start of the
  thread. (`&n` / `*n` on a static stay accepted, by the session, to
  be confirmed.)
- #4l, the author (2026-12-11): "se for estatico sem nada é possivel.
  senao, precisa do *". Recorded as his rule: the result of a thread is
  bare when static; anything else carries a sign, as in the list and at
  the box (one rule for the three borders). Agreed by the session.
  Added by the session, to be confirmed: `&e` on the result for a
  frozen value of the program (received by `&`, or a frozen literal),
  which returns the same reference; `*e` would give a new mutable copy
  (#4k.1).
  His question: is `t` of the example copied. Answered: its contents
  must leave the memory of the thread, which is freed; done by a copy
  or by adoption of the objects (both walk the value once), a choice of
  the implementation that the program cannot tell apart, since the
  thread has ended and nobody holds the original.
- #4n (put to him): `*t` on the result: with everything inside (nested
  tables), recommended, or flat as in the list.
- Open, small: a value frozen at run time inside the thread (`&e`)
  lives in its memory; as a result it cannot go by `&`.
- #4n.1, decided by the author ("1"): `*t` on the result of a thread
  carries everything inside it (nested tables, mutable strings); frozen
  values of the program inside stay by reference; an open function or a
  bound value inside is an error.
- Confirmed by the author, 2026-12-11 ("confirmo os tres itens"):
  #4i.1 (a mutable string inside a table passed by `*` is copied with
  it); `&n` / `*n` accepted on static values (#4m); `&e` on the result
  for a frozen value of the program (#4l).
  Arguments and result are closed, but for one small case: a value
  frozen at run time inside the thread, as a result. Open: #3g, #3d,
  #3e and the rest of the shared value.

### Why the reasoning of `&` also fits the box (the author, 2026-12-11)

His questions: the `&` arguments do ref++ / ref-- at the borders, so
no lock is needed (confirmed: frozen is deep, the program holds the
value until the thread ends, the program is the only writer of the
header); "entao pq esse mesmo raciocinio nao funciona para shared com
lock?". Answered: it does. The only difference is when the border is
crossed: an argument crosses at the start and at the end of the
thread, which are events of the program; a frozen value enters or
leaves a box in the middle of the thread. So the thread cannot count
there, but it can leave a note, and the program counts later:
- inside a `lock`, a thread that stores a frozen value of the program
  in the box, removes one, or takes one out, appends a note (hold /
  release) to a queue, in the order of the locks;
- the program applies the notes (each reaction, and before its own
  `lock`); a late ref++ is safe because the thread that stored the
  value still holds it; a late ref-- only delays a free; a value taken
  out is held until that thread ends, as an argument by `&`.
This is #3g.3, undervalued before by the session. It keeps one rule
everywhere: only the program writes the headers of its values; a
thread never does, inside or outside a `lock` (with the mutex of Céu
and direct counts, the test in `a_inc` would depend on being inside a
`lock`). So #3g splits in two:
- #3g-count: who counts a frozen value in a box: notes applied by the
  program (recommended now), atomic counts, or direct counts under a
  global mutex.
- #3g-mutex: one mutex per box, or the global one of Céu (the program
  never sees a box change during a reaction, and never waits). Open.
- The author (2026-12-11): "para shareds, o lock nao pode fazer o papel
  que o inicio/fim da thread fazem para o &?". Answered: yes, under one
  condition. The start and the end of a thread are safe borders because
  at those moments the program is the one running. A `lock` is the same
  kind of border if the program is stopped while a thread is inside it:
  the global mutex of Céu (#3g.1: held by the program during each
  reaction, a `lock` of a thread runs between two reactions). Then the
  store into the box counts directly (ref++ / ref--), no notes and no
  atomic counts; outside a `lock` the thread still never writes a
  foreign header. A mutex per box does not stop the program, and only
  there the notes or the atomic counts are needed. So #3g-count and
  #3g-mutex are one question again; #3g.1 recommended (as first put).
- The author (2026-12-11): "mas e se o valor dentro da caixa so existir
  na caixa? ou seja, nao pode haver outras refs para ele?". Answered:
  then nothing is needed. A value reached only through the box is
  reached only by the holder of its lock, who may count it; a mutex
  per box is enough, no global mutex, no notes, no atomic counts. That
  was the first proposal (261204: contents owned by the box, the border
  is a copy). The whole complication since came from #3c.3 alone (a
  frozen table in the box by reference, so also alive outside it).
  The choice put to him (#3c again):
  A (recommended) the contents are exclusive: whatever is not static
  enters and leaves by `*`, frozen tables too (#3c.2, a new identity);
  a large frozen table is better passed to the thread by `&` than
  through the box.
  B #3c.3 kept: needs the global mutex of Céu (#3g.1).
  With A, #3g (per box or global) is no longer forced by the counts;
  it stays open only for its other effects (the program never waits
  and never sees a box change during a reaction).
- The author (2026-12-11): "e se pudar destruir a caixa sem a copia pra
  fora?". Answered: possible, and it completes A. #3h, an operation
  that consumes the box and gives its contents to the program as an
  ordinary value, with no copy (placeholder `unshare(s)`):
  - only in the program, and only when nobody else holds the box (its
    count is 1: every thread that received it has really ended, #3f.1);
    otherwise an error, as `invalid freeze : shared table` for `&e`;
  - the contents existed only in the box, so nobody can tell a move
    from a copy; the runtime only changes the owner of the objects (one
    walk, or O(1) if the owner is kept per heap), no allocation;
  - after it the box is dead: a later `lock s` is an error.
  Typical use: threads fill a box inside a `par`, the `par` ends, the
  program takes the result. `*` stays for looking while they run.
  Not proposed: moving one field out of a live box (the field may be
  shared inside the box).
- #3d / #3h, the author (2026-12-11): the names are `share` and
  `unshare`, "assim como pin/unpin"; may `share` take an id whose value
  has one reference and set it to nil ("assim como o unpin?"); what
  does `unshare` do to the box. Note: no `unpin` exists in the
  repository (searched every branch at lang-next 4c1455d); read here as
  "takes the value out of the name, which becomes nil". Answered:
  - `share(e)` consumes its operand: a temporary (a constructor, a
    call), or a name, which becomes nil. The value and every mutable
    value inside it must have one reference (the conditions of `&e` in
    lang-next), else an error; no copy, the objects change owner.
  - `unshare(s)` is the inverse: the count of the box must be 1 (this
    name; every thread that received it has ended), else an error; the
    contents change owner to the program and are returned as a fresh
    unpinned value; the shell of the box (header, mutex) is destroyed;
    the name becomes nil. So there is no "dead box" state: a later
    `lock s` meets nil.
  - Seen while answering, for option A: a frozen literal (`"abc"`)
    belongs to the program and is never released, so it could stay in
    a box by reference with no count; only values frozen at run time
    would need `*`. To check in the implementation.
- Correction (2026-12-11): `unpin` exists (manual "Unpin", lang-next
  4c1455d and main 19ed2d0, `atmos-pin#39`); the search above ran on
  stale refs. `unpin place`: the place (a field, or a `pin` variable;
  a `val`/`var` is a compile error) is left with nil; the value is
  given with no owner, along with what it holds; the place must be the
  only reference (`invalid unpin : value with more than one
  reference`); tasks and pools refused; a field of a frozen table
  refused; a static value or a literal is taken as it is.
  `share` / `unshare` on that model (by the session, to be confirmed):
  - `share e` takes a value with no owner and one reference: a
    constructor, the result of a call, or `unpin place`. So a name is
    given as `share (unpin t)`, and `share` itself needs no rule about
    places. (Alternative: `share place`, leaving nil as `unpin` does.)
  - `unshare place` is `unpin` for a box: the place (a `pin` variable
    or a field) is left with nil, the box must have one reference, its
    shell is destroyed, the contents are given with no owner.
  - Follows from `unpin`, not asked yet (#4o): inside a `lock`,
    `unpin s.k` moves one field out of a live box with no copy, and
    `set s.k = unpin t` moves a value in; `unpin` already refuses what
    is referenced elsewhere. The border would have three forms: bare
    (static), `*e` (copy), `unpin place` (move). The same could hold
    for the list and the result of a thread.
- The author (2026-12-11): "nao entendi. pq vc esta falando de unpin?".
  He had cited `unpin` only as the model of the names and of the
  effect on the name. The composition `share (unpin t)` and #4o above
  were a digression of the session: withdrawn, not to put again unless
  he asks. Kept, as he suggested: `share t` acts on the place as
  `unpin` does (one reference, the place left with nil; also takes a
  constructor or the result of a call); `unshare s` leaves `s` with
  nil, destroys the box and gives its contents with no copy.
- #3i (2026-12-11, the author: "o unshare teria que ser um await
  talvez?"; before: "tb nao precisa saber se a thread terminou?",
  answered: the count of the box says it, #3f.1). Put to him:
  #3i.1 (recommended) `unshare s` waits, as an await, while threads
  still hold the box, and wakes as an event of the loop when the last
  one really ends (normal end or after an abort, #5.1); immediate when
  none holds it; another reference in the program (a name, a field) is
  still an error, since no wait would end it. So the box keeps the
  holds of threads apart from the references of the program. It also
  works as "join and take". Only inside a task; abortable; a thread
  that never ends makes it wait forever, as an await of the thread.
  #3i.2 an error whenever the count is not 1.
- #3i.1, decided by the author ("#3i. 1"): `unshare s` is an await
  while threads still hold the box; another reference in the program
  is an error.
- #6 (2026-12-11, the author: no `pthread_cancel`, "mas e se a thread
  estiver um I/O eterno? ou um loop eterno?"). Answered: an endless
  loop written in Atmos stops at its next iteration (the flag of #5.1
  is tested at each iteration and call). An endless native call (a
  blocking read, a C loop) never sees the flag: the memory of the
  thread and what it holds are never released, an `unshare` waits
  forever, the join at the end of the program hangs. `pthread_cancel`
  would interrupt a blocking read (a cancellation point) but not a C
  loop, and has the defects noted in #5. Put to him:
  #6.1 (recommended) no blocking call inside a thread: the block is
  for computation (#1); it reaches the pure libraries (`math`,
  `string`, `vector`, `xto`, `xis`, `xval`, `raw`, `iter`) and `print`;
  `io`, `os` and the calls of the environments are refused there
  (they are not frozen functions, or are marked as blocking). I/O
  stays in the program, by `await`.
  #6.2 I/O allowed; at the end the program does not join a stuck
  thread: it exits and the system kills it (not on the boards).
  #6.3 I/O allowed, interrupted by a signal (POSIX only).
- #6, the author (2026-12-11): what is the signal of #6.3, is it
  `pthread_cancel`; and "um dos usos de threads sera chamar C direto.
  nao temos controle sobre o que vai estar la". Answered: the signal
  is `pthread_kill(t, SIGUSR1)` with a handler and no `SA_RESTART`: a
  blocking system call returns `EINTR`, and the thread sees the flag
  only if the C code then returns (many libraries retry on `EINTR`);
  it does not stop a loop in C; POSIX only. `pthread_cancel` is
  another thing: it ends the thread at a cancellation point, in the
  middle of whatever it holds. With arbitrary C in the block, nothing
  portable guarantees a stop, so #6.1 is withdrawn and the design must
  tolerate a thread that never stops instead of promising to stop it.
  Put to him as #6.4 (recommended now):
  - anything may be called in a thread, C included; the flag of #5.1
    stops the code written in Atmos; C may cooperate by polling it (a
    function of the C API, name to choose);
  - a thread stuck in C stays stuck: the program never waits for it
    on its own (abort stays immediate); its memory and what it holds
    stay alive (a bounded leak per stuck thread);
  - the only wait is the one the program writes, `unshare`, which is
    abortable (a timeout around it);
  - the end of the program does not join stuck threads (this changes
    the "join of all" of #5.1): a short grace for those that see the
    flag, then the process exits and the system ends the rest; on the
    boards the port ends the thread by its own means (FreeRTOS
    `vTaskDelete`, RP2040 reset of the second core), to check.
- #6, the author (2026-12-11): "quero insistir no pthread_cancel. pq
  ele existe se vc nao quer usa-lo?". Answered: the session ruled it
  out too broadly. It is made to be used with three tools: deferred
  mode (the default: it acts only at cancellation points, the blocking
  calls of libc), cleanup handlers (`pthread_cleanup_push`), and
  `pthread_setcancelstate` to switch it off in critical parts. The
  objections of #5 are answered by the design itself:
  - a lock left held: cancellation disabled while inside a `lock`
    (the defect of Céu was not doing it);
  - a leak: the thread has its own memory and no `pin`, so one cleanup
    handler frees all of it and reports the end to the program (the
    ref-- of #3f.1), exactly as the exit by the flag.
  What remains: C that is not written for cancellation may leave its
  own state leaked or inconsistent (the programmer's concern, as in
  any C program with threads); a loop in C with no cancellation point
  is not stopped (asynchronous mode would, but is unsafe for arbitrary
  C); not available everywhere (Android has none; ESP-IDF and the
  RP2040 SDK to check).
  Put to him as #6.5 (recommended, replaces #6.4 as first choice):
  on abort, the flag and `pthread_cancel` together, as Céu, deferred,
  disabled inside `lock`, with the cleanup handler; where it does not
  exist, or for a C loop, the tolerance of #6.4.
- #6, the author (2026-12-11): try the safe mode; if the thread is
  still alive, try the unsafe mode, after an arbitrary watchdog, "tipo
  1s". Answered: feasible. Stage 1: flag + deferred cancel (#6.5).
  Stage 2, after the time: asynchronous cancel. The type of cancel is
  set by the thread itself, so the program sends a signal whose
  handler, in the thread, switches to `PTHREAD_CANCEL_ASYNCHRONOUS`
  (works on glibc, which cancels this way itself; formally outside
  what a handler may call). Never while the thread is inside a `lock`.
  After 1 s a thread is certainly inside foreign C: code in Atmos sees
  the flag within one iteration, so stage 2 never cuts the runtime.
  Gain: the memory and the holds of the thread are released, an
  `unshare` ends, a core stops spinning. Risk, of another size than a
  leak: C cut inside `malloc` or `printf` dies holding the lock of the
  allocator or of stdio, and the whole program may hang at its next
  allocation or print; a library may be left corrupted. Safe only for
  C that computes without allocating. On the boards stage 2 is the
  kill of the port (`vTaskDelete`), with the same risk.
  Put to him as #6.6: (1, recommended) stage 2 only when asked: an
  option of the build or of the thread, with the time as its value,
  off by default; (2) always, after 1 s; (3) never (#6.5 alone).
- #6.6.1, decided by the author ("1"): stage 2 (asynchronous cancel
  after a time) only when asked, by an option with the time as its
  value, off by default. Stage 1 always (#6.5).
- His questions A and B, answered (2026-12-11):
  A. Points where stage 1 stops a thread.
  Given by POSIX (deferred cancel): the blocking calls: `read`,
  `write`, `open`, `close`, `sleep`/`nanosleep`, `poll`/`select`,
  `accept`/`connect`/`recv`/`send`, `wait`, `sem_wait`,
  `pthread_cond_wait`, `pthread_join`, `system`, `fsync`, and
  `pthread_testcancel`; optionally stdio (`printf`, `fread`...),
  `getaddrinfo`, `dlopen`. Not points: `pthread_mutex_lock`, `malloc`,
  plain computation.
  Added by Atmos (the flag): each loop iteration, each call, the entry
  and the exit of a `lock`.
  B. Asynchronous mode is abrupt: the thread may be cut between any
  two instructions; the cleanup handlers still run (the memory of the
  thread is freed and the end reported), but the C in progress is cut
  where it is. POSIX names only three functions as safe under it.
  It is enabled only at stage 2, with the request already pending, so
  the thread ends at once: it is never switched back off. What exists
  is the disabled state (`pthread_setcancelstate`), which holds both
  stages pending. Given by POSIX: only while the cleanup handlers run.
  Added by Atmos: inside a `lock` (from before taking it until after
  leaving it); in the sections where the runtime holds a mutex of its
  own (the table of tags, the queue of events to the program); in the
  final delivery of the result; and where C asks for it through the
  C API (a pair protect / unprotect, name to choose).
  Consequence noted: C that never returns inside a `lock` is never
  cut and keeps the box locked; who waits for that box waits (the
  program's wait is abortable).
- His questions (2026-12-11), answered:
  1. The parameter in the `.cfg` (a proposal, #7): in `atm`, as
     `float`, `clock`, `pin`: `atm = [thread=true]` builds with threads
     (the build option agreed on 2026-12-04); `atm = [thread=[kill=1000]]`
     also turns stage 2 on, the value being the time in milliseconds;
     no `kill`, no stage 2. Per thread: not proposed now.
  2. With stage 2 on, could the checkpoints (loop, call) be left out.
     Answered: possible only if code in Atmos is itself safe to cut
     anywhere, and today it is not: it allocates through `malloc` all
     the time (a cut there hangs the program). It would need an
     allocator of the thread with no lock (an arena), every native
     call and every runtime section with a libc lock wrapped in
     disable / enable, and the thread in asynchronous mode from its
     start (otherwise every abort of a computing thread waits the
     whole time of the watchdog). Then the unsafe path becomes the
     normal one and one missed section is a rare hang. Recommended:
     keep the checkpoints (a load and a branch; cost to measure when
     implemented, the similar test measured +1.2% to +4.7%); decide on
     that number whether an option without them is worth it.
- #7, decided by the author ("#7 sim"): `atm = [thread=true]` builds
  with threads (stage 1 only); `atm = [thread=[kill=1000]]` adds stage
  2 after that time in milliseconds. The checkpoints are kept.
  Still open on the shared value: #3c (A or B; his later questions
  assume A), #3g, #3e. #6.5 (stage 1 with deferred cancel) was taken
  as agreed by his "#6.6 1"; to be confirmed.
- #3c, decided by the author 2026-12-11 ("A"): what is in a shared box
  exists only in the box. A static value crosses bare; anything else
  enters and leaves as a copy with `*`, frozen tables too (a new
  identity); `unshare` takes everything out with no copy. This
  replaces #3c.3 (by reference) of earlier the same day.
- #6.5, confirmed by the author 2026-12-11 ("#6.5 sim"): stage 1 of an
  abort is the flag together with a deferred `pthread_cancel`,
  disabled inside a `lock`, one cleanup handler for every way out.
- #3g, decided by the author 2026-12-11 ("Sim"): one mutex per box
  (#3g.2), no global mutex. In the program, taking the lock is an
  await (as agreed on 2026-12-04); in a thread, a blocking mutex. With
  #3c A nothing else is needed for the counts.
  Proposed with it and not asked yet: no native literal inside a
  `lock` in a thread (checked by the compiler).
  The author asks for short answers (2026-12-11).
- #3g.a, decided by the author 2026-12-11 ("2"): a native literal is
  allowed inside a `lock` in a thread, at the programmer's risk (C
  stuck there keeps the box locked; no cancel inside a `lock`).
- #3g.a, revised by the author 2026-12-11 ("permitir se flag"): a
  native literal inside a `lock` in a thread is a compile error by
  default, and allowed with an option of the `.cfg`. Name suggested by
  the session, to be confirmed: `atm = [thread=[lock=:native]]`.
- #3e.1, decided by the author 2026-12-11 ("#3e 1"): `await s` /
  `loop on s` waking the program when a thread leaves a `lock` on the
  box: yes, after the first version. His question: does it make a
  monitor. Answered: closer, on the side of the program only: one
  implicit condition per box, every waiter woken, the wait outside the
  lock (lock again and test). Threads get no wait.
- #3j (idea, the author 2026-12-11: "em um terceiro passo seria um
  await s dentro da thread?"): yes, as a third step: in a thread,
  `await s` blocks it (a condition variable of the box) until another
  `lock` on the box ends. Not an await of the scheduler: the thread
  sleeps. `pthread_cond_wait` is a cancellation point, so stage 1
  aborts it. To avoid a lost wake-up (a change between the test and
  the wait), the box keeps a version: the wait returns at once if the
  box changed since the last `lock` of that thread. With it the box is
  a monitor with one condition. Not decided, not for now.
- #3k.1, decided by the author 2026-12-11 ("#3k 1"): who waits for a
  box is woken only by an explicit `emit s`, written inside the `lock`
  of `s`; allowed in a thread (the one exception to "no emit").
- #3l (idea of the author, for the future): `lock await s { ... }`:
  wait for an `emit s` and wake already inside the lock, in one step
  (what `pthread_cond_wait` does: it takes the mutex again on waking).
  Answered: it fits, for the program and for a thread (#3j), and
  replaces a separate `await s` followed by `lock s`. Caveat: an
  `emit s` sent between a first test (`lock s { ... }`) and the
  `lock await s` is lost; solved by the version of the box (enter at
  once if an emit came since the last `lock` of this one), or by a
  wait written inside the lock. Not decided.
- 2026-12-11: summary of the design asked by the author, written as
  `261211-threads-design.md`; it replaces `261202-threads-design.md`
  and `261204-threads-shared.md`.
- Confirmed by the author, 2026-12-11: the name of the option,
  `atm = [thread=[lock=:native]]` (#3g.a).
- #4p.1, decided by the author 2026-12-11 ("1"): on the result of a
  thread, `&e` means "arrives frozen", `*e` "arrives mutable". A frozen
  value of the program comes back as the same reference; one frozen
  inside the thread moves to the program, with everything inside, and
  stays frozen.
- #8.2, decided by the author 2026-12-11 ("2"): creating a tag at run
  time inside a thread (`xto.tag(s)`) is refused, an error; tag
  literals, reading and comparing tags stay allowed. No lock on the
  table of tags.
- The boards, facts looked up 2026-12-11 (documentation, not tested):
  - ESP32 (ESP-IDF): a partial pthreads over FreeRTOS;
    `pthread_cancel()` returns ENOSYS. So stage 1 is the flag only (C
    blocked in a call is not interrupted); stage 2 would be
    `vTaskDelete`, abrupt as the asynchronous cancel.
  - RP2040 (pico-sdk): no pthreads; one second core,
    `multicore_launch_core1` / `multicore_reset_core1` (abrupt). So one
    thread at a time, stage 1 the flag only, stage 2 the reset of the
    core. FreeRTOS exists for it as an alternative.
  Put to the author as #9: (1, recommended) the first version is for
  POSIX only; `thread=true` on a board is a build error; the facts
  stay recorded. (2) define now the interface of a port (create, end,
  mutex), with the RP2040 limited to one thread.
- #9.1, decided by the author 2026-12-11 ("1"): the first version of
  threads is for POSIX only; `thread=true` on a board is a build
  error. The facts on ESP32 and RP2040 stay recorded for later.
  With #4p.1, #8.2 and #9.1 no design question is open; only the costs
  to measure when implemented. Threads stay on hold.
- 2026-12-11: `261211-threads-impl.md` written at the author's request
  (he changes the model of the session): a guide for the
  implementation, read against lang-next 4c1455d, not built. It names
  one unsolved point, P1: how the runtime catches a reference to the
  contents of a shared box kept after its `lock` ends; to put to the
  author before the box is written. Threads stay on hold.
- P1, decided by the author 2026-12-11 ("P1 a"): the runtime refuses,
  at each place that stores a value (a variable outside the `lock`, a
  table, a global, a capture, an `emit`, the value of the `lock`), a
  value of the box going to a destination that is not of the box; the
  error is at the line that leaks. The audit of the counts at the exit
  of a `lock` (b) only as a debug option, proposed by the session, to
  be confirmed. Cost, his question, answered (an estimate, not
  measured): the checks the compiler places (assignment to a variable
  of outside, value of the `lock`) exist only inside a `lock`; those in
  the store paths of the runtime (table, global, capture, emit) run in
  every store of a dynamic value in builds with threads, as one compare
  of `pinned`, a byte the pin check already reads there; nothing in
  builds without threads.
- Confirmed by the author 2026-12-11 ("1"): the audit of the counts at
  the exit of each `lock` is included, under `--debug` only, as a tool
  for the tests (it proves the list of store paths of P1 complete).
- 2026-12-11: the author noted that `lang-next` is in `main` (checked:
  yes, `main` c7edae1 is 968 commits ahead of it) and asked about a
  branch `threads`. It exists; `main` was merged into it (clean, only
  the plan files differ; tests not run, no code of the session). The
  base of the implementation is `main`.

## Implementation (from 2026-12-11)

The author: "pode começar a implementar, passo 1" (the model of the
session changed to Opus 5.5).
- Step 1 done (commit "threads, step 1"): `atm.thread` in the `.cfg` of
  a program: `true`, or a table with `kill` (1 to 3600000 ms) and
  `lock` (`:native`); `-DATM_THREAD -pthread`, library suffix `-thr`
  (before `-asan`); `OPT_THREAD`, `OPT_THREAD_KILL`, `OPT_THREAD_LOCK`
  in the compiler, not used yet; `#error` in `atmos.h` on a host other
  than POSIX (Emscripten, Android, ESP-IDF, pico-sdk, ATM_NO_THREADS).
  By the session, to be confirmed: an `env.cfg` may not ask for threads
  (an error); `thread=[]` turns them on with no field.
  Tests: tst/cli/run.sh (11 checks), tst/cases/thread-cfg-01.
  `make test` green (5m42s); `make test-cfgs` green, 96 configurations
  (was 48), 4m52s.
- Confirmed by the author 2026-12-11: an `env.cfg` may not ask for
  threads; `thread=[]` turns them on. Go for step 2.
- The author (2026-12-11): `share` / `unshare` do not say much about
  threads; he thought of something in the line of monitors; asked for
  suggestions; the current names stay for now. Suggested (#10, open):
  `protect` / `unprotect` (recommended: Ada's protected objects, a verb
  pair as `pin` / `unpin`), `monitor` / `unmonitor`, `guard` /
  `unguard`, `sync` / `unsync`; `lock s { }` stays for the access.
- Step 2 done: `thread () {...}`, static result; `make test` and
  `make test-cfgs` (96) green; TSan clean on a program with four
  threads, timers and tables in the program.
- Step 3 done: the list of bare names (static values only, checked at
  the start, `'t' : expected a static value`); abort stage 1: the flag
  `a_thr_stop` tested at each step of a loop (`a_thr_chk`, emitted by the
  coder only with `thread=true`) and at each call (`a_call`), plus a
  deferred `pthread_cancel` with a cleanup handler; cancel off at the
  end and in the runtime's own sections; the end of the program asks the
  running threads to stop and gives them 200 ms (`GRACE_MS`); one still
  running is stuck in C: the values of the program are then left to the
  system, and only the environments quit. Tested: an endless loop, a
  deep recursion, C blocked in `sleep`, C stuck in a loop; 300 aborts
  with cancels under ASAN. TSan reports races only on the path of
  `pthread_cancel` (a known limitation of TSan, which loses the locks
  when a cancel unwinds; the report says a write under MX was made with
  no lock); Helgrind, which models cancel, reports none there.
- Found while preparing step 4 (#11, to the author): a value pinned to
  a block is finalized when the block ends (`clr_deep` empties a table),
  whoever still refers to it. With #5.1 an abort does not wait for the
  thread, so a frozen value made at run time and passed by `&` can be
  emptied while the thread still reads it: #3f.1 ("the thread holds it")
  does not hold for pinned values. Interim in step 4: `&` takes only
  values that no block finalizes (frozen literals, library tables,
  values owned by the runtime).
- Steps 4 and 5 done together (the signs): `&x` takes a frozen value
  (or a static one) with no copy; `*x` a flat copy made by the program
  and handed over (its objects get the mark of the thread; the values of
  the program that it holds are kept by the program, `keep`); the result
  by the sign on the last expression (`*e` parses there; `&e` or a frozen
  constructor): `&` frozen (the same value if of the program), `*` with
  everything inside (adopted by the program, which counts the values of
  the program that the thread's objects hold), a frozen value of the
  program as a mutable copy; no sign, static. Interim for #11: `&x`
  refuses a value pinned to a block. By the session, to be confirmed: a
  `*` that starts a line is not a product, as `&` (atmos-const#11b), so
  that `*e` may start the last line; this changes the language outside
  threads (a product continued on a line that starts with `*` is now an
  error). `make test` green; TSan clean on copies and adoptions.
- Step 6 done: a `pin` in a thread is a compile error; a pin or a
  `set :out` in a function that a thread calls, a run-time error;
  `to.tag` is refused (and `to` is open, so the compiler refuses it in a
  thread already). Tags across threads: the intern table under a mutex,
  a tag never released (its own reference); the registry of tags with a
  fixed capacity of 65536 in thread builds (it never moves; more is an
  error), written under a recursive mutex, the index of a tag published
  last (release / acquire). TSan clean with `type()` in threads.
  `make test` and `make test-cfgs` green.
- Step 8 done (before step 7, which is larger): `thread=[kill=<ms>]`:
  the program defines `atm_thr_kill_ms`; a watchdog thread sends a
  signal to a thread asked to stop that long ago, whose handler makes
  the cancel asynchronous; after a kill nothing of the thread is
  released (the allocator may be locked). The C API, names by the
  session, to be confirmed: `atm_thread_stopped()`,
  `atm_thread_protect()`, `atm_thread_unprotect()` (nested); no-ops in a
  program with no threads.
- Measured 2026-12-11 (step 9, part): a program with no thread, built
  with `thread=true` against the default build. Instructions
  (callgrind): binary trees +5.0%, strings and tables +3.4%, a loop with
  a call +12.9%. Time (best of 5): -2%, +5%, +6%. The cost is the
  thread-local state, the test of the foreign header in a_inc / a_dec /
  a_name, and the checkpoints at loops and calls; only for programs
  that ask for threads.
- #12, decided by the author 2026-12-12 ("A. não roda no cancel"): a
  `defer` of a thread does not run when a cancel stops it in C (nor on
  a kill). To fix (the session): on an abort by the flag, the body of a
  `defer` runs, but each call and loop in it sees the flag and leaves at
  once; the checkpoints must be off while a `defer` runs.
- 2026-12-12, asked by the author ("faça a redução e corrija o defer na
  marca"): the checkpoints only in code that a thread may run (the
  function of a thread, a function inside it, a function frozen for a
  thread, `tclosed`, or inside one): at each step of a loop and at the
  entry of such a function (no longer in `a_call`); a task never runs
  in a thread. A `defer` runs to its end in a thread aborted by its flag
  (`a_thr_defer`, the checkpoints off inside it). Instructions, a
  program with no thread, built with `thread=true`: binary trees +5.2%,
  strings +3.1%, a loop calling a frozen function +11.4% (was +12.9%),
  calling a function that no thread reaches +10.3%: the checkpoints are
  about 1%; the rest is the thread-local state and the test of the
  foreign header in a_inc / a_dec.
- #11 (2026-12-12): the author chose "1" (a general rule: a frozen value
  pinned to a block is not emptied at its end, its counts release it).
  Implemented, then reverted before any commit: it changes what a
  program with no thread sees. A pinned value can be reached after its
  block (dead values, atmos-slices#11g; case dead-01: a frozen function
  read from the `pub` of a task stays `:function` instead of
  `:dead.function`). Put to the author again: (1) defer only while a
  thread holds the value (recommended), (2) the general rule anyway,
  (3) keep the refusal.
- #11, decided by the author 2026-12-12 ("#11 sim, morto sem esvaziar e
  anotar na documentação"): at the end of its block, a frozen value is
  dead (the program sees `:dead.*`, as before; dead-01 unchanged) but
  not emptied: its contents go with its last reference. The values that
  it holds in its block die with it, also not emptied. In a thread, a
  value of the program is never dead (`a_is_fin`, `a_is_dead_i` skip a
  foreign object), so the thread does not read the mark that the
  program writes. `&x` takes a frozen value pinned to a block (the
  interim refusal is gone). Manual: frozen values, and threads. TSan
  clean on 30 block ends during reads of the thread.
- Confirmed by the author 2026-12-12 ("confirmo os dois"): a `*` that
  starts a line is unary, as `&`; the C API names `atm_thread_stopped`,
  `atm_thread_protect`, `atm_thread_unprotect`. Go for step 7.
- Step 7, first version (2026-12-12): `share e`, `lock s {...}`,
  `unshare s`, `*e` inside a lock, `&s` to a thread. A box: a native
  (kind "shared") with a mutex; its objects hold its mark in `clin`
  (A_SHR_BOX | id) and are pinned at depth 0 for the pin (owned by the
  runtime), so that the pin never names them (it would overwrite the
  mark) nor retires them. A thread in the lock of a box counts its
  objects (`a_thr_box`); the program counts them inside its lock. Tags
  are no longer counted in thread builds (A_COUNTED). The program awaits
  a mutex that a thread holds (the unlock of the thread notes the box,
  the loop emits its handle to the whole program); a thread blocks, with
  cancel off. P1 (option a): `a_setindex_x` refuses a value of a box
  into a table of outside, and a value of outside (not a copy `*e`) into
  the box; the compiler checks an assignment inside a lock to a variable
  from outside it; the value of a lock is static or `*e`. Not yet: the
  audit under --debug; `emit s`, `await s` (later, #3e.1).
  By the session, to be confirmed: `share`, `unshare`, `lock` are
  keywords only in a program with threads; `unshare s` closes the box
  and leaves `s` as it is (a `pin` cannot be assigned nil), and a lock
  of a closed box is an error; `share x` takes a variable (`var`), left
  with nil; a frozen value inside `share e` is copied into the box.
  `a_join_key` is per thread (a defer in a lock of a thread saves it).
  TSan clean on the program and two threads in one box.
- The author 2026-12-12 ("Deveria ser reservado sempre"): `share`,
  `unshare` and `lock` are keywords in every program; without
  `thread=true` they are a compile error that names the option. The
  list of keywords of the manual has them (and `thread`, missing).
- Asked to atmos-pin (the author: "Pq unpin não aceita nil? Pergunte a
  atmos-pin"): why `set s = nil` is refused on a `pin`, while `unpin s`
  leaves it with nil; whether `unshare s` may leave a `pin` with nil as
  `unpin` does. Waiting for the answer.
- The author 2026-12-12 ("Se o unpin consegue, pq não o unshare?"):
  `unshare s` takes the box out of `s` by the path of `unpin s`
  (`a_unpin_var`, which writes nil in the slot directly; `set s = nil` is
  refused on a `pin` by the rule of pins, not by the runtime). So `s` is a
  `pin`, is left with nil, and the box has no other reference; the errors
  say "unshare". Tests thread-45..47. The question to atmos-pin is moot.
- atmos-pin answered (2026-12-12): the refusal of `set` comes from the
  immutability of a `pin`; `unpin` is a move with the check of a single
  reference; `unshare` over `unpin` is right; it warned of references
  that the threads might keep. Found one: the loop holds the handle while
  it emits the end of a hold, and `unshare` runs inside that emit; that
  reference (`a_shr_emitting`) does not count. Test thread-48.
- The author 2026-12-12 ("1"): `share x` takes a `var` (by `set x = nil`)
  or a `pin` (as `unpin x`: nil, single reference; symmetric with
  `unshare`); a `val` is an error that points to xval.copy. Tests
  thread-49..51.
- The author 2026-12-12 ("o unpin nao deveria ser explicito?" / "ok"):
  a `pin` gives its value to `share` only by `share unpin t`, the general
  rule of pins (atmos-pin#39); `share t` of a `pin` is an error that
  points to it. `unshare s` stays implicit (it is itself the taking).
  Tests thread-49..52.
- The author 2026-12-12 ("Cópia precisa ser explícita"): a frozen value
  inside `share e` (a literal string included) is an error; the copy is
  explicit (`*"..."`, `data.copy(e)`). Frozen string keys stay as they
  are (no copy, immutable). Messages said xval.copy: the module is
  `data` (data.copy). Tests thread-44, 53, 54.
- The author 2026-12-12 (#10): keep `share`/`unshare` for now (other
  names considered: protect, monitor, guard).
- Step 7, audit (decided 2026-12-11): under --debug (syms or asan) the
  generated code sets `atm_shr_audit`; at the exit of each lock the
  runtime walks the box and checks that each object has as many
  references as the box gives it; one more aborts with "AUDIT". It found
  two gaps of P1:
  1. stores of the runtime: `t ++ s.l` put an object of the box in a
     table of the program (a_tab_set, no check). Fixed: while a lock is
     held (`a_shr_held`, TLS), a_tab_set notes a value of a box that
     leaves it, or a mutable one that enters it; the error comes at the
     exit of the lock with the line of the store. Test thread-55.
  2. a function declared outside the lock and called inside it: its
     `set g = x` to an outer variable has no check (the compiler checks
     only what is written inside the lock); `emit`/`spawn` in such a
     function too. Open: asked the author.
- The author 2026-12-12 ("lock com lista igual à thread", syntax
  `lock s (...) {}`): the body of a lock is a function (proto thread=2)
  with the rules of the body of a thread: only `s` (the value of the box)
  and the names of its list, signs as in a thread (`*x` copies into the
  box, by $lock_call), frozen functions only (thread_all), no pin. Gap 2
  (a function that stores in an outer variable) is now a compile error;
  `emit` while a lock is held is a runtime error (a frozen function may
  emit; found by the audit). Functions inside a lock are allowed. `()` is
  required, as in `thread () {}`. The compile checks of P1 on `set` to
  outer variables (E_SET shr, a_shr_out, Var.locks) are gone (dead).
  The a_tab_set check stays as a net. Tests thread-56..58; the others
  moved to `lock s () {`.
- Step 7, tests: thread-59, an abort of a thread that holds `&s` and
  locks it in a loop; then `unshare` (100 runs clean under ASAN). TSan
  clean on thread-38 (contention, lock s (i)) and thread-59, with the
  new $lock_call path. Step 7 is done.
- Step 9, measurements (2026-12-12, after step 7). A program with no
  thread, built with `thread=true` against the default build,
  instructions (callgrind): binary trees +8.4% (+6.9% without the check
  of a_tab_set, which costs 1.4%), tables +5.1% (1.1% of it the check),
  a loop calling a function +11.7%, a small program +7.4%. Parallel: a
  loop of arithmetic, 4 times, 0.88 s sequential, 0.46 s in 4 threads
  (1.9x); this container gives about 2 cores (4 pthreads in C: 2.0x).
- The author asked "Quase todos?" (which leaks the list does not stop).
  Probed: `throw(s.best)` inside a lock took the value out by the
  exception (the audit found it; the check of a_tab_set does not see
  it). Fixed in $lock_call: an error whose values hold a value of the
  box (also inside tables of outside) becomes "invalid lock : ...".
  Test thread-60. Paths now closed: names (the list, compile), functions
  (frozen, compile), the value of the lock ($lock_out), emit (runtime),
  throw ($lock_call). Left to the check of a_tab_set only: a native that
  keeps a value in its C state.
- The author 2026-12-13 ("só sob --debug"): the check of a_tab_set is
  compiled only in the library of --debug=asan (-DATM_DEBUG in the
  Makefile for the -asan variants); a test of a flag at run time cost
  the same 1.4%. The audit stays under --debug=syms or asan. Binary
  trees with `thread=true`, no thread: +6.9% again.
- Review asked by the author 2026-12-13 (sound? minimal? minimal runtime
  checks?), the session reading all of thread.c and the hooks, and an
  agent probing with adversarial programs. Fixed while reading:
  1. a lost wake of the lock: the program set `contended` after its
     failed try; a thread that released the mutex in between noted
     nothing, and the task awaited for ever (the program ended in
     silence; 3 of 6 runs of 30000 rounds). Now it says that it waits
     before the try. Test thread-61.
  2. an error at the start of a thread (a `*x` that cannot be copied, a
     closed box) after a `&s`: the hold of `s` was never released, and
     `unshare s` awaited for ever. Test thread-62.
  3. an `emit` in a thread was ignored in silence: now an error. Test
     thread-63.
- Review 2026-12-13: the report is `.claude/plans/261213-threads-review.md`.
  Not sound yet: A (state of the runtime shared with a thread: a_ndrop,
  the clauses of to.string, the caches of tag texts and literals), B (the
  ways out of a lock other than its value: throw of a slice/closure/
  iterator, escape). Minimality M1..M8 and the table of runtime checks
  there. The branch is NOT ready; nothing said to `atmos`.
- Review, fixes (2026-12-13), each with its reproducer as a test:
  - B, decided by the author ("só estáticos e strings, o resto dá erro"):
    one gate in $lock_call for every way out that is not the value: the
    values of the pending exit (throw, escape) are static, or strings not
    of the box. No walk. Tests thread-60, 65.
  - A1: `a_ndrop`, `DROPS` thread-local. Test thread-64.
  - A3: the text of a tag made by a thread is the program's (no mark);
    the table of a literal site: only the program fills the cache, and
    says so with an atomic; a thread that comes before builds its own
    (not a literal of the site, released as any table). Two writes of
    `frozen = 1` on strings already frozen are gone (TSan). Test
    thread-66; TSan clean.
  - C2: the program keeps `contended` when another of its tasks set it;
    the thread clears it when it notes.
  - C4: a box empties its tables when it goes (a cycle). Test thread-67.
  - M3: `share` in a thread is an error. Test thread-68.
  - M1 NOT done: `lock=:native` is the option of #3g.a (a native literal
    inside a lock in a thread is a compile error without it), whose rule
    was never implemented. To ask: implement the rule, or drop both.
  Open from the review: A2 (the clauses of to.string from C), A4, the
  inventory of the globals, M1, M2, M4, M7, C6. The author: the symmetry
  of `&` and `*` (`&` exists without threads, so some asymmetry is
  expected) goes to the end of the discussion.
- A2 of the review, the author 2026-12-13: no special treatment, no
  behaviour by context. The inconsistencies (they exist with no thread):
  (1) `string` is called frozen and holds `format`, which reaches the open
  `to.string`; (2) `raw.to.string` is not raw for the elements of a table;
  (3) frozen for a native is trust in its name (`builtin_konst`: all but
  five). Direction accepted ("sim, segue pela proposta, mas ainda precisa
  discutir"): each name has one kind. `print` is open: a function that
  calls it is not frozen, anywhere ("Print é aberta, não pode ser chamada
  de congelada"). His names for the format: `to.stringf` (open) and
  `raw.to.stringf` (raw). Measured: with `print` not a constant, the
  tests of the repository lose one case (thread-35, a print in a thread;
  cases 824/825, golden 443, guide 14); `string.format` is in 10 test
  files. To settle, one at a time: what becomes of `string.format`; how
  a thread prints; the audit of every native; then to `atmos` (it
  changes atmos-oo#13 and the libraries).
- The author 2026-12-13, the open conversions, decided:
  - `string.format` is removed ("1. Remove"); `to.stringf` (open, the
    clauses apply) and `raw.to.stringf` (raw) take its place.
  - `raw.print` is included ("sim, inclui raw.print"): every open
    function has its raw form in `raw`.
  - `print` is open: not a constant of the runtime; a function that
    calls it is not frozen.
  - `raw.to.string` is raw also for the elements of a table.
  Next: tell `atmos` (it changes atmos-oo#13 and the libraries; the ports
  use `string.format`); the audit of every native (frozen in fact?).
- `atmos` answered 2026-12-13 (it reports the author: "Sim"): atmos-libs
  implements the four decisions of the open conversions on its own branch
  from main (`print-open`), merged on its own; `threads` rebases after.
  atmos-lang measures the ports before that merge. This session keeps
  the audit of the natives; details for atmos-libs go through `atmos`.
  Then on `threads`: no fix of A2 here; after the rebase, thread-35 moves
  to `raw.print`, and a test that `print` in a thread is a compile error.
- Inventory of the globals and of the natives (an agent, by the symbol
  tables of the runtime; the report is `261213-threads-inventory.md`),
  2026-12-13. Confirmed by the session and fixed, each with a test or a
  TSan run of its reproducer:
  - U1: `spawn` of a task declared in a thread, `tasks()`: the whole task
    machinery ran on the thread. Guards at the entries (a_spawn*,
    a_tasks), before any state is touched; also inside a lock.
    thread-69.
  - U2: `a_blk_xfer` (a block with a captured variable) wrote XFER_*:
    a thread returns at once (no pin).
  - U3: `a_hold` on a box used ADOPT_*: `a_chk_tab` is now the one gate
    of a table that receives a dynamic value: the rule of the box there
    (so also for the natives: `vector.insert` stored in a box with no
    check, thread-71), no pin for a box nor for a thread. The check left
    `a_setindex_x` (no test at all for a static value).
  - U4: a standard module built at its first `import`, maybe by a
    thread: with threads, all are built at the start. thread-72.
  - U5: a global declared after the thread (a function declared ahead,
    or what it reaches) read while the program sets it: compile error,
    "'g' is declared after the thread", through the functions that the
    thread calls. Conservative (by the text). thread-70. TO CONFIRM with
    the author.
  - U6: the cache of `a_typename`: a thread uses a buffer of its own.
  - U7: `a_free` tests the thread before `a_nrets`.
  - U8: `unpin` in a thread is an error. thread-69.
  - `s->closed` read under MX.
  Left: U9 (`WAKE`, `PIPE` of envs.c, read by a thread at an unlock);
  the header of a frozen value that the program still names (`ceil`,
  `clin` written by `a_ceil` while a thread reads `clin`: benign in
  value, a race in form); `os.exit` and the fatal `exit(1)` in a thread;
  `atm_step_*`/`atm_emit*` if C called by a thread calls them; A2 (the
  open conversions, with atmos-libs).
- U5, the author 2026-12-13: wants a rule that works with or without
  threads ("prefiro uma regra que funcione com ou sem threads"). Today a
  top-level `func f` is a constant declared ahead and set when its line
  runs (nil before: `a()` before `func b` that `a` calls is a runtime
  error). Proposed, rule U: code that runs at a position of the file
  reaches only globals declared before that position, also through the
  functions that it refers to (the body of a function bound to a global
  name is checked where the name is referred to by code that runs; an
  anonymous function, a spawn block, a thread count where they are
  written). It turns the runtime "got nil" into a compile error, keeps
  mutual recursion, and a thread needs no rule of its own (the rule of
  U5 goes). Conservative for code written before the definitions that
  runs after them (`spawn { await 1s ; h() }` above `func h`).
  Measured ("meça primeiro o impacto nos testes"): a prototype that only
  counts (`261213-reach-prototype.patch`, env ATMOS_REACH=1, lines
  "REACH:" on stderr; not in the branch): cases 658 programs that
  compile (of 829; the rest are tests of compile errors), golden 438 of
  443, guide 14: none is flagged. The ports are to be measured by
  atmos-lang with the patch.
- The author 2026-12-13 ("sim, leva à atmos com o patch"): rule U sent
  to `atmos`, with the patch, for atmos-lang to measure the ports. If
  they pass, it is implemented on `threads` in place of the rule of
  threads only. Waiting.
- `atmos` 2026-12-13: rule U on the ports (atmos-lang, 45 of 48
  programs): no real finding, after two fixes of the prototype, to keep
  in the implementation: (1) a `func` at the top of an IMPORTED module
  is deferred too: `(PROTO==PROTO_MAIN || PROTO->module)` in the three
  defer conditions; (2) the body of a clause (`var func f (v :T) {...}`)
  runs when called, not where it is written: deferred (repro: `var func
  to.string (v :V) { h(v) }` / `func h (v) { "V" }` / `print(:V [])`).
  The branch for U: `atmos` asks the author; hold.
  Two findings about `threads` itself, from the ports:
  (a) `share` is a keyword: pico-1oom game/game_tech.atm:230 has
      `func share (...)`, which stops compiling.
  (b) a line that starts with `*` and continues a product (env-pico
      exs/storm/physics.atm:81, `* (1 - ...)`): on `threads` a `*` that
      starts a line is unary (decided 2026-12-11 with the author, for the
      result `*e` of a thread), so it is "invalid '*'"; main reads a
      product. To decide.
- The author 2026-12-13 ("remove a opção lock=:native e a regra"): the
  option `atm.thread.lock` and the rule of #3g.a (never implemented) are
  gone: the rule saw only a native literal written in the lock, not a
  function that holds one, nor a native that blocks. `lock` is now an
  unknown field of `atm.thread` (tst/cli). M1 of the review is done.
- `atmos` 2026-12-13 (it reports the author: "sim, branch próprio para a
  regra U"): rule U implemented on the new branch `reach` from main
  (worktree /home/user/lang-reach), commit d9b5bf37, pushed, not merged;
  plan in `.claude/plans/TODO-reach.md` there; tests reach-01..11;
  `make test` (ASAN) and `make test-cfgs` (48) green; reported to
  `atmos` for atmos-lang to measure the ports again. `threads` rebases
  on it later and drops "declared after the thread" (thread-70 moves to
  the message of the rule).
- The author 2026-12-13: the `*` that starts a line (finding (b) of the
  ports) is decided together with the discussion of the symmetry of `&`
  and `*`, at the end. Until then `threads` keeps it unary everywhere
  (env-pico exs/storm/physics.atm:81 does not compile on it).
- The author 2026-12-13 ("1"): `share`, `unshare` and `lock` stay
  keywords in every program; pico-1oom renames its `func share`
  (game/game_tech.atm:230). Told to `atmos`.
- `reach`: rebased on main 00a6fd28 (print-open, debug-on, mig-stringf
  are in), gate green (cases 771, golden 443, guide 15, cli 59, cfgs
  48), pushed with the force authorized by the author ("autorizo o push
  forçado da reach"), head 225ebfe5; reported to `atmos`; atmos-lang
  merges. Then `threads` rebases on main.
- M4 of the review, the author 2026-12-13 ("2"): a lock blocks for its
  mutex in the program too (it changes #3g.2, where the program awaited
  it). `$lock(h)` in place of the loop of `$lock_try` and `await`; gone:
  `contended`, the note of a release by a thread, its wake of the loop
  (the two lost wakes came from there). A lock needs no task, and may be
  in a function. The program stops for the time of a lock of a thread; a
  thread stuck in C inside a lock holds the program. NOTES, the emit of
  the handle and `a_shr_emitting` stay only for `unshare`, which awaits
  the threads. A lock inside a lock is also a runtime error ($lock).
  Test thread-73; TSan clean on thread-38, 59, 61, 73.
- 2026-12-13: main merged into `threads` (a merge, no rewrite of the
  history; main 5264503d has rule U, print-open, debug-on, mig-stringf).
  The rule of threads only ("declared after the thread") is gone: rule U
  covers it (thread-70 has its message). `print` is open on main: a
  thread uses `raw.print` (thread-35), and `print` in a thread, or in a
  function that it calls, is a compile error (thread-74): A2 of the
  review is closed by print-open. main's `&[...]` takes only literals:
  thread-21 and 36 use `&(e)`. `OPT_DEBUG` is main's `--debug=on`
  (`_G.DEBUG`); the audit of the locks is `OPT_AUDIT` (on, syms, asan).
- `&` and `*`, the author 2026-12-13: direction A. Decided: `*` is always
  a deep copy; the same with or without threads; `*` is always a prefix
  (also at the start of a line, as `&`); the copy takes parentheses,
  `*(e)`, symmetric to `&(e)` for the freeze. He asks what stays
  questionable after that: listed to him (the meaning of `*e` with no
  parentheses; the lists; the result of a thread, a move today; what is
  made inside a lock; `data.copy`; the ports with a product at the start
  of a line; the details of the copy). One at a time.
- `&`/`*`, the author 2026-12-13 ("1"): `*e` with no parentheses is the
  move: the same value, no copy, mutable and with one reference; its
  place is left empty. The pair of `&e` (the same value, checked frozen).
  So: `&[..]`/`*".."` literals; `&(e)` freezes, `*(e)` copies (deep);
  `&e` shares, `*e` moves. To settle next: the lists; the relation of the
  move with `unpin x` and with `share x`, which already leave a place
  with nil.
- `&`/`*`, the author 2026-12-13, restart ("Vamos recomeçar"): two new
  keywords; `&` only for the static form (the literal) and the check,
  with or without parentheses. The earlier answers of this discussion
  (direction A, `*(e)` the copy, `*e` the move) are superseded. To
  confirm with him: which two keywords (the session reads: the freeze in
  place and the deep copy), what `*` keeps, how the move is written.
- `&`/`*`, the author 2026-12-14: "precisamos desses todos": freeze,
  unfreeze (by symmetry), copy, move, share; and the "constructor" `&`.
  The session's organization, to confirm: four of the five (freeze,
  unfreeze, move, share, and unshare with it) need the same check (the
  tree is held only by its place) and act on a place: one form, a keyword
  and a place, as `share x` and `unpin x` today; copy acts on a value
  only: the function `data.copy`. `&` and `*` stay the constructors
  (`&[...]`, `*"..."`), and `&e` the check. Then `*` is never a move: a
  `*` that starts a line is a prefix only before a string.
- The author 2026-12-14: a new session `atmos-data`
  (session_011eECofqxS2tt9iS1FKR8cK, from `threads`, pushes to the branch
  `data`) writes the picture of the operations on data: every pair
  (pin/unpin, freeze/unfreeze, share/unshare, copy, move, the `&`
  constructor), its meaning, whether it must be syntax, whether it needs
  an exclusive tree, its effect, what it touches inside, a minimal
  example, whether it exists only because of threads, and the properties
  of the data in the end; document `.claude/plans/261214-data-ops.md`
  there. The discussion of `&`/`*` continues there; on `threads` nothing
  of it is implemented until it is decided.
- `atmos-data` 2026-12-14 (its message; the record is on the branch
  `data`, `.claude/plans/TODO-data.md` data#1..#18 and section 6 of
  `261214-data-ops.md`): the discussion with the author is closed there,
  nothing implemented. What touches `threads`: the sign `*` goes
  completely (no `*"..."`, no `*t` / `*e` at the borders; `*` is only the
  product); `move x` is a keyword (list and last expression of a thread
  and of a lock); what is made inside a lock is the shared value's;
  `await unshare s` is required; `thread` needs no `await`; `&x` in a
  list takes a constant or a frozen value; three states of mutability
  (mutable; frozen by the functions `data.freeze` / `data.unfreeze`;
  constant, born by `&[...]` with its entries checked; the freeze
  `&(e)` goes); a closure that captures only `val`s with a known
  constant is a frozen function. It asks the author who implements and
  where. On `threads`: wait for that answer; read the record on `data`
  before any change.
- The small items of the inventory, asked by the author 2026-12-14
  ("faça os itens menores do inventário agora"):
  - `os.exit` in a thread is an error (it ended the process under the
    program). Test thread-75.
  - U9: a thread reads `WAKE` and the pipe of envs.c (to wake the loop
    at its end) only after the loop set them (an atomic `WAKE_OK`); a
    wake before it is not needed, the loop looks at the threads before
    its first wait.
  - the header of a frozen value: `clin`, which the program writes (the
    line of a name, `a_ceil`; the adoption) and a thread reads (its test
    of a foreign header, `A_SHR_IS`), goes by a relaxed atomic on both
    sides (`A_CLIN`, `A_CLIN_SET`; the same instruction). `a_born`
    returns at once in a thread (it read the depth of a value of the
    program). TSan clean on the reproducer R1.
  - `a_tagof` of a native of the program does not write its tag from a
    thread.
  Left, known and small: the fatal `exit(1)` paths of the runtime from a
  thread (stack overflow, too many tags); the mark of a box wraps after
  16M boxes; C called by a thread must not call `atm_emit*`/`atm_step_*`
  (to say in the manual of the C API).
- `atmos` 2026-12-14 (it reports the author: "sim, confirma a
  distribuição"; source: branch `data`, section 6 of
  `261214-data-ops.md`, TODO-data.md data#1..#19). atmos-lang implements
  the part of main on its own branch (three states with `data.freeze` /
  `data.unfreeze`; `&[...]` checks constants; `&e` only checks; `&(e)`
  goes; frozen closures over constant `val`s; the sign `*` goes). The
  part of `threads`, after that branch is on main and merged here:
  1. the keyword `move x`: in the list and on the last expression of a
     thread and of a lock; an exclusive tree on the way in; the place is
     left with nil; no `*t` / `*e` at the borders (a copy is `val c =
     data.copy(t)` then `move c`);
  2. `&x` in a list takes a constant or a frozen value;
  3. what is made inside a lock is the shared value's (the mark at the
     allocation); out: static, or `move e` (`move s.best` empties the
     field, `move data.copy(s.best)` gives a copy);
  4. `await unshare s` is required;
  5. `thread () {...}` needs no `await`.
  What does not depend on main may be prepared now; no merge.
- 2026-12-14, done on `threads` (items 1, 3, 4 above; 2 and the end of
  `*"..."` wait for main; 5 already held):
  - `move` is a keyword (lexer); `move x` in a list and `move e` as the
    last expression of a thread and of a lock (parser, `uno.shr` 3 and
    4); anywhere else it is a compile error; in a list the variable is a
    `var` (resolver). The runtime sign stays `*` in the names string.
  - Runtime: one walk, `tree_chk` (exclusive tree; frozen leaves pass by
    reference for a thread, and are an error for a box), replaces
    `copy_in`, `copy_flat`, `copy_deep`, `share_chk`, `a_shr_in`.
    `a_move_var` / `a_move_idx` empty the place. A moved argument takes
    the reference of the call with it (TSan found the program and the
    thread on the same count, thread-76).
  - What is made inside a lock is the box's (`A_THR_NEW` marks it at the
    allocation, in the program and in a thread); it leaves by a static
    value or `move e`; by a throw or an escape, only static values and
    strings not held by the box.
  - `await unshare s`; a bare `unshare` is a compile error.
  - Tests: 26 rewritten (no `*t`, `*e`, bare `unshare`), thread-76..80
    new. Manual updated.
  To ask the author: (a) a string literal stored in a box inside a lock
  is refused (a box holds nothing of outside), so it is
  `data.copy("ana")`; (b) a `move x` whose tree check fails has already
  left `x` with nil.
- The author, 2026-12-14, on (a): "1". A string literal stored in a box
  inside a lock stays an error; it is `data.copy("ana")`. One rule, no
  exception for a literal.
- The author, 2026-12-14, on (b): "1". A `move` checks its tree in the
  place, and only then leaves it with nil (`a_move_var`, `a_move_idx`
  take the kind of border; the result of a thread is checked by
  `res_of`, its places end with it).
- 2026-12-14: main 15a2b867 (the main part of the data design) merged
  into `threads`. Conflicts: manual, std.c, tab.c. Migrated: `&(e)` to
  `data.freeze` (thread-21, 36), `*"..."` to `data.copy` (thread-55,
  65). `&x` in a list and `&e` as the result of a thread take a constant
  or a frozen value (the result skips the constant check of `&`).
  Found with the lend (thread-81, the map of A*):
  - the reference of a thread to its arguments was released only with
    its handle, so `data.unfreeze` right after the threads failed: it is
    released when the result is delivered (`args_free`);
  - a thread could unfreeze a value of the program (its call holds no
    count of a foreign value): `data.freeze` / `data.unfreeze` of a
    foreign value is an error in a thread.
  Full test run pending at the time of this entry.
- 2026-12-14, checks at 2f1a87c8 (the merge of main): `ATMOS_ASAN=1
  make test` (cases 854, golden 443, cli 72, no failure); `make
  test-cfgs`, 96 configurations; TSan, 0 warnings on thread-19, 36, 38,
  59, 73, 76, 79, 81. Left (section 7 of `261214-data-ops.md`): one walk
  for the exclusive tree (`tree_chk` here, `exclusive_chk` of main); a
  frozen closure that a thread still runs after the block of its
  captures ended; rewrite `261211-threads-design.md`.
- 2026-12-14, after the report of atmos-lang (relayed by `atmos`): main
  6de11851 merged in (no conflict); thread-81 made deterministic (the
  results are printed after the par); the frozen values kept for a
  moved tree are released at the delivery too (`args_free`), tested in
  thread-81; comment of `AFunc.closed`. Checks at 26a26a5a: ASAN `make
  test` (cases 855, no failure), `make test-cfgs` 96, TSan 0 warnings on
  8 tests. Ports (atmos-lang): 9 of 48 programs use `move` as an
  identifier, in 5 files; a rename gives 48/48.
- The author, 2026-12-14, to "authorize the merge of `threads` into
  `main`" (head f04c2fde, gate green at 26a26a5a): "Sim". atmos-lang
  merges; this session does not.
- 2026-12-14, branch `walk` from main 5a8d77d9 (after the merge of
  `threads`, 75bc29a1): one walk for the exclusive tree, `a_tree_chk` in
  tab.c, with a mode (`A_TREE_FREEZE`, `A_TREE_UNFREEZE`, `A_TREE_LEND`
  for `move` into a thread, `A_TREE_OWN` for `share` and the moves of a
  box). It replaces `exclusive_chk` (tab.c) and the body of `tree_chk`
  (thread.c, now a wrapper that collects the parts). The messages of
  move and share take the form of those of freeze ("shared table at @1",
  "constant bytes at @name (a copy is data.copy)"); thread-23, 53, 54
  regenerated. A move now also refuses a dead value (`a_is_fin`), as
  freeze did. Checks: ASAN `make test` (cases 855), `make test-cfgs` 96,
  TSan 0 on thread-19, 38, 76, 79, 81.
- 2026-12-14, pico-astar (env-pico branch `astar`, ac1bff3, exs/astar/):
  A* with threads on a frozen map, checked on main. Its points: (1) the
  list takes only names, so `val from = a.at` before the thread; a
  binding in the list (`thread (&map, from=a.at)`) is a question for the
  author; (2) the message "'astar' is not frozen" for a module imported
  with no `&`: now "is not a constant (expected a 'val' of '&[...]',
  '&import ...' or a frozen function)", on `walk` 7856bc20; (3) `until
  c, false` gives `false || c`, not a thread matter (to `atmos`).
- The author, 2026-12-14, on a binding in the list of a thread
  (`thread (&map, from=a.at)`), asked by pico-astar: "1". The list
  takes only names, as the list of a lock; a value is declared before
  the thread.
- The author, 2026-12-14, on several values from a thread (asked by
  pico-astar: `return(7, 8)` dropped the 8 silently): "1". A thread
  gives one value; more is an error ("expected one result : got 2
  (several go as 'move [a, b]')"). Branch `multi`, test thread-82.
- The author, 2026-12-14, on math.random in threads (asked by
  pico-astar: each thread started from the fixed default seed, so two
  threads drew the same numbers): "1". The program draws a seed from its
  own state when it starts a thread (`atm_rng_fork`), and the thread
  starts from it (`atm_rng_set`). Starting a thread consumes one number
  of the program. Branch `rng`, test thread-83.
- The author, 2026-12-14, to "Autoriza o merge da `rng` na main da
  linguagem?" (head 89625d46): "Sim". atmos-lang merges.
- The author, 2026-12-19, on signalling (#3e.1, #3j, #3k.1, #3l):
  "monitor com uma condição. Mas pode ser emit em vez de notify". The
  shared value is a monitor with one condition: `lock await s (...) {
  ... }` waits for an `emit s` and wakes inside the lock; `emit s` is
  written inside a `lock` of `s` (the one emit allowed in a lock); the
  same in the program (the task suspends) and in a thread (it blocks on
  a condition variable). To implement on branch `monitor`; the names
  (#10: share/unshare, monitor, protect, guard, sync) come first.
- The author, 2026-12-19, on the names (#10): "1": `monitor` /
  `unmonitor` (`pin s = monitor [n=0]`, `await unmonitor s`), replacing
  `share` / `unshare`; `lock` stays.
- The author, 2026-12-19: "1": `unmonitor s` with no `await`: it takes
  the mutex, closes the monitor and gives the value at once; a later
  `lock s` in a thread that still holds it is an error, and who waits in
  an `await lock s` wakes with it. The program never waits for a thread.
  (It replaces data#17 for unshare.)
- The author, 2026-12-19: "1": the condition of the wait is a filter,
  as in an await of an event: `await lock s (...) -> filter \{ cond }
  { ... }`. The filter runs inside the lock (the rules of its body);
  false releases the lock and sleeps until an `emit s`. With no filter,
  it waits for the next `emit s`. No counting. Sugar: to discuss.
- 2026-12-19, implemented on branch `monitor` (the decisions above):
  - keywords `monitor` / `unmonitor` replace `share` / `unshare`
    (lexer, parser, resolver, messages: "invalid monitor", "closed
    monitor", "a value enters a monitor by 'move'"); the keyword list
    of the manual adds `move`;
  - `unmonitor s` takes the mutex, closes the monitor and gives its
    value at once; another reference to the handle may stay (who waits
    holds one); a later lock or wait is "invalid lock : closed monitor";
    `await unmonitor` is an error;
  - `emit s` in a lock of `s` ($lock_emit): broadcasts the condition of
    the monitor (threads) and notes it for the loop, which emits the
    handle (the program);
  - `await lock s (...) -> filter \{ c } { ... }` ($lock_cond): the
    filter runs inside the lock with the names of the list that are not
    moved; in the program, false releases the mutex and the task awaits
    the handle, then tests again; in a thread (written in its block),
    it sleeps on the condition (timed, to see an abort); with no filter
    it waits for the next emit;
  - tests thread-84..88; thread-47, 48, 78 rewritten.
  Checks: ATMOS_ASAN=1 make test (cases 1024, no failure), make
  test-cfgs 96, TSan 0 on thread-38, 48, 73, 84..87.
- The author, 2026-12-19: "Sim, autorizo o merge da monitor" (code at
  616941ea). atmos-lang merges.
