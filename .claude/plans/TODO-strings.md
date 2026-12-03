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
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Settled by `#8a` (2026-12-01): strings are keys by identity, as any reference; names are tags; text dictionaries use `tag(s)` |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Skipped by the author 2026-12-01 ("Pular essa"); open, not to put again unless he asks |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Decided 2026-12-01: `#5a` (his answer: "A") |
| `#6` | The migration: one step or two (tags, then strings), on a branch, measured on the ports | Decided 2026-12-01: a long-term plan, nothing now (his answer: "É só um plano de longo prazo. Nada agora"); `#6a` and `#6b` stay recorded below |
| `#8` | `==` on strings: by identity as vectors (content by a function), or by content | Decided 2026-12-01: `#8a` (his answer: "#8a") |
| `#9` | Packed vectors of other primitive types (integers, floats, booleans), as an implementation of the vector part | Later; after `#8` |
| `#10` | Slices of strings (views with no copy), pending in `atmos-slices` (its `#6`). Marked pending only, at the author's request (2026-12-01: "Outro ponto para discutir são os slices, pendente em atmos-slices. Marque somente como pendente agora") | Pending; not to discuss now |
| `#11` | A constructor as an index (`t@"x"`, `t@[]`): a compile error, as in `==` (`#8a`), since no later lookup can match a new value | Decided 2026-12-01: `#11a` (his answer: "#11a") |
| `#12` | `==` on strings in general: an error for any string operand, identity by a function (`rawequal`/`raw.equal`), and `??`/`match` by content | Decided 2026-12-03: `#12b` (his answer: "#12b. consult atmos-libs, raw.* already proposed"); the part on `??` moved to `#13` |
| `#13` | `??` (and `match`) on strings: the rule of vectors (a pattern is a prefix), whole content, or identity | Put to the author 2026-12-03 |
| `#7` | Literals of strings: fresh at each evaluation, as `[...]` (`L-b`), or frozen (`L-a`) | Decided 2026-12-01: `#7a` (his answer: "#7a") |

## A. Waiting for the author (one at a time)

- `#13` `??` on strings. His remark (2026-12-03): "?? nao sei se deve
  comparar conteudo assim. ele compara assim pra vetores? talvez sim faca
  sentido". Yes: on tables `a ?? b` holds when every field of `b` is in
  `a` with `a@k ?? v` (manual, "Equivalence"), so `[1,2,3] ?? [1,2]` is
  true. Applied as is to a string, a vector of bytes, a pattern becomes a
  prefix: `"lootbox" ?? "loot"` is true, and `"x" ?? ""` too. The ports
  have 778 string literals as `match` patterns (mostly words read from
  data files, sdl-flare, sdl-snkrx); with a prefix rule the order of the
  cases decides.
  - `#13a` (recommended) Two strings match when their bytes are equal
    (same length): the rule of vectors restricted to strings, since a
    text pattern means a word, not "has these bytes". A literal string
    is allowed as a pattern.
  - `#13b` The rule of vectors as is (prefix).
  - `#13c` Identity, as `==`: every string literal pattern becomes an
    error by `#11a`'s rule; `match` on text goes through `to.tag(s)`.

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
    keeps `A_STR_OF(v)->s` (136).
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

## C. Notes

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
