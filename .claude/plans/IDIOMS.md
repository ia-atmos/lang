# Idioms of Atmos

The rules that came out of the author's reviews of Atmos code in the
projects, gathered for every session (created 2026-11-26 by `atmos`, on
the author's "crie", `atmos#29`). Read this file before writing Atmos.

How it grows: when the author corrects or approves an excerpt, the
session records the rule in its own project and sends it to `atmos`,
with where it came from (`session#N`) and a before and an after.
`atmos` adds it here. A rule here does not change the language: when a
correction needs a change of the compiler, it goes to `atmos-lang`.

The examples follow lang main. The standard modules
(`iter`, `to`, `is`, `data`, `vector`, `string`, `math`...) need an
`import`; the examples leave it out. Since `awu` (eacbcc57) a single
filter is `until c` or `while c` on the line of the pattern, as its last
clause (`await :X until it.button == :left`; `it` or the bound name is
the event), in `await`, `loop e on`, `watching` and `await lock`; more
pipes keep `-> filter \{ ... }`, and `until` after a pipe is an error.
Counts are not in patterns: `await(n, P)` is `P -> drop(n-1)` (or
`P -> nth(n-1)`). After `->`, every pipe and sink
of `iter`, and `run`, goes bare (`filter`, `map`, `take`, `drop`, `nth`,
`count`, `sum`, `vector`, `run`...); only a source keeps its prefix
(`iter.v`, `iter.kv`, `iter.range`, `iter.slices`...). The events of
environments follow env-sdl (`:key.dn`/`:key.up`,
`:mouse.button.dn`/`.up [x,y,button]`, `:mouse.motion`).

Format of an entry (atmos-review draft 261218-atmos-idea.md, 2026-12-18):

```
### <short name> (<where it came from>)

- Id: `<id>`
- Rule: MUST | SHOULD. One sentence.
- Signal: what gives it away in code, with a search pattern if one exists
  (`rg -n '<regex>'`), or "review only".
- Exceptions: when the rule does not apply.

Then the text, with the smallest real Before / After, its port and file.
```

Every entry below has its Id, Rule, Signal and Exceptions (converted
2026-12-18 by `atmos` from `261218-idioms-rules.md`, at the author's
"faça pra mim, na dúvida seja conservador"). Where the level was in
doubt it is SHOULD and marked "uncertain" (9 entries); the author may
raise them. Doubts not applied: #12 and #17 of that proposal (named
lambdas `any \(t)` vs `it`, `any(hits_y)` vs `-> any hits_y`) stay as
written until he decides.

The general idea behind these rules is section 0 of `PORTS.md`, "The
idea of Atmos": read it first.

Sections: Tags & Strings; Scopes & Pins; Iterators & Pipes; Events &
Tasks; Syntax & Style; Modules & Libraries; Environments; Traps.
(Reorganized on the author's request, 2026-12-09: "sugiro separar em
secoes".)

## Tags & Strings

### A symbol or an enumeration is a tag, not a string (the author, 2026-12-01)

- Id: `tag-not-string`
- Rule: MUST. Name a case of a fixed set (state, kind, mode, key) with a tag, never a string.
- Signal: `(==|!=|\?\?) *\("[a-z][a-z_]*"\)`
- Exceptions: Text shown or read from a file; a word from outside (argv, stdin, env) dispatched once where it enters (the author, 2026-12-21, 261221-deep-pack)

A value that names one of a fixed set of cases (a state, a kind, a mode,
a style) is a tag. A string is for text: what is shown or read from a
file.

```
;; not
if u.character == "thief" { ... }
set e.combat_style = "aggressive"

;; but
if u.character == :thief { ... }
set e.combat_style = :aggressive
```

The environments too: an event names its cases with tags, not strings
(the author, 2026-12-01: "Os ambientes também deve usar tags"), so a
key is `it.key == :Escape`, not `== "Escape"`; an environment that
still sends a string is to change.

Where the value comes as text from outside (the data of an original, a
file), the converter that makes the data writes it as a tag (see "Text
is not a key" below).

### A tag of the program is not named after a type (atmos#148)

- Id: `tag-not-type-name`
- Rule: SHOULD (uncertain; maybe MUST). Do not name a tag of the program after a type or runtime state (`:dead`, `:task`...).
- Signal: `:(dead|xtask|slice)\.[A-Za-z]`
- Exceptions: -

Types, states of the runtime and tags of the program share one
namespace: `:dead.Enemy [] ?? :dead` is true, because `:dead` is also
the tag of dead values. Do not name a tag of the program after a type
or a state of the runtime (`:dead`, `:number`, `:table`, `:task`,
`:xtask`, `:slice`...).

(kept as is; the author, 2026-12-09, "A".)

Since 2026-12-18 a value whose block ended is no longer tagged `:dead`
(its type stays), and since 2026-12-20 its state is the goto tag
`::void::` (`is.void`): `:dead` stays in the Signal as an old name to
avoid.

### Text is not a key: the key is a tag, the text is a value (atmos#136c, #125a)

- Id: `text-not-key`
- Rule: MUST. Key a lookup of texts by a tag, with every text, the original included, as a value.
- Signal: `\["[^"]+"\] *=`
- Exceptions: `to.tag(s, :hash)` for a key built at run time, once

A string is what is shown or read, not a name. When texts must be looked
up (translations, captions, messages), the key is a tag from an
enumeration and every text is a value, the original language included.

```
;; not: the English text is the key and one of the translations
texts = [ .["Exit"] = "Beenden" ]
eng.tr("Exit")

;; but: the tag is the key, each language a table of values
texts = [ exit = "Beenden" ]       ;; de.po.atm
texts = [ exit = "Exit" ]          ;; en.po.atm
eng.tr(:exit)
```

Ids that come from data (a level, an object, a node of a map) are
written as tags by the converter that makes the data, not turned into
tags at run time (sdl-pingus #136c, #188). `to.tag(s, :hash)` stays only
for a key that is built at run time (a path, a cache entry; `to.tag(s, :name)`
is for a name; `to.tag(s, true)` is an error now); convert it
once, where it is built, and use the tag after that:

```
;; not
set cache[to.tag(path, :hash)] = img
...
val img = cache[to.tag(path, :hash)]

;; but
val key = to.tag(path, :hash)       ;; once, where the path is built
set cache[key] = img
```

(the author, 2026-12-06: "Strings não são chaves conceitualmente";
this replaces the older entry "A text used as a key becomes a tag
once", atmos#125a.)

### Content is compared with `??` or `is.deep` (atmos#105c, #123a, #175; atmos-sub, 2026-12-19)

- Id: `content-with-qq`
- Rule: MUST. Compare the content of bytes with `??` (a literal in parentheses) or `is.deep`, never `==`; order texts with `is.order`.
- Signal: `(==|!=) *\("`
- Exceptions: -

`==` compares identity, and a string literal as its operand is a compile
error that points to `is.deep`. `??` compares two strings by content, at
any depth, as `is.deep` at the top: a literal operand is written in
parentheses, `("el")`. `<` does not take strings: `is.order(a, b)` gives
`:lt`, `:eq` or `:gt`.

```
;; not
if s[1, 3] == ("el") { ... }      ;; error: use `is.deep`
if a < b { ... }                   ;; for texts, a run-time error

;; but
if s[1, 3] ?? ("el") { ... }
if is.order(a, b) == :lt { ... }
```

`is.deep` is for content: file names, paths, text from the user or from a
file. An empty text is `#s == 0`, not `is.deep(s, "")`.

### A word compared with `is.deep` is a category (sdl-pingus, the author, 2026-12-19)

- Id: `category-not-text`
- Rule: SHOULD. A text compared with a fixed word (`is.deep(x, "en")`, `is.deep(m, "none")`) is a category: convert it to a tag once, where it enters (or in the converter of the data), and compare tags.
- Signal: `is\.deep\([^()]*, *"[a-z][a-z_]*"\)|is\.deep\("[a-z][a-z_]*"`
- Exceptions: texts from data files that `to.tag` cannot take (empty, odd characters), until the reader converts them (sdl-flare)

After the strings change (MIGRATE 9), a category compared with a word
escapes both `tag-not-string` and the compiler. In sdl-pingus this hid
language codes (`"en"`), music sentinels (`"none"`, `""`), credit markers
(`"-"`, `"_"`) and resolutions (`"800x600"`); the author had them turned
into tags or data, and the converter writes them.

```
;; not
if is.deep(lang, "en") { ... }
;; but (at the entry: val lang = to.tag(code, :lang))
if lang == :lang.en { ... }
```

### A tag inside a text goes by `%s` (atmos#107a)

- Id: `tag-via-format`
- Rule: SHOULD. Put a tag in a text with `to.stringf("%s", t)`, not `++ to.string(t, true)`.
- Signal: `to\.string\([^)]*, *true\) *\+\+|\+\+ *to\.string\([^)]*, *true\)`
- Exceptions: -

`%s` of a tag writes its name; `to.string(t, true)` gives the bare name
alone. `++` refuses tags.

```
;; not
"[" ++ to.string(color, true) ++ "]" ++ name

;; but
to.stringf("[%s]%s", color, name)
```

### Membership in a set is `is.in` (atmos#126a)

- Id: `set-is-in`
- Rule: SHOULD. Test membership in a literal set with `is.in(x, [...])`.
- Signal: `-> *any *\\\{ *it *==`
- Exceptions: -

```
;; not
if [:F, :Space] -> iter.v -> any \{ it == e.key } -> run { ... }

;; but
if is.in(e.key, [:F, :Space]) { ... }
```

### A literal is indexed or sliced in parentheses (atmos#122c)

- Id: `literal-in-parens`
- Rule: MUST. Put a literal in parentheses before `[`, and end a slice with `#`.
- Signal: `"\[(\d|[a-z_]\w*)\s*(,|\])`
- Exceptions: -

A literal cannot take `[` directly; the parse error says so.

```
;; not
val n = to.number("0x" ++ "#ff00aa"[1, #])

;; but
val n = to.number("0x" ++ ("#ff00aa")[1, #])
```

The end of a slice is `#` (atmos-slices#19a, lang-next bfed767); `@(i, +)`
is a compile error.


### The code of a character is `'c'` (atmos-index #9b, the author, 2026-12-21)

- Id: `char-literal`
- Rule: SHOULD. Write the code of a character as a byte literal `'c'`, not as an index of a string nor as a number with a comment.
- Signal: `\("."\)\[0\]|\b[0-9]+ *;; *'.'`
- Exceptions: -

A byte literal is the number of the character, and it reads as the
character (pico-1oom `tst/gfx.atm:206`, `uifleet.atm:160`).

```
;; not
get_char_w(("W")[0])
val f = 102         ;; 'f'

;; but
get_char_w('W')
val f = 'f'
```
### A slice is copied with `data.copy` (atmos#121b)

- Id: `slice-copy`
- Rule: MUST. Copy a slice with `data.copy` wherever it is kept, returned or passed to C.
- Signal: `\*"" *\+\+`
- Exceptions: A slice used and dropped at once

A slice (`s[i, j]`) is a view of its base. Where the piece is kept,
stored, used as a key, returned or passed to C, copy it. A slice cannot
be unpinned: it is not the owner of its bytes.

```
;; not
set tok.str = *"" ++ buf[a, b]

;; but
set tok.str = data.copy(buf[a, b])
```

## Scopes & Pins

### Pin a dynamic value in the smallest scope that holds it (atmos#142, revised)

- Id: `pin-smallest-scope`
- Rule: MUST. Declare a dynamic value with `pin` in the innermost block that uses it; constants as `pin X = &[...]`.
- Signal: review only
- Exceptions: `val` for what leaves the block

`pin` declares a lifetime and checks it: the value dies at the end of the
block, and any way out of the block is an error with the file and line.
A `val` lives until its last reference goes, which may be long after the
block, silently. So the default for a dynamic value (a table, a string,
a closure, a task, a pool, a native) is `pin`, declared in the smallest
block where it is used.

```
loop on :draw {
    pin pos = [x=e.x, y=e.y]         ;; dies with this iteration
    spawn Sprite(img, pos)           ;; the child may read it, not keep it
}
```

`val` is for what is built to leave the block: a value returned, stored
outside, or emitted out. A constant table is a frozen literal,
`pin X = &[...]`, declared like any other value in the smallest scope
that uses it (a module only when several functions use it): the `&`
makes any write an error (atmos#176; the author, 2026-12-06: "deve usar
pin caso seja possivel e determine o menor escopo para aquele valor").
A table of literals, `&[...]`, is built once. With computed entries,
`&[k=x]` is accepted too, but makes a new constant table at each
evaluation (manual, Constant Tables).

Data that nothing writes is `&[...]` (the author, lessmilk, 2026-12-21:
"uso de &[] sempre que possivel"): the maps and the levels, the goals of
a tween (`Motion(obj, &[y=0], 500)`), a table of functions (`Ease`). Not a
table that holds a mutable value, as an image or a string built with `++`:
`&[...]` refuses it (`invalid constant : mutable bytes`).

To make a scope smaller, move the declaration into the innermost block
that uses it (an iteration, a branch, a `do`), not the other way round.
(the author, 2026-12-06: "Determinar o menor escopo possível para valores
dinâmicos".)

### Constants of a kind in a table (the author, lessmilk, 2026-12-21)

- Id: `constants-in-table`
- Rule: SHOULD. Put the constants of one kind in a table by name (`IMG.brick`, `SND.jump`), not in names with a prefix (`IMG_BRICK`); numbered constants (`COINS0`, `COINS1`) are one table.
- Signal: `^(val|pin) +(IMG|SND|SFX|FONT|MUS|TEX)_[A-Z0-9_]+ *=` (resource prefixes only; numbered names and other prefixes, as `COINS0` or `GAME_MAX_SHIPS` from a C `#define`, by review)
- Exceptions: a single constant of its kind.

The author: "constantes que podiam estar em tabelas COIN@0, etc".

```
;; not
pin IMG_BRICK = eng.image(common.A ++ "images/brick.png")
pin IMG_COIN  = eng.image(common.A ++ "images/coin.png")
pin COINS0 = [[150, H/2], ...]
pin COINS1 = COINS0 ++ [[60, 100], ...]

;; but
pin IMG = [
    brick = eng.image(common.A ++ "images/brick.png"),
    coin  = eng.image(common.A ++ "images/coin.png"),
]
pin COINS = &[ [150, common.H/2], ..., [60, 100], ... ]   ;; the first 4, 6 or 10, by score
```

### What leaves a pinned block is unpinned; copy only what the block still needs (atmos#129, atmos-pin#39)

- Id: `unpin-not-copy`
- Rule: SHOULD. Move a part out of a pinned block with `unpin <place>`; copy only if the block still uses it.
- Signal: review only
- Exceptions: Block keeps walking the value

A value pinned in a block dies with the block, with all it holds. A part
of it that must outlive the block leaves with `unpin <place>`: the place
(a field, an element, a pin variable) gives up the value, with no copy,
and the move is explicit. Copy (`data.copy`) only when the block still
uses the value after it leaves.

```
;; not
pin ls = eng.langs()
set eng.OPTIONS[key] = data.copy(ls[i])    ;; a copy, and ls is not used again

;; but
pin ls = eng.langs()
set eng.OPTIONS[key] = unpin ls[i]         ;; ls[i] leaves ls, no copy

;; and a copy where the block keeps walking the list (sdl-pingus options)
set eng.OPTIONS[key] = data.copy(ls[i])
```

`unpin t.k` empties the field; `unpin ls[i]` removes the element (checked
on lang-next 495996e). What is built only to be returned is not pinned
at all:

```
func langs () {
    ["en"] <++ ("data/po/index.atm" -> data_load -> iter.v
        -> filter \{ it.texts >= 100 } -> map \{ it.lang })
}
```

(the author, 2026-12-09: "veja tb para usar unpin em vez de copia".)

### A pool is declared where its awaiter sees it (env-ray#48)

- Id: `pool-near-awaiter`
- Rule: SHOULD. Declare a pool where its awaiter sees it (`pin p = in <ctx> w, tasks()`), with no invented event.
- Signal: review only
- Exceptions: -

A pool whose tasks draw in a mode is bound with `in`, declared where the
code that awaits it can see it; no invented event to get its end out.

```
;; before
spawn {
    context <:draw> ray.ctx.mode2d(<...>) {
        pin coins = tasks()
        <...>
        await :all coins
        emit :taken
        await false
    }
}
await :taken

;; after
val world = ray.ctx.mode2d(<...>)
pin coins = in <:draw> world, tasks()
<...>
await :all coins
```

## Iterators & Pipes

### The source of a chain is a stage (the author, via sdl-pingus, 2026-12-09)

- Id: `source-as-stage`
- Rule: SHOULD. Write the value first and the qualified source as a stage, `xs -> iter.v -> ...`.
- Signal: `\(iter\.(v|k|kv|range|slices)\(`
- Exceptions: -

A chain reads in the order of the data: the value comes first, and the
source (`iter.v`, `iter.k`, `iter.range`...) is a stage after it, still
qualified. Several arguments go as a group.

```
;; not
(iter.v(g.pingus) -> any \(t) { zone(t.pos) } -> run)
(iter.range(0, w + 1) -> any \(x) { ... } -> run)
["en"] <++ (iter.v(data_load("data/po/index.atm")) -> filter \{ it.texts >= 100 } -> map \{ it.lang })
;; but
(g.pingus -> iter.v -> any \(t) { zone(t.pos) } -> run)
((0, w + 1) -> iter.range -> any \(x) { ... } -> run)
["en"] <++ ("data/po/index.atm" -> data_load -> iter.v -> filter \{ it.texts >= 100 } -> map \{ it.lang })
```

### A chain used as a value ends in `-> run` (atmos-iter#98, atmos#181.2)

- Id: `chain-ends-run`
- Rule: MUST. End a chain used as a value with `-> run`.
- Signal: `^\s*(val|set) [^=]*= .*-> *(count|sum|min|max|vector)( *\\\{.*\})? *$`
- Exceptions: Chain passed on as an iterator

A sink (`count`, `sum`, `min`, `vector`...) is a pipe: without `-> run` the
chain is an iterator, a function tagged `:iter.pipe.sink`, not its value.
Every function that `iter` makes is tagged `:iter.source`, `:iter.pipe` or
`:iter.pipe.sink`, and an error names that tag.

```
;; not
val n = es -> iter.v -> count \{ it.hp > 0 }        ;; n is a function
;; but
val n = es -> iter.v -> count \{ it.hp > 0 } -> run
```

`n == 1` with the iterator is false with no error; other uses raise
"got function :iter.pipe.sink".

### A lambda alone in a pipe stage goes without parentheses (atmos-await)

- Id: `lambda-no-parens`
- Rule: SHOULD. Write a stage whose only argument is a lambda with no parentheses.
- Signal: `-> *(filter|map|any|all|count|take|drop)\(\\`
- Exceptions: Stage inside an operand of a binary operator

A call with no parentheses takes a lambda, so a pipe stage whose only
argument is a lambda is written without them.

```
;; not
val ns = es -> iter.v -> filter(\{ it.hp > 0 }) -> map(\{ it.name }) -> vector -> run

;; but
val ns = es -> iter.v -> filter \{ it.hp > 0 } -> map \{ it.name } -> vector -> run
```

The exception: a stage inside an operand of a binary operator keeps its
parentheses (`["en"] <++ F -> filter(\{ ... })`), or the call is
"invalid call : use parentheses to disambiguate".
(the author, 2026-12-09, in atmos-await: "Pode tirar o parenteses em volta
do lambda? Adicionar ao idioms?", then "Sim, manda".)

### A lambda of a stage names its value `it` when it fits on one line (atmos#187)

- Id: `it-one-line`
- Rule: SHOULD. Use `it` in a stage lambda that fits on one line.
- Signal: `-> *\w+ *\\\(\w+\) *\{[^}]*\}`
- Exceptions: Several lines; nested lambda hiding `it`

A stage whose lambda fits on one line uses `\{ ... it ... }`. A name,
`\(x) { ... }`, is for a body of several lines, or where a lambda inside
another would hide the outer `it`.

```
;; not
s -> iter.v -> count \(t) { n[k] >= t } -> run
A.units -> iter.v -> count \(u) { classes.has_class(u, :enchanter) } -> run
;; but
s -> iter.v -> count \{ n[k] >= it } -> run
A.units -> iter.v -> count \{ classes.has_class(it, :enchanter) } -> run
run.units -> iter.v -> map \(u) {         ;; stays: several lines, u many times
    [ character=classes.unit_character(u), level=classes.unit_level(u), ... ]
} -> vector -> run
```

### A condition that is already a function goes by its name (atmos#182)

- Id: `function-by-name`
- Rule: SHOULD. Pass a named function to a stage as is, `-> filter inside`.
- Signal: `\\\{ *[a-z_.]+\(\) *\}`
- Exceptions: Condition that is an expression

A stage that takes a function (`filter`, `map`, `any`, `count`...) takes
a named function as it is, with no lambda and no parentheses. The
function receives the event or the value; one with no parameter ignores
it. The lambda is for a condition that is an expression.

```
;; not
await :mouse.motion -> filter \{ inside() }

;; but
await :mouse.motion -> filter inside
```

(checked on lang-next 495996e; the author, 2026-12-09: "sim, adicione".)

### A nested search is a named function, one chain per line (atmos-iter#99, atmos#181.1)

- Id: `nested-search-named`
- Rule: SHOULD. Make an inner search a named function, one chain per line, `run` next to its source.
- Signal: `-> *run\b.*-> *run\b`
- Exceptions: -

```
;; not
(iter.range(0, w + 1) -> any \(x) { (iter.range(MIN, MAX + 1) -> any \(y) { ... } -> run) } -> run)
;; but
func hits_y (x) { (MIN, MAX + 1) -> iter.range -> any \(y) { ... } -> run }
val hit = (0, w + 1) -> iter.range -> any(hits_y) -> run
```

Each `run` stays next to its source.

### Words of a text are slices without the empty ones (atmos-iter#87b, atmos#181.4)

- Id: `words-as-slices`
- Rule: SHOULD. Split words with `iter.slices` and `filter \{ #it > 0 }`.
- Signal: `string\.words`
- Exceptions: -

```
(s, " ") -> iter.slices -> filter \{ #it > 0 } -> vector -> run
```

There is no `string.words` and no flag on `slices`: the `filter` says what it
skips.

## Events & Tasks

### A field compared with a value goes in the pattern; a computed condition goes in a filter (env-iup#22, #35, await-pipes)

- Id: `field-in-pattern`
- Rule: MUST. Put a field compared with a value in the pattern as `&[...]`; a filter only for a computed condition; never an `if` in the body.
- Signal: `(-> *filter *\\\{|\b(until|while)) *\(?!?it\.[a-z_.]+ *(== *(:|[0-9]|'|true|false|nil)|[&)}{]|$)`
- Exceptions: Condition needs something computed in the body

The loop does not wake for the events it would discard. A field that is
only compared with a value goes in the pattern, as a partial constant
table `&[...]`, nested if needed (the outer `&` makes the inner tables
constant too). A pipe `-> filter` after the pattern is only for a
condition that is computed. Never an `if` in the body.

```
;; before
loop e on @cnv :mouse.button.dn {
    if e.button == :left {
        <...>
    }
}
await @h :mouse.button.dn -> filter \{ (it.button == :left) && it.status.double }
await @h :focus -> filter \{ !it.focus }

;; after
loop e on @cnv :mouse.button.dn &[button=:left] {
    <...>
}
await @h :mouse.button.dn &[button=:left, status=[double=true]]
await @h :focus &[focus=false]

;; a computed condition stays a filter
await :cell -> filter \{ deps[it.id] }
```

The author, in env-iup (2026-12-17): "esses filter estao estranhos. pq
nao: await @h :mouse.button.dn &[button==:left]? e o mesmo para o
focus?". The pattern is a constant table, as the author asked there.

It does not apply when the condition needs something computed inside
the body. In the filter, the event is `it`, or a parameter: `-> filter
\(e) { ... }` (atmos#182, #18 kept).

### A condition on an await is `until`/`while`, not `-> filter` (the author, 2026-12-19)

- Id: `await-until`
- Rule: MUST. Write a computed condition on `await`, `loop on`, `watching` or `await lock` as `until c` / `while c` after the pattern, not as a final `-> filter`.
- Signal: `\b(await|on|watching)\b[^;]*-> *filter *\\\{[^}]*\}\s*(\{.*)?$|await lock \w+ *\([^)]*\) *-> *filter`
- Exceptions: a filter after another pipe, or a named one (`-> filter(f)`); inside `< >` alternatives

The condition goes on the line of the pattern, as its last clause, and
sees the event as `it` and as the bound name (atmos-lang, branch `awu`).
A field compared with a constant still goes in the pattern (`field-in-pattern`).

```
;; before
await :scripts -> filter \{ t < SP.game_time() }
loop h on :Hit -> filter \{ it.to == c } { ... }

;; after
await :scripts until t < SP.game_time()
loop h on :Hit until h.to == c { ... }
```

### A press and a release are two tags, not a field (env-iup#25, #26)

- Id: `press-release-tags`
- Rule: SHOULD (uncertain). Give the two phases of an event two tags, not a field to test.
- Signal: `filter *\\\{ *!?it\.(press|pressed|release|released|down|up)\b`
- Exceptions: -

An event that has two phases is two tags, so a loop that wants only one
of them names its tag and does not test a field.

```
;; not
loop e on :button -> filter \{ it.press } { <...> }

;; but
loop e on :mouse.button.dn { <...> }
```

### Few positional values go after the head; named data is a tagged table (the author, atmos-multi M8, 2026-12-17)

- Id: `positional-payload`
- Rule: SHOULD. Send a few values read at once by position after the head; named or kept data as a tagged table.
- Signal: review only
- Exceptions: Ports do not migrate

An event, a `throw` or an `escape` is a head plus the rest. A few values
read at once by position go after the head, with no table; fields with
names, a filter in the pattern, or data kept or passed on whole are a
tagged table. The ports do not migrate.

```
;; not
emit :move [dx=dx, dy=dy]
loop e on :move { walk(e.dx, e.dy) }

;; but
emit :move, dx, dy
loop _, dx, dy on :move { walk(dx, dy) }

;; and a table when it has names to filter or to keep
emit :key.dn [k=:escape, mod=:shift]
await :key.dn &[k=:escape]
```

### A pause lets through the events that close a pair (atmos#141)

- Id: `mute-lets-close`
- Rule: SHOULD (uncertain; maybe MUST). Name in a pausing `mute` the events that close a pair (`<!:key.up>`).
- Signal: `\bmute +on\b`
- Exceptions: Port whose original also loses them

A `mute` that pauses a part of the program names in its pattern the
events that close a pair (a release, the end of a mode), so a task that
saw the press while running still sees the release that happens during
the pause, and does not stay in the pressed state.

```
;; not: a key released during the pause is never seen
mute on :Pause { ... }

;; but
mute <!:key.up> on :Pause { ... }
mute <!<:game.ff.on || :game.ff.off>> clock(true)    ;; sdl-pingus D-P2, #194
mute <!:key.up> battle(true)                          ;; env-pico rocks
```

(no language change; the author, 2026-12-09, "#141: sim".)

A port keeps the original: where the original also loses the release
during a pause, the `mute` stays as it is (sdl-snxkx, the shop:
`mute <!:draw> on :Shop.mute`; atmos#202).

### A branch of `par` ends with its value; `return` leaves the task (atmos#140)

- Id: `par-branch-value`
- Rule: MUST. End a `par` branch with its value; use `return` only to leave the task.
- Signal: review only
- Exceptions: Ending the task on purpose

The value of a `par :any` is the value of the branch that ends first, and
a branch ends with the value of its last expression. `return` inside a
branch does not end the branch: it leaves the whole task, and the code
after the `par` does not run.

```
;; not: the code after the par is skipped (sdl-snxkx D-S1)
val dx, dy = par :any {
    loop on :step { ... }
} with {
    val e = await :collision.enter -> filter \{ ... }
    return (e.x, e.y)
}
explode(dx, dy)

;; but
val dx, dy = par :any {
    loop on :step { ... }
} with {
    val e = await :collision.enter -> filter \{ ... }
    (e.x, e.y)
}
explode(dx, dy)
```

Use `return` in a branch only to end the task on purpose (an object that
melts and is gone).

### What is visible while something lives is a task spawned by it (pico-frescogo#38)

- Id: `visible-is-task`
- Rule: MUST. Draw what is visible during a phase from a task spawned in that phase, not from `if`s on a mode.
- Signal: `\b(ESTADO|STATE|state|estado|modo|mode|phase)\b *(==|!=|\?\?) *:`
- Exceptions: -

The lifetime of the task is the visibility: the `if`s over the mode or
the state leave the drawing.

```
;; not
if G.modo == :esquenta {
    texto("AQUECIMENTO", ...)
} else {
    disco(...) ; texto(jogo_quedas(), ...)
}

;; but
task Esquenta () {
    spawn Pisca("AQUECIMENTO")      ;; drawn while the warm-up lives
    ...
}
task Apresentacao () {
    spawn Quedas()                  ;; drawn while the presentation lives
    ...
}
```

### A change of state is a new task, not a flag (pico-frescogo#39)

- Id: `state-change-task`
- Rule: MUST. Make a change of state a new task or stretch of code, not a flag.
- Signal: `(val|var) +\w+ *= *\([A-Z_]+ *== *:`
- Exceptions: -

```
;; not
val fim = (ESTADO == :fim)
caixa(..., (if fim => VERMELHO => PRETO))

;; but
watching :key.dn -> filter \{ ctrl(it, ("S")) } {
    spawn Relogio(\{ max(0, J.mostra) }, false)
    await Jogo()
}
spawn Relogio(\{ max(0, J.mostra) }, true)      ;; red, at the end
```

### A rhythm in time is `watching`/`await`, not arithmetic over the clock (pico-frescogo#40)

- Id: `rhythm-await`
- Rule: MUST. Write a rhythm in time with `watching`/`await`, not arithmetic over the clock.
- Signal: `\b(NOW|now\(\)|clock\(\)) *%`
- Exceptions: -

```
;; not
if (NOW % 1000) < 500 {
    texto(txt, ...)
}

;; but
task Pisca (txt) {
    loop {
        watching 500ms {
            loop on :tela.frente { texto(txt, ...) }
        }
        await 500ms
    }
}
```

### An effect that may hit who causes it is a task of its own (doom #129, the author, 2026-12-25)

- Id: `effect-task`
- Rule: SHOULD. An effect that emits to several tasks, and may end the one that causes it, runs in a task of a pool outside that one, not in a function called by it.
- Signal: review only
- Exceptions: a single `emit` to all of them (`emit @ships :hit`) reaches all, also when it ends who emits; nothing follows it.

An `emit` that ends the task that runs it ends it there: the rest of its
reaction is lost, in silence. In doom, a rocket fired at a wall kills who
fires it, and the explosion stopped before it hurt the others. The ship B
below drops a bomb with A and C near it: with a function, A and B die, and
C escapes; with a task, the three die.

```
;; not
func blast (x) {
    loop s in ships {
        if math.abs(s.x - x) < 50 {
            emit @s :hit                ;; may end who called blast
        }
    }
}

task Ship (x) {
    set pub.x = x
    watching :hit {
        loop on :bomb {
            blast(x)
        }
    }
}

;; but
pin blasts = tasks()                    ;; outside the ships

task Blast (x) {
    loop s in ships {
        if math.abs(s.x - x) < 50 {
            emit @s :hit
        }
    }
}

task Ship (x) {
    set pub.x = x
    watching :hit {
        loop on :bomb {
            spawn @blasts Blast(x)
        }
    }
}
```

What the effect gives back comes in a field of its task (`pub.r`). A task
enters its pool only when its first step ends, so a loop over `blasts` does
not see the one that runs.

### What ends with another task watches it (the author, pico-lessmilk Connected, 2026-12-28)

- Id: `watching-task`
- Rule: SHOULD. A block or a task that acts on a task of another pool, through an `await`, and has no sense after it ends, runs inside a `watching` of it.
- Signal: review only
- Exceptions: a reader of what the task left (its final value, its last fields) needs no `watching`: a done task stays readable while its pool is in scope.

The language accepts the reference, since it is safe: the task is done, not
void. Without the `watching`, the fall below goes on over a dot that is no
longer there.

```
;; not
loop dot in dots {
    spawn @falls {
        await 100ms
        <... dot.rect ...>              ;; the dot may be done
    }
}

;; but
loop dot in dots {
    spawn @falls {
        watching dot {
            await 100ms
            <... dot.rect ...>
        }
    }
}
```

An `abort` of the dot does not wake the `watching` (2026-12-28; under
evaluation): it holds for a task that ends by itself.

### What follows a state change goes in `:enter` (env-ray#49)

- Id: `enter-after-state`
- Rule: SHOULD. Put what must follow a context's state change in its `:enter`.
- Signal: review only
- Exceptions: -

What must happen right after a context sets its state (a clear after the
begin) goes in its `:enter`, not in a separate first task inside the
context.

```
;; before
context <:draw> ray.ctx.texture_mode(target) {
    spawn {
        loop on :draw { ray.clear(GREEN1) }
    }
    loop { <...the screens...> }
}

;; after
context <:draw> {
    :enter { ray.begin_texture_mode(target) ; ray.clear(GREEN1) }
    :leave { ray.end_texture_mode() }
    loop { <...the screens...> }
}
```

### A phase that ends inside a task is a label that who waits awaits (the author, atmos-goto, 2026-12-16; events, 2026-12-17)

- Id: `phase-label`
- Rule: MUST. Mark the end of a phase with a label marked to emit, `::x:: -> emit`, that who waits awaits, `await @t ::x::`.
- Signal: review only (a numeric `emit @2` is caught by `emit-target`)
- Exceptions: -

Who waits for one phase of a long task (the offer of a mission, which goes
on as the mission when accepted) does not read where the task is from its
data: the task names the end of the phase with a label, and who waits
awaits the label at the task, `await @t ::offered::` (events P4; a goto tag since atmos#231). Only a
label marked `::offered:: -> emit` emits (atmos-goto G15, G16): an await at
a label with no mark is an error. The await
asks whether the task is at the label or after it, so it holds at once if
the phase already ended (a spawn runs the task up to its first await), and
a task that ended is after all its labels, with its value. From
pico-endless, finding G3; before the events plan, the task emitted an
event of its own (`emit @2 :offered`), and the await had to be armed
before the spawn, or it missed the event (pico-endless, 5afe2da).

Before:

```
task Mission (m) {
    goto m.at
    do {
        val c = await <:yes || :no>
        set m.ok = c ?? :yes
    }
    emit @2 :offered                ;; the offer ended, accepted or not
    if !m.ok { return }
    ::active::
    ...
}
if m.at == nil {                    ;; a new offer, not a loaded mission
    par :any {
        await :offered
    } with {
        val t = spawn @missions Mission(m)
        await t                     ;; declined: the task ends
    }
} else {
    spawn @missions Mission(m)
}
```

After:

```
task Mission (m) {
    goto m.at
    do {
        val c = await <:yes || :no>
        set m.ok = c ?? :yes
    }
    ::offered:: -> emit             ;; the offer ended, accepted or not
    if !m.ok { return }
    ::active::
    ...
}
val t = spawn @missions Mission(m)
if m.at == nil {                    ;; a new offer, not a loaded mission
    await @t ::offered::            ;; at once if it already ended
}
```

### Each way a task ends is a branch of `par :any`, with its consequence inside (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `end-par-branch`
- Rule: SHOULD (uncertain). Write each way a task ends as a branch of `par :any` with its consequence inside.
- Signal: review only
- Exceptions: -

```
;; not
watching true -> filter \{ pub.pos.x>1 } {
    watching :collided { par { <move> } with { <draw> } }
    spawn @deads Dead(pub.pos)
}

;; but (birds-08)
par :any {
    await :collided
    spawn @deads Dead(pub.pos)
} with {
    loop us on :clock { <move> ; until (pub.pos.x > 1) }
} with {
    loop on :draw { <draw> }
}
```

### One task per key, each awaiting its press and then its release (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `task-per-key`
- Rule: SHOULD (uncertain; maybe MUST). Give each key a task that awaits its press then its release.
- Signal: review only
- Exceptions: -

Not one loop with a `match` and a `var key`: that version lost releases
when another key was pressed (rocks Ship).

```
val task Key (k, dx, dy) {
    loop {
        await :key.dn &[key=V.ctl.move[k]]
        set acc.x += dx ; set acc.y += dy
        await :key.up &[key=V.ctl.move[k]]
        set acc.x -= dx ; set acc.y -= dy
    }
}
spawn Key(:l, -0.1, 0)      ;; and :r, :u, :d
```

### A key by its transitions (the author, lessmilk, 2026-12-21)

- Id: `key-transitions`
- Rule: MUST for a press: `await :key.dn &[key=k]`, not an update that polls the key. SHOULD: holding, alone, is `watching :key.up`.
- Signal: `await :update\b[^;]*\b(key_down|cursor_down)\(` (the `until` form and the old `-> filter` form)
- Exceptions: where the key meets other state in the update (the ground, a count, a muted task), or several keys with a priority, the poll of the level stays, as the original polls `isDown` in its update.

The author: "sobre cursor_down(keys,...) pq nao usar transicoes? watching
:key.up [...] {"; then "7A 8A" (one key as transitions; directions keep
the poll), and "7A" for the levels of this entry. Later (2026-12-21):
"nao faz sentido tratar up de forma especial. o query de teclas ja estava
bom antes": the task with labels `::up::`/`::held::` only renamed the poll
and went (lessmilk abdf2c5).

```
;; not
await :update until game.cursor_down(keys, :Arrow.Up)

;; but: a press (the update of its frame after it, where the original
;; reacts in the update)
await :key.dn &[key=:Arrow.Up]
await :update

;; held at the end of a wait (Over of Pixel War)
val time = eng.now() + 800
loop {
    ::up::
    await :key.dn &[key=:Arrow.Up]
    ::held::
    until watching :key.up &[key=:Arrow.Up] {
        await :update until time < eng.now()
    }
}
```

A task sees only the presses after it starts: a key held from the screen
before is up until pressed again (createCursorKeys, input.reset), with no
frame counts. Complements `task-per-key`. doc/keys-labels.md of lessmilk.

### A few named tasks go in a table; a pool is for a varying number (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `named-tasks-table`
- Rule: SHOULD. Keep a few named tasks in a table; a pool for a varying number.
- Signal: review only
- Exceptions: -

```
pin ships = [ L = spawn :L ts.Ship(...), R = spawn :R ts.Ship(...) ]
val _, _, t = await <ships.L || ships.R>
```

### Drawing and animation go in a `spawn { }` at the start of the task (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `draw-spawn-first`
- Rule: SHOULD. Put drawing and animation in a `spawn { }` at the start of the task.
- Signal: review only
- Exceptions: -

The body of the task then reads as its life, in sequence (rocks Meteor,
Shot).

### A direction or a side is a tag; one `match` gives all that depends on it (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `side-tag-match`
- Rule: SHOULD. Make a direction a tag and derive all that depends on it from one `match`.
- Signal: review only
- Exceptions: -

```
val y, dy = match from.y { :N => (0, 1) ; :S => (1, -1) }
```

### Who spawns draws the random choice; the task only receives it (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `spawner-draws-random`
- Rule: SHOULD. Draw random choices at the spawn and pass them to the task.
- Signal: review only
- Exceptions: -

```
ts.Meteor([x = math.random([:W,:E]), y = math.random([:N,:S])])
```

### An `await` is never in the middle of an expression (the author, pico-endless, 2026-12-16)

- Id: `await-statement`
- Rule: MUST. Write an `await` as a statement or the whole right side of a declaration.
- Signal: `\(await\b|\b(match|if|until|while|return|ifs) +\(?await\b|await\b(?:(?!\b(until|while)\b)[^;\n{])*\)\[` (Python/PCRE: the value ends at `until`/`while`)
- Exceptions: `await(d)` as a duration

The author: "await nunca em meio de expressao". An `await` is a
statement of its own, or the whole right side of a declaration.

```
;; not
if (await :choice)[0] == 2 { ... }
match await Conv(m) { ... }

;; but
val c = await :choice
if c[0] == 2 { ... }

val end = await Conv(m)
match end { ... }
```

In a task that is entered by `goto`, a jump may not skip a declaration,
so each such `val` goes in a block:

```
goto m.at
do {
    val c = await :choice
    if c[0] == 2 { return rt.declined(m) }
}
::active::
```

An awaited value that must be pinned (a native that a task takes as
`pin s`) is pinned at the await and unpinned into the spawn; a `val`
there fails at run time with "invalid pin : native named" (env-uv, D5):

```
pin c = await uv.tcp.accept(srv)
spawn @cs Client(unpin c)          ;; task Client (pin s)
```

### `super` in a function, `Super` in a task (atmos-oo#11)

- Id: `super-capital`
- Rule: MUST. Use `Super(...)` for the parent task, only in `await` or `spawn`; `super` in a function.
- Signal: `(await|spawn) +super\(`
- Exceptions: -

The author: "deveria ser `Super` para task e `super` para funcao", as
task names are capitalized. `Super(...)` is the parent task, to be
awaited or spawned; only in `await` or `spawn` (lang-next oo-follow).

```
;; before
task Bad (b :Bad.Walker) {
    par { await super() } with { loop on :wall { turn(b) } }
}

;; after
task Bad (b :Bad.Walker) {
    par { await Super() } with { loop on :wall { turn(b) } }
}
func area (s :Shape.Rect.Sq) { super() + 1 }
```

### A phase of a task is read by its label (the author, atmos#231, 2026-12-18)

- Id: `phase-by-label`
- Rule: MUST. Read the phase of a task with `t ?? ::x::`, never with a field that repeats it or with `data.at(t)` by position.
- Signal: `data\.(path|at)\([^)]*\)\[|\.(state|phase|mode) *(==|!=) *:`
- Exceptions: a whole path saved to a file (`data.at(t)` dumped for a `goto`)

A phase is a stretch of code with a label; who is outside tests the label.
`data.at(t)` is the path a `goto` restores, not a query: indexing it
depends on the shape of the code and breaks silently when a `par` branch
moves.

```
;; before (sdl-flare, src/hud.atm, de88afe)
(tag(data.path(t)[0]) == :down) && inside(b)
;; after (3d12f65)
(t ?? ::down::) && inside(b)
```

### A field is data, not a phase (the author, sdl-pingus, 2026-12-17)

- Id: `field-is-data`
- Rule: MUST. Keep in a field only a value that is data in itself (a position, a score, the action chosen from a table that drives what runs), never a copy of where the code is.
- Signal: `set +pub\.(on|done|dead|active|landed|ready|down) *= *(true|false)`
- Exceptions: a value the original prints or saves as data (say so in the port's doc)

In sdl-pingus the action of a pingu is a value chosen from a table
(`await ACTIONS[act](...)`), so `pub.act` is data and others read `t.act`,
as `pingu.current_action` in Céu. A flag set when control enters a phase
and cleared when it leaves is a copy of the label: use the label.

```
;; before (env-ray, classics/asteroids.atm)
set pub.on = true ; par {...} with { await :hit } ; set pub.on = false
if m.on && collide(...)
;; after
::on:: par {...} with { await :hit } ; ::off::
if (m ?? ::on::) && collide(...)
```

### A question to a task is not an event that comes back (the author, sdl-pingus, 2026-12-17)

- Id: `no-round-trip`
- Rule: MUST. Never ask a task with an emit whose payload has a reply field that the receiver sets; read its label or field.
- Signal: `\[[^]]*\b(ok|reply|resp|answer) *= *(false|nil)\b`
- Exceptions: -

The author: "trocou ler uma variavel por um evento de ida e volta? se for
isso, pessimo!". An order is an event (`emit @t :x`); a question is a read
(`t ?? ::x::`, `t.x`).

```
;; before (sdl-pingus, game/pingu/pingu.atm, 3de031b)
func would (t, act) {
    val e = :pingu.would [act=act, ok=false]
    emit @t (e)
    e.ok
}
;; after (440a2e9)
func would (t, act) { t.act != act }
```

### An emit is written where it is used (the author, ray-lessmilk Man vs Penguins, 2026-12-21)

- Id: `emit-direct`
- Rule: MUST. Write an emit where it is used; do not wrap it in a function or lambda.
- Signal: `=\s*\\\{\s*emit\b[^}]*\}`
- Exceptions: -

A name for an emit hides that the code orders something at that point.

```
;; before (ray-lessmilk, man_penguins/play.atm)
val new_enemy = \{ emit :penguin }
...
new_enemy()

;; after
emit :penguin
```

### State that others read is a shared table, not getters (the author, ray-lessmilk Man vs Penguins, 2026-12-21)

- Id: `state-table`
- Rule: SHOULD. Keep state that other code reads (a trace, another module) in a shared table, not in a `var` exposed by lambda getters.
- Signal: `\w+\s*=\s*\\\{\s*[a-z_][a-z_0-9.]*\s*\}`
- Exceptions: a hook that computes something; a hook the caller replaces.

```
;; before (ray-lessmilk, man_penguins/play.atm)
var score = 0
Traced([ score=\{ score }, best=\{ best }, jump=\{ jump_count } ])

;; after
pin st = [score=0, best=0, jump=1]
Traced([..., st=st])
```

## Syntax & Style

### Imports in groups, aligned (the author, lessmilk, 2026-12-21)

- Id: `import-block`
- Rule: SHOULD. Imports at the top in three groups, each followed by a blank line: the standard modules, the libraries of the project, the files of the program; the `=` aligned in a column.
- Signal: review only
- Exceptions: an import that must come after a statement (a file that loads images after the window is open) starts its own block.

The author: "os import podem ficar alinhados em coluna tb? Separar os
imports std com linha em branco, mesma coisa apos imports do jogo".

```
;; not
import math, to
val eng = import "../../lib/engine.atm"
val physics = import "../../lib/physics.atm"
val common = import "common.atm"
pin IMG = [...]

;; but
import math, to

val eng     = import "../../lib/engine.atm"
val physics = import "../../lib/physics.atm"

val common  = import "common.atm"

pin IMG = [...]
```

### A long predicate goes in parentheses; its terms do not (env-iup#20)

- Id: `predicate-parens`
- Rule: SHOULD. Put a long predicate in parentheses, its terms without.
- Signal: `until +[^( ].*(\|\||&&)`
- Exceptions: -

The author: "Para um until desse tamanho, vale a pena parenteses em
volta". The operators follow the precedence of C, so the terms inside
need no parentheses of their own. A string literal in a comparison is in
parentheses anyway (#175).

```
loop e on :mouse.button.dn &[button=:left, status=[double=true]] {
    <...>
}
until (rect.x<0 || rect.x>1 || rect.y<0 || rect.y>1)
if tag(t1)!=tag(t2) && pico.vs.rect.rect(t1.rect,t2.rect) { <...> }
```

### Exclusive cases go in an `ifs` (env-iup#22)

- Id: `exclusive-ifs`
- Rule: SHOULD. Write exclusive cases as one `ifs`.
- Signal: review only
- Exceptions: -

```
;; before
if e.button == :left && c == nil { <...> }
if e.button == :right && c != nil { <...> }

;; after
ifs {
    e.button == :left && c == nil  => { <...> }
    e.button == :right && c != nil => { <...> }
}
```

### A value nobody uses needs no declaration (env-uv#25)

- Id: `no-unused-val`
- Rule: SHOULD. Drop `val _ =` and write the expression as a statement.
- Signal: `\bval +_ *=`
- Exceptions: -

An expression is a statement: drop the `val _ =` (the author,
2026-12-02: "pra que a val?"). A `do` that only hid a name goes with it.

```
;; not
do {
    val _ = catch true { await uv.fs.unlink(path) }
}
;; but
catch true { await uv.fs.unlink(path) }
```

### A statement takes its argument with no parentheses (env-iup#18)

- Id: `statement-no-parens`
- Rule: SHOULD. Write `emit`, `await`, `throw`, `return` with no parentheses; parenthesize outside as a left operand.
- Signal: `\b(emit|throw)\(`
- Exceptions: `await(d)` for a duration expression

`emit`, as `await`, `throw`, and `return`, is a statement, not a call.

```
;; before
emit(:action [h=but])

;; after
emit :action [h=but]
```

As the left operand of a binary operator, a call or an await with no
parentheses is an error (atmos-lang#141, #143, #145, from
pico-frescogo#29): the author, "Por fora. Pois queremos usar a forma
sem parenteses. Exemplo: set x = f y". Keep the form with no
parentheses, and put the parentheses outside when it is an operand.
`1 + f y` stays valid: only the left operand is concerned.

```
;; before (an error: invalid call : use parentheses to disambiguate)
set x = f y + 1
;; after
set x = (f y) + 1                    ;; or f(y + 1), if that is meant

;; before (an error: invalid await : use parentheses to disambiguate)
await CONF.radar.resaque * 1ms
;; after
await(CONF.radar.resaque * 1ms)      ;; the duration
                                     ;; or `val v = await x` then `v * 1ms`
```

### A small function is a lambda (pico-1oom#16)

- Id: `small-fn-lambda`
- Rule: SHOULD. Pass a small function as a lambda, not `func () {...}`.
- Signal: `[(,] *func *\(`
- Exceptions: -

The author, on getters and setters: "Pq não usar lambda?".

```
;; before
CFG_ITEM_BOOL("undo", func () { game_opt_undo_enabled }, func (v) { set game_opt_undo_enabled = v })

;; after
CFG_ITEM_BOOL("undo", \{ game_opt_undo_enabled }, \{ set game_opt_undo_enabled = it })
```

### A search in chain stops at the first hit with `||` (pico-1oom#18)

- Id: `search-or-chain`
- Rule: SHOULD. Write a first-hit search with `\|\|` and `cond && f(x)`, not a table of pairs.
- Signal: review only
- Exceptions: -

A search in chain that stops at the first hit is written with `||` (and
`cond && f(x)` for a guarded step), not with a table of `[cond, x]` pairs
walked by a loop (the author, 2026-12-11, in pico-1oom: "sim, aplica").
A false guard gives `false`, so a result that must be nil ends in
`|| nil`.

```
;; not
pin tbls = [ [cond=true, tbl=A], [cond=use_cfg, tbl=B] ]
loop _, t in tbls { if t.cond { val o = find(name, t.tbl); if o != nil { return o } } }
;; but
val f = \(tbl) { find(name, tbl) }
val o = f(A) || (use_cfg && f(B))
```

### `print` of one literal goes without parentheses (atmos-review#15)

- Id: `print-literal`
- Rule: SHOULD. Write `print "x"` for one literal; keep parentheses otherwise.
- Signal: `print\("[^"]*"\)`
- Exceptions: Several arguments or an expression

A `print` of one literal argument goes with no parentheses (the author,
2026-12-11, in atmos-review: "Prefiro sem parenteses"). With several
arguments or an expression, it keeps them. Applied in lang 99907e7.

```
;; not
print("Bye!")
;; but
print "Bye!"
print("Tick", i)
```


### A kind is the tag of the task, given at the spawn (the author, env-pico rocks, 2026-12-15)

- Id: `kind-is-task-tag`
- Rule: SHOULD (uncertain). Give a task's kind as its tag at the spawn, and its children `tag(pub, me)`.
- Signal: `set +pub\.\w+ *= *:[A-Z]\w* *\[`
- Exceptions: -

The kind of a task (a side, a sort of object) is the tag of the task
itself, given at the spawn (atmos#216), and its data are plain fields
(`pub.rect`). A
task it spawns for the same side (a shot of a ship) takes the same tag,
`tag(pub, me)` with `me = tag(pub)`; no `:L.shot`.

```
;; not
set pub.rect = :M [ ... ]
(t1.rect ?? :L) && (t2.rect ?? :L)

;; but
spawn @meteors :M ts.Meteor([...])
L = spawn :L ts.Ship(shots.L)
if tag(t1)!=tag(t2) && pico.vs.rect.rect(t1.rect,t2.rect) { <...> }
```

### The data of a task are its fields (events, lang a18129be, 2026-12-17)

- Id: `data-as-fields`
- Rule: MUST. Write a task's data as named fields of `pub`; await its end value.
- Signal: `\btask\.[a-z_]+` (`set pub = [...]` is valid since atmos#229)
- Exceptions: -

`pub` is the running task (atmos#229). A task writes its data as fields,
`set pub.x = v` (or `set pub = [...]` for the whole record),
and others read `t.x`. A value that a task gives at its end is awaited
(`val v = await t`), not read from a field. Name each field after what
it holds (`pub.rect`, `pub.pos`), also when there is only one.

### A constant table is a frozen literal on the call itself (env-pico#65, #76; atmos#214; the author's env-pico edits, 2026-12-14)

- Id: `frozen-literal-call`
- Rule: SHOULD. Write a table of literals passed to a call as `&[...]` on the call; last argument with `<-`.
- Signal: `<-- *&\[`
- Exceptions: -

A table of literals passed to a call is written as `&[...]` right on the
call, so it is built once, not at every frame:
`pico.open &[ title=..., dim=[...] ]`, `pico.set.pencil &[ color=:white ]`,
`await :key.dn &[char='p']`, `watching :key.dn &[key=:Enter] { ... }`.
Since atmos#214, `f &[...]` is a call with no parentheses.
The same holds for an inner table of literals when the outer table varies
(pico-slides#115, the author's "Ok"): `pico.set.pencil([ color=f.bg, shape=&[style=:fill] ])`.

A constant last argument goes with `f(a) <- &[...]`, not `<-- &[...]`
(since #65, `&[...]` is a single unit). When the line passes 80 columns,
the continuation line starts with the `<-` (the author, env-pico 67afa79,
2026-12-15):

```
pico.output.draw.image("res/pause.png")
    <- &['%', x=0.5, y=0.5, h=0.4]
```

A prefix on a name still needs parentheses with a single pipe:
`f <- (-x)`, `f <- (&x)`.

### A loop with no variable has none

- Id: `loop-no-var`
- Rule: SHOULD. Write `loop in n`, not `loop _ in n`.
- Signal: `loop +_ +in\b`
- Exceptions: `loop _,v in t`

`loop in n {...}`, not `loop _ in n {...}` (the author, 2026-11-22). A
`loop _,v in t` that uses the value stays.

### A constant used in one place is written there (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `constant-inline`
- Rule: SHOULD. Write a constant used in one place there, not as a top-level name.
- Signal: review only
- Exceptions: -

No `SHIP_*` name at the top of the module for a value used once.

### The library's `math.clamp` and `math.random([a, b])`, not own functions (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `library-clamp-random`
- Rule: SHOULD. Use `math.clamp` and `math.random([a, b])`, not own helpers.
- Signal: `func +(between|random_signal|clamp|sign)\b`
- Exceptions: -

`x -> math.clamp(lo, hi)` (or `math.clamp(x) <- (lo, hi)`) and
`math.random([1, -1])` (atmos#219, #220) replace a local `between` or
`random_signal`.

### No trailing `_` for a clash that does not exist (the author, ray-lessmilk Man vs Penguins, 2026-12-21)

- Id: `no-name-suffix`
- Rule: SHOULD. Do not add a trailing `_` to a name to avoid a clash that does not exist (a val and a label of the same name do not clash).
- Signal: `val\s+\w+_\s*=\s*import\b`
- Exceptions: a name that is a keyword (`set_`, `on_`) or that shadows a name in use.

```
;; before (ray-lessmilk, i_hate_rabbits/play.atm)
val menu_ = import "menu.atm"

;; after
val menu = import "menu.atm"
```

## Modules & Libraries

### A file that is one task is imported as a task (the author, pico-lessmilk and env-pico rocks, 2026-12-23)

- Id: `import-task`
- Rule: SHOULD. A file whose value is one single task, with only imports beside it, holds the body of the task and is imported with `import task`; the parameters come in a `val a, b = ...` after the imports.
- Signal: review only
- Exceptions: a file with constants, images, sounds, or helpers beside the task, or that exports another name, stays a module: what is at the top of a task file runs at each start.

The author: "I think this makes sense for any module that returns a single
task" (relayed by pico-lessmilk); on the parameters: "Não pode usar ... ?".
A function of the file takes `val func`. All who import the file change
together: it is a task or a module, not both. A task that starts itself
stays a named task.

```
;; not
val eng = import "engine.atm"           ;; walker.atm

task Walker (p, g) {
    <...>
}

[Walker=Walker]

val walker = import "walker.atm"        ;; main.atm
spawn walker.Walker(p, g)

;; but
val eng = import "engine.atm"           ;; walker.atm

val p, g = ...
<...>

val Walker = import task "walker.atm"   ;; main.atm
spawn Walker(p, g)
```

### The names of a module go by its prefix (sdl-tux#33)

- Id: `module-prefix`
- Rule: SHOULD. Name a module by its file, with no prefix (`val sprite = import "sprite.atm"`, not `lib_sprite`), and write its names through it (`sprite.Sprite`), not copied out, also a single one.
- Signal: `val +[A-Z_]+(, *[A-Z_]+)+ *= *[A-Z]\w*\.[A-Z_]+, *[A-Z]\w*\.`
- Exceptions: -

The author: "Pq não usar O.*? Fica mais claro, não?" (2026-12-02). Do
not copy the names of a module out of its export table: write them
through the module. The prefix says where a name comes from, and each
name is written once, also a single one (the author, lessmilk, 2026-12-21:
"uso de `lib_*`. pq nao sem o `lib_`"; "exagero de val (a,b,c) = ... pq
nao usar o caminho completo"; "6A").

```
;; not
val O = import "object.atm"
val COL, HIT, PLAYER, KIND = O.COL, O.HIT, O.PLAYER, O.KIND
set pub.resp = HIT.FORCE

;; but
val O = import "object.atm"
set pub.resp = O.HIT.FORCE
```

```
;; not
val lib_eng = import "../../lib/engine.atm"
val rand = lib_eng.rand
val Sprite, Text = (lib_sprite.Sprite, lib_sprite.Text)

;; but
val eng    = import "../../lib/engine.atm"
val sprite = import "../../lib/sprite.atm"
eng.rand(n) ; sprite.Sprite(...)
```

Applied in ray-lessmilk (2026-12-21, 36/36 traces identical).

Applied in sdl-tux 43967ea (73/73 traces identical).

### The idiom of the library is fine (env-iup#23)

- Id: `library-idiom-ok`
- Rule: SHOULD. Keep a library's own idiom (data in the control) where the C does the same.
- Signal: review only
- Exceptions: -

A datum of the program kept in the control, as IUP does
(`cell=id` at creation, `iup.get(e.h, "CELL")` in the event), is not a
workaround: the C version does the same.

## Environments

### An event does not carry an encoding of the library (env-iup#19, env-iup#21)

- Id: `env-decodes`
- Rule: SHOULD (uncertain; maybe MUST). Decode library encodings in the environment into tags and booleans, one name everywhere.
- Signal: `string\.sub\([^)]*\) *(==|\?\?)|\.button *== *[0-9]`
- Exceptions: -

What the library packs in a string of fixed positions or in a bare
number is decoded by the environment, with the tests of the library
itself: a table of booleans, a tag.

```
;; before
(string.sub(e.status, 5, 5) == "D")     ;; the 6th byte of a string of IUP
(e.button == 1)                         ;; the left button

;; after
e.status.double
(e.button == :left)
```

The same thing has one name everywhere: the buttons are `left`,
`middle`, `right` both in `e.button` and in `e.status`.

### Extra fields pass, missing or wrong values raise (atmos#166)

- Id: `border-checks`
- Rule: MUST. At a border, raise on a missing required or wrong-type argument; ignore unknown fields.
- Signal: review only
- Exceptions: `nil` default where documented

At a border (an environment function, a library, an option table), an
argument that is required and missing, or a value of the wrong type,
raises with the name of the argument. A field the function does not know
is ignored, even when it is a typo (`sdl.window([widht=320])` opens with
the default width). `nil` means "use the default" only where the
documentation says so, and the default is applied in Atmos, before the
native code (`val a = alpha || 255`, then `$a:int`). (the author,
2026-12-06: "campos a mais não tem problema, mesmo os que sejam erro de
digitação. O problema é não passar obrigatórios ou valores errados".)

### A scaled step once per frame is `loop dt on :clock` (atmos#165)

- Id: `step-on-clock`
- Rule: SHOULD (uncertain; maybe MUST). Write a game-speed step as `loop dt on :clock`, not `:frame` or a new event.
- Signal: `loop +\w* *on +:frame\b`
- Exceptions: Once per frame with timers: sum pieces

In an environment with frames (env-sdl), the time passes once per frame,
scaled by the game's factor (`sdl.clock(f)`; 0 stops it). A step that must
follow the game's speed, as movement and collisions, is `loop dt on :clock`,
not a new event and not `:frame` (which carries wall time). (the author,
2026-12-09, "#G1: sim".)

Unless timers cut the frame: `:clock` comes in more than one piece in a
frame where a timer expires (sdl-snxkx: 38 frames in `arena`, 45 in
`elites`), so `loop dt on :clock` steps twice there. A step that must run
once per frame sums the pieces (sdl-snxkx `:step [us]`) until atmos-envs
#22 decides who emits the time (atmos#202).

### Text from Atmos is read with `$s:text`; numbers with `$x:int`/`$x:number` (atmos#120a, #160b)

- Id: `native-text-arg`
- Rule: MUST. Read a text in a native with `$s:text`, numbers with `$x:int`/`$x:number`.
- Signal: `A_STR_OF\(\$` (over natives)
- Exceptions: -

A native that reads a text argument uses `$s:text`: a slice, a void
string or a non-string raises instead of being skipped. A number goes by
`$x:int` or `$x:number`, checked the same way.

```
;; not
`:number text_width(($s.type == A_BYTES) ? A_BYTES_OF($s)->s : "")`

;; but
`:number text_width($s:text)`
```

### pico: sizes by height (the author's env-pico edits, 2026-12-14)

- Id: `pico-height`
- Rule: SHOULD. Size a pico image or rectangle by its height in `%`.
- Signal: `\['%'[^]]*\bw *=`
- Exceptions: -

In pico, an image or a rectangle is sized by its height in `%` and the
width follows the aspect ratio: `['%', ..., h=0.15]`,
`pico.get.image(up, ['%', h=0.15])`.

## Traps

Behaviours of the language that broke a program with no diagnostic and
were caught only by its tests. Not style: know them when writing.

### A task spawned inside an `if` dies with the `if` (pico-frescogo#35)

- Id: `spawn-in-if`
- Rule: MUST. Spawn a task that outlives an `if` in a pool or as the `if`'s value, not with `await false`.
- Signal: `^\s*if\b[^{]*\{\s*spawn +[A-Z]`
- Exceptions: `await false` holding a `par` branch or kept alive by its owner

`if RADAR != nil { spawn Leitor() }` is refused (`invalid spawn : task
aborted at end of block`): the task belongs to the block of the `if`.
Keep the task in a block that outlives the `if` (atmos#159, the author,
2026-12-09, "#159: sim"): spawn it in a pool, or take the value of the `if`
(with no `else` the value is `nil`). Not `await false` inside the task.

`await false` stays right where it holds a branch of a `par` that must not
end (`par :any { await Tutorial() } with { await RunClock(run) }`, with
`await false` at the end of `RunClock`), or keeps a task alive until its
owner ends it: the trap is only an `await false` that stands for an `if`
around a spawn (sdl-snxkx #200; atmos#202).

```
spawn @ts Leitor()                      ;; inside the if: the pool owns it

val leitor = if RADAR != nil => spawn Leitor()  ;; lives while `leitor` does
```

### A plain `emit` inside a named task stays in that task (pico-frescogo#36)

- Id: `emit-target`
- Rule: MUST. Name the target (`@:parent`, `@:global`) when an emit must leave its named task.
- Signal: `emit @[0-9]+ :` (a level by number: name the target)
- Exceptions: -

The default target is the running named task. A reader task that emits
its hits with `emit e` never reaches the code that spawned it (it did
while it was a transparent `spawn { }`). Name the target:

```
emit @:parent e
```

The same from inside a presentation task towards the drawing tasks of
the whole program: `emit @:global e` (pico-frescogo, bccb8b9).

### A pattern takes the subtypes (pico-frescogo, bccb8b9)

- Id: `sibling-layers`
- Rule: SHOULD (uncertain; maybe MUST). Make layers that must not mix sibling tags, not parent and subtype.
- Signal: review only
- Exceptions: -

Layers of drawing as `:desenho` and `:desenho.base` do not separate:
`await :desenho` also takes `:desenho.base`. Make the layers siblings:
`:tela.fundo`, `:tela.frente`.

### After `->`, a pipe of `iter` and a declared name of the same name (atmos#204.1)

- Id: `pipe-name-clash`
- Rule: MUST. Qualify (`iter.max`) or parenthesize (`(max)`) a pipe whose name is also declared.
- Signal: review only (compile error)
- Exceptions: -

`-> max` with a local `max` (or `-> vector` after `import vector`) is a
compile error since lang main 08854a7 (before, the declared name won
silently). Write the one you mean:

```
xs -> iter.v -> iter.max -> run         ;; the pipe of iter
xs -> iter.v -> (max) -> run            ;; the declared max
```

### A tag value against a type name: `??` answers two questions (atmos#204.2)

- Id: `tag-vs-type`
- Rule: MUST. Ask `is.type` or `is.under` where a variable may hold a tag; a string is `:bytes`.
- Signal: `type\([^)]*\) *== *:string|\?\? *:string\b`
- Exceptions: -

For `ty = :number.integer`, `ty ?? :tag` is true (the type of a tag is
`:tag`) and `ty ?? :number` is also true (`:number` is a dot prefix of the
tag), although `ty` is not a number. Where a variable may hold a tag, ask
the question you mean (the author, 2026-12-09, "a, sim"):

```
is.type(ty, :number)        ;; false: the type of ty is :tag
is.under(ty, :number)       ;; true: the tag ty is under :number
```

A string has the type `:bytes`: `type(s) == :string` was never true
(pico-frescogo loaded no sound); write `s ?? :bytes`.

### `--test` runs no loop: a headless run is a normal run (atmos#204.4)

- Id: `headless-run`
- Rule: SHOULD. Run headless with the driver off screen, not under `--test`.
- Signal: review only
- Exceptions: -

Under `--test` no time passes and no environment steps: an `await` left at
the end of the main chunk ends the program silently. To run the program for
real without a window (an export, a CI run), run it normally with the
driver of the library off screen, as `SDL_VIDEODRIVER=dummy` for env-sdl
(pico-slides PDF export; the author, 2026-12-10, "a, sim").

### With holes, `#` is any border (atmos#153, as Lua)

- Id: `no-holes`
- Rule: MUST. Free a reusable position with `false`, never `nil`.
- Signal: `set +[\w.]+\[(i|j|n|idx|[0-9]+)\] *= *nil\b` (an index, not a key of a table)
- Exceptions: Removing the last element

`[1, nil, 3]` and `[1, 2, 3]` after `set t[1] = nil` print the same and
may give different `#` and `@+`. A sequence has no holes: to free a
position that will be reused, write `false`, not `nil`.

### A spawn into a full pool gives `nil`, with no error (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `full-pool-nil`
- Rule: MUST. Do not use the result of a spawn into a bounded pool unchecked; tag from inside.
- Signal: `tag\(spawn +@`
- Exceptions: -

`tag(spawn @shots Shot(...), me)` crashed rocks at the 4th shot of
`tasks(3)`. The task tags itself instead: `tag(pub, me)`.

### A variable inside an await pattern is read once, when the await starts (the author, env-pico rocks and birds, env-pico#87, 2026-12-15)

- Id: `pattern-var-once`
- Rule: MUST. Use a filter, not the pattern, for a variable that may change during the wait.
- Signal: review only
- Exceptions: Variable fixed before the await

`loop on :key.up [key=key]` with `key` still `nil` takes any key. If the
variable changes during the wait, use `-> filter \{ it.key == key }`.
