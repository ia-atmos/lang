# TODO: the operations on data (session `atmos-data`, branch `data`)

The record of the decisions of the author, in order, with his words.
The picture is `261214-data-ops.md`. Items are `data#N`, never reused.

## Log

- 2026-12-14: the session was created by `atmos-threads` at the request
  of the author ("vamos fazer uma sessao nova atmos-data"): all the
  pairs, the goal, syntax or not, exclusive tree, the effect, the
  internals, a minimal example, **whether it exists only because of
  threads**, and the properties of data in the end. Written:
  `261214-data-ops.md`, from the code and from small programs run on
  the branch. Nothing implemented.

- data#1, the author 2026-12-14 ("2"): a keyword per operation, as
  `share x` today; not the one syntactic taker `unpin` feeding functions
  of `data`. The session reads, to confirm in the next items: the
  operations in place (freeze, unfreeze, share, unshare, and the move)
  are keywords on a place; `&` and `*` stay the constructors, `&e` the
  check (his position 2). Whether the copy is also a keyword is data#5;
  the names are data#6.

## Open

- data#2 how the move is written in the list and the result of a thread.
- data#3 what is made inside a lock belongs to the box with no copy.
- data#4 `*` at the start of a line.
- data#5 `data.copy` and a keyword for the copy.
- data#6 the names.
- data#7 unfreeze takes its value from a place, or is refused on globals.
- data#8 one deep copy; sharing inside a copy.
- data#9 the move into a thread, or only the lend.
