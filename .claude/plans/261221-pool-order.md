# Order of the tasks of a pool (session `atmos-pool`, 2026-12-21)

Asked by `atmos` for ray-lessmilk: sprites become tasks, and the draw
order is the order of the tasks in the tree. Phaser recycles slots
(`getFirstExists`), and moves sprites at run time (`bringToTop`).

## Facts

1. Manual: a pool is traversed at its position, its tasks in the order
   they were spawned (manual "Tasks" traversal); a task that ends leaves
   the pool (no holes, no slots); in a `loop`, an aborted task is not
   visited and a spawned one is; in an `emit`, a spawned task does not
   awake in the same traversal. Nothing on reordering a pool.
2. Ports: sdl-snkrx and sdl-pingus have one pool per layer, declared in
   the order of drawing; sdl-flare and doom sort in the engine. No port
   recycles slots (ray-lessmilk `lib/particles.atm` keeps a vector).

## Decisions of the author

- A (2026-12-21): neither fixed slots nor only the order of creation: a
  parametric rule of insertion, and a sort for pools.
- A.1 (2026-12-21): the rule is a comparator given to the pool,
  `tasks(n, f)`; `sort(ts)` reorders the pool by the same function.
  The author: "função comparadora, e sort pela mesma função".
- A.2 (2026-12-21, revised the same day): the new task enters the pool,
  at the place `f` gives, when its first step ends (its first `await`):
  `f` sees it initialized (the fields its body sets before that). During
  the first step only the task itself can tell it is not in the pool
  (`loop` over `ts`, `#ts`, `emit @ts`); a task that ends in its first
  step never enters. It counts in the limit of `tasks(n)`, and belongs to
  the pool (aborted with it), from the spawn. The author: "Faria sentido
  entrar no pool somente depois do await?", then "sim, com os dois
  detalhes". (First answer, replaced: at the start of the spawn, `f`
  seeing only the tag.)

- B (2026-12-21): no move of a task within or between pools; within a
  pool, a key and `sort(ts)` (as `bringToTop`); between pools, a port
  declares the layer up front and spawns there (Save the City). Asked
  whether plain pools would do, the author kept the function and the
  sort: "B sem mover tasks; mantém a função e o sort".

- C (2026-12-21): a `sort` in reaction to an `emit`, while the pool is
  being traversed, leaves the rest of that traversal undefined, as a
  `sort` inside a `loop` ("C2").

- D (2026-12-21): the sort of a pool is `vector.sort(ts [, f])`, which
  accepts a pool as it accepts a slice: with no `f`, the function of the
  pool; with `f`, that one. No new name ("vector.sort aceitando pool").
  Where this file says `sort(ts)`, read `vector.sort(ts)`.

## Reading confirmed by the author (2026-12-21, "os pontos 5 a 7 estão certos")

- `f(new, old)`: the new task goes before the first task `old` (from the
  start) for which `f(new, old)` is true; else at the end.
  `\{true}` puts it first, `\{false}` last (the default: the order of
  creation). Ties keep the order of creation (stable).
- `sort(ts)` is the pool rebuilt by inserting its tasks again, in their
  current order, with the rule: a stable sort for an order; `\{false}`
  keeps the pool, `\{true}` reverses it.
- `getFirstExists`: the port gives each task the least free slot number,
  `f = \(a,b) { a.slot < b.slot }`.

- `loop` over the pool: a task spawned in the body is visited only if it
  falls after the current one; a `sort` in the body leaves the rest of
  the walk undefined (as moving keys of a table).

## Next

Nothing changes in the compiler or the ports here. The manual
("Tasks", the traversal paragraph, the `:tasks` iterator) and the
runtime (`node_add` with the rule, `sort` deferred or not while
`trav>0`) are for `atmos` to hand to the session that implements it.

## B confirmed after the trial (the author, 2026-12-22, in `atmos`: "A")

ray-lessmilk tried Save the City on lang `pool` with a top pool declared
up front: it works (traces and 108 screenshots identical), but the city
that changes layer becomes two tasks. Asked whether this reopens B, the
author kept it: no moving of a task within or between pools. It is one
case in 12 games, and ray-lessmilk main already solves it with the city
as a record, drawn by a task at each place.
