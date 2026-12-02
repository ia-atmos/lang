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
| 4 | Adopt the closed module and implement it on a branch? | 2026-12-02 | yes, branch `import-mod` | |

## Commits

(none)
