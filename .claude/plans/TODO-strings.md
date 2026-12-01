# TODO of the session `atmos-strings`

Tags, strings, chars and vectors: a study and a proposal, no
implementation (created by `atmos` on 2026-12-01, `atmos#54`). Material:
`261201-strings.md`. Items are `#N`; from other sessions they are
`atmos-strings#N`. One decision is put to the author at a time, the
recommended option first.

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Whether a tag becomes its own type (`T-b`), with `==` between a tag and a string an error | Decided 2026-12-01: `#1a` (his answer: "#1a") |
| `#2` | What a string is: `S-b` (immutable, not interned, `++=` in place) now, or `S-c` (mutable bytes with the vector API) | Decided 2026-12-01: `#2b` (his answer: "B") |
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Waits for `#8` (his question reframes it) |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Waits for `#1` |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Waits for `#1` |
| `#6` | The migration: one step by `atmos`, after a branch of `atmos-lang` with the error of `#1`, measured on the ports | Waits for `#1` to `#5` |
| `#8` | `==` on strings: by identity as vectors (content by a function), or by content | Put to the author 2026-12-01 |
| `#9` | Packed vectors of other primitive types (integers, floats, booleans), as an implementation of the vector part | Later; after `#8` |
| `#10` | Slices of strings (views with no copy), pending in `atmos-slices` (its `#6`). Marked pending only, at the author's request (2026-12-01: "Outro ponto para discutir são os slices, pendente em atmos-slices. Marque somente como pendente agora") | Pending; not to discuss now |
| `#7` | Literals, only if `#2` is `S-c`: frozen (`L-a`) or fresh (`L-b`) | Waits for `#3` |

## A. Waiting for the author (one at a time)

- His proposal (2026-12-01): "Mas será que queremos == para strings?
  Vetor não tem. Talvez fosse o caso de uma função? Idealmente, gostaria
  que string e vetor tivesse a mesma API. Tipo Haskell, só que com uma
  implementação interna especial para strings. Aliás, a mesma ideia para
  qq tipo primitivo seria bem interessante." Answered: coherent; a
  string is a vector of bytes with packed storage, created by `"..."`,
  printed as text, with the API of vectors. Caveat given: in Haskell `==`
  is structural for lists too, so the analogy points to content for both;
  the precedents for identity are Dynamic Céu (`==` by reference, `===`
  deep) and JavaScript. Opened `#8` and `#9`; `#3` follows from `#8`.
- `#8` `==` on strings.
  - `#8a` (recommended) By identity, as vectors and every reference;
    content by a function (`X.eq` exists, deep; a shallow one may be
    added). To avoid the silent trap, `==`/`!=` with an operand that is
    a constructor (`s == "x"`, `t == []`) is a compile error, since a
    fresh value is never identical to anything: one rule for tables and
    strings. Most of the 527 `== "x"` of the ports are enumerations that
    become tags (`it.key == :Escape`). Then `#3` is settled by the same
    rule: strings are keys by identity like any reference, and text
    dictionaries use `tag(s)`.
  - `#8b` By content for strings and vectors alike (Haskell, Python,
    Erlang): changes `==` of every table, and mutable vectors and
    strings cannot be keys.
  - `#8c` By content for strings only (as written in `#2b`): strings and
    vectors differ in `==`, and strings are refused as keys (`#3a`).

## B. Done by the session

- 2026-12-01: survey of 17 languages, design space and counts over 16
  repositories of `ia-atmos` (`261201-strings.md`); told `atmos`.

## D. Decided by the author

- `#1` (2026-12-01): `#1a`. A tag is its own type `tag`: interned,
  compared by identity, `:x != 'x'`, `tag(s)` and `tostring(t)` convert,
  `X.dump` keeps tags, and `==` between a tag and a string is an error.

- `#2` (2026-12-01): `#2b`. A string is mutable, by reference, a vector
  of bytes with the vector API (`s@i` an integer byte, `set s@i = b`,
  `set s@+ = b`, `set s ++= x`, `vector.*`), bytes packed, `==` by
  content; strings follow the memory rules of tables. `#7` (literals)
  and `#3` (keys) follow from it.

## C. Notes

- Counts are by regular expressions over shallow clones, read only; the
  commits are in section 4 of the material.
- `atmos-slices#6` (views of strings) depends on `#2`: with `S-c` a
  view of a string is a view of a vector of bytes.
