# TODO of the session `atmos-libs`

The standard libraries of Atmos, in general. Opened 2026-12-03 at the
author's request in `atmos-iter` (`#39a`). Material:
`261203-libs.md`. Owner of iteration (`next`, `iter`) and of `to.*`:
`atmos-iter`.

## Index

| # | Title | State |
|---|---|---|
| #1 | The rule of where a function lives | decided: #1a (2026-12-03) |
| #2 | `X`: one module, two, or split by family | decided: #2d (2026-12-03) |
| #3 | A deep `print`/`to.string`: cycles, shared values, natives, strings inside | decided: #3a (2026-12-03) |
| #4 | The form of deep comparison (`X.eq` and the order) | closed 2026-12-03: `is` (#14a), no operator for `xis.deep` (the author: "acredito que não") |
| #5 | Remove `X.xin` (alias of `X.in`) | closed 2026-12-03: `X` goes (#2d); membership is `xis.in` |
| #6 | `io` in a reactive language (blocking reads) | skipped by the author (2026-12-03: "pulamos essa"); #6a stays the recommendation |
| #7 | `os.clock`, `os.time` | skipped by the author (2026-12-03: "pulamos tb"); #7a stays the recommendation |
| #18 | Integers and floats in the library: subtypes of `number` | decided: #18a (2026-12-03) |
| #19 | How the manual presents the libraries | skipped by the author (2026-12-03: "pular"); #19a stays the recommendation |
| #17 | Which functions are born open | decided: #17a (2026-12-03); to revisit later: opening others (`xis.deep` first, #17b) |
| #9 | One structural subtyping: `X.gte`/`X.lte` and the pattern rule of `??` as `xis.sub` | decided: #9a with `xis.sup` (2026-12-03), the rule inside moved to #10 |
| #10 | `xis.sub`/`xis.sup`: `??` inside, or the exact rule of `X.gte` | decided: #10a (2026-12-03) |
| #11 | The final definition of `??` | decided: #11b (2026-12-03) |
| #12 | Drop `is.prefix`: `xis.sup` already covers the dot prefix of strings | decided: #12b, kept, an error on a value that is not a string (2026-12-03) |
| #13 | The order of the arguments in `is` | decided: #13a (2026-12-03) |
| #15 | The name of the deep equality: `is.eq` or `xis.deep` | decided: #15b, `xis.deep` (2026-12-03) |
| #16 | The manual presents each derived `is` by a sentence and its code | decided: #16a (2026-12-03) |
| #14 | Two primitives under `is` (`xis.deep`, `xis.dot`), the rest defined from them | decided: #14a (2026-12-03) |
| #8 | `??` as the union of named parts (the author's remark "A", 2026-12-03) | decided: #8a (2026-12-03) |

## #1. The rule of where a function lives

Decided `#1a` (the author, 2026-12-03: "#1a, mas quero uma tabela com:
modulo | descricao | funcoes separadas por virgula em ordem alfa").

A function lives in the module of what it builds, or of the type of its
first argument (`vector`, `string`, `math`, `io`, `os`). Three modules
cut across types: `iter` walks any iterable (and never changes it),
`to` converts, `X` does deep structural operations. Globals are only
`_G`, `assert`, `next`, `print`, `type`. Rejected: `#1b` (Lua's layout,
case by case), `#1c` (no globals at all).

The library under `#1a` and the decisions of `atmos-iter` (`#33d`,
`#39a`, `#32a`), not all implemented:

| Module | Description | Functions |
|---|---|---|
| globals | the core, with no module | `_G`, `assert`, `next`, `print`, `tag`, `type` |
| `io` | files and standard streams | `close`, `lines`, `open`, `read`, `write` |
| `iter` | walks any iterable, never changes it | `all`, `any`, `fields`, `filter`, `find`, `fold`, `keys`, `map`, `max`, `min`, `sum`, `zip` (`values` removed, `atmos-iter#52a`) |
| `math` | numbers | `abs`, `acos`, `asin`, `atan`, `atan2`, `ceil`, `cos`, `exp`, `floor`, `huge`, `log`, `max`, `min`, `pi`, `pow`, `random`, `randomseed`, `sin`, `sqrt`, `tan` |
| `os` | the operating system | `clock`, `exit`, `getenv`, `remove`, `time` |
| `raw` | the native form of each open function or operator | `equal`, `next`, `to.number`, `to.string`, `to.table`, `to.vector` |
| `string` | text | `byte`, `char`, `find`, `format`, `join`, `len`, `lower`, `rep`, `split`, `sub`, `upper` |
| `to` | conversion, open | `number`, `string`, `table`, `vector` (`tag` later) |
| `vector` | vectors | `clear`, `insert`, `remove`, `sort` |
| `X` | deep operations | `copy`, `dump`, `eq`, `gt`, `gte`, `in`, `load`, `loadx`, `lt`, `lte`, `neq`, `nin`, `print`, `tostring`, `xin` |

Corrected the same day (the author's question): `atmos` is not in the
table; on `main` it has only `atmos.next()`, which goes with the move of
the environments to `sleep` (`261202-envs-sleep-wake.md`);
`atmos.status` was removed for `t ?? :xtask.dead`, `atmos.env` for
`env.atm`. `tag` (global on `main`) was missing.

Changes against the manual of `main`: `tostring` and `tonumber` leave
the globals for `to.string` and `to.number`; `vector.of` becomes
`to.vector`; `raw` is new (branch `oo-open`). Names inside `X`
(`X.tostring` against `to.*`) and the split of `X` stay open.

## #8. `??` as the union of named parts

The author, 2026-12-03: "I wonder if `??` should have a number of raw.*
parts, since ?? is a catchall that sometimes does too much". `??` is
true if any of five rules holds (manual, Equivalence): `a == b`; `b` a
dot prefix of `type(a)`; `b` a dot prefix of the string `a`; `b` a dot
prefix of `tag(a)`; `b` a table pattern of `a`. Too much, for example:
`'List' ?? :List` and `'table' ?? :table` are true.

- `#8a` (recommended) a module `is` (`??` reads "is") with one function
  per rule: `xis.type(v, t)`, `xis.tag(v, t)`, `xis.sub(s, t)` (dot
  prefix of strings), `is.pattern(v, p)`; `??` stays their union and the
  manual defines it so. `raw` keeps one meaning, the native form of an
  open function.
- `#8b` the parts under `raw` (`raw.type`, `raw.tag`, ...), as he wrote.
  Mixes two meanings in `raw` unless `??` itself becomes open.
- `#8c` no parts: narrow `??` itself (a string does not match a tag).

## From other sessions

- `atmos-strings#12b` (the author, 2026-12-03): `==`/`!=` with a string
  operand is an error; identity is `raw.equal(a, b)`. No conflict with
  `raw`: it is the native form of `==` (Lua's `rawequal`), so `raw`
  reads "the native form of an open function or operator". `to.tag(s)`
  converts a string to a tag; the global `tag(v)` reads the tag of a
  value: two functions, kept apart. Answered to `atmos-strings`.

## #2d. `X` goes away (after the author's "o eq,neq,etc tb iria pra is.*?")

Every comparison of `X` is a predicate, as the parts of `??` (#8a):

- `is`: `eq`, `in`, `sub`, `sup` (the manual calls `lte`/`gte` "sub"
  and "sup"), with the parts of `??` (`pattern`, `tag`, `type`); the
  negations (`neq`, `nin`) and the strict orders (`gt`, `lt`) go, as
  `!is.eq(a, b)`; the dot prefix of strings joins `xis.tag` once tags are
  a type (until then `is.prefix`, not `xis.sub`);
- `data`: `copy`, `dump`, `load`, `loadx` (a deep copy is the value
  taken as data);
- `print` and `to.string` become deep (`X.print`, `X.tostring` go; #3).

## #9. One structural subtyping

The author, 2026-12-03: "xis.sub/sup sao o que? algum nome alternativo
para is.pattern? ja nao existe um nome que represente essa ideia? parece
algo de subtipagem estrutural".

`X.gte(a, b)` ("sup", manual Deep Ordering): `a` is more general than
`b`: same type, then equal, or `a` a dot prefix of the string `b`, or
every field `k=v` of the table `a` has `X.gte(v, b@k)`. The pattern rule
of `??` is the same idea with `??` on each field: `a ?? p` when every
field of `p` matches in `a`. Both are width subtyping of records
(structural subtyping): a value with more fields is a subtype.
Elsewhere: lodash `isMatch(obj, src)`, Jest `toMatchObject`, Python
`d1.items() <= d2.items()`.

- `#9a` (recommended) one function `xis.sub(v, p)`, "v is a structural
  subtype of p", with the rule of `??` on each field (so a field of `p`
  may be a type or a tag); `X.gte`, `X.lte`, `X.gt`, `X.lt` and the
  name `is.pattern` go; `xis.sup` is `xis.sub` with the arguments swapped,
  not a function.
- `#9b` the same, named `is.match` (lodash); `match` is a keyword,
  accepted as a field name, but it suggests the whole `??`.
- `#9c` keep two: `xis.sub`/`xis.sup` with the rule of `X.gte` (field by
  field `xis.sub`, exact), and `is.pattern` with `??`.

Later the same day the author: "xis.sup continua? acho que por simetria,
sim. até pq nao é equivalente ao !sub, certo?". So `#9a` is amended:
`xis.sup(a, b)` stays, as `xis.sub(b, a)`; it is not `!xis.sub(a, b)`,
since the order is partial (`[x=1]` and `[y=1]` are unrelated: both
false). The list of `is`: `eq`, `in`, `prefix`, `sub`, `sup`, `tag`,
`type`. `#2d`, `#8a`, `#9a` still wait for his approval.

## Decided together: #2d, #8a, #9a

The author, 2026-12-03, on the three recommendations repeated: "sim.
mas estou em duvida sobre sub/sup se devem usar ?? dentro. qual seria o
motivo? e pq seria indesejado usar?". `#2d`, `#8a`, `#9a` (with
`xis.sup`) are decided; the rule inside `xis.sub` goes to `#10`.

## #10. `xis.sub`/`xis.sup`: `??` inside, or exact

For `??` inside: it is the table rule of `??` as it is, so a field of
the pattern may ask for a type or a tag (`[x=1]` under `[x=:number]`).
Against: it mixes data and descriptions of data, since a tag is both,
and the relation stops being an order. Measured on `main`:
`[x=[]] ?? [x=:table]` and `[x=:table] ?? [x=:string]` are true, and
`[x=[]] ?? [x=:string]` is false: not transitive. `X.gte` gives false
to both of the first two: a partial order on data.

- `#10a` (recommended) `xis.sub`/`xis.sup` exact, with the rule of
  `X.gte` (a partial order on data: configurations, saves, a test that
  a result contains a value). The pattern with types and tags is `??`
  itself, whose table rule stays in its definition with no named part:
  `v ?? p` is the function. `??` = `a == b`, `xis.type`, `is.prefix`,
  `xis.tag`, or the field-wise `??` on tables.
- `#10b` `??` inside, as approved in `#9a`; one mechanism, not an order.

`#10a` decided (the author, 2026-12-03: "#10a mas ainda quero confirmar
a definicao final de ??").

## #11. The final definition of `??`

`a ?? b` is true if any holds, in this order (`!?` is the negation):

- `a` and `b` are equal: `a == b`, and strings by content
  (`atmos-strings#12b`);
- `xis.type(a, b)`: `b` is a dot prefix of `type(a)` (`[] ?? :table`,
  `t ?? :xtask`);
- `xis.tag(a, b)`: `b` is a dot prefix of `tag(a)` (`:Pos.Abs [] ?? :Pos`);
- `is.prefix(a, b)`: `a` and `b` are strings and `b` is a dot prefix of
  `a` (`'x.y' ?? 'x'`); joins `xis.tag` once tags are a type;
- `b` is a table (a pattern): `a` is a table, every field `k=v` of `b`
  has `a@k ?? v`, and if `b` has a tag, `xis.tag(a, tag(b))`
  (`[x=1,y=2] ?? [x=1]`, `[x=1] ?? [x=:number]`, `v ?? :List []`).

Unchanged against `main` except the names. What it still does too much
(`'List' ?? :List`) goes when tags are a type: a string is then neither
equal to a tag nor a dot prefix of one.

Options put the same day: `#11a` the pattern as its own rule (`??` on
each field); `#11b` the pattern is `xis.sup(b, a)`, exact, and `??` is
only `==` or a part of `is`. The author: "o padrao nao seria sup?",
then "tendo por #11b. qual seria o uso real que faz sentido para #11a?".
Found in lang: a type asked by a field is only in `tst/cases/is-02.atm`
(`e ?? [mod=:number]`, `await(:Pt [x=:number])`, `[p=:Pos [x=1]] ??
[p=:Pos]`). Measured: `X.gte` already takes the tag of a table with its
subtags, so `[p=:Enemy []]` matches `[p=:Enemy.Boss [x=1]]` under
`#11b`; lost are only a type in a field (`[x=:number]`, written
`until (e.x ?? :number)`) and a bare tag for a tagged table
(`[p=:Pos]`, written `[p=:Pos []]`). Recommendation changed to `#11b`.

`#11b` decided (the author, 2026-12-03: "confirmo"). Final form: since
`xis.sup(b, a)` (the rule of `X.gte`) already holds for `a == b` and for
`b` a dot prefix of the string `a` (measured: `X.gte('x', 'x.y')`,
`X.gte(10, 10)` true), `??` reduces to three parts:

    a ?? b  =  xis.type(a, b)  ||  xis.tag(a, b)  ||  xis.sup(b, a)

## #12. Drop `is.prefix`

It is `xis.sup` on two strings. `#12a` (recommended) drop it; `#12b`
keep it as a name for that case.

`#12b` (the author, 2026-12-03: "acho is.prefix mais claro e daria erro
em casos que nao sao strings/tags, certo?"): `is.prefix(s, p)` stays,
and raises an error when `s` or `p` is not a string (a tag is a string
today); `xis.sup` gives `false` there. It is not a part of `??`, which
reaches the same case through `xis.sup`.

## #13. The order of the arguments in `is`

The author: "xis.type/tag nao deveria inverter os args?", about
`a ?? b = xis.type(a, b) || xis.tag(a, b) || xis.sup(b, a)`.

- `#13a` (recommended) every `is.X(a, b)` reads "a is X of b", the
  value first, as `a ?? b`: `xis.type(v, t)`, `xis.tag(v, t)`,
  `is.prefix(s, p)`, `xis.in(v, t)`, `xis.sub(a, b)`, `xis.sup(a, b)`. The
  formula is written with `xis.sub(a, b)`, the same as `xis.sup(b, a)`:
  `a ?? b = xis.type(a, b) || xis.tag(a, b) || xis.sub(a, b)`.
- `#13b` the general one first in all (`xis.type(t, v)`), as `X.gte`.

`xis.sup(a, b)`, the rule of `X.gte` (measured on `main`): `a` is more
general than `b`:

- different types: `false`;
- `a == b` (strings by content): `true`;
- two strings: `a` is a dot prefix of `b`;
- two tables: the tag of `a`, if any, is the tag of `b` or a supertag
  of it, and every field `k=v` of `a` has `xis.sup(v, b@k)`
  (`xis.sup([x=1], :T [x=1])` true, `xis.sup(:T [x=1], [x=1])` false,
  `xis.sup([1,2], [1,3])` false);
- otherwise `false`.

## #14. Two primitives under `is`

The author, 2026-12-03: "is.prefix so conta pra dot, ne? x é x.y, mas x
não é xy? seria o caso de xis.dot?"; "mostre o xis.sup em funcao de
is.eq"; "sera que faz sentido uma outra primitva?"; "ainda estou achando
um pouco confuso pois alguns is contem outros e ai vc esconde, por
exemplo no ??". Measured: `'x.y' ?? 'x'` true, `'xy' ?? 'x'` false.

- `#14a` (recommended) two primitives, every other `is` written with
  them, so that what contains what is visible:
  - `is.eq(a, b)`: equal, deep; strings by content (`==` on strings is an
    error, `atmos-strings#12b`); tables: same tag and the same fields,
    each `is.eq`; any other value, `a == b`;
  - `xis.dot(a, b)`: `a` and `b` strings, `a` is `b` or begins with
    `b` and a dot; an error on another value (replaces `is.prefix`,
    `#12b`);
  - `xis.type(v, t)` = `xis.dot(type(v), t)`;
  - `xis.tag(v, t)` = `tag(v) != nil && xis.dot(tag(v), t)`;
  - `xis.sub(a, b)`: same type, and: two strings, `xis.dot(a, b)`; two
    tables, `b` has no tag or `xis.tag(a, tag(b))`, and every field `k=v`
    of `b` has `xis.sub(a@k, v)`; otherwise `is.eq(a, b)`;
  - `xis.sup(a, b)` = `xis.sub(b, a)`;
  - `a ?? b` = `xis.type(a, b) || xis.tag(a, b) || xis.sub(a, b)`; the
    order of the three does not change the result, all pure.
- `#14b` keep the parts flat, with no layering in the manual.

Asked the same day: "o is.eq primeiro testa ==? (exceto para string?)".
Yes, for every type, strings included, through `raw.equal` (identity,
which raises no error on strings): `is.eq(a, b)` = `raw.equal(a, b)`, or
same type and: two strings, the same bytes; two tables, the same tag and
the same fields, each `is.eq`; otherwise `false`.

## #15. The name of the deep equality

The author: "is.eq -> xis.deep?".

- `#15a` (recommended) `is.eq`: reads "a is equal to b", as `xis.sub`,
  `xis.tag`; short; the name of `X.eq` today.
- `#15b` `xis.deep`: says how, not what ("a is deep b").
- `#15c` `is.same`.

`#15b` decided (the author, 2026-12-03: "#15b. fica meio parecido com o
xis.dot não? parece ok. o \"is\" ja meio que diz o que é para todos").

## #16. A sentence and the code, in the manual

The author: "para a documentacao, seria interessante usar a
implementacao praticamente, certo? uma explicacao seguida da
implementacao? (qd nao for primitivo)".

- `#16a` (recommended) a primitive (`xis.deep`, `xis.dot`) by its rules
  and examples; a derived one by one sentence and its code in Atmos,
  short enough to be read as the definition. A sketch ran on `main`
  (with `==` on strings and `X.eq`, as today): `xis.sub([x=1,y=2],[x=1])`,
  `xis.sub(:Enemy.Boss [x=1], :Enemy [])`, `xis.sub('x.y','x')` true;
  `xis.sub('xy','x')`, `xis.sub([1,3],[1,2])`, `xis.sub(:T [x=1], :U [])`
  false. Whether the library itself is that code (a prelude in Atmos)
  is for `atmos-lang` to measure, not part of this item.
- `#16b` prose only, as the manual does now.

`#16a` decided (the author, 2026-12-03: "#16a").

`#13a` and `#14a` decided (the author, 2026-12-03: "sim", after the two
were repeated). `is` is: `deep`, `dot`, `in`, `sub`, `sup`, `tag`,
`type`; primitives `xis.deep` (`#15b`) and `xis.dot` (replaces
`is.prefix`, `#12b`); `a ?? b = xis.type(a, b) || xis.tag(a, b) ||
xis.sub(a, b)`. Not implemented.

## #3. A deep `print` and `to.string`

The author, 2026-12-03: "nao quero muita magica. quero algo facil de
entender e que a implementacao seja obvia, sem muitos truques (caches,
etc)". Measured on `main`: `X.tostring([a="x", b=:T [1,2], c=s, d=s,
f=print])` gives `[a=x, b=:T [1, 2], c=[1], d=[1], f=function: 0x...]`
(a string inside with no quotes, as a tag would read), and
`X.tostring(c)` with `c.me = c` ends in a segmentation fault (a defect
of `main`, for `atmos-lang`).

- `#3a` (recommended) a plain recursion: `to.string` of a table writes
  its tag and each field with `to.string`, so a clause of an open type
  applies inside too; a shared table is written again at each place; a
  table already on the path from the root (one of its own ancestors,
  found by a walk up the path, no table of seen values) is written
  `<cycle>`; a function, task or native as today (`function: 0x...`);
  a string is itself at the root (`print("x")` writes `x`) and between
  quotes inside (`["x"]` writes `["x"]`, unlike `[:x]`).
- `#3b` the same, and a cycle raises an error.

`#3a` decided (the author, 2026-12-03: "#3a"). The defect (segmentation
fault on a cycle) sent to `atmos-lang` the same day, at his request.
How the cycle is found with no cache: the recursion carries the path,
the tables being written from the root down to the current one; a table
is pushed when its writing begins and popped when it ends; before
writing a table, a linear search of the path by identity
(`raw.equal`). Nothing is kept after the call; the cost is the depth.

The defect is fixed on `main` a7cc716 by `atmos-lang` (2026-12-03):
`X.tostring` and `X.print` write `<cycle>` for a table already on the
path, a shared table each time (case `xtostring-cycle-01`).

## #17. Which functions are born open

Decided elsewhere: `next` (`atmos-iter#30a`) and `to.*` (`#33d`, `#39a`),
with `raw.next`, `raw.to.*`; `raw.equal` is the native `==`
(`atmos-strings#12b`). Measured with `next` open (`TODO-iter.md`, `#30`): a table loop +1.9%,
an explicit `next(t, k)` +7.4% (the dispatch of an open function).

- `#17a` (recommended) only those: a type extends `next` (and so every
  loop and `iter.*`) and `to.*` (and so `print`, which writes with
  `to.string`); everything else is closed and reaches a type through
  them.
- `#17b` also `xis.deep`, so that a type defines its own equality (a set
  by its members); `xis.sub`, `xis.in` follow it at the leaves.
- `#17c` every library function open.

`#17a` decided (the author, 2026-12-03: "#17a. podemos pensar mais pra
frente em abrir outras. mantenha anotado isso"). Kept for later: open
more functions when a use asks for it; the first candidate is `xis.deep`
(`#17b`, a type with its own equality), then any other `is`, each with
its cost measured as `next` was.

## #18. Integers and floats in the library

A number is an integer (64 or 32 bits) or a float (manual, "Number");
the literal tags `:number.integer`, `:number.float` exist, but a value
does not show which it is: measured on `main`, `type(1)` and
`type(1.5)` are `number`, `1 ?? :number.integer` is false; Lua's
`math.type` is absent. No program in lang compares `type(x)` with
`"number"`.

- `#18a` (recommended) `type` gives the subtype, as for tasks
  (`xtask.dead`): `number.integer`, `number.float`; `v ?? :number` and
  `xis.type(v, :number)` stay true for both, `v ?? :number.integer` asks
  for an integer; no `math.type`.
- `#18b` `math.type(v)` as in Lua (`:integer`, `:float`, `nil`), `type`
  unchanged.
- `#18c` nothing: a program never asks.

`#18a` decided (the author, 2026-12-03: "#18a"): `type(1)` is
`number.integer`, `type(1.5)` is `number.float`. Not implemented. Not
yet reported to `atmos` (its tool was away); to send with the next one.

## #19. How the manual presents the libraries

Today: a section per module, each a list of `name(args)`: sentence, in
an order of its own.

- `#19a` (recommended) the chapter opens with the table of `#1` (module,
  description, functions in alphabetical order), the globals first and
  the modules after, in alphabetical order; each module is a section
  with its functions in alphabetical order, each `name(args)` and one
  sentence; a derived function adds its code (`#16a`); the native forms
  (`raw`) in one section of their own, after the open functions they
  mirror are introduced.
- `#19b` keep the order of today, adding only the table.

## The library after the decisions of 2026-12-03 (not implemented)

| Module | Description | Functions |
|---|---|---|
| globals | the core | `_G`, `assert`, `next` (open), `print` (deep), `tag`, `type` (number subtypes, #18a) |
| `data` | values as data (#2d) | `copy`, `dump`, `load`, `loadx` |
| `io` | files (#6 skipped) | `close`, `lines`, `open`, `read`, `write` |
| `is` | predicates, value first (#13a, #14a) | `deep`, `dot`, `in`, `sub`, `sup`, `tag`, `type` |
| `iter` | walks any iterable | `all`, `any`, `fields`, `filter`, `find`, `fold`, `keys`, `map`, `max`, `min`, `sum`, `zip` (`values` removed, `atmos-iter#52a`) |
| `math` | numbers | `abs`, `acos`, `asin`, `atan`, `atan2`, `ceil`, `cos`, `exp`, `floor`, `huge`, `log`, `max`, `min`, `pi`, `pow`, `random`, `randomseed`, `sin`, `sqrt`, `tan` |
| `os` | operating system (#7 skipped) | `clock`, `exit`, `getenv`, `remove`, `time` |
| `raw` | native forms | `equal`, `next`, `to.number`, `to.string`, `to.table`, `to.vector` |
| `string` | text | `byte`, `char`, `find`, `format`, `join`, `len`, `lower`, `rep`, `split`, `sub`, `upper` |
| `to` | conversion, open (#17a) | `number`, `string` (deep, #3a), `table` (strict), `vector` (renumbers; back by `atmos-iter#50a`, which revised `#46a`) |
| `vector` | vectors | `clear`, `insert`, `remove`, `sort` |

`X` is gone; `a ?? b = xis.type(a, b) || xis.tag(a, b) || xis.sub(a, b)`.
Still open from the material: `string` against `vector` once strings
are vectors (waits for `atmos-strings`); naming conventions.

Implementation notes for step 4 (from `atmos`, atmos#74, 2026-12-03):
wait for its signal after `iter-next` is merged into `lang-next`, then
branch `libs` from `lang-next`; when `X` goes, keep the cycle handling
of `X.tostring` (main a7cc716) in the deep `to.string`, and move the
case `tst/cases/xtostring-cycle-01` instead of deleting it.

Renamed (atmos#77, the author, 2026-12-04): the module `to` is now
`into` (`to` collided with about 55 locals and parameters in the ports,
`into` with about 6); `raw.to.*` becomes `raw.xto.*`. Every `to.*` in
this file reads `into.*` from now: `xto.number`, `xto.string` (deep,
#3a), `xto.table`, `xto.vector`. `atmos-iter` renames it on
`lang-next` before `libs`.

## Implementation (plan atmos#73, step 4)

Branch `libs` from `lang-next` 828b933, `lang-next` e194847 (`into`)
merged in; handed to `atmos-lang` on 2026-12-04 at 16710f6 with
`ATMOS_ASAN=1 make test` green (cases 613, golden 443, env, cli, guide).
Commits: a92b513 (#18a), e50c86b (`is`, `data`, `raw.equal`, new `??`),
edd841d (deep `xto.string`, `X` removed), 16710f6 (manual, #16a).
Notes: `xis.in` keeps the rule of `X.in` (`xis.sup(v, x)` for a value or
a non-numeric key); a tag inside a table prints quoted (`["x"]` for
`[:x]`) until tags are a type; the path of `<cycle>` is a static of
the runtime (one writer at a time).
Merged into `lang-next` as bcc5b24 by `atmos-lang` (2026-12-04):
`ATMOS_ASAN=1 make test` and `make test-cfgs` (48) pass. Raised by
`atmos-lang` with `atmos`: the globals `data` and `is` hide names of
the ports by atmos-lang#178 (about 68 declarations in 6 ports), as `to`
did; a rename may come from there.

Renamed (atmos#79, the author, 2026-12-04, "#79 1"): the modules
collided with names in the ports under atmos-lang#178, so `data` is
`xval`, `is` is `xis`, `into` is `xto` (`raw.xto`); `??` is defined
over `xis.*`. Read the names above in this file with this mapping where
the text is older (the decisions keep their numbers). Implemented on the
branch `rename` from `lang-next` bcc5b24.
Merged into `lang-next` as d77b489 by `atmos-lang` (2026-12-04): ASAN suite and test-cfgs (48) pass; no module collision left in the ports.

## #20 to #24. The text against the sequence (from `atmos-strings`, 2026-12-04)

Context (`lang-next` 59bc64d, `atmos-strings`): a string is a mutable
packed vector of bytes, of type `:bytes` (`atmos-strings#28i`, the
author); `string.*` keeps only what assumes text, the operations of
sequences go to `vector.*`. Proposal of `atmos-strings`, sent at the
author's request ("sim, manda pro atmos-libs"), numbered here. Port
counts of `string.*` (16 repositories): format 968, byte 117, sub 100,
join 36, split 32, find 25, char 21, lower/upper 8, rep 3.

| # | Title | State |
|---|---|---|
| #20 | One rule per library: `iter` walks anything, lazy, no positions; `vector` sequences by position (tables 0..n-1 and `:bytes`); `string` reads `:bytes` as text (`format`, `upper`, `lower`, `split(s)` by blanks); `xto` converts; `string.len` goes (`#s`) | decided: #20a (2026-12-04, his "a") |
| #21 | New `vector.*`: `find(v, sub [, i])`, `sub(v, i, j)`, `rep(v, n [, sep])`, `split(v, sep)`, `join(vs, sep)`; the result has the type of the first argument; a `:bytes` holds only bytes 0..255; no mixing of tables and bytes | decided: #21a (2026-12-04), names in #25 |
| #22 | No `bytes.*` now (only for binary formats, when a port asks) | decided: #22a (2026-12-04, his "a") |
| #23 | `string.byte` goes (`s@i`, `xto.vector(s)`); `string.char` becomes `xto.bytes(v)`, the inverse of `xto.vector(s)` | decided: #23a (2026-12-04, his "a"); answers `atmos-strings#19` on `xto.bytes` |
| #24 | `string.join` goes (`vector.join` over `xto.string` of each) | decided: #24a (2026-12-04, his "a") |
| #25 | Clearer names: `vector.rep` -> `vector.repeat`; `vector.sub` -> `vector.slice` (`sub` is `xis.sub`, a subtype); `string.split(s)` by blanks -> `string.words(s)` (`vector.split` takes a separator); `vector.find` kept (a subsequence; `iter.find` takes a predicate) | decided: #25a (2026-12-04, his "a") |

After #20a-#25a: `string` = `format`, `lower`, `upper`, `words`;
`vector` = `clear`, `find`, `insert`, `join`, `remove`, `repeat`,
`slice`, `sort`, `split` (tables 0..n-1 and `:bytes`); `xto` gains
`bytes`; gone: `string.len`, `sub`, `find`, `rep`, `split`, `join`,
`byte`, `char`. Not implemented; to be scheduled with `atmos`.
Scheduled by `atmos` (2026-12-04): #20a-#25a are implemented after the `:bytes` rename of `atmos-strings` is merged into `lang-next`, from that head, at its signal; then tests, manual, ASAN, test-cfgs, hand to `atmos-lang`.
| #26 | Choices made in implementing #21a, by the session, to be confirmed: `vector.join(vs, sep)` gives the kind of `sep`, or of the first member without `sep`, a table if `vs` is empty; `vector.find` compares members of tables by `xis.deep` (bytes by value); the reading functions accept frozen vectors; `vector.find(v, "")` gives `0, -1` | confirmed as is by the author (2026-12-04, atmos#96a) |

Handed to `atmos-lang` (2026-12-04): branch `seqlib` 5cd95cc over `lang-next` 68ea44f; ASAN suite and test-cfgs (48) green.
Merged into `lang-next` as 5eb03ba by `atmos-lang` (2026-12-04), from `seqlib` 9ad4ead (bytes fast paths after the performance hold): split -4.2%, join -15.8%, find -37.7%, slice -0.9% vs the old `string.*`; other benches within +0.22%; ASAN (640 cases) and test-cfgs (48) green.

| #27 | Cycle guard for `??`, `xis.deep/sub/sup/in` (segfault on cyclic tables, reported by `atmos` from sdl-snxkx) and `xval.copy`: a pair of tables met again on its own path #27a holds (coinductive, recommended) or #27b holds only if identical; `xval.copy` of a cycle is an error as `xval.dump` | decided: #27a by the author (2026-12-04) |

Branch `cycle` 8cade2f over `lang-next` 9d0c409 (implements #27a; the path of pairs passed down as an argument, no static state, no cache; also fixes the Xis section, where `xis.sub` had the dot rule on bytes instead of tags). ASAN (644 cases) and test-cfgs (48) green. Callgrind vs 9d0c409: table pattern `??` +5.2%, `xis.deep` +4.0%, `xis.in` +2.8%, `xval.copy` +0.9%. Manual text on cycles drafted, not committed until the letter.

| #28 | How `string.format` writes a tag (atmos #102, the author's proposal via sdl-snxkx): #28a `%s` on a top-level tag gives its name (`xto.string(t, true)`), new `%t` the literal form, an error on a non-tag (recommended); #28b keep `%s`, add `%n` for the name; #28c `%s` and `print` both write a tag as its name | decided: #28a, `%t` an error on a non-tag, by the author (2026-12-04); not implemented, timing with `atmos` |

Handed to `atmos-lang` (2026-12-04): branch `cycle` 3452b3b over `lang-next` 9d0c409, with the manual section Xis/Cycles; ASAN (644), test-cfgs (48), guide (14) green.
`cycle` re-handed as 514d824 (a merge of `lang-next` b9a0580, whose doc-tags had the same `xis.sub` doc fix).

#28a handed to `atmos-lang` (2026-12-04): branch `fmttag` c2cdd45 over `lang-next` b9a0580; ASAN (643), test-cfgs (48) green.
`cycle` merged into `lang-next` as 61064eb by `atmos-lang` (2026-12-04): ASAN (644), test-cfgs (48); callgrind vs b9a0580: table-pattern `??` +1.5%, `xis.deep`+`xis.in`+`xval.copy` +1.9%, tag `??` +1.1%. `fmttag` merged locally on it as 805e81f, tests running.
`fmttag` merged into `lang-next` as 805e81f by `atmos-lang` (2026-12-04): ASAN (645), test-cfgs (48), format bench -3.8%.
Assigned by `atmos` to `atmos-lang` (2026-12-04, branch `exclusive`, #14b of atmos-slices): `vector.slice` with an exclusive end (default `#v`), `vector.find` with a start and an exclusive end, `math.random(a, b)` as `a..b-1`. `atmos-lang` sends the head here to check.
#107a (atmos, the author 2026-12-04, manual only): a tag inside a text by `string.format("%s", t)`, `++` refuses tags. Handed to `atmos-lang`: branch `tagtext` 028fcd7 over `lang-next` ebf65e3; guide green.
`tagtext` merged into `lang-next` d08bb1c; #14b (`exclusive`, by `atmos-lang`) in `lang-next` cac4c86, its library part checked here on d08bb1c (slice, find, math.random; manual matches): no remarks.
FYI from `atmos` (2026-12-04, #114c, branch `slices2` by `atmos-slices`, not merged): `vector.slice(v, i, j)` becomes a view (`:slice.table`/`:slice.bytes`), a synonym of `v@(i, j)` (the author: "deixe como sinônimo"); a copy is `[] ++ v@(i, j)`, `*"" ++ s@(i, j)` or `xval.copy`. Every `vector.*` accepts a slice; `insert`/`remove`/`clear` on a slice are errors; `sort` sorts in place. Keep in mind for any change to `vector.*`.

| #29 | The `vector.*` functions that build new vectors (`repeat`, `split`, `join`): #29a keep; #29b add lazy `iter.split`, `iter.join`, `iter.repeat`, keep `vector.*` as the fast form, documented as `vector.split(v, s)` = `xto.vector(iter.split(v, s))`; #29c move them to `iter` + `xto` | decided: #29b by the author (2026-12-04); not implemented, timing with `atmos` (after `slices2`: `iter.split` yields its pieces as slices of `v`) |

Open in #29b, to settle when implemented: what `iter.join` yields (the members of the pieces, so that `xto.bytes`/`xto.vector` collect it, or the pieces and separators), and whether `xto.bytes` accepts any iterable of bytes.
#29b handed to `atmos-lang` (2026-12-04): branch `iterseq` 7ad2a39 over `lang-next` 0d12617. `iter.split` gives slices; `iter.join`/`iter.repeat` give the elements (settles the open point: collected by `xto.bytes`/`xto.vector`, which already took any iterable). `view_kind` by tag minus the first. ASAN (662), test-cfgs (48), guide (14). Callgrind vs 0d12617: tagged-table loop -6.4%, `iter.map` loop +0.8%; `iter.split`+`xto.vector` 2.4x `vector.split`, `iter.join`+`xto.bytes` 12x `vector.join`.
`iterseq` merged into `lang-next` as 461298a by `atmos-lang` (2026-12-04): ASAN (662), guide (14), test-cfgs (48); callgrind vs 0d12617: startup +1.0%, the rest 0; port scan unchanged.
#125a (atmos, the author 2026-12-04, manual only): convert a text that names a key to a tag once, where it enters. Handed to `atmos-lang`: branch `tagkey` e85dd72 over `lang-next` 4ac47b6; guide green.
#126a (atmos, the author 2026-12-04, manual only): `xis.in(it.key, [:F, :Space])` for membership in a set, at xis.in and iter.any. Added to `tagkey`, head ff23750 over 4ac47b6.
`tagkey` merged into `lang-next`: e85dd72 (#125a) as 45b8a81, ff23750 (#126a) as d869d98, by `atmos-lang` (2026-12-05); ASAN (668), guide (14), test-cfgs (48).

| #30 | (atmos-iter#71, the author: "e se usassemos o import?") The standard libraries as modules: #30a the basic functions (`print`, `type`, `tag`, `assert`, `next`, `raw`, `_G`) stay global, and each library (`math`, `string`, `vector`, `iter`, `io`, `os`, `xto`, `xis`, `xval`) is a standard module, `val iter = import "iter"`: a name with no `/` and no `.atm` is a standard module, a file is a path with `.atm`; its value an ordinary table, the same at each import, built at its first import (with its tags and clauses); #30b the same with a prefix, `import "std/iter"`; #30c keep the globals and build each library on first use, in C (atmos-lang's suggestion); #30d leave as is | decided: #30a revised by the author (2026-12-05: "E se não usar aspas?", "Por default os stds não precisariam do val", then "A"): see below |

#30a as decided: a standard module is named by an identifier, a file by a string. `import iter` alone declares `iter` (immutable, as `val`, under the rule of #178); `import math, vector` declares several (the recommendation, taken with the "A"); as an expression, `val it = import iter` gives the value under another name; `import "geo.atm"` unchanged (declares nothing). An unknown name is a compile error. Global: `print`, `type`, `tag`, `assert`, `next`, `raw`, `_G`. Modules: `math`, `string`, `vector`, `iter`, `io`, `os`, `xto`, `xis`, `xval`, each an ordinary table, the same at each import, built (with its tags and clauses) at its first import. Not implemented; timing with `atmos`. Names of the modules to be revisited as #31.

| #31 | Names of the modules once they are imported (#30a): #31a back to `to`, `is`, `data` (for `xto`, `xis`, `xval`), the others unchanged; #31b keep; #31c others | decided: #31a by the author (2026-12-05); implemented with #30a (`raw.xto.*` becomes `raw.to.*`) |
#30a + #31a scheduled by `atmos` (#134a, 2026-12-05): `atmos-lang` implements compiler, runtime, tests; the manual and guide here: branch `stdmods-doc` 52e1af9 over `lang-next` 6454ac6, handed to `atmos-lang` to merge into its branch.
`modules` (atmos-lang: compiler, runtime, tests, with `stdmods-doc` 52e1af9) merged into `lang-next` cbcb518 (2026-12-05); ASAN, test-cfgs 48, guide 14. Startup 565k -> 378k instructions. `stdmods-doc` 8736e26 (the import errors, `t@(i, j)` with no import) sent to be merged.

| #32 | The same standard module imported again under the same name (an environment and the program, or two blocks): #32a allowed (atmos-lang's choice, the same value), other redeclarations follow #178; #32b an error; #32c an environment's imports not visible to the program | decided: #32a by the author (2026-12-05); manual on branch `reimport` |

Queued (from `atmos`, sdl-snxkx findings 41-43 after #30a/#31a, 2026-12-05), to put to the author after #32: (41) `to` and `is` are common local names (`from, to`; act.atm has 5 parameters `to`), so a file that imports `to` must rename them; suggests moving `to`'s functions elsewhere (e.g. `string`) so `to` is rarely imported. (42) `data` collides with programs' own modules: 13 files `val data = import "data.atm"` beside save.atm using the language's `data.dump/load`; suggests `serial`/`ser`, or keep. (43) the place of `import` in new code: its own line after the heading comment (manual guidance).
| #33 | `to` is a common local name (sdl-snxkx 41): #33a rename to `as`; #33b keep `to`, a conflict imports it under another name (`val conv = import to`); #33c spread its functions | decided: #33b by the author (2026-12-05, "Mantém to"); manual on branch `importname` |
| #34 | `data` collides with programs' own modules (sdl-snxkx 42): #34a keep, import under another name on conflict; #34b `serial`; #34c `value` | decided: #34a by the author (2026-12-05). With sdl-snxkx 43 (imports first, own lines, after the heading comment): manual on branch `importname` |

#135 (review 261205, manual and guide, approved "#135: sim"): branch `mandocs` over `lang-next` 5bcb36a fixes D-M1, D-M3, D-M4, D-M5, D-M6, D-M8, checked against the build. Two items for the author, through `atmos`, no language change:

| #35 | (D-M2) The manual uses an `every` statement that does not exist (parse error): `every` in the list of waiting forms of a module body (:2071), `every :draw {...}` in an example (:2718), `every 16ms` (:4339). #35a (recommended) write them with what exists: `loop on :draw {...}`, `loop on 16ms {...}`, and drop `every` from the list; #35b keep the text and add `every` to the language (a language change, out of #135) | decided: #35a by the author (2026-12-06) |
| #36 | (D-M7) The guide: section 4.3 documents `thread`, which does not exist (`thread {...}` is a parse error), and the manual still says "inside a thread" in `next` (:5007); `print 'off'`/`print 'on'` in the mute example are byte literals of three chars (a compile error); 4.2.2 Solo and 4.2.3 Context are `TODO`. #36a (recommended) remove 4.3 and its entry in the contents and the manual's "inside a thread"; fix the example to `print "off"`/`print "on"`; write Solo and Context as short sections with one example each, linking the manual; #36b same, but drop Solo and Context from the guide (the manual covers them) | decided by the author (2026-12-06): #36a with Solo and Context dropped ("Solo/CTX won't do") |

#35a and #36a on branch `guidefix` 4adc621 over `lang-next` eb9c7f4, handed to `atmos-lang`.
#36a revised by the author (2026-12-06, "retorne com thread como estava"): the thread section of the guide and "inside a thread" in the manual restored as at eb9c7f4; branch `threadback` over `lang-next` c778f11.
Also restored, at the author's request ("retorne com as secoes vazias solo/context"): the empty Solo and Context sections; `threadback` head c4f296d. Of #36a only the print fix remains.
#143 (atmos, the author 2026-12-06 "Com", manual only): the memory rule tied to Dead Values. The proposed wording ("reached only through a place written with set :out") missed names read through that place; checked on 3f694c6 (10 routes). Sentence: "A dead value is reached only through such a place: the task or the pool in it, or data that a name read through it (as the pub of the task) before its block terminated." Branch `deadref` 3480c6e, handed to `atmos-lang`.
Merged into lang-next as 4eb4e53. Follow-up branch `neither` 17b6437 (the next sentence no longer starts with "Neither": "A string literal and a literal frozen table, as `&[1, 2]`, follow no block either: ..."), merged as b1d7a7c, test-guide 14/0.

#164c (atmos, the author 2026-12-06 "Sim"): `to.number(x, t)` with t `:number`, `:number.integer` (the integer equal to x, nil if not exact or not fitting the build's integer, as Lua's math.tointeger) or `:number.float`; any other raises. Idiom for C's `(int)x`: `to.number(x // 1, :number.integer)`. The target path is out of line (to.number(x) +0.19% callgrind). Branch `tonum` 9727ca0, merged into lang-next 3b3af88. Rejected: math.trunc (#164a), to.integer (#164b).
#140c (manual only): a par branch ends with its last expression; `return` leaves the task (D-S1 example). Branch `parvalue` 1872fd0, merged as 18e6e07.
#144a (manual only): no cycle collector; an unpinned cycle is never reclaimed, pin in the smallest block, `--debug=asan` reports it (checked on 18e6e07). Branch `cyclemem` df5a8a6, merged as ce4601c.

From atmos-iter (2026-12-08, FYI): `iter-pull` removes iter.repeat (cycle([x])), splits iter.split into iter.source.slices + iter.pipe.split, iter.join into iter.pipe.join. Left to atmos-libs from atmos-iter #87b/#88: `vector.split` -> `vector.slices` (a vector of slices), `vector.reverse(v)` in place, `string.words` removed. Waiting for atmos on timing.
atmos-iter #86/#87b/#88 done: `vector.slices(v, sep)` (was vector.split; pieces are slices, no copy), `vector.reverse(v)` in place (table, bytes, slice), `string.words` removed; manual states the verb/noun rule of `vector`. Perf: a_slice built directly, a slice freed by its base alone, a_slice_len/a_slice_chk inline (vlen keeps its slice branch out of line), join reads bytes slices directly; set B sj -1.37%, cin 0.00%. Branch `vecslices` 9189954, merged into lang-next 4569bc5. Port sites left (not touched): sdl-pingus engine.atm:47,:300, game.atm:33-34, options.atm:21; sdl-snkrx eng/text.atm:46, src/info.atm:183.

#37 (the author 2026-12-11): `math.randomseed` needs a seed and the generator starts fixed; Lua 5.4 seeds at start (time(NULL) mixed with an address) and `randomseed()` with no argument reseeds randomly; Lua 5.1-5.3 start fixed and need the argument. Decided #37a (his "#37a"): `math.randomseed()` with no argument seeds from the clock and an address (a tick counter on boards with no clock); the start stays fixed. `iter.random(seed, ...)` keeps its own state per iterator (same algorithm), not touched; the manual's "use the same generator" to read "the same algorithm". Rejected: #37b (random start, as Lua 5.4), #37c (keep).
#38 (the author 2026-12-11): `iter.random(seed [, a, b])` needs its seed, the same case as #37. Decided #38a (his "#38a"): a `nil` seed, or no argument at all, seeds as `math.randomseed()` of #37a (`iter.random()` gives [0,1), `iter.random(nil, 1, 7)` dice). Rejected: #38b (keep, seed from math.random), #38c (seed last).
#37a/#38a done: branch `rngseed` 5a2f489 (from main 4bdaf7b), merged into main fdd6aaf3 by atmos-lang (ASAN make test 756, cfgs 48). math.randomseed() and iter.random(nil) / iter.random() seed from the time, the clock, an address and a count; math.random still starts fixed.

print-open (atmos-threads decisions, the author 2026-12-13, implemented here): `print` open (not a runtime constant, not closed; a function that calls it is not frozen), `raw.print` (native); `string.format` removed and a compile error ("use to.stringf"), in its place `to.stringf` (open: %s applies to.string clauses) and `raw.to.stringf`; `raw.to.string` native at every depth (the default clause of the open to.string still writes elements by the open one). Branch `print-open` 72ce72a, merged into main 7a60287b by atmos-lang; migration script etc/mig-stringf.py (1e0c9747) for the ports.

os-more (atmos, pico-frescogo L1, the author 2026-12-13/14): `os.date` added; then #39a (the author, "sim"): `os.date([fmt [, t]])` as Lua's (`%c` default, `!` UTC, `"*t"` table); #40 (the author, 2026-12-14): `os.*` has only standard C, so `os.mkdir` and `os.dir` (POSIX) were removed and `os.exit` uses `_Exit`; #41a (the author): mkdir and the directory listing stay in the pico-frescogo port, until a `posix` module (under discussion in `atmos`). Branch `os-more` ec11ad7.
os-more merged into main 6de11851 by atmos-lang (the author's approval, 2026-12-14; ASAN, cfgs 48).
