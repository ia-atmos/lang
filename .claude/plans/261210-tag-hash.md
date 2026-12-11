# No quoted tags; `to.tag` with `:name` and `:hash` (2026-12-10)

From sdl-tux (via atmos-lang, 2026-12-10): reject `:"..."` in code.
The author in atmos-lang went further: "a ideia é proibir, sem manter
o to.tag" (no tag with a quoted name anywhere, also not made by
`to.tag`). Resolved with atmos#174 (the flat hash, in TODO.md since
2026-12-09), on the author's "sim, faça o plano".

## Problem

A string key is matched by identity, so a dictionary by text is keyed
by tags: `SAVE.levels@(to.tag(path, true))` (sdl-pingus). A text that
is not a name (`data/levels/a1.pingus`, `Keypad Enter`) can only be a
tag with quotes: `:"data/levels/a1.pingus"`. Forbidding the quotes
needs another tag for such a text: its hash, whose name is plain.

## Decisions of the author

| item | decision |
|---|---|
| quoted tags | forbidden, in code and in data (`data.load`), and never made by `to.tag` |
| a value that is not a string | `to.tag(10, ...)` stays an error ("sim, mantenha erro") |
| `:name` on a text with `:` | an error (`:` is not a name character); the message points to `to.tag(s)` and to `:hash` |
| the hash | one 64-bit FNV-1a, shared with the intern table (see The hash) |
| API | form A, `to.tag(s)` with no mode reads the literal |
| where | this session, atmos-lang ("mantenha aqui"); not atmos-tag (archived) nor atmos-strings |

## API (form A: decided)

| call | result |
|---|---|
| `to.tag(":x")` | `:x`: reads a tag written as code writes it, as `to.number("0740")` reads a literal |
| `to.tag(':"a b"')` | error: there are no quoted tags |
| `to.tag("x", :name)` | `:x`; `to.tag("a.b", :name)` is `:a.b`, a subtype of `:a` |
| `to.tag("img/a.png", :name)` | error: `invalid argument to 'to.tag' : expected a name (letters, digits, _ and .) : use :hash for any text` |
| `to.tag("img/a.png", :hash)` | `:h` + 16 hex digits, e.g. `:h7f3a92c4e1b05d6` |
| `to.tag("x", :hash)` | also the hash (`:hash` always hashes; it is not `:x`) |
| `to.tag("", m)` | error, as today |
| `to.tag(10, m)`, `to.tag(10)` | error: expected a string |
| `to.tag(s, true)` | gone: an error that names `:name` and `:hash` |
| any other mode | error, as `to.number` with a mode that is not a number type |

Decided by the author (2026-12-10, "A, e to.tag(s) sem modo lê o
literal"): form A, over (B) `true` for the name plus `:hash` and (C) a
separate `tag.hash(s)`. The mode says what it does, as
`to.number(v, :number.integer)`; with no mode, `to.tag(s)` reads the
written form, as `to.number(s)` reads a literal.

## The hash

- One function `a_hash64(s, n)` in `src/runtime/str.c`: 64-bit FNV-1a
  over the bytes (offset 14695981039346656037, prime 1099511628211).
  It replaces the 32-bit FNV-1a `hash` of `str.c`: the intern table of
  strings and tags uses its low 32 bits (`AStr.hash` stays 32 bits, so
  `tab.c` is unchanged), and `:hash` uses all 64 (the author,
  2026-12-10: "sim, atualize o plano"). 32 bits are enough for a
  table, where a collision costs a probe, but not for an id, where it
  merges two texts in silence (about 0.3% for 5000 texts, against
  about 1 in 10^12 at 64 bits). The order inside the intern table
  changes; it shows in no output (to check with the suite).
- Written as `h` + 16 lowercase hex digits. Fixed across runs, builds
  and platforms, so dumps of hashed tags load back as the same tags.
- A collision of two texts gives one tag. At 64 bits it is negligible
  for the sizes of the ports (thousands of keys). A plain name of the
  same shape (`h` + 16 hex) collides only if written so on purpose.
- `print` and `to.string` show the hash, not the text: the text is
  not kept (keep it beside the key when it must be shown).
- A hashed tag has no hierarchy (no dot in its name).
- Never collected, as every tag.

## Changes in lang

| place | change |
|---|---|
| `src/compiler/lexer.c` (~369) | `:"` is a compile error: `invalid tag : a name is made of letters, digits, _ and . (for any text, to.tag(s, :hash))` (wording to confirm with the author, as every new compile error) |
| `src/compiler/coder.c` | drop the escaping of quoted tag names |
| `src/runtime/str.c` | `a_hash64` (declared in `atmos.h`) replaces the static 32-bit `hash`; interning takes its low 32 bits |
| `src/runtime/std.c` `std_to_tag` | modes `:name` and `:hash`; drop `true` and `tag_unquote` |
| `src/runtime/val.c` `tag_quote` | gone: every tag name is plain |
| `src/runtime/lload.c` `tag()` | `:"` is an error in data |
| `src/runtime/atmos.h` | C API: `a_tagz` of a name that is not plain is refused (a check in debug, or a new error); a `a_tag_hash(s, n)` for C code |
| `string.format` `%t`, dump | no quoted form |
| the empty tag | `:` only (`:""` goes) |
| manual | Tags, `to.tag`, Load and Dump, the lexical table (`TAG : :[A-Za-z0-9_\.]*`) |
| tests | about 44 lines in 9 cases (`tagtype-02/03`, `dump-01`, `load-01`, `inc/data`, `string-format-tag-01`, `tag-empty-01`, `slice-08`, `tagtype-01`), and `to.tag(.., true)` in `golden/0438`; new cases for the modes and the errors |

## Impact on the ports (lang-next, scanned 2026-12-10, strings and comments skipped)

| port | quoted tags in code | `to.tag(s, true)` | what to do |
|---|---|---|---|
| sdl-pingus | 0 (5 `:""` in level data: becomes `:`) | 15: level paths, the save, caches, languages | `:hash` for paths and caches; `:name` where the text is a name; the save file of a player is lost or converted once |
| sdl-snkrx | 6 (`:"1"`..`:"3"`) | 3 | `:1`; `:name` (`level_1_win`) |
| pico-frescogo | 14 (keys `:"Keypad Enter"`, `:"-"`, `:"="`, `:"0"`) | 1 | after env-pico renames its keys |
| pico-slides | 0 | 1 | `:name` or `:hash` (a file name) |
| env-pico | 2 in `exs/rocks` (`:"imgs/ship-L.gif"`) | 1 | key tags from SDL names (`Keypad Enter`, `-`, `=`) get plain names (e.g. `:Keypad.Enter`, `:Minus`, `:Equal`); images by `:hash` or by string |
| env-sdl | 0 | 0 | check its `a_tagz` of SDL names (keys, buttons) for plain names |
| sdl-tux | 0 (already avoided) | ? | none |

The ports are not touched by atmos-lang: each port session migrates
on its own branch, relayed through atmos.

## Order

1. The author confirms the API: done (form A, no mode reads the literal).
2. env-pico and env-sdl give plain names to their key tags (relayed
   through atmos).
3. lang, step 1 (branch `tag-hash`, started 2026-12-10 on the author's
   "sim"): `a_hash64`; `:name`/`:hash`; `:"` an error in code (lexer)
   and in data (`data.load`); `to.tag(s, true)` kept for one step as
   `:name` for a plain name and `:hash` otherwise, so the ports keep
   running (only their quoted literals and saved quoted tags break).
   A tag made in C with a name that is not plain (env-pico keys) is
   still printed in quotes until the environments rename them; it
   cannot be read back. Step 2, after the ports: `true` an error, and
   `a_tagn` refuses a name that is not plain (`tag_quote` goes).
4. Ports migrate (`true` to `:name`/`:hash`, quoted tags to plain).
5. Merge into main; ISSUES entry; report to sdl-tux (via atmos) and
   atmos.

## Step 2 (branch `tag-hash-2`, 2026-12-10)

The author: "sim, pode começar" (step 2), then "Aborta como Atmos" for a
name from C that is not plain. `to.tag(s, true)` is an error
(`expected :name or :hash`); `a_tagn`/`a_tagz` of a name that is not
plain print `==> ERROR:` / `==> invalid tag : expected a name (letters,
digits, _ and .) : got '...'` and exit 1, as `a_stk_overflow`;
`tag_quote` is gone (every name is plain). Cases tag-err-07, tagtype-02.
Ports checked read-only (default branches): none has `:"`; still with
`true`: env-ray 1 (koala_seasons title.atm:337, `:name`), ray-lessmilk 4
(lib/engine.atm 285/372/448/470, `:hash`); env-iup `a_tagz("?")` for a
button out of 1..5 (would stop the program). Relayed through atmos.
Merge after they migrate.

