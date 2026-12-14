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

- data#5, the author 2026-12-14 ("1, mas ainda vamos discutir o *
  novamente"): the copy is not a keyword: it stays the function
  `data.copy(v)` only. What becomes of the sign `*` (the copy `*e` at
  the borders of threads and locks, the start of a line) is NOT settled
  by this: he will discuss `*` again (data#4, and the borders).

- data#9, the author 2026-12-14 ("1"): both exist. The move into a
  thread (the thread owns the value, writes in place, and gives it back
  by its result), and the lend (freeze before, `&x` in the list,
  unfreeze after: the thread only reads), the lend with no mechanism of
  its own. He then asked about the move (one reference? the way back?
  only threads? a keyword? what it does? its meaning? an example):
  answered in the chat; the spelling is data#2.

- data#2, the author 2026-12-14 ("1"): the move in a thread is the
  keyword `move x`, in the list and on the last expression:
  `thread (move big) { ... ; move big }`. It does not depend on what is
  decided for `*`. He also asked what `clin = A_THR_MARK` is: answered
  in the chat.

## Open

- data#3 what is made inside a lock belongs to the box with no copy.
- data#4 `*`: the start of a line, and what the sign keeps at the borders
  (the author: to discuss again).
- data#6 the names.
- data#7 unfreeze takes its value from a place, or is refused on globals.
- data#8 one deep copy; sharing inside a copy.
