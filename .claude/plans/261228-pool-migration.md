# Migration: a pool hides its tasks (atmos-pin#40)

For the sessions of the ports. The change is on branch `pin-pool` of
`ia-atmos/lang`, taken from main. It reaches main once atmos-lang merges it,
after the ports are ready. The plan is in `261228-pool-hides.md`.

## What changed

1. A task of a pool is void as soon as it terminates (`t ?? ::void::`); it
   no longer waits for the end of the pool. Its fields and its final value
   end with it. A use of a field raises `invalid access : void task`.
2. What only the task held goes with it. A table of its `pub` that
   something else also holds (`tween(t.rect)`, a name `val r = t.rect`)
   ends with the pool, as before: the pin does not say who owns a value,
   so a shared one is kept until the block ends.
3. A void task keeps its identity. `==`, `tag`, `emit @t` (which does
   nothing), `mute`, `await t` and `watching t` (which end at once) work
   on it. `t ?? ::done::` and `t ?? ::void::` are true, and
   `data.status(t)` gives `:done` or `:done.aborted`. Any other label in
   a `??` raises.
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
8. `await t` of a task of a pool that already ended returns at once with
   nothing (it gave the final value before). Only who awaits it while it
   runs, or `await :any`, gets the values.
9. The final values leave the task whole, also what of its fields they
   refer to (`return (pub.r)` arrives alive and unpinned).
10. If two trails await the same pool, both get the values, and only one
    may `pin` them; the other uses a `val`.
11. In the payload of an event, a task of a pool may have ended in the
    same step (`emit @b :collided, a` after `a` ended in its reaction).
    Test `other ?? ::void::` before reading a field.

## How to migrate

| Before | After |
|---|---|
| `set x.k = t`, `set v[+] = t`, `set var = t`, with `t` of a pool | `set :out x.k = t`, `set :out v[+] = t`, `set :out var = t` |
| `[t, u]`, `[k=t]` with tasks of a pool | an empty table, then `set :out` |
| `[a, b] ++ ts1 ++ ts2` to walk several pools | a table of the pools, walked pool by pool, e.g. `Collisions(as, bs)` of the lessmilk kit, or `pico.Collisions` of env-pico (9dd36386) |
| `val t, v = await :any ts ; t.x` | read `x` before the end, or return it: `return x`, then `val _, x = await :any ts` |
| `t.x` after `t` may have ended (a loop body that awaits) | `if !(t ?? ::void::) { t.x }`, or `watching t {...}` |
| `val t = spawn @p T() ; t.result`, where `T` ends in its first step | give `T` a table for the result, declared beside the pool (not in a block inside it, which is `unexpected pinned value`), or do not use a pool |
| `emit @t :x ; t.answer`, where `t` may end in its reaction | the same: a table for the answer, beside the pool |
| `val _, o = await :collided ; o.id` | `if !(o ?? ::void::) { o.id }` |

## Sites found by atmos-lang (a floor)

From a logging runtime on main (each refused place logged, the run goes
on) over the tests of each port, and a search by text. Lent tables of a
`pub` are not logged.

- doom: `rows.atm:95` (`act`, not mechanical), `specials/movers.atm:37`,
  `weapons.atm:869`. With these three, 54 of 54 shareware tests and 22 of
  Freedoom pass on `pin-pool`.
- sdl-flare: `ai.atm:489` (`task = pub` in a constructor),
  `combat.atm:617`, `loot.atm:87`, `94`, `299`.
- sdl-tux: `badguy.atm:95`, `780`, `792` (a constructor),
  `object.atm:280`, `session.atm:51`, `81`, `279`, `350`, `651`, `679`,
  `1002` (mostly `set life.byid[id] = pub`), and `session.atm:815`
  (`emit @t :hit ; t.resp`, not mechanical).
- pico-lessmilk: `Connected/play.atm:83`, `84`, `City/play.atm:91`. The
  lent tables (`Connected/play.atm:100`, `Holes/main.atm:238`, `256`)
  need no change: they end with the pool.
- env-sdl: `exs/rocks/battle.atm:80` (`++`), `83` (reads a task that
  ended).
- env-pico: `tst/collisions.atm:15` (`other.id` of a task that ended in
  the same step), `exs/storm/collisions.atm:45`.
- sdl-pingus: `playfield.atm:27` (stops there on `pin-pool`; others may
  follow).
- By text only: env-iup `exs/7guis/cells.atm:192`, `213`; pico-frescogo
  `tela.atm:190`; ray-lessmilk `box_jump/play.atm:104`; env-web
  `exs/rocks/rocks-06` to `09` (`++`).
- None: sdl-snkrx, env-uv, env-posix. Not run: env-ray, pico-1oom,
  pico-endless, pico-slides, env-esp32.
