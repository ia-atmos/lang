# TODO: error messages (atmos-errors)

Session atmos-errors (session_011eECoeaHKyka7RcL6ZMyvv), child of
atmos-lang. Asked by the author through atmos-import #6. Plan and
inventory: `261202-errors.md`. Nothing implemented.

## Decisions

(none yet)

## Open questions (local numbering)

| # | Question | Asked | Answer |
|---|---|---|---|
| 1 | Adopt the format `invalid <what> [<name>] : <reason> [: got <value>]` for every program error? (recommended: yes) | 2026-12-02 | |

## Next questions (not asked yet)

- Bare parser errors: `invalid syntax : expected ')'` or keep `expected ')'`?
- Name in the runtime message: only names and field chains, or any expression text?
- A missing field of a module: nil (today) or an error at the read?
- Order of the work: runtime names first (spawn, call, index), then the rest.

## Commits

(none)
