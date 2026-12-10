# TODO-marbles

Session `atmos-marbles` (created 2026-12-09 by `atmos-iter`, on the
author's request). Goal: the operators of Rx in Atmos, from the classic
ones to the higher-order ones, as the base of a paper on Atmos as the
unifier of the two models of reactive systems: the functional one
(streams and operators, Rx, FRP) and the structured one (tasks, await,
par, as in Céu and Esterel).

Decisions of the author:
- the examples live in `exs/marbles/`, with a suite of their own
  (`make test-marbles`, part of `make test`);
- the 18 marbles first; the recipes of learnrxjs.io (Type Ahead, Stop
  Watch, games...) are decided later.

Branch: `marbles`, from `lang-next`.

## Examples

Status: works, awkward, or needs a feature.

| # | Rx | Atmos form | Model | Status |
|---|---|---|---|---|
| 01 | map, filter, take | `loop v on :click -> filter f -> map g -> take(2)` | pipes | works |
| 02 | scan | `loop n on <:inc \|\| :dec> -> map f -> scan(0, add)` | pipes | works |
| 03 | distinctUntilChanged | `loop v on :temp -> map f -> dedup(:seq)` | pipes | works |
| 04 | pairwise | `-> slide(2)` | pipes | works |
| 04 | bufferCount(3) | `-> group \{ set i = i + 1 ; i // 3 }` | pipes | awkward (a counter outside the lambda) |
| 05 | merge | `loop e on <:a \|\| :b>` | pattern | works |
| 06 | zip of two events | `loop a, b on <:a \|\| :b> -> pairs(is_a)`, `pairs` written by the user | pipes | needs a feature (a pattern as a source, for `iter.zip`) |
| 07 | takeUntil | `watching :stop { loop e on :tick {...} }` | tasks | works |
| 08 | debounceTime | `loop { e = await :key ; loop { ok, e2 = watching :key { await 300ms } ; until ok ; ... } }` | tasks | works |
| 09 | throttleTime | `loop { await :scroll ; ... ; await 300ms }` | tasks | works |
| 10 | double click | `await :click ; ok = watching 250ms { await :click }` | tasks | works |
| 11 | drag and drop | `d = await :dn ; watching :up { loop m on :motion {...} }` | tasks | works |
| 12 | combineLatest | `par { loop e on :width {...} } with { loop e on :height {...} }`, shared vars | tasks | works |
| 13 | switchMap | `loop { ok, v = watching :query { await Request(q) } ... }` | tasks | works |
| 14 | mergeMap | `loop e on :req { spawn @ts Fetch(e) }` | tasks (pool) | works |
| 15 | concatMap | `par { loop e on :req { queue } } with { loop { serve the queue } }` | tasks + queue | awkward (a queue and an event of our own) |
| 16 | exhaustMap | `loop { e = await :req ; await Fetch(e) }` | tasks | works |
| 17 | timeout, retry, catchError | `loop i in 3 { ok, v = catch true { await Attempt(i) } ; until ok, v }`, `watching 200ms` in `Attempt` | tasks | works |
| 18 | game loop | `watching 1s { par { loop on 100ms } with { loop e on :key } with { loop on 400ms } }` | tasks | works |

## Gaps

| Gap | Example | Owner | State |
|---|---|---|---|
| A pattern is not a value: there is no `iter.on(:X)` to give `iter.zip` two event streams | 06 | atmos-await (syntax), atmos-iter (library) | open: gather more cases before a proposal |
| No pipe that cuts every `n` steps (bufferCount); `group` with a counter does it | 04 | atmos-iter | in progress: `slide(n, s)` with the step required (atmos-iter, 2026-12-10, branch iter-slide); when it lands, 04 uses `slide(3, 3)` and `slide(2, 1)` |
| concatMap needs a queue by hand: a pool that queues the spawns beyond its limit would make it `spawn @ts` | 15 | atmos-lang | open: to discuss |

## Notes for the paper

- The pipes cover the stateless and the windowing operators of one
  stream (01 to 04); the merge of streams is the pattern itself (05).
- Everything with time, cancellation or more than one stream is tasks
  (07 to 18), and reads as the sequence of the gesture: 11 is the steps
  of a drag, where Rx nests switchMap and takeUntil.
- The four higher-order maps of Rx are four control forms: switchMap is
  a `watching` (13), mergeMap a pool (14), exhaustMap a plain `await`
  (16), concatMap a queue (15, the awkward one).
- The two models meet in one line: `loop e on P -> pipes {...}` inside a
  task, as in 01 and 06.
