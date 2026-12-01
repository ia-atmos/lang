# TODO of the session `atmos-strings`

Tags, strings, chars and vectors: a study and a proposal, no
implementation (created by `atmos` on 2026-12-01, `atmos#54`). Material:
`261201-strings.md`. Items are `#N`; from other sessions they are
`atmos-strings#N`. One decision is put to the author at a time, the
recommended option first.

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Whether a tag becomes its own type (`T-b`), with `==` between a tag and a string an error | Put to the author 2026-12-01 |
| `#2` | What a string is: `S-b` (immutable, not interned, `++=` in place) now, or `S-c` (mutable bytes with the vector API) | Waits for `#1` |
| `#3` | What may be a key: `K-b` (names are tags, strings still keys) or `K-c` (strings are not keys) | Waits for `#2` |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Waits for `#1` |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Waits for `#1` |
| `#6` | The migration: one step by `atmos`, after a branch of `atmos-lang` with the error of `#1`, measured on the ports | Waits for `#1` to `#5` |
| `#7` | Literals, only if `#2` is `S-c`: frozen (`L-a`) or fresh (`L-b`) | Waits for `#2` |

## A. Waiting for the author (one at a time)

- `#1` A tag as its own type.
  - `#1a` (recommended) `T-b`: type `tag`, interned, compared by
    identity, `:x != 'x'`, `tag(s)` and `tostring(t)` convert, `X.dump`
    keeps tags, and `==` between a tag and a string is an error (so
    each of the ~527 comparisons with string literals that would turn
    silently false is found by a message).
  - `#1b` `T-b` with `==` between them simply false.
  - `#1c` `T-a`: tags stay strings (today).
  - `#1d` `T-c`: a subtype of string.

## B. Done by the session

- 2026-12-01: survey of 17 languages, design space and counts over 16
  repositories of `ia-atmos` (`261201-strings.md`); told `atmos`.

## C. Notes

- Counts are by regular expressions over shallow clones, read only; the
  commits are in section 4 of the material.
- `atmos-slices#6` (views of strings) depends on `#2`: with `S-c` a
  view of a string is a view of a vector of bytes.
