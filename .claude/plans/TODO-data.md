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

- data#7 in discussion (2026-12-14). Three options shown: (1) in place,
  only a `var` or a field (a `val` never); (2) in place, only a global
  `val` refused; (3) takes the value from its place. The author asked
  where the property "a global `val` is read with no counted reference"
  comes from (atmos-threads#4c.1, 2026-12-02; atmos-const#8a), and then
  questioned it: "questiono essa decisão de diferenciar capturas locais
  e globais". Facts given to him: the frozen flag of a function is
  computed at compile time only (`closed_all`, `expr_konst` in
  resolver.c), not at run time; the same static rule could cover a
  closure whose captures are all `val`s with a known frozen value. New
  item data#10.
- Correction by the session: a capture is a reference to the BOX of the
  variable, not to its value, so it does not show in the count of the
  value (`&(big)` passes with `big` captured). The unfreeze of a
  captured local is safe today only because a closure is never frozen.

- data#10, the author 2026-12-14 ("sim, closure com val congelado é
  congelada"): a closure whose captures are all `val`s with a known
  frozen value (the same syntactic rule as for a global: a literal,
  `&[...]`, a frozen function, an `&` expression) is a frozen function.
  No difference between a global read by name and a captured local. It
  changes atmos-const#8a and atmos-threads#4c.1: told to `atmos`. To
  solve in the implementation: a frozen closure that a thread still
  runs after the block of its captures ended (as a dead frozen table:
  its contents go with its last reference). Nothing implemented.
  Consequence for data#7, as presented to him with the option, to
  confirm: every `val` may have an uncounted reader, so option 2 is no
  longer safe; option 1 (a `val` is never unfrozen).

- data#7, the author 2026-12-14 ("dois estados, constante e
  congelado"), after his question "se valor & fosse diferente de um
  freeze, então não teria esse problema extra?": mutability has three
  states. Constant: a literal (`&[...]`, `"abc"`), or a value declared
  with `&`; never unfrozen; what a frozen function may read by name.
  Frozen: by `freeze x`; `unfreeze x` gives the writing back, in place,
  in any place (a `val` included); a frozen function does not read it
  by name. The promise "for ever" is a bit of the value, not the word
  `val`. Not chosen: one frozen state with `val` never unfrozen; the
  unfreeze that takes the value from its place. It opens data#11 and
  data#12.

- data#13 (is the freeze needed at all?), the author 2026-12-14. His
  questions: was it made for threads (yes, in origin: atmos-const was
  opened by atmos-threads on 2026-12-02), is it useful with no threads
  (the constant state yes; the reversible freeze almost not), does the
  move replace it (not for several threads reading one value at the
  same time). "Minha vontade é tirar o freeze completamente"; shown
  what is lost; then: "O exemplo de mapa compartilhado, eg para cálculo
  de a-star é interessante. Vamos manter freeze e unfreeze com ressalva
  de que só existe para esse caso específico." Decided: `freeze` and
  `unfreeze` stay, documented as existing for that one case: data built
  at run time that several threads read at the same time with no copy,
  and that is written again afterwards. data#7 stands (he asked again
  "podemos então diferenciar constante de freezed e recusar unfreeze
  para constantes?": yes, it is data#7).
  Measured here: `&(` is in 13 test files and in no example of `exs`.

- data#11, the author 2026-12-14 ("1: não, constante é só o que o
  compilador vê"): no value of run time becomes a constant. A constant
  is only what the compiler sees: literals (`&[...]`, `"abc"`), the
  libraries, frozen functions. The `&(e)` of today goes; `&e` only
  checks a constant. For a module that exports functions, the literal
  `&[...]` also accepts names of global constants (`&[f=f, g=g]` with
  frozen functions). Lost: a constant table with computed contents
  (`&([x])`): it may be frozen by `freeze`, but a frozen function does
  not read it by name. It changes atmos-const (#10 `&e`, #20a): told to
  `atmos`.

- data#12, the author 2026-12-14 ("constante ou congelado, com o mesmo
  sinal &x"): in the list of a thread or of a lock, `&x` accepts a
  constant or a frozen value: "read with no copy". The lend is
  `freeze m ; thread (&m) {...} ; unfreeze m`. In an expression
  (`val k = &e`) `&` accepts a constant only (data#11).

- `atmos` 2026-12-14, the measure of `&(` in the 16 ports and envs (by
  atmos-lang, fresh clones): 3 uses as a freeze, all tables with
  computed contents, none a table of functions: sdl-pingus
  engine/engine.atm:278 (`pin FONT = &([...font(...)...])`, native
  handles), sdl-snkrx eng/text.atm:22 (`pin TAG_COLORS`, ~45 entries)
  and src/seeker.atm:70 (`pin ELITE_COLORS`, in a function). Under
  data#11 the three need another form (a plain table, or `freeze`);
  none fits `&[f=f]`. data#10: `atmos` asked the author whether to hold
  it until this discussion closes, then implement on `threads`.

- data#4, the author 2026-12-14. He asked whether `*""` copies outside
  threads and why (yes: `a_str_mut(atm_K[n])`, a new mutable string
  with the bytes of the literal at each evaluation, as `[1, 2]` builds
  a new table), then: "Então não precisa do *. O usuário pode usar
  copy". Decided: the sign `*` goes completely, the constructor
  `*"..."` included: a mutable string is `data.copy("abc")`; `*` is
  only the product, also at the start of a line (env-pico compiles
  again). No copy by a sign at the borders of threads and locks. It
  changes atmos-strings (the mutable literal) on main: to tell `atmos`.
  Measured here: `*"` is in 20 test files (30 uses, 7 of them `*""`),
  in no example of `exs`, 12 times in the manual; 18 of the 20 files
  have no `import data`. Open from it: how a value enters a thread as a
  copy (data#14), and whether `data.copy` of a string needs the import.

- `atmos` 2026-12-14, the measure of `*"..."` in the 16 repos (by
  atmos-lang, with the lexer of main): 16 sites in 9 files, 15 of them
  `*""` (the other: ray-lessmilk lib/engine.atm:84, `*"0."`); 3 of the 9
  files import `data`. pico-1oom 5, pico-slides 5, ray-lessmilk 4,
  sdl-flare 1, sdl-snkrx 1. Two sites are `*"" ++ x` (a copy of `x`).

- data#14, the author 2026-12-14 ("2"): a copy enters a thread only by
  a declaration before: `val c = data.copy(t)` then `thread (move c)
  {...}`. The list keeps only names (no name with an initial value).

- data#15, the author 2026-12-14 ("sim, &[...] aceita entradas
  calculadas em execução"), after his questions on the three uses of
  `&(` in the ports ("existem casos elegantes de &()?", "O & apenas
  verifica os valores internos? Pq a tabela de seno não funcionaria?"):
  the constructor `&[e1, e2]` evaluates its entries and checks that
  each one is static or a constant; the table is BORN a constant (no
  object changes state, no walk of counts). With literals only it is
  one object per site; with computed entries it is a new table at each
  evaluation (dynamic: it follows the pin, as `&([...])` today). It
  refines data#11: a constant is born, never made. A table filled by a
  loop (`&(sins())` today) still needs `freeze`, and is not a constant.
  It covers `TAG_COLORS` of sdl-snkrx; the rule of paths into a
  constant is not needed.

- data#3, the author 2026-12-14 ("1"): what is made inside a lock
  belongs to the shared value (`set s.l@+ = [1, 2]`, no mark), and the
  borders of a lock use `move`: in, `lock s (move item, &cfg, k)
  {...}` (`item` is left with nil); out, the last expression is static
  or `move e` (`move s.best` empties the field; `move
  data.copy(s.best)` gives a copy). Design only, nothing run.

- data#8, the author 2026-12-14 ("1"): `data.copy` stays as today: it
  copies everything, deep, and gives everything mutable, the constants
  inside included (`data.copy("abc")` is the mutable string of data#4).
  Sharing inside is not kept (a tree) and a cycle is an error, as
  today. The flat copy of the list of a thread and the deep copy of a
  lock go with the sign `*` (data#4).

- data#16, the author 2026-12-14 ("1: sim, freeze e unfreeze viram
  data.freeze e data.unfreeze"), after his question "Quais precisam ser
  keywords, quais podem ser data.*?": `data.freeze(x)` and
  `data.unfreeze(x)` are functions, as `data.copy`. It revises data#1
  for these two: they do not empty a place, and after data#7 the
  compiler does not need to see them. The only new keyword is `move`.
  Keywords because they empty a place, have a body or await: `pin`,
  `unpin`, `move`, `share`, `unshare`, `lock`, `thread`. For the
  implementation: the function must discount the reference of its own
  call in the check of one reference (not tested).

- data#6, the author 2026-12-14 ("2"): the name is `move`, now, with
  no measure of the ports; a port renames what collides, as pico-1oom
  did with `share`. The other names stay: `pin`/`unpin`,
  `share`/`unshare`, `lock`, `data.copy`, `data.freeze`,
  `data.unfreeze`.

- data#17, the author 2026-12-14 ("2"), after "a pergunta sobre unshare
  é se o await keyword é necessária antes": the wait of `unshare` is
  written: `await unshare s` is required (today `val v = unshare s`
  awaits with no word, and `await unshare s` is a compile error). He
  added, as a doubt and not a decision: "Thread é um bloco. Fico na
  dúvida se deveria precisar" (whether `thread () {...}` should need an
  `await` too): data#18.

- data#18, the author 2026-12-14 ("1"): `thread () {...}` needs no
  `await`: it is a block, as `par` and `watching`. The rule: an
  expression that suspends is written with `await` (`await unshare s`);
  a block that suspends is not.
- 2026-12-14: every item is decided (data#1 to data#18). The result is
  section 6 of `261214-data-ops.md`. Nothing implemented.

- Next step, the author 2026-12-14 ("1"): this session does not
  implement. The design (section 6 of `261214-data-ops.md`) goes to the
  session `atmos`, which distributes it (constants and `*` on main, the
  rest on `threads`); this session stays for questions.

- data#19, the author 2026-12-14 ("precisa de import sim"):
  `data.copy("")` needs `import data`, as any use of `data`; no
  exception for the mutable string. The files that use `*"..."` today
  add the import when they migrate.

- `atmos` 2026-12-14 (it reports the author: "sim, confirma a
  distribuição"): atmos-lang implements the part of main on its own
  branch (with the measure of the ports and a migration script, the
  import of data#19 included), merged by the author; atmos-threads
  implements its part on `threads` after that merge. This session stays
  for questions; they may write directly.

- 2026-12-14, review of `data-main` 23460783 (atmos-lang, the part of
  main), asked by `atmos`: read the diff of src/, built it, ran small
  programs; the manual, the migration script and the tests were not
  reviewed. It agrees with section 6, except one soundness bug:
  `data.freeze(m) ; data.unfreeze(m@1)` is accepted, and a part of a
  frozen value is then written (the holder plus the reference of the
  call is within the limit of the root). The session had told the
  author that the single count might make a mark unnecessary: wrong for
  a function. Suggested to `atmos`: a mark on the root of a freeze,
  `data.unfreeze` only of a root. Small: `data.freeze` of an already
  frozen value with a second name is an error, should be a no-op. Of
  the 7 choices of atmos-lang, for the author as confirmations: the
  results of `to.string` are constants and `&[a ++ b]` is an error (a
  computed string enters a constant as `&[to.string(a ++ b)]`); the
  unfreeze of a mutable or static value is a no-op.

- 2026-12-14: `data-main` fixed (334f2613: the root of a freeze is
  marked, `data.unfreeze` only of a root, freeze of a frozen value a
  no-op); re-checked here with the repro and edge cases: ok. The
  author here: "ok" to `to.string` constant and `&[a ++ b]` an error;
  on the no-op of unfreeze he asked "pq nao erro?", and data#20
  (strict or no-op) was put to him here.
- `atmos` 2026-12-14 (a report of another session, not his words here):
  the author said "sim" in atmos-lang to the three choices, the no-op
  of unfreeze included, and to the merge; `data-main` is merged, main
  15a2b867 (verified here: 334f2613 is an ancestor of origin/main).
  So data#20 stays a no-op, as merged, unless he says otherwise here.
  The ports are being migrated; atmos-threads rebases next.

- data#20, the author here 2026-12-14 ("acho que no-op. faz sentido,
  nao?"): the no-ops stay, as merged: `data.unfreeze` of a mutable or
  static value, and `data.freeze` of a frozen, constant or static
  value, do nothing and give the value. Errors stay for what is unsafe:
  a constant or a part given to `data.unfreeze`, an alias.

- 2026-12-14, asked by the author ("atualize o documento com o estado
  final"): `261214-data-ops.md` rewritten: the final state first (the
  picture, the concepts, the properties, the pairs, the borders, the
  decisions, what is left), with what is on main and what is pending
  on `threads`; the picture of the code before the decisions is kept
  as an appendix.

## Open

(none)
