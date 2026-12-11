# TODO: error messages (atmos-errors)

Session atmos-errors (session_011eECoeaHKyka7RcL6ZMyvv), child of
atmos-lang. Asked by the author through atmos-import #6. Plan and
inventory: `261202-errors.md`. Nothing implemented.

PAUSED (2026-12-11, relayed by atmos: the author's "pause"), with #1
and #183; nothing to do until he resumes it here. New messages on main
already follow `invalid X : reason`.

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

## Taken over: atmos#183, every compile error in one compile

From atmos-lang (TODO.md, ISSUES.md 2026-12-09, ISSUES-atmos.md #183),
moved here by the author (2026-12-10: "puxe essa demanda para ca. mas nao
iremos fazer nada ainda"). Not scheduled; nothing to do yet.

- The demand: the compiler goes to the end and reports all errors, of
  every kind, in one compile. The author in atmos-await (2026-12-09):
  "talvez adicionar um TODO de o compilador ir ate o fim para todos os
  casos". Replaces atmos-await #21b (pattern errors only) and sdl-snxkx
  finding 50.
- Today: `err` exits at the first error (`compiler/aux.c:46`); `err_go`
  (`aux.c:63`) prints and counts, `err_end` exits at the end of the
  class. Used only by the resolver for hidings and redeclarations
  (#40/#44) and bare string literals in comparisons (#175).
- Notes for later: parser errors need recovery (skip to the next
  statement) or they cascade; resolver and coder errors can go on with
  `err_go` where the AST stays usable. Touches the same sites as the
  format (#1), so the two go together.

## Commits

(none)
