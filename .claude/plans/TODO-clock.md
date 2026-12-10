# TODO of the session `atmos-clock`

Scope (author, relayed by atmos-envs 2026-12-09): ONLY the time scale, a
clock factor per scope in the language (none today; only env-sdl's own
`sdl.clock(f)`). Who emits the time and when stays in atmos-envs. Moved here from
`atmos-envs#22` (2026-12-09). Items are `#N`, local to this session,
never reused. Nothing is implemented: discussion and design only, until
the author says otherwise.

Material: `TODO-envs.md` #22, `261202-envs-sleep-wake.md`,
`261128-clock-int.md`; on lang-next `src/runtime/envs.c`, `task.c`.

Last update: 2026-12-09.

## Facts

- Runtime loop (lang-next): `dt` is the nearest timer, `primary.sleep(dt)`,
  the runtime emits `:clock` (elapsed time), then each environment runs
  `step()`. `sleep` may return the elapsed units (`atmos-envs#19`).
- env-pico (lang-next 67f7ce25) and env-sdl (lang-next 5c69aec) deviate:
  `sleep` returns 0 and `step` emits the time itself, after `:frame`.
  Accepted by the author for now. Their reasons:
  - Scale: `sdl.clock(f)` scales time, fraction carried. SNKRX sets the
    factor in `:frame`; it must apply to the same frame's time.
  - Order: input, `:frame`, time, `:draw`.
  - Time every frame, even with no timer pending (rocks physics,
    `loop us on :clock`, the `us` of `:frame`).
  - Fixed frame times in tests (`SDL_ATM_FRAMES`, `PICO_ATM_FRAMES`).
- The author rejected formalizing the deviation (he wants a lasting
  solution) and rejected a single global time scale.
- atmos-lang feasibility (lang-next 4c1455d): timers are countdowns fed by
  a global integer tick from the root (`emit_tick` -> `emit_top`); leaves
  report their remainder to `CLK_MIN`, and `emit_tick` splits a tick at
  it. A scaled node transforms dt in the descent (floor, fraction carried
  per node); leaves report `ceil(rem/F)` in real units, nothing at F=0.
  Factor on tasks and pools (a plain block is not a node). Nothing blocks
  it.
- Elapsed time is dropped only with no timer and no pending
  `await :clock` (`atmos-envs#20`).

## Users of slow motion today (survey 2026-12-10, mains of ia-atmos)

| Project | Need | How (after the move of env-sdl) | Same as before? |
|---|---|---|---|
| sdl-snkrx | Slow motion of the game (death of the snake, options ramp `PauseTime`), interface in real time | `eng.slow(f)` = `sdl.clock(f)`, global; what must keep moving counts the real `:tick [us]`; freezes use `toggle`; per-enemy slow (`act.slow`) by hand | Tests: 47/47 identical, plain and ASAN (fixed frames). Real runs: with measured frames a timer due before the frame gets its time emitted then, scaled by the factor of the previous frame (env-sdl c7fc6ee), so a factor set in `:frame` no longer covers all the time of its frame |
| sdl-pingus | Fast forward x4, pause | Its own `Clock` task: `loop us on :clock` feeds 20 ms `:tick`s, 4 per 20 ms under fast forward; pause = `mute clock(true)`. No `sdl.clock` | Yes: tests and ASAN pass; time in pieces per frame only accumulates in `late` |
| others (pico-*, ray-*, sdl-tux, sdl-flare, doom, env-*) | none found | | |

SNKRX's own request (its `doc/compiler.md` 1): time for a pool or a task,
to slow one group while the rest runs (original: `dt*slow_amount*main_slow_amount`
for the main group, `dt*slow_amount` for the others).

## Index

| # | Item | State |
|---|------|-------|
| #1 | The moment the time is emitted within a frame, and who emits it | In atmos-envs (author, relayed 2026-12-09): out of this session's scope |
| #2 | Time every frame with no timer pending | Settled in atmos-envs (#20): a pending `await :clock` keeps the elapsed time |
| #3 | Fixed frame times in tests (`*_ATM_FRAMES`) | In atmos-envs: who emits the time and how much |
| #4 | Time scale per scope: a task or pool has a clock factor, nested factors multiply, applied as `:clock` descends the task tree (e.g. game paused or slowed while its menu runs in real time) | Direction under discussion; feasible (atmos-lang) |
| #5 | Syntax and API of the factor: where it is set (on the task value, a pool, a statement), its type (real, rational), read back | Open, after #4. Analogues: `mute` has a task form `mute t(b)` and a block form `mute :X on :T {}`; `context` binds by value with `in C, spawn/tasks(n)/do`; `solo` has only the block form. Proposal: copy `mute`: `clock t(f)` and `clock on :T {}` set by `emit :T [f]`; or bind by value with `in` |
| #11 | Direction of the factor: from outside (like `mute`, knows the target) and/or from inside (like `solo`, slows the rest of the `stage`, a bullet time) | Asked 2026-12-09. Recommended: from outside only |
| #6 | Pause (F=0): no tick reaches the scope; does `await :clock` inside get 0 or nothing? | Open. Precedent: pause by scope already exists both ways: `mute` (from outside: timers stop, resume where they were, a zero tick awakes `await(true)`) and `solo` capturing the time under a `stage` (from inside, the modal). Likely: F=0 is not a factor, pause stays `mute`/`solo` |
| #7 | The carried fraction when F changes: kept or reset | Open |
| #8 | Cost per node of a factor (memory, time in the descent) | Open, to atmos-lang once #5 is settled |
| #9 | What replaces `sdl.clock(f)` and its SNKRX use (factor set in `:frame`, applied to the same frame) | Follows from #4, #5; the moment of the time within the frame is in atmos-envs |
| #10 | Migration of env-pico and env-sdl off the deviation | In atmos-envs |
| #12 | Acceptance for SNKRX's migration from `sdl.clock` to the factor per scope | Decided by the author 2026-12-10: the migration may re-record the tests (`tst/run.sh update`) as relaxation R5 of `doc/relaxed.md`, provided each difference is explained (rounding per node, `ceil(rem/F)` at a tick split, code outside the scope that followed the slowed time) and no test loses what it showed (gold, crit, an attack). Context: `main` already relaxes R1..R4 (approved 2026-11-21, `sdl-snxkx#4`; `exact` 58594e4 keeps the faithful port); criterion: keep what the player sees, not the tick a delay ends in. Adding the factor alone changes nothing (default 1); sdl-pingus does not use `sdl.clock` |
| #13 | A task form of `solo` (`solo t(b)`), raised by the author by symmetry with `mute` | Sent to atmos-lang 2026-12-10. Its answer: do not add it (breaks the mute/solo duality; the LIFO stack of solos needs a block; no stage above a task in a pool declared outside; an existing task becomes modal by entering `solo` itself on a request, checked on lang main; no port needs it); an IDIOMS entry instead. For the clock: the same argument keeps only the outside forms; a "from inside" factor would be a block said by the receiver. Decision is the author's |
| #14 | Events derived from `:clock`, and where they live (survey 2026-12-10) | sdl-pingus: `task Clock` spawned inside `Game` (`game/game.atm:210`) sums `loop us on :clock` and emits `@:parent :tick`/`:tock` every 20 ms: a factor on `Game` slows them with no change. sdl-snkrx: a task at the top of `eng/eng.atm` (46-71) sums the pieces of `:clock` and, on env-sdl's pass `:advance`, emits `@:global :step [us]` once per frame (physics, movements, springs step on it; one step per frame although the runtime cuts the time at timers). With a factor per scope it would get real time and broadcast it: requirement of SNKRX's migration (with #12): the summer moves into the scope of the game and emits `@:parent :step` (another for the interface if it needs one). Consequence for the model "an event counts as a step under the factor" (`clock <:frame> t(f)`): it does not serve SNKRX, whose step is on `:advance`. Usage counts (approx., `git grep`): env-ray `:frame` 199 / `:clock` 0; sdl-flare 11/0; sdl-tux 2/0 (frame-driven, fixed step); sdl-snkrx 19/3 with 146 timers; sdl-pingus 5/12 |
| #15 | Smaller alternative to a factor in the language: the program scales time itself (as sdl-pingus's `Clock`, but for timers too): `mute <:clock> game(true)` takes the subtree off the global time (works on lang main, checked 2026-12-10), and a task emits `emit @game (us*f)` | The author doubts the factor primitive is worth it alone (2026-12-10). Blocked today by "invalid emit : expected global" (task.c:2428, 4813: CLK_MIN, CLK_LATE global; not by mute). Asked to atmos-lang 2026-12-10: allow `emit @t (us)`; does it reach a target muted with `<:clock>`; rule for CLK_MIN/late/the next deadline when nested in a global tick; cost vs. the factor per node atmos-lang's answer (2026-12-10, lang main 95d9a269): feasible, ~30-40 lines (aimed `emit_tick(n, us)`, save/restore CLK_MIN/CLK_TICK/CLK_LATE, two refusals lifted). An emit aimed at a muted task itself is silenced; at a task inside a muted pool it is not: shape = game in a pool, `mute <:clock> ps(true)`, feed `emit @game us`. Limits: the root cannot convert the subtree's nearest timer (it does not know f): exact for f <= 1 (spurious wakes only), LATE timers for f > 1 unless the feeder runs every frame; the feeder's `loop us on :clock` makes non-frame environments poll; subtree timers fire inside the feeder's reaction (order differs). The factor per node is right for any f, no polling, no feeder; costs a field per node, a scaled report in leaf_clk, syntax. Its recommendation: aimed emit if only slow motion in frame environments; factor if fast forward or non-frame environments matter |
| #16 | Why a local time emit is refused, as discussed by the author in atmos-lang (relayed 2026-12-10; atmos-lang no longer discusses the clock; atmos-stmts, session_011eECohcJxmZfKsnC1dDfuZ, now has context, mute, stage/solo) | CLK_MIN is one global minimum, recomputed only by the timers a tick visits. Example: `a` outside awaits 10ms, the game inside awaits 50ms; a naive `emit @g 5ms` makes the minimum 45ms and `a` fires 35ms late. Fix: save the minimum, run the subtree fresh, keep the smaller; timers outside did not move, so it stays a correct lower bound. Left: the subtree's minimum is in its own time (early wake for f < 1, late for f > 1); a muted subtree is not visited by later global pieces, so its timers advance only when fed (the feeder polls with `loop on :clock`). Recommendation unchanged (aimed emit for slow motion in frame environments; factor per node for any f, no polling) |
| #17 | The author's solution (2026-12-10): no factor in the language; the program scales. (1) the feeder outside wakes on every `:clock` (one frame of lateness for f > 1 and polling in non-frame environments accepted); (2) the subtree is off the global time with `mute <:clock> g(true)`; (3) `emit @v (us)` allowed only if v or an ancestor is muted with `<:clock>` (else error), and the target's own mute does not silence it; (4) timers under a `<:clock>` mute do not feed the global CLK_MIN, while inside `emit @v (us)` the subtree splits at its own nearest timer (CLK_* saved/restored), so `loop { await(10ms) }` fed 30ms fires three times. No per-node computation, no value returned by emit | atmos-lang (2026-12-10, lang main 95d9a269): feasible, ~100-130 lines + 6-8 tests. (3) a flag `mutes_time` computed at `mute` by a dry match of a number (no pattern, `<:clock>`, `<:number>`, `<!:draw>` count; `<:X>` does not); the check walks v's ancestors; the fed tick skips v's own mute only. (4) `leaf_clk` walks to the nearest time-muted ancestor A: none -> global CLK_MIN; A = the subtree being fed -> local minimum; else nowhere; only while some time mute exists (a global count); a "currently feeding" flag is wrong (a timer started outside g during a fed tick would be late). New rule: self-feeding is an error (a feeder under g would recurse): "invalid emit : the time of a subtree is fed from outside it". Nested fed subtrees work; `await :clock` in g gets the fed pieces with local late; env side unchanged. Note: the ancestor walk in `leaf_clk` is the core of a factor per node too, so both solutions are now close in runtime size; the difference is the surface (no factor syntax) and the accepted polling/lateness |

## Status

2026-12-10: the author: "muito confuso, nao vamos fazer nada por enquanto". Nothing to implement; the design of #17 (and the factor per node as its alternative) stays as a record. SNKRX keeps `sdl.clock`.
