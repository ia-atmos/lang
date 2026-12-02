# atmos-strings: tags, strings, chars and vectors

A study and a proposal, with no implementation, for the session
`atmos-strings` (created by `atmos` on 2026-12-01, `atmos#54`). Written
on 2026-12-01 over lang `1a7f88c`. The list of items is
`TODO-strings.md`; nothing here is decided.

## 1. The request

The author, in `atmos` (2026-12-01):

> Com tags, faz sentido as strings serem imutáveis? Poderíamos ter
> strings como vetores, com API similar, somente implementação diferente.

> Mas a ideia seria usar tags como chaves de tabelas, não mais strings.

> Também pergunte se faz sentido um tipo char.

> Peça pra estudar como outras linguagens fizeram com esses tipos: tags,
> strings, chars, vetores.

Background:

- `atmos-lang#139` (2026-11-26, from `pico-slides#82`): a tag is a
  string, so `'List' ?? :List` is true. The author kept tags equal to
  strings ("Mantém tag igual a string ... Manter a ideia de outro tipo
  ou subtipo aqui registrada"). This study is that idea, taken up.
- `atmos-tag` (merged as 98e4787): the tag of a table lives in the
  header of `ATab`, out of the keys, and is a string or nil.
- `atmos-slices` (branch `slices`): views of vectors with no copy
  (`table.slice`); views of strings were left out (its `#6`).

## 2. What Atmos has today

From `src/runtime/atmos.h`, `str.c`, `tab.c`, `val.c` and the manual.

| Thing | Today |
|---|---|
| Tag | A string at run time. `:x == 'x'`. `type(:x)` is `string`. Hierarchy (`:T.A ?? :T`) is a prefix test on bytes, so it also holds for strings (`'x.y' ?? 'x'`) |
| String | `AStr`: header, `hash`, `len`, bytes inline, NUL at the end. Immutable. **Every** string is interned in a weak table (`str.c`), so equality is a pointer test and the hash is computed once |
| Literals | The compiler puts each string and tag literal in `atm_K[]`, interned once at start (`coder.c:3295`) |
| Char | None. `string.byte(s, i)` gives an integer, `string.char(n)` a one-byte string. A position is a byte, from 0 |
| Vector | The array part of a table (`ATab.arr`), 16 bytes per element (`AVal`), mutable, a reference type |
| Keys | Any value. `t.x` and `[x=1]` are the string `"x"`. Strings compare by content (here: by pointer, thanks to interning) |
| `++` | Strings and numbers: a new interned string. Tables: a new table. `set x ++= e` extends a table in place; for a string it builds a new one |
| `#` | Bytes of a string, length of a vector, live tasks of a pool |
| `<` | Strings in byte order |
| `X.dump` | A tag is written as a string, except the tag of a table (`:T [...]`): the run time cannot tell them apart |
| C API | `a_str(s, n)`, `a_strz(s)`, `A_STR_OF(v)->s` (a stable `char*`), `v.type == A_STR` |

So today the language has one immutable, interned, byte string that
serves four roles: text, names (keys and fields), enumerations (tags),
and byte buffers (none in the library, so the ports use vectors of
integers).

## 3. Survey

### 3.1 The table

"Interned" means equal contents share one object. "Unit" is what an
index of a string gives.

| Language | Symbol / tag | String: mutable? | Interned | Unit | Char | Vector | Keys of its maps |
|---|---|---|---|---|---|---|---|
| Lua 5.4 | none (strings play it) | no | short strings (<= 40 bytes) yes; long ones no, hash on demand | byte | none (`string.byte` gives an integer) | table, array part | any value; strings by content |
| Erlang | atom `ok`, own type, global table, **never collected** (a limit of ~1M atoms; `list_to_atom` on input is a known attack) | binaries no; a "string" is a list of integers | atoms yes | binary: byte; list: code point | none: `$a` is the integer 97 | tuple (fixed), list | any term, by value; records are tuples tagged by an atom |
| Elixir | atom `:ok`, as Erlang | no (UTF-8 binary) | atoms yes | byte (`binary_part`), grapheme (`String.at`) | none: `?a` is an integer | list, tuple | any term; a struct is a map with the key `__struct__` holding an atom |
| Ruby | Symbol `:x`, own type, collected since 2.2 | **yes** (`<<`, `[]=`); literals frozen with a magic comment, "chilled" since 3.4 on the way to frozen | symbols yes; strings no | byte buffer with an encoding; `s[i]` gives a 1-char string | none | Array, mutable | any; a String key is **copied and frozen** on insert. `h[:x]` and `h["x"]` are different keys, the source of Rails' `HashWithIndifferentAccess` |
| Common Lisp | symbol, interned in a package, with value, function and plist; keywords `:x` | **yes**: a string is a `(vector character)`, adjustable with a fill pointer; literals must not be modified | symbols yes | character | `character`, own type | vector, adjustable | hash table with test `eq`/`eql`/`equal`/`equalp`: string keys need `equal` |
| Scheme (R7RS) | symbol, interned | yes (`string-set!`), literals immutable | symbols yes | character | `char`, own type | vector, mutable | SRFI-69/125 tables with a chosen equality |
| Clojure | keyword `:x` (interned, a function that looks itself up: `(:x m)`) and symbol | no (Java String) | keywords yes | UTF-16 unit | Java `char` | persistent vector, immutable | any, by value |
| Python 3 | none (Enum; identifiers are interned strings) | `str` no; `bytes` no; `bytearray` yes | identifier-like literals; `sys.intern` | `str`: code point; `bytes`: integer | none: `s[i]` is a 1-char `str`, `b[i]` an `int` | list, mutable | hashable values only: `str`, `bytes`, tuples; `list` and `bytearray` are refused |
| JavaScript | `Symbol()`: unique, not by name (`Symbol.for` is the global registry) | no | engine detail | UTF-16 unit | none | Array, mutable | objects: strings and symbols only (numbers are turned into strings); `Map`: any, objects by reference |
| Go | none (`iota` constants) | `string` no; `[]byte` yes; a conversion copies | no | byte; `range` gives runes | `byte` (uint8) and `rune` (int32), both integers; `'a'` is an untyped integer constant | slice, mutable | comparable types: `string` yes, slices no |
| Rust | none (enums; interner crates) | `String` yes (owned, growable, valid UTF-8); `&str` a borrowed view | no | `s[i]` is refused; ranges must fall on char boundaries; `.bytes()`, `.chars()` | `char`: a Unicode scalar, 4 bytes | `Vec<T>` | `Eq + Hash`; a `String` key is looked up with a `&str` |
| Swift | none (enums, key paths) | yes, as a **value**: copy on write | no | `Character`, a grapheme; indexes are `String.Index`, not integers | `Character` (grapheme) and `Unicode.Scalar` | `Array`, value, copy on write | `Hashable`; a key is a value, so mutating the original never touches it |
| Julia | `Symbol` `:x`, interned | no (`String`); `Vector{UInt8}` for buffers | symbols yes | byte index that gives a `Char` | `Char`, a code point | `Vector`, mutable | any, by `isequal`/`hash` |
| Java | none (enums) | no; `StringBuilder` yes | literals and `intern()` | UTF-16 unit | `char`, 16 bits | arrays, `ArrayList` | `equals`/`hashCode` |
| Smalltalk | `Symbol` `#x`, a **subclass of String**, unique | `String` yes, `Symbol` no | symbols yes | Character | `Character` | `Array`, `OrderedCollection` | any; whether `#abc = 'abc'` holds differs between dialects, the known cost of a symbol that is a string |
| Céu (classic, v0.x) | none | yes: a string is a `vector[] byte`, built with `..` | no | byte | `byte` | `vector[n] T`, static | no tables |
| Dynamic Céu (`dceu`, the author's v0.5) | `tag`, own type, a global enumeration of numbers | **yes: a string literal is a vector of chars**, `"abc"` is `#['a','b','c']` | tags yes | char | `char`, own type (a C `char`), `'a'` | `#[...]`, mutable, homogeneous | dict `@[...]`: any value; `x=v` is the key `:x`; collections compare by reference (`==`) or deeply (`===`), so a string key is found by identity only |
| Atmos in Lua (`atmos-lang/atmos`, `lua-atmos`) | a tag is a Lua string | no | Lua short strings | byte | none | Lua table | any, as Lua |
| **Atmos (C, today)** | a tag is a string | no | all | byte | none | table array part | any; strings by content |

Sources: the language manuals as known to this session; for Dynamic
Céu, `fsantanna/dceu/doc/manual.md` (sections "Basic Types",
"Collection Values", "Type Conversions Library"), read on 2026-12-01;
for Atmos in Lua, `atmos-lang/atmos/doc/manual-out.md` ("Tags ... are
converted to strings and become indistinguishable from them").

### 3.2 What each choice costs and buys

**A symbol as its own type** (Erlang, Elixir, Ruby, Lisp, Clojure,
Julia, Dynamic Céu).

- Buys: names and text are told apart at run time (`type`, `match`,
  dumps that round-trip); equality and hashing by identity; a field
  name costs one pointer; a tag can carry structure (its parent, for a
  hierarchy).
- Costs: two ways to spell a name, and the bugs between them. Ruby's
  `h[:x]` against `h["x"]` is the classic case; a comparison of a symbol
  with a string is silently false in every language above. A
  conversion at each border with text (input, files, C). If symbols are
  never collected (Erlang), building them from input leaks; Ruby fixed
  this in 2.2, and Atmos' weak intern table already collects.

**A symbol that is a string** (Lua, Atmos today, Smalltalk's subclass).

- Buys: one type, no conversions, any text can be a key.
- Costs: a tag cannot be told from text (`'List' ?? :List`, `X.dump`
  loses tags); a subclass needs a rule for `#x = 'x'`, and dialects
  disagree.

**Immutable strings** (Lua, Java, Python, Go, JS, Erlang, Clojure,
Julia, Atmos).

- Buys: value semantics with sharing, safe as keys, safe to intern (so
  equality by pointer), no aliasing, a `char*` that C can keep.
- Costs: building is quadratic unless there is a builder (`table.concat`,
  `"".join`, `strings.Builder`, `StringBuilder`); a byte buffer needs a
  second type (`bytearray`, `[]byte`, `Vector{UInt8}`), or, as in the
  ports, a vector of integers at 16 bytes per byte.

**Mutable strings by reference** (Ruby, Lisp, Scheme, Céu, Dynamic Céu).

- Buys: one API with vectors; building and editing in place; a byte
  buffer for free.
- Costs: aliasing (a string passed to a function may change); a string
  cannot be a key by content unless it is copied (Ruby) or refused
  (Python's `bytearray`); literals must be fresh at each evaluation
  (an allocation) or frozen (Ruby, Lisp, Scheme: a second state);
  no interning, so equality compares bytes.

**Mutable strings as values, copy on write** (Swift, and Rust's owned
`String` by moves).

- Buys: editing in place when the string is not shared; no aliasing;
  keys stay safe.
- Costs: a mutation only through a name (`set s@i = ...`): a function
  cannot change its caller's string, so the vector API (`vector.insert(s,
  c)`) does not carry over; a copy hidden behind a write.

**A char type.**

- None (Lua, Python, JS, Ruby, Erlang, Elixir, Go's `byte`/`rune` are
  integers): an index gives an integer or a one-unit string; no new
  type, no conversions.
- A byte (C, Céu, Dynamic Céu): a type of its own that prints as `'a'`;
  arithmetic needs a conversion.
- A code point (Rust, Julia, Python's view, Scheme): needs strings to be
  read as UTF-8, so indexes are not O(1) or are byte offsets that can
  fall mid-character.
- A grapheme (Swift, Elixir's `String.at`): correct for people, costly,
  needs Unicode tables.

**Keys of tables.** Every language that has symbols lets them be keys
and keeps another way for text keys: by value with immutable strings
(Erlang, Clojure, Julia, Python), by copying (Ruby), by identity only
(Dynamic Céu's collections, JS `Map` with objects), or by refusing
mutable ones (Python, Go). None refuses text as a key outright; Erlang
comes closest by pushing atoms, and pays with the atom table.

## 4. Use in the ports and environments

Counted on 2026-12-01 over shallow clones (read only) of the 16
repositories of `ia-atmos` that hold Atmos (commits: doom 8c1868a,
env-esp32 b81658a, env-iup bb9604a, env-pico 160acab, env-ray 7f0d796,
env-sdl 63b61f4, env-uv 3b65f58, env-web df84f62, pico-1oom 79de91e,
pico-frescogo 6a78c29, pico-slides ce61964, ray-lessmilk 6327f0a,
sdl-flare c4182d0, sdl-pingus 1d7fe27, sdl-snkrx a3e09a2, sdl-tux
3ffbd34). Regular expressions over the code with comments and strings
removed; `.atm` files with no statement are data (sdl-pingus 917,
sdl-tux 519) and left out; generated `build/` directories left out.
Approximate. The script is kept in the scratchpad of this session.

### 4.1 Atmos code (917 files, 151k lines)

| What | Total | Largest |
|---|---|---|
| `t.x` fields (string keys written as names) | 49183 | pico-1oom 12633, env-pico 7926, env-ray 7396 |
| `x = v` in constructors (string keys) | 28366 | sdl-tux 5809, env-pico 4765, pico-1oom 4532 |
| `t@:x` (a tag as a key) | 110 | sdl-snkrx 46 |
| `t@"x"` (a string literal as a key) | 30 | env-web 15 |
| `t@name` for `name`, `path`, `file`, `key`, `id`... (dictionaries by text: caches, options) | about 500 | pico-1oom 161, env-ray 117, sdl-flare 67 |
| `t@(... ++ ...)` and `t@(string.format(...))` (a key built from text) | 10 | sdl-pingus, sdl-flare, sdl-tux, env-ray |
| `++` with a string operand | 1082 (of 1622 `++`) | ray-lessmilk 328, sdl-snkrx 110 |
| `set s ++= ...` on strings | 0 | |
| `== 'x'`, `!= 'x'` (a string literal compared) | 527 | sdl-flare 212, sdl-snkrx 93 |
| `== :x`, `!= :x` | 402 | sdl-tux 127, sdl-snkrx 77 |
| `?? :x` and `:x =>` cases | 236 | |
| `tostring(` | 263 | ray-lessmilk 146 |
| `type(` | 68 | sdl-tux 26 |
| `X.load` / `X.dump` | 9 / 2 | |

`string.*` by function: `format` 968 (pico-1oom 761, env-ray 123),
`sub` 100, `byte` 117 (pico-1oom 97), `split` 32, `join` 36, `find` 25,
`char` 21, `lower`/`upper` 8, `rep` 3.

What the samples show:

- The 527 comparisons with string literals are mostly enumerations kept
  as text: `u.character == "thief"` (sdl-snkrx), `e.combat_style ==
  "aggressive"` (sdl-flare, read from the data of the original),
  `it.key == "Escape"` (sdl-pingus, sdl-snkrx: the environments send key
  names as strings). With a tag type these are the silent hazard: if one
  side becomes a tag and the other stays a string, the test is false.
- The text dictionaries are real and few: `SOUNDS@path`,
  `FONTS_CACHE@name` (sdl-pingus `engine/`), `view.imgs@("images/" ++
  path)` (sdl-tux), `st.base@(l@0 ++ "_resist")` (sdl-flare, keys from
  a text file), `ATLAS02@(string.format(...))` (env-ray).
- No port builds a tag with `++` from a tag literal (0 hits).
- Byte buffers are vectors of integers: pico-1oom reads its saves into
  them (`bs@k`, 7724 `@(expr)` in that port), 16 bytes per byte.

### 4.2 C (bindings and natives, generated code left out)

| What | Total | Where |
|---|---|---|
| `a_strz(` / `a_str(` | 82 / 4 | env-pico 13, env-sdl 11, env-web 11, env-esp32 10, env-uv 10 |
| `strcmp(` | 58 | env-iup 24, env-pico 12, env-sdl 8 |
| `A_STR_OF(` (reads `->s`) | 136 | env-pico 25, env-web 25, env-uv 21 |
| `== A_STR` (type tests) | 79 | env-pico 20, env-uv 17 |

The 58 `strcmp` are the C side of the "about 360 comparisons" counted
for `atmos-lang#139`; that count also took the comparisons with string
literals in Atmos (527 here, by a wider expression). Each `a_strz` must
be classified: an event name or an enumeration (`"key.dn"`, the key
names, `flip`, `style`, `fit` in env-pico) becomes a tag; a text (a file
name, a message) stays a string.

### 4.3 The compiler's own tests

`tst/` holds 1151 programs (13.9k lines) with 99 `?? :x`, 136 `X.load`,
40 `X.dump`, 75 `type(`; every expected output that prints a tag or a
dump with tags may change.

## 5. Design space for Atmos

Five questions; each has options and a recommendation, put to the
author one at a time in `TODO-strings.md`.

### 5.1 What a tag is

| Option | What | Buys | Costs |
|---|---|---|---|
| `T-a` | A string, as today | nothing to migrate | `'List' ?? :List`; dumps lose tags; strings cannot change model |
| `T-b` | **Its own type `tag`**: interned, immutable, compared and hashed by identity; `type(:x)` is `tag`; `:x != 'x'`; holds a pointer to its parent (`:T.A.x` to `:T.A`), so `??` walks pointers | answers `#139`; `X.dump`/`X.load` round-trip; frees strings to change; `??` faster | the migration of 4.1 and 4.2; a conversion at borders |
| `T-c` | A subtype of string (`string.tag`) | `type` tells them apart, operations still work | with interning `'x'` and `:x` are one object; without it, `:x == 'x'` must be decided anyway (Smalltalk's problem) |

With `T-b`:

- **Making one**: `:x` at compile time (in `atm_K`, as today); at run
  time `tag(s)` interns a string into a tag (the table is weak, so
  tags from input do not leak, unlike Erlang); `tostring(:x)` is `"x"`.
- **Tag and string compared**: `==` between a tag and a string is
  **an error** (`invalid comparison : tag with string`) rather than
  `false`. It turns every hazard of 4.1 into a message with a line. It
  can be kept for good (as `<` between a number and a string is an
  error today) or only during the migration.
- **`??`**: hierarchy for tags only; `'x.y' ?? 'x'` becomes a plain
  `==` (strings have no hierarchy).
- **`++`, `#`, `@` on a tag**: errors; build with `tag(tostring(t) ++
  ".A")`, which no port does today.
- **`<`**: by name (so `vector.sort` and `X.dump` keep a stable order).
- **Printing**: `print(:x)` shows `x` as now; `X.tostring` and `X.dump`
  show `:x`, and a string always as `"x"` (the exception for the field
  `tag` of `X.dump` goes away).
- **The tag of a table** (`atmos-tag`): a tag or nil; `[tag="T"]` an
  error, or converted (to decide in `#5`).
- **C**: a type `A_TAG`, `a_tagz("x")`, `A_TAG_OF(v)->s`; events and
  enumerations built with it.

### 5.2 What may be a key

| Option | What | Fit |
|---|---|---|
| `K-a` | Any value, strings by content (today) | only if strings stay immutable, or are copied when stored (Ruby) |
| `K-b` | **Names are tags**: `t.x`, `[x=1]` and `@:x` are the tag `:x`; strings are still keys, by content | the author's "tags como chaves", with no breakage of the ~500 text dictionaries; needs immutable strings or a frozen copy at insert |
| `K-c` | Names are tags, and **a string is not a key** (an error, `invalid key : string`); a text dictionary writes `t@(tag(path))` | the author's "não mais strings" fully; coherent with mutable strings (Python refuses `bytearray`); about 500 sites, each found by the error |
| `K-d` | Strings as keys by identity (Dynamic Céu) | a trap: `t@("a" ++ "b")` never finds `t@"ab"`. Not recommended |

`K-b` or `K-c` follows from 5.3: with immutable strings `K-b` costs
nothing; with mutable strings `K-c` is the safe one.

Note on `t.x` with `K-b`/`K-c`: `t.x` and `t@"x"` are then different
keys. This is Ruby's `:x`/`"x"` split; the error of `K-c` is what keeps
it from being silent.

### 5.3 What a string is

| Option | What | Buys | Costs |
|---|---|---|---|
| `S-a` | Immutable and interned, as today | nothing to do | quadratic building; no byte buffer |
| `S-b` | Immutable, **not interned** (only tags are); hash computed on demand; `set s ++= x` appends in place when the string is held once (`rc == 1`), as CPython does for `+=` | linear building with no new API; equality by bytes is cheap with length and hash first | no byte buffer; `s@i` stays read only |
| `S-c` | **Mutable, by reference, a vector of bytes with the vector API**: `s@i` (an integer byte), `set s@i = b`, `set s@+ = b`, `set s ++= x`, `vector.insert/remove/clear` on strings, `loop i, b in s`; bytes packed (1 byte per byte, not 16); `==` by content | the author's "strings como vetores ... implementação diferente"; byte buffers for pico-1oom; building in place | aliasing as with tables; strings leave the value types and enter `pin` and the rules of lexical memory, as tables; a literal must be fresh at each evaluation (as `[...]`) or frozen (5.4); `A_STR_OF(v)->s` may move after a write (C must not keep it across calls); cannot be a key by content (so `K-c`) |
| `S-d` | Mutable as a value, copy on write (Swift) | editing in place, no aliasing, keys stay safe | only `set` forms mutate; `vector.insert(s, b)` cannot change the caller's string, so the API is not the vector one |
| `S-e` | A string is a vector of chars (Dynamic Céu) | one type fewer | 16 bytes per character in a table; C needs a copy for every call |

`S-c` is what the author asked about. It is the largest change: the
memory rules of tables (pin, ceilings, escapes) apply to every string a
program keeps, and the ports keep many (names, messages, paths).
`S-b` gets the building and the end of interning with no change of
semantics, and leaves `S-c` possible later.

### 5.4 Literals, if strings are mutable

| Option | What |
|---|---|
| `L-a` | Frozen: a literal is immutable; a write raises `invalid set : frozen string`; `string.copy(s)`, `++` and the library give mutable strings (Ruby, Lisp, Scheme) |
| `L-b` | Fresh: each evaluation builds a new string, as `[...]` builds a table (Dynamic Céu) |

`L-a` keeps `print("x")` in a loop free of allocation and is the
direction Ruby took after years of `L-b`.

### 5.5 A char type

| Option | What | Note |
|---|---|---|
| `C-a` | **None**: `s@i` and `string.byte` give an integer (0 to 255); `string.char` makes a string | Lua, Go's `byte`, Python's `bytes`, Erlang. No new type, no conversions; the 117 `string.byte` and 21 `string.char` stay |
| `C-b` | None, plus a literal for the integer, as Erlang `$a` / Elixir `?a` (Atmos cannot use `'a'`, which is a string) | sugar only |
| `C-c` | A byte type that prints as `'a'` (Céu, Dynamic Céu, C) | a new type, conversions for arithmetic |
| `C-d` | A code point, with UTF-8 strings | indexes stop being O(1) or fall mid-character; Unicode belongs in a `utf8` library (as Lua 5.3), not in the core |

Strings stay bytes in every option; UTF-8 is a convention of the
program and of a future `utf8` library.

### 5.6 What each operation becomes, with `T-b` + `K-c` + `S-c` + `L-a` + `C-a`

| Operation | String | Tag |
|---|---|---|
| `++` | new mutable string | error |
| `set s ++= x` | append in place | error |
| `#` | bytes | error |
| `s@i` | integer byte | error |
| `set s@i = b` | in place (error if frozen) | error |
| `==` | bytes; with a tag, error | identity; with a string, error |
| `<` | byte order | name order |
| `??` | `==` | hierarchy |
| hash | bytes (on demand); not a key | pointer |
| key | error | yes |
| `tostring` | itself | its name |
| `X.dump` | `"x"` | `:x` |
| `X.load` | `"x"` gives a string, `x =` and `:x` give tags | |
| `type` | `string` | `tag` |
| `string.*` | as today, plus mutable results | not accepted (`tostring` first) |
| C | `a_str`, `A_STR_OF(v)->s` valid until the next write | `a_tagz`, `A_TAG_OF(v)->s` stable |

With `S-b` + `K-b` instead, the column of strings keeps today's rows
except: not interned, `set s ++= x` appends in place when unshared, and
strings remain keys by content.

## 6. Impact of a migration

| Where | `T-b` (tag type) | `K-c` (no string keys) | `S-c` (mutable strings) |
|---|---|---|---|
| Compiler | tag literals emit tags; `t.x`, `[x=]`, `@:x` emit tag keys | none | literals frozen; `s@i` on strings |
| Runtime | type `A_TAG`, a tag table, `??` by parents, `X.load`/`X.dump`, `type`, `tostring`, the tag of `ATab` | a check in `a_tab_set`/`a_tab_get` | `AStr` with capacity; no interning; `a_eq` by bytes; `lvector.c` over strings; memory rules for strings |
| Ports (Atmos) | the 527 `== 'x'` to review (enumerations become tags or stay text on both sides); 68 `type(`; X.load data with tags | about 500 text dictionaries take `tag(...)` | any string kept in a table follows `pin`; aliasing reviewed where strings are built in place |
| Environments (C) | 82 `a_strz` to classify; event names and enumerations as tags; 58 `strcmp` and 79 `A_STR` tests to review | none | 136 `A_STR_OF(v)->s` to check against writes |
| Tests of the compiler | outputs that print tags or dumps | new error cases | new cases; strings in memory tests |

The tool that makes `T-b` safe is the error of 5.1 (tag against
string): a port runs its test mode, every mixed comparison stops with a
line, and is fixed. The same holds for `K-c`. A transitional build
option could turn both into warnings.

## 7. Recommendation

In the order of the items in `TODO-strings.md`:

- `#1` **A tag is its own type (`T-b`)**, with `==` between a tag and a
  string an error. It is the change that the others depend on, it
  answers `atmos-lang#139`, and it matches what the author did in
  Dynamic Céu.
- `#2` **Strings: `S-b` now, `S-c` later and only if a use needs it.**
  `S-b` gives linear building (`set s ++= x`) and ends interning of
  text with no change of semantics. `S-c` brings strings into the
  memory rules of tables, which the ports would feel everywhere, for a
  gain (byte buffers, editing in place) that today only pico-1oom
  shows. If the author prefers `S-c` now, then `L-a` and `K-c` go with
  it.
- `#3` **Keys: `K-b`** (names are tags; strings still keys by content)
  with `S-b`; **`K-c`** if `S-c`.
- `#4` **No char type (`C-a`)**: a byte is an integer; Unicode in a
  library later.
- `#5` The tag of a table holds a tag or nil; `[tag="T"]` is an error
  (converted by `X.load` only, where `tag = "T"` in old data becomes
  `:T`).
- `#6` The migration as one step coordinated by `atmos`, after a branch
  of `atmos-lang` with the error of 5.1, measured on the ports.

## 8. Decisions of the author

Recorded in `TODO-strings.md`; this section only sums them up.

| Item | Decision (2026-12-01) |
|---|---|
| `#1` | `#1b` (after `#1a`): a tag is its own type (`T-b`); `==` between a tag and a string is `false`. Section 5.1 and the table of 5.6 are superseded on the error |
| `#2` | `#2b`: a string is mutable, by reference, a vector of bytes with the vector API (`S-c`), packed |
| `#8` | `#8a`: `==` on strings is by identity, as on vectors; content by a function (`X.eq`); `==`/`!=` with a constructor as an operand is a compile error. Born from his proposal that strings and vectors share one API, with a special implementation for strings, and the same idea for other primitive types (`#9`) |
| `#3` | Settled by `#8a`: strings are keys by identity, as any reference; names (`t.x`, `[x=]`, `@:x`) are tags; text dictionaries use `tag(s)`. Section 5.2 and the table of 5.6 are superseded on these points |
| `#7` | `#7a`: a string literal is a constructor, new at each evaluation (`L-b`) |
| `#4` | Skipped by him; open (`C-a` recommended) |
| `#5` | `#5a`: the tag of a table is a tag or nil |
| `#9` | Packed vectors of other primitive types: later |
| `#10` | Slices of strings (`atmos-slices#6`): pending |
| `#11` | `#11a`: a constructor as an index (`t@"x"`) is a compile error, as in `==` |
| `#6` | A long-term plan: nothing is implemented or migrated now |
