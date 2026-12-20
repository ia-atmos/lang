# tst/idioms.sh: measurement over the ports (2026-12-18, atmos-idioms)

The script reads the MUST entries of IDIOMS.md with a regex Signal (23 since 6f46a9b)
and runs them over `*.atm`, comments ignored. Ports at main, `data/`
left out (levels of sdl-pingus and sdl-tux). Hits after tightening:

| rule | hits | true / false (sample) | note |
|---|---|---|---|
| tag-not-string | 181 | ~50 / ~130 | false: keys of a file parser (`k ?? ("lifespan") =>`), the stated exception; 154 in sdl-flare |
| await-statement | 68 | almost all true | 42 in env-uv tests, `print(await ...)`; `)@` inside a filter lambda dropped |
| field-in-pattern | 43 | almost all true | `filter \{ it.key == :Escape }` |
| emit-target (was phase-label) | 4 | 4 / 0 | `emit @2`: a level by number; 2 are phase ends, 2 orders to the pool owner |
| no-holes | 4 | 2 / 2 | narrowed to an index (`@i`, `@n`, `@0`); keys of tables were 12 of 16 |
| visible-is-task | 3 | 3 / 0 | |
| until-in-loop | 1 | 1 / 0 | entry removed 2026-12-20 (`watching true` is a compile error) |
| native-text-arg | 1 | 1 / 0 | |
| field-is-data (new) | 5 | 5 / 0 | `set pub.done = true` before `await false`, `pub.dead`, `pub.on` after the phase |
| no-round-trip (new) | 1 | 1 / 0 | pico-1oom, by file:line only |
| phase-by-label (new) | 0 | - | |
| the other 12 | 0 | - | |

Signals changed in IDIOMS.md: `await-statement` (no `{` before `)@`),
`no-holes` (index only), `predicate-parens` (SHOULD; its `\|\|` was lost).

Decisions of the author (2026-12-18, in atmos-idioms):

1. The CI fails from the start (not a warning).
2. `tag-not-string` stays in the CI until the compiler rejects `??` on bytes.
3. The signal `emit @[0-9]+ :` moved from `phase-label` to `emit-target`.
4. Language, sent to atmos-lang: `??` and `<`/`<=`/`>`/`>=` no longer
   apply to bytes; `match` has no string cases; equality is `is.deep`,
   order is `string.compare(a, b)` -> `:lt`/`:eq`/`:gt`.

## await-until (2026-12-19, waits for `awu` on main)

Branch claude/idioms-until: entry `await-until` (MUST) and the Signal of
`field-in-pattern` widened to `until it.x == :y` / `while ...`. Over the
ports (filter forms of today): await-until 299 hits (snkrx 102, pingus 68,
lessmilk 51, env-ray 33, frescogo 12, flare 8, tux 7, doom 7, others 1-3),
a sample of 12 all true; the 45 hits of field-in-pattern are also hits of
await-until (a field to the pattern, the rest to `until`).
