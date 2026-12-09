# TODO: session `atmos-slices`

Slices of vectors with no copy (a view), on the branch `slices` of this
repository, cut from `origin/main` at `afe7c43`. Material:
`261122-slices.md`. Items are `#N`, in order, never reused.

Last update: 2026-12-04.

Coordination, status and questions for the author go to `atmos`
(session_011eECohhJbc4GMpAj3yyeEo, since 2026-11-24, `atmos-lang#119`);
measurements on the ports and merges into `main` stay with `atmos-lang`
(session_011eECogKVQ7ZzmWCoMST2wK). The author paused new work until
next week's credits (2026-11-23): this session waits for his answer to
#1.

## Index of the items

| # | Title | State |
|---|---|---|
| #1 | What a view is to the program: its own kind of value, taken by the operations that read a vector, or a vector everywhere (same `type`, every table operation checks) | asked, 2026-11-22; recommended #1a, its own kind. Prototyped on `slices` with #1a, by the session, to be confirmed (2026-11-25, under the rule "Work with no input", `#95`, after the pause ended) |
| #1c | The type is `table.slice` (its own representation; `v ?? :table` is true by the hierarchy of tags), and `vector.view` becomes `vector.slice` | approved by the author, 2026-11-26 ("Ok"), with a hold: "nao vamos implementar nada ainda. Me acorde na quarta que vem" (2026-12-02). Not implemented: the branch still has `view` |
| #2 | Writes: `set v@k = x` writes the base; `set v@+` and a `set` beyond the length are errors | by the session, to be confirmed |
| #3 | A change of the length of the base: the view keeps its positions (`off`, `cap`), and `#v` is what the base still has of them; a hole is skipped by `loop`, as in a table | by the session, to be confirmed |
| #4 | Life: a view holds its base as a closure holds a capture (by its count; it does not leave the block of a pinned base) | by the session, to be confirmed |
| #5 | Form: `vector.view(t [, i [, j]])`, the indexes of `string.sub` (inclusive, negative from the end, clamped); no syntax | by the session, to be confirmed |
| #6 | Vectors only, no views of strings | by the session, to be confirmed |
| #7 | A view of a view is a view of the same base (offsets added, one level) | by the session, to be confirmed |
| #8 | No copy function beside it: `v ++ []` copies | by the session, to be confirmed |

## The prototype (branch `slices`)

- `rt/atmos.h`, `rt/val.c`: the type `A_VIEW` (`type(v)` is `view`), with
  the layout of a function of three captures (the base, `off`, `cap`), so
  that every walk of the rules of `pin` (pin, adopt, transfer, finalize,
  free) treats it as a closure over its base (`rt/task.c`, the cases of
  `A_FUNC` take `A_VIEW`). `a_view`, `a_view_len`, `a_view_tab`.
- `rt/tab.c`: `a_index`, `a_setindex`, `a_len`, `@#`, `@+` on a view;
  `rt/ops.c`: `a_next` (loop), `a_cat` (`++` copies); `rt/std.c`: the
  functions of `iter` take a view; `rt/lvector.c`: `vector.view`, and
  `vector.join` takes a view.
- Tests `view-01` to `03`, `view-err-01` to `03`. Manual: "Types & Values",
  "Vector".
- Not done: `X.dump` of a view is an error (`invalid dump : unexpected
  view`); deep equality and membership of `X` do not look into a view;
  the C API has no accessor besides the macros.

## Open points, told to the author on 2026-11-26 (not asked yet)

- `vector.sort` on a slice (sorts a piece in place; the length does not
  change).
- `set v@k = nil` as an error: today it leaves a hole in the base, and
  at the last element of the base it shrinks the base.

## On hold (2026-12-03)

- 2026-12-02, the author here, to "#9, implement #1c now?": "nao. vamos
  aguardar".
- 2026-12-03, relayed by `atmos` (atmos#71/#73, `261203-features.md`):
  slices are on hold, he has doubts ("Estou em duvidas sobre slices") and
  decides after the rest is merged. Nothing to implement.
- Told to `atmos` (not asked to the author; it would be #10): the
  prototype 72e869d conflicts with main (lvector.c, std.c, tab.c, the
  manual) and predates the open `next` and `a_next` with a step, so it is
  a sketch to rewrite after `next`. With the tagged combinators of
  atmos-iter #37a, a small form exists: a walk-only, read-only slice as a
  tagged table walked by `next` (no runtime type; `to.vector` copies).
  The runtime type of #1c is only needed for `v@k`, `#v` and writes.
  Recommended: the small one first, #1c when a port needs indexing.
  #8 is superseded (`to.vector(s)` is the copy).

## After lang-next (bytes, `vector.slice` that copies), 2026-12-04

- #10 asked: the name, now that `vector.slice` copies on lang-next. The
  author: "A. what about :slice.table, :slice.bytes? como é um tipo
  proprio, melhor retornar ele como sup. B. o vector.slice continua
  fazendo sentido. sai a operacao de copia e entra a view, certo?"
- So the direction (still on hold, nothing implemented): the type is
  `slice` with the kind of the base as subtype, `:slice.table` and
  `:slice.bytes` (supersedes the name of #1c, `table.slice`); `v ?? :slice`
  is true, `v ?? :table` and `v ?? :bytes` are false, so `vector.*`,
  `string.*`, `iter.*`, `print` and `??` must take a slice explicitly.
  `vector.slice` gives the view (#10b); the copy goes: a shallow copy is
  `[] ++ v` (or `*"" ++ s`), a deep one `xval.copy(v)`.
- Costs noted: a `:slice.bytes` passed to a native as `:bytes e` needs a
  copy (no NUL in the middle of the base); `tst/cases/vector-seq-01`
  relies on the copy only through `++`.

## 2026-12-04, the author on the pending points

- "1. :x.y.dead parece ruim": no `:slice.table.dead`. Recommended back:
  the type stays `:slice.table`; a use of a slice whose base ended raises
  the error of the base (`invalid access : ...`), as any reference to it.
- "2. sobre a sintaxe, usar funcao mesmo ou algo especial": asked back,
  recommended the function `vector.slice(t, i, j)` (no grammar; pipes;
  `t@(i, j)` collides with indexing by an expression).
- "3. dar erro nos casos mencionados": errors for `vector.insert`,
  `remove`, `clear` on a slice; `set v@k = nil`; `&` on a slice; a
  `:slice.bytes` passed to C as `:bytes e`; `set s ++= x` on a slice.
  `vector.sort` on a slice stays accepted (recommended, not an error
  case), to be confirmed.
- Still on hold: nothing implemented.

## #11, the type of dead values (decided 2026-12-04, sent to atmos-lang)

The author ("Ok"): dead data is `:dead.<kind>` (`:dead.table`,
`:dead.bytes`, `:dead.function`, `:dead.tasks`, `:dead.native`; a slice
of a dead base `:dead.slice.table` / `:dead.slice.bytes`); tasks are
`xtask.running`, `xtask.suspended`, `xtask.done`, and `:dead.xtask` out
of scope; `await`/`watching` of any `:dead.*` returns at once. Sent to
`atmos-lang`, which owns `type`, `??` and the ports' 7 uses of
`?? :xtask.dead`. Function form of slices confirmed ("ok, funcao
mesmo"), `vector.sort` on a slice accepted ("sort aceito").

## 2026-12-04, confirmations and syntax

- #2, #3, #4, #7 confirmed by the author ("Ok, confirma").
- Syntax: the author likes `v@(i,j)` ("gostei de v@(i,j)"), asked about
  ambiguity and what `i,j` is. Checked on lang-next (`parser_at`,
  src/compiler/parser.c): `@(` takes one expression and then requires
  `)`, so `t@(i, j)` is a syntax error today: no program has it, no
  ambiguity. `t@((i, j))` stays an index by `i` (parenthesis revert a
  multi-value). Proposed as #12 (sugar for `vector.slice(v, i, j)`).
- #12a decided by the author: `v@(i, j)`, sugar for `vector.slice(v, i, j)`;
  both indexes required; `#` is the last position (`v@(2, #)`); no step
  (`v@(i, j, s)` an error); `set v@(i, j) = x` a compile error; `(i, j)`
  in constructors, spawn pools and emit targets a compile error. He then
  asked whether other languages take `j` inclusive or exclusive (answered:
  0-based languages mostly exclusive, 1-based mostly inclusive; kept
  inclusive, as `loop (a, b)`, `vector.slice` and `@#`, unless he says
  otherwise).
- The author asked (2026-12-04) "poderia obrigar < e =? tanto para loops,
  slices, etc? existem funcoes q dependem de um j tbm?". Checked on
  lang-next: no unary `<` or `=` (unary ops are `-`, `!`, `~`, `#`, `&`),
  so `(a, <b)` / `(a, =b)` are free syntax; a range today is only a
  multi-valued expression, so the marker needs the compiler to see the
  range (loop, `@(i, j)`, `iter.*((a, b), f)`). Functions with an
  inclusive end: `vector.slice`, `vector.find` (last position),
  `math.random(a, b)`; `@#` is the last position. In lang-next .atm files:
  20 range loops, 11 ranges passed to `iter.*`. Asked as #13.
- The author, on #13: "acho que vamos ter que mudar tudo para exclusivo:
  loop, slice, libs, etc". Consequences listed back and the transition
  asked as #14 (not yet confirmed; nothing sent to other sessions).
- #14b decided by the author: exclusive ends everywhere, changed at once
  by `atmos-lang` with a script over the ports (the risk of a missed use
  being off by one in silence was accepted). Sent to `atmos-lang`, told to
  `atmos-iter`. For slices: `v@(i, j)` and `vector.slice` exclusive, to
  the end `v@(2, +)`.

## Implementation (2026-12-04, branch `slices2`, from lang-next 638e7c8)

The author decided `#113a` in `atmos` ("slices pode entrar?", then
"#113a", checked in its transcript): slices go in now. The old prototype
72e869d was a reference only.

- Type `A_SLICE` (`type` `:slice.table` / `:slice.bytes`), with the layout
  of a function of three captures (base, off, cap): the walks of pin treat
  it as a closure over its base (#4). `src/runtime/val.c`: `a_slice`,
  `a_slice_len`, `a_slice_copy`, `a_slice_chk`.
- `tab.c`: `v@k`, `set v@k` (#2: writes the base; `nil` and out of the slice
  are errors), `#`, `@#`, `@+` (an error), `set :out` (an error).
  `ops.c`: loop (#3, holes of a table skipped), `++` and `++=` (a copy;
  `++=` into a slice an error), `??`/`xis.deep`/`xis.sub` by elements.
  `std.c`: `print`/`xto.string` as the elements, `xval.copy` (the kind of the
  base), `iter.*`, `xto.number`/`xto.tag`. `lvector.c`: `vector.slice` gives
  the slice (#10b, #7 flattens), `sort` sorts in place, `insert`/`remove`/
  `clear` errors, `find`/`repeat`/`split`/`join` read a slice as a copy.
  `lstring.c`: `string.*` read a slice of bytes.
- Compiler: `t@(i, j)` = `vector.slice(t, i, j)` (#12a): `#` is -1, `+`
  only as `j` (the end); a step, `set t@(i, j)`, and `(i, j)` in a
  constructor/pool/target are compile errors.
- `&s` is `invalid freeze : slice`; `xval.dump` of a slice is
  `invalid dump : unexpected slice`.
- Tests `slice-01` to `05`, `slice-err-01` to `05`; manual: Types, Indexing,
  Vector, Slices, `type`.
- ATMOS_ASAN=1 make test: rt, lex 36, ast 103, cases 657, golden 443, env 1,
  cli 49, guide 14, all pass; make test-cfgs: 48 configurations.
- callgrind against 638e7c8 (instructions, same outputs): call 0.00%, idx
  +0.05%, wr +0.06%, lpt +0.04%, iter.sum +0.03%, string.format +0.40%,
  split/join/slice +2.29% (a slice object instead of a copy of 6 bytes),
  tag ?? 0.00%, `++=` +0.40%, startup +0.07%.
- Ports (default branches, 16 clones): 0 `vector.slice`, 88 `string.sub`
  still to migrate; 136 reads of `A_STR_OF` in C (natives and envs).
- Put to `atmos` as #15 to #18 (not covered by a decision).

## Rebased (2026-12-04)

The author decided `#114c` in `atmos` (checked: "#114c, confirme o que e",
then "confirmo. significa adicionar slices inteiramente, certo?"): slices
go in full, tables and strings. `slices2` rebased onto lang-next 997f49e
(dead values #11g): a slice that is finalized itself, or whose base is
dead, is dead: type `dead.slice.table` / `dead.slice.bytes`, `await` of it
returns at once, a use of its content is the error of the base (test
`slice-06`; the kind is kept in the field `closed`, as the captures of a
finalized slice are cleared). Held by `atmos` until #15 to #18 are
answered. ATMOS_ASAN=1 make test: cases 659, golden 443, env, cli 49,
guide 14 pass; test-cfgs 48. callgrind vs 997f49e, same outputs: call 0.00,
idx +0.05, wr +0.06, table loop +0.04, iter.sum +0.03, string.format
+0.40, split/join/slice +2.45, tag ?? 0.00, ++= +0.40, startup +0.07 (%).
- #115a (the author, relayed by `atmos`, 2026-12-04): `a_bytes_c(v, &s)`, the
  text of bytes for C with its NUL, an error for a slice of bytes, dead bytes
  or any other value; used by `arg_str` (every native of lang that reads a
  text argument) and `io.lines`; documented in the manual (Native Literals),
  test `slice-07`. The environments move to it at the final merge
  (atmos-envs). `vector.slice` stays a synonym of `v@(i, j)` (the author:
  "não. deixe como sinônimo"). ATMOS_ASAN=1 make test green (cases 660),
  test-cfgs 48.
- The author's answers relayed by `atmos` (2026-12-04): #116a (migration per
  case, `s@(i, j)` on the spot, `*"" ++ s@(i, j)` when kept; atmos-lang's
  reviewslices.py), #117a (the provisional choices accepted), #118b (no
  copy): done. `find`, `split`, `join` (and slices among its vectors),
  `repeat`, `string.upper/lower/words/format`, `xto.tag` read a slice in
  place (a `Seq`: bytes from `base->s + off`, or positions `off + i` of the
  array of the base); `atm_unsliced_x` removed; `xto.number` copies only into
  a C buffer for its NUL. `arg_text` and `a_bytes_c` have inline fast paths.
  Test `slice-08` (both kinds, a slice at the end, empty ones). ATMOS_ASAN=1
  make test green (cases 661, golden 443, env, cli 49, guide 14); test-cfgs
  48. callgrind vs 997f49e, same outputs: call 0.00, idx +0.05, wr +0.06,
  table loop +0.04, iter.sum +0.03, string.format -0.54, split/join/slice
  -3.09, tag ?? 0.00, ++= +0.40, startup +0.06 (%).

## #120a: a_text and `$x:text` (2026-12-04)

From sdl-snxkx finding 26 (a native that tests `v.type == A_STR` turns a view
into "no text" silently). Decision by the author (#120a, via atmos).

- `a_text(v)` (atmos.h): macro over the inline `a_text_st(v, &st)`, slow path
  `a_text_x` (val.c). Mechanism: the runtime has no longjmp (statuses only),
  so it sets the native's `st` to the a_bytes_c error (the first error stays)
  and gives "": the C around it goes on with "", and the `if (st != A_OK)`
  that the compiler emits after every native literal raises.
- `$x:text` (coder.c gen_nat): `a_text(<var>)`. Fits the grammar: `nat_id`
  stops at `:`, the resolver counts only `$id`. Only C ambiguity: a
  conditional `c ? $x:text` with a C name `text`; written `$x : text`.
  No `$id:` in lang or the 16 ports.
- Lang's own C natives already use arg_text/a_bytes_c (no `st` in scope); the
  splice replaces `A_STR_OF($name)->s` in tests native-11/13, repin-01/02.
- Test native-14 (bytes, slice, number, tag, two texts, dead bytes, C goes on
  with "", `$x : text` as C). Manual: Native Literals next to a_bytes_c.
- Gate: ASAN make test (cases 663), plain, test-cfgs 48.

## #121b: xval.copy names the copy of a slice (2026-12-04)

Author's decision (sdl-snxkx finding 27). Manual: Slices and the a_bytes_c
example use `xval.copy(s)`; `*"" ++ s` (bytes) and `[] ++ s` (table) still
copy. The a_bytes_c error hint says `xval.copy(s)`. xval.copy of a bytes
slice made two copies (a_slice_copy, then copy() of the new string): now one
(the new string is the result). A table slice stays deep (a shallow table,
then the deep copy). Test slice-09. Gate: ASAN/plain cases 664, cfgs 48.

## #127a: `#` before an expression in a slice is the length (2026-12-04)

Author's decision (sdl-pingus finding 4). parser.c check_last: in
`t@(i, j)`, `#` is the last position only when `,` or `)` follows it;
otherwise slice_pos parses an expression, so `s@(#s - #suffix, +)` and
`name@(#"prefabs/", +)` work (they were parse errors). Marker forms
unchanged. Test slice-10; manual Indexing. Gate: ASAN/plain cases 669,
cfgs 48.

## #19a: `#` is the end of a slice, `+` leaves slices (2026-12-09)

Author (#19, 2026-12-09): `v@(0, #)` read as "all of v", since `#` is the
size and `j` is excluded. Decision: `#` alone, only as `j`, is the end (the
length of the base, as `#v`); `+` is no longer a slice position (error
"invalid slice : unexpected '+' : the end is '#'"); `#` alone as `i` is an
error ("'#' is only the end"). Outside slices nothing changes: `v@#` is the
last element and `v@+` appends. All but the last is `v@(i, #v - 1)`.
Ports: 26 `@(i, +)` (become `@(i, #)`, same meaning), no `@(i, #)` with the
old meaning. lang: parser slice_pos, manual grammar and Indexing, tests
(every `, +)` -> `, #)`), slice-err-04/06/07.

Merged: #19a in lang-next bfed767 (atmos-lang, 2026-12-09; ASAN cases 711).
