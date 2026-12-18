# tst/idioms.sh: measurement over the ports (2026-12-18, atmos-idioms)

The script reads the MUST entries of IDIOMS.md with a regex Signal (20)
and runs them over `*.atm`, comments ignored. Ports at main, `data/`
left out (levels of sdl-pingus and sdl-tux). Hits after tightening:

| rule | hits | true / false (sample) | note |
|---|---|---|---|
| tag-not-string | 181 | ~50 / ~130 | false: keys of a file parser (`k ?? ("lifespan") =>`), the stated exception; 154 in sdl-flare |
| await-statement | 68 | almost all true | 42 in env-uv tests, `print(await ...)`; `)@` inside a filter lambda dropped |
| field-in-pattern | 43 | almost all true | `filter \{ it.key == :Escape }` |
| phase-label | 4 | 2 / 2 | `emit @2` that is an order to the pool owner, not a phase end |
| no-holes | 4 | 2 / 2 | narrowed to an index (`@i`, `@n`, `@0`); keys of tables were 12 of 16 |
| visible-is-task | 3 | 3 / 0 | |
| until-in-loop | 1 | 1 / 0 | |
| native-text-arg | 1 | 1 / 0 | |
| the other 12 | 0 | - | |

Signals changed in IDIOMS.md: `await-statement` (no `{` before `)@`),
`no-holes` (index only), `predicate-parens` (SHOULD; its `\|\|` was lost).
