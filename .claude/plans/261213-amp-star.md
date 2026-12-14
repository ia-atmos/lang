# `&` and `*`: what each sign means today (2026-12-13)

Session `atmos-threads`, branch `threads` with main merged (5264503d).
A page for the discussion with the author on the consistency and the
symmetry of the two signs. `&` exists with no threads; `*` outside
threads is only the mutable string literal.

## Today

| Place | `&` | `*` |
|---|---|---|
| A literal | `&[1, [2]]`: a frozen table, one per site, of the program | `*"abc"`: a mutable string, new at each evaluation |
| A value of run time | `&(e)`: freezes `e` in place (one reference, no copy) | nothing: the copy is `data.copy(e)`, deep; `*e` is a compile error |
| A check | `&e`: `e` is frozen or static, and is that value | nothing |
| The start of a line | always the prefix, never the binary `&` | on main the product; on `threads` the prefix (env-pico breaks) |
| The list of a thread, `thread (&k, *t, n)` | `&k`: `k` is frozen, the thread reads the same value | `*t`: a copy for the thread, FLAT: frozen values inside by reference, a mutable table inside is an error |
| A bare name in a list | static only: a frozen value with no `&` is an error | |
| The result of a thread, last expression | `&e`: frozen, the same value | `*e`: a value of the thread, with everything inside, MOVED to the program (no copy); a frozen value of the program comes as a mutable copy |
| A bare result | static only | |
| The list of a lock, `lock s (&cfg, *item, k)` | `&cfg`: frozen | `*item`: a DEEP copy that enters the box |
| Inside a lock | not available: nothing of the box lives outside it | `*e`: a DEEP copy that enters the box (`set s.x = *[1]`: also for a constructor) |
| The value of a lock | not available | `*e`: a DEEP copy that leaves the box |
| `share e` | a frozen value inside is an error | `*"..."` or `data.copy` first |

## Readings that hold everywhere

- `&e` is never a copy: it is the same value, known to be frozen. In the
  lists and in the result of a thread it is exactly the check `&e` of
  main.
- `*e` is a mutable value of its own for who receives it.

## Where they are not consistent

1. `*e` is three things: a flat copy (list of a thread), a deep copy
   (lock), a move (result of a thread).
2. `*e` exists only at the borders of threads and locks; elsewhere the
   copy is a function, `data.copy(e)`, and `*` is a product. `&` has its
   three forms everywhere.
3. The start of a line: `&` is always the prefix; `*` is the product on
   main. The result `*e` of a thread, alone on its line, needs the prefix.
4. A frozen value cannot go bare in a list or as a result, though `&x`
   only checks: the sign is there to show the sharing (#4m.2).
5. `&(e)` has the parentheses for "do something" (freeze) against `&e`
   "check"; `*` has no such pair.
6. Inside a lock, a new value needs `*[...]` (a copy of a constructor
   just built): the alternative is that what is made inside a lock is
   the box's.
7. `&` in a lock: a frozen value cannot be stored in a box at all (a copy
   is explicit); a box holds no frozen value of the program.

## Directions (not decided)

A. `*e` is one thing everywhere: a deep mutable copy, the operator form
   of `data.copy(e)`, valid in any expression. The list of a thread
   copies deep (no flat copy, no list of kept values in the runtime); the
   result of a thread is still a move when the value is the thread's (a
   copy that the compiler may skip). Then the start of a line must be
   settled for every program (3).
B. `*` stays a sign of the borders only (lists, results, inside a lock),
   as today, but one copy: deep. Outside them `*` is the product, also at
   the start of a line; inside the body of a thread or a lock a line
   that starts with `*` is the prefix.
C. As B, and also: what is made inside a lock is the box's (6), so `*`
   inside a lock is only for what comes from the list or leaves.
