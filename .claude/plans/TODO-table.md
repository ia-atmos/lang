# TODO of the session `atmos-table`

Constant tables, which do not exist today. Opened 2026-12-02 by
`atmos-threads` on the author's request. Material: `261202-table.md`
(branch `threads`). Prototype: branch `table`, cut from main d4bbb91.

## Index of items

| Item | Title | State |
|---|---|---|
| `#1` | Syntax of a constant constructor | asked 2026-12-02 |
| `#2` | Deep or shallow (from `atmos-threads#4f` if moved) | to ask |
| `#3` | Library tables built constant (from `atmos-threads#4e` if moved) | to ask |
| `#4` | Value of an imported module constant or not (with `atmos-import`) | to ask |
| `#5` | Optimizations: literal tables built once, no copy when shared, interning | to ask |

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
