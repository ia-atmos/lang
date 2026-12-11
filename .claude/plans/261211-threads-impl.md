# Threads in Atmos: guide for the implementation (2026-12-11)

Written by the session `atmos-threads` for the agent that implements
threads. The design is decided; the way to implement it below is a
proposal of the session, read against the code but **not built and not
tested**. Where the code disagrees with this file, the code wins: say so
to the author instead of bending it.

## 0. Before anything

- **Threads are on hold** (the author, 2026-12-03). This file exists so
  that the work can start when he says so. Do not start on your own.
- The design, with the item that decided each rule:
  `.claude/plans/261211-threads-design.md`. The record of every decision
  and of what was refused: `.claude/plans/TODO-threads.md`. Read both
  first. Do not reopen a decided item; if one cannot be implemented, put
  it to the author as a new item.
- Read `.claude/plans/IDIOMS.md` (on `main`) before writing any Atmos,
  and the manual sections "Pin", "Unpin", "Frozen values", "Bytes",
  "Tasks" (`doc/manual.md`).
- With the author: Portuguese, short, outcome first, tables for
  enumerable facts, no em-dashes. Items are `#N`, never reused; one
  decision at a time, the recommended option first. Documents, code and
  commits in English.
- Branch `threads`, which already exists. On 2026-12-11 `main`
  (c7edae1, which contains `lang-next`) was merged into it: it differs
  from `main` only by the plan files, no code. Work there; keep it up to
  date by merging `origin/main` (no rebase, no force push). Run
  `make test` with `ATMOS_ASAN=1` and `make test-cfgs` before saying
  anything is ready. **Do not merge into `main`**: when the author
  approves, tell the session `atmos-lang`, which measures the ports and
  merges. No pull requests.
- The vocabulary is "frozen" (`atmos-const#17a`). In the code the flag of
  a frozen function is still named `closed` (`AFunc.closed`,
  `Proto.closed`).

## 1. The code as it is

Read at `lang-next` 4c1455d; the names below were found again on `main`
c7edae1, which is ahead of it: check each before relying on it.

| What | Where |
|---|---|
| Header of every object: `rc`, `type`, `pinned`, `ceil`, `depth`, `lin`, `clin`, `tag` | `src/runtime/atmos.h`, `struct AObj` |
| Types: static below `A_STR`; a tag (`A_TAG`) is static for the language but is a counted heap object | `atmos.h`, `AType`, `A_DYN` |
| Counts, not atomic | `a_inc` / `a_dec` in `atmos.h` (test `v.type >= A_TAG`), `a_free` in `val.c` |
| Ceiling of the pin written on named values | `a_name`, `a_unname`, `a_ceil` in `atmos.h` |
| States of `pinned`: 0 unpinned, 4 retired, 5 and 7 transient, `A_FIN` 6, `A_KONST` 8 (frozen literal, one per site, belongs to the program) | `atmos.h` |
| Frozen: `ATab.frozen`, `AStr.frozen`, `AFunc.closed`; `a_is_frozen`, `a_freeze` (`&e`, the check "a tree held by one reference"), `a_freeze_new`, `a_freeze_lib` | `atmos.h`, `tab.c` |
| `unpin`: `a_unpin`, `a_unpin_var`; parser at "unpin x, unpin t.k"; `gen_unpin` | `atmos.h`, `parser.c`, `coder.c` |
| Frozen functions: `closed_all`, `var_konst`, `expr_konst`; a native literal clears it (`p->nat`, comment "atmos-threads#4g") | `src/compiler/resolver.c` |
| Deep copy with cycles (`xval.copy`) | `std.c`, `static AStatus copy (...)` |
| Native box with a finalizer that runs when its pin block ends | `ANat`, `a_nat`, `a_nat_close` in `atmos.h` |
| Global state of the interpreter: `a_stk`, `a_top`, `a_pay`, `a_lin`, `a_depth`, `ERR`, `TRACE_*`, `FQ` (queue of frees), `CALLS` | `val.c` |
| Scheduler state: `a_cur`, `a_trl`, `ROOT`, `TIME`, `CLK_*`, `MAIN`, `RSTK`, `CTX`, `RETS`, `DROPS`... | `task.c` |
| Table of tags | `str.c` (`TAB`), `val.c` (`NTAGS`, `a_tag_parents`) |
| Other statics: `RNG` (`math.random`), `DEEP` | `std.c` |
| The loops: no environment (`run_clock`, `atm_clock_step`, `nanosleep`); environments with `sleep` (`atm_env_loop`); legacy (`run_envs`); a host that calls `atm_emit` itself | `main.c`, `clock.c`, `envs.c` |
| Waking a sleeping loop from another thread: `atm_env_wake()` (a pipe, or the `wake` of the primary). The runtime already uses pthreads here (`bridge`), guarded by `ATM_NO_THREADS` | `envs.c` |
| "Nothing can awake the program" | `atm_alive` in `task.c`, and the loops |
| Options of the build: `atm = [clock, float, integer, pin]` in a `.cfg`, turned into `-DATM_*` and a suffix of `libatmos*.a` | `src/compiler/main.c` (`ATM[]`, `env_opt`), `Makefile` (`CFGS`, `RT_RULES`) |
| `thread` is a reserved word, parsed nowhere useful | `lexer.c`, `parser.c` (`parser_2_suf`) |
| Tests: one `.atm` + `.out` per case, an optional `.cfg` beside it | `tst/cases/` (see `int-i32-01.cfg`: `[ atm=[integer=32] ]`) |

`.claude/plans/261125-threads-runtime.md` has an older inventory of the
global state (paths under `rt/`, strings still interned): use it as a
checklist, not as fact.

## 2. The shape proposed

One idea carries most of it: **the block of a thread is compiled as an
anonymous function** whose parameters are the names of the list. The
compiler already forbids `await`, `spawn`, `emit` and `par` in a function
and already computes whether a function is frozen; the runtime already
runs a function to completion on a value stack. A thread is then "call
this function on another OS thread, with a value stack of its own".

```
val r = thread (&k, *t, n) { <body> ; *acc }
```

compiles, in the task, to about:

```
h = a_thr_start(fn, [k by ref, copy of t, n])   ;; a pinned native handle
await <the end of h>                            ;; an event of the loop
r = a_thr_result(h)                             ;; adopted or the same ref
```

### 2.1 Build option

`atm = [thread=true]`, `[thread=[kill=1000]]`, `[thread=[lock=:native]]`
(#7, #3g.a) become `-DATM_THREAD`, `-DATM_THREAD_KILL=1000`, a compiler
flag for the check of `lock`, a suffix `-thr` of the library, and
`-lpthread`. Everything below is under `#ifdef ATM_THREAD`: a build
without it must be byte-for-byte what it is today. `thread`, `share`,
`unshare`, `lock` in a program built without the option: a compile error
that names the option. On a board, Emscripten or Android: `#error`
(#9.1).

### 2.2 State per thread

`_Thread_local` for what `val.c` keeps per interpreter (`a_stk`, `a_top`,
`a_pay`, `a_pay_n`, `a_lin`, `a_depth`, `ERR`, `TRACE_*`, `FQ`, `CALLS`),
for `a_cur` / `a_trl` (NULL in a thread), `DEEP` and `RNG` in `std.c`.
Add `_Thread_local AThread* a_thr`, NULL in the program. `a_stk` is on
every hot path: measure the cost of the thread-local access (section 5).

The scheduler (`task.c`), the table of tags, the environments and the
globals of the program are **never touched by a thread**. The compiler
refuses what would reach them; the runtime asserts `a_thr == NULL` at the
entry of the public functions of `task.c` in debug builds.

### 2.3 Who owns an object

Three owners: the program, one thread, one shared box. Proposal: reuse
`AObj.pinned`, which a thread does not need (no `pin` there), with two
new states, say `A_THR` (9) and `A_SHR` (10). **Audit every use of
`->pinned` first** (`a_name`, `a_unname`, `a_is_fin`, the adoption code
in `task.c`, `tab.c`): several compare with exact values.

- An object allocated while `a_thr != NULL` is born `A_THR`.
- `a_inc` / `a_dec`, `a_name` / `a_unname`: in a thread, an object that
  is not `A_THR` (and not `A_SHR` while the thread holds that lock) is
  foreign: return at once. This is "the thread never writes a header of
  the program", and it also covers tags and `A_KONST` literals.
- Each thread keeps a vector of its objects (the index of an object in
  it can live in `AObj.depth`, unused there), so that an abort frees all
  of them without following references (a shallow free per type).

### 2.4 The borders

- Start, in the program: check each argument against the table of the
  design (section 2 of it): bare needs a static value; `&` needs
  `a_is_frozen` or a frozen function or a shared box, and does
  `a_inc`; `*` makes a flat copy (frozen values inside by reference, a
  mutable string copied, a nested mutable table an error), in the
  program, then marks the copy `A_THR` and hands it over. Errors are of
  the program, at the line of the `thread`: follow the style
  `invalid thread : ...` of the other messages.
- End, in the program (when the loop drains the queue): the `a_dec` of
  each `&` argument; the result is adopted (a walk that clears `A_THR`,
  no copy), frozen or mutable as its sign says (#4l, #4n.1, #4p.1); an
  open function or a bound value inside is an error.
- The sign on the result is syntax on the last expression of the block
  (`*e`, `&e`, or bare). `*` already prefixes string literals and `&`
  is a unary operator: check what the parser does with them in that
  position before choosing how to mark it.

### 2.5 The loop

A finished (or aborted and stopped) thread appends itself to a queue
under a runtime mutex and calls `atm_env_wake()`. The program drains the
queue in one function, called where every loop passes (the start of
`atm_emit` / `atm_step` / `atm_clock_step`), which emits the end to the
task that awaits. To settle while implementing:

- which pattern the task awaits (see `a_pt_val`, `atm_emit_to`, and how
  the internal `$evsrc` is done);
- the loop with no environment sleeps in `nanosleep` (`clock.c`): it
  must be woken;
- `atm_alive` and the test "nothing can awake the program" must count a
  running thread as something that can;
- test mode (`-t`, no loop): results must still arrive, in an order that
  does not depend on the machine. Proposal: when nothing else can awake
  the program and threads run, block until one ends.

### 2.6 Abort (#5.1, #6.5, #6.6.1)

- The handle is a native pinned to the block of the `thread`; its
  finalizer runs when the task is aborted: set `abort` in the thread,
  `pthread_cancel`, and forget the handle. The `AThread` struct lives
  until the thread reports its end.
- Checkpoints: the generated code of a loop back-edge and `a_call` test
  `a_thr && a_thr->abort` and return a status (there is `A_ABORT`; check
  that it can be reused) that unwinds through the normal error paths, so
  the block releases its values as on an error.
- The thread function runs between `pthread_cleanup_push/pop`; the one
  handler frees what is left in the vector of objects, the value stack,
  and reports the end. Normal end, the flag and the cancel all pass
  through it.
- Cancel is deferred (the default) and **disabled**
  (`pthread_setcancelstate`) inside a `lock`, while the thread holds a
  mutex of the runtime, and during the final report.
- Stage 2, only with `ATM_THREAD_KILL`: something must time the abort
  while the loop may be asleep (a small watchdog thread is the simplest);
  it sends a signal whose handler, in the target, sets
  `PTHREAD_CANCEL_ASYNCHRONOUS`. Never while cancel is disabled.
- The end of the program: a short grace for the threads that see the
  flag, then exit without joining the rest (#6.4).
- C API for cooperative C: a function that reads the flag, and a pair
  protect / unprotect around `pthread_setcancelstate`. Names to choose
  with the author.

### 2.7 Restrictions the compiler checks

- `thread` only inside a task; the usual restrictions of a function in
  its block; plus no `pin`.
- The block may reach only global `val`s whose values are frozen or
  static: the fixpoint of `closed_all`, **without** the rule that a
  native literal opens it (C is allowed in a thread, #6).
- A local of the task is visible only through the list.
- `xto.tag(s)` inside a thread is a run-time error (#8.2).
- A native literal inside a `lock` in a thread: a compile error unless
  `lock=:native` (#3g.a).

### 2.8 The shared box (#3)

`share`, `unshare`, `lock`, and `emit s`. A new object type is cleaner
than a native box, since indexing must be refused outside a `lock`.

- `share e` / `share place`: the same check as `a_freeze` ("a tree held
  by one reference"), then mark the tree `A_SHR`; the place is left with
  nil as `unpin` does. The box header belongs to the program and follows
  the pin.
- The box counts the threads that hold it apart from the references of
  the program (#3i.1): `unshare` awaits while that count is not zero,
  and is an error if another reference of the program exists.
- `lock s { }`: in a thread, a blocking mutex; in the program, an await
  (try the lock; if busy, wait for an event sent by the unlock of the
  thread). No `await`, `spawn` or nested `lock` inside (compile time).
- Borders inside a `lock`: a static value crosses bare; a value written
  into the box must be a fresh exclusive tree (what `*e` gives), which
  is then marked `A_SHR`; a value leaving must be a copy (`*e`).
- `emit s` only inside the `lock` of `s`; `await s` / `loop on s` come
  after the first version (#3e.1): parse and refuse them for now.

**Confinement (P1, decided 2026-12-11: option a).** A reference to an
object of the box must not outlive the `lock` (`set x = s.best` with no
`*`). The runtime refuses, at each place that stores a value, an `A_SHR`
value going to a destination that is not of the box: a variable declared
outside the `lock` and the value of the `lock` (checks placed by the
compiler, only inside a `lock`); a table, a global, a capture of a
closure, the payload of an `emit` (in the store paths of the runtime,
beside what the pin already checks there, e.g. `a_hold`: one compare of
`pinned`). The error names the line that leaks. Locals declared inside
the `lock`, and those of a function it calls, need no check: they end
before it does. In a thread the pin is off, so these checks must not sit
behind `ATM_PIN_*`. Also decided (2026-12-11): an audit of
the counts at the exit of each `lock` under `--debug`, as an oracle for
the tests. A missed store path is a silent race: list the paths first.

## 3. Order of the work

Each step ends with tests in `tst/cases/` (with a `.cfg` beside each)
and a green `make test`; each could be shown to the author on its own.

1. The option: `.cfg`, defines, library suffix, the errors without it
   and on a board. No behaviour yet.
2. Thread-local state; `thread () { }` with no list and a static result;
   the queue, the wake, the await, `atm_alive`, test mode.
3. Bare arguments. Abort stage 1: the flag, the checkpoints, the
   deferred cancel, the cleanup, the vector of objects.
4. `&` arguments and `&` results: the test of the foreign header, the
   counts at the borders, frozen functions and library tables.
5. `*` arguments and `*` results: the flat copy, the adoption.
6. The compile-time restrictions and every error message.
7. `share`, `lock`, `unshare`, `emit s`, with the checks of P1.
8. Stage 2 (`kill`), the C API.
9. The manual; the measurements; the report to `atmos`.

## 4. Tests

- Results must not depend on scheduling: no `print` inside a thread in a
  golden test; compare results, or order events with the box.
- Abort: a thread in an endless Atmos loop, aborted by `watching`; one
  blocked in a C `sleep`; an `unshare` after an abort.
- Every refusal of the table of the borders, at start and at the result.
- `&` of a value whose block ends before the thread (#3f.1), under
  ASAN: no use after free, nothing leaked at the end.
- Run the thread cases under ThreadSanitizer as well
  (`-fsanitize=thread`, not together with ASAN): the claim "only the
  program writes its headers" is exactly what it checks.
- A build without the option: the whole existing suite unchanged.

## 5. To measure (the author asked for numbers)

Same programs as each merge into `lang-next` (callgrind and the CLBG
set; `atmos-lang` has the method), a build with `thread=true` and no
thread against the default build:

- the thread-local `a_stk` and friends;
- the test of the foreign header in `a_inc` / `a_dec` / `a_name` (an
  earlier patch measured +1.2% to +4.7% with the old strings);
- the checkpoints at loops and calls.

Report them; if the checkpoints cost too much, the author considered an
option without them (TODO-threads, 2026-12-11) and kept them for now.

## 6. Traps

- A copy for `*` must be made by the program, before the thread starts:
  a thread that copies a mutable table of the program races with it.
- A frozen value made at run time is counted and follows the pin; only
  literals (`A_KONST`) and library tables live forever. The `&`
  arguments need their `a_inc` at the entry.
- Tags are counted objects in a global table: a thread must skip their
  counts and must never create one.
- `print` and stdio are cancellation points in glibc: a deferred cancel
  can land in the middle of the runtime's own `print`. Either protect
  the runtime's library calls or make sure the cleanup handler copes.
- The shared code is compiled once: a function called by the program and
  by a thread runs the same checkpoints and tests; keep them to a load
  and a branch on `a_thr`.
- `pthread_cancel` unwinds with forced unwinding in glibc: no `catch` or
  `longjmp` of the runtime may swallow it.
- No port needs threads today (`pico-1oom` is the one candidate): there
  is no real program to validate against, so the tests carry the weight.
