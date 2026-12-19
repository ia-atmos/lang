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

## Decided

- 2026-12-09, revises `atmos-iter#81a` (his "manda a decisao pro
  atmos-await entao" in atmos-iter, after his "e se tivesse um outro grupo
  para push? outras impls outras regras?"; checked in its transcript):
  - pull and push are separate, each with its own rules;
  - `iter.pipe` stays pull as on `iter-pull` (`F -> F`, `nil` = end,
    `zip`/`chain` are pipes);
  - new `iter.push`: transducers, `\(down)` -> step `s(x)`, which returns
    `:more` or `:end`; skip = `:more` without calling `down`;
  - `iter.push` has `map`, `filter`, `take`, `drop`, `index`, `scan`,
    `dedup`, `slide`; no `zip`/`chain` (the pattern or `par` joins events);
  - after a pattern, bare names after `->` are looked up in `iter.push`;
    after a pull source, in `iter.pipe` (`#85a`);
  - the push source is the pattern itself; no push sinks for now (`await
    P -> stages` acts as `first`; the rest goes in the body of `loop on`);
  - the `:iter.empty` throw and the captures rule are dropped.

- 2026-12-09, revises the decision above (his "ainda estou em duvidas. o
  padrao do pull parece muito mais simples / quero voltar a insitir nele
  para o push / vamos recomecar"): push also uses pull. The sink (the loop)
  starts and pulls; an event source `F()` has a third answer, "not yet"
  (his "estou de acordo com o 'ainda nao'"), written `nil, :empty` (his
  "a"). `nil` alone stays the end. Every pipe passes `nil, :empty` on to
  its sink. `iter.push` is dropped. Consequence: pipes keep their state in
  captures across an `:empty` (`take`, `drop(n)`, `zip`, `group`, `split`
  break this on `iter-pull`).

- 2026-12-09: the second value is named: `nil, :todo` (not yet, was
  `:empty`) and `nil, :done` (end) (his "nil, :todo / nil, :done / faz
  sentido?"; "tudo pode mudar ... nao existe legado"). After `:done`, a
  source answers `:done` again; no assert (his "nao precisa"). Shapes of
  `take`, `drop`, `filter`, `zip` shown to him: pass `s` on, keep counters
  and the pending value of `zip` in captures. A pull source may also answer
  `:todo` (a queue, a non-blocking input), not only events.

- 2026-12-09, direction given by him, not yet confirmed as a whole:
  - the three uses are `loop ... on P -> pipes {}`, `await P -> pipes`
    and `await P -> pipes -> "sink"` (his list);
  - every old sink (`count`, `sum`, `fold`, `into.vector`...) becomes a
    pipe that keeps its state in captures, passes `:todo` on and gives one
    value at `:done` (his "entao o sink tambem vira pipe?", "se fosse tudo
    virar pipe");
  - `iter.sink` becomes one function, the only one with a loop: it pulls
    until `:done` and gives the last value (his "seria iter.sink, o unico
    com um loop", "seria um loop ate done");
  - no partial value with `:todo` (`nil, :todo, cur` not adopted);
  - the loop pulls again after each value (needed for `take`'s `:done`
    and for `flatten`); an `await` leaves at the first value.
- 2026-12-09: a helper to build pipes from a step function
  (`iter.pipe.step(F, f [, end])`) was shown; his "Acho que nada por
  enquanto": not now.

- 2026-12-09: the work is split (his "A"): the iter library part
  (protocol, pipes, sinks; `#12` to `#15`, `#17`) goes to atmos-iter, sent
  there the same day; atmos-await keeps the language part and builds on it.

- 2026-12-09, from atmos-iter: the protocol is on branch `iter-run`
  (a9655acf), handed to atmos-lang. One module `iter` (`iter.v`,
  `iter.map`, `iter.count`, `iter.run`...); `nil, :todo` passed on by every
  pipe; results are pipes; `iter.run` is the one loop; a loop over a
  function calls again after `:todo` (ops.c); C helpers `atm_tag_todo`,
  `a_is_todo(base)`. Decided there (TODO-iter #89-#95): `first` removed,
  `await` takes the first value and `run` the last. For here (#90): bare
  names after `->` look up in `iter`, except the sources (`k`, `v`, `kv`,
  `iv`, `i`, `nv`, `n`, `range`, `cycle`, `orbit`, `random`, `slices`),
  which are a compile error. Branch from lang-next once it is merged.

- 2026-12-09, all accepted as recommended (his "3. Ok", "5 ok, resto
  todos ok"), numbered as shown to him:
  1. bare names after `->` need no `import iter` (it comes in by itself);
  2. `while` leaves patterns too (use `filter`);
  3. `->` only after the whole pattern, not inside sub-patterns
     (`<(:X -> f) || :Y>` is not allowed; rules for `||`, `&&`, `!` with
     a `:done` branch would be needed);
  4. a base-less predicate `await until c` is `await true -> filter(c)`;
  5. an `until` that gives a value (the Trap in the manual,
     tst/cases/find-01) is written `-> filter(f) -> map(f)`;
     `map -> filter` works too with `|| false`, since `map` rejects `nil`;
  6. the name of the event in the predicate goes (the parameter of the
     function does it);
  7. the counted pattern `(n, p)` goes: `p -> drop(n-1)`;
  8. `watching P -> ...` works as `await`;
  9. `->` after a task or a pool (`await T() -> ...`, `:all ts`) is an
     error;
  10. measure the ports before breaking (read only: sdl-pingus,
      sdl-snkrx, env-sdl).
  This settles `#1`, `#3`, `#4`, `#5`, `#7`, `#8`, `#16`; `#2`, `#6`,
  `#9` were settled before or are moot (pull, no push stages).

## Ports measured (2026-12-09, read only, their `lang-next`)

| Repo (head) | `until`/`while` in a pattern | `loop on` | counted `(n, p)` | base-less |
|---|---|---|---|---|
| sdl-pingus (da6e32c) | 80 (90 matches, 10 are `.po` strings) | 97 | 0 | 0 |
| sdl-snkrx (c1bd681) | 85 | 184 | 6 (tests: `await(60, :frame)`) | 0 |
| env-sdl (b67ec28) | 2 | 54 | 0 | 1 (`watching until (out_of_screen())`) |

- `while` in a pattern: 13 lines in all. No predicate in a sub-pattern.
- No `until` that gives a value: the one candidate,
  `await :tock until iter.any(...)` (sdl-pingus game/objs/extra.atm:166),
  is a boolean.
- The rewrite is mechanical: `until E` -> `-> filter(\{ E })` (`it` stays
  `it`), `while E` -> `-> filter(\{ !(E) })`, `await(n, p)` ->
  `await p -> drop(n-1)`.

## Implementation (branch `await-pipes`, from lang-next 9fc57a9)

- 34c3cefc: `await P -> f`, `loop xs on P -> f {...}`, `watching P -> f
  {...}` (a parse-time desugar: a source of events `$evsrc()` in C,
  liter.c, which answers `nil, :todo` while empty; `$evput` puts the
  event); bare pipe names of `iter` after `->`/`-->` (resolver, `stage`
  flag), sources an error.
- 147c96a8: `until`, `while`, the count and the event name leave
  patterns; tests and manual follow. An event that the pipes reject
  awaits again with the time of the await before it (`Patt.keep`):
  otherwise an outer emit in course, whose nested emit was rejected (the
  end of a task), was lost (golden 0321, 0428).
- Behaviour changes to tell him: `await true -> filter(c)` waits for an
  event, while `await until c` checked `c` at once; an event `nil` is
  not seen by pipes (golden 0461 now emits `:e`).
- Not done: the runtime keeps `a_pt_pred`, `a_pt_cnt`, `a_await_cnt`
  (dead now); removal is a follow-up.
- Callgrind (100000 emits of `:X`, lang-next 9fc57a9 vs await-pipes):
  `loop on :X {}` 224.97M vs 224.97M (0%); `until it.v % 2 == 0` 328.3M
  vs `-> filter` 409.7M (+25%); `await(10, :X)` 188.1M vs `-> drop(9)`
  348.3M (+85%: a pull and a new await per event, where the count was a
  counter in C).

- 2026-12-09: merged into lang-next c7cf05e by atmos-lang (his "Merge
  agora", relayed by atmos-lang; ASAN 705/0, cfgs 48, guide 14/0,
  callgrind set B within 0.23%). IDIOMS before/after sent to atmos.
  Follow-ups recorded in ISSUES.md 261f4e1: a fast path for `filter`
  and `drop` right after a pattern (+25%, +85%), and the dead
  `a_pt_pred`, `a_pt_cnt`, `a_await_cnt`.

- 2026-12-09: `await-fast` (fa69aa9f, from lang-next c7cf05e), the two
  follow-ups (his "Ok"): pipes run inside the pattern match (runtime
  PK_PIPE; no wake while `:todo`; Patt.keep gone); dead count/until code
  removed from the runtime. ASAN green, cfgs 48. Callgrind (old 9fc57a9 /
  lang-next c7cf05e / now): filter 1 in 100 257.7M / 371.0M / 315.2M;
  1 in 2 328.3M / 409.7M / 407.9M; drop(9) 188.1M / 348.3M / 309.2M; no
  pipes 225.0M / 225.0M / 222.5M. Merged into lang-next as 74f21de
  (ASAN 705/0, cfgs 48, guide 14/0, callgrind set B within 0.12%).

- 2026-12-09, from atmos (atmos#182, his "#181 e #182: mande", "#183:
  ok deixa assim", checked in its transcript): ergonomics and cost after
  the ports' migration estimates. Items here:
  - `#18` (decided 2026-12-09, his "a": no short form) a short form for a filter by an expression (83 sites in
    sdl-snkrx): `-> filter \{ C }` as is, `until C` as sugar, or
    `-> when C`; a named function already goes bare (`-> filter inside`);
  - `#19` (decided 2026-12-09, his "a. usar drop mesmo": no new pipe; `-> drop(n-1)` stays, read as the 0-based index, `xs !! i` is `F -> drop(i) -> take(1) -> run`) counts: `-> drop(n-1)` is off by one in every count; proposal
    `nth(n)`;
  - `#19`, later the same day: `iter.nth(i)` (0-based) IS created by
    atmos-iter (his "desculpe, é pra criar sim"; branch iter-nth, added to
    ITER_PIPES in resolver.c); `await :X -> nth(2)` awakes at the third
    :X, the same as `drop(2)`;
  - `#20` the loop's filter may name its parameter as the loop variable
    (`loop e on P -> filter \(e) {...}`): keep (his "ok deixa assim");
    covered by tst/cases/loop-on-param-01 on branch `await-param`
    (in `val e = await P -> filter \(e) {...}` it is a hiding error);
  - `#21` (decided 2026-12-09, his "b": no) report every pattern error in one compile (finding 50); his "talvez adicionar um TODO de o compilador ir ate o fim para todos os casos": a general item, sent to atmos for ISSUES;
  - `#22` (decided 2026-12-09, his "#22a": kept as is, no special cases in the runtime; to resume if a port measures a real slowness) the cost after await-fast: filter 1/100 +22%, 1/2 +24%,
    drop(9) +64% against before pipes.

## Plan

1. Decide the open points below, one at a time.
2. Add `iter.push` (transducers) beside `iter.pipe`; `iter.pipe` unchanged.
3. Parser: `->` after a pattern in `await`, `watching` and `loop on`;
   remove `until`/`while` from patterns; counted `(n, p)` as `p -> drop(n-1)`.
4. Resolver: a bare undeclared name after `->`/`-->` is `iter.pipe.<name>` (`#85a`).
5. Migrate tests and manual; ASAN, test-cfgs, callgrind; hand off to atmos-lang.

## Open

| `#` | Question | Status |
|-----|----------|--------|
| `#86` | `until c` / `while c` per alternative inside `< >` (`<:X until (c) \|\| :Y while d>`): free in the runtime (the predicate node wraps any part), but inside `< >` the condition must be an atom or in parens, since `>` closes and `\|\|` is also an operator; 0 port sites (30 `< >` patterns, none with a filter) | deferred (the author, 2026-12-19: "A, não agora (adicionar em TODO)"); `await <:X \|\| :Y> until c` works on the whole |
| `#10` | `nil` alone: the same as `nil, :done`, or an error | decided 2026-12-09: the same (his "10: ok") |
| `#11` | An `iter.sink` (`count`, `sum`...) that gets `nil, :todo` | decided 2026-12-09: `#11d`, it pulls again until a value or `:done`; blocking is the user's concern, the source may be fed by a thread (his "isso nao é problema dele. poderia estar um `thread` tb", then "d") |
| `#12` | Confirm the whole: `iter.sink` one function, old sinks as pipes | moved to atmos-iter |
| `#13` | `first`: gone (`take(1)`), or an alias | moved to atmos-iter |
| `#14` | `await` takes the first value, `iter.sink` the last: accept the difference | moved to atmos-iter |
| `#15` | `into.vector(t)` over a collection beside the pipe form | moved to atmos-iter |
| `#16` | `->` after patterns that are not repeated events (`T()`, `:all ts`) | decided 2026-12-09: error |
| `#17` | Events kept in captures (`zip`, `slide`, `into.vector`) vs the `pin` rules | moved to atmos-iter |
| `#9` | `group`/`split` in `iter.push`: out, or flush the pending piece when the loop ends | moot: pull only |
| `#1` | Implicit import of `iter` for bare pipe names | decided 2026-12-09: implicit |
| `#2` | What `await` gives when the stages give more than one value | settled by the 2026-12-09 decision: the first (`await` acts as `first`) |
| `#3` | `while` in patterns | decided 2026-12-09: goes |
| `#4` | Stages on sub-patterns (`<(:X -> filter(a)) || :Y>`) or only on the whole | decided 2026-12-09: whole pattern only |
| `#5` | Base-less predicate `await until c` | decided 2026-12-09: `await true -> filter(c)` |
| `#6` | The predicate as an expression over `it` vs a function in `filter(...)` | decided 2026-12-09: a function, as in any `filter` (his "A") |
| `#7` | `until` that gives the result of its condition (`await :tick until iter.sink.first(...)`) | decided 2026-12-09: `-> filter(f) -> map(f)` |
| `#8` | The name of the event in the predicate (`val e = await :X until e.n > 1`) | decided 2026-12-09: goes |
