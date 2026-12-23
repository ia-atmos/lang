# TODO: the semantics of `import` (atmos-lang#166)

Session atmos-import (session_011eECofstmzBRPeM3jGySJ2), child of
atmos-lang. Plan: `261201-import.md`. Nothing implemented; the branch
`await-mod` (0f66fbb) is superseded if the model is adopted.

## Decisions

(see "Agreed by the author" in the plan)

- #1: a cycle of imports is a compile error (2026-12-01).
- #2: no static check of a module's fields; `a.f` at run time (2026-12-02).
- #3: `test` counts only in the main program (2026-12-02).
- #4: the closed module adopted; implement on `import-mod`, no merge without approval (2026-12-02).

## Open questions (local numbering)

| # | Question | Asked | Answer |
|---|---|---|---|
| 1 | A cycle of imports is a compile error? (recommended: yes) | 2026-12-01 | yes |
| 2 | A module ending with a table of names: the compiler checks `a.f`? | 2026-12-01 | no | |
| 3 | A `test` block counts only when its file is the main program? | 2026-12-02 | yes |
| 5 | Merge `import-mod` into main now, or hold it until the ports move? | 2026-12-02 | merge (atmos-lang #172: "1"); main 8507724 |
| 6 | Create the session atmos-errors (error messages: one format, the name in the message)? | 2026-12-02 | atmos-lang creates it (asked) |
| 7 | `func f`/`task T` at the top level of a file become `val func`/`val task` (a constant)? | 2026-12-02 | yes, with a name declared once at the top (but `_`), clauses allowed; branch `func-val` 28f3d66, not merged; ports' numbers asked of atmos-lang; atmos-threads: helps, no conflict |
| 8 | Top-level functions (and their clauses) defined at the start of the file, final from the start? | 2026-12-02 | moved to atmos-oo (the author: not about import) |
| 9 | Merge `func-val` into main? | 2026-12-02 | yes ("pode fazer o merge") |
| 10 | A file as a task (`import task "f"`): study and prototype on a branch, or park? | 2026-12-23 | the author: syntax for spawn, await and task (#11) |
| 11 | Syntax of the file as a task: A `import task/spawn/await "f"(args)`, or B `import task "f"`, `spawn import "f"(args)`, `await import "f"(args)` | 2026-12-23 | B (word before import) |
| 12 | Parens around the import, `spawn (import "x") (args)`: A not allowed, B allowed with the same meaning | 2026-12-23 | B |
| 13 | Implement the file as a task (`import task`, `spawn import`, `await import`, parens allowed, args in `...`) on a branch? | 2026-12-23 | yes, with `task import` (#14); branch `import-task` 3e46334a, fixed per review bda7462f; merged on main 99fe8002 (the author's "sim") |
| 14 | `task import "f"` or `import task "f"`? | 2026-12-23 | `task import` |
| 15 | Imports inside a file of `import task`: A lifted to the top of the importing file (run once), B an error | 2026-12-23 | A; implemented on `import-task2` 0d7746e8, sent to atmos-lang |
| 4 | Adopt the closed module and implement it on a branch? | 2026-12-02 | yes, branch `import-mod` | |

## Commits

- `import-mod` e4c393b: the closed module, all of the model; suite
  ASAN (lex 33, ast 99, cases 577, golden 443, env, guide 14) and
  test-cfgs 48 pass. Not merged.
- `import-mod` 7a51792 (main merged in at d75138e): the tests of the
  includes and of the environments count under -t (atmos-lang's point);
  cases 578, env green.

## Handed over

- 2026-12-02: the author asked that atmos-lang do the include removal and
  the move of the ports to the closed module ("peca pro atmos-lang
  entao?"). Sent to atmos-lang with the recipe; it confirms the order and
  the resumption with him. #5 (merge) still open.
- 2026-12-02: the author chose (atmos-lang #169) a pilot pair env-sdl +
  sdl-pingus on `import-mod`; then #5 (the merge) is asked by atmos-lang.
  This session keeps `import-mod` merged with main and fixes the defects
  that atmos-lang passes on. Merged main 369d56a: b4e1d7d (ASAN suite,
  cases 583; test-cfgs 48).
- 2026-12-02: import-mod merged on main 8507724 by atmos-lang, approved
  by the author (#172 = #5). The other ports move one at a time against
  main; defects come through atmos-lang. no-include (step 3) follows main.
- 2026-12-02: `func-val` 28f3d66 (#7): top-level `func f` is a `val`;
  a name declared once at the top of a file. Lang suite ASAN green
  (cases 589, golden 0337 adapted). Not merged: waiting for the ports'
  numbers (atmos-lang) and the answer of atmos-threads.
- 2026-12-02: atmos-lang measured func-val on 421 files of 8 ports and
  environments (front end): only sdl-flare src/play.atm:37 breaks, two
  different `Enemy` at its top (a real clash). func-val merged with main
  (c4ecb51), suite ASAN green. The clause question of atmos-threads sent
  to atmos-oo (the author: clauses are its topic; base clauses are on
  main, oo/oo-task not merged). Merge of func-val still to ask (#8).
- 2026-12-02: `func-val` merged into main (#9), suite ASAN green.
- 2026-12-23: `import-task` merged on main 99fe8002 (fix bda7462f after
  atmos-lang's review). Known limit, now in the manual: in a task file,
  `pin g = import "x"` fails (the module's value is already named); use
  `val`.
- 2026-12-23: atmos-lang reviewed import-task2 0d7746e8, no defect (suite
  green, the 19 ports' AST identical). The author asked atmos-lang for
  the same with a block, `import do "f"` (= `do { <f> }` in place);
  atmos-lang implements it on `import-do`, on top of import-task2, and
  merges both after his approval. Keep import-task2 as it is.
- 2026-12-23: import-task2 0d7746e8 and import-do a6d472b0 (atmos-lang,
  `import do "f"` = `do { <f> }` in place) merged on main 95b25356 (the
  author's "sim"). `import_task` is now `import_place` (isdo); a module
  import of such a file: `invalid import : file is a task or a block`.
