# TODO of the session `atmos-strings`

Tags, strings, chars and vectors: a study and a proposal, no
implementation (created by `atmos` on 2026-12-01, `atmos#54`). Material:
`261201-strings.md`. Items are `#N`; from other sessions they are
`atmos-strings#N`. One decision is put to the author at a time, the
recommended option first.

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Whether a tag becomes its own type (`T-b`), with `==` between a tag and a string an error | Decided 2026-12-01: `#1b` (his answer: "#1b"), replacing `#1a` (decided earlier the same day) |
| `#2` | What a string is: `S-b` (immutable, not interned, `++=` in place) now, or `S-c` (mutable bytes with the vector API) | Decided 2026-12-01: `#2b` (his answer: "B") |
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Settled by `#8a` (2026-12-01): strings are keys by identity, as any reference; names are tags; text dictionaries use `into.tag(s)` (was written `tag(s)`; `atmos#77`) |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Decided 2026-12-04: a literal with no type (his answer: "Literal sem tipo"): `s@i` is an integer 0 to 255 (`#4a`); `'c'` is a literal of that integer and `"..."` alone writes strings (the separation of `'` and `"`, his lean) |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Decided 2026-12-01: `#5a` (his answer: "A") |
| `#6` | The migration: one step or two (tags, then strings), on a branch, measured on the ports | Decided 2026-12-01: a long-term plan, nothing now (his answer: "É só um plano de longo prazo. Nada agora"); `#6a` and `#6b` stay recorded below |
| `#8` | `==` on strings: by identity as vectors (content by a function), or by content | Decided 2026-12-01: `#8a` (his answer: "#8a") |
| `#9` | Packed vectors of other primitive types (integers, floats, booleans), as an implementation of the vector part | Later; after `#8` |
| `#10` | Slices of strings (views with no copy), pending in `atmos-slices` (its `#6`). Marked pending only, at the author's request (2026-12-01: "Outro ponto para discutir são os slices, pendente em atmos-slices. Marque somente como pendente agora") | Pending; not to discuss now |
| `#11` | A constructor as an index (`t@"x"`, `t@[]`): a compile error, as in `==` (`#8a`), since no later lookup can match a new value | Decided 2026-12-01: `#11a` (his answer: "#11a") |
| `#12` | `==` on strings in general: an error for any string operand, identity by a function (`rawequal`/`raw.equal`), and `??`/`match` by content | Decided 2026-12-03: `#12b` (his answer: "#12b. consult atmos-libs, raw.* already proposed"); the part on `??` moved to `#13` |
| `#13` | `??` (and `match`) on strings: the rule of vectors (a pattern is a prefix), whole content, or identity | Settled 2026-12-03 by `atmos-libs#11b` (his remark: "#13 ja esta respondido em atmos-libs, acredito eu"): `??` on two strings is equality by content (whole bytes, the `#13a` reading), not the prefix rule of vectors; `??` is owned by `atmos-libs` |
| `#14` | Review asked by the author (2026-12-04): should a string become a vector at all, with or without a char, bytes or UTF-8 | Put to the author 2026-12-04: `#14a` recommended first; after his remark on tags and `&` literals the recommendation changed to `#14d` (a vector, with constant literals). Decided 2026-12-04: `#14d` (his answer: "#14d. Mas ainda com decisões a tomar"); the decisions are `#15` to `#19` |
| `#15` | Constant strings: interned or not, and `==` between two constants | Decided 2026-12-04: `#15a` (his answer: "#15a") |
| `#16` | `++` with strings: a number operand (`"n=" ++ 10` is text today, an element in a vector), a vector operand, `[] ++ "..."` | Decided 2026-12-04: `[] ++ ""` is an error (his "3. []++\"\" Erro"), and a string with a number too (`#16b`, his answer "B") |
| `#17` | A tag made from arbitrary text by `xto.tag(s)`: dots and hierarchy, how `xval.dump` writes it | Decided 2026-12-04: `#17a` (his answer "Acho que #17a então", after `#17e` and its cost `#24`): dots always a hierarchy; a tag of any text, written `:"a b"` in code and data; never collected (decided in `atmos-const`) |
| `#18` | From a constant to a mutable string and back: `*s`, `&e` on a mutable string (copy, in place, or an error) | Decided 2026-12-04: `#18b` (his answer: "#18b. mas vamos discutir"): in place when it is the only reference, an error otherwise; the table half is `#20` |
| `#19` | The name of the type and the conversions (`type(s)`, `s ?? :table`, a vector of integers to text, `into.string` of a vector) | Queued; with `atmos-libs` |
| `#20` | `&e` freezing other types: a uniquely referenced table (a tree), and why a pinned value cannot | Decided 2026-12-04: `#20a` (his answer: "#20a. mas antes me mostre um exemplo que de problema com pin x = &[...]"); not sent yet: the example changed the proposal, see `#21` |
| `#21` | `&` of a pinned value in the proposal to `atmos-const`: release the pin, or an error | Suspended 2026-12-04 by his objection ("perai. essa é a confusao sobre constante vs congelado"): moved to `atmos-const` through `atmos`, with `#20a`, as `#22` |
| `#22` | Constant against frozen, and the pin: a frozen value is dynamic and follows the pin; tags immune; strings and `&[...]` not | Decided by him in `atmos-const` (2026-12-04): static values are nil, booleans, numbers and tags only; every other value is dynamic and follows the pin, strings too; a frozen value stays dynamic. `#21` settled by it: `&t` freezes in place and the value keeps following the pin |
| `#23` | A literal string under `#22`: it is dynamic and follows the pin, so it cannot be one object per site that a pin finalizes (against `#14d`, "built once per site, no block") | Settled 2026-12-04 by the author in `atmos-const` (its `#20`, `#21`): a literal is one object per site and a pin only refers to it; a string made at run time follows the pin |
| `#24` | Settled by `#17a` (2026-12-04): `xto.tag(s)` takes any text again, so a dictionary by text is keyed by `xto.tag(path)` as `#3` said |
| `#25` | The copy `*e` of `#18b`: not in the language (`xval.copy` only) | Decided 2026-12-04 through `atmos` (`atmos#91d`): `*"..."` a mutable literal, not an operator |
| `#26` | What `xto.string(v)` gives now that strings are mutable (part of `#19`) | Decided 2026-12-04 through `atmos` (`atmos#92c`): always a frozen string |
| `#27` | `var s = ""` then `set s ++= x`: the literal is frozen | Settled by `#91d` as `#27b`: an error; the idiom is `var s = *""` |
| `#28` | The name of the type: `string`, `buffer`, `bytes`, `chars` (part of `#19`) | Decided 2026-12-04: `#28i` (his answer "#28i"): the type is `:bytes`; `string.*` keeps only what assumes text, the sequence operations go to `vector.*` (with `atmos-libs`) |
| `#7` | Literals of strings: fresh at each evaluation, as `[...]` (`L-b`), or frozen (`L-a`) | Decided 2026-12-01: `#7a` (his answer: "#7a") |

## A. Waiting for the author (one at a time)

- `#17` A tag made from any text (`xto.tag(s)`, created freely and never
  collected, as decided in `atmos-const`). Two rules are open: whether
  the dots of such a text make a hierarchy (`xto.tag("a.b.png") ?? :a`),
  and how `xval.dump` writes a tag that is not an identifier
  (`xto.tag("a b")`: an error on the branch `tag` today).
  - `#17a` (recommended) One rule for every tag: dots always make the
    hierarchy, whatever made the tag (`:a.b` and `xto.tag("a.b")` are the
    same tag); a tag of any text is written `:"a b"`, in the language and
    in data, as Ruby and Elixir write their symbols and atoms
    (`:"foo bar"`), so `xval.dump` writes every tag and `xval.load` reads
    it back.
  - `#17b` Dots make a hierarchy, and a tag that is not an identifier
    cannot be dumped (the branch `tag` today).
  - `#17c` A tag from text has no hierarchy (its dots are plain
    characters): two kinds of tag with the same name.
  - His answer (2026-12-04): "Uma mistura entre a e b. Me explique".
    Explained: `#17a` and `#17b` agree on the dots (always a hierarchy);
    they differ only on a tag whose name is not an identifier. Two
    independent choices: where such a tag may be written (nowhere, in
    data only, in data and in code), and whether `xto.tag` may make it at
    all. Two mixes offered:
  - `#17d` Dots always make the hierarchy; `:"a b"` is read and written
    by `xval.load`/`xval.dump` only, the language has no such literal
    (a program gets one from `xto.tag`).
  - `#17e` Dots always make the hierarchy; `xto.tag` refuses a text that
    is not an identifier (with dots), so every tag can be dumped as
    `:a.b` and no quoted form exists. Cost: a text dictionary by path
    (`xto.tag("img/a.png")`, `#3`) is refused.

## Recorded options of `#6` (not to put again unless he asks)

- `#6` How the decisions reach the language (`#1a`, `#2b`, `#5a`,
  `#7a`, `#8a`; `#4` skipped, `#9` later, `#10` pending). This session
  does not implement (its brief); by the standing rule, a language
  change is made on a branch, measured on the ports by `atmos-lang`, and
  merged with his approval.
  - `#6a` (recommended) Two steps. First the tags: the type `tag`,
    `tag(s)`, names (`t.x`, `[x=]`, `@:x`) as tag keys, the error of a
    tag against a string, the tag of a table (`#5a`), `X.load`/`X.dump`,
    and the environments sending tags for events and enumerations. Then
    the strings: mutable vectors of bytes (`#2b`), literals as
    constructors (`#7a`), `==` by identity and the compile error
    (`#8a`), strings in the memory rules. The first is needed by the
    second (names must be tags before strings compare by identity), and
    each is measured apart: the first touches comparisons (~527 in the
    ports, 82 `a_strz` in C), the second the memory rules and the C that
    keeps `A_BYTES_OF(v)->s` (136).
  - `#6b` One step with everything: each port and environment migrated
    once, but a larger branch, and two kinds of breakage mixed.

## B. Done by the session

- 2026-12-01: survey of 17 languages, design space and counts over 16
  repositories of `ia-atmos` (`261201-strings.md`); told `atmos`.

## D. Decided by the author

- `#1` (2026-12-01): `#1a`, then `#1b` the same day. A tag is its own
  type `tag`: interned, compared by identity, `tag(s)` and `tostring(t)`
  convert, `X.dump` keeps tags, and `==` between a tag and a string is
  `false`. His reason: "comparar tags e strings não deve dar erro, pois
  serão usos bem diferentes"; a string literal as an operand of `==` is
  already a compile error by `#8a`.

- `#2` (2026-12-01): `#2b`. A string is mutable, by reference, a vector
  of bytes with the vector API (`s@i` an integer byte, `set s@i = b`,
  `set s@+ = b`, `set s ++= x`, `vector.*`), bytes packed (`==` by
  content was written here; replaced by `#8a`, identity); strings follow the memory rules of tables. `#7` (literals)
  and `#3` (keys) follow from it.

- `#8` (2026-12-01): `#8a`. `==` on strings is by identity, as on
  vectors and every reference; content by a function (`X.eq`); `==`/`!=`
  with a constructor as an operand (`s == "x"`, `t == []`) is a compile
  error. `#3` follows: strings are keys by identity; names are tags.
  It came from his proposal (2026-12-01): "Mas será que queremos == para
  strings? Vetor não tem. Talvez fosse o caso de uma função? Idealmente,
  gostaria que string e vetor tivesse a mesma API. Tipo Haskell, só que
  com uma implementação interna especial para strings. Aliás, a mesma
  ideia para qq tipo primitivo seria bem interessante." (answered: in
  Haskell `==` is structural for lists too; the precedents for identity
  are Dynamic Céu and JavaScript; the primitive types became `#9`).

- `#7` (2026-12-01): `#7a`. `"abc"` is a constructor, as `[...]`: a new
  mutable string at each evaluation, and a constructor for the error of
  `#8a`; the compiler may pass a shared constant to a callee that only
  reads and does not keep it.

- `#4` (2026-12-01): skipped ("Pular essa"). Open, with `#4a` (no
  char type) recommended; not put again unless he asks.

- `#5` (2026-12-01): `#5a`. The tag of a table is a tag or nil; a
  string is an error (`tag(s)` converts), in programs and in `X.load`.

- `#6` (2026-12-01): "É só um plano de longo prazo. Nada agora". The
  decisions are a long-term plan: no branch, no migration, no request to
  `atmos-lang` now.

- `#11` (2026-12-01): `#11a`. A constructor as an index (`t@"x"`,
  `t@[]`, `[@("x")=1]`), in a read or a write, is a compile error, the
  same rule as `==` in `#8a`. Found while comparing with other languages
  (page https://claude.ai/artifact/3PJb6Zj9GLqjEMeZDPUgn4).

- `#12` (2026-12-03): `#12b`. `==`/`!=` with a string on either side is
  an error (at compile time for a literal, at run time otherwise);
  identity by `raw.equal(a, b)`, in the module `raw` of `atmos-libs`
  (`atmos-iter#32a`: the native form of the open functions); content by
  `X.eq`. `atmos-libs` told the same day; it answered: no conflict,
  `raw.equal` is the native form of `==` (Lua's `rawequal`), added to its
  table (`TODO-libs.md`); `to.tag(s)` and the global `tag(v)` are two
  functions, both kept; related: `atmos-libs#8` (named parts of `??`). Note: conversion from a string
  is `to.tag(s)` in the plan of `atmos-iter#39a` (the global `tag` of
  `main` reads the tag of a table), not `tag(s)` as written in the
  material.

- `#13` (2026-12-03): settled in `atmos-libs` (`#11b`, "confirmo"):
  `a ?? b = is.type(a, b) || is.tag(a, b) || is.sup(b, a)`, with
  equality of strings by content (citing `#12b`). So two strings match
  when their bytes are equal, and a string literal may be a pattern of
  `match`; the dot prefix of strings (`'x.y' ?? 'x'`) joins `is.tag`
  when tags are a type. Further questions on `??` go to `atmos-libs`.

- `#15` (2026-12-04): `#15a`. A constant string may be shared by the
  implementation, never observably: `==` on strings stays an error and a
  literal as an index too, constant or not.

- `#18` (2026-12-04): `#18b`. `&e` on a mutable string freezes it in
  place when it is the only reference, and is an error otherwise
  (`invalid constant : shared string`; write `&*s`). `*s` gives a
  mutable copy.

- `#22` (2026-12-04, in `atmos-const`, relayed by it): "* estático:
  somente valores não dinâmicos (nil,true,number,etc). a única exceção
  são as tags (lang-next). * dinâmicos: todos os outros. devem respeitar
  o pin, mesmo strings! isso ja deveria ser assim. mais um motivo pra
  separar tags/strings. * dinâmicos congelados: representam uma ideia,
  mas continuam sendo dinamicos." The reasons for frozen values, which he
  confirmed there: threads; an emitted event shared by its receivers;
  data that a module or library exposes; passing internal data with no
  defensive copy; deep and acyclic, reclaimed by counts. The fix of
  strings escaping the pin today went to `atmos-pin`. `#20a` and `#21`
  fit: `&t` freezes in place and the value keeps following the pin. The
  discussion stays in `atmos-const`.
  Consequence for this session: the split proposed under `#22` (a
  literal string and `&[1, 2]` as static) is not his: only tags are
  static. `#14d` said a literal string is "a constant: no block, built
  once per site"; that is now open as `#23`.

- `#4` (2026-12-04): "Literal sem tipo". No char type: `s@i` gives an
  integer 0 to 255 and `set s@i` takes one (the rule of symmetry: a write
  takes what a read gives); `'c'` is a literal of that integer, fixed at
  compile time (as C, Go, Erlang), and strings are written with `"..."`
  only. A string is then a mutable packed buffer of bytes, read as text
  by `print`, `string.*`, `??`, `<` and `++`. Migration: the 1703 literals
  in single quotes of the ports; the 346 longer than one character become
  compile errors (loud), the 1357 of one character change meaning in
  silence (1216 in env-pico: `'!'`, `'%'`, `'#'`, its unit markers).

- `#16` (2026-12-04): `#16b`. `++` of a string and a number is an error,
  as of a table and a string: `"n=" ++ n` becomes `"n=" ++ xto.string(n)`
  (or `string.format`). No trap with `'c'`, which is a number; a byte is
  appended with `set s@+ = 'c'`. The error is at run time, so the ports
  find each case when it runs, not at compile time.

- `#17` (2026-12-04): `#17e`, then `#17a` the same day, when `#24` showed
  that `#17e` left the dictionaries by path with no key. Dots always make
  the hierarchy, whatever made the tag (`:a.b` and `xto.tag("a.b")` are
  one tag); a tag of any text is written `:"a b"`, in the language and in
  data, as Ruby and Elixir write symbols and atoms. To do on top of step
  8a (in `lang-next`): the literal `:"..."` in the lexer, `xval.load`
  reading it, `xval.dump` and `xto.string` writing it for a name that is
  not an identifier (an error today). Tags are never collected
  (`atmos-const`), so a cache keyed by `xto.tag(path)` keeps its paths
  for the whole run.

## C. Notes

- 2026-12-04, `atmos#98` (perf, given by `atmos`): `??` on tags was
  +28.5% against main 5999a74 (memcmp on the text in `a_dot`). Branch
  `tag-is` 5325352: each tag keeps its parent's index (`a_tag_parents`,
  `a_tag_under`), `??` against a tag skips the tests that cannot hold, the
  type test stops at the first letter. Merged into `lang-next` as 8481bac
  by `atmos-lang`: `??` on tags -31.1% against 5eb03ba, -11.5% against
  main; startup +0.9%; the rest within 0.1%.

- 2026-12-04, step b (`#14d`) implemented, asked by `atmos` (lang-next
  adaa16a: 8a+, pin-str with `#88`, frozen values step 3). Branch
  `strings` 15e9522: strings as mutable packed vectors of bytes, frozen
  literals, `&s` in place, `==` on a string an error, constructors in
  `==` and as an index compile errors, `'c'` a byte, `++` of two strings
  only. `ATMOS_ASAN=1 make test` green, `make test-cfgs` 48. Three new
  choices sent to `atmos`, not decided here: `#25` (the copy `*e`, not in
  the language; `xval.copy` meanwhile), `#26` (what `xto.string` gives
  for a string or a tag), `#27` (`var s = ""` then `set s ++= x`, an
  error since the literal is frozen).
  Rebased by a merge of lang-next 41bf43a (2b74c37) and merged into
  `lang-next` as d4f523d by `atmos-lang`: suite and 48 configurations
  green; callgrind: a concatenation loop -68.5%, print -3.6%,
  `string.format` -1.6%, the rest within 1.1%. Port scan (information
  only, ports paused): 405 to 519, mostly `==` with a constructor and
  single quotes of more than one byte.
- 2026-12-04, the author decided through `atmos`: `#91d` (`#25`): `*"..."`
  is a modifier of string literals, a new mutable string at each
  evaluation, `*` before anything else a compile error, a copy is
  `xval.copy(e)`; it settles `#93` (`#27`) as `#27b` (the idiom is
  `var s = *""`); `#92c` (`#26`): `xto.string(v)` always gives a frozen
  string. Branch `strings-mut` (128b520, 2691363) merged into `lang-next`
  as 59bc64d by `atmos-lang`: suite and 48 configurations green, benches
  within 0.07%.
- 2026-12-04, the rename of `#28i` done on branch `bytes` (6ef3664, from
  lang-next 59bc64d): `type(s)` is `:bytes`, messages, native kind
  `:bytes e`, manual section Bytes; merged into `lang-next` as 68ea44f
  by `atmos-lang` (suite and 48 configurations green, benches 0.00%;
  port scan 519 to 546, all from one native `:string` of env-ray). The library
  part was decided in `atmos-libs` as its `#20a` to `#25a` (with
  `vector.repeat`, `vector.slice`, `string.words`; `xto.bytes`;
  `string.join` dropped; no `bytes.*`), to implement there.
- 2026-12-04, `#28i` decided after a discussion of names (`string`,
  `buffer`, `bytes`, `chars`; a type by the frozen flag or by visible
  content; what in `xto`/`string.*` assumes text). His point: `xto.string`
  and `string.format` give text, but `string.join` joins any `:bytes`. The
  library part was sent to `atmos-libs` at his request (`vector.find/sub/
  rep/split/join` for tables and bytes; `string.*` reduced to format,
  upper, lower, split by blanks; `string.len`, `string.byte`,
  `string.join` dropped; `string.char` as `xto.bytes(v)`; no `bytes.*`
  now). `atmos` told; nothing implemented yet.
- 2026-12-04, the author: "devemos chamar de string ou de buffer?". Put as
  `#28` (part of `#19`): `#28a` `string` (recommended), `#28b` `buffer`,
  `#28c` both (`String`/`StringBuilder`).

- 2026-12-04, `atmos-pin` (implementing its `#38`, the end of interning of
  strings, on a branch after 8a+) asked, at the author's request, which
  string decisions are in force. Answered: none of `#12b`, `#8a`, `#3`,
  `#11a`, `#15a` is implemented; they belong to step b (`#14d`, on hold).
  Until then strings keep content semantics: `==` compares bytes and a
  string key is hashed and compared by bytes (as `#82e` says), `??` by
  contents (`#13`). Pointed out: `a_eq` and the fast path `a_tab_place`
  assume interning; tags stay interned and never collected.
  Superseded for keys by the author's `atmos#88` "2" (2026-12-04): in
  `lang-next` (`atmos-pin`, pin-str) a string table key compares by
  identity now, ahead of step b (`#3`, `#8a` for keys); this replaces
  `#82e` ("keep `@("k")=`"). `==` on strings stays by content until
  step b.

- 2026-12-04, step 8a+ done (given by `atmos`; the author's `atmos#82` in
  the session `atmos`: a `xto.string(:x, true)` is "x"; b `??` on strings
  by contents; c `xto.tag(":x")`, `xto.tag("x", true)`, errors otherwise;
  d `string.*` refuse a tag; e `@("k")=` kept; f native kind `:tag e`).
  Branch `tag` e514194 over `lang-next` eac6f08, with `#17a` (`:"a b"` in
  code and data), tags never collected, and the text of a tag kept with
  it (no allocation per conversion). `ATMOS_ASAN=1 make test` green
  (1268 cases), `make test-cfgs` 48. Handed to `atmos-lang`.
  Merged into `lang-next` as c4c3b5f by `atmos-lang`: suite and 48
  configurations green, port scan unchanged; the bench of `%s` of a tag
  went to +2.4% against the base before the tag type (was +12%).

- 2026-12-04, his reading of `#4a` (not a decision; `#4` stays open):
  "se index retorna numero. o que estamos fazendo com string é
  basicamente um array de char que pode ser interpretado depois de varias
  formas diferentes? o \"\" é só um construtor conveniente, mas
  verdadeiramente, uma string é um buffer de char mutavel?". Answered:
  yes. With an integer at each index a string is a mutable packed buffer
  of bytes, and text is an interpretation given by the functions
  (`print`, `string.*`, a library `utf8`, C); it is Lua's and C's view of
  a string, plus mutation. What the type `string` still carries is the
  default reading as text: how it prints, `??` by contents, `<` by byte
  order, `++` as text.
  His next question: "e atribuicao de index? como ficaria consistente?".
  Answered with one rule: a write takes exactly what a read gives, so
  `set s@i = (s@i)` is always valid. With `#4a`: an integer 0 to 255
  (`set s@0 = 72`); a float, a number out of range, a string (even of one
  byte) or any other value is an error. Positions as in a vector, minus
  the holes a string cannot have: `i` in `0..#s-1` replaces, `s@+` (or
  `i == #s`) appends, beyond it is an error, a key that is not an integer
  (`s.x`) is an error; `nil` at the last position removes it, as in a
  vector, and anywhere else is an error. A literal or a frozen string
  refuses every write. The cost in reading (`72` for `H`) is what the
  literal of `#4b` or the char of `#4e` would pay for.
  His next question: "poderiamos ter literais char sem o tipo char. mais
  ou menos como C? uma string de um caractere poderia ser uma coisa ou
  outra dependendo do contexto? fica confuso?". Answered: a literal with
  no type, yes (C, Go and Erlang do it: the literal is the integer, fixed
  when the program is compiled); a one-character string that is a string
  or a number by context, no: Atmos has no static context, so it would be
  a coercion at each operation (`set s@0 = "H"` accepted, and then
  `s@0 == "H"` false or an error), the kind of rule JavaScript and PHP
  are known for. The syntax is the cost: `'a'` is a string today. In the
  ports, 1703 literals use single quotes (5% of 31777), 1357 of them
  with one character already (1216 in env-pico: `'!'` 670, `'%'` 430
  and `'#'` 81, the unit markers of its positions, read in C as
  strings), 346 longer. Options: `'a'`
  for the integer and `"..."` alone for strings (C, Go, Rust, Dynamic
  Céu), with those 1703 to review; or a prefix as Erlang's `$a`, with
  nothing to migrate.
  His lean (2026-12-04): "Acho que faz sentido separar ' e \"", then
  "Como ficaria ' no contexto de string, ex ++?". Answered: with no char
  type, `'c'` is the integer 99 and nothing at run time tells it from
  `99`. Today `++` turns a number into its text (`"n=" ++ 10` is
  `"n=10"`), so `"ab" ++ 'c'` would be `"ab99"`. The three ways out, all
  for `#16`: keep it (the trap, with `set s@+ = 'c'` or
  `"ab" ++ string.char('c')` to append); `++` appends a number as a byte
  (`"abc"`, but `"n=" ++ 10` becomes `"n="` and a line feed: breaks the
  idiom the ports use); `++` of a string and a number is an error (no
  trap, every `"n=" ++ n` takes `xto.string(n)`). Also `print('a')`
  shows `97` and `print(s@0)` a number. Only a char type (`#4e`) makes
  `"ab" ++ 'c'` be `"abc"` and `"n=" ++ 10` be `"n=10"` at once, since
  the run time then knows which is which: this question is the case for
  the type.

- 2026-12-04, from `atmos-const`, decisions of the author there that
  settle `#23` and confirm `#15a` and `#12b`:
  - its `#20`: a literal `"..."`, as `&[...]`, is one object per site,
    with no interning per program;
  - its `#19`: `==` only by identity; `#12b` stands (`==` on strings is an
    error, `raw.equal` the identity, `??` the contents);
  - its `#21` (option 3.3): a pin of a literal only refers to it; the
    literal belongs to the program, as a tag. A string made at run time
    (computed, or frozen by `&`) follows the pin as any dynamic value.
  It was passed to `atmos-pin` (its `#38`). So `#14d` holds as written
  for the literal ("no block, built once per site"), and the rule "only
  tags are static" of `#22` has the literal as its second exception for
  the pin.

- 2026-12-04, from `atmos-const`: the author decided there that a tag is
  never collected, computed ones included ("seria nunca coletar, mesmo
  para tags calculadas. é importante por causa do load, que pode trazer
  'novos tipos'"), so `xto.tag(s)` may create new tags, with no
  "existing only" form. It settles that part of `#17`. The branch `tag`
  needs no change for it: `xto.tag` already takes any text; a tag that
  tags an object is kept for the run (`a_tag_id`), and one that nothing
  refers to is freed and made again equal, which no program can tell
  (identity is by name). Keeping every tag alive would only change the
  memory, and may be done if he wants the rule literal.

- 2026-12-04, step 8a implemented (asked by `atmos`, plan `atmos#73`,
  after the author's answers `atmos#80`: a tag shows with its colon; `<`
  on tags by name; `#`, `++`, `@` on a tag are errors). Branch `tag`,
  one commit b8b06d5 over `lang-next` 53e1986; `ATMOS_ASAN=1 make test`
  passes (lex 33, ast 102, cases 621, golden 443, env, cli 49, guide 14)
  and `make test-cfgs` passes (48 configurations). Handed to `atmos-lang`
  to measure and merge; nothing on `main`. Strings are untouched (step b
  on hold).
  - What it does: type `A_TAG`, interned apart from strings; `:x == "x"`
    is false (`#1b`; the message of `atmos` said "an error", the author's
    decision is false); names (`t.x`, `[x=1]`) are tag keys; `type(v)`
    gives a tag; `xto.tag(s)` and `raw.xto.tag`; `tag(v, x)` takes a tag
    or nil (`#5a`); `xval.load`/`dump` keep tags and strings apart; C:
    `a_tagn`, `a_tagz`, `A_TAG_OF`.
  - Choices of the session, to be confirmed (sent to `atmos`):
    (1) `??` on two strings is equality only, the hierarchy is of tags
    (`'x.y' ?? 'x'` is false); `xis.dot` takes two tags or two strings.
    (2) `xto.tag(s)` uses the text as it is, any text, with no colon
    stripped, so `xto.tag(xto.string(:x))` is not `:x`; a value that is
    not a string or a tag gives nil.
    (3) Nothing gives the name of a tag with no colon: `k ++ v` over the
    keys of a table is an error, and `xto.string(k)` gives `":k"`; four
    tests wrote that and were adapted.
    (4) `string.join` and the other `string.*` refuse a tag, as `++`;
    `%s` of `string.format` shows `:x`.
    (5) A string key shows as `@("k")=` in `xto.string` and `xval.dump`.
    (6) No native kind `:tag` (a C string to a tag) yet.
  - Measured in lang's tests: 531 files changed; 469 expected outputs
    only gained the colon of a printed tag (199 of them golden cases,
    now different from the reference by that colon: a note in
    `tst/adapt.py` and `ADAPTED.md`); about 25 cases changed by rule
    (`:x == "x"`, `type(e) == 'string'`, `"x.y" ?? "x"`, a string where a
    tag is awaited); 8 cases built events or keys with `a_strz` in C and
    now use `a_tagz`.
  - Merged by `atmos-lang` into `lang-next` as c964498 (2026-12-04), its
    suite and 48 configurations green; callgrind against 53e1986: within
    +1.5%, except `string.format("%s", :tag)` +12% (an allocation per
    conversion). Fixed on `tag` as 6d244af (a stack buffer for a short
    name), suite green, handed back to `atmos-lang`. The choices (1) to
    (6) below go to the author as `atmos#82`.
  - 6d244af merged into `lang-next` by `atmos-lang` (ASAN green): the
    bench of `string.format` with a tag is +8.9% against the base before
    the tag type (was +12.0%); what remains is the interning of ":name"
    at each conversion. Its suggestion, not blocking and not done: keep
    the ":name" string in the tag (a field in every `AStr`, or a side
    table). Left as it is: only the conversion of a tag to text pays.
  - What the ports will meet: `a_strz` for a field, an event or an
    enumeration in C; `type(x) == 'table'`; `x == "s"` with a tag;
    `k ++ ...` with a key; `io.read(f, "all")`; every printed tag.

- 2026-12-04, `atmos` (`atmos#77`, the author): the module `to` is
  renamed `into`, so the converter of step (a) is `into.tag(s)` (native
  `raw.into.tag`), not `to.tag` or `tag(s)`. Step 8a (the tag type) is
  in the integration plan, as the base for strings later; the open
  questions of step (a) (below, 2026-12-03) go to the author through
  `atmos` when 8a's turn comes.

- 2026-12-03, `atmos` (`atmos#71`/`#73`, `261203-features.md`): step (a),
  the tag type and `to.tag`, is step 8a of the integration plan, after
  `atmos-libs`; step (b), mutable strings, is on hold ("Estou em dúvidas
  sobre ... strings como vetores"), decided after the rest is merged.
  Nothing to implement. Answered with these points:
  - Since `#180` (main 75663be, 28b06e7) the tag of a value is read by
    `tag(v)` and set by `tag(v, :T)`, and `t.tag`/`tag=` is an ordinary
    key. So `#5a` reduces to: `tag(v, x)` accepts a tag or nil; the
    error on `[tag="T"]` no longer applies. The converter is
    `to.tag(s)`, not `tag(s)`.
  - Step (a) stands alone: strings stay immutable and keys by content;
    `#8a`, `#11a`, `#12b`, `#7a` belong to step (b). With step (a) only,
    names (`t.x`, `[x=]`) become tag keys, so `t.x` and `t@"x"` are two
    keys: the main breaking point of step (a), with the event names and
    enumerations sent by C (82 `a_strz`).
  - Not yet put to the author, for step (a): `to.string(:x)` (recommended
    `"x"`), `print(:x)` (`x`) against `X.dump`/`data` (`:x`); `<` on tags
    by name; `#`, `++`, `@` on a tag an error; `is.prefix` on tags folds
    into `is.tag`.
  - Conflict for step (b): main 88901ab (`atmos-iter#29b`) makes a loop
    over a string give one-byte strings, while `#2b` gives `s@i` an
    integer byte; it is the skipped `#4` (char), and `it == "l"` in that
    test is an error under `#12b`.
  - `atmos-const`: until step (b), strings stay constant values; with
    (b), a string literal is a constructor, so a constant string would
    be `&"..."` as `&[...]`.

- Counts are by regular expressions over shallow clones, read only; the
  commits are in section 4 of the material.
- The optimization of `#7a` (his question, 2026-12-03: "what are the
  common cases for the optim? wonder if worth it"). The 18514 string
  literals of the ports, by context: stored in a constructor 41%, an
  argument of a user function 27% (the callee may keep it: no sharing
  without analysis), format string of `string.format` 5%, operand of
  `++` 5%, `print`/`io.write` 5%, `match` pattern 4%, assigned to a name
  3%, `==` operand 2% (an error by `#12b`), other library calls 1%,
  `throw`/`error`/`assert` 1%, other 5%. Sharable with no analysis:
  about 21% of the sites; the hot ones are format strings and `print` in
  per-frame code. Answered: not worth it now; it cannot be observed, so
  it may be added after a measure.
- `atmos-slices#6` (views of strings) depends on `#2`: with `S-c` a
  view of a string is a view of a vector of bytes.
