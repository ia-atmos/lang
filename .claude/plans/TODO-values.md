# TODO: session `atmos-values`

The session that discusses the internal representation of values with
the author. Design: `261218-values.md`. This session does not merge into
`main`: `atmos-lang` merges on the author's "sim".

Last update: 2026-12-18.

## Index of the items (`atmos-values#N`)

| # | Title | State |
|---|---|---|
| #1 | Full names for the types (`A_BYTES`, `A_TABLE`, ...) | done, merged as `84e60b0` (the author, 2026-12-18: "1.b", `A_TASKS` stays) |
| #2 | A `number.byte` for a character | dropped by the author, 2026-12-18 ("2.a") |
| #3 | NaN-boxing (`ATM_NANBOX`): a value of 8 bytes, integers of 48 bits | designed only, a build option for later (the author, 2026-12-18: "vamos manter como opcao de compilacao entao. mas nao faremos agora") |
| #4 | Access macros (`A_TYPE(v)`, `A_INT_OF(v)`, ...) in place of `.type` and `.u.*` | with #3, not before (the author, 2026-12-18: "1.b") |
| #5 | The `type` byte as the 5/3 code of the type and subtype | handed to `atmos-tag`, 2026-12-18 |
| #6 | Static tags: the value holds the 32-bit code | handed to `atmos-tag`, 2026-12-18 |
| #7 | Names with the subtype (`A_NUMBER_INTEGER`, `A_NATIVE_POINTER`, ...) | handed to `atmos-tag` with #5, 2026-12-18 (the author: "1.1") |
| #8 | The header `AObj`, from 24 to 16 bytes | recorded, not studied (the author, 2026-12-18: "so adicione em TODO para ficar registado") |
| #9 | Small strings held in the value | not applicable: `bytes` is mutable and has an identity; a short string is already in the block of its object (`buf[]`) |

## #8. The header `AObj`

Today 24 bytes: `rc` (4), `type` (1), `pinned` (1), `ceil` (2), `depth`
(4), `lin` (4), `clin` (4), `tag` (4). The idea: drop `lin` and `clin`
(8 bytes), which give the lines for the message of an escape. The
trouble: `clin` also marks the thread that owns the object
(`A_THR_MARK`, `a_thr_box`), so the cut touches the threads. To study:
how many objects the ports create, and where the lines could live
instead.
