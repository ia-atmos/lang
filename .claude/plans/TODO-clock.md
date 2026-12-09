# TODO of the session `atmos-clock`

Time in Atmos: who emits it, when, and how it is scaled. Moved here from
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

## Index

| # | Item | State |
|---|------|-------|
| #1 | The moment the time is emitted within a frame. Options: (a) always by the runtime before `step` (today's rule; breaks the order input, `:frame`, time, `:draw`); (b) the environment calls a runtime function inside `step` at the point it wants (e.g. `atm_env_tick()`), the runtime decides the amount (elapsed since the last emission, or what `sleep` returned); if `step` does not call it, the runtime emits before `step` as today; (c) split `step` in two (`step` before, `post` after the time) | Open, to the author. Recommended (b) |
| #2 | Time every frame with no timer pending | Likely answered by `atmos-envs#20` (`loop us on :clock` is a pending `await :clock`); check the `us` of `:frame`, which the environment computes itself |
| #3 | Fixed frame times in tests (`*_ATM_FRAMES`) | Open. With #1 (b) the function could take an optional amount (nil: the runtime's); or tests emit time themselves (`--test` runs no loop) |
| #4 | Time scale per scope: a task or pool has a clock factor, nested factors multiply, applied as `:clock` descends the task tree (e.g. game paused or slowed while its menu runs in real time) | Direction under discussion; feasible (atmos-lang) |
| #5 | Syntax and API of the factor: where it is set (on the task value, a pool, a statement), its type (real, rational), read back | Open, after #4 |
| #6 | Pause (F=0): no tick reaches the scope; does `await :clock` inside get 0 or nothing? | Open |
| #7 | The carried fraction when F changes: kept or reset | Open |
| #8 | Cost per node of a factor (memory, time in the descent) | Open, to atmos-lang once #5 is settled |
| #9 | What replaces `sdl.clock(f)` and its SNKRX use (factor set in `:frame`, same frame) | Follows from #1 and #4 |
| #10 | Migration of env-pico and env-sdl off the deviation | After #1..#9; through atmos-envs |
