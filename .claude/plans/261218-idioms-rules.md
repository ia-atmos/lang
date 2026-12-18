# IDIOMS as rules: a proposal (2026-12-18)

A proposal to convert every entry of `IDIOMS.md` to the new entry format
(Rule: MUST | SHOULD, one sentence; Signal; Exceptions), following
section 0 of `PORTS.md`, "The idea of Atmos". MUST marks a rule whose
breach misses the model of the language (state is where the code is,
phases as labels, transitions as nesting, lifetime is scope, fields of
`pub`, `await` never mid-expression) or a decision the author stated
firmly, and the traps; SHOULD marks style, naming and library
preference; "?" marks a level I am not sure of. `IDIOMS.md` has 67
`###` headings, but the first (line 29) is the format template, so
there are 66 entries, numbered here in file order. Each Signal is a
ripgrep regex over `*.atm` (all compile with `rg`; checked over `tst`
and `exs`), or "review only". In the table, `\|` is the Markdown escape
of `|`; the section "CI candidates" lists the regexes raw. Note that
`tst/cases` exercises many of these forms on purpose (`emit(...)`,
`val _ =`, `loop _ in`), so a CI check should run over ports and `exs`,
not over the compiler tests.

## Table

| # | heading (short) | id | Level | Rule | Signal | Exceptions |
|---|---|---|---|---|---|---|
| 1 | Symbol is a tag, not a string | `tag-not-string` | MUST | Name a case of a fixed set (state, kind, mode, key) with a tag, never a string. | `(==\|!=\|\?\?) *\("[a-z][a-z_]*"\)` | Text shown or read from a file |
| 2 | Tag not named after a type | `tag-not-type-name` | MUST ? | Do not name a tag of the program after a type or runtime state (`:dead`, `:task`...). | `:(dead\|xtask\|slice)\.[A-Za-z]` | - |
| 3 | Text is not a key | `text-not-key` | MUST | Key a lookup of texts by a tag, with every text, the original included, as a value. | `@"[^"]+" *=` | `to.tag(s, :hash)` for a key built at run time, once |
| 4 | Content compared with `??` | `content-with-qq` | MUST | Compare content with `??`, with a string literal in parentheses. | `(==\|!=) *\("` | - |
| 5 | Tag in text by `%s` | `tag-via-format` | SHOULD | Put a tag in a text with `to.stringf("%s", t)`, not `++ to.string(t, true)`. | `to\.string\([^)]*, *true\) *\+\+\|\+\+ *to\.string\([^)]*, *true\)` | - |
| 6 | Membership is `is.in` | `set-is-in` | SHOULD | Test membership in a literal set with `is.in(x, [...])`. | `-> *any *\\\{ *it *==` | - |
| 7 | Literal indexed in parentheses | `literal-in-parens` | MUST | Put a literal in parentheses before `@`, and end a slice with `#`. | `"@\(` | - |
| 8 | Slice copied with `data.copy` | `slice-copy` | MUST | Copy a slice with `data.copy` wherever it is kept, returned or passed to C. | `\*"" *\+\+` | A slice used and dropped at once |
| 9 | Pin in the smallest scope | `pin-smallest-scope` | MUST | Declare a dynamic value with `pin` in the innermost block that uses it; constants as `pin X = &[...]`. | review only | `val` for what leaves the block |
| 10 | Unpin what leaves, copy what stays | `unpin-not-copy` | SHOULD | Move a part out of a pinned block with `unpin <place>`; copy only if the block still uses it. | review only | Block keeps walking the value |
| 11 | Pool declared where awaited | `pool-near-awaiter` | SHOULD | Declare a pool where its awaiter sees it (`pin p = in <ctx> w, tasks()`), with no invented event. | review only | - |
| 12 | Source of a chain is a stage | `source-as-stage` | SHOULD | Write the value first and the qualified source as a stage, `xs -> iter.v -> ...`. | `\(iter\.(v\|k\|kv\|range\|slices)\(` | - |
| 13 | Chain as value ends in `-> run` | `chain-ends-run` | MUST | End a chain used as a value with `-> run`. | `^\s*(val\|set) [^=]*= .*-> *(count\|sum\|min\|max\|vector)( *\\\{.*\})? *$` | Chain passed on as an iterator |
| 14 | Lambda stage without parentheses | `lambda-no-parens` | SHOULD | Write a stage whose only argument is a lambda with no parentheses. | `-> *(filter\|map\|any\|all\|count\|take\|drop)\(\\` | Stage inside an operand of a binary operator |
| 15 | One-line lambda uses `it` | `it-one-line` | SHOULD | Use `it` in a stage lambda that fits on one line. | `-> *\w+ *\\\(\w+\) *\{[^}]*\}` | Several lines; nested lambda hiding `it` |
| 16 | Named condition by its name | `function-by-name` | SHOULD | Pass a named function to a stage as is, `-> filter inside`. | `\\\{ *[a-z_.]+\(\) *\}` | Condition that is an expression |
| 17 | Nested search is a named function | `nested-search-named` | SHOULD | Make an inner search a named function, one chain per line, `run` next to its source. | `-> *run\b.*-> *run\b` | - |
| 18 | Words are non-empty slices | `words-as-slices` | SHOULD | Split words with `iter.slices` and `filter \{ #it > 0 }`. | `string\.words` | - |
| 19 | Field in pattern, computed in filter | `field-in-pattern` | MUST | Put a field compared with a value in the pattern as `&[...]`; a filter only for a computed condition; never an `if` in the body. | `-> *filter *\\\{ *\(?!?it\.[a-z_.]+ *(== *(:\|[0-9]\|true\|false\|nil)\|[&)}])` | Condition needs something computed in the body |
| 20 | Press and release are two tags | `press-release-tags` | SHOULD ? | Give the two phases of an event two tags, not a field to test. | `filter *\\\{ *!?it\.(press\|pressed\|release\|released\|down\|up)\b` | - |
| 21 | Few values positional, named data a table | `positional-payload` | SHOULD | Send a few values read at once by position after the head; named or kept data as a tagged table. | review only | Ports do not migrate |
| 22 | Pause lets pair-closers through | `mute-lets-close` | MUST ? | Name in a pausing `mute` the events that close a pair (`<!:key.up>`). | `\bmute +on\b` | Port whose original also loses them |
| 23 | `par` branch ends with its value | `par-branch-value` | MUST | End a `par` branch with its value; use `return` only to leave the task. | review only | Ending the task on purpose |
| 24 | Visible while alive is a task | `visible-is-task` | MUST | Draw what is visible during a phase from a task spawned in that phase, not from `if`s on a mode. | `\b(ESTADO\|STATE\|state\|estado\|modo\|mode\|phase)\b *(==\|!=\|\?\?) *:` | - |
| 25 | Change of state is a new task | `state-change-task` | MUST | Make a change of state a new task or stretch of code, not a flag. | `(val\|var) +\w+ *= *\([A-Z_]+ *== *:` | - |
| 26 | Rhythm is `watching`/`await` | `rhythm-await` | MUST | Write a rhythm in time with `watching`/`await`, not arithmetic over the clock. | `\b(NOW\|now\(\)\|clock\(\)) *%` | - |
| 27 | After a state change: `:enter` | `enter-after-state` | SHOULD | Put what must follow a context's state change in its `:enter`. | review only | - |
| 28 | Phase end is a label awaited | `phase-label` | MUST | Mark the end of a phase with a label that who waits awaits, `await @t ::x::`. | `emit @[0-9]+ :` | - |
| 29 | Each end a `par :any` branch | `end-par-branch` | SHOULD ? | Write each way a task ends as a branch of `par :any` with its consequence inside. | review only | - |
| 30 | State end is `until` in its loop | `until-in-loop` | MUST | Write an end that depends on state as `until (c)` in the loop that changes it. | `watching +true *->` | - |
| 31 | One task per key | `task-per-key` | MUST ? | Give each key a task that awaits its press then its release. | review only | - |
| 32 | Few named tasks in a table | `named-tasks-table` | SHOULD | Keep a few named tasks in a table; a pool for a varying number. | review only | - |
| 33 | Drawing in a first `spawn { }` | `draw-spawn-first` | SHOULD | Put drawing and animation in a `spawn { }` at the start of the task. | review only | - |
| 34 | Side is a tag, one `match` | `side-tag-match` | SHOULD | Make a direction a tag and derive all that depends on it from one `match`. | review only | - |
| 35 | Spawner draws the random choice | `spawner-draws-random` | SHOULD | Draw random choices at the spawn and pass them to the task. | review only | - |
| 36 | `await` never mid-expression | `await-statement` | MUST | Write an `await` as a statement or the whole right side of a declaration. | `\(await\b\|\b(match\|if\|until\|while\|return\|ifs) +\(?await\b\|await\b[^;\n]*\)@` | `await(d)` as a duration |
| 37 | `super` / `Super` | `super-capital` | MUST | Use `Super(...)` for the parent task, only in `await` or `spawn`; `super` in a function. | `(await\|spawn) +super\(` | - |
| 38 | Long predicate in parentheses | `predicate-parens` | SHOULD | Put a long predicate in parentheses, its terms without. | `until +[^( ].*(\|\|\|&&)` | - |
| 39 | Exclusive cases in `ifs` | `exclusive-ifs` | SHOULD | Write exclusive cases as one `ifs`. | review only | - |
| 40 | Unused value: no declaration | `no-unused-val` | SHOULD | Drop `val _ =` and write the expression as a statement. | `\bval +_ *=` | - |
| 41 | Statement without parentheses | `statement-no-parens` | SHOULD | Write `emit`, `await`, `throw`, `return` with no parentheses; parenthesize outside as a left operand. | `\b(emit\|throw)\(` | `await(d)` for a duration expression |
| 42 | Small function is a lambda | `small-fn-lambda` | SHOULD | Pass a small function as a lambda, not `func () {...}`. | `[(,] *func *\(` | - |
| 43 | Search in chain with `\|\|` | `search-or-chain` | SHOULD | Write a first-hit search with `\|\|` and `cond && f(x)`, not a table of pairs. | review only | - |
| 44 | `print` of a literal bare | `print-literal` | SHOULD | Write `print "x"` for one literal; keep parentheses otherwise. | `print\("[^"]*"\)` | Several arguments or an expression |
| 45 | Kind is the task's tag | `kind-is-task-tag` | SHOULD ? | Give a task's kind as its tag at the spawn, and its children `tag(pub, me)`. | `set +pub\.\w+ *= *:[A-Z]\w* *\[` | - |
| 46 | Data of a task are its fields | `data-as-fields` | MUST | Write a task's data as named fields of `pub`; await its end value. | `\btask\.[a-z_]+\|set +pub *=` | - |
| 47 | Constant table on the call | `frozen-literal-call` | SHOULD | Write a table of literals passed to a call as `&[...]` on the call; last argument with `<-`. | `<-- *&\[` | - |
| 48 | Loop with no variable | `loop-no-var` | SHOULD | Write `loop in n`, not `loop _ in n`. | `loop +_ +in\b` | `loop _,v in t` |
| 49 | Constant used once inline | `constant-inline` | SHOULD | Write a constant used in one place there, not as a top-level name. | review only | - |
| 50 | Library `math.clamp`/`random` | `library-clamp-random` | SHOULD | Use `math.clamp` and `math.random [a, b]`, not own helpers. | `func +(between\|random_signal\|clamp\|sign)\b` | - |
| 51 | Module names by prefix | `module-prefix` | SHOULD | Write a module's names through its prefix, not copied out. | `val +[A-Z_]+(, *[A-Z_]+)+ *= *[A-Z]\w*\.[A-Z_]+, *[A-Z]\w*\.` | A single name stays a copy |
| 52 | Library idiom is fine | `library-idiom-ok` | SHOULD | Keep a library's own idiom (data in the control) where the C does the same. | review only | - |
| 53 | Event without library encoding | `env-decodes` | MUST ? | Decode library encodings in the environment into tags and booleans, one name everywhere. | `string\.sub\([^)]*\) *(==\|\?\?)\|\.button *== *[0-9]` | - |
| 54 | Extra fields pass, missing raise | `border-checks` | MUST | At a border, raise on a missing required or wrong-type argument; ignore unknown fields. | review only | `nil` default where documented |
| 55 | Scaled step: `loop dt on :clock` | `step-on-clock` | MUST ? | Write a game-speed step as `loop dt on :clock`, not `:frame` or a new event. | `loop +\w* *on +:frame\b` | Once per frame with timers: sum pieces |
| 56 | Native text by `$s:text` | `native-text-arg` | MUST | Read a text in a native with `$s:text`, numbers with `$x:int`/`$x:number`. | `A_STR_OF\(\$` | - |
| 57 | pico: sizes by height | `pico-height` | SHOULD | Size a pico image or rectangle by its height in `%`. | `\['%'[^]]*\bw *=` | - |
| 58 | Spawn in `if` dies with it | `spawn-in-if` | MUST | Spawn a task that outlives an `if` in a pool or as the `if`'s value, not with `await false`. | `^\s*if\b[^{]*\{\s*spawn +[A-Z]` | `await false` holding a `par` branch or kept alive by its owner |
| 59 | Plain `emit` stays in its task | `emit-target` | MUST | Name the target (`@:parent`, `@:global`) when an emit must leave its named task. | review only | - |
| 60 | Pattern takes subtypes | `sibling-layers` | MUST ? | Make layers that must not mix sibling tags, not parent and subtype. | review only | - |
| 61 | Pipe name vs declared name | `pipe-name-clash` | MUST | Qualify (`iter.max`) or parenthesize (`(max)`) a pipe whose name is also declared. | review only (compile error) | - |
| 62 | Tag value vs type name | `tag-vs-type` | MUST | Ask `is.type` or `is.sub` where a variable may hold a tag; a string is `:bytes`. | `type\([^)]*\) *== *:string\|\?\? *:string\b` | - |
| 63 | `--test` runs no loop | `headless-run` | SHOULD | Run headless with the driver off screen, not under `--test`. | review only | - |
| 64 | Holes make `#` any border | `no-holes` | MUST | Free a reusable position with `false`, never `nil`. | `set +[\w.]+@[0-9a-z_]+ *= *nil\b` | Removing the last element |
| 65 | Full pool gives `nil` | `full-pool-nil` | MUST | Do not use the result of a spawn into a bounded pool unchecked; tag from inside. | `tag\(spawn +@` | - |
| 66 | Pattern variable read once | `pattern-var-once` | MUST | Use a filter, not the pattern, for a variable that may change during the wait. | review only | Variable fixed before the await |

## Obsolete or conflicting

1. **#28 `phase-label`**: the After uses `await @t :offered`. Since
   atmos#231 an `await @t :x` awaits an event; a label is a goto tag.
   Fix: `::offered::` stays, and the await becomes `await @t ::offered::`
   (the text "awaits the label at the task" stays).
2. **#46 `data-as-fields`**: "`pub` is gone" contradicts atmos#229, where
   `pub` is the running task. Fix: "`pub` is the running task
   (atmos#229). A task writes its data as fields, `set pub.x = v`, and
   others read `t.x`." Keep the rest.
3. **#21 `positional-payload`**: `await :key.dn [k=:escape]` contradicts
   #19 and #47 (constant pattern). Fix: `await :key.dn &[k=:escape]`.
4. **#38 `predicate-parens`**: the example
   `loop e on :mouse.button.dn -> filter \{ it.button == :left && it.status.double }`
   contradicts #19. Fix: `loop e on :mouse.button.dn &[button=:left, status=[double=true]]`,
   and keep the `until (...)` and `if ...` lines as the examples.
5. **#41 `statement-no-parens`**: the alternative `(await x) * 1ms`
   contradicts #36. Fix: `val v = await x` then `v * 1ms`.
6. **#15 `it-one-line`**: the kept example ends with `} -> to.vector`,
   against the intro (sinks go bare) and #13 (`-> run`). Fix:
   `} -> vector -> run`.
7. **#13/#12 examples vs #15**: `any \(t) { zone(t.pos) }` (in #12)
   should be `any \{ zone(it.pos) }`.
8. **#17 `nested-search-named` vs #16**: `any(hits_y)` should be
   `-> any hits_y`.
9. Checked and not found: `task.x` as self reference, `data.path`,
   `:done`/`goto :x` in the old form. The `pub.*` uses in #29, #45, #51,
   #65 already follow atmos#229.

## CI candidates

The MUST entries (including MUST ?) whose Signal is a regex, for a future
`tst/idioms.sh` (24):

```
1   tag-not-string      (==|!=|\?\?) *\("[a-z][a-z_]*"\)
2   tag-not-type-name   :(dead|xtask|slice)\.[A-Za-z]
3   text-not-key        @"[^"]+" *=
4   content-with-qq     (==|!=) *\("
7   literal-in-parens   "@\(
8   slice-copy          \*"" *\+\+
13  chain-ends-run      ^\s*(val|set) [^=]*= .*-> *(count|sum|min|max|vector)( *\\\{.*\})? *$
19  field-in-pattern    -> *filter *\\\{ *\(?!?it\.[a-z_.]+ *(== *(:|[0-9]|true|false|nil)|[&)}])
22  mute-lets-close     \bmute +on\b
24  visible-is-task     \b(ESTADO|STATE|state|estado|modo|mode|phase)\b *(==|!=|\?\?) *:
25  state-change-task   (val|var) +\w+ *= *\([A-Z_]+ *== *:
26  rhythm-await        \b(NOW|now\(\)|clock\(\)) *%
28  phase-label         emit @[0-9]+ :
30  until-in-loop       watching +true *->
36  await-statement     \(await\b|\b(match|if|until|while|return|ifs) +\(?await\b|await\b[^;\n]*\)@
37  super-capital       (await|spawn) +super\(
46  data-as-fields      \btask\.[a-z_]+|set +pub *=
53  env-decodes         string\.sub\([^)]*\) *(==|\?\?)|\.button *== *[0-9]
55  step-on-clock       loop +\w* *on +:frame\b
56  native-text-arg     A_STR_OF\(\$
58  spawn-in-if         ^\s*if\b[^{]*\{\s*spawn +[A-Z]
62  tag-vs-type         type\([^)]*\) *== *:string|\?\? *:string\b
64  no-holes            set +[\w.]+@[0-9a-z_]+ *= *nil\b
65  full-pool-nil       tag\(spawn +@
```

Run each as `rg -n -e '<regex>' --glob '*.atm' <port>`; #7 is
also caught by the compiler, and #22, #53, #55 have stated exceptions,
so they should warn, not fail.
