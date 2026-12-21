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
- A.2 (2026-12-21): the new task takes its place at the start of the
  spawn, before its body runs: `f` sees only its tag (and the fields of
  the others); what depends on its fields waits for a `sort(ts)`.

## Proposed reading (to confirm)

- `f(new, old)`: the new task goes before the first task `old` (from the
  start) for which `f(new, old)` is true; else at the end.
  `\{true}` puts it first, `\{false}` last (the default: the order of
  creation). Ties keep the order of creation (stable).
- `sort(ts)` is the pool rebuilt by inserting its tasks again, in their
  current order, with the rule: a stable sort for an order; `\{false}`
  keeps the pool, `\{true}` reverses it.
- `getFirstExists`: the port gives each task the least free slot number,
  `f = \(a,b) { a.slot < b.slot }`.

## Open

- A task inserted before the current one of a `loop` is not visited;
  a `sort` inside a `loop` leaves the rest of the walk undefined.
- B: moving a task within its pool or to another pool.
