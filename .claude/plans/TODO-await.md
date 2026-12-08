# TODO of the session `atmos-await`

Pipes after await patterns and in `loop on`; `until`/`while` leave
patterns. Taken over from `atmos-iter` on 2026-12-08 (its `#81`, `#84`,
`#85`, decided there, not implemented). Items here are `#N`; from other
sessions, `atmos-await#N`.

## Contacts

- atmos (coordination): session_011eECohhJbc4GMpAj3yyeEo
- atmos-lang (merges into `lang-next`): session_011eECogKVQ7ZzmWCoMST2wK
- atmos-iter: session_011eECofmVokL6pRNJNTDjhd

## Base

- `iter-pull` (600a723e) is not merged into `lang-next` yet (asked
  atmos-lang on 2026-12-08). Work branches from `lang-next` after it.

## Sizing (this repo, `iter-pull`, 2026-12-08)

| Where | `until`/`while` in a pattern | `loop ... on` |
|-------|------------------------------|---------------|
| `tst/` (cases, golden, ast) | 60 lines, 37 files | 150 lines, 82 files |
| `doc/manual.md` | 23 lines | 38 lines |
| `exs/` | 0 | 0 |

- Predicate in a sub-pattern (`<<:X until a> || :Y>`, `<:P || :Q until c>`): 4 lines.
- Base-less predicate (`await until c`, `watching until c`): about 20 lines.
- Predicate naming the event (`val e = await :X until e.n > 1`): 9 lines.
- `watching` takes patterns too (4 lines with `until`).
- Ports: not searched yet (asked `atmos` which repos; the author said to
  wait before the wide search).

## Plan

1. Decide the open points below, one at a time.
2. Reshape the stages of `liter.c` into one step function (transducer)
   that serves pull and push (`#81a`).
3. Parser: `->` after a pattern in `await`, `watching` and `loop on`;
   remove `until`/`while` from patterns; counted `(n, p)` as `p -> drop(n-1)`.
4. Resolver: a bare undeclared name after `->`/`-->` is `iter.pipe.<name>` (`#85a`).
5. Migrate tests and manual; ASAN, test-cfgs, callgrind; hand off to atmos-lang.

## Open

| `#` | Question | Status |
|-----|----------|--------|
| `#1` | Implicit import of `iter` for bare pipe names | open |
| `#2` | What `await` gives when the stages give more than one value | open |
| `#3` | `while` in patterns | open |
| `#4` | Stages on sub-patterns (`<(:X -> filter(a)) || :Y>`) or only on the whole | open |
| `#5` | Base-less predicate `await until c` | open |
| `#6` | The predicate as an expression over `it` vs a function in `filter(...)` | open |
| `#7` | `until` that gives the result of its condition (`await :tick until iter.sink.first(...)`) | open |
| `#8` | The name of the event in the predicate (`val e = await :X until e.n > 1`) | open |
