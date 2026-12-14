# Threads: review of the design as implemented (2026-12-13)

Session `atmos-threads`, branch `threads` at `ed4499cf`. Asked by the
author: is it sound, is it minimal (primitives, restrictions), are the
runtime checks minimal. Method: the session read all of `thread.c` and
the hooks in the runtime and the compiler; an independent agent wrote
adversarial programs and ran them under ASAN, the audit of the locks,
and TSan. Each finding marked CONFIRMED was run again by the session.
The reproducers are in the scratchpad of the session (`probe/`), to be
moved to `tst/cases/` with each fix.

`261211-threads-design.md` is out of date: `lock s (...) {}` with the
rules of a thread, no `emit s`, explicit copies in `share`. To rewrite
after the fixes.

## 1. Sound? Not yet

The principle holds (a thread writes only what it made; a box is reached
only under its lock; values cross a border static, frozen or copied).
The holes are of two kinds, both systematic.

### A. State of the runtime that a thread shares with the program

The first inventory (step 2) made the interpreter state thread-local,
and put the tags and the strings under a mutex. It missed:

| # | State | Effect | Severity |
|---|---|---|---|
| A1 | `a_ndrop` / `DROPS` (task.c): plain globals, tested by every statement of generated code | a thread runs `a_drop_flush` and aborts tasks of the program: use-after-free, 10/10 crashes with a program that drops running tasks while a thread runs | critical, CONFIRMED |
| A2 | the clauses of `to.string` (`atm_g_tostring`): `print`, `string.format` and others dispatch to them from C | a thread runs open functions of the program (which reach mutable globals), and writes their cache: use-after-free, double free. Inside a lock in the program, the clause takes a value of the box to a global | critical, CONFIRMED |
| A3 | caches filled at the first use: the text of a tag (`TEXTS`), the literal table of each site (`atm_KTn`) | the object made by a thread keeps `A_THR_MARK`, so every thread counts it as its own: double free (tag text, CONFIRMED), a race on the static (literal, CONFIRMED by TSan) | high |
| A4 | `FUNC_NAME` cache of `a_typename`; `a_tagof` writes the tag of a native; `a_ceil` writes `ceil/clin` of a frozen value that a thread reads | races; no wrong result shown | low |

Fix, one rule: every mutable global of the runtime is thread-local, or
under a mutex, or written only by the program; an object put in a
global cache is the program's (no mark), made once; C never calls an
open function on a thread or inside a lock (a conversion there is the
raw one). To do: a full inventory of the globals (`static` and
`extern` in `src/runtime`, and the statics of generated code), each
one classified in a table kept in the plan.

### B. The ways out of a lock

The value of a lock goes through a white list (`copy_deep`: tables and
strings, or static). The other ways out went through nothing, or a
black list (`has_shr`, tables only):

| # | Way out | Severity |
|---|---|---|
| B1 | `throw` of a slice, of a closure that captured a value of the box, of an iterator; `escape(:X, s.l)` (not an error: no check at all) | critical, CONFIRMED: two threads then write a table with no lock (wrong sums, heap corruption) |
| B2 | a clause of `to.string` called inside the lock (A2) | critical, CONFIRMED |

Fix, one rule: one gate for every way out of `$lock_call` (value,
throw, escape, any status): static values, and strings that are not of
the box; the rest is an error (the value of the lock keeps `*e`, a
copy). No walk, no black list.

### C. Others

| # | Finding | Severity |
|---|---|---|
| C1 | lost wake of a lock, between the program and a thread | fixed (`ed4499cf`) |
| C2 | lost wake with two tasks of the program waiting: the one that takes the lock clears `contended` while the other still waits (shown with an injected delay) | medium |
| C3 | a failed start of a thread left the hold of a box | fixed (`ed4499cf`) |
| C4 | a cycle inside a box leaks (`set s.self = s`): nobody breaks it, as the pin does | medium, CONFIRMED |
| C5 | `emit` in a thread was ignored | fixed (`ed4499cf`) |
| C6 | `await true` receives the handle of every thread end and every note of a box | low: to decide if it is wanted |
| C7 | the mark of a box wraps after 16M boxes | low |

Clean under the tools (the full list is in the report of the agent):
what a thread may reach (globals, functions, frozen tables with
functions, slices), the results of a thread, what enters a box, the
value of a lock, `share` (single reference), errors and aborts inside
a lock in the program and in a thread, the end of the program with
threads running, 150 threads on one box, 300 rounds of aborts.

## 2. Minimal?

Primitives today: `thread (list) {}`, the signs `&` and `*`, `share`,
`lock s (list) {}`, `unshare`; options `thread`, `kill`, `lock=:native`;
three functions of the C API.

| # | Item | Verdict |
|---|---|---|
| M1 | option `lock=:native` | dead: parsed, used nowhere. Remove |
| M2 | `*` is two copies: flat in the list of a thread (#4i.1, with the list of kept values), deep in the list of a lock, in the results and in the value of a lock | one deep copy would remove `copy_flat`, `copy_in`, `keep`; costs a copy of frozen data inside. To decide |
| M3 | `share` works inside a thread (a box that nobody else sees); `unshare` is refused there | refuse `share` too |
| M4 | the program awaits a lock (`contended`, NOTES, the note emitted by the loop, `a_shr_emitting`, the lock needs a task; C1 and C2 came from it) | the body of a lock never awaits: a blocking mutex in the program would remove all of it; the program would stop for the time of a lock of a thread. It was decided otherwise (#3g.2). To decide again |
| M5 | `unshare` | not essential (`lock s () { *s }` is the copy); it is the move out, and the wait for the threads. Keep |
| M6 | `kill` | not essential, unsafe by its own description. Keep as an option, or leave it out of the first version |
| M7 | inside a lock, a new value enters the box only by `*[...]`, a copy of a constructor | alternative: what is made inside a lock is the box's (the mark at the allocation); `*x` only for what comes from the list. To decide |
| M8 | functions inside a lock (allowed 2026-12-12) | harmless once B is fixed. Keep |

The restrictions are one rule applied twice, which is good: the body
of a thread and the body of a lock are functions that reach only their
list, static and frozen globals, and frozen functions.

## 3. Runtime checks minimal?

In a build with `thread=true`, on the paths of a program:

| Check | Where | Needed? |
|---|---|---|
| the foreign header (`a_thr!=NULL && clin...`) | `a_inc`, `a_dec`, `a_name`, `a_unname` | yes: it is what lets `&` work with no atomic count. One thread-local read in the program |
| a value of a box at a store | `a_setindex_x`: three headers read | yes inside a lock; outside it no value of a box is reachable: test `a_shr_held` first (one read) |
| `emit` in a lock or a thread | `a_emit` | yes (a frozen function may emit) |
| no pin in a thread | `a_pin`, `a_pin_set`, `a_pin_clr`, `a_pin_end`, `set :out` | yes (a frozen function may pin); rare paths |
| the checkpoints | loops and function entries, only in code that a thread may run | yes (the flag of the abort) |
| the signs at the borders | start of a thread, `$lock_call`, results | yes, once per crossing |
| the audit, the store check of `a_tab_set` | debug only | no cost in a normal build |

The measured cost (+5% to +12% with no thread) is mostly the
thread-local interpreter state, not the checks. No check to remove;
one to make cheaper (`a_setindex_x`).

## 4. Order proposed

1. A1, A3, C2, C4, M1, M3: fixes with no decision.
2. B (the gate of the lock) and A2 (raw conversions in a thread and in
   a lock): each changes what a program may write; to confirm with the
   author.
3. The inventory of the globals, as a table in the plan.
4. M2, M4, M7: design, to decide one at a time.
5. Rewrite `261211-threads-design.md`; `make test`, `make test-cfgs`,
   the agent again on the fixed branch.
