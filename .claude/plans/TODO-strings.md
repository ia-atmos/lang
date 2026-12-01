# TODO of the session `atmos-strings`

Tags, strings, chars and vectors: a study and a proposal, no
implementation (created by `atmos` on 2026-12-01, `atmos#54`). Material:
`261201-strings.md`. Items are `#N`; from other sessions they are
`atmos-strings#N`. One decision is put to the author at a time, the
recommended option first.

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Whether a tag becomes its own type (`T-b`), with `==` between a tag and a string an error | Decided 2026-12-01: `#1a` (his answer: "#1a"); reopened the same day on his remark, put to him again |
| `#2` | What a string is: `S-b` (immutable, not interned, `++=` in place) now, or `S-c` (mutable bytes with the vector API) | Decided 2026-12-01: `#2b` (his answer: "B") |
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Settled by `#8a` (2026-12-01): strings are keys by identity, as any reference; names are tags; text dictionaries use `tag(s)` |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Skipped by the author 2026-12-01 ("Pular essa"); open, not to put again unless he asks |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Decided 2026-12-01: `#5a` (his answer: "A") |
| `#6` | The migration: one step or two (tags, then strings), on a branch, measured on the ports | Decided 2026-12-01: a long-term plan, nothing now (his answer: "É só um plano de longo prazo. Nada agora"); `#6a` and `#6b` stay recorded below |
| `#8` | `==` on strings: by identity as vectors (content by a function), or by content | Decided 2026-12-01: `#8a` (his answer: "#8a") |
| `#9` | Packed vectors of other primitive types (integers, floats, booleans), as an implementation of the vector part | Later; after `#8` |
| `#10` | Slices of strings (views with no copy), pending in `atmos-slices` (its `#6`). Marked pending only, at the author's request (2026-12-01: "Outro ponto para discutir são os slices, pendente em atmos-slices. Marque somente como pendente agora") | Pending; not to discuss now |
| `#11` | A constructor as an index (`t@"x"`, `t@[]`): a compile error, as in `==` (`#8a`), since no later lookup can match a new value | Decided 2026-12-01: `#11a` (his answer: "#11a") |
| `#7` | Literals of strings: fresh at each evaluation, as `[...]` (`L-b`), or frozen (`L-a`) | Decided 2026-12-01: `#7a` (his answer: "#7a") |

## A. Waiting for the author (one at a time)

- `#1` reopened (2026-12-01). His remark: "De cara, me parece que
  comparar tags e strings não deve dar erro, pois serão usos bem
  diferentes." Since `#8a`, a string literal as an operand of `==` is
  already a compile error, so the ~527 `x == "Escape"` of the ports are
  caught by it; the error of `#1a` only adds the case of a tag against a
  string held in a variable.
  - `#1b` (now recommended) A tag is its own type, and `==` between a tag
    and a string is `false`, as between a tag and a table.
  - `#1a` (decided before) The same, with that comparison an error.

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

- `#1` (2026-12-01): `#1a`. A tag is its own type `tag`: interned,
  compared by identity, `:x != 'x'`, `tag(s)` and `tostring(t)` convert,
  `X.dump` keeps tags, and `==` between a tag and a string is an error.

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

## C. Notes

- Counts are by regular expressions over shallow clones, read only; the
  commits are in section 4 of the material.
- `atmos-slices#6` (views of strings) depends on `#2`: with `S-c` a
  view of a string is a view of a vector of bytes.
