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
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Put to the author 2026-12-01 |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Waits for `#1` |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Waits for `#1` |
| `#6` | The migration: one step by `atmos`, after a branch of `atmos-lang` with the error of `#1`, measured on the ports | Waits for `#1` to `#5` |
| `#7` | Literals, only if `#2` is `S-c`: frozen (`L-a`) or fresh (`L-b`) | Waits for `#3` |

## A. Waiting for the author (one at a time)

- `#3` What may be a key, with mutable strings (`#2b`). In every option
  `t.x`, `[x=1]` and `t@:x` are the tag `:x`.
  - `#3a` (recommended) `K-c`: a string is not a key; `t@s` and
    `set t@s = v` with a string raise `invalid key : string`; a text
    dictionary writes `t@(tag(s))` (about 500 sites in the ports, each
    found by the error). Simple and safe, as Python refuses `bytearray`.
  - `#3b` Strings are keys by content, through a frozen copy made when
    the key is stored (Ruby); a lookup compares bytes. No change in the
    ports' dictionaries, but a hidden copy, and `t.x` and `t@"x"` are
    two different keys with no error.
  - `#3c` Strings are keys by identity (Dynamic Céu): `t@("a" ++ "b")`
    never finds `t@"ab"`. Not recommended.
  - His question (2026-12-01): "A ou C. Pq não permitir strings mas
    permitir outros objetos? Faria mais sentido A se for recusar todos,
    não?" Answered: the rule is that a key matches as `==` matches.
    Tables, tasks and functions compare by identity, so they are keys by
    identity with no contradiction; a string compares by content (`#2b`),
    so by identity (`#3c`) contradicts `==`, and by content it breaks when
    the string changes inside the table. Python refuses `list` for this
    reason and accepts any object. A fourth option was offered:
  - `#3d` Only tags, numbers and booleans are keys; every reference is
    refused (uniform, but a table or a task can no longer index a set).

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
