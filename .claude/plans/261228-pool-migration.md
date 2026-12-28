# Migration: a pool hides its tasks (atmos-pin#40)

For the sessions of the ports. The change is on branch `pin-pool` of
`ia-atmos/lang`, taken from main. It reaches main once atmos-lang merges it,
after the ports are ready. The plan is in `261228-pool-hides.md`.

## What changed

1. A task of a pool is void as soon as it terminates (`t ?? ::void::`); it
   no longer waits for the end of the pool. Its fields and its final value
   end with it. A use of a field raises `invalid access : void task`.
2. A table of its `pub` that something else holds (`tween(t.rect)`, a
   name `val r = t.rect`) is void from then on:
   `invalid access : void table pinned at f:N`.
3. A void task keeps its identity. `==`, `tag`, `emit @t` (which does
   nothing), `mute`, `await t` and `watching t` (which end at once) work
   on it. `t ?? ::done::` and `t ?? ::void::` are true. Any other label
   in a `??`, and `data.status(t)`, raise.
4. `val t, v... = await :any ts` gives `t` already void, and its final
   values moved: unpinned, so they may be pinned (`pin w = v`).
5. A place (a field, an index, `t[+]`, a `var`) that refers to a task of
   a pool needs `set :out`, in any block:
   `invalid assignment : task of a pool : expected set :out`. A
   constructor cannot hold one (`[t]`, `[k=t]`). Names need no mark: a
   `val`, a loop variable, a parameter, a capture.
6. A pool is not an operand of `++`, `<++`, `++>` or `++=`
   (`invalid concatenation : unexpected pool`), nor of a conversion into
   a table (`to.vector(iter.filter(iter.v(ts), f))`).
7. Named tasks (`pin t = spawn T()`) are unchanged.

## How to migrate

| Before | After |
|---|---|
| `set x.k = t`, `set v[+] = t`, `set var = t`, with `t` of a pool | `set :out x.k = t`, `set :out v[+] = t`, `set :out var = t` |
| `[t, u]`, `[k=t]` with tasks of a pool | an empty table, then `set :out` |
| `[a, b] ++ ts1 ++ ts2` to walk several pools | a table of the pools, walked pool by pool, e.g. `Collisions(as, bs)` of the lessmilk kit, or `pico.Collisions` of env-pico (9dd36386) |
| `val t, v = await :any ts ; t.x` | read `x` before the end, or return it: `return x`, then `val _, x = await :any ts` |
| `t.x` after `t` may have ended (a loop body that awaits) | `if !(t ?? ::void::) { t.x }`, or `watching t {...}` |
| another task animates `t.rect` | `watching t { ... }` around it, or a copy of the table |
| `val t = spawn @p T() ; t.result`, where `T` ends in its first step | give `T` a table for the result, or do not use a pool |

## Sites found by atmos-lang (a floor)

- `++` over pools: env-web `exs/rocks/rocks-06` to `09`, env-sdl
  `exs/rocks/battle.atm:83` (env-pico is done, 9dd36386).
- doom `game/rows.atm:94` (`act`, not mechanical), and
  `weapons.atm:869`, `specials/movers.atm:37`.
- Places: env-iup `exs/7guis/cells.atm:192`, `213`; pico-lessmilk
  `City/play.atm:91`, `Connected/play.atm:84`; env-pico
  `exs/storm/collisions.atm:45`; sdl-flare `loot.atm:87`, `298`,
  `combat.atm:617`, `event.atm:427`; sdl-tux `session.atm:1001` (a
  constructor); ray-lessmilk `box_jump/play.atm:104`; sdl-pingus
  `playfield.atm:27`; pico-frescogo `tela.atm:190`.
- Tables of a `pub` lent: pico-lessmilk `Connected/play.atm:100`,
  `Holes/main.atm:238`, `256`.
