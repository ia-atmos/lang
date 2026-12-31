# TODO: session `atmos-struct`

The session that discusses structs as the way to remove reference
counting (created 2026-12-31 by `atmos-types`, at the author's request).
A study: no change of the compiler or the runtime. The plan is
`261231-struct.md`. Related: `atmos-pin` (pin, scopes, escape),
`atmos-mcu` (its #6), `atmos-types` (its E15 waits for this).

Last update: 2026-12-31.

## Index of the items (`atmos-struct#N`)

| # | Title | State |
|---|---|---|
| #1 | S1: `var q = p` of a struct: a copy or a second reference | closed 2026-12-31: neither; the author's model: the `pin` and the constructors are values, every other name is a pointer; three classes of values (static, dynamic compound, structs/vectors) |
| #2 | S2: a pointer that leaves the block of its pin | open, asked 2026-12-31 |
