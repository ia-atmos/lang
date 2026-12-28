# Migrating a program to the current lang main

Kept by the session `atmos`. Written on 2026-12-18 from the merges on lang
main since 2026-12-17 (`git log --merges`), checked against `doc/manual.md`
and `src/runtime/atmos.h` at that date. Each item gives the commit where it
entered, the rule, a search pattern, and whether a program that misses it
still compiles.

**Silent** marks a change that compiles and changes behavior: a test that
became always false, an await that never wakes, a value with another shape.
Search for every silent pattern by hand; the compiler will not point at
them.

Start from the commit your project pins (`tools/setup.sh`, `lang.pin`,
README or CI). Skip the items at or before that commit. Then go through the
rest in order, with the suite identical, plain and ASAN, after each group.

Where this file and the manual disagree, the manual wins; tell `atmos`.

Patterns are for `rg -n` over your `*.atm` (and `*.c`, `*.h` for the C
items).

---

## 1. Events and fields (a18129be, 2026-12-17)

1. `pub` as "the public value of a task" is gone, and came back in item 4
   as the self reference. The net change from before a18129be: a task's
   data are fields, `set pub.x = v` inside, `t.x` outside.
   - `t.pub.x` → `t.x`; `t.pub` → name the field (`t.rect`).
   - `set pub = v` with a non-table `v` → `set pub.v = v` (name it after
     what it holds).
   - Pattern: `\.pub\b`, `set +pub *= *[^\[ ]`
2. `t.ret` is gone: `val v = await t`. Pattern: `\.ret\b`
3. `await t` and `await T()` give the value(s) of the task; `await :any ts`
   gives `t` and the values; `await :all ts` gives nothing.
   - **Silent** where a site took a pair from `await T()` and the task
     returns one value: the second name is `nil`.
   - Pattern: `val +\w+, *\w+ *= *await\b`
4. `emit @:task e` is an error. An emit with no `@` is local to the task;
   `emit @pub e` is at the place of the task (also seen by `await @t` from
   outside). Pattern: `@:task`
5. New, no migration: `await @t :x`, `emit @t :x`, `await :any @ts :x`,
   `await :all @ts :x`; natives as places (`emit @n :x`, `atm_emit_to`).

## 2. Multiple values (25f67258, 2026-12-17)

1. **Silent:** `escape :X, v` gives `:X, v`, so `val x = do :X {...}` takes
   the tag. Write `val _, x = do :X {...}`. env-ray's gorillas broke this
   way (`escape :fly, nil` made a tag that is truthy).
   - Pattern: `escape[ (]+:[A-Za-z.]+ *,`, then read each `do :X` that
     receives it. At the ports' main late on 2026-12-18: env-pico birds-10
     and birds-11, `escape(:Track, b)`.
2. New, no migration: `emit :X, a, b`, `val e, a, b = await :X`, n values
   from a task, `filter \(e, a, b)`, `if f() => \(ok, v)`.
3. The values after a time (`emit 10ms, x`) are ignored.

## 3. `tag(:x)` is `:x` (4794f540, 2026-12-17)

1. **Silent:** `tag(v) == nil` no longer says "v is a tag". No port had it
   on 2026-12-17; on 2026-12-18 pico-slides has `tag(n) != nil` after an
   `is(n, :table)` (fine). Pattern: `tag\([^)]*\) *(==|!=) *nil`
2. `is.tag(:x.y, :x)` is true.

## 4. `pub` is the running task (2bbc8ab6, 2026-12-17)

1. Inside a task body, `pub` is the task: `task.x` → `pub.x`,
   `@task` → `@pub`, `task` as a value → `pub` (`spawn Kid(pub)`,
   `val me = pub`). `task` as a value no longer compiles.
   - Keep `task` as a table key (`[task=...]`, `t.task`).
   - Pattern: `\btask\.[a-z_]`, `@task\b`, `[(,=] *task *[),]`
2. `set pub = [...]` replaces the whole field table; a non-table is an
   error; `nil` clears it. Optional: a record set field by field at the
   start of a task can become one `set pub = [...]`.
3. `val pub` / `var pub` is an error: rename the local.
4. Inside `spawn {...}` and `pin t = spawn {...}`, `pub` is the owner.

## 5. Goto tags, `??` on labels, `data.at` (c2146385, 2026-12-18)

1. A label is a goto tag `::x::` (type `:tag.goto`).
   - `goto :x` → `goto ::x::` (an error otherwise).
   - A saved or passed path: `:x` → `::x::`; a tagged path
     `:a [:b, true]` → `[::a::, [::b::, true]]`.
   - Pattern: `goto +:[a-z]`
2. `data.path` → `data.at` (an error otherwise). Pattern: `data\.path\b`
3. **Silent:** an ended task's path is `::done::`, no longer `:done`.
   `data.at(t) == :done` and `p != :done` are always false/true.
   Pattern: `[=!]= *:done\b`, then read each: it also finds events and
   states named `:done` (pico-1oom has 5), which stay.
4. **Silent:** `await @t :lbl` is now an event named `:lbl`, not the label:
   it never wakes. Write `await @t ::lbl::` (a goto tag only, no path).
   `await @t :done` is an event too; the end is `::done::` (or `await t`).
   Pattern: `await +@\S+ +:[a-z]` then read each.
5. New: `t ?? ::x::` is true when `t` is at label `x`, anywhere in its
   current path (also below a label after a declaration, 405299ac).
   Replace reads of a path by position:
   `tag(data.path(t)@0) == :down` → `t ?? ::down::`.
   Pattern: `data\.(path|at)\([^)]*\)@`
6. `v ?? ::x::` with a `v` that is not a task is an error.
7. Saves: a whole path is still `data.at(t)`, dumped and given back to a
   `goto`; its text format changed (item 5.1). Old saves do not load as
   they are.
8. A label name is unique in its whole task or function, also in blocks
   that do not see each other (before, only among the labels in sight):
   `invalid label : 'x' is already declared`. Rename one of them.
9. A native that makes a label or a path for a `goto` uses `a_gtagz` /
   `a_gtagn`, not `a_tagz` (doom's `gun_start`): a plain tag there is a
   run-time error, `invalid goto : expected a goto tag`.
   Pattern: `a_tagz\(` in natives, then read those that reach a `goto` or
   a saved path.
10. `t ?? ::x::` with a path on the right (`[::a::, [...]]`) is an error:
    use `data.at(t, p)`.

Note (pico-1oom, pico-frescogo, sdl-flare): since G17 (3ac27798,
2026-12-19) a label may follow a declaration (`val`, `var`, `pin`, a
`spawn` kept in a name) in the same block when no `goto` reaches it; it
serves `??`, `await @t` and `data.at`. A `goto` into it is still an
error. Earlier workarounds (declarations moved up, `do { ... }`) may stay
or be undone.

## 6. The label before a level is optional (0b6f57e7, 2026-12-18)

1. Labels that existed only so that a label inside a level could be
   reached may go. The error `invalid label : expected a label before the
   enclosing block` is gone.
2. A `goto` into a level with no label is a compile error,
   `invalid goto : ::x:: is in a level with no label`; a `goto` inside the
   level to a label of it is fine.
3. `data.at(t)` and `data.at(t, p)` give the run-time error
   `invalid path : incomplete path` while a trail is at a label inside
   such a level; `t ?? ::x::` and `await @t ::x::` see those labels.

## 7. Value type names in C (84e60b00 and 44750eb1, 2026-12-18)

Natives and C files, also the natives inside `*.atm` (backticks and
preludes: env-esp32, env-iup, env-pico, env-ray, env-sdl, env-uv and
env-web have them there). The old names fail to build, and the error names
the new one (`A_INTEGER_was_renamed_to_A_NUMBER_INTEGER`). For `A_INT`,
`A_NUM` and `A_NAT` the error names the name of the first rename
(`A_INTEGER`, `A_FLOAT`, `A_NATIVE`), itself refused: go straight to this
table. A compatibility define such as env-sdl's
`#define A_CLOCK_US A_TIME_US` must go too. `a_tag_parents` is gone;
`A_PTR_OF` keeps its name.

| old | new |
|---|---|
| `A_BOOL` | `A_BOOLEAN` |
| `A_INT`, `A_INTEGER` | `A_NUMBER_INTEGER` |
| `A_NUM`, `A_FLOAT` | `A_NUMBER_FLOAT` |
| `A_STR`, `A_STR_OF` | `A_BYTES`, `A_BYTES_OF` |
| `A_TAB`, `A_TAB_OF` | `A_TABLE`, `A_TABLE_OF` |
| `A_FUNC`, `A_FUNC_OF` | `A_FUNCTION`, `A_FUNCTION_OF` |
| `A_NAT`, `A_NATIVE` | `A_NATIVE_RESOURCE` |
| `A_NAT_OF` | `A_NATIVE_OF` |
| `A_PTR` | `A_NATIVE_POINTER` |
| `A_TIME_US` | `A_CLOCK_US` |
| `AReal` | `AFloat` |

Pattern: `\bA_(BOOL|INT|NUM|STR|TAB|FUNC|NAT|INTEGER|FLOAT|PTR|NATIVE|TIME_US)\b|\bAReal\b`,
over `*.c`, `*.h` and `*.atm`.

## 8. Types, `::dead::` and `::done::` (b7ff856a and 44750eb1, 2026-12-18)

1. The type of a value is constant: a dead table is still a `:table`.
2. **Silent:** `v ?? :dead` and `v ?? :dead.<kind>` are always false. Write
   `v ?? ::dead::` (or `is.dead(v)`). Sites found on 2026-12-18: env-ray 4
   game guards, ray-lessmilk 2, env-sdl 2 tests; all still there at the
   ports' main late on 2026-12-18.
   Pattern: `\?\? *:dead\b`
3. **Silent:** `t ?? :xtask.done` → `t ?? ::done::` (or
   `data.status(t) == :done`); `t ?? :xtask.running` and
   `:xtask.suspended` → `data.status(t) == :running` (`:suspended`).
   Sites at the ports' main late on 2026-12-18: env-pico 1 and env-web 3
   (rocks `battle.atm`), pico-1oom 3, sdl-tux 1 (`session ?? :xtask.dead`
   in `game/main.atm`). Pattern: `:xtask\.`
4. `t ?? ::done::` and `data.status(t)` on a dead task are errors
   (`invalid ?? : unexpected dead task`).
5. **Silent:** the text of `type(v)` changed: a task is `:xtask` (no
   longer `:xtask.running`, `:xtask.suspended`, `:xtask.done`), a dead
   value has the type of its kind (no longer `:dead.<kind>`), a native is
   `:native.resource` (item 8.6); numbers keep `:number.integer` and
   `:number.float`. A comparison or a print of it changes.
   Pattern: `type\(` then read each comparison or print.
6. **Silent:** natives are `:native.resource` (f45fecda): `type(x) ?? :native`
   is still true, but `type(x) == :native` is false.
   Pattern: `(==|!=) *:native\b|:native *(==|!=)`
7. **Silent:** a dead value keeps its type: on a dead table `x ?? :table`
   is now true (it was false, the type was `:dead.table`); the same for
   `:bytes`, `:xtask`, `:tasks`, `:function`. A test that relied on it to
   tell a dead value apart goes to `x ?? ::dead::`. Pattern: read the
   `?? :(table|bytes|xtask|tasks|function)` near the handling of dead
   values.
8. A tag has at most 4 levels, and a tag at most 255 children at level 2,
   31 at level 3 and 7 at level 4 (65535 roots): more stops the program at
   run time (`invalid tag : more than 4 levels : X`, `invalid tag : too
   many tags under :X : N`). The ports fit on 2026-12-18 (max depth 4,
   107 children under sdl-tux's `:level`); a tag from `to.tag(s, :name)`
   with dots counts too, `to.tag(s, :hash)` makes roots.

## 8b. `nil` has a byte of its own (691429a7, 2026-12-18)

1. **Silent** (C): a `static AVal` with no initializer is zero, which is no
   longer `nil`. Initialize it: `static AVal x = A_NIL_INIT;` (or the value it
   must start with). Sites found on 2026-12-18: doom 21, env-iup 1.
   Pattern (C and natives in `*.atm`): `static +AVal +\w+ *;`
2. Arrays: `static AVal xs[N] = { [0 ... N-1] = A_NIL_INIT };`. A struct
   with `AVal` fields from `calloc`/`memset`: set them with `a_nil()`.
3. An ASAN build stops at a value never written ("invalid value : memory
   never written") and finds what is left (the author, atmos-tag#18).

## 9. Strings, tags and `is` (qqbytes 447ff1ff, then sub, 2026-12-19)

qqbytes (2026-12-18) was undone in part by sub (atmos-sub S1-S10, the
author, 2026-12-19). Against a pin before 447ff1ff, the final state is:

1. No change: `??`, `!?`, `match`, `await` and `catch` compare two strings
   by content, at any depth, as before; a bare string literal operand is
   written in parentheses, `("x")`, as before (atmos#175).
2. A string literal as an operand of `==` or `!=` is still a compile
   error; its message is now `invalid comparison : unexpected string
   literal : use `is.deep``.
3. Run time: `<`, `<=`, `>`, `>=` of two strings raise `invalid comparison
   : bytes with bytes : use is.order` (before, byte order). The order of
   texts is `is.order(a, b)`: `:lt`, `:eq`, `:gt`.
4. Run time: `vector.sort(t)` and `iter.min`/`iter.max` with no `f` use
   `<`, so over strings they raise. Write `vector.sort(ns, \(a, b) {
   is.order(a, b) == :lt })`. Sites to read (`vector.sort(x)` with no
   `f`): env-pico `tst/env-mouse.atm:20`; sdl-flare `tst/sheet.atm:104`,
   `src/anim.atm:280`, `tst/anim.atm:17`, `tst/font.atm:12`. `iter.min`
   and `iter.max` with no `f`: pico-1oom 3, frescogo 1.
5. **Silent**: `<` of two tags is the hierarchy, `:a.b < :a` (before, the
   byte order of the names; between 2026-12-18 and sub, an error). Two
   unrelated tags are false both ways, so a sort of tags with no `f` gives
   no useful order. Search `vector.sort`, `iter.min`, `iter.max` with no
   `f` over tags, and `<` between tags.
6. Removed or renamed (sites on 2026-12-19: none, but env-pico 1 for
   `string.compare`): `is.dot(a, b)` is `a <= b` of two tags;
   `is.sub`/`is.sup` are `is.under`/`is.over`; `string.compare(a, b)` is
   `is.order(a, b)` (env-pico `tst/env-mouse.atm:20`).
7. **Silent**: `is.in(v, t)` is `v ?? x` for some value (or non-number
   key) `x` of `t` (before, `x` under `v`): `is.in(:Key.F, [:Key])` is now
   true, `is.in(:Key, [:Key.F])` now false; texts by content. Pattern
   `is\.in\(`: env-uv 1, pico-1oom 18, pico-frescogo 7, sdl-flare 6,
   sdl-pingus 14, sdl-snkrx 33; a hit changes only where `v` and an element
   are distinct tags on one branch, or tables. Also a tagged table:
   `is.in(:design [i=1], [:design, ...])` is now true, since
   `:design [i=1] ?? :design` (pico-1oom handle_bottom: a click opened
   the wrong screen; fix `(type(v) == :tag) && is.in(v, t)`). Read every
   hit where `v` may be an event table.
8. New: `is.match(v, x)` (the function of `??`), `is.order(a, b)`.

## 9b. A label emits only when marked (g15, atmos-goto G15/G16, 2026-12-19)

1. A label is an event at its task only when it is marked, `::x:: -> emit`
   (or `::x:: --> emit`). A label with no mark keeps the position: `t ??
   ::x::` and `data.at` take any label, as before.
2. `await @t ::x::` (also `:any @ts`, `:all @ts`) at a label with no mark
   is an error, `invalid await : ::x:: emits nothing`: at compile time when
   `t` is `val`/`pin t = spawn T()`, else at run time when the await starts.
   Mark the label. Sites on 2026-12-19: pico-endless `await @t ::active::` (game/text/main.atm:186; its generator tools/convert/missions.py:675 writes the label). Pattern: `await +@\S+ +::`

## 9c. Monitors (monitor a4249083, atmos-threads, 2026-12-19)

1. `share`/`unshare` are `monitor`/`unmonitor` (keywords; a name
   `monitor` is now an error). Sites: env-pico `exs/astar/main.atm:140`.
2. `unmonitor s` closes at once and gives the value; a thread that still
   holds it gets `invalid lock : closed monitor` at its next lock or wait.
3. New: one condition per monitor. `emit s` inside a lock of `s` wakes
   `await lock s (...) -> filter \{ c } { ... }`.

## 9d. `until` and `while` after a pattern (awu eacbcc57, 2026-12-19)

1. Every port compiles as before, but the idiom `await-until` is MUST
   (the author: "Em awaits usar until while em vez de filter"; branch
   claude/idioms-until, 299 hits), so step 3 of the checklist asks it.
2. `-> filter \{ c }` as the only and last pipe of
   an `await`, `loop e on` or `watching` becomes `until c` on the same
   line; `-> filter \{ not c }` becomes `while c`. `it` and the bound name
   (`val e = await :X until e.n > 3`, `loop e on :X until e.n > 3`) are the
   event; the await gives the event with all its values. It is about 16%
   cheaper than the filter. Sites (2026-12-19): 274, sdl-snkrx 102,
   sdl-pingus 68, ray-lessmilk 41, env-ray 20, pico-frescogo 11, sdl-flare
   8, doom 7, sdl-tux 7, pico-1oom 3, env-sdl 2, env-web 2, pico-slides 2,
   env-iup 1. A filter by name (`-> filter(f)`) stays.
3. `await lock s (q) until c { ... }`: the condition sees `s` and the
   names of the list; `it` is an error there.
4. Not inside `< >` per alternative (deferred): `await <:X || :Y> until c`
   tests the whole pattern.

## 9e. `::dead::` is `::void::` (void, 2026-12-20)

The author (2026-12-20): the state of a value whose block ended is no
longer confused with `::done::`. No hint for the old names.

1. `::dead::` is `::void::`, and `is.dead(v)` is `is.void(v)`. An old
   `v ?? ::dead::` is now a plain goto tag: on a task, an error (`::dead::
   is no label of the task`, or a label named `dead`), on any other value
   `invalid ?? : expected task`; `is.dead(v)` raises `invalid call :
   expected function : got nil`. Sites on pd8m (2026-12-19): doom 4,
   env-ray 4, ray-lessmilk 2, sdl-tux 1. Pattern: `::dead::|is\.dead\(`
2. The texts: `invalid access : dead <kind> [pinned at ...]` is `invalid
   access : void <kind> ...`, and `unexpected dead task` is `unexpected
   void task`. Tests that match them: env-sdl `tst/texts.out` (10 lines;
   its own "dead native" of env.atm is its choice). Pattern:
   `invalid access : dead|unexpected dead task`
3. `void` is no valid label (`invalid label : 'void' is reserved`), as
   `done`; `dead` is a label as any other.
4. Unchanged: `v ?? :dead` (a plain tag) stays always false (8.2).

## 9f. `goto ::done::` (gdone 611b8899, 2026-12-20)

1. New, no edit required: in a task, `goto ::done::` is `return` with no
   value (defers run, `await t` wakes). Where a task ends at a label that
   nobody reads only to be the target of a jump (`goto ::gone::` with
   `::gone::` last), write `goto ::done::` and drop the label (env-pico
   birds). Outside a task it is `invalid goto : unknown label ::done::`.
   `::done::` may also be written as the last statement of a task body
   (gdlab 3168730e), naming the end where it is; anywhere else, or
   marked `-> emit`, it is `invalid label : 'done' is reserved : only as
   the last statement of a task`.

## 9g. `await true` is gone; the end of a task is directed (tend, 2026-12-20)

The author (2026-12-20): an await names what it awaits, and the end of a
task awaited by one trail goes only to it.

1. `await true`, `await(true)`, `watching true`, `every true`, `loop e
   on true` and `true` inside `< >` are the compile error `invalid await : unexpected true`;
   a `true` that comes as data raises the same at run time. `await false`
   stays. Write what the code awaits: a tag (`await :X`), several (`await
   <:X || :Y>`), any table (`await []`), any tag (`await :tag`), any task
   end (`await :xtask`), the events of a mute (`await :mute`). For
   `loop e on true` (every event), write the kinds it tests (`loop e on
   :key`) or `loop e on <[] || :tag>`. Sites (2026-12-20): sdl-flare 1
   (`tst/engine.atm`, `loop e on true`), env-pico 1
   (`exs/storm/rain.atm`, `watching true -> filter`). Pattern:
   `\b(await|watching|every)\s*\(?\s*true\b|\bon\s+\(?true\b`
2. **Silent**: `<!p>` no longer sees the end of a task that one trail
   awaits (it goes only to that trail), nor of a task that no one awaits
   (it goes nowhere). It sees the end only when it goes to all (two
   awaits or more, a pool awaited by `:any`/`:all`, a task with a tag).
3. **Silent**: the zero tick of `mute t(false)` wakes no await (before, it
   woke `await(true)`); timers still report with it.

## 9h. `data.status` reads the resume stack (status, 2026-12-20)

The author (2026-12-20, in atmos): four states and the mute as a second
value.

1. **Silent.** `data.status(t)` gives `:running`, `:running.stacked`,
   `:awaiting` or `:done`, and a second value, `:muted` or `nil` (`val
   st, mu = data.status(t)`). `:suspended` is now `:awaiting`: a compare
   with `:suspended` is silently false. A task whose first trail awaits
   while another trail runs was `:suspended`; it is `:running` now.
   A task that resumed what runs now (by an emit or a spawn in course)
   is `:running.stacked`; compare with `:running` by `??`
   (`st ?? :running`) to take both. Sites on pd8m (2026-12-20): none.
   Pattern: `:suspended\b`

## 9i. A pinned block has no `pub` of its own (pubown, 2026-12-20)

The author (2026-12-20, in atmos, option B): inside a `spawn {...}` block,
pinned or not, `pub` is its owner.

1. **Silent.** Inside `pin t = spawn {...}`, `pub` was the block itself;
   it is now the owner (the task that spawned the block, transitively
   through nested blocks; the root at the top level): `pub.x`, `set
   pub.x`, `emit @pub`, `await @pub`, `tag(pub)`, `data.status(pub)`,
   `spawn Kid(pub)`. The block keeps its tag (`tag(t)`), labels (`t ??
   ::x::`, `data.at(t)`, `goto`), reference and end. For a `pub` of its
   own, write a task literal: `pin t = spawn (task () {...})()`.
   Sites on pd8m (2026-12-20): none (28 pinned blocks, none uses its
   `pub`). Pattern: `\bpub\b` inside a block opened by
   `pin\s+\w+\s*=\s*(context\s+[^,]+,\s*)?spawn\s*(:[\w.]+\s*)?\{`

## 9j. Indexing is `t[k]`; `@` is only a place (index, 2026-12-21)

The author (2026-12-21, in atmos-index, lang .claude/plans/261221-index.md):
`@` was unusual; an index is `t[k]`, in the language and in all ports.
Step 1 (each port, on the old compiler): `f [..]` becomes `f <- [..]` or
`f([..])`, checked by an identical generated C. Step 2 (this item): the
script `lang/etc/mig-index.py` rewrites the rest.

1. Run `python3 -I lang/etc/mig-index.py --apply <dirs>` from the root of
   the port (with no `--apply` it reports the counts; `--ext .atm,.md`
   also takes the code of Markdown). It rewrites, outside comments,
   strings and natives: `t@i`, `t@0`, `t@:x`, `t@(e)` to `t[i]`, `t[0]`,
   `t[:x]`, `t[e]`; `t@#`, `t@+` to `t[#]`, `t[+]`; `t@(i, j)` to
   `t[i, j]`; `[@k=v]`, `[@(e)=v]` to `[.[k]=v]`, `[.[e]=v]`; and any
   `f [..]` left from step 1 to `f([..])`. A place keeps its `@`
   (`spawn @ts`, `emit @t`, `await @t`, `on @b`). It lists each `@` it
   cannot classify (`unknown`): none is expected. With `--ext .md` it leaves
   commits (`lang@5b25d89`) and usage lines (`FRAMES [ORDERS]`), but a
   note that quotes the old syntax is rewritten too: read the diff.
2. Build errors, if a form is left: a plain syntax error near the `@`
   (`expected ')'`, `expected expression`), with no hint (the author: no
   legacy); `a literal is indexed in parentheses : ("...")[i],
   ([...])[i]`; `invalid table : expected '.[k]=v' : [k]=v is not a key`;
   `expected call syntax : T [..] is an index : spawn T <- [..] or spawn
   T([..])`.
3. **Silent.** After step 2, `f [..]` is an index (`f[..]`), not a call:
   step 1 (or the script) must have rewritten every call with a table.
   Pattern on the old sources: `[\w)\]] +\[` in the same line.
4. Data: `data.dump` and `to.string` write a computed key as `.[k]=v`
   (`[.[10]="ten"]`), and `data.load` reads `.[k]=v` and `.x=v` (`@k=v`
   is `expected value`). A data file kept
   on disk (a save, a configuration) is rewritten by the script when it is
   `.atm`; a file with another name is given to it by path, and a file
   written by a tool needs the tool changed (sdl-pingus: `tools/po.py`,
   `tools/po_ids.py`, and `tst/worldmap.sh`).
   A save written by an older build (`[@(:"k")=v]`) no longer loads:
   `data.load` fails, and a loader that falls back on failure drops the
   progress silently. Rewrite the old keys before loading (sdl-pingus:
   its save_load fallback).
5. **Silent.** Error texts name a position as `at [0]`, `at .f` (before
   `at @0`, `at @f`), and `to.string` (so `print`) writes a number key
   out of the sequence as `.[11]=v` (before `11=v`, which did not read
   back); an expected output of a test changes.
6. Strings that hold Atmos code or data (`data.load("[@(1)=2]")`) are not
   rewritten by the script: search `@\(` and `@:` inside strings.

## 9k. The order of a pool (pool, 2026-12-21)

The author (2026-12-21, atmos-pool, lang .claude/plans/261221-pool-order.md):
`tasks(n, f)` takes an order, `f(new, old)` (a new task goes before the
first old one for which it is true), and `vector.sort(ts [, f])` sorts a
pool. With no `f` a pool keeps the order of creation, as before.
A port that sorted a vector of tasks to draw them in order may use it.

1. **Silent.** A task of any pool enters it when its first step ends (its
   first `await`): during that step a `loop` over the pool, `#ts` and
   `emit @ts` do not see it, and a task that ends in its first step does
   not awake `await :any ts`. It counts in the limit of `tasks(n)` from
   the spawn. Search the code that a task runs before its first `await`
   for its own pool (`#ts`, `loop ... in ts`, `emit @ts`). No case of lang
   changed.

## 9l. Concatenation: one law for tables (concat, 2026-12-22)

The author (2026-12-22, atmos-concat, "1B 2A 3A", then "B"; lang
.claude/plans/TODO-concat.md on `claude/atmos-concat`). The ports had one
`<++` and no `++>` (sdl-pingus, with an iterator: no change).

1. **Silent.** A table on the other side of `<++` and `++>` gives its
   entries, with keys and tag, as in `++`: `[1] <++ [x=2]` is `[1, x=2]`
   (it was `[1, 2]`). On a key of both, what enters wins: `b` in `a <++ b`,
   `a` in `a ++> b`. For the values only: `a <++ iter.v(t)`.
2. `set x ++= e` on a slice or a pool is an error (it made a new table), and
   so is `set c ++= []` on a constant.
3. A void table or pool in `++`, and void bytes in `++>`, `<++` and
   `loop _, c in s`, are errors (they were read).
4. The errors name the operator and what it expects: `invalid operation '++='
   : expected table : got nil`. Search the expected outputs for `invalid
   operation '++' : unexpected`.

## 9m. A `-` at the start of a line (line-minus, 2026-12-22)

The author (2026-12-22, from doom, option "1", both): a `-` that starts a line
is unary, as `&`, and a `;` ends an expression.

1. **Silent.** `a` newline `- b` is two expressions; it was `a - b`. To go on
   with a subtraction, leave the `-` at the end of the line, or put it all in
   parentheses. Of the 19 ports, 6 lines change, all of them errors before:
   pico-1oom `src/game/game_save.atm` 191, 219 and 332 and
   `src/ui/classic/uiwidget.atm` 795 and 800, and sdl-tux
   `game/player.atm` 1536. A `return(-1)` written against it may be `-1`.
2. An operator or a pipe after a `;` is an error (`val x = 10 ; + 1`), and
   `val x = 10 ; -1` is two expressions. No port has one.
3. Two expressions in one line after a text with a `;` inside, or with a
   comment `;;; ... ;;;` between them, are an error: they take a `;`.

## 9n. A file as a task (import task, 2026-12-23)

`import task "f"` is `task (...) { <f> }` in its place, and `import do "f"`
is `do { <f> }` (lang main c51a0f13 or later). Nothing breaks. The idiom
`import-task` (SHOULD; the author, 2026-12-24, "A") is applied by each port
the next time it moves its pin past c51a0f13, not before. The files that fit,
by a scan of the mains of 2026-12-23 (by pattern: check each):

- sdl-pingus (26): game/objs/ entrance, exit, guillotine, hotspot,
  laser_exit, liquid, surface_background; game/pingu/actions/ angel, blocker,
  bomber, climber, dead, drown, exiter, floater, jumper, laserkill, slider,
  smashed, splashed, superman, waiter, walker; screens/ credits, start, story.
- ray-lessmilk (4): end.atm of box_jump, connected, crazy_snake,
  fill_the_holes.
- doom (1): frames.atm. env-sdl (1): exs/rocks/game.atm.
- env-pico: exs/rocks/battle.atm, done (6868faed).

## 9o. Errors and warnings in the C of a program (c-diag, 2026-12-24)

The author (2026-12-24, from doom, "A e A"): the C of the preludes and of the
natives is no longer compiled with `-w`.

1. Three classes are compile errors, at the line of the `.atm`:
   incompatible-pointer-types, implicit-function-declaration and
   int-conversion. No program of the 19 ports has one (2026-12-24). The way
   out is `cc = [flags=["-Wno-int-conversion"]]` in the `.cfg`.
2. The other warnings show, in the stderr of the build, only when a file is
   compiled (not from the cache). A test that compares the stderr of `atmos`
   fails with one: fix the C. Known, with gcc 13, both format-truncation:
   env-sdl `env.atm` 434 (`"Function.%s"` to `"Function.%.14s"`), which shows
   in every program over env-sdl, and sdl-flare `engine/flare.h` 385.
3. The C files of `cc.src` keep `-w`.

## 9p. A block as a task in a pool, or as the value of a block (spawn-block, 2026-12-27)

One new compile error, item 3. The two new forms were compile errors: no
edit is needed. What a port may simplify, in both cases with `pub` as the
owner, so that a copy as `val me = pub`, made only for the task, goes too:

1. `spawn @p (task () {...}) ()` to `spawn @p {...}`, also with a tag
   (`spawn @p :L {...}`). Not if the task uses a `pub` of its own, or if the pool
   is outside the task with the `spawn`. Pattern:
   `spawn @.*\(task ?\(`. Sites (2026-12-27): 2, pico-lessmilk
   `Connected/main.atm` 67 (with its `val dot = pub`, 47) and env-uv
   `tst/tcp-abort.atm` 82.
2. `pin t = if c { <...> ; spawn {...} }`, also in a `do` or a `match`, where
   a named task was written only to be the value.

3. A `spawn {...}` as a field or an argument (`pin t = [a = spawn {...}]`)
   is a compile error (`invalid spawn : a spawn block has no value; use a
   named task`); it was a silent `nil`. No port has one (2026-12-27).
   Pattern: `[=(,] *spawn *\{`, except `pin t = spawn {...}`.

A block in a pool outside its task raises `invalid spawn : the pool is
outside the task of the block; use a named task`. The text of the error with a
`val` changes: `hold it with a 'pin' or a pool`, which was `use a named task`.

## 9q. An `abort` awakes who awaits the task (abort-wake, 2026-12-28)

No compile error: all items are **silent**. Counts by text on the ports,
2026-12-28.

1. `abort t` and `abort ts` awake who awaits the task or the pool (`await t`,
   `watching t`, `await :any ts`, `await :all ts`, `await :X` of its tag),
   inside the `abort`. The values may be `nil`: check who uses the value of an
   `await t` or `await :any ts` on what is aborted. Pattern: `\babort `.
   Sites: about 20 in 7 ports; none has a waiter, by the text.
2. The end of a task or a pool taken by `set :out` awakes who awaits it
   anywhere, also at the end of its block. Before, a waiter out of the task
   that owns it waited forever. Pattern: `(await|watching)` of a place written
   with `set :out`.
3. `data.status(t)` is `:done.aborted` for a task that did not end its body:
   `data.status(t) == :done` misses it; use `??`. No site in the ports.
4. `<!p>` sees the end of a task with a tag only when some await names the
   tag, a type, or its pool; before, always. No site known.

## 10. Runtime changes with no edit (for the record)

- `await P until \(_, b) { c }` (and `while`; `watching`, `loop on`) calls
  the lambda with all the values of the event (2026-12-22). Before, the
  lambda was a true value: the await awoke at the first event. No use in
  the ports.
- Emit at a place (767899e6): the inside of the place reacts first, in
  tree order, then who awaits it from outside. **Silent** in one case: an
  `await @pub :X` inside `t` now wakes before a reaction of `t` that would
  end it (before, it was lost).
- A place taken out of its block by `set :out`, or held by a module, is
  awaited anywhere (238bd7c9).
- Tables and mutable bytes are places (fbfeec15); constants and slices are
  refused as places.
- A light pointer `:native.pointer` (f45fecda): `a_ptr(p)`, `A_PTR_OF`,
  `$x:pointer`; not a place, not dumped.
- One-expression funcs of the same module are inlined (7e64da4b); traces
  unchanged.
- A build holds a lock on its directory (a782c5fc).

## 11. Checklist

0. Since bccb56c8 lang has `tst/idioms.sh` (`make test-idioms`): the CI
   check of the MUST idioms, for step 3 of the ports.

1. Move the pin. Build: fix every compile error with items 1, 4, 5
   (5.1, 5.2, 5.8), 6.2, 7, 9.2, 9.6, 9b.2, 9c.1, 9e.3, 9g.1, 9j.1,
   9j.2, 9p.3.
2. Search every **Silent** pattern (1.3, 2.1, 3.1, 5.3, 5.4, 8.2, 8.3,
   8.5, 8.6, 8.7, 8b.1, 9.5, 9.7, 9g.2, 9g.3, 9h.1, 9i.1, 9j.3, 9j.5,
   9j.6, 9k.1, 9l.1, 9m.1, and
   10's emit order) and read each hit.
3. Run every save, load and state test: the run-time errors are 5.6,
   5.9, 5.10, 6.3, 8.4, 8.8, 9.3, 9.4, 9c.2 and 9e.1 (search its pattern
   too) and 9j.4; expected outputs change with 9e.2 and 9j.5.
4. Suite identical, plain and ASAN; or explain each difference.
5. Small commits; report to `atmos` once: the commit, the number of sites,
   the result.
