# A pool hides its tasks (atmos-pin#40)

Decided by the author on 2026-12-28: model B, "exigindo :out", and "++ em
pool deveria ser erro". This file is the plan of the implementation. The
discussion, and the measurement on the ports by atmos-lang, are in the row
#40 of `TODO-pin.md`.

Base: lang main bf46a9d1. The work goes on a branch `pin-pool` taken from
lang-next (plan #73). atmos-lang merges it once the ports are ready, since
the change breaks them.

## The rules

1. A task of a pool has its own scope, which is its life. When it
   terminates it is void at once (`t ?? ::void::`). It does not wait for
   the end of the pool.
2. Its fields and its final value end with it. What only the task held
   goes at once; what something else in the block also refers to (a table
   of its `pub` that another task holds, or a value of another owner) is
   retired to the pool and ends with it, as before. Changed on
   2026-12-28 after a defect found by atmos-lang: the pin does not say
   who holds a value, and freeing all that the task referred to at its
   end killed values of other owners in the block of the pool.
3. A void task keeps its identity. `??`, `tag`, `==`, `emit @t`, `mute`,
   `await t` and `watching t` still work, and `await` and `watching` end
   at once. A field (`t.x`, `t.pub`) raises `invalid access : void task`.
4. `await :any ts` gives the task, already void, and then its final
   values. The values are moved to the awaiter: they come out unpinned,
   as from a block, and may be pinned there. The end of a task goes to
   one trail only, so a move is sound.
5. A place (a field, an index, a `var`) that refers to a task of a pool
   uses `set :out`, in any scope, as for a named task. A plain `set`
   raises `invalid assignment : task of a pool : expected set :out`.
   Names are not places: a `val`, the variable of a `loop`, a parameter
   and a capture refer to the task with no mark.
6. `++`, `<++` and `++>` over a pool raise
   `invalid concatenation : unexpected pool`. So does any other copy of
   its tasks into a table: `xto.vector(ts)`, `xto.table(ts)` and
   `xval.copy(ts)`, to be checked one by one.
7. A named task (`pin t = spawn T()`) is unchanged: it is done but not
   void until its block ends.

From env-pico (9dd36386, `pico.Collisions`), two consequences of rules 1
and 3, to state in the manual:

- An `emit @t` at a void task is a no-op. A reaction of `a` may end `b`
  before `emit @b`, and that emit must not raise.
- A void task may arrive as the payload of an event
  (`emit @b :collided, a` after `a` ended in its reaction). A receiver
  that reads `other.rect` must test `other ?? ::void::` first, or else
  `Collisions` must test `a` between the two emits.

Open, for the author:

- (a) Decided by the author on 2026-12-28 ("Erro no construtor,
  exigindo set :out"). A constructor that holds a task of a pool, such as
  `[w, now || later]` in sdl-tux, raises
  `invalid constructor : task of a pool : expected set :out`. The
  rewrite is a table built empty and filled with `set :out`. One site.
- (b) The modes. The proposal is that rules 1 to 6 hold in every
  `ATMOS_PIN` mode, `off` included, as the other task rules do.

## Runtime

- **Termination of a task of a pool.** Where the status becomes `T_DONE`
  and the end is delivered, for a task with `pool != NULL`:
  1. Deliver the end. For `await :any`, `pay_any` moves the values: it
     unpins them and gives them away, as `pay_task(t, 1)` does, instead
     of copying them with `pay_rets`.
  2. Then `clr_task(t, depth of the pool)`. This sets `gone`, finalizes
     what the task holds and was pinned with it (`clr_deep`), and clears
     `fields` and `ret`.
- **`task_free_held`.** The branch that retires a field to the pool goes
  away, because nothing outlives the task any more.
- **`a_pdepth`, `node_adepth`.** For a task of a pool they stay at the
  depth of the pool. Names and captures are checked as today, and a void
  task is safe in any place.
- **Stores (rule 5).** Every path that writes a dynamic value into a
  place gets one test, `v.type==A_XTASK && A_TASK_OF(v)->pool!=NULL`:
  - `a_setindex_x`, which is the slow path (`a_setindex` lets only
    static values through its fast path);
  - `a_pin_set`;
  - the assignment of a `var`;
  - `t@+ = v`.

  `a_out_chk` already accepts a task of a pool.
- **Constructors (item a).** `a_tab_field` and the paths of the coder
  for table constructors raise for a task of a pool.
- **Concatenation (rule 6).** `a_cat`, `a_cat_set` and `a_cat_in`
  (`ops.c`, the `A_TASKS` case near line 765), and the `xto` and `xval`
  conversions that walk a pool into a table.
- **Already in place:** the access to a field of a void task
  (`a_is_dead_i`, `gone`, `invalid ... : unexpected void task`), `??`
  with `::void::`, and `await` and `watching` on a void task.

## Compiler

For item (a), the constructors of tables need one runtime test per
dynamic field, not a static one. The checks of rules 5 and 6 are at run time, since the type of a
value is not known when the program is compiled.

## Tests (`tst/cases`)

- `pool-void-01`:
  - a task of a pool that terminates is `?? ::void::` at once;
  - `t.x` after its end raises;
  - `tag`, `emit @t`, `mute`, `await t` and `watching t` on it pass.
- `pool-void-02`: `val t, v = await :any ts` gives `t` void and `v`
  unpinned, `pin w = v` passes, and a table `v` that the task built
  leaves with no copy.
- `pool-void-03`: a table of the `pub` held by another task, as the
  `rect` of a tween, is dead after the end of the task.
- `pool-out-01`:
  - `set t.k = task of a pool` raises, `set :out t.k = ...` passes;
  - `var` and `t@+` behave the same way;
  - a `val`, a loop variable and a capture need no mark.
- `pool-cat-01`: `++`, `<++` and `++>` over a pool raise, and so do the
  conversions of rule 6.
- The cases already in the suite that use the old meaning (a field of a
  done task of a pool) are updated where the change is intended.
- `ATMOS_ASAN=1 make test` and `make test-cfgs` (48 configurations).
  callgrind on the benchmarks, by atmos-lang: the store test sits on the
  slow path and should cost nothing measurable.

## Manual

- Pools: a task of a pool is void at its end, and the lifetime of a pool
  is now separate from that of its tasks.
- Dead Values: `::void::` comes at once for a task of a pool.
- `set :out`: required for a task of a pool in any place.
- `await :any`: the task is void, and its values are moved.
- Concatenation: a pool is not an operand.
- A migration note for the ports, in the form of `261127-out-migration.md`.

## Ports

Through atmos. These are the sites from the measurement of atmos-lang,
which is a floor:

1. **Collisions of rocks**: env-pico `exs/rocks/battle.atm` (in progress
   with env-pico, which moves it to the model of `Collisions` of the
   lessmilk kit), env-sdl `exs/rocks/battle.atm`, and env-web
   `exs/rocks/rocks-06` to `09`.
2. **doom** `game/rows.atm:94`, `act`: the task ends inside its spawn, and
   its result is read at once. Give the task a table for the result.
   This is not mechanical.
3. **21 places** become `set :out`: doom, env-iup, pico-lessmilk,
   env-pico, sdl-flare, sdl-tux, and the four `var`.
4. **Tables of a `pub` lent to another task**: pico-lessmilk Connected
   (`dot.rect`) and Holes twice (`t.rect`, `box.rect`). Use
   `watching t`, or copy the table.
5. **The capture of Connected** uses `watching dot`.

Order:

1. Rule 6 alone (`++` over a pool), since rocks already leaves `++`.
2. Rules 1 to 4, termination.
3. Rule 5, stores.
4. Item (a), constructors.
5. Manual, migration note, merge, ports.
