# TODO of the session `atmos-types`

A type system for Atmos: optional or gradual in general, mandatory for
microcontrollers (with `atmos-mcu`). Opened 2026-12-31 at the author's
request. Material: `261231-types.md`.

## Index

| # | Title | State |
|---|---|---|
| #1 | What a type means at run time, at the border with untyped code | decided by E5 (2026-12-31): gradual, the border is tested, so not #1a; shallow (#1b) or deep (#1c) for tables still open |
| #2 | The base: Pallene for the semantics, Teal for the type language | recommended; waits for #1 |
| #3 | `nil`: explicit (`T?`) or in every type, as in Teal | decided in the review D4 (2026-12-31): no `T?`; a typed place never holds `nil`, what may be `nil` is `:?` |
| #4 | How a record is declared, and whether a constructor with no tag fits it | the declaration decided by E11 (2026-12-31): `type :Pos = [x :number, y :number]`; the constructor with no tag still open |
| #5 | The match of a clause is looser than a type (`x :number` accepts the tag `:number`; `p :Pos` accepts the bare tag) | open |
| #6 | The type of an event: where its payload is declared | open |
| #7 | The type of a task: result, fields of `pub` before they are set, labels | open |
| #8 | The strict build: what it refuses, the libraries, small integers in fields | facts received (2026-12-31, `261231-mcu.md` section 8); open, with `atmos-mcu#5` |
| #10 | Records with no counting in the strict build: a value, or a reference bound to a scope (`pin` made static) | open, with `atmos-mcu#6`; the hardest |
| #9 | A type error with no `any` involved: an error or a warning on the desktop | open |

## #1. The border

- `#1a` optional: types are checked by the compiler and erased; no cost, no
  guarantee, no speed, no layout. As TypeScript and Teal.
- `#1b` (recommended) gradual and shallow: the tag of the value is tested
  where it enters typed code, a field when it is read. As Pallene.
- `#1c` gradual and deep: the whole value is checked at the border, with
  wrappers for what is mutable. As the default of Typed Racket.

## Built by examples

The author, 2026-12-31: "vamos construir através de exemplos", from the
simplest up, one example at a time: the session shows the next one only
after he closes the current one ("Eu avanço quando finalizar cada
exemplo"). He restarted the sequence the same day ("Vamos recomeçar"): the
answers below are the ones that hold; those of the first round are kept
after them, reopened.

- E1. `var x = 10` then `set x = "oi"`: a compile error (the author: "2
  Erro de compilação"). A `var` with no annotation takes the type of its
  initial value.

- E2. `var x = 10` then `set x = x / 4`: a compile error (the author: "1
  Erro de compilação"). An integer literal declares `:number.integer`; who
  wants both writes `var x :number = 10`, who wants a float `var x = 10.0`.

- E3. `var x = nil` then `set x = 10`: works, and `x` is `:?`, with no
  annotation (the author, after D4: "Sim, `var x = nil` funciona e `x` é
  `:?`"; before D4 it was a compile error, his "1"). With no `T?`, `:?` is
  the only type that accepts `nil`, so this is the rule of E1: the variable
  takes the type of its initial value.

- E4. The type that accepts anything is written `:?`, by an explicit
  annotation, as in `var x :? = nil` (the author: "2 `:?`"), not `:any`,
  which Atmos already uses in `par :any` and `await :any ts`. It goes with
  `:T?`, "T or nil". Up to here optional and gradual typing are the same.

- E5. `var x :? = "oi"`, `var n = 10`, then `set n = x`: an error at run
  time, at that line (the author: "2 Erro na execução, nessa linha"). The
  compiler inserts the test where a `:?` enters a typed place: gradual
  typing, not optional (`#1`), and with no explicit cast required.

- E6. `func double (x) { x * 2 }` with `double("oi")`: an error at run
  time, at the `*`, as today (the author: "1"). A parameter with no
  annotation is `:?`: the programs of today compile unchanged. No
  annotation is required, and nothing is deduced from the body.

- E7. `func double (x :number) { x * 2 }`: `double("oi")` is a compile
  error, and `double(v)` with `v :?` holding a text is an error at run
  time at the line of the call, before the body runs (the author: "1 A erro
  de compilação, B erro na chamada"). No cast is required at the call.

- E8. `func f () { 10 }`, `var s = "a"`, then `set s = f()`: an error at
  run time, at that line (the author: "2 Erro na execução, resultado sem
  anotação é `:?`"; deducing it from the body "parece exagerado"). In a
  signature, what is not written is `:?`, parameters (E6) and result alike;
  nothing comes from the body. Pallene does not deduce either, but there a
  result with no annotation means no result, which Atmos cannot take.

So far: the semantics of Pallene, but for E6 and E8, where a signature with
no annotation is accepted as `:?` (as TypeScript, Luau, Typed Lua).

- E9. `var x :number.integer? = nil`, then `x + 1`: first a compile error,
  `T?` used after a test (the author: "1"); **revised the same day in the
  review (D4): there is no `T?`**. What may be `nil` is `:?`; a typed place
  never holds `nil`. So `var x = nil` is `:?` (E3), `x + 1` is the
  dynamic operation of today (D3), and `set n = x` is tested (E5). As
  Pallene.

- E10. `val p = [x=10, y=20]`, then `p.z`: shows `nil`, as today (the
  author: "2"). A table with no declared type is a plain `:table`, and its
  fields are `:?`; the shape of a constructor declares nothing. Checking
  comes with declared records. Pallene refuses a constructor with no type;
  the difference is the one of D1 to D3 (code with no types is accepted).

- E11. A record is declared as `type :Pos = [x :number, y :number]` (the
  author: "1"), not `data :Pos = ...` nor `:Pos = ...`. With it,
  `val p = :Pos [x=10, y=20]` then `p.z` is a compile error. `type(v)`, the
  function, stays, with parentheses. Decides the first half of `#4`. As
  Pallene in content (a nominal record, declared at the top), not in
  spelling (`record Point ... end`).

- E12. `val p = :Pos [x=10]`, with `y` missing: a compile error (the
  author: "1 Erro de compilação, todo campo tem que ser dado"). Every
  declared field is given in the constructor, since a typed place never
  holds `nil`. As Pallene.

- E13. `type :Thing = [hp :number, target :?]`, then `:Thing [hp=100]`:
  works, and `t.target` is `nil` (the author: "1 Funciona, campo `:?` pode
  ser omitido"). The reading of E3: where only `nil` fits, nothing is
  written. Differs from Pallene, where every field is initialized, one of
  type `any` included (D6).

- E14. `set p.z = 30` on a `:Pos` with no `z`: a compile error (the
  author: "1 Erro de compilação, só os campos declarados"). A record is
  closed, for reads (E11) and writes. As Pallene.

- E15. **Open.** `f (p :Pos)` called with a `:?` that holds `[x=10, y=20]`,
  a table with no tag. His answer: "1 Erro na chamada, o teste é só a tag.
  Mas só testar a tag garante?", and then "Não resolvemos o 15": the test
  is nominal (the tag, one comparison), and what the tag guarantees about
  the fields is not decided. Facts for it, from Pallene (manual, thesis,
  `coder.lua`): a `record` is a userdata, its type is its metatable (one
  comparison at the border, as our tag), its fields are in a C struct read
  with no test, and it is opaque to Lua, which is why the test guarantees;
  a typed table `{x: integer}` is a plain Lua table, tested only as "a
  table" at the border and then at each read of a field. In Atmos the doors
  to a value tagged `:Pos` are the constructor (checked, E12 and E14), a
  write through a `:?` alias, `tag(v, :Pos)`, `data.load`, `++`, and C.

  The discussion of E15 (2026-12-31): three options for what a declared
  record is on the desktop: (1) the table of today, the tag guarantees the
  fields; (2) the table of today with the declared fields at fixed
  positions, each read tested, nothing to guard (recommended by the
  session); (3) a struct by reference, opaque as in Pallene. On a
  microcontroller it is a struct in all three. Then the author: "Estou com
  uma ideia mais radical. Eliminar refcoumt ao adicionar structs", to be
  discussed in a new session, `atmos-struct`, tied to `atmos-pin`. E15
  waits for it.

The session says, at each example, where the choice leaves Pallene (his
request, 2026-12-31: "Diga quando ficamos diferentes de pallene").

Review of the differences from Pallene, one by one (the author,
2026-12-31):

- D1 (E6), a parameter with no annotation is `:?`, where Pallene requires
  the annotation: kept (his "Mantém, parâmetro sem anotação é `:?`").

- D2 (E8), a result with no annotation is `:?`, where in Pallene it means
  no result: kept (his "Mantém, resultado sem anotação é `:?`").

- D3 (E6), an operation on a `:?` runs as today, tested at run time, where
  Pallene refuses it before a cast: kept (his "Mantém, operações sobre `:?`
  funcionam como hoje").

- D3 (E6), an operation on a `:?` runs as today, where Pallene refuses it
  before a cast: kept (his "Mantém, operações sobre `:?` funcionam como
  hoje").

- D4 (E9), `T?`, which Pallene does not have: **dropped, as Pallene** (his
  "Acho que usar any sem tipos complicados").
- D5 (E5, E7), the test at the border is always automatic: the cases where
  Pallene asks for an explicit `as` are the operations on `any`, which is
  D3, already kept. Nothing else to decide.

The goal, in his words (2026-12-31): "Nosso objetivo é ter velocidade sem
perder o any, mas sem complicar a linguagem". Speed where there are types,
`:?` kept for the rest, and no elaborate types (no `T?`, no unions).

Each next example comes with the recommendation of the session and with
what he chose in the first round (his request, 2026-12-31).

## Built by examples: first round (reopened)

The author, 2026-12-31: "vamos construir através de exemplos", from the
simplest up.

- E1. `var x = 10` then `set x = "oi"`: a compile error (the author: "2").
  A `var` with no annotation takes the type of its initial value: types go
  up from the literals and down from what is expected, an implicit
  declaration (his reading). So code with no annotation is checked too.
- E2. `var x = 10` then `set x = x / 4`: a compile error (the author: "1").
  An integer literal declares `:number.integer`; who wants both writes
  `var x :number = 10`, and who wants a float writes `var x = 10.0`.
- E3. `var x = nil` then `set x = 10`: a compile error, `nil` gives no type;
  one writes `var x :number.integer? = nil` (the author, 2026-12-31: first
  "3", `any`; then, after the opinion of the session, "Sim, E3 passa a ser
  erro"). So a local variable never becomes `any` in silence.
- E3b. The type that accepts anything is written `:?`, as in
  `var x :? = nil` (the author, 2026-12-31: "2"), not `:any`, which Atmos
  already uses in `par :any` and `await :any ts`. It goes with `:T?`, "T or
  nil". Up to here optional and gradual typing behave the same.
