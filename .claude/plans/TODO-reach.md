# Rule of reach (branch `reach`, from main; session atmos-threads)

Decided by the author 2026-12-13 (through `atmos`: "sim, branch próprio
para a regra U"), after a review of threads: a thread read a global
defined after it while the program set it; without threads the same
program is a runtime error ("expected function : got nil"). One rule,
with or without threads:

> Code that runs at a point of a file reaches only globals declared
> before that point, also through the functions that it refers to.

- A reference to a global made by code that runs where it is written
  (the top level of a file, main or an imported module; an anonymous
  function; a spawn block, also after its await) is kept with its place
  (`capture`, resolver.c) and checked at the end (`reach_all`).
- The body of a function bound to a global name (`func f`, `task T`,
  `val f = func`) and of a clause (`var func f (x :T)`) is not kept: it
  counts where the name is referred to. A clause counts for the
  references made after it. The destination of an assignment and the
  function that receives a clause are not uses.
- Not tracked: a clause of a function reached by an index (`var func
  to.string (v :T)`): it runs by dispatch from C; as before, a runtime
  error if it reaches a name not set yet.
- Errors: "invalid access : 'g' is declared after (line N)", "invalid
  access : 'a' reaches 'b', declared after (line N)".
- Tests: tst/cases/reach-01..11. Manual: the section of `func`.
- Measured before, with a counting prototype: no test of lang and no
  port (45 of 48 programs, atmos-lang) is refused.
- Not merged: reported to `atmos`; atmos-lang measures the ports again.
  `threads` rebases on it and drops its own rule ("declared after the
  thread").
