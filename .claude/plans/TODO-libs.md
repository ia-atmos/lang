# TODO of the session `atmos-libs`

The standard libraries of Atmos, in general. Opened 2026-12-03 at the
author's request in `atmos-iter` (`#39a`). Material:
`261203-libs.md`. Owner of iteration (`next`, `iter`) and of `to.*`:
`atmos-iter`.

## Index

| # | Title | State |
|---|---|---|
| #1 | The rule of where a function lives | decided: #1a (2026-12-03) |
| #2 | `X`: one module, two, or split by family | open, put to the author (#2c recommended) |
| #3 | A deep `print`/`to.string`: cycles, shared values, natives, strings inside | open, after #2 |
| #4 | The form of deep comparison (`X.eq` and the order) | open |
| #5 | Remove `X.xin` (alias of `X.in`) | open |
| #6 | `io` in a reactive language (blocking reads) | open |
| #7 | `os.clock`, `os.time` | open |

## #1. The rule of where a function lives

Decided `#1a` (the author, 2026-12-03: "#1a, mas quero uma tabela com:
modulo | descricao | funcoes separadas por virgula em ordem alfa").

A function lives in the module of what it builds, or of the type of its
first argument (`vector`, `string`, `math`, `io`, `os`). Three modules
cut across types: `iter` walks any iterable (and never changes it),
`to` converts, `X` does deep structural operations. Globals are only
`_G`, `assert`, `next`, `print`, `type`. Rejected: `#1b` (Lua's layout,
case by case), `#1c` (no globals at all).

The library under `#1a` and the decisions of `atmos-iter` (`#33d`,
`#39a`, `#32a`), not all implemented:

| Module | Description | Functions |
|---|---|---|
| globals | the core, with no module | `_G`, `assert`, `next`, `print`, `tag`, `type` |
| `io` | files and standard streams | `close`, `lines`, `open`, `read`, `write` |
| `iter` | walks any iterable, never changes it | `all`, `any`, `fields`, `filter`, `find`, `fold`, `keys`, `map`, `max`, `min`, `sum`, `values`, `zip` |
| `math` | numbers | `abs`, `acos`, `asin`, `atan`, `atan2`, `ceil`, `cos`, `exp`, `floor`, `huge`, `log`, `max`, `min`, `pi`, `pow`, `random`, `randomseed`, `sin`, `sqrt`, `tan` |
| `os` | the operating system | `clock`, `exit`, `getenv`, `remove`, `time` |
| `raw` | the native form of each open function | `next`, `to.number`, `to.string`, `to.table`, `to.vector` |
| `string` | text | `byte`, `char`, `find`, `format`, `join`, `len`, `lower`, `rep`, `split`, `sub`, `upper` |
| `to` | conversion, open | `number`, `string`, `table`, `vector` (`tag` later) |
| `vector` | vectors | `clear`, `insert`, `remove`, `sort` |
| `X` | deep operations | `copy`, `dump`, `eq`, `gt`, `gte`, `in`, `load`, `loadx`, `lt`, `lte`, `neq`, `nin`, `print`, `tostring`, `xin` |

Corrected the same day (the author's question): `atmos` is not in the
table; on `main` it has only `atmos.next()`, which goes with the move of
the environments to `sleep` (`261202-envs-sleep-wake.md`);
`atmos.status` was removed for `t ?? :xtask.dead`, `atmos.env` for
`env.atm`. `tag` (global on `main`) was missing.

Changes against the manual of `main`: `tostring` and `tonumber` leave
the globals for `to.string` and `to.number`; `vector.of` becomes
`to.vector`; `raw` is new (branch `oo-open`). Names inside `X`
(`X.tostring` against `to.*`) and the split of `X` stay open.
