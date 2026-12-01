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
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Settled by `#8a` (2026-12-01): strings are keys by identity, as any reference; names are tags; text dictionaries use `tag(s)` |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Skipped by the author 2026-12-01 ("Pular essa"); open, not to put again unless he asks |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Put to the author 2026-12-01 |
| `#6` | The migration: one step by `atmos`, after a branch of `atmos-lang` with the error of `#1`, measured on the ports | Waits for `#1` to `#5` |
| `#8` | `==` on strings: by identity as vectors (content by a function), or by content | Decided 2026-12-01: `#8a` (his answer: "#8a") |
| `#9` | Packed vectors of other primitive types (integers, floats, booleans), as an implementation of the vector part | Later; after `#8` |
| `#10` | Slices of strings (views with no copy), pending in `atmos-slices` (its `#6`). Marked pending only, at the author's request (2026-12-01: "Outro ponto para discutir são os slices, pendente em atmos-slices. Marque somente como pendente agora") | Pending; not to discuss now |
| `#7` | Literals of strings: fresh at each evaluation, as `[...]` (`L-b`), or frozen (`L-a`) | Decided 2026-12-01: `#7a` (his answer: "#7a") |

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
- `#5` The tag of a table (`atmos-tag`: a field of the header, a string
  or nil today), now that a tag is a type (`#1a`) and a string a mutable
  vector (`#2b`).
  - `#5a` (recommended) A tag or nil. `set t.tag = "T"` and `[tag="T"]`
    with a string are errors (`invalid tag : expected tag : got
    string`); `tag(s)` converts. `X.load` reads `:T [...]` and `tag=:T`;
    a string in a field `tag` of data is an error too. The ports write
    `tag = ...` in about 21 constructors and set it in 3 places, all
    with tag literals or a copied tag (`set c.tag = obj.tag`).
  - `#5b` A tag or nil, and a string assigned is converted with
    `tag(s)` silently: no breakage, but a hidden conversion.
  - `#5c` Any value, as the Lua reference keeps it (a key).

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

- `#7` (2026-12-01): `#7a`. `"abc"` is a constructor, as `[...]`: a new
  mutable string at each evaluation, and a constructor for the error of
  `#8a`; the compiler may pass a shared constant to a callee that only
  reads and does not keep it.

- `#4` (2026-12-01): skipped ("Pular essa"). Open, with `#4a` (no
  char type) recommended; not put again unless he asks.

## C. Notes

- Counts are by regular expressions over shallow clones, read only; the
  commits are in section 4 of the material.
- `atmos-slices#6` (views of strings) depends on `#2`: with `S-c` a
  view of a string is a view of a vector of bytes.
