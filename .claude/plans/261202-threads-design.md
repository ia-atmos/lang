# atmos-threads: the design so far (2026-12-02)

A summary of what the author decided in `atmos-threads` (items in
`TODO-threads.md`). Nothing is implemented ("Nao vamos implementar nada
agora", 2026-11-26).

## Purpose and form

- Computation off the reactive loop (#1). The block is restricted: no
  structured concurrency (no `spawn`, `await`, `emit`, `par`, ...), no
  `pin`; otherwise the non-concurrent part of Atmos.
- Form, as sketched: `val v = thread (&x, *y) { ... }` inside a task.
  The task awaits; the result comes back as the value of the expression.
- Values cross by an explicit list of names, each with a mandatory
  annotation (#4): `&` by reference, `*` by copy. Literals are written
  inside the block. What a name holds is checked when the thread
  starts.
- The block has its own heap, freed when it ends (#2).

## What crosses, and how

| Group | Types | `*` | `&` |
|---|---|---|---|
| immediate | `nil`, `boolean`, `number` | the value | the same |
| constant | `string`, `function` with no captures | refused | yes |
| shared | the new type (#3) | refused | yes, used inside `lock` |
| mutable | `table`, `function` with captures | flat table: copied, its strings and functions by reference; nested table or closure: refused | refused |
| bound | `task`, `xtask`, `tasks`, `native` | refused | refused |

- A function passed by `&` (or inside a copied table) may only reach
  `val` globals whose values are themselves passable by `&`, computed
  by the compiler per function (#4c.1). With `atmos-import#7`, every
  top-level `func` is a `val`, so modules qualify as a whole; `*math`
  works, and `&math` too since the library tables are constant
  (`atmos-table#3`).

- Notation (#4d): `&` by reference, `*` by copy, the same `&` as the
  constant table `&[...]` (`atmos-table#1`), which is deep
  (`atmos-table#2`) and carries a "closed" bit that a thread checks.

## The runtime

- `&`: the program counts the value once at the start (ref++), the
  block never writes its header, the program releases it (ref--) when
  the thread really ends.
- The block skips the headers of what it received by `&`: a test in
  `a_inc` / `a_dec` and in `a_name` / `a_unname_x` (pin's ceiling is
  written on functions too), and in `a_str`. Measured in `a_inc` /
  `a_dec`: +1.2% (tables) to +4.7% (strings), paid by the whole program
  in a build with threads; nothing in a build without them.
- At the start, the block's intern table is seeded with the strings it
  received, so that `==` by pointer holds.

## The shared type (#3)

The author: `lock v { ... }` around every use, with no concurrency
inside. Found: only the header of the shared value needs an atomic
count; nothing may leave the body but copies; a `lock` in the program
that blocks stalls the whole loop (acquiring could be an await of the
task); two values locked in opposite orders deadlock.

## Open

| Item | Question |
|---|---|
| #3a | What a shared value holds |
| | How the result leaves the block (strings and functions made inside are new: copied and interned in the program) |
| | Abort of the task: the thread is abandoned (the reference), its result dropped, the `&` values held until it really ends |
| | When the result arrives: an event of the loop at a defined point |
| | The library inside the block (`print`, `io`): allowed or not |
| | The option of the build, and the boards (ESP32, RP2040) |
