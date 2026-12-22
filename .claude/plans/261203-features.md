# Language features: inventory for an integration branch (2026-12-03)

Read-only survey of the plan files on `origin/main` (6bad578) and on the
branches `threads`, `const`, `slices`. Counts are `git rev-list --count
origin/main..origin/X`; "merged" means `git merge-base --is-ancestor` is
true, or (marked "patch-equivalent") `git cherry` shows every commit already
on main. Context: ISSUES-atmos #71 (the author wants one integration branch,
#71a; atmos-strings in the map, timing open, #71b).

## 0. Branch state

| Branch | Ahead | Last commit | On main? |
|---|---|---|---|
| oo-open | 4 | f34c2c1 2026-12-03 super and Super are keywords (atmos-oo #13) | no |
| next | 15 | 8b48cee 2026-12-03 manual: a section To; raw.to | no (has 74875e5, bed1faf of oo-open, not 16e56d1, f34c2c1) |
| const | 19 | 6ecf5de 2026-12-03 plans: TODO-const, raw of atmos-iter | no (plans only, no code) |
| threads | 37 | 1c49733 2026-12-03 plans: TODO-threads, raw package of atmos-iter | no (plans only, no code) |
| slices | 5 | f32fedd 2026-11-26 plans: TODO-slices, #1c approved, on hold | no (prototype 72e869d) |
| iter | 0 | 3871798 2026-11-22 | merged (63ddd69 and later) |
| iter2 | 0 | 567e8ba 2026-12-03 | merged 88901ab |
| iter3 | 0 | 12274fa 2026-12-03 | merged e5f79c7 |
| import-mod | 0 | b4e1d7d 2026-12-02 | merged 8507724 |
| no-include | 0 | 10aa6c2 2026-12-02 | merged a0bfd76 |
| walk-clear | 3 | 9488a27 2026-12-03 manual: a body may clear keys (atmos-iter#44a) | no |
| tag-obj | 2 | 2371d8f 2026-12-03 #180: the key "tag" is an ordinary key | patch-equivalent on main as 75663be + 28b06e7 |
| step | 0 | fff8920 2026-11-26 | merged 2278e57 |
| env-sleep | 0 | c6f9b92 2026-12-02 | merged 9b93163 |
| env-value | 0 | d8ea502 2026-12-02 | merged faefe2d |
| cli | 5 | b87b49d 2026-11-25 | no; superseded by cli2 (TODO-cli #38, #39) |
| cli2 | 0 | 72f2f4f 2026-12-02 | merged e92107e |
| cfg-opt | 6 | 6679cce 2026-12-02 | no; superseded by cli2 (TODO-cli #38, #39) |
| func-val | 0 | b2bdf43 2026-12-02 | merged 556a41c |
| bare-op2 | 0 | fec69a2 2026-11-27 | merged 659d7b2 |
| on-name | 0 | 6132933 2026-11-26 | merged 9d4561a |
| await-name | 0 | ee5a845 2026-11-26 | merged 82560da |

Found besides the list: `clock-tick` 1 ahead (0c088d7, atmos-envs#20),
`oo-task` 2 ahead (Super, brought into oo-open as 16e56d1), `table` 17 ahead
(old name of `const`), `await-mod` 1 ahead (superseded, TODO-import.md).

## 1. Features

| Feature | Session | Decided items | State | Depends on | Breaking for programs | Notes |
|---|---|---|---|---|---|---|
| Clauses by tag, `super` | atmos-oo | #7, #8 | merged on main 9c6458f | - | no (measured, no port changes) | TODO-oo #7 |
| `Super` in task clauses | atmos-oo | #11 | branch oo-task (2 ahead), carried into oo-open 16e56d1 | clauses | no | "not to be merged unless he asks"; now via oo-open |
| Open functions (`var func` clauses, `tostring` open), global `raw` | atmos-oo | #13 (with atmos-iter #32a) | branch oo-open (4 ahead) | clauses | yes: global `raw` hid locals (6 sites, env-sdl, sdl-tux, sdl-flare, renamed there); `super`/`Super` keywords; a tagged parameter only with `var func` | merge waits for a new measurement of 16e56d1 and his approval (TODO-oo #13) |
| Library `iter` (find, filter, map, fold, zip, keys, values) | atmos-iter | #1a #2a #3f #4b #6b #14a #16a #18 #19 #21a #22b | merged on main 63ddd69 (+ #21a/#22b) | - | no | |
| Range with a step `(a,b,s)` | atmos-lang#130 | #130 | merged 2278e57 (branch step) | iter | no | |
| `iter.fields` | atmos-lang#148 | #148 | merged 7e7778c | iter | no | |
| Loop over a string (index, 1-byte string) | atmos-iter | #29b | merged 88901ab (iter2) | - | no ("no port relies on the error") | |
| Lazy `map`/`filter`, `vector.of` | atmos-iter | #24, #26 (lazy) | merged e5f79c7 (iter3) | iter | yes: 4 sites need `vector.of` (sdl-snxkx save.atm 67/71, pico-slides slides.atm 924/1188) | `vector.of` is then removed by #39a on next |
| Polymorphic open `next(x,k)`, `raw.next` | atmos-iter | #30a #31d #32a #36a #43a | branch next (15 ahead) | oo-open (#13) | ? (table loop +1.9%, explicit next +7.4%) | merge approved ("Sim") after oo-open |
| Combinators give tagged tables `:iter.*` | atmos-iter | #35a #37a #42a | branch next (8b62f1e, 29ad2a0) | next | explicit `next` over a view is an error | `zip` closure; #41a (zip tagged) not implemented |
| Module `to.*` (string, number, vector, table), `raw.to` | atmos-iter | #33d #38b #39a | branch next (ce42baa, 8b48cee) | next, oo-open | yes: `tostring`, `tonumber`, `vector.of` removed (34 files tostring, 12 tonumber in 4 clones), no transition (#38b) | #46 (one sink `to.table`, `to.vector` removed) put to him, undecided |
| In-place sink | atmos-iter | #40c | decided, not implemented | combinators | ? | |
| Loop may clear keys, not create | atmos-iter | #44a | branch walk-clear (3 ahead) | - | no (fixes a skip) | cut from main, not from next |
| `next` keeps a just-cleared key | atmos-iter | #45a | decided, not implemented | next, walk-clear? | ? | |
| Tags on all objects, `tag(v)`, `tag(v,:T)` | atmos-lang | #180 (option 1, syntax, key "tag" option 2) | merged on main 75663be + 28b06e7 | - | yes: `t.tag`/`tag=` are now an ordinary key; events read by `e.tag` become nil; 157 lines in 10 ports; ports not told yet | `to.tag(s)` named in #180 waits for the tag type (atmos-strings #1b) |
| Where a function lives; globals `_G assert next print tag type` | atmos-libs | #1a | decided, not implemented beyond next | to.*, raw | yes (tostring/tonumber leave globals) | table in TODO-libs.md |
| `X` split into `is` and `data`; deep `print`/`to.string` | atmos-libs | none (#2d, #3 open) | idea | #1a, #8 | yes if adopted (`X.*` gone) | |
| `??` as union of `is.*` parts | atmos-libs | none (#8a recommended) | idea | - | ? | ties to atmos-strings #13 |
| Deep compare, `X.xin`, `io` blocking, `os.clock/time` | atmos-libs | none (#4 to #7 open) | idea | - | ? | |
| Constant table `&[...]` (deep, no block, identity, nested const) | atmos-const | #1a #2a #5a #6a #7a #8a #9a | decided; branch const has plans only | func-val (merged), raw (atmos-iter #32a) | ? (writes to a constant error; none in ports) | #11 sign or keyword `const` asked |
| Library tables built constant, `_G` mutable | atmos-const | #3a | decided, not implemented | `&[...]`; module set of atmos-libs | yes only for a program writing `math.x` etc. (none found) | list includes `atmos` and `X`, which envs/libs remove |
| Module value constant if it ends with `&[...]` | atmos-const | #4a | decided, not implemented | import-mod (merged) | no | |
| Unary `&e` on any expression | atmos-const | #10a | decided, not implemented | `&[...]` | no | |
| Threads: computation blocks, copy in/out | atmos-threads | #1, #2 ("#2.1") | decided, "Nao vamos implementar nada agora" | - | no (`thread` already reserved) | |
| Thread parameters `thread (&x, *y)`; closed functions | atmos-threads | #4c.1 #4d #4g | decided, not implemented | const (`&`, #5a, #8a), raw | no | #3a, #4a, #4h asked |
| Shareable type with `lock v {}` | atmos-threads | none (#3a asked) | idea | #2 | no | |
| Slices `table.slice`, `vector.slice` | atmos-slices | #1c (approved, held) | branch slices (5 ahead), prototype still `view` | - | no | #2 to #8 "by the session, to be confirmed"; hold was "until 2026-12-02" |
| Tag type, strings as mutable byte vectors, `==` by identity/error, literals as constructors | atmos-strings | #1b #2b #5a #7a #8a #11a #12b | decided as "long-term plan, nothing now" (#6) | raw (`raw.equal`), to.* (`to.tag`) | yes, largest: string `==` an error, mutable strings, `match` on strings (#13 open, 778 patterns) | #6a two steps recommended, not decided |
| Long options, `x.cfg`, `--env=<dir>`, `--emit`, `--debug`, `--verbose` | atmos-cli | #7b #8 #9 #10 #15 #16 #19a #20 to #39 | merged: 56f4f0d, 3875d53, e92107e (cli2), 9c2459f (cli-cc) | - | yes: 101 lines in 15 repos (261202-cli2-ports.md), ports moved | #41 (toolchains) open; cli, cfg-opt not to merge |
| `--env=clock`, test rule for envs | atmos-envs / cli | #17a to #17e, cli #17 #18 | merged 0696039, 80f2dc0, 369d56a, 2f33289 | cli | no | |
| `env.atm` returns its table; `sleep/wake/fd`, `finalize`, no loop under `--test` | atmos-envs | #10, #18, #19 (+ lang #173, #174, #181) | merged faefe2d, 9b93163, 4b3d349, e4d4103 | env pair (#7b) | yes: `quit` -> `finalize`; envs migrate one at a time | |
| Pending `await :clock` asks 1 unit | atmos-envs | #20 | branch clock-tick (1 ahead) | #10 | no | env-iup holds its commit |
| Global `atmos` removed | atmos-envs | #10 | decided, after every environment migrates | #10, #18 on every env | yes (`atmos.env`, `atmos.next`) | checklist (13) |
| Closed module, cycles an error, `test` only in main | atmos-lang / atmos-import | import #1 to #4, lang #166 #172 | merged 8507724 | - | yes (ports moved one at a time) | |
| Top-level `func` is a constant, declared once | atmos-lang / atmos-import | import #7, #9 | merged 556a41c | - | yes: sdl-flare play.atm:37 | |
| `include` removed; `-e`, `make env` removed | atmos-lang | #158 step 3, #162, #169 | merged a0bfd76 | import-mod, cli env pair | yes | checklist (6) |
| A name declared once (no shadowing) | atmos-lang | #178, #179 | merged 56abc1b | - | yes: renames in 11 ports (done) | names `tag` still fail in 3 places (ISSUES #180) |
| Bare call/await not a right operand; event named in `until` | atmos-lang | #146, #135 to #138 | merged 659d7b2, 9d4561a, 82560da | - | #146: ? | |
| Two-dimensional traces | atmos-lang | #156, #175 ("after the include migration") | idea | include migration | ? | |

## 2. Dependencies (A -> B means B needs A)

1. oo-open (atmos-oo #13) -> next (atmos-iter #30a). TODO-iter.md:54 ("implemented on the branch `next`, from `oo-open`", "after `oo-open`"); TODO-iter.md:47 (#23 "not to be implemented before `atmos-oo#13`"); ISSUES-atmos.md:74 ("`next` waits for oo-open").
2. oo-open -> `raw` package (atmos-iter #32a). TODO-iter.md:56 ("not implemented (waits for `atmos-oo#13`)"); TODO-oo.md:31 (raw added by #32a).
3. next -> to.* (#33d/#39a). Implemented on `next` itself (ce42baa); TODO-iter.md:63.
4. to.*, raw -> atmos-libs #1a layout. TODO-libs.md (#1 table "and the decisions of atmos-iter (#33d, #39a, #32a)").
5. raw -> atmos-strings #12b (`raw.equal`). TODO-strings.md:23, :119 to :124; TODO-libs.md:80.
6. to.* + tag type (atmos-strings #1b) -> `to.tag`. TODO-libs.md (#1 table: "`tag` later" / "`to.tag` when tags become a type"); ISSUES.md:447.
7. raw -> atmos-const (`raw` built constant). origin/const TODO-const.md:266 to :274.
8. import-mod -> atmos-const #4a. origin/const TODO-const.md:102, :137.
9. atmos-const #1a/#2a/#5a/#8a -> atmos-threads #4. origin/threads TODO-threads.md:259 ("Threads only needs from `atmos-table`..."), :284 (per-function flag "written by `atmos-table` on `table`, reused here").
10. atmos-const #11 -> atmos-threads #4h. origin/threads TODO-threads.md:299.
11. next (#30a) and raw -> atmos-threads #4c (a function calling `next` is not closed; `raw` passes by `&`). origin/threads TODO-threads.md:306 to :310.
12. func-val (merged) -> atmos-threads #4c. TODO-import.md (#7 "atmos-threads: helps, no conflict").
13. atmos-const #11 -> #180 error on `&` constants. ISSUES.md:446 ("Syntax of `&` waits on atmos-const #11").
14. atmos-strings #2b -> atmos-slices #6 (views of strings). TODO-strings.md:146.
15. atmos-strings tags step -> strings step (#6a, recommended only). TODO-strings.md:53.
16. atmos-envs #10/#18 in every environment -> removal of global `atmos`. 261202-envs-sleep-wake.md:95 to :99; TODO-libs.md:49.
17. include migration -> #156 traces. ISSUES.md:267 to :270.

No file states a dependency of walk-clear, slices or clock-tick on the
other branches.

## 3. Proposed merge order

Facts first: cli2, env-value, env-sleep, sleep-ret, import-mod, func-val,
no-include, no-shadow, iter2, iter3 and #180 (tag-obj) already went
straight to main. The integration branch (#71a) therefore starts from main
6bad578 and only has to take what is still open.

Infra track (cli / envs / compiler), small and mostly done:
1. clock-tick (atmos-envs #20), 1 commit, no dependency.
2. Global `atmos` removal: only after every environment runs on
   `sleep`/`finalize` (dependency 16); belongs at the end, with the ports.
3. atmos-cli #41 (toolchains): undecided, nothing to merge.
4. #156 traces: after the include migration (dependency 17).
cli and cfg-opt are superseded: not merged.

Semantics track:
1. oo-open (f34c2c1), once measured and approved.
2. next (rebased on the final oo-open): open `next`, `raw`, tagged
   combinators, `to.*` (dependencies 1 to 3).
3. walk-clear (independent; after next so #45a, if done, lands on both).
4. atmos-libs #1a remainder and whatever #2d/#8 decide (dependency 4).
5. atmos-const `&[...]` and constant library tables (dependencies 7, 8),
   after libs fixes the module set (its #3a list still names `atmos`, `X`).
6. atmos-threads (dependencies 9 to 11).
7. atmos-slices: no stated dependency; placed after next because both
   touch `a_next` and the `iter` functions in std.c (prototype predates
   next and still says `view`).

atmos-strings: its two steps (#6a) fit as (a) the tag type plus `to.tag`
right after libs (dependency 6, #180 already gave tags on objects), and
(b) mutable strings with `raw.equal` after const and threads, or held
outside the branch, since #6 says "nothing now" and #71b leaves the time
open. Step (b) changes what "constant" means for strings in const and
threads, so if it comes before them those designs must be rechecked.

## 4. Open questions for the sessions

- atmos-oo: is 16e56d1/f34c2c1 measured and is oo-open approved to merge now that the `raw` renames are done?
- atmos-iter: is #46 (one sink `to.table`, `to.vector` removed) decided before next merges, and do #40c, #41a, #45a go on next or later?
- atmos-iter: does walk-clear (#44a) merge before or after next, and does #45a need both?
- atmos-libs: are #2d (`X` split) and #8 (`is.*`) part of the same breaking migration as `to.*` (#38b), or a later one?
- atmos-const: answer to #11 (`&` or `const`), which also fixes atmos-threads #4h and the #180 error on constants.
- atmos-const: does the #3a list keep `atmos` and `X`, given atmos-envs removes `atmos` and atmos-libs #2d removes `X`?
- atmos-const: does the branch start from next (for `raw`) or from main?
- atmos-threads: answers to #3a, #4a, #4h; does it implement at all now, given "Nao vamos implementar nada agora" (#2)?
- atmos-threads / atmos-const: if strings become mutable (atmos-strings #2b), are strings still in the "constant" group?
- atmos-strings: when (#71b), one or two steps (#6a/#6b), and #13 (`??` on strings).
- atmos-slices: does the hold end now, does the rename to `table.slice`/`vector.slice` happen, and are #2 to #8 confirmed?
- atmos-slices: is a slice a combinator under atmos-iter #37a (tagged table walked by `next`) or its own type (#1c)?
- atmos-envs: merge of clock-tick (#20), and the date for removing the global `atmos`.
- atmos-cli: #41, and whether cli/cfg-opt branches may be left as they are.
- atmos-lang: name of the integration branch (#71a suggests `lang-next`), and when the ports are told of #180.

## 5. Updates after the inventory

- 2026-12-03, atmos-libs #2d/#8a/#9a decided: `X` goes away (`is.*`, `data.*`); this answers the libs question of section 4 and settles the `X` half of the const #3a inconsistency (`X` no longer exists).
- 2026-12-03, atmos-libs #10a/#11b: `is.sub`/`is.sup` exact; `??` = `is.type || is.tag || is.sup`; a type in a pattern field no longer matches (breaking; in lang only tst/cases/is-02.atm). Not implemented.
- 2026-12-03, atmos-libs #3a #12b #13a #14a #15b #16a: module `is` = deep, dot, in, sub, sup, tag, type (value first); `??` = `is.type || is.tag || is.sub`; deep `print`/`to.string` with `<cycle>`. Not implemented. Defect for atmos-lang: `X.tostring` segfaults on a cycle.
- 2026-12-03, atmos-libs #17a: only `next` and `to.*` are born open; #6 (io) and #7 (os) skipped.
- 2026-12-03, atmos-libs #18a: `type` gives `number.integer` / `number.float` (breaking where code compares `type(x) == :number`?). Not implemented.
- 2026-12-03, atmos-iter #48d, #50a: protocol of `next` fixed; combinators keep keys, sinks renumber; `to.vector` back, `to.table` strict (revises #46a). Not implemented.

## 6. State at 2026-12-03 ~21:00 UTC (refresh)

Merged on main after the inventory, before any integration branch existed:
`oo-open` (35d930e, 20:19 UTC: open functions, `raw`, `super`/`Super` keywords),
`next-open` (5dc71d1, 20:30 UTC: open `next`, `raw.next`), `clock-tick` (2af266c).
Still open: `next` 7 ahead (tagged combinator results #37a; `to.*`, removal of
`tostring`/`tonumber`/`vector.of` #33d/#39a), `walk-clear` 3, `const` and `threads`
plans only, `slices` on hold. No `lang-next` branch exists.

## 7. Answers to the plan (atmos#73)

- atmos-libs (21:54): (a) nothing blocks; X.tostring cycle segfault fixed on main a7cc716. (b) step 4 needs step 3; `is.deep` needs `raw.equal` (strings#12b): add it in step 4 as identity, `==`-on-strings error stays with strings; const #3a: replace X with `is`/`data`, drop `atmos`; new `??` on patterns breaks only tst/cases/is-02.atm in lang, ports to be measured at the end; strings#13 must keep the dot-prefix rule of `is.sub` on strings; #18a `type(x) == "number"` 0 uses in lang. (c) one branch `libs` after step 3, commits: #18a; raw.equal + `is` + `??`; `data` + X removed; deep print; manual. NOTE: it says `to.vector` removed (#46a), but atmos-iter #50a brought `to.vector` back: to check with atmos-iter.
- atmos-threads (21:54, on hold): (b) open `next` makes every function with a loop open (threads #4c.1), so almost nothing enters a thread; library functions over open `next` (`to.*`, combinators) are open, so `&to` is refused in a thread; const tables must skip `a_name` (pin ceiling write on the header). (c) keep rc writes in `a_inc`/`a_dec` (one direct `rc++` in str.c, two in task.c); constants skip `a_name`/`a_unname_x`; treat the implicit walk of a loop over native types as closed, only an explicit `next`/`to.*` call opens; a tag type as an immediate.
- atmos-iter (21:54): (a) nothing blocks 2b/2c/3; add #40c (in-place sink) and #45a (`next` keeps a just-cleared key) to 2c; branch `next` predates #48d-#52a (`to.vector` back, `iter.values` gone, `zip` composite key); force-push denied, so a new branch from `lang-next` (not yet created). (b) TODO-libs.md 408-413 stale (`iter.values`, `to.vector`, `raw` row); no conflict of `is`/`??` with the `next` protocol; libs #3a after 2b right; slices must rebase after 2b/2c/3. (c) one branch `iter-next` for 2b+2c+3: walk-clear, next (#37a #39a), #50a #51a #52a, #40c, #45a; one commit per item.
- atmos-const (21:54): (a) only #11 blocks (`&` or `const`; also settles threads #4h and the #180 error text). (b) #3a rule "every runtime library table/module is constant, `_G` not": X, atmos out, `raw`, `to` in, follows libs; `raw` constant fine (runtime C functions closed); #180 `tag(k,:T)` on a constant: proposes an error (const#13), tag only at construction; open `next` makes loop functions open (same as threads); mutable strings would leave the constant group. (c) branch `const` after step 4; the runtime part (konst byte, write guards incl. lvector.c, deep check) could start earlier; parser after #11.
- CROSS ISSUE (threads + const): does `loop x in t` call the open global `next`? If yes, every function with a loop is open, cannot enter a constant or a thread. Proposals: implicit walk over native types counts as closed (threads c3); a loop over a constant or in a closed function uses `raw.next` (const b4). Owner: atmos-iter with atmos-const; may need the author.
- atmos-strings (21:54, 8b on hold): (a) step 8a needs author decisions not yet asked: `to.string(:x)`="x", print/dump of tags, `<` on tags by name, `#`/`++`/`@` on a tag errors, C API (A_TAG, a_tagz), environments send tags for event names (82 a_strz to classify). (b) #180 reduces #5a to "tag(v,x) takes a tag or nil"; converter is `to.tag(s)`; `is.prefix` on tags folds into `is.tag`; main break of 8a: names (`t.x`, `[x=]`) become tag keys, so `t.x` and `t@"x"` split; main 88901ab (loop over a string gives one-byte strings) conflicts with #2b (byte integers). (c) on step b: smaller option S-b (immutable, not interned, `++=` in place when unshared) could come first.
- atmos-slices (21:55, on hold): prototype 72e869d does not merge (lvector.c, std.c, tab.c, manual), to be rewritten after `next`; name clash `view` with atmos-iter; suggests a small walk-only read-only `iter.slice` under #37a/#48d first, and #1c (`table.slice` type) only when a port needs `v@k` on a piece (would be atmos-slices#10, not asked).
- atmos-lang (21:55): `lang-next` created from main 5999a74; no feature merge into main from now. (a) const#11 and cli#41 open; dry run: `next` conflicts with lang-next (manual, resolver.c), `walk-clear` (manual): each branch merges lang-next in first. (b) the cycle fix a7cc716 must survive libs step 4; libs/strings build on #180 header tags; main already breaks ports (#180 e.tag in env-iup/pico/uv, sdl-pingus, `tag` name in sdl-snkrx/ray-lessmilk/env-web, `raw`, `super`/`Super`); clock-tick went to main before the plan. (c) defect/perf fixes keep going to main and are merged into lang-next; each lang-next merge with ATMOS_ASAN=1 and the 712-file port scan recorded, for a migration list per port at the end; 2b has the largest port impact.
- atmos-oo (21:55): (a) nothing to merge; oo-open on main 35d930e; branch oo-task obsolete; follow-ups not done: no cache of the clause choice, `Super()` without await/spawn caught only at run time, explicit args of `Super(a,b)` evaluated twice. (b) const #8a consistent with #13 (every `var func`/`var task` is open, `raw.*` the constant form); `super`/`Super` used as names by no port; removing `tostring` (iter #33d) must open `to.string` the same way (a_tostring_open) and update manual Clauses and tests clause-open-01, clause-super-01, func-val-01. (c) atmos-iter may take the 3 follow-ups with to.string, or atmos-oo on a branch from lang-next.

### Summary of the answers (all 8 in)
For the author: const#11 (blocks step 5); the cross issue loop/open `next` vs closed functions (iter + const, before step 5); step 8a needs several author decisions (strings section C) or is dropped; atmos-lang's proposal that defect fixes keep going to main and are merged into lang-next. Corrections: step 2c adds #40c and #45a; TODO-libs.md stale on `to.vector`/`iter.values`; branches merge lang-next in before atmos-lang merges. Ready to start: atmos-iter, one branch `iter-next` from lang-next (walk-clear, next #37a #39a, #50a-#52a, #40c, #45a), carrying the `tostring` -> `to.string` opening (oo).
- DECIDED by the author (2026-12-03, in atmos, on the cross issue): a loop inside a thread walks with `raw.next` ("Claro que dentro de threads pode ser percorrido diferente, basta documentar"). So an implicit `loop ... in` does not make a function open (const #8a / threads #4c.1); only an explicit call of `next` or `to.*` does. The manual must say that inside a thread (and in a constant) a loop walks natively, ignoring a `next` clause.
- DECIDED by the author (2026-12-03, in atmos): step 8a (tag type) is IN, as the base for the strings step later; projects should migrate everything they can to tags (at the end, with the migration list, since no project is told now). The 8a detail questions (atmos-strings TODO-strings section C) still go to him. Defect fixes keep going to main and atmos-lang merges main into lang-next ("Ok"). Asked: trade-offs of const#11 with the focus on ambiguity; an explanation of cli#41.
- DECIDED by the author (2026-12-03, in atmos, atmos#75 "4"): const#11 is the sign `&` (`&[...]`, `&e` on any expression), after the trade-offs (parser ambiguity of a line starting with `&`, C reading). atmos-const must settle the line rule so that `&` at the start of a line is unary. The copy into a thread stays `*` (threads #4h).
- atmos-const (23:33): #11b recorded; #13a decided by the author there: `tag(k, :T)` on a constant is an error (`invalid tag : constant table`), tag only at construction (`:Pos &[x=1]`). Correction to atmos's message: on main `-` is NOT unary at the start of a line (`val x = 10` newline `-1` gives 9); plan: only a leading `&` becomes unary (test + manual), `-` unchanged unless atmos-lang takes it. No open items; step 5 waits for 2b-4.
- atmos-iter (23:36): `iter-next` 5391e43 ready and handed to atmos-lang: #44a, #37a, #39a, #52a, #50a, #40c, #45a, #53d/#51a (N names). ASAN green (613 cases). 1- and 2-name loops generate the same C; a 3-name `zip` step costs 2.1x the old closure zip.
- atmos-lang (23:45): `iter-next` merged into `lang-next` as 828b933; ASAN green (613 cases, 443 golden); port scan recorded in ISSUES.md (not sent): 245 more port files fail. Besides 343 uses of tostring/tonumber/vector.of, the module `to` breaks ports through #178 (no local hides a runtime name): `to` is a common parameter (`from, to`), e.g. env-sdl/env.atm:1320 `music(path, loops, from, to)` stops every SDL port; ~26 declarations in 6 ports. Put to the author as atmos#77. atmos-libs told to start `libs` from 828b933.
- DECIDED by the author (2026-12-04, atmos#77): module `to` renamed `into` (collisions with locals in ports: to 55, into 6). atmos-iter renames on lang-next before libs.
- atmos-libs (00:03): the author asked in libs when step 4 may start (earlier there: "nao é pra implementar ainda"); atmos confirmed the go under #73/#74, starting with commits not touching `into`, then merge lang-next after the rename, then deep into.string and manual.
- atmos-iter (00:08): branch `into` 6d6ea6d renames `to` -> `into`, ASAN green, handed to atmos-lang before libs.
- atmos-lang (00:13): `into` merged into lang-next as e194847, ASAN green; port scan: failing files 432 -> 291 (base 187), the rest only tostring/tonumber, no `into` collision. atmos-libs told to merge e194847.
- atmos-libs (00:21): `libs` 16710f6 over lang-next e194847, ASAN green, handed to atmos-lang.
- atmos-lang (00:40): `libs` merged into lang-next as bcc5b24, ASAN green, test-cfgs 48 pass. Port scan (recorded, not sent): failing files 291 -> 394; besides X (40 files), the modules `data` and `is` hide port names by #178: ~68 declarations in 6 ports (pico-1oom 35, sdl-snxkx 21, sdl-tux 6, ray-lessmilk 3, env-ray 2, pico-slides 1); `data` alone stops 61 files. Asked to the author as atmos#79. Alternative names free in 16 clones: deep 0, store 0, serial 1, copy 5, obj 6.
- atmos (00:45): step 5 handed to atmos-const from lang-next bcc5b24.
- DECIDED by the author (2026-12-04, atmos#79): modules renamed `data` -> `xval`, `into` -> `xto` (with `raw.into` -> `raw.xto`), `is` -> `xis`; 0 uses in 16 port clones; #178 unchanged. atmos-libs renames on lang-next, merged before const; atmos-const merges it in.
- atmos-libs (00:44): branch `rename` aa3044c (xval, xis, xto), ASAN green, handed to atmos-lang; TODO-libs.md updated on main.
- atmos-const (00:51): `const` 7ef13d5, ASAN green, test-cfgs 48: &[...], :X &[...], nested constant (#9a), &e checked (#10a), leading & unary, tag error (#13a), no open functions (#8a, fixpoint in resolver), no block (#5a), literal once per site (#6a), native loop over constant, constant libraries (not _G, atmos); manual "Constant Tables". Note: writing the same function a key already holds is accepted (var func into.string ... reopens). atmos: rename merges first, const rebased on it with new names.
- atmos-lang (00:51): rename merged into lang-next as d77b489, ASAN green, test-cfgs 48. Port scan: 394 -> 342 (base 187); no module collision left; remaining stops: tonumber 74, X 62, tostring 19. atmos-const told to merge d77b489.
- atmos-const (00:59): `const` 100f16b over lang-next d77b489 with xto/xis/xval, ASAN green, test-cfgs 48; handed to atmos-lang (replaces 7ef13d5).
- atmos-lang (01:06): const 100f16b merged into lang-next as 53e1986, ASAN green (620 cases), test-cfgs 48; callgrind vs d77b489: call +0.28%, rest within 0.05%; port scan 342 = 342. Step 5 done; next 8a (atmos-strings, tag type), section C questions to the author first.
- atmos-strings (01:09): the author chose atmos-strings#14d (checked in its transcript, android: "#14d. Mas ainda com decisões a tomar"), a plan only, step b on hold; open there: #18 (&e on a mutable string, *s), #16 ("n=" ++ 10), #19 (type name, conversions). Vocabulary question queued as atmos#81.
- atmos (01:2x): atmos#80 decided (tag text ":x", < by name, #/++/@ on a tag errors); 8a go sent to atmos-strings from lang-next 53e1986.
- atmos-strings (02:01): 8a done, branch `tag` b8b06d5 over 53e1986, ASAN green (1263 cases), test-cfgs 48; handed to atmos-lang. Correction: #1b is `tag == string` gives `false` (atmos's go said "an error"; implemented as false). Choices to confirm (atmos#82): (1) `??` on two strings is equality, hierarchy only for tags, xis.dot takes two tags or two strings; (2) xto.tag(s) takes text as is, no colon stripped (xto.tag(xto.string(:x)) is not :x), non-string gives nil; (3) no bare name of a tag (`k ++ v` over keys an error; a function may be wanted); (4) string.* refuse a tag, `%s` shows `:x`; (5) a string key prints as `@("k")=`; (6) no native kind `:tag` yet. Impact in lang tests: 469 expected outputs gained the colon (199 golden), ~25 cases by rule, 8 C cases a_strz -> a_tagz.
- atmos-lang (02:09): tag (8a) b8b06d5 merged into lang-next as c964498, ASAN green, test-cfgs 48; callgrind within 1.5% except string formatting of a tag +12% (a malloc per tag-to-string; fix suggested to atmos-strings); port compile scan 342 unchanged, the tag breakage is at run time (:x == "x", t@("x") vs t.x, a_tagz in C), seen only at migration. Plan #73 steps done: oo-open, next-open, iter-next, into, libs, rename, const, tag. Left: held items (slices, strings b, threads), infra (global atmos, cli#41), final merge into main.
- atmos-envs (07:00): #83 covered: table `atmos` has only env (-> last value of env.atm, #18), next (-> dt of sleep, #10), clock (-> --env=clock, #17d); streams/stop/test/gc are Lua leftovers (tst/dropped, adapt.py). Caveat: environments without `sleep` (env-ray, env-esp32, own-main ones) use atmos.next on the old path, so the old path goes with the global and every environment needs `sleep` at the final merge. Recipe: main a13f061, 261202-envs-sleep-wake.md "Migration recipe". Branch not started: its standing rule is not to change compiler/runtime; it asks the author whether it or atmos-lang does `no-atmos`.
- atmos-envs (07:04): relayed the author's question on how lang-next changes are made; answered: model of atmos#73 ("cada uma trabalhar em uma branch e mandar atmos-lang fazer o merge?", "#73 1"), #74 "#74 1", #78; its own no-compiler rule untouched; who writes no-atmos is the author's call.
- atmos-strings (07:12): author's #22 (constant vs frozen and the pin), #18b and #20a (checked in its transcript) routed to atmos-const for study; atmos#81 reopened by it.
- atmos-const (07:13): study of #22 (TODO-const.md, branch const), not implemented. Changes to 53e1986: #5a narrows to static constants (tag, literal string, literal-only constructor, library tables), frozen values (&[f()], &(a ++ b), &t) follow the pin; frozen mark in an ATab padding byte, write fast path back to two tests (re-measure); threads concern. Questions: const#14 static/frozen line, #15 &t of a pinned tree, #16 pinned frozen into a thread, #17 vocabulary (= atmos#81). Putting them to the author one at a time.
- atmos-envs (07:16): the author chose atmos-envs to write no-atmos (reported by it; the choice is older than the last 100 events, not seen); branch no-atmos b0ce2f9 from lang-next 1438b2d, ASAN green, manual updated, handed to atmos-lang.
- atmos-lang (07:25): no-atmos merged into lang-next as eac6f08, ASAN green, test-cfgs 48, callgrind unchanged; port scan 342 -> 405, the 63 new files stop only at env-uv/env-iup env.atm uses of `atmos` (final merge).
- atmos-const (07:30): the author answered const#14 there with his own split: static = only non-dynamic values (nil, true, numbers...), sole exception tags; dynamic = all others, must respect the pin, strings included ("isso ja deveria ser assim"); frozen dynamic = an idea, still dynamic. Reasons for frozen confirmed (threads, events shared by receivers, exposed module data, no defensive copies, acyclic). atmos-pin told (strings escape the pin today) and atmos-strings. atmos#81: "estático" = immediates and tags; "congelado" = dynamic, unwritable. Consequence: every &[...] follows the pin; #6a must change; #15-#17 asked there.
- atmos-const (08:23): the author decided there: tags are never collected, computed ones included ("é importante por causa do load, que pode trazer 'novos tipos'"), matches lang-next (val.c a_tag_id); const#18a: a literal &[...] is built at each evaluation, #6a dropped; strings the same via atmos-pin#38 option A; #15-#17 still open there.
- atmos-const (08:51): the author decided there: #19 == only by identity (strings keep atmos-strings#12b); #20 literals "..." and &[...] one object per site; #21: a pin of a literal only refers to it (belongs to the program, as a tag); run-time frozen values follow the pin. Replaces const#18a. Change to const (not implemented): only run-time frozen tables need a no-write byte in ATab padding and a floor for the pin. atmos-pin, atmos-strings told. Open there: #15-#17.
- atmos-strings (09:18): the author decided there #17a: a tag of any text is written :"a b" (language and data); dots always make the hierarchy (:a.b == xto.tag("a.b")); extends 8a (lexer literal, xval.load/dump, xto.string); atmos-strings offers to do it on branch `tag` with the #82 answers. Step b (on hold): #4 no char type, s@i integer, 'c' an integer literal; #16b "s" ++ number an error.
- atmos-pin (09:28): #33 closed by #35 (pin 0ac07e25). On #38: the author told it "nao. vamos aguardar" this morning; it starts only on his word. Asked the author whether #86 releases it.
- atmos-strings (09:42): 8a+ done, branch `tag` e514194 over lang-next eac6f08, ASAN green (1268 cases), test-cfgs 48, manual updated; #82a-f, #17a, tags never collected, tag text kept with the tag (no allocation per conversion); handed to atmos-lang.
- atmos-lang (09:51): 8a+ e514194 merged into lang-next as c4c3b5f, ASAN green, test-cfgs 48, port scan 405 unchanged; tag formatting cost +12% -> +2.4%, rest within 0.24%. atmos-pin told it can base #38 on c4c3b5f.
- atmos-const (10:09): the author decided const#17a (vocabulary, closes atmos#81: frozen for all & values, "estático" for immediates and tags, manual "Frozen Values", new error texts), #15a (&t of a pinned tree freezes in place, keeps the pin); #16 deferred to atmos-threads (leans #16b). All step 3 questions answered; atmos-const waits for step 2 (atmos-pin #38).
- atmos-pin (10:14): #38 on branch pin-str 740eeb53 (from eac6f08): strings not interned (tags are), == and keys by content until step b, literal string one object per site (pin only refers), run-time strings follow every pin rule and die with their block (:string.dead, invalid access : dead string); ASAN green; manual updated. Told to rebase on c4c3b5f and hand to atmos-lang.
- atmos-pin (10:38): pin-str rebased on c4c3b5f, head 1d617414, ASAN green; handed to atmos-lang.
- atmos-lang (10:46): pin-str held: callgrind table writes +21.8% (even without strings), string keys +18%, call +6% (inline memcmp bloats a_setindex/a_index); fix sent to atmos-pin (out-of-line compare); merge after a good measure.
- atmos-pin (11:02): #88 on pin-str 66cc7c08 (on c4c3b5f): string keys by identity, == on strings by content, tests/manual updated, ASAN green; handed to atmos-lang. Consequence: xis.deep(t, xval.load(xval.dump(t))) false with a string key (dump-01); t@("k") with a literal at another site misses.
- atmos-lang (11:11): pin-str 66cc7c0 merged into lang-next as d155c16, ASAN green, test-cfgs 48; callgrind writes +1.9%, call +3.1%, lpt +2.9%, string-heavy +10% (cost of #38: strings allocated and pinned, no interning), hot spots sent to atmos-pin; port scan 405. Step 3 go sent to atmos-const from d155c16.
- atmos-const (11:28): step 3 done, branch const 2711a205, handed to atmos-lang: #14 split, #15a, #17a, #19, #20/#21, #18b/#20a (&e freezes in place if single reference, else invalid freeze : shared table); #16 with atmos-threads; ASAN green, test-cfgs 48; manual "Frozen Values". Note: pin p = &[1] returned from a block still gets the static warning "pinned value given away by its block" (harmless, konst-08).
- atmos-lang (11:36): frozen values 2711a20 merged into lang-next as adaa16a, ASAN green, test-cfgs 48; callgrind writes +1.42%, rest within 0.07%; port scan unchanged. #86 order complete (8a+, pin-str, frozen).
- atmos (11:40): strings step b (#14d) go sent to atmos-strings from adaa16a; #19 stays with atmos-libs.
- atmos-lang (11:59): atmos-const #22a (one test in the write fast path, ATab.slow; chosen by the author in atmos-const) merged into lang-next as 41bf43a, ASAN green, test-cfgs 48; writes back to 0.00% vs d155c16. strings branch (from adaa16a) will rebase on it.
- atmos-strings (12:05): step b (#14d) done, branch strings 15e9522 over adaa16a, ASAN green, test-cfgs 48: string = mutable packed byte vector, literals frozen per site, &s in place or invalid freeze : shared string, == on strings run-time error (#12b), constructor in ==/index compile error (#11a), single quote = one byte integer, ++ strings only (#16b), manual section String. atmos: hand to atmos-lang now after rebase on 41bf43a; #91-#93 follow as small commits.
- atmos-strings (12:15): strings 2b74c37 (15e9522 + merge of lang-next 41bf43a, no conflicts), ASAN green, test-cfgs 48; handed to atmos-lang.
- atmos-lang (12:23): strings step b 2b74c37 merged into lang-next as d4f523d, ASAN green, test-cfgs 48; callgrind concatenation -68%, print -3.6%, rest within 1.1%; port scan (info) 405 -> 519 (== with a constructor, multi-byte single quotes).
- atmos-strings (12:38): #91d and #92c on strings-mut (128b520, 2691363, from d4f523d), ASAN green, test-cfgs 48; handed to atmos-lang. The author discusses strings#28 (type name, part of #19) directly in atmos-strings.
- atmos-lang (12:46): strings-mut (#91d, #92c; 2691363) merged into lang-next as 59bc64d, ASAN green, test-cfgs 48, callgrind within +0.07%, port scan unchanged (519).
- atmos (13:00): go to atmos-oo (3 oo-open follow-ups) and atmos-pin (pin-str hot spots, re-measure on 59bc64d), both from lang-next 59bc64d. Waiting on the author: atmos-threads #3b (touched by #91d), cli#41 (env-web blocked), slices, strings#28.
- atmos-oo (13:13): oo-open follow-ups on oo-follow bcda98d (from 59bc64d): clause cache (0.62s -> 0.26s, 3M calls, 4 clauses), Super(...) outside await/spawn a compile error, Super(a,b) args evaluated once; ASAN green (cases 638), test-cfgs 48; handed to atmos-lang.
- atmos (13:20): strings#28i (type :bytes) checked in atmos-strings transcript; rename go to atmos-strings; library moves with atmos-libs.
- atmos-pin (13:18): pin-perf dd1d1e23 (from 59bc64d), no change of meaning (A_TAG before A_STR in AType, one compare for the dynamic test): callgrind call -4.1% (below pre-#38 base), writes -2.7%, strings -0.9%; ASAN green, test-cfgs 48; handed to atmos-lang.
- atmos-lang (13:22): oo-follow bcda98d held: same-type call sites -60..-69% (next loop -42%), alternating argument types +12% (one-entry cache misses); atmos-oo asked to make the miss cheap; merge when within 1-2%.
- atmos-lang (13:31): pin-perf dd1d1e2 merged into lang-next as 5e44b12, ASAN green, test-cfgs 48; callgrind call -3.8%, lpt -2.8%, writes -2.6%, nothing slower. oo-follow still held; its next head goes on 5e44b12.
- atmos (13:41): atmos-libs #20a-#25a (library split) recorded as #95; atmos-libs implements after the :bytes rename is merged.
- atmos-strings (13:40): :bytes rename on branch bytes 6ef3664 (corrected from f7d3eb1) (from 59bc64d), ASAN green, test-cfgs 48; handed to atmos-lang.
- atmos-lang (13:47): oo-follow (atmos-oo 8d949c2, 4-entry clause cache) merged into lang-next as 11c245d, ASAN green, test-cfgs 48; alternating site -61%, same-tag -57..-67%, worst case (cache off) +1.35%. bytes 6ef3664 merging next.
- atmos-lang (13:55): bytes 6ef3664 (#28i/#94) merged into lang-next as 68ea44f, ASAN green, test-cfgs 48, callgrind 0.00%; port scan (info) 519 -> 546. atmos: go to atmos-libs for #95 from 68ea44f.
- atmos-libs (14:07): #95 on seqlib 5cd95cc (over 68ea44f), ASAN green, test-cfgs 48; handed to atmos-lang; implementation choices put to the author as #96.
- atmos-lang (14:13): seqlib 5cd95cc held for perf: on bytes vector.split/join/slice +44%/+65%/+37% vs old string.split/join/sub (find -3%); hot spots sent to atmos-libs; merge when within ~2%.
- atmos-lang (14:30): seqlib 9ad4ead (#95, #96a) merged into lang-next as 5eb03ba after a bytes fast path: vs old string.* split -4%, join -16%, find -38%, slice -1%; ASAN green, test-cfgs 48, other benches flat. Merge queue empty.
- atmos (14:35): the author: "Não quero fazer threads nem slices agora". Language part of #73 done at lang-next 5eb03ba; #90 measure (lang-next vs main 5999a74) requested from atmos-lang; final merge into main stays with the author.
- atmos-lang (15:42): #90 done: total -13.3% (geomean -14.6%); slower: tags ?? +28.5%, next loop +15.5%, startup +6.9%; merge-tree lang-next/main clean (main +183 commits, plans only).
- atmos-lang (15:43): port scan per project at 5eb03ba (546 of 712 files stop at first error); no port uses clauses/Super; recommendation sdl-snxkx (tags 59, ==/!= 93, bytes/vector 20, string keys 4; first error tonumber -> xto.number in 73 files; env-sdl 6 files of quotes). Put to the author as #99.
- atmos (15:50): #99 sdl-snxkx woken on branch lang-next against lang lang-next 5eb03ba.
- atmos (16:35): #98a go: atmos-strings (tags ??), atmos-oo (next loop), from 5eb03ba.
- atmos-strings (16:46): #98 tags ?? on tag-is 5325352 (from 5eb03ba): parent indexes per tag, no memcmp; micro-bench 414M -> 291M (main 5999a74: 304M); ASAN green, test-cfgs 48; handed to atmos-lang.
- atmos-oo (16:54): #98 next loop on oo-next-fast 8068739 (from 5eb03ba): skip clause choice when only the default clause applies, native next for plain tables; lnx -15.4% vs 5eb03ba (+4.9% vs main, was +23.9% in its measure); open-function benches -1.7..-55.6%; ASAN green, test-cfgs 48; handed to atmos-lang.
- atmos-lang (16:56): tag-is 5325352 merged into lang-next as 8481bac; tags ?? -11.5% vs main (was +28.5%); ASAN green, test-cfgs 48. oo-next-fast merging next.
- atmos-lang (17:04): oo-next-fast 8068739 merged into lang-next as 9d0c409; #98 done; #90 updated: total -14.4%, geomean -19.0%; merge into main still clean.
- sdl-snxkx (17:17): port done on sdl-snkrx branch lang-next d0c4af1 (main untouched), 43/43 tests plain and ASAN, traces identical to main; env-sdl fixes as a patch in sdl-snkrx (no push access to env-sdl): a_strz keys/tags -> a_tagz (silent breakage under string identity). Findings 1-16: defects 1 (?? / xis.in segfault on cycles) -> atmos-libs, 2-3 (manual xis.sub, xto.tag(s,true)) -> atmos-strings; 4 is #96a as decided; design friction 5-12 and env 13-16 put to the author.
- atmos-libs (17:19): also xval.copy segfaults on cycles; fix = error "invalid copy : unexpected cycle" as xval.dump already does (atmos: consistent with existing behavior, no decision needed); same branch as #101.
- atmos-lang (17:21): doc-tags 9a2d4df (manual only) merged into lang-next as b9a0580; queue empty.
- sdl-snxkx (17:32): findings 17 (%s/%t for tags, the author's proposal) -> forwarded to atmos-libs as #102; 18 (++= a byte) -> #103.
- env-sdl (17:36): branch lang-next c810046 (main untouched): sdl-snkrx C-door patch + key names as tags (:A, :"Left Shift", chosen by the author); suite passes plain and ASAN. atmos: asked sdl-snxkx to move onto it and use tag keys.
- atmos-libs (17:44): #102a on fmttag c2cdd45 (over b9a0580), ASAN 643, test-cfgs 48; cycle re-handed as 514d824 (merged b9a0580); both with atmos-lang.
- sdl-snxkx (17:49): sdl-snkrx lang-next f408af7 on env-sdl lang-next c810046 (lang b9a0580), no patch left; keys as tags (it.key == :Escape, match e.key, KEY_ACTION@(e.key)); 43/43 plain and ASAN. Findings 15 and env-sdl part of 13/16 resolved; 13 remains for other C code using a_strz keys.
- atmos-lang (17:54): cycle (#101a) merged as 61064eb (+1.1..1.9% on pattern/xis paths), fmttag (#102a) merged as 805e81f; ASAN green, test-cfgs 48, scan unchanged. lang-next tip 805e81f.
- atmos-strings (18:28): #100b and #103a on branch keys-doc 2b76392 (from 805e81f): key rules documented, `++` with a number points to `set s@+ = c`, case strcat-num-01; ASAN 646, test-cfgs 48; handed to atmos-lang.
- atmos (18:40): #104a sent to env-sdl (lang-next); atmos-slices#14b (exclusive ends) assigned to atmos-lang, branch exclusive after keys-doc.
- atmos-lang: keys-doc (#100b, #103a) merged as ebf65e3; lang-next tip ebf65e3.
- env-sdl (18:38): #104a on env-sdl lang-next fad71dc (main untouched): key, path, text, title, passes, align/flip/blend raise at the border; tst/errors.atm 16 cases; suite plain and ASAN; sdl-snxkx asked to rerun its 43 tests.
- sdl-snxkx (18:49): #104a checked, sdl-snkrx lang-next b4c3379 on env-sdl fad71dc: 43/43 identical plain and ASAN, no new error hit. #104a closed.
- atmos-strings (18:51): #105c on branch eq-id 9f294d6 (from ebf65e3): string == by identity, constructor compile error kept, manual, development.md, TODO-const #19; ASAN 646, test-cfgs 48; handed to atmos-lang.
- atmos-libs (18:51): #107a on branch tagtext 028fcd7 (manual only); handed to atmos-lang.
- atmos-strings (19:04): #109a on branch bytes-api 7032a6c (on eq-id 9f294d6): a_strz/a_str/a_strn renamed a_bytesz/a_bytes/a_bytesn, no alias; ASAN, test-cfgs 48; handed to atmos-lang. env-sdl asked to migrate on its lang-next branch.
- env-sdl (19:07): #109a nothing to change on lang-next fad71dc (0 a_strz/a_str/a_strn; 13 a_tagz); suite plain and ASAN green against bytes-api 7032a6c.
- atmos-lang (19:14): exclusive (#14b/#106) cac4c86 fast-forward, eq-id (#105c) abc37f6, tagtext (#107a) d08bb1c; ASAN 647, golden 443, test-cfgs 48; ranges timing 0..-0.5%; ports scan 194 ranges, 83 slice ends, 54 random, 25 find (local copies, nothing pushed). Found: iter.sum over a range +69% vs main 5999a74 (older than #14b). lang-next tip d08bb1c; bytes-api pending.
- sdl-snxkx (19:18): #109a caught one use in the port's own C (eng/eng.h:1131 a_strz(buf) -> a_bytes(buf, got)); 43/43 plain and ASAN on bytes-api 7032a6c; on sdl-snkrx branch bytes-api 801da1b, to lang-next when bytes-api merges.
- atmos-lang (19:23): bytes-api (#109a) merged as 4b5549e (conflict in vec_slice resolved); ASAN 647, test-cfgs 48, callgrind 0. Environments' natives stop compiling until atmos-envs migrates 82 uses (final merge). lang-next tip 4b5549e.
- atmos-envs (19:27): #109a added as step 8 of the migration recipe (commit fe1367a0, 261202-envs-sleep-wake.md).
- sdl-snxkx (19:27): on lang-next 4b5549e 30/43 tests fail, first from exclusive ends (unit.atm fills with (1,25), one short; loud only because a later read found nil). Porting every range on its own branch; lang-next of sdl-snkrx stays b4c3379.
- atmos-iter (19:43): #95 iter.sum regression fixed on iter-fast 4030b614 (cause: #53d walk calling out-of-line a_next_x each step); vs main: sum +71% -> +2%, map +57% -> +17%, filter +35% -> +12% (rest is views as tagged tables); ASAN 647, test-cfgs 48; handed to atmos-lang.
- sdl-snxkx (19:44): sdl-snkrx lang-next bad906e on lang 4b5549e + env-sdl fad71dc: 43/43 plain and ASAN. 18 range sites, 8 tag-text chains to %s. Findings 19-25: exclusive flip silent (of 18 sites 3 loud, 4 caught by nothing; a one-time lint would catch most), slices read better, inclusive Lua ranges look lopsided ((-10,11)), random(a,a) now an error, %s of tags better, == identity and cycle guard no effect.
- atmos-lang (19:54): iter-fast (#95) merged as 638e7c8; ASAN 647, test-cfgs 48; iter.sum over a range -39.5% vs 4b5549e (+2.4% vs main 5999a74), range bench -14.9%. lang-next tip 638e7c8.
- atmos-lang (20:00): #110a review script at main 52cb451 .claude/plans/261204-exclusive/review14.py (read-only); on sdl-snkrx b4c3379 lists exactly the 20 sites bad906e changed (13 loops, 5 slices, 2 random), nothing else; path sent to atmos-envs.
- atmos-slices (20:34): #113a implemented on branch slices2 4a05966f (from 638e7c8), ASAN 657, test-cfgs 48, callgrind flat except split/join/slice +2.3%; open #15 (C reads A_STR_OF of a slice unchecked), #16 (migrating 88 string.sub), #17 provisional choices, #18 copies inside string.*. Held by atmos: not handed to atmos-lang until the author answers #114 (scan: 0 vector slices, ~100 string.sub in 16 repos).
- atmos-lang (20:37): #11g (dead values, decided in atmos-slices) on branch dead 997f49e, fast-forward into lang-next: dead.<kind> under :dead, xtask.done, await of a dead value returns; ASAN 648, test-cfgs 48; standard set 0; review11g.py (main 7fe2f89): 7 ?? :xtask.dead in ports. lang-next tip 997f49e.
- atmos-envs (20:40): #115a a_bytes_c step added as step 10 of the migration recipe (main f19c1b91).
- atmos-slices (20:47): slices2 rebased on lang-next 997f49e (6f67d4dd, 458e7c58 dead slices: dead.slice.table/.bytes); ASAN 659, test-cfgs 48, callgrind flat except split/join/slice +2.45%. Held for #117/#118.
- atmos-lang (20:47): #116a review script at main c85d9ed .claude/plans/261204-exclusive/reviewslices.py (read-only): 99 sites, 40 on the spot, 37 kept (copy), 22 check; path sent to atmos-envs.
- atmos-slices (20:53): #115a on slices2 3c5fd80a: a_bytes_c(v, &s) in atmos.h, used by arg_str and io.lines, manual, case slice-07; ASAN 660, test-cfgs 48. #118b in progress.
- atmos-libs (20:55): #29b decided by the author there ("b", checked): lazy iter.split/join/repeat; vector.* stay as the fast form. Queued after slices2 (iter.split yields slices).
- atmos-slices (21:04): #118b done on slices2 d6f5c269 (slices read in place, atm_unsliced_x gone, case slice-08); ASAN 661, test-cfgs 48; callgrind vs 997f49e split/join/slice -3.09%, format -0.54%, ++= +0.40%. Handed to atmos-lang.
- atmos-lang (21:15): slices2 d6f5c26 merged into lang-next 0d12617; ASAN 661, golden 443, test-cfgs 48; callgrind vs 997f49e within 2% (cp1, call +1.0%; sj -2.4%). lang-next tip 0d12617. atmos-libs #29b unblocked.
- atmos (21:25): the author: "Aguarde lang-next e decidiremos": steps of #119 wait for #29b in lang-next; then decided with the author (step 1 timing, model for step 3).
- atmos-libs (21:34): #29b on branch iterseq 7ad2a39 (over 0d12617); ASAN 662, test-cfgs 48; tagged-table loop -6.4%, iter.map loop +0.8%; iter.join+xto.bytes 12x vector.join (lazy, byte by byte). Handed to atmos-lang.
- atmos-lang (21:45): iterseq (#29b) merged into lang-next 461298a; ASAN 662, test-cfgs 48; startup +1.0%, rest 0. lang-next tip 461298a. Work in progress done; #119 steps to decide with the author.
- atmos (21:50): #119 step 1 started by the author ("1"): sdl-snxkx asked to move sdl-snkrx to lang-next 461298a with env-sdl fad71dc, using the new features, findings from 26.
- sdl-snxkx (22:02): #119 step 1 done: sdl-snkrx lang-next fast-forwarded to 733278e on lang 461298a + env-sdl fad71dc; 43/43 plain and ASAN. One real defect from slices (a char slice reached C via eg_cstr -> NULL, no text, silent; now a copy, and 8 engine natives check with a_bytes_c). Findings 26-31: views reach C silently through A_STR checks (suggests an expression-level checked accessor); the copy idiom `*"" ++ s@(i, j)` reads obscurely, xto.bytes reads best; literals cannot be indexed or sliced; vector.find + slices as the replace idiom; iter.split over a slice copies nothing; `s@(i, j) == "el"` is a compile error, needs xis.deep. env-sdl info: sdl_chk_str lets dead bytes through; sdl_text_dim/sdl_text skip non-A_STR silently.
- atmos-lang (22:19): #121b in reviewslices.py (main dcef209), suggests xval.copy; atmos-envs told; sdl-pingus told by atmos.
- atmos-slices (22:25): #120a on branch slices-text 3d31659c (on 461298a): a_text(v) sets the native's st and returns "" on error (no longjmp), $s:text = a_text($s); test native-14; ASAN, test-cfgs 48; handed to atmos-lang. #121b manual change not mentioned, asked.
- atmos-lang (22:35): slices-text (#120a) merged into lang-next b56b252; ASAN 663, test-cfgs 48, callgrind 0. env-sdl asked to adopt $s:text on its lang-next and tell sdl-snxkx and sdl-pingus.
- atmos-slices (22:36): #121b on slices-text c5c54f4d (manual names xval.copy; xval.copy of a bytes slice was a double copy, now one memcpy; case slice-09); handed to atmos-lang (slices-text was merged at 3d31659c, this is a follow-up).
- env-sdl (22:42): #115a/#120a on env-sdl lang-next 9affe8f: every text read checked ($x:text at 8 functions, a_bytes_c in sdl_chk_str and the title); tst/texts.atm: a slice and dead bytes at 10 functions raise; suite plain and ASAN on lang b56b252; sdl-snxkx asked to rerun, sdl-pingus to pin 9affe8f.
- atmos-strings (22:43): #122c on branch lit-index 09a3a0f (on 461298a): parse error suggests ("...")@i, manual Indexing and Slices, cases strvec-err-01/02, strvec-09; ASAN 665, test-cfgs 48; handed to atmos-lang.
- atmos-lang (22:44): slices-text #121b (c5c54f4) merged into lang-next cf8807a; ASAN 664, test-cfgs 48, callgrind 0. lit-index pending.
- atmos-lang (22:50): lit-index (#122c) merged into lang-next e414ef8; ASAN 667, test-cfgs 48, callgrind 0. lang-next tip e414ef8.
- sdl-snxkx (22:56): on lang b56b252 + env-sdl 9affe8f 43/43 plain and ASAN; sdl-snkrx lang-next 9485af5 adopts $x:text in 8 engine natives (eg_text/eg_cstr removed, +11/-31).
- atmos-strings (23:22): #123a on branch eq-hint 40cf6e7 (on e414ef8): constructor in == suggests ??, manual Bytes shows s@(1, 3) ?? "el"; ASAN 668, test-cfgs 48; handed to atmos-lang.
- sdl-pingus (23:27): #119 step 2 done: sdl-pingus lang-next eac596e on lang e414ef8 + env-sdl 9affe8f; tests plain and ASAN, 159 demo traces unchanged (save golden keys as tags on purpose). 30 files +197/-165. Findings 1-10: (1) silent defect: == of two texts by identity, a door never opened; asks a warning or --debug check for == between bytes; (2) xto.tag(s, true) long, 27 sites; (3) membership without X.in long; (4) s@(#s - n, +) misparses as @#, literal in @(..) fails; (5) ++ refuses numbers; (6) escapes need xval.copy; gains: key tags, $x:text, exclusive ends with random(n), checks found silent bugs.
- atmos-lang (23:28): eq-hint (#123a) merged into lang-next 4ac47b6; ASAN 668, test-cfgs 48, benchmarks identical. lang-next tip 4ac47b6.
- atmos-lang (23:49): #124c review script revieweq.py (main d22cfc0): on sdl-pingus main finds the 3 door sites as likely; likely/maybe per repo: pico-1oom 75/1104, sdl-flare 23/70, env-pico 15/132, env-ray 10/115 ...; atmos-envs has the path.
- atmos-libs (23:50): #125a on branch tagkey e85dd72 (manual only); handed to atmos-lang.
- atmos-lang (23:55): tagkey e85dd72 (#125a) merged into lang-next 45b8a81; ff23750 (#126a) asked.
- sdl-pingus (23:56): lang-next 1a596a5 applies #126a (14 xis.in) and #125a (2 keys converted once); tests plain and ASAN.
- atmos-lang (00:01): tagkey ff23750 (#126a) merged into lang-next d869d98; ASAN 668, test-cfgs 48. #127a pending (atmos-slices).
- atmos-slices (00:04): #127a on branch slices-hash 975aab28 (on 45b8a81): # is the marker only before , or ); case slice-10, manual Indexing; ASAN 669, test-cfgs 48; handed to atmos-lang.
- atmos-lang (00:10): slices-hash (#127a) merged into lang-next 95768f5; ASAN 669, test-cfgs 48, binaries identical. lang-next tip 95768f5. All decided items merged; #119 step 3 (review model) awaits the author.
- sdl-pingus (00:16): lang-next ddab5d3 on lang 95768f5 + env-sdl 9affe8f: #127a forms at main.atm:32 and game/level.atm:48; tests plain and ASAN.
- atmos-iter (01:00): iter-pure 85d9b8c2 handed to atmos-lang: #58a (a pool's key is the task, no index, per #59 revised), #56a (map keeps the key), #55a (views are pure clauses of next); ASAN 672, test-cfgs 48. Breaks the ports: `loop _, t in ts` / `loop i, t in ts` become `loop t in ts`; sdl-snxkx and sdl-pingus to adjust after the merge.
- atmos-lang (01:09): iter-pure 85d9b8c merged into lang-next 7d8a26c (over 95768f5); ASAN 672, test-cfgs 48; callgrind nop +3.1% (startup, once), prtx +1.1%, rest within 0.7%. Port breaks are at run time (`loop i, t in pool`, iter.find over a pool, a one-name loop over iter.map); sdl-snxkx and sdl-pingus asked to adjust.
- sdl-snxkx (01:23): sdl-snkrx lang-next 44f8684 on lang 7d8a26c, only the pin changed; 0 sites (no pool is walked; two iter.map go through xto.vector); 290 loops and 3 iter uses read; 43/43 identical plain and ASAN. Findings: 32 no-op; 33 a loop over a pool gives the task as the KEY (`loop _, t in ts` gives t = nil) while iter.* gives it as the VALUE with k = nil (filter's f, xto.vector, find/min/max), so `loop _, t in (ts -> iter.filter(f))` gives t = nil; 34 the breaks are silent (an old index slot now a task, iter.find's second result nil under `||`, a one-name loop over iter.map(vector, f) yields 0, 1, 2 instead of the results). Finding 33 to the author as #130.
- sdl-pingus (01:42): lang-next 23e6e9a on lang 7d8a26c + env-sdl 9affe8f: iter-pure, 13 sites `loop _, t in g.pingus` -> `loop t in g.pingus`; iter.any/iter.find over the pool unchanged (the function gets the task); no iter.map; tst/run.sh plain and ASAN pass; 159 demos: 146 as the official game, 8 deliberate, 5 not loaded (unchanged). Finding 7: the old form gives t = nil silently, the error comes at the first use; asks for a two-name loop over a pool to be an error (joins #130).
- atmos (author): #130b decided and generalized: pool, number and range give `(k, k)`; dispatched to atmos-iter.
- atmos-iter (09:32): #130b on iter-kk 04d5c769 handed to atmos-lang: pools, numbers and ranges give (k, k); ASAN 673, test-cfgs 48; callgrind loops over numbers and ranges +2.2 to +2.7% (one more write per step).
- atmos (author): #131a decided (`<++`/`++>` in place, the other side any iterable by its members); dispatched to atmos-lang.
- atmos-lang (09:45): iter-kk 04d5c76 (#130b) merged into lang-next 26027fd (over 7d8a26c); ASAN 673, test-cfgs 48; callgrind rng +2.4% (range loops), rest within 0.6%. #131a being implemented by atmos-lang on branch concat-in over 26027fd.
- atmos-lang (10:12): #131a on concat-in 6fdbaf7 merged into lang-next 0fabf6c (over 26027fd); ASAN 675, test-cfgs 48; callgrind 0 on the set of 20; 20000 appends: `v <++` 37.9M vs `set v = v ++` 2486M. A choice of atmos-lang to the author as #132: a number as the whole other side is an error when bytes change (`s <++ 65`). The langs example needs parentheses on the calls (`1 + f x` rule).
- atmos-lang (10:26): #131b (the author directly, verified): a number on the walked side of <++/++> is an error in tables too; concat-in 750eea5 merged into lang-next 0eb0e03; ASAN 675, test-cfgs 48.
- atmos-iter (10:55): iter-more 1482aab9 handed to atmos-lang: TODO-iter #61b (iterators answer true, next(f, k) = f(k)), #68a/#63a (first, count, take, drop, chain, reverse, index, flatten, cycle), #67d (mutable composite keys), #62a (iter.random), one-name loop fast path; ASAN 677, test-cfgs 48. Breaks the ports: io.lines loops, iter.find -> first, the math.random sequence; sdl-snxkx and sdl-pingus to adjust after the merge.
- atmos-pin (11:03): atmos-pin#39 `unpin(t, k)` on branch pin-unpin e5a87ed2 (over lang-next 0eb0e038): takes the field out, leaves nil, gives the value unpinned; only for a single reference (`invalid unpin : value with more than one reference`); refuses tasks/pools and frozen tables; ASAN green, 48 cfgs. For atmos-lang to measure and merge.
- atmos-lang (11:07): iter-more 1482aab merged into lang-next 55e3bff (over 0eb0e03); ASAN 677, test-cfgs 48; callgrind nop +7.5% (startup, +39k once), rest within 1.8%. Port breaks at run time: iter.find 1 file, io.lines 10 uses in 4 ports, math.randomseed 23 uses in 5 (other sequence), hand-written iterators not countable. sdl-snxkx and sdl-pingus asked to adjust.
- atmos-pin (11:24): unpin changed with the author ("Sim. E mantém o unpin obrigatório, mesmo como último valor"): keyword over a place (`unpin t.k`, `unpin x` for a pin variable, left nil), compile error over val/var, no implicit transfer of a pin as the last value; function form removed; pin-unpin ffb0adc1, ASAN and 48 cfgs green; atmos-lang told to merge ffb0adc1.
- atmos-lang (11:37): pin-unpin ffb0adc (atmos-pin#39, the unpin keyword) merged into lang-next ba71a71 (over 55e3bff); the author's approval verified in atmos-pin's transcript (11:08); ASAN 678, test-cfgs 48, callgrind 0. sdl-pingus told to use `unpin` in cases 2 and 3 of #129.
- sdl-snxkx (12:17, interim): iter-more on 55e3bff: no code change needed; 3 hand counts became iter.count, identical. xorshift32 changes 26 of 43 seeded tests (all 43 identical with the old generator). Findings: 35 defect, xorshift32 does not scramble low-entropy seeds (after math.randomseed(1): 0.000063, 0.0157...; random(a, b) gives its low bound right after seeding), suggests splitmix in rng_seed; sent to atmos-iter. 36 the manual promises no stability of the sequence. 37 the author chose a port-owned generator for sdl-snkrx (eng/random.atm), 26 tests to re-baseline with his approval. 38 two find-the-last loops are not iter.first.
- sdl-pingus (12:18): three rounds on its lang-next branch, each with tst/run.sh plain and ASAN passing and the 159 demos unchanged. (1) #129 on 0eb0e038: 22ab744, langs() as the `<++` pipeline (no pin, no copy); option_set `xval.copy(v)` alone (xval.copy accepts numbers, floats, booleans, nil, tags as they are). (2) iter-more on 55e3bffa: 7eacc58, iter.find -> iter.first (1), io.lines loops take the line as the second name (3); math.random changed no trace. Finding 8: `loop l in io.lines(f)` now gives `true` for every line, silently (to the author as #133). (3) unpin on ba71a71f: dbb978b, `name = unpin head.levelname` accepted; not used in options (unpin leaves nil in the list the ChoiceBox walks again), the copy stays.
- atmos-iter (12:30): sdl-snxkx finding 35 fixed on rng-mix 4c7ad9c5 (the seed is mixed by the murmur3 finalizer before the first step), handed to atmos-lang; ASAN 679, test-cfgs 48; draws unchanged in cost, randomseed +14 instructions per call.
- sdl-snxkx (12:39): sdl-snkrx lang-next 1604378 on lang 55e3bff: own generator eng/random.atm (xorshift32 seeded by splitmix32, state in a table), math.random no longer used; 3 hand counts -> iter.count; 25 traces/shots re-baselined with the author's approval (game-classes seed 2 -> 4); 43/43 plain and ASAN. Finding 39: `func next` in a module fails with "invalid set : expected mutable variable" (next is a frozen builtin, #108b); the message should say so; sent to atmos-lang.
- atmos-lang (12:39): rng-mix 4c7ad9c merged into lang-next ff855d8 (over ba71a71); ASAN 679, test-cfgs 48, callgrind within 0.2%.
- atmos-lang (12:49): sdl-snxkx finding 39 fixed, builtin-msg d264cc2 merged into lang-next 136a18a: `func next` gives "invalid func : 'next' is a builtin and cannot be redefined : a clause is 'var func next (x :T, k)'", other runtime names the same without the clause part, for func and set; ASAN 681, test-cfgs 48.
- atmos-iter (14:13): #133c on loop-true 020c6b1e handed to atmos-lang: a one-name loop over an iterator that answers `true` raises, with the hint `loop _, v in`; a pure function that gives its own key stays valid; ASAN 682, test-cfgs 48; one-name loops +0.85 to +1.3%.
- atmos-lang (14:24): loop-true 020c6b1 (#133c) merged into lang-next 6454ac6 (over 136a18a); ASAN 682, test-cfgs 48, callgrind within 1.6%. Ports: sdl-pingus already uses `loop _, l in io.lines`; sdl-snxkx has no function iterator.
- atmos-libs (15:07): the author decided atmos-libs #30a (from atmos-iter#71): standard libraries become modules (`import iter`, `import math, vector`; `val it = import iter`; `import "geo.atm"` unchanged); globals stay print/type/tag/assert/next/raw/_G; libraries are tables built at first import (fixes the +11% startup). Not implemented; touches compiler, runtime init, every test and port. Next: atmos-libs #31 (renaming the modules) with the author. When and by whom: asked to the author.
- atmos-libs (15:36): the author decided atmos-libs #31a: with #30a, xto/xis/xval go back to to/is/data (raw.xto.* -> raw.to.*); others unchanged; to be implemented together with #30a.
- atmos-libs (15:38): #134a manual and guide for #30a/#31a on branch stdmods-doc over 6454ac6, handed to atmos-lang for its implementation branch.
- atmos-lang (16:03): #134a done, branch modules (stdmods-doc 52e1af9 + bf35184 + 0483aee, over 6454ac6) merged into lang-next cbcb518; ASAN 688 cases, golden 443, guide 14, test-cfgs 48; callgrind nop -33.1% (565k -> 378k; 563k with all 9 modules imported), cby -3.5%, sk3/rng +1.2%, prtx +0.9%, rest within 0.5%. Tests: 134 files get imports (1109 uses, 535 renames). Ports as they are: 44 of 166 files stop compiling; tool .claude/plans/261205-modules/stdmods.py fixes them all. A choice of atmos-lang to the author as #135: re-importing the same module is allowed. sdl-snxkx and sdl-pingus asked to adjust.
- atmos-lang (16:06): atmos-libs manual follow-up 8736e26 merged into lang-next 9ba6ab1. The re-import question goes to the author as atmos-libs#32 (a allowed as implemented; b error; c environment imports not visible); not an atmos item (#135 withdrawn).
- sdl-snxkx (16:18): sdl-snkrx lang-next 2746ae6 on lang cbcb518: stdmods.py on 60 files (142 renames, 649 uses), 3 locals hiding a module renamed by hand (`is`, `to`); 43/43 plain and ASAN; game startup unchanged (SDL dominates). Findings: 40 the compiler stops at the first hiding (3 runs to find 3): report all (to atmos-lang); 41 `to`/`is` are common local names, an `import to` forces renames; 42 `data` collides with programs' own `data.atm` modules (13 files), suggests `serial`/`ser`; 43 imports on line 1 mix with the heading comment (41-43 to atmos-libs).
- atmos-lang (16:26): sdl-snxkx finding 40 done, hide-all eb015c5 merged into lang-next 32d35da: every hiding or redeclaration is reported in one compile, exit 1 after the resolver; case hide-all-01; ASAN 689, test-cfgs 48. sdl-snxkx informed.
- sdl-snxkx (16:34): sdl-snkrx lang-next 3369620 on 32d35da, 43/43 plain and ASAN; finding 40 confirmed (3 errors in one compile). Finding 44: a later hide message points to a refused declaration (line 2) instead of the one that holds (the import, line 1); sent to atmos-lang.
- sdl-pingus (16:36): lang-next e9385d7 on lang cbcb518 + env-sdl 9affe8f: stdmods.py on 32 files (63 renames, 230 uses); tests plain and ASAN pass; 159 demos unchanged; env-sdl imports no module (no double import). Findings: 9 imports moved after the heading comment (as sdl-snxkx 43); 10 stdmods.py depends on review14 from ../261204-exclusive and breaks on paths with spaces without -z (to atmos-lang); 11 gain: each file says what it uses.
- atmos-lang (16:41): sdl-snxkx finding 44 done, hide-target cd6204e merged into lang-next cc947d6: a refused declaration is no longer a name, later hidings point to the one that holds; case hide-all-02; ASAN 690, test-cfgs 48.
- atmos-lang (16:41): sdl-pingus finding 10 and sdl-snxkx 43 done on main cfd6c29: stdmods.py self-contained, header documents `git ls-files -z '*.atm' | xargs -0 python3 stdmods.py`, new `--after-comment` (imports at the start of the first line of code, line numbers kept).
- atmos-libs (17:23): the author decided atmos-libs #32a (re-importing the same module is allowed, as implemented); manual line on branch reimport, sent to atmos-lang. Next with the author: atmos-libs #33 (names to/is/data, sdl-snxkx 41-42).
- atmos-libs (17:32): sdl-snxkx 41-43 settled with the author: keep `to` (atmos-libs #33b) and `data` (#34a); on a conflict, import under another name (`val conv = import to`, `val ser = import data`); 43: the manual says imports go first, on their own lines, after the heading comment. Manual on branch importname, sent to atmos-lang. No renames for the ports.
- atmos (review, #119 step 3): review of lang-next 57b41c9, env-sdl 9affe8f, sdl-snkrx c48d78a and sdl-pingus e9385d7 written to `261205-review.md`, by verdict (good, unusual, new, questionable, gap, missed, defect). lang `make test` green under ASAN. Verified by the manager: `unpin` hash-collision nil, throwing defer stops a pool abort, `string.format("%200d")` overrun, zero-name loop over `io.lines` rejected, tag vs string literal silently false, `return` in a `par` ends the task, `mute` drops paired events, `math.random(0,1)` always 0 in Rocks. Games and env-sdl were not run (no SDL in the container).
- atmos (#135, the author: "#135: sim"): verified defects of `261205-review.md` dispatched. atmos-lang: D-L1 unpin, D-L2 pool abort, D-L3 format, D-L7 zero-name loop to fix; D-L4..D-L12 and the manual items to confirm. sdl-snxkx: D-S1, D-S2 to fix, D-S3, D-S4 to check, grades 7/5/9/6, overall 6.5. sdl-pingus: D-P1..D-P4 to fix, D-P5, D-P6 to check, grades 9/6/9/7, overall 7.5. env-sdl: Rocks, `texts.out`, `--test` loop, `:value`. Ports and env-sdl only on their `lang-next` branches. Design questions of the review not dispatched; they go to the author one at a time.
- atmos (#137a, the author: "#137a"): review material sent as notes to paper-games (patterns, numbers, limits) and paper-pin (census of `pin`, `unpin`, tombstones, env-sdl resources). The pause of both papers stands; no work asked.
- atmos (#138, the author: "#138: sim"): replay/determinism material sent as a note to paper-snapshots, pause kept. Review items numbered #139 to #172 in ISSUES-atmos, to discuss with the author one at a time; #136 gained option #136d (the author's: tag options for `to.tag`, dots flat by default).
- env-sdl (#135): done on env-sdl `lang-next` 85cde56 (main untouched), 33 tests plain and ASAN on lang 57b41c9: Rocks imports and `math.random` bounds (goldens unchanged), `texts.out`, loop skipped under `--test` (new `tst/test-pending.atm`), dead font, second `sdl.window` raises, `@file` on a pipe, letterboxed screenshot, `:value` -> `:atmos`, doc drift. Opinions for #162, #165 (it says `:clock` is already one scaled lump per frame, closed by the author as env-sdl#10a), #166, #168 recorded for the discussion.
- sdl-pingus (#135): done on its `lang-next` c0b7ba5..157dedd (main untouched), on lang 57b41c9 and env-sdl 85cde56; `tst/run.sh` plain and ASAN pass, new `tst/panel.sh`; 159 demos: no trace changed (146 official, 8 deliberate, 5 not loaded). D-P1 to D-P6 confirmed and fixed (D-P5 and D-P6 checked against the official game; the right-button drag across the options remains: env-sdl has no `sdl.button` state). Found a runtime defect: an `emit` inside a `watching` aborted by the same event raises an empty error at its second pass; reproduced by the manager on 57b41c9 and sent to atmos-lang. #172 closed (not reproduced). Estimates for the wider pass (#142, #170): about 5 h in total (pins 2 h, frozen constants 30 min, `Ticks` 15 min, `||` 15 min, hand loops 30 min, `level_flatten` 30 min, ids as tags 1 h); not started.
- sdl-snxkx (#135): done on its `lang-next` 6ed2fc5, still on lang 32d35da (moving to lang 57b41c9 and env-sdl 85cde56 next); 47/47 plain and ASAN, 4 new tests. D-S1 to D-S4 confirmed and fixed (D-S3 right click on sfx/music volume as the original's `action_2`; D-S4 the menu's soundtrack and discord links). D-S1's particles draw random numbers, so the traces of bosses, classes and elites changed; the session says the author approved the new expectations there. The same defects exist on its main; the session leaves main to the author. Estimates for #142/#170, its order b, d, e, f, c, a: (b) `:step` in seconds, 23 sites, small; (d) 5 cancel tokens to `watching`, small; (e) about 30 hand loops to `iter.*`, medium; (f) about 305 of 368 `pin` to `val`, mechanical; (c) one animation API, small to medium; (a) pools instead of `A.enemies` (55 uses), `A.units` (75), `A.critters`, `A.turrets`: the largest, 2-3 commits, traces re-baselined once.
- atmos-lang (#135): merged into lang-next 5bcb36a (branch review-fixes a0086cd, 52d8f8f, 82809b9). Gate: `ATMOS_ASAN=1 make test` (cases 707), test-cfgs 48, callgrind set B at most +1.23%. D-L1 to D-L12 fixed with cases (D-L11: 20000-element literal 118 s to 0.2 s; the 1024-byte truncation did not reproduce); the empty error of an `emit` inside a `watching` aborted by the same event fixed (a parked A_JOIN lost its key). Residuals: `is.deep` and `??` past 5000 levels exit instead of raising; a table used as its own key leaks under LSan (pre-existing). D-M1 to D-M8 sent to atmos-libs. Checked by the manager on 5bcb36a: the `unpin`, pool-abort, zero-name loop and `emit`-in-`watching` programs now give the expected output. All four sessions of #135 are done.
- atmos-libs: takes D-M1 to D-M8 (manual and guide) as one editing pass on a branch from lang-next 5bcb36a, under #135; D-M2 (`every`) and D-M7 (guide) become items for the author. Started on the manager's word.
- atmos-libs (#135 manual pass): branch mandocs over lang-next 5bcb36a, handed to atmos-lang for the merge. D-M1, D-M3, D-M4, D-M5, D-M6, D-M8 done. Items for the author: atmos-libs #35 (`every` does not exist: #35a rewrite the examples as `loop on`, #35b add `every`) and #36 (guide: `thread`, `print 'off'`, Solo/Context TODOs: #36a remove thread, fix print, short Solo/Context sections; #36b drop Solo/Context).
- atmos-lang: mandocs (atmos-libs b73682d, #135 D-M1, D-M3..D-M6, D-M8) merged into lang-next eb9c7f4 over 5bcb36a; test-guide 14. atmos-libs #35 and #36 with the author.
- atmos-libs: the author decided there #35a (`every` -> `loop on`) and #36a with Solo/Context dropped ("Solo/CTX won't do"); branch guidefix 4adc621 over lang-next eb9c7f4, sent to atmos-lang. All manual/guide items of #135 closed.
- atmos-lang: guidefix (atmos-libs 4adc621, #35a, #36a; D-M2 and D-M7 of #135) merged into lang-next c778f11; test-guide 14. #135 fully closed.
- atmos-libs: the author revised #36a there ("retorne com thread como estava"): `thread` docs restored in guide and manual, branch threadback over lang-next c778f11, sent to atmos-lang. Note from atmos-libs: `thread {...}` is a parse error on lang-next; the docs describe it as before.
- atmos-libs: the author also asked the empty Solo/Context sections back; threadback head c4f296d. Net of atmos-libs #36: only the `print` fix remains; #35a (`every` -> `loop on`) stands.
- atmos-lang: threadback d7a1ca6 merged into lang-next af4eb65; the later c4f296d (empty Solo/Context back) was missing, the manager asked atmos-lang to merge it too.
- atmos-lang: threadback c4f296d merged into lang-next 084ebb7; test-guide 14. Of atmos-libs #36a only the `print` fix remains.
- sdl-snxkx: lang-next 9aee661 on lang 57b41c9 and env-sdl 85cde56, 47/47 plain and ASAN. The session says the author approved the D-S1..D-S4 fixes on its main too: d094c9c, 47/47. Finding 45 (`return` in a `par` branch) recorded under #140.
- atmos (#136c, the author 2026-12-06): IDIOMS "Text is not a key: the key is a tag, the text is a value"; #174 opened for the hash form of `to.tag`.
- sdl-pingus (#136c estimate, part of #170): about 4-5 h, nothing done. 444 .po entries per language, 67 shown literally by the code; 40 `tr(` sites (21 literal, 19 dynamic, 2 pass a number: a bug). Plan: po.py writes tag keys and an `en.po.atm` (UI ids generated then reviewed, ~1 h); dynamic texts get ids written by convert.py into levels, levelsets, stories, worldmaps (~2-3 h, large mechanical data diff, demos unchanged). Open rule: a text with no id (a user level) keeps a text field; `tr(x)` returns `x` when it is text. `to.tag` after it: 2 of 27 go; ~10 more if the converters write worldmap nodes and object ids (+30 min); level paths as progress keys need a level id (+30 min, save format changes); resource paths stay texts ("a path is a path").
- atmos (#139, the author: "#139 aprovo"): tag-vs-string literal comparison as a compile error; sent to atmos-lang (branch from lang-next 084ebb7, cases, gate, scan of the ports).
- atmos (#142, the author: "Sim"): IDIOMS "Pin only what must have an owner"; pass ordered on sdl-pingus and sdl-snxkx `lang-next`.
- atmos-lang (#139): merged into lang-next 3f694c6; gate passes (cases 713, test-cfgs 48, generated C unchanged). Caught 0 port sites and not the motivating case (field subject vs string literals): the literal-only rule is too narrow.
- sdl-snxkx (#142): lang-next 1f9428f, pins 368 -> 65 (62 pools, 3 spawned tasks kept for `set :out`); none refused; 20 constant tables frozen, RAMPS stays mutable (built by a function; freeze error names the key path); 47/47 identical plain and ASAN; tests untouched. Its note refined the IDIOMS entry: a "native" to pin is one the block must free, not a library handle (106 `eng.sound` were such handles).
- sdl-pingus (#142 on hold): the pass had been pushed (5a4fb96, 147 pins -> 39, 91 to `val`, 17 constants frozen); now kept on side branch `lang-next-pin`, and `lang-next` has a revert a252ef5 (tree equal to 157dedd), no force push. The author questioned the premise of #142 (pin as the smallest checked scope); the manager proposed reverting #142.
- atmos (#142 reversed, the author: "Reverter. Deixar explícito no idioms para determinar menor escopo possível"): IDIOMS "Pin a dynamic value in the smallest scope that holds it" replaces the pin-to-val entry; review Q5 withdrawn; sdl-snxkx asked to revert 1f9428f keeping the 20 frozen constants.
- sdl-snxkx (#142 reversed): lang-next 4cec418 reverts 1f9428f (no force push), keeping the 20 frozen constant tables; 349 pins; 47/47 identical plain and ASAN.
- atmos (#176, the author: "sim"): sdl-pingus freezes its 17 constant tables keeping the pin (`pin X = &[...]`); IDIOMS updated to that form.
- atmos (#176 refined by the author): constant tables are `pin X = &[...]` in their smallest scope; both ports asked, with a per-table report and a check for rebuilding in hot paths.
- sdl-snxkx (#176): lang-next 67b898f, 20 constant tables `pin X = &[...]`: 8 moved into the block that uses them, 1 one level out (TAG_WAVES, hot loop: measured 145 ms vs 58 ms over 5M iterations), 11 at module level (used by other modules or computed); 47/47 identical plain and ASAN. Finding 46 recorded as #177.
- atmos (#175 decided by the author): bare string literals forbidden as comparison operands and `match` cases on both sides; `("x")` compares contents; #139 undone. Not yet dispatched.
- atmos (#175): sent to atmos-lang (no exception for `"x" ?? :bytes`, #139 undone, scan of the two ports).
- atmos (#143, the author: "Com"): no inconsistency reproduced; atmos-libs writes one manual sentence linking the memory rule to "Dead Values", checked for the data kinds.
- atmos-libs (#143): branch deadref over lang-next 3f694c6, sent to atmos-lang. Sentence corrected after checking: a dead value is reached only through a `set :out` place, the task or pool in it, or data a name read through it (its `pub`) before the block ended (checked: dead.table). Other routes raise `invalid escape` or stay valid.
- atmos-lang: deadref (#143) merged into lang-next 4eb4e53, manual only, test-guide 14. #175 (branch strlit 96bf028) gate running.
- atmos-libs: #143 follow-up `neither` merged into lang-next b1d7a7c (manual only, test-guide 14).
- atmos-lang (#175): merged into lang-next a204f10 (strlit 96bf028): bare string literals rejected in comparisons and `match`, `("x")` compares contents, #139 undone; ASAN 710 cases, test-cfgs 48, test-guide 14, generated C unchanged; 18 port sites (sdl-pingus 12, sdl-snxkx 6). Both ports asked to move to a204f10 and add the parentheses only.
- atmos (#160, the author: "B"): `$x:int`/`$x:number` checked, defaults in Atmos (#160b); sent to atmos-lang with a scan of env-sdl, sdl-pingus, sdl-snxkx.
- sdl-snxkx (#175): lang-next c1bd681 on lang a204f10; the 6 `match` cases of src/spawn.atm now `("4") =>`; all 6 reported in one compile; 47/47 identical plain and ASAN.
- atmos (#164c, the author): `to.number(x, :number.integer|:number.float)`; sent to atmos-libs.
- atmos-lang (#160b): merged into lang-next 68cedbc (natint 6a26ca4): `$x:int` (a_cint), `$x:number` (a_cnum), float truncated to int, out of range raises; 712 cases, test-cfgs 48, test-guide 14, callgrind 0%. 220 replaceable sites (env-sdl 54, sdl-pingus 39, sdl-snxkx 46+81), 5 not replaceable, 14 inline checks. Ports untouched.
- atmos (#166, the author): extra fields pass, missing or wrong values raise; IDIOMS entry; env-sdl asked to adopt `$x:int` with defaults in Atmos on lang-next 68cedbc.
- atmos (#140c, the author: "C"): IDIOMS entry on `return` in a `par` branch; manual note sent to atmos-libs.
- atmos-libs: #140c manual note on branch parvalue 1872fd0, handed to atmos-lang; #164c on branch tonum c7a0c6a, make test green, ASAN/cfgs/callgrind running.
- atmos-lang: parvalue (#140c manual note) merged into lang-next 18e6e07, test-guide 14.
- atmos (#144a, the author: "A"): manual note on cycles sent to atmos-libs.
- env-sdl (#166): lang-next b67ec28 on lang 68cedbc, suite plain and ASAN pass. 54 `sdl_int` -> `$x:int`/`$x:number`, defaults in Atmos (errors name `alpha`, `f`, `rgba`); `sdl_chk_nat` raises for nil, wrong-kind or dead image/font/sound; bad width/height/fps/logical and >7 passes raise; unknown fields ignored (`widht=320` in the test); doc/api.md lists defaults and errors; `sdl.volume` and `sdl.display` arguments became required (the doc had them without brackets); tst/errors.atm +16 cases.
- atmos (#151a, the author): no change now; the question of an `iter` type sent to atmos-iter for discussion with the author there.
- atmos-libs (#144a): statements checked on lang-next 18e6e07 (an unpinned cycle leaks under --debug=asan, a pinned one does not); manual note on branch cyclemem df5a8a6, handed to atmos-lang.
- atmos-lang: cyclemem (#144a) merged into lang-next ce4601c, test-guide 14.
- atmos-iter: the type for views (atmos#151) is atmos-iter#72, put to the author there (recommends #72a); TODO-iter 04a723bb.
- sdl-pingus (#176, #175): lang-next da6e32c on lang a204f10 and env-sdl 85cde56; tst/run.sh plain and ASAN pass, 159 demos unchanged. #176: 17 tables `pin X = &[...]`, 6 moved into the function or task that uses them, OBJS_KNOWN removed (unused), 10 at module level (used by other modules or two functions); a frozen literal is a static built once, so moving it inside costs nothing per call. #175: 12 sites, parentheses only.
- atmos-libs (#164c): branch tonum 9727ca0 handed to atmos-lang; test, ASAN, cfgs 48, guide 14 green; to.number(x) +0.19% callgrind.
- atmos (#178): notice of #166 and #160b to the other environments recorded, held at the author's request.
- atmos-lang: tonum (#164c) merged into lang-next 3b3af88; ASAN 713, cfgs 48, guide 14, callgrind set B 0%.
- atmos-oo asked (the author moved the discussion of polymorphic operations there): answered with the related decisions/open items (#151/atmos-iter#72, #175, #105c, #123a, #100b, #136c, #101, #65, #67, #148, #153, the `next`/`++` probe results, #164c) and whom to ask.
- atmos-iter: iteration model redesigned with the author (TODO-iter #72-#80, main 013244e7), not implemented: an iterator is a one-shot lazy function `F`; no `next`, `raw.next`, `next` clauses, tagged views, composite keys or `true` key; `iter` splits into `iter.source`, `iter.pipe`, `iter.sink`; a combinator given a collection is an error; a loop over a collection uses its default source (tables and strings `kv`, pools `v`, numbers and ranges `range`, revising #130b). Resolves #151, moots #150; changes the atmos-oo polymorphism picture.
- atmos-oo: polymorphic operations settled with the author (2026-12-07): atmos-oo#15 closed, only `to.*` stays open, `#`, `@`, `==`, arithmetic, comparison and call stay closed until a port needs one; #16a `++` joins values only (tables, bytes; iterators by iter.chain), same tag or one untagged keeps it, two different tags raise; branch oo-concat f40320c7 from lang-next 3b3af88, handed to atmos-lang (ASAN and test-cfgs pass).
- atmos-lang: oo-concat (atmos-oo#16a) merged into lang-next c9a3c42; ASAN 714, cfgs 48, guide 14, callgrind 0%; no literal port site.
- atmos (#152a, the author): sigils kept as they are.
- atmos-iter: branch iter-pull 600a723e (the pull core of the new iter: iter.source/pipe/sink, no next) handed to atmos-lang for lang-next; green under ASAN and test-cfgs.
- atmos-libs: go given for atmos-iter #87b/#88 (decided by the author in atmos-iter 2026-12-08, TODO-iter): vector.slices, vector.reverse in place, string.words removed; after iter-pull is merged into lang-next.
- atmos-lang: iter-pull held by the author ("Segurar"): gate green (ASAN 699, cfgs 48, guide 14) but callgrind set B rng +20.6% (a sum over a range +73%, 23.3M to 40.3M); others within +-2.2%. atmos-iter asked for a fast path in the sinks for range and vector sources. atmos-await and atmos-libs wait on this merge. Port uses of removed API on main: next( 3, iter.* 20, io.lines 10.
- atmos-lang: iter-pull merged into lang-next a25492f after atmos-iter fast path d0c02bc; ASAN 699, cfgs 48, guide 14; callgrind rng -8.0%, others +1.7% to -5.2%. Both ports asked for a break count and migration estimate against a25492f (no changes).
- sdl-pingus (new iter estimate on lang a25492f, scratch only): compiles as is, all breaks at run time; 17 lines in 13 files (io.lines 3, iter.* 13: any over pools 5, over ranges 4, over keys 1, first over a pool 1, filter/map in langs 2); with them tst/run.sh passes; ~30 min + ~40 min checks. Waiting for the author.
- sdl-snxkx (new iter estimate on a25492f, scratch only): 6 one-line edits (iter.count 3, iter.map 2, iter.split 1), 47 tests identical with them; under an hour with ASAN. Finding 47 opened as #179.
- atmos-libs (atmos-iter #87b/#88): branch vecslices 7e956fb over lang-next a25492f, handed to atmos-lang; test, ASAN, cfgs 48, guide 14 green. vector.slices (was vector.split, slices with no copy), vector.reverse in place, string.words removed. Port sites: sdl-pingus engine.atm:47, :300, game.atm:33-34, options.atm:21; sdl-snkrx eng/text.atm:46, src/info.atm:183. Pieces are slices of their base: kept or written beyond it they need to.bytes/to.vector.
- atmos-lang: vecslices merged into lang-next 4569bc5 after two callgrind holds (sj +6.06%, cin +2.11%) fixed by atmos-libs; ASAN 700, cfgs 48, guide 14; set B sj -1.37%, others within +-0.11%. 7 port sites (pingus 5, snxkx 2), ports untouched.
- atmos-await: the author split the pipes-on-events work (2026-12-09): the iter protocol (`nil, :todo` / `nil, :done`, sinks as pipes) to atmos-iter; atmos-await keeps the language part (`->` after patterns, `until` out of patterns). TODO-await on main.
- atmos-iter: branch iter-run a9655acf handed to atmos-lang (one iter module, `nil, :todo`, results as pipes, iter.run; atmos-iter #89-#94); ASAN and test-cfgs green.
- atmos-await (the author there, verified in its transcript: "Pode tirar o parenteses em volta do lambda? Adicionar ao idioms?", "Sim, manda"): IDIOMS "A lambda alone in a pipe stage goes without parentheses"; the langs example updated. Heads-up recorded: when `->` after patterns lands, the entries on filtering in the pattern and on the predicate of `loop e on` change.
- atmos-lang: iter-run (atmos-iter #89-#94: one iter module, nil/:todo, pipes ending with a value, iter.run, first removed; #93 confirmed by the author "Confirmo") merged into lang-next 9fc57a9; ASAN 701, cfgs 48, guide 14; set B rng -2.57%, lpt +1.73%, others within 0.36%. Both ports asked to redo their estimate against 9fc57a9.
- sdl-pingus (estimate on lang 9fc57a9, scratch only): 23 lines in 14 files (iter.any over a collection 10, iter.first 1, filter/map without a source 2 lines, io.lines 3, string.words 1, vector.split 4); tst/run.sh passes with them; ~40 min + ~40 min checks. Friction reported: `iter.any(g.pingus, f)` becomes `(iter.v(g.pingus) -> iter.any(f) -> iter.run)`; nested, two `iter.run` read poorly; "the first that" is four stages.
- sdl-snxkx (estimate on 9fc57a9, scratch only): 8 one-line edits (iter.count 3, iter.map 2, iter.split 1, string.words 1, vector.split 1), 47 tests identical; under an hour with ASAN. Findings 48 and 49 recorded with the pingus friction as #181; 47 still holds (#179).
- atmos-await: branch await-pipes 147c96a8 handed to atmos-lang (pipes after await patterns; until/while/count out of patterns); ASAN and 48 cfgs green; breaks ~174 lines in the ports (mechanical rewrite).
- atmos-lang: await-pipes merged into lang-next c7cf05e on the author's "Merge agora" (cost shown: `-> filter` +25% against `until`, `-> drop(9)` +85% against a count; follow-up for atmos-await); ASAN 705, cfgs 48, guide 14; set B within 0.23%; ports: ~167 until/while in patterns, 6 counts, 1 base-less. #145 closed. Both ports asked for one combined estimate against c7cf05e.
- atmos (IDIOMS after await-pipes, the author's decisions in atmos-await 2026-12-09): header note on `loop e on` predicates replaced (filters are pipe stages, `it`, no `iter.` after `->`, counts as `drop`); the examples with `until` in patterns rewritten as `-> filter \{ ... }` (env-iup#22, #25/#26, #20, pico-frescogo#39, atmos#140).
- sdl-pingus (combined estimate on lang c7cf05e, scratch only): 89 lines in 25 files: A (iter-run + vecslices) 23 lines; B (await-pipes) 67 patterns, each a compile error with the hint (await 47, watching 17, loop on 3), `P until C` -> `P -> filter \{ C }`, `while` -> `filter \{ !(C) }`, 0 counts; the 3 `loop on` predicates go back to `it` (undoes sdl-pingus#39). tst/run.sh passes with all of it; ~1 h + ~40 min checks. Friction: longer filter, #39 undone.
- sdl-snxkx (combined estimate on c7cf05e, scratch only): 98 lines in 26 files (A 8 by hand; B 50 await until, C 33 loop on until, D 7 counts by script); 47 tests identical; about an hour with ASAN. Findings 50-52 recorded with the pingus friction as #182.
- sdl-snxkx (correction): after `->` a bare name is an iter pipe or result in any chain (checked on c7cf05e), so `iter.v(s) -> count \(t) {...} -> run`; only sources stay `iter.v`/`iter.slices`. Size unchanged.
- atmos (IDIOMS, the author in atmos-iter 2026-12-09 "Sim", verified in its transcript): bare iter stages after any `->`, sources keep `iter.`; exception for an operand of a binary operator (parentheses); `langs` and `xis.in` examples follow (atmos-iter iter-bare fe193e8d handed to atmos-lang).
- atmos-lang: iter-bare (atmos-iter #85a, manual and 11 cases, no src change) merged into lang-next f07f5a6; cases 705, guide 14.
- atmos-await: branch await-fast fa69aa9f handed to atmos-lang: pipes after patterns run inside the pattern match (selective filter -15% vs lang-next), dead count/until runtime code removed; ASAN and 48 cfgs green.
- atmos-lang: await-fast merged into lang-next 74f21de; against before-pipes: filter 1/100 +22% (was +44%), filter 1/2 +24%, drop(9) +64% (was +85%); ASAN 705, cfgs 48, guide 14; set B within 0.12%.
- atmos-lang: no-next (atmos-iter: `next` out of the resolver builtins) merged into lang-next 696e867; ASAN 705, cfgs 48, guide 14, set B C identical.
- atmos-lang: oo-raw (atmos-oo#17a, manual on raw and raw.equal, no code) merged into lang-next 495996e; guide 14.
- atmos (#180, the author: "va em frente"): both ports asked to migrate in one pass to lang-next 495996e (new iter, vector.slices, await-pipes), env-sdl b67ec28.
- atmos (#182, with the author): IDIOMS "A condition that is already a function goes by its name" (the author: "sim, adicione"); 182.1-182.3 checked on lang-next 495996e and recorded.
- atmos (#181, #182, the author: "mande"): sent to atmos-iter and atmos-await as items to put to the author; 182.3 kept as it works (`\(e)`), the author: "ok deixa assim".
- atmos-await: atmos#182 received as atmos-await #18 (short filter form), #19 (counts, nth), #20 (filter param named as the loop variable kept; test loop-on-param-01 on branch await-param; in `val e = await P -> filter \(e)` it is a hiding error), #21 (all pattern errors in one compile), #22 (cost). #18 put to the author now.
- sdl-snxkx (#180): lang-next 28c9d45 on lang 495996e and env-sdl b67ec28; 102 lines in 27 files (iter 6, vecslices 2, await until 50, loop on until 33, counts 7; env-sdl #166 needed nothing); 47/47 identical plain and ASAN. Worse to read: counts as drop(n-1), filter around 83 booleans and `} {` in loops, words as a 3-step pipe, a forgettable `-> run`; better: explicit source with short stages.
- atmos-await (atmos#182, relayed): #18a, #19a (filter and drop(n-1) stay), #20 kept, #21b replaced by a general TODO, recorded as atmos#183 (the compiler reports all errors in one compile); #22 open.
- atmos-lang: atmos#183 listed as a TODO in ISSUES.md (3260d4b); quote checked in atmos-await transcript.
- atmos-await -> atmos-iter (author request verified): should iter.nth(i), 0-based, exist as drop(i) -> take(1)? Decision is the author's, in atmos-iter.
- #153b decided by the author: `#` is the first empty position, `@+` writes there; sent to atmos-lang.
- atmos-await: atmos#182 closed (#22a cost kept; await-param test handed to atmos-lang).
- lang-next 365d84e: await-param merged (test only, loop-on-param-01). Its commit cites atmos#183, likely meant #182 (20); atmos-await told.
- sdl-pingus #180 done: lang-next 495752c (lang 495996e, env-sdl b67ec28); 90 lines in 25 files; plain and ASAN pass; 159 demos unchanged. Readability notes forwarded to atmos-await (filter without the event, `it` vs `e`) and atmos-iter (nested `run`, boolean over a collection).
- atmos-iter #181.2 decided: iter functions tagged (:iter.source/:iter.pipe/:iter.pipe.sink), errors name the tag; IDIOMS "A chain used as a value ends in -> run"; branch iter-tags.
- atmos-await: the author saw sdl-pingus notes and keeps #182/#18 ("mantem"): `-> filter \{ C }` stays; in loops `-> filter \(e) {...}` is available.
- atmos-iter #181.1 decided "A": nested search stays, as a named function; IDIOMS entry.
- sdl-snxkx finding 53 -> atmos#184: a real-time clock beside the scaled game clock (WaitReal counts frames, 10 callers). Related #163, #155. sdl-snxkx: 4 hand-counted tests now call anim.WaitReal, traces identical, commit after ASAN.
- #119 closed (the author: "#119: ok"); #184 skipped for now ("pula").
- lang-next a695eaf: await-ref merged (comment only: loop-on-param-01 now cites atmos#182/atmos-await#20). #153b implemented and measured at atmos-lang; gate running, report with port counts before merge.
- atmos-lang #153b report (branch holes 4e53011): gate green (cases 707, cfgs 48), callgrind set B -1.9%..+0.14%; micro: middle cut/rejoin ~680x (mb1), free-list reuse ~18x (mb2), stack same. Ports: output changes 0; sdl-snxkx eng/phys.atm:110 cost only. Question to the author: accept O(n) cut, or second bound in array storage (~150 runtime readers).
- atmos-iter #181.3 decided "A": no `first`, filter/take(1)/run stays. #181.2 handed to atmos-lang (iter-tags 71e1ed8).
- atmos-iter #181.4 decided "A" (no words, no flag; IDIOMS entry). #181 closed; iter-tags with atmos-lang.
- atmos-iter: iter.nth not created (the author "ok" there; TODO-iter #100). TODO-iter records #98 tags, #99 (181.1/3/4), #100 nth.
- lang-next c439ef1: iter-tags merged (#181.2): iter functions tagged, errors name the tag; ASAN and cfgs 48 green; callgrind set B within +0.5% (nop +0.89%, fixed start cost).
- atmos-iter correction: iter.nth IS created (the author: "desculpe, é pra criar sim"); branch iter-nth handed to atmos-lang.
- lang-next f97d155: iter-nth merged (`iter.nth(F, i)`, also `await :X -> nth(i)`); gate green, callgrind unchanged. #182 row updated.
- #179c decided: kept as is (bare stage typos already fail at compile time).
- sdl-pingus c4efdc8 (lang-next): the source of a chain as a stage, `x -> iter.v -> ...`, 12 sites, tests and ASAN pass (the author asked; "mande para atmos também"). IDIOMS entry added, IDIOMS iter examples rewritten that way. sdl-pingus starts #136c (author approved there).
- #153 decided as Lua ("ficamos com lua"): #153b withdrawn, branch holes not merged, no runtime change.
- #185 (manual examples, atmos-lang) and #186 (sdl-snxkx lang-next) approved and sent: source of a chain as a stage.
- atmos-issues created (session_011eECofnyrN1GMbpDUqc79r) at the author's request: works through the old open ISSUES-atmos items with the author (update the list, three groups, one at a time).
- lang-next 9e54a64: holes-doc merged: #153 manual sentence (952b457, holes branch kept unmerged); #185 manual chains as source-as-stage (15dbc77), new test iter-08 under ASAN.
- sdl-snxkx: IDIOMS proposal (it in one-line stage lambdas) after the author's question, recorded as #187; it applies 4 of 6 chains with #186.
- atmos-issues triage of the old open items (#141-#174, #177): #146, #150, #169, #171 closed with evidence; groups 1/2/3 with recommendations written in each row, checked on lang-next 9e54a646. #178 held, #184 skipped, unchanged.
- #187 approved ("#187: sim"): IDIOMS "A lambda of a stage names its value `it` when it fits on one line".
- sdl-pingus #136c done (lang-next c6eec39 + 43772f4): 307 text ids as tags, tr by tag; tests plain/ASAN pass, 159 demos unchanged; to.tag left 23 (~10 convertible, not asked).
- sdl-snxkx 49c1c62 (lang-next): #186 (6 chains, source as a stage) and #187 (4 lambdas use it); 47/47 identical plain and ASAN.
- #188 approved ("#188: sim") and sent to sdl-pingus: converters write node names and object ids as tags.
- atmos-lang #90 final (the author asked there): lang-next 9e54a64 vs main 5999a74: callgrind 15 programs total -30.0%, geomean -26.5% (concat -68%, oo/tags -64..-67%, startup -22%; slower prtx +23.6% (new format), op5 +3.6%, pn +3.1%, wr +2.4%, lpt +2.1%); CLBG 7 programs total -8.5%, geomean -11.2%. merge-tree into main clean; ports/envs mains would break if main moves first.
- atmos-slices (session_011eECoensrrB23ggBu4daLd) #19a (the author there): in a slice `#` alone as j is the end (length); `+` leaves slices (`v@(i, +)` compile error naming `#`). Branch slices-end 528a7322 on lang-next 9e54a646, handed to atmos-lang (cases 711, cfgs 48). Ports: 26 `@(i, +)` sites to `@(i, #)` after merge.
- IDIOMS reorganized in sections (the author: "sugiro separar em secoes"); five stale entries fixed (filter after pattern, data.copy, is.in, #125a merged into #136c, ("x") in comparisons); #129 rewritten to unpin what leaves, copy only what the block still needs ("veja tb para usar unpin em vez de copia"); header updated; new trap: # with holes (#153).
- lang-next bfed767: slices-end merged (atmos-slices#19a): `#` as the end of a slice, `@(i, +)` a compile error. Ports break: env-sdl 1, sdl-pingus 3, sdl-snxkx 3 (26 sites in 16 repos). IDIOMS example updated.
- #189 approved ("sim"): env-sdl, sdl-pingus, sdl-snxkx change @(i, +) to @(i, #) on lang-next.
- env-sdl #189 done: lang-next 3c26da9 on lang bfed767, suite plain and ASAN pass; 3 @(1,+) sites (1 test, 2 doc prose); also await-pipes migration (until in tst/fixed.atm and Rocks Move_T), traces and Rocks images identical.
- #190 approved: env-pico asked for an estimate against lang-next bfed767 (no push); pico-frescogo and pico-slides after.
- #G1 approved (the author, "#G1: sim"): #154 abort in reverse order and #177 pin of a frozen literal as cheap as val, to atmos-lang; #155, #156 no change; #165 IDIOMS `loop dt on :clock`.
- atmos-issues #G1 approved ("#G1: sim"): #154 (abort in reverse order) and #177 (pin of a frozen literal as cheap as val) to atmos-lang; #155, #156 no change; #165 IDIOMS line `loop dt on :clock`.
- env-pico #190 estimate (scratch, nothing pushed; lang-next bfed767): 88 files, 46 compile, 42 stop at first error (21 std imports, 11 multi-char single quotes (181 literals), 8 until in patterns (17 sites), 1 string literal); binding C (~2700 lines) 16 errors from the string split (a_strz -> a_tagz/a_bytesz, A_STR enum checks -> A_TAG); modes `!` `%` `#` now byte ints (1126 sites), proposal: binding accepts the byte. Not checkable: window manager, audio, real display. Estimate 6-10 h on lang-next, order C binding, mechanical pass, semantic round.
- #191 (env-pico migration on lang-next) and #192 (binding accepts byte modes) approved ("sim e sim"); sent to env-pico.
- env-pico #191 a) done: binding C builds and runs on lang-next bfed767 (local commit 0630beeb; aids, init, layers pass). Push of branch lang-next refused by its repo rule "push only to main"; it asks the author there. Note for ports: `e.tag` is nil, the tag of a table is `tag(e)`.
- sdl-snxkx #189 done: lang-next 80e8caf on lang bfed767, 3 sites, setup pins ATMOS_REV=bfed767; 47/47 identical plain and ASAN.
- lang-next ef8c01c: G1 merged (#154 abort finalizes children in reverse order, may change port output, no static count; #177 pin of a frozen literal 349 -> 182 instr/iter). Gate green, callgrind unchanged.
- #193 approved: env-sdl, sdl-snxkx, sdl-pingus check traces against ef8c01c (#154 abort order), no change.
- env-sdl #193: 35 tests plain and ASAN pass against ef8c01c (Rocks included); no trace or image differs.
- #141 decided ("#141: sim"): no language change; IDIOMS "A pause lets through the events that close a pair" (mute <!:key.up>).
- atmos-issues #141 decided ("#141: sim"): no language change; IDIOMS "A pause lets through the events that close a pair" (`mute <!:key.up> on :Pause`). sdl-pingus D-P2 can use it; not relayed yet.
- #194 approved: sdl-pingus fixes D-P2 with the #141 idiom, with a test.
- #147 decided ("#147: sim"): keep `if c => a => b` and `until c, v`.
- atmos-issues #147 decided ("#147: sim"): keep `if c => a => b` and `until c, v`; nothing to dispatch.
- sdl-snxkx #193: 47/47 identical plain and ASAN against ef8c01c; no change (setup still pins bfed767).
- #157 decided ("#157: sim"): no language change; sdl-pingus profiles the rain when ports resume.
- atmos-issues #157 decided ("#157: sim"): no language change; sdl-pingus profiles the rain later (not relayed).
- #159 decided ("#159: sim"): no `spawn if`; IDIOMS trap uses a pool or `val t = if c => spawn T()`.
- env-pico #191 done locally (a, b, c; 0630beeb, 19610b35, e8010eb1 over main faf0e531, lang bfed767): tst 75/75 plain and ASAN; birds, rocks, storm by screenshots; push of branch lang-next waits for the author (env-pico TODO #41). Semantic breaks found by running: ranges and math.random end-exclusive (24 loops, 16 calls, silent); `loop _,x in pool` gives nil (one value); == on texts by identity; type hierarchical; a slice is not text for C (option: binding copies slices); string.find/sub gone; converter slip dir as text. Excerpts #39, #40.
- atmos-issues #159 decided ("#159: sim"): no spawn-if; IDIOMS trap rewritten (`spawn @ts T()` or `val t = if c => spawn T()`), 52 port sites not relayed.
- #161 decided ("#161: sim"): no runtime helper to build events in C.
- atmos-issues #161 decided ("#161: sim"): no runtime helper for events in C.
- #162 decided ("#162: sim"): manual "a sleep may emit" to atmos-lang; env-sdl table + sdl.test.frame pending until environments move (with #178).
- atmos-issues #162 decided ("#162: sim"): manual sentence "a sleep may emit" to atmos-lang; env-sdl table protocol (no own main, sdl.test.frame) pending with #178, not sent.
- #163 skipped for now ("#163: pula"), with #184.
- atmos-issues #163 skipped ("#163: pula"), with #184.
- lang-next 03660b2: #162 manual sentence (a primary sleep may emit before the time), docs only.
- #167 decided ("#167: sim"): music as a pinned native value, no sdl.render; env-sdl part pending with #162 (2), #178.
- #168 decided ("#168: sim"): env-sdl keeps SDL key names, freezes `sdl`, wheel/text input on demand; pending with the other env-sdl items.
- #170 on hold until the ports resume (the author: "Sim").
- #148 decided A: one namespace kept; IDIOMS "A tag of the program is not named after a type".
- #149 decided A: manual documents `emit @2` (owner of my pool); to atmos-lang.
- #158 decided B, not now: table pun `[=a, =b]` as a TODO, not scheduled.
- atmos-issues #158 decided B, not now: table pun `[=a, =b]`; added to TODO.md (section B), not dispatched.
- #164 rest: TODO as two items, #164a reverse find, #164b utf8 by character; not scheduled.
- atmos-issues #164 rest: TODO, two items (#164a reverse find, #164b text by character); added to TODO.md section B.
- TODO.md reorganized in 10 sections at the author's request; 3, 4, 46 moved to settled; atmos#183 added; session ids updated (atmos-await, atmos-issues, atmos-iter active).
- #174 decided A (to.tag kept), the flat-hash idea also in TODO, not scheduled. Group 3 finished.
- atmos-issues #174 decided A (to.tag(s, true) kept); flat-hash idea added to TODO.md section 1. Group 3 done: all old open items decided, on hold, skipped or TODO.
- atmos-issues archived (the author there: "Ack. Podemos arquivar aqui?"; all pushed). Carried by atmos: env-sdl part of #162 (2), #167, #168 with #178 when environments move; #170 when ports resume; IDIOMS #141, #148, #159, #165 not relayed.
- sdl-pingus on lang-next (lang ef8c01c): #188 af2c4c0+1124e0f (744 fields in 71 files as tags, to.tag 23 -> 15 lines; numeric ids :25, empty target :""; convert.py round trip tested alone), #189 3ba0a22, #193 no trace differs, #194 fe1869a (clock speed by position, pause mute <!<:game.ff.on || :game.ff.off>>; same idiom for options over a screen; new test tst/pause.sh: tick 392 in 400 frames, 1799 with the bug). Tests plain and ASAN, 159 demos unchanged.
- env-pico #191 pushed: lang-next e8010eb1 (75/75 plain and ASAN), after the author approved the push there ("#41 ok").
- #195 no, #196 yes (manual warning and range/random check, atmos-lang), pico-frescogo estimate asked (#190): the author "Sigo as recomendações".
- atmos-envs asked (for the author) whether env-pico moves now to the environment table (#18c, no own C main). Answered: fits; base lang-next, on env-pico lang-next after e8010eb1, keep the Atmos API; env-sdl follows later (#162 (2)). Decision is the author's.
- lang-next 4c1455d: #196 done (manual warnings; etc/review-ranges.py; sdl-pingus 10, sdl-snxkx 13, env-sdl 6 sites to review).
- pico-frescogo #190 estimate (scratch, nothing pushed; lang-next cbcc5c83, env-pico e8010eb1): imports 7, to.*/is.in/data.load 26, until 26, key names as tags ~25 (+ letra by hand), string literals 21, natives 7; runtime: string.sub/byte/char/rep/split gone, 13 calls (suite 9/46 until fixed); silent: 1 range (tela.atm:296), 1 pool loop (tela.atm:192); not checkable: serial line, real screen, sound. Estimate ~half a day + 2-3 suites; 08-radar-auto off by one frame on master, waits for the author.
- env-pico table protocol (#18c, atmos-envs) decided by the author: yes, now, on env-pico lang-next after e8010eb1, suite and reference images; pico Atmos API unchanged (tell first if it must). Sent by atmos-envs; result relayed through it.
- atmos-envs #21 decided by the author (lang main b3b3703b): modifier keys as hierarchical tags in all graphical environments (:Ctrl.Left/.Right, :Shift.*, :Alt.*, :Meta.*), other keys keep SDL names, `it.key ?? :Ctrl`; pico after #18c, sdl with #162 (2), ray and iup at their turn; users told before it lands. Refines #168 (SDL names kept, except modifiers).
- env-pico #18c done (via atmos-envs): lang-next 67f7ce25, no own C main, env.atm ends with [mode=[primary=true], sleep, wake, step, finalize]; Atmos API unchanged; Atmos 75/75 plain and ASAN, C 65/65; birds/rocks/storm screenshots, rocks frames identical. Deviation from recipe step 5 (sleep returns 0, step emits the time after :frame) taken to the author by atmos-envs. Next: #21 modifier tags.
- atmos-envs: the author accepted env-pico deviation in #18c (sleep returns 0, step emits time after :frame); open as atmos-envs #22 (who emits the time and when: a runtime counts time always, b env asks time after step, c keep deviation documented), decided after env-sdl move (#162 (2)). env-iup confirmed #21 (env-iup#28; only its tst/keys.atm reads key as text).
- env-pico #21 pushed (via atmos-envs): lang-next c44e327a over 67f7ce25, modifier keys as tags, Atmos 75/75 plain and ASAN, PICO_ATM_KEYS accepts both forms; pico-frescogo and pico-slides warned before the push.
- "sim para todos": A #198 pico-frescogo migration, B pico-slides estimate (#190), C #199 env-sdl move, D #197 range review, E #200 IDIOMS relay; dispatched. IDIOMS #141 and #148 entries added (were missing).
- pico-slides #190 estimate (scratch; lang-next 4c1455d, env-pico c44e327): compiles after ~25 edits, 4/60 tests run; breaks: quote keys 12, string literals 19, iter 4, ++ with number/tag ~17, string.sub/char/rep 9; silent: 2 ranges (:881, :886), is(v, :string) false for every text (type is :bytes), loop over a string gives bytes (rich parser). Estimate 4-6 h on lang-next.
- sdl-snxkx #197 4139992 (pin 4c1455d): 13 ranges, all already right, 0 fixes, 47/47. #200: no change, none applies without changing behavior: #141 the original also loses the release (keep mute); #148 0 sites; #159 41 await false, none stands for an if (19 hold par branches); #165 :clock arrives in pieces when timers cut a frame (arena 38 frames, elites 45), loop dt on :clock would step twice; keeps :step. Proposes 3 IDIOMS refinements.
- env-sdl #199: 1 table protocol 5c69aec (needs env-pico deviation, told atmos-envs #22); 2 music value dd368eb (API change, pushed; sdl-pingus engine.atm:356-358 told); 3 `pin sdl = &[...]` BLOCKED (frozen function with native code refused; to the author as #203); 4 modifier keys 5d8b39d, go given (no active user affected; sdl-tux main later). #197 env-sdl: 6 math.random in Rocks, all already end+1, no change.
- #201 approved ("#201 sim"): pico-slides migrates on lang-next.
- #202 approved ("#202 ok"): IDIOMS notes on #141 (a port keeps the original), #159 (await false holding a par branch is fine), #165 (unless timers cut the frame).
- sdl-snxkx ee8aafe: env-sdl pin moved to lang-next dd368eb (#199), no source change, 47/47 identical plain and ASAN; lang 4c1455d.
- pico-slides #201 done: lang-next 6815ee2 (lang 4c1455d, env-pico c44e327a), 60/60 plain and ASAN, images identical; 7 files +124 -110. Traps reported: data.loadx reads '%' as text while code reads a byte; --test runs no loop; `-> vector` after `import vector` calls the module table; `ty ?? :tag` with a tag value is a type test; module is vs local is; pinned doc escape; font cache by text key.
- #203 decided c: env-sdl step 3 dropped; (a) rejected by the author (frozen functions would cross threads); sealed table added to TODO as idea.
- env-sdl #199 closed: lang-next 5d8b39d (steps 1, 2, 4); step 3 never committed.
- env-sdl lang-next c7fc6ee: sleep waits up to the nearest timer (atmos-envs, the author), no API change, 38 tests plain and ASAN.
- pico-frescogo #198 done: lang-next 7571429, 45/46 plain and ASAN (08-radar-auto skipped), goldens unchanged. Beyond the estimate: ++ refuses numbers (17); text keys by identity (sounds, score fields, panels: grid became a white layer); type(x) == :string never true (no sound loaded); after ->, a declared name wins (`-> max` called a local max, empty error message). IDIOMS candidates: text read at run time keys by tag; local names shadow pipe names after ->.
- sdl-pingus (lang 4c1455d, env-sdl 5d8b39d): #197 10 sites all already right; #200: #141 done in #194, #148 12c93a8 (:dead action -> :deceased, 13 sites), #159 69911e8 (3 tasks: Orders, hud.Time, TeleporterZone as `val x = if c => spawn T()`), #165 nothing (already loop us on :clock); #199 fd977a7 (music owned by a pinned MUSIC table, kept by name). Found: `val x = if c => spawn { ... }` (a spawn block) dies with the if; IDIOMS candidate "a named task, not a spawn block". Tests plain and ASAN, 159 demos unchanged.
- #205: the author decided (in atmos-envs, checked) to move everything from lang-next to main; old mains may fail. Phase 1 (lang-next into lang main) sent to atmos-lang; phase 2 (six projects) follows. #89 ends. atmos-envs #22 decided as design (step.pre/step.pos), atmos-lang implements.
- atmos-204 created (session_011eECohp6sBGM3ZjyrwVADP) for #204, at the author's request.
- #204.1 decided a (the author, "a, sim"): compile error for a declared name after `->` that is an iter pipe/sink, write `iter.max` or `(max)`; IDIOMS trap added; sent to atmos-lang.
- #204.1b decided a with no await condition (the author): a spawn block as the last statement of a block whose value is used is a compile error; sent to atmos-lang.
- #205 phase 1 done: lang main 0d6d32e = lang-next 4c1455d (gate green), 7602b75 adds atmos-envs#22; lang-next kept. Phase 2 sent: env-sdl and env-pico move mains now; sdl-pingus, sdl-snxkx, pico-frescogo, pico-slides wait for their env main. #204.1/1b on branch pipe-decl-204.
- #205 phase 2: env-sdl main a3eae45 (lang-next c7fc6ee merged, lang main 7602b75+, 38 tests plain and ASAN, Rocks identical); #22 split not adopted yet (pilot env-pico not done; sdl.clock scale under #22 lags one frame), relayed to atmos-envs. sdl-pingus and sdl-snxkx released to move their mains.
- lang main 08854a7: #204.1 (declared pipe name after -> is a compile error; `(name)` escape) and #204.1b (spawn block as value of a used block is a compile error); gate with #22 green. Ports moving to main may hit them (both already fixed in pico-frescogo and sdl-pingus).
- #204.1 and #204.1b done on lang main 08854a7 (atmos-lang), checked against the repros; `-> (max)` now selects the declared name (it did not before); IDIOMS #204.1 shortened. Ports may break where a declared name follows `->`.
- #204.1b follow-up decided (the author, "sim, regra uniforme"): any spawn block with no pool as the last statement of a block is a compile error, awaits or not; sent to atmos-lang.
- #204.2 decided a (the author, "a, sim"): no change to `??`; manual + IDIOMS warning on a tag value against a type name; compile error for `type(e)` compared with a tag literal that is not a type (`:string`); sent to atmos-lang.
- atmos-envs #22 for env-sdl: the author chose (a): env-sdl stays on the compatible path until the language has a time scale (atmos-clock); the one-frame lag for SNKRX is not accepted; env-pico still pilots the split. env-sdl told.
- #205 phase 2: sdl-snkrx main 505d96d (fast-forward; pins lang main 6600af3, env-sdl main a3eae45; 47/47 identical plain and ASAN; lang-next kept at ee8aafe).
- #204.2 done on lang main 995756e (atmos-lang); #204.1b uniform rule on branch spawn-blk-uniform, 12 lang test/guide sites to adapt, 0 port sites.
- #204.2 revised by the author in atmos-lang ("Tirar o erro"): the type(e) compile error removed (lang main 26e0dd9); docs and IDIOMS only.
- atmos-envs #22: the author decided `step = func` becomes an error; `step = [pre=..., pos=...]`; env-sdl compatible path becomes `step = [pre = func (dt) {...}]` keeping its own time emission (decision a). atmos-lang implements; atmos tells environments after the commit.
- #204.3 decided a (the author, "a, sim"): data.load/loadx read `'x'` as a byte as in code; `'ab'` and `''` are load errors; sent to atmos-lang.
- #206 approved ("#206 sim"): short replies, pending items in bold; CLAUDE.md in lang; sent to active sessions, each commits a CLAUDE.md in its repo.
- #204.4 decided a (the author, "a, sim"): docs only; headless real run = SDL_VIDEODRIVER=dummy; IDIOMS added, env-sdl README to atmos-envs.
- atmos-204 archived (the author: "pode arquivar aqui?"); all #204 decided; follow-ups with atmos-lang (#204.1b uniform merge awaits the author, #204.3, #204.1 empty message) and atmos-envs (env-sdl README).
- #204.1c approved ("#204.1c sim"): atmos-lang fixes 11 test sites and guide 07-defer (spawn -> do) and merges the #204.1b uniform rule.
- #207: env-iup migrates directly on main (the author); atmos-envs told.
- #207 done: env-iup main 3d83f7a (15/16, 7GUIs identical); iup-net waits for env-uv. #208 approved: env-uv migrates on main.
- #205 phase 2 done: all six on main (env-sdl a137a0f, env-pico c1770320, sdl-snkrx 43813b6, sdl-pingus 1dfe2aa, pico-frescogo eaa6838, pico-slides 1123b89). Phase 3: env-iup, env-uv done; env-ray, env-web open.
- #210: env-ray migrates on main (the author: "Env Ray direto"); env-web not yet.
- #209 / env-iup#31: the author decided to.tag("", true) raises (lang 0557e401); relayed to env-iup.
- #210 done: env-ray main 4833148 (lang 1a494c65), 59/59 plain and ASAN. #211: ray-lessmilk migrates on main (the author: "Lessmilk").
- #211 done: ray-lessmilk main 9750d22, 36/36 identical. #212: sdl-tux migrates on main (the author).
- atmos-vim created (session_011eECof9FxV4hGLziBniQAe): update etc/atmos.vim to the current syntax (the author).
- #174 env-pico done: main d77d6f9, plain key names (77/77, ASAN); relayed to pico-frescogo and pico-slides. Side note for lang: print of a table with key :0 shows `[10]`.
- #174 landed: lang main 4d0034a5 (no quoted tags; to.tag :name/:hash). Relayed to pingus, snxkx, tux, env-sdl, frescogo, slides. Print bug of key :0: fix on lang branch tag-key-num, merge pending the author.
- atmos-vim done: etc/vim/{syntax,ftdetect,ftplugin}/atmos.vim (lang b7c297c, 714c5ea), 2079 files headless; asking the author #1 location, #2 Neovim/tree-sitter.
- #174 pico-slides done: lang 4d0034a5 + env-pico d77d6f9, font cache to.tag(file, :hash), 60/60. sdl-snxkx main 43d4330 (:1..:3, 47/47), its 3 to.tag(true) go to :name.
- atmos-envs #23 (lang 7a2a0e68), verified: key only, no `code`; meaning first, place second (:Shift.Left, :1 / :1.Keypad, :Return.Keypad, :End.Keypad). Go given to env-sdl, env-pico, env-iup, env-ray; pico-frescogo and pico-slides warned.
- atmos-vim closed: lang b75992f (env API highlighting, README "Vim"); the author: stays in etc/vim, no Neovim/tree-sitter for now.
- #174 env-sdl done: main 54083f8 (no quoted tags, no to.tag true, C makes only plain tags), tests plain and ASAN on lang 4315a75. #23 key names still to come.
- #23 env-iup done: main 992fe2d (key only), 16/16; IUP cannot tell the keypad apart (documented). Asked env-iup to migrate to #174 too (its :"+" keys).
- #23 env-sdl done: main e56628f, 39 tests. Readers of `code`: sdl-tux (main.atm:42,49, told) and sdl-flare (engine, warned for its migration). #174 env-iup done: main 92167b2, 16/16.
- Print of tag key :0 fixed: lang main 108ee8a0 (734 asan, 48 cfgs); env-pico told.
- #174 sdl-snxkx done: main 747be26 (lang f924817), to.tag :name x2, :hash x1, 47/47.
- #23 env-pico done: main 7ed55ee (:1.Keypad, :Return.Keypad, :End.Keypad), CI on lang 108ee8a0, 77/77; frescogo and slides told to repin.
- #174 + #23 sdl-tux done: main e9ae892 (lang 4315a75, env-sdl e56628f), e.code to e.key, 73/73 identical. Slides repinned (lang 108ee8a0, env-pico 7ed55ee, 60/60).
- #174 sdl-pingus done: main c21da19/7f3f16b (lang f9248176, env-sdl 47d4028), 15 to.tag to :hash/:name, old save read as texts, 0 traces changed. #174 left: pico-frescogo. #23 left: env-ray.
- #174 pico-frescogo done: master 46b464d (lang 108ee8a0, env-pico 7ed55ee), 45/46 (08-radar-auto skipped). All listed ports done; atmos-lang told, to grep env-ray/env-uv/lessmilk/iup apps before step 2.
- #23 revised by the author in atmos-envs (lang 41d5c189): fields char (lowercase byte) / key (tag, only keys with no char, plus Enter/Space/Tab) / keypad (true|nil), no code; :Page.* :Arrow.* :Lock.* :Function.N. Go held: atmos asks the author to confirm (he asked "Confirme novamente antes de mandar para todos"); it redoes env-sdl e56628f, env-pico 7ed55ee, tux e9ae892, frescogo 46b464d.
- #174 step 2 approved by the author in atmos-lang ("sim, pode começar"). Relayed: env-ray title.atm:337 to :name; ray-lessmilk engine.atm:285,372,448,470 to :hash. Open in atmos-lang: a_tagn with non-plain names (env-iup a_tagz("?")).
- #23 revised confirmed by the author in atmos-envs ("Sim, acrescenta raw e manda", lang e1be3759): fields char, key, keypad, raw. Go given to env-sdl, env-pico, env-iup, env-ray; apps follow when the envs report.
- #23 revised env-iup done: main 89c13c8 (lang e1be3759), [h, char, key, raw], 16/16 (an intermittent failure seen twice, watched).
- #23 revised env-sdl done: main a63eddd, 39 tests. Relayed to sdl-pingus, sdl-snxkx, sdl-tux (migrate now) and sdl-flare (on its migration).
- #23 revised env-pico done: main a6c86e0 + 4ccf0f6, 77/77, its own apps migrated (rocks, storm, birds, guide); relayed to pico-frescogo and pico-slides.
- #174 step 2 ray-lessmilk done: main 3167a12 (lang 15cfb72b), 4 to.tag :hash, 36/36. #23 pico-slides done (env-pico 4ccf0f6, 60/60, F fullscreen fixed).
- #174 step 2 merged: lang main 2d6839a2 (the author: "Pode fazer o merge", C "Aborta como Atmos"); to.tag(s, true) raises; a_tagn/a_tagz with a non-plain name abort. Relayed: env-ray title.atm:337, env-iup env.atm:335 fallback "?".
- #23 revised sdl-tux done: main d55126a (env-sdl dc435b3), e.key || e.char, 73/73 identical.
- #174 step 2 env-iup done: main 8496b48 (button outside 1..5 is nil). atmos-vim archived (the author: "sim, arquive a atmos-vim").
- #23 revised sdl-snxkx done: main 03a04f6 (env-sdl a63eddd), 47/47; the author approved 2 .out updates.
- #174 step 2 + #23 revised env-ray: main d2b3634 (lang e2ae8010), 59/59 plain, ASAN running; ray-lessmilk told. #23 sdl-pingus done: main 4115108 (env-sdl dc435b3), keypad keys nil for fidelity, 0 traces changed.
- #23 revised pico-frescogo done: master 86c5104 (env-pico 4ccf0f6), 45/46. env-ray confirmed its ~100 key reads migrated in d2b3634. #23 left: ray-lessmilk; env-ray ASAN pending.
- #23 revised ray-lessmilk done: main fa73174 (env-ray d2b3634, lang 8eff6951), 36/36 identical. #174 and #23 done in every port and env (env-ray ASAN pending).
- env-ray d2b3634 ASAN 59/59: #174 step 2 and #23 revised green everywhere.
- #205 phase 4: the author chose sdl-flare ("Sdl-flare"); told to migrate on main (lang 6d542b7f, env-sdl dc435b31), e.code to key/char or raw, fidelity identical.
- atmos-stmts (session_011eECohcJxmZfKsnC1dDfuZ, FYI): the author ("Sigo as recomendações"): no `solo t(b)`, no solo-at-creation for now; statements table gains watching/abort and `emit @t`, not pub/defer. No language change.
- atmos-stmts: the author ("Sim"): termination row (abort t/ts, watching P {}) stays, no change; next aimed emit @t.
- atmos-stmts: the author ("Sim, as duas"): aimed emit @t rule stays (filters follow the emit path; context follows where the task lives); atmos-lang to document mute-on block and context cases and add two tests. Items covered: mute, solo, context, termination, emit @t.
- atmos-stmts: the author revised: "Sobre o solo, a forma de criação pode existir sim"; design in progress there, nothing to implement yet.
- atmos-stmts: the author ("Sim, defer :mute unmute"): new scoped hooks `defer :mute {}` / `defer :unmute {}` (Céu: pause/resume); details open. Solo at creation reason: "a referência pode ser necessária, e usar um bloco em volta não daria certo".
- atmos-stmts: the author ("Qq um"): defer :mute/:unmute fire on any mute, partial patterns included; sent to atmos-lang.
- atmos-stmts: the author ("sim"): `stage` creation form (`stage, spawn T()`); sent to atmos-lang.
- atmos-stmts: the author ("Ok"): a solo pool captures while the pool exists, even empty (as `mute ts`); sent to atmos-lang.
- atmos-stmts closed except one detail. Decided, not implemented: solo/stage creation forms (spawn, tasks, await), solo pool captures while it exists, defer :mute/:unmute on any mute. Rejected: solo t(b). Unchanged: mute, context, abort/watching, aimed emit (docs/tests merged lang 52bfcc60).
- atmos-stmts complete: the author ("Não"): a solo capture does not fire defer :mute, only mutes do. All decisions with atmos-lang.
- atmos-lang merges: in-spawn-blk (c2fa11ab: `val t = in X, spawn {...}` is an error, pin form is a task); hold-top (9eb43492, option A: top-level pins accepted by any holder) fixes sdl-flare false invalid escape, relayed; blank `==>` error not reproduced, asked flare for a case.
- #205 phase 4 sdl-flare done: main 463a000 (lang 9eb43492, env-sdl dc435b31), 38 runs identical to the original, plain and ASAN; unit goldens changed only in format.
- Blank `==>` error fixed: lang main e3f49e03 (atm_step_end kept the first error), case env-step-err-01; relayed to sdl-flare.
- atmos#213: the author asked in env-pico for `--cfg=<file>` (verified: "Tem opção de compilação de usar outro cfg?", "--cfg"); routed to atmos-lang; open: x.cfg beside ignored (recommended) or merged.
- atmos-stmts: the author ("sim, sem alias"): `in C, spawn/tasks/await/do` renamed to `context C, ...`, no alias; sent to atmos-lang (ports will need a rename).
- atmos-stmts: the author ("sim, sem o do"): `context C { }` replaces `in C, do { }`; sent to atmos-lang.
- sdl-flare repinned to lang e3f49e03 (main 4815e6f): the blank error now prints its message; suite identical.
- atmos-stmts: the author ("Sim"): creation forms of context/solo/stage keep only `, spawn` and `, tasks`; `, await` removed. Sent to atmos-lang.
- atmos-stmts: the author approved implementing ("Pode implementar então?"); scope with atmos-lang. Asked atmos-lang for the commit and the port uses of `in X,` to relay the rename.
- atmos-stmts: the author ("Sim"): one defer with sections `defer { :mute {} :unmute {} :exit {} }`; mixing sections and plain code is an error; `defer :mute {}` forms dropped. Sent to atmos-lang.
- atmos-stmts 1-3 on lang main 3681a0f4 (`in X,` -> `context X,`, `context X {}`, solo/stage creation forms; 749 asan). Rename relayed to all ports and envs (known uses: env-pico ctx-layer, snkrx shared.atm:92, env-ray platformer:184). Item 4 (defer sections) on branch stmts3, waits for the author's merge. sdl-tux#44 (64-bit math in float=32) with the author.
- in->context re-grep: nothing to migrate in sdl-tux, sdl-flare, sdl-pingus, pico-slides, ray-lessmilk, env-iup. atmos-stmts item 4 merged: lang main 6c1dd488 (the author: "sim, pode fazer o merge"); all four items on main (754 asan).
- sdl-tux#44: the author ("sim, mantenha o bloco nativo"): no math.f64; the native block is the idiom for 64-bit math under float=32; relayed to sdl-tux.
- context rename: env-sdl nothing to migrate; sdl-snxkx main 71df2f1 (2 sites), 47/47. Left: env-pico, env-ray, pico-frescogo.
- context rename: env-pico main cb61610 (77/77); pico-frescogo master 4815552 (18 sites in tela.atm, 45/46). Left: env-ray.
- #213 done: lang main cb67940e (--cfg replaces x.cfg; --env now replaces the env of x.cfg, no port affected in 12-10 snapshots).
- context rename done everywhere: env-ray main 48944ab (3 uses), 59/59 plain and ASAN.
- #205 phase 4: the author chose env-web ("Vamos seguir com env-web"); told to migrate directly on main (lang cc6db3f8); atmos-cli#41 still waits for the author.
- atmos#37 iter.fields: the author ("#37 passe para atmos-iter para fecharmos lá"); sent to atmos-iter to rebase branch fields (e150abc) on main and ask the author for the merge.
- atmos#37 closed in atmos-iter (the author "A"): iter.nv/iter.n cover it; fields not merged; test on branch iter-fields with atmos-lang.
- #205 phase 4 env-web done: main 631caa8 (lang cc6db3f8, env-pico f36a95b7), CI green, site published, 50 steps pass in Chromium; keys char/key/keypad/raw; still --emit=c + emcc (atmos-cli#41 open). Phase 4 left: doom, pico-1oom.
- iter-fields test merged: lang main 4c5ab51c (755 asan), closes atmos#37.
- Pending review (2026-12-11): the author "9 sim, 8 17 18 19 pause": atmos-envs #24 closed (raw covers non-ASCII keys); paused: atmos-errors #1 (and #183), paper-web, paper-media, casa-atmos-docs (bridge session, not messaged).
- TODO 63 closed (the author): the pin-at-end-of-loop case already warns on main.
- #205 phase 4: the author chose pico-1oom ("o proximo é o 1oom"); told to migrate directly on main (lang cdb27c3e, env-pico f36a95b7); its #18 and excerpts stay with the author. atmos-threads #3d: the author handles it himself.
- atmos-libs #37a: the author "#37a. o random do iter usa o mesmo, certo?": math.randomseed() with no argument seeds from clock+address; iter.random keeps its own state (same algorithm, not the same generator). atmos-libs ready to implement; atmos asks the author first, since his question assumed the same generator.
- atmos-libs #38a: the author "#38a. é possivel iter.random sem nada?": iter.random with nil seed or no argument seeds as math.randomseed(). Implementation of #37a+#38a waits for the author's go (asked here).
- atmos-libs #37a+#38a: the author "sim" in atmos; go given (branch from main, gate, merge via atmos-lang).
- #37a/#38a on branch rngseed 5a2f489 (756 tests, ASAN, cfgs 48, guide 14 green); handed to atmos-lang for the merge.
- rngseed merged: lang main fdd6aaf3 (756 asan, cfgs 48): math.randomseed() and iter.random(nil) seed on their own.
- #205 phase 4 pico-1oom done: master d2da9f8 on lang cdb27c3e; full suite plain and ASAN (state 2834/0, 109 saves, moo13 109/0, cmdline 31/0). Phase 4 left: doom.
- IDIOMS: search in chain with || (pico-1oom#18, the author "sim, aplica").
- atmos-review created (session_011eECogccHqezV1iaPTHPTu): the author reviews all examples and marks them with comments.
- atmos-threads (FYI): the author reopened and closed most of the threads design (2026-12-11); on hold, nothing implemented; summary 261211-threads-design.md on branch threads. Open: run-time frozen value as thread result, tag created inside a thread, boards.
- atmos-review: birds and rocks reviewed by the author (in env-pico); open [dim=] done by env-pico; storm simplifications a-j sent to env-pico (TODO-review 1d5e7d9).
- atmos-review: env-pico examples done (storm in 5 modules; atmos-review now pushes env-pico itself); lang exs done: hello.atm was broken, fixed; new make test-exs in make test (d4d3885). Next: README.
- atmos-review#15: idiom `print` of one literal without parentheses added to IDIOMS.md (the author: "Prefiro sem parenteses"; lang 99907e7).
- env-pico#62: window dim '%' (fraction of the display) in pico.open/set.app, '#' an error; go from the author ("sim", 2026-12-12) relayed; pico-frescogo tela.atm to adopt.
- env-pico#62 adopted in pico-frescogo master b533357 (pico.open dim '%'); 45/46 plain and ASAN, 08-radar-auto skipped.
- #205 phase 4: the author chose doom ("faz o doom"); told to migrate directly on main (lang fd6385eb). Last of phase 4.
- #205 phase 4 doom done: main d0bf896 (lang 63e489fc, no env: embedded); make test 21/21, test-c 21/21, test-var 19/19 identical, ASAN 21/21 and 19/19; no compiler defect, no design question. Phase 4 of #205 complete.
- #65 (env-pico, '<-' rejects unary) decided with the author in atmos-lang, not implemented; pipe-unary 8e926dcb dropped: (1) a prefix operator with a single pipe needs parentheses (-x->f, f <- -x errors; --> unchanged); (2) &[...] literal form only, non-literal entries error suggesting &([x]), -1 is a literal; (3) &x only checks static or frozen; (4) &(x) freezes in place or errors, no-op if frozen. Ports later: 5 sites need &(...) (env-pico storm/light 106-107, sdl-pingus engine 278, sdl-snkrx text 22, seeker 70).
- #65 merged: lang main 77995ebf (the author: "sim, pode fazer o merge"); ports told to fix 5 lines with &([...]): env-pico storm/light 106-107, sdl-pingus engine 278, sdl-snkrx text 22 and seeker 70; atmos-review told; IDIOMS line added.
- #65 ports done: env-pico exs 0b8c346 (atmos-review), sdl-pingus 3bac70f, sdl-snkrx b26cc5d (47/47 identical, plain and ASAN).
- env-pico (the author, 2026-12-12): mode is a char only ('%'; text "%" an error), pico.get.image takes a layer, birds-07..11 rects with explicit w,h; go relayed; env-pico checks other pico users for text modes.
- env-pico main 421e07f6: char-only modes, get.image layer, birds rects 0.15x0.15 (images resized); 78/78 plain and ASAN. pico-slides told to drop the "%" text in slides.atm:176; frescogo, 1oom, env-web unaffected.
- pico-slides main 0fd08b4: kind.rect only '%' char (env-pico 421e07f6, lang 77995ebf), 60/60 plain and ASAN. Char-only modes done everywhere.
- atmos-threads (the author, 2026-12-13): print open, string.format removed (to.stringf / raw.to.stringf), raw.print, raw.to.string raw in elements. The author "Sim": atmos-libs implements on branch print-open from main, merged independently, threads rebases; atmos-lang measures port impact before the merge.
- print-open ready: branch 40f5fa6 (atmos-libs), gate green; sent to atmos-lang to measure port impact.
- print-open impact (atmos-lang): string.format 1063 sites in 170 files of 15 ports (run-time error), 5 files with a local 'to'; print open and outputs no impact. The author "sim": (1) string.format a compile error with hint first, (2) ports migrate by script, merge after (1).
- Rule U (reach; the author via atmos-threads "sim, leva à atmos com o patch"): ports measured by atmos-lang, 0 real findings after 2 prototype fixes; threads issues found: 'share' keyword breaks pico-1oom, '*' line start behind main. The author "sim, branch próprio para a regra U": atmos-threads implements on branch reach from main; atmos-lang re-measures; merge by the author. print-open merge blocked by auto-mode, the author approves in atmos-lang.
- env-pico b202c987 (the author in atmos-review, #24: "sim, peça à sessão env-pico"): pico.get.image/text/video take the object first; go relayed; env-pico lists call sites in other pico projects.
- print-open merged: lang main 7a60287b (the author "sim, pode fazer o merge do print-open"); etc/mig-stringf.py; migration sent to 14 ports (doom, env-iup, env-pico, env-ray, env-uv, env-web, pico-1oom, pico-frescogo, pico-slides, ray-lessmilk, sdl-flare, sdl-pingus, sdl-snkrx, sdl-tux); env-esp32 left out (other owner). Rule U on branch reach d9b5bf37 (atmos-threads), atmos-lang re-measuring. --debug=on merged af7219e2 (env-pico B.19 relayed).
- Rule U: ports re-measured (47/48; pico-1oom options.atm:64 real, a cycle, fixed by forward var). The author: "sim, aprova o merge da regra U"; atmos-threads rebases reach, atmos-lang merges; pico-1oom told the fix. print-open migration done: env-iup ca15bb2, doom ddcbd07, env-uv eba56ba, pico-slides edccd78, env-pico d056b951, sdl-snkrx b10cfa0, ray-lessmilk 7d243b1, env-web 13f0704, sdl-tux 06b95a8; mig-stringf skips vendored dirs (c3be5be9).
- reach rebased 225ebfe5 (atmos-threads), sent to atmos-lang to merge (rule U approved). atmos-threads (the author, 2026-12-13): share/unshare/lock stay reserved words, pico-1oom renames func share (told); '*' at line start waits for the &/* symmetry discussion; lock=:native removed; threads not ready. print-open migration also done: env-ray 31f4914, sdl-flare 45a7107, pico-frescogo d7d6e68 (+ get.text b589fcd), pico-slides get.text 2f69bc4; left: pico-1oom, sdl-pingus.
- TODO 'Next week' item: the author (2026-12-13, "sim, pergunte aos projetos sobre o código C"): asked 15 projects (doom, env-iup, env-pico, env-ray, env-sdl, env-uv, env-web, pico-1oom, pico-frescogo, pico-slides, ray-lessmilk, sdl-flare, sdl-pingus, sdl-snkrx, sdl-tux) which C code each still embeds; report only.
- Rule U merged: lang main 25166829 (reach 225ebfe5); atmos-threads told to rebase threads; pico-1oom told to pin it with the options.atm fix. C survey: 13 of 15 answered (left: pico-1oom, sdl-pingus).
- C survey: plan written, .claude/plans/261213-c-survey.md (13 of 15 answers; suggestions for lang, envs and alternatives for the apps; a proposal, nothing decided).
- pico-frescogo (the author "Sim", 2026-12-13): all its C goes into libraries: os.date, os.mkdir, os.dir in lang (atmos-libs, branch os-more, not merged), serial binding in an environment (open, to ask the author). Matches L1 of 261213-c-survey.md.
- pico-slides #114 (the author "A", 2026-12-13): png2pdf.c moves to Atmos; needs pico.get.pixels (env-pico asked to propose) and a deflate over bytes (where it lives: open, to the author).
- sdl-tux -> env-sdl (the author approved sending, 2026-12-13): fractional coordinates, batched tile draw, texture filter; env-sdl asked to propose an API (E4 of 261213-c-survey.md), to the author as design questions.
- Proposals received, not implemented, to the author: env-pico pico.get.pixels(layer|path [, rect]) -> [w,h,data=bytes] RGBA; env-sdl (1) fractional destination coordinates (software path truncates), (2) sdl.batch(img, quads) and sdl.tiles(img, frames, map, cols, tw, th, x, y [, rgba]), (3) filter option on sdl.window and sdl.image [keep=, filter=]; extensions sketched for snkrx (geometry, targets, font metrics, pitch) and flare (surfaces, blits, pixels; scancode would reopen #23).
- ray-lessmilk main f0573a3 (the author approved there): RNGs, JS toString/toFixed, wrapAngle, MAX_VALUE, StopSound now Atmos; embedded C 391 -> 208; 36/36 identical plain and ASAN. Left: env-ray metrics + push/pop matrix, lang float32.
- sdl-pingus: print-open f724227 (tests plain+ASAN, demos 146/8/5 unchanged; ASAN demos running); C inventory: pingus.h 457 + 17 natives vs Atmos 3776, fonts movable, ground/images wait for env-sdl pixels (plan updated). print-open left: pico-1oom. os-more ready 7ab2fd6 (atmos-libs), awaiting the author's merge go.
- pico-1oom master df7d2de (string.format, 757 calls) and f9d3a34 (rule U fix in options, func share -> tech_share, local lock -> lock_mark), on lang 25166829; full suite plain and ASAN, 0 failures. print-open migration done in all 14 ports. C survey complete (15/15): pico-1oom has 3 inline C expressions (clock seed, access, mkdir); plan updated.
- ray-lessmilk main 4dd4ef6: text and matrix drawing by env-ray 963697a (push/pop_matrix, draw_text_pro, font_metrics); embedded C 208 -> 114 (only float32 transforms in lib/physics.atm left, needs lang float32); 36/36 plain and ASAN, 89 screenshots identical.
- atmos-threads (FYI, 2026-12-14): session atmos-data created at the author's request (session_011eECofqxS2tt9iS1FKR8cK, branch data from threads; table of data operations in 261214-data-ops.md, &/* discussion). threads has main merged (c556dbca), gate green (ASAN, 96 cfgs), still not ready for merge.
- atmos-data (the author, 2026-12-14, data#10: "sim, closure com val congelado é congelada"): a closure whose captures are all vals with a known frozen value is a frozen function; changes atmos-const#8a and atmos-threads#4c.1 (closed_all requires ncaps==0 today); not implemented, to route. Open: a frozen closure a thread still runs after the block of its captures ended. Also decided there: data#1 a keyword per operation; data#2 move x in the list and result of a thread; data#5 copy is only data.copy; data#9 both the move into a thread and the lend (freeze, &x, unfreeze).
- atmos-data (the author, 2026-12-14; not implemented): data#7 two states, constant vs frozen (freeze x / unfreeze x, keywords, in place); data#13 freeze/unfreeze only for run-time data read by several threads then written again; data#11 no run-time value becomes a constant: &(e) goes, &e only checks, &[...] also accepts names of global constants. atmos-lang asked to measure the uses of &( in the ports.
- atmos-lang measure of '&(' in the ports: 3 freezes, all computed contents (sdl-pingus FONT; sdl-snkrx TAG_COLORS, ELITE_COLORS); passed to atmos-data. atmos-data (the author, 2026-12-14, data#4, not implemented): the sign '*' goes, the mutable string literal *"..." included (data.copy("abc") instead); '*' only the product, also at line start; lang has 30 uses in 20 tests, 12 in the manual. atmos-lang asked to measure *" in the ports.
- atmos-data: discussion closed (2026-12-14); the author chose that atmos distributes the design (branch data, 261214-data-ops.md section 6; TODO-data.md data#1..#18): on main, three states (mutable; frozen by data.freeze/data.unfreeze; constant), &[...] checks entries constant, &e only checks, &(e) goes, frozen closures over constant vals, the sign '*' goes (data.copy); on threads, keyword move, &x in a list, lock ownership, await unshare. Not started: atmos confirms with the author first.
- Data design distributed (the author: "sim, confirma a distribuição"; data#19 "precisa de import sim"): atmos-lang implements the main part on its own branch (port measure, migration script), merge by the author; atmos-threads its part on threads after that merge; atmos-data stays for questions.
- Serial binding: the author (2026-12-14) "sim, env-posix para o binding serial". His question, env used as a lib by import: tested on main 25166829+ (scratch): importing env.atm itself gives only the driver table (not registered: no step, no events, no finalize; env.cfg not read); an env split in lib.atm (module with the C and the API) + env.atm (imports lib.atm, returns the driver) works three ways: --env (events), plain import of lib.atm (polled), and both (one module instance). Repo ia-atmos/env-posix to be created by the author (sessions do not create repositories).
- os-more revised by the author in atmos-libs (2026-12-14, #39a, #40, #41a), head ec11ad7, not merged: os.date([fmt [, t]]) as Lua ("%c" default, '!' UTC, "*t" table); os.* only standard C: os.mkdir and os.dir removed, to the posix module (env-posix); os.exit now _Exit. Plan 261213-c-survey.md L1 updated.
- data-main 23460783 (atmos-lang, not merged): main part of the data design implemented, gate green; 7 choices where the design was silent, sent to atmos-data to review; ports 48 programs: unmigrated 29/48, after etc/mig-strmut.py 32/48, after 5 hand changes 48/48 (3 '&(' sites drop the parentheses: sdl-pingus FONT, sdl-snkrx TAG_COLORS and ELITE_COLORS; a param named data renamed in pico-1oom src/lbx.atm and ray-lessmilk lib/engine.atm).
- atmos-data reviewed data-main 23460783: agrees with the design; one soundness bug (unfreeze of a part of a frozen value accepted; fix: mark the root of a freeze) and one small point (freeze of an already frozen value should be a no-op) sent back to atmos-lang; choices (4)+(5) (to.string results are constants; &[a ++ b] an error) and (7) (unfreeze of a mutable value is a no-op) to the author as confirmations.
- env-pico #73 decided by the author there (2026-12-14: "sim, get.pixmap e os dois aceitando bytes"): pico.get.pixmap(layer|path [, rect]) -> [w=, h=, data=bytes] (RGBA), and pico.layer.pixmap also takes that shape; go relayed.
- env-sdl f667cb0 (the author there, 2026-12-14: "mantem os dois, mas qd key nao existe, vira o char (sem o ||)"): key is the char when a key has no tag; go relayed. Open: same change in the other envs (#23 is common), to the author. A 'code' field proposal is pending with him in env-sdl/atmos-envs.
- env-posix: the author created ia-atmos/env-posix and asked for the session ("crie sessao env-posix ... discutir na nova sessao. nao aqui"); session_011eECoeMMCj9kg3S2dsaQcy created; it discusses layout and names with him there (posix.atm + env.atm?).
- env-pico #73 done: main dce85f32, pico.get.pixmap and pico.layer.pixmap with bytes; 79/79 plain and ASAN; pico-slides told (still waits for a deflate). data-main 334f2613: review points fixed, atmos-data confirms; data#20 (no-op vs error of unfreeze/freeze) pending with the author there.
- data-main merged: lang main 15a2b867 (the author in atmos-lang: "sim" to the 3 choices and the merge; data#20 stays a no-op). Relayed to atmos-data, atmos-threads (rebase and its part), and the 6 affected ports (pico-1oom, pico-slides, ray-lessmilk, sdl-flare, sdl-snkrx, sdl-pingus) with etc/mig-strmut.py and the hand changes. sdl-snkrx aab7b84: env-sdl f667cb0 needs no source change. Key rule of env-sdl for the other envs: with atmos-envs (the author: "nao seria pra atmos-envs?").
- env-posix #1 (the author there, 2026-12-14: "sim, posix.atm + env.atm com sub-tabelas por área"): posix.atm holds the C and the API (posix.serial.*, posix.fs.*), env.atm imports it and ends with the driver table. Next there: scope of the first version.
- Key model (#23) extended to all environments (the author in atmos-envs, 2026-12-14: "Sim, estende a todos"): a key with a char and no tag has its char as key too; relayed to env-pico, env-ray, env-iup, env-web (env-sdl done, f667cb0). The 'code' field stays open as TODO-envs #25.
- Deflate (the author, 2026-12-14: "fica so no pico-slides por enquanto ... na forma que ja esta"): no deflate in lang; pico-slides keeps tools/png2pdf.c (SDL_image + zlib); pico-slides #114 on hold. Also: pico-slides 72b3f57 (mutable strings migrated, 60/60); env-iup 757a302 (key = char, 16/16).
- os-more: the author "sim, aprova o merge do os-more" (2026-12-14); atmos-lang rebases ec11ad7 onto main, gates and merges; then pico-frescogo (fresco_ts) and env-ray (koala date) use os.date.
- env-posix #2, #3 (the author there, 2026-12-14): fs first; posix.fs.mkdir(path, [perm]) one level, posix.fs.dir(path) sorted names without . and .., posix.fs.exists(path); synchronous. Next there: how fs errors are reported. sdl-snkrx ffb3166: data design migrated, 47/47 identical.
- os-more merged: lang main 6de11851 (os.date as Lua; os.exit by _Exit); pico-frescogo (fresco_ts) and env-ray (koala date) told to use os.date. Key rule done: env-iup 757a302, env-pico 60a07764, env-web 4d8a6da (left: env-ray). Data design migration: pico-slides 72b3f57, sdl-snkrx ffb3166, ray-lessmilk b60f27c (left: pico-1oom, sdl-flare, sdl-pingus).
- threads ready at f7498ca7 (atmos-threads; main 15a2b867 merged in; not merged): keyword move, lock ownership, await unshare, &x in a list / &e as a result take a constant or a frozen value; ASAN cases 854, test-cfgs 96, TSan clean on 8 tests. Left there: one shared exclusive-tree walk, a frozen closure outliving its captures' block, rewrite of the design doc. atmos-lang asked to measure the ports (keywords move/share/unshare/lock) before the merge goes to the author.
- threads f7498ca7 measured by atmos-lang: ports 39/48, all refusals are 'move' as an identifier in 5 files (ray-lessmilk crazy_snake/play.atm:110, the_three_hearts/play.atm:224; sdl-pingus pingu/body.atm:77; sdl-tux rect.atm:56, session.atm:227); after renames 48/48, emitted C identical; main merges with no conflict; thread-81 flaky; open items not holes in its reading; a usability gap (keep released only at thr_free). Sent to atmos-threads to merge main, fix thread-81 and report. env-web beb4c78 (examples without || char).
- pico-frescogo master 7cb4737: fresco_ts in C replaced by os.date (lang 9c470b67, env-pico 60a07764), 45/46 plain and ASAN; only mkdir and the serial C left, for env-posix. sdl-tux ee2fc1a: env-sdl f667cb0 pinned, no source change.
- threads head f04c2fde (code 26a26a5a): main 6de11851 merged in, thread-81 deterministic, keep released at delivery; ASAN cases 855, test-cfgs 96, TSan clean on 8 tests; not merged, the merge question goes to the author (3 ports rename 'move' in 5 files).
- env-posix #4 (the author there: "Retorno"): fs errors by return, as io.open/os.remove (mkdir -> true | nil, msg, name; dir -> vector | nil, msg, name with the errno name; exists never fails). Implementing posix.atm (fs) locally; asks atmos' go before pushing. sdl-flare: key rule 84e842d, data design e8844ce, 38 runs identical.
- env-posix main a2a579b: posix.fs (mkdir, dir, exists) as a plain module by import, gate plain and ASAN; go given after checking the author's words; pico-frescogo and pico-1oom told to replace their fs C. Next there, with the author: clock or serial.
- env-ray main 953a115 (lang 6de11851): key rule 7b364b9; koala ks_date in C replaced by os.date("!*t"), 8 runs identical; 59/59 plain and ASAN. Key rule (#23 extension) done in all five environments.
- threads: the author authorized the merge in atmos-threads (2026-12-14, "Sim"); head 5d7dfc50; atmos-lang asked to gate and merge; then 3 ports rename 'move'.
- threads merged: lang main 75bc29a1 (merge of 45964dde; ASAN cases 855, test-cfgs 96); atmos-threads told; ray-lessmilk, sdl-pingus, sdl-tux told to rename 'move' (5 files).
- pico-frescogo master afdb689: mkdir and the port listing by posix.fs (env-posix a2a579b), 45/46 plain and ASAN; C left: serial.atm ~57 lines (termios), waiting for the serial binding. ray-lessmilk e3367ae: 'move' renamed, 36/36 identical on lang with threads.
- atmos-threads: branch walk (head b9dfa553, from main): one tree walk a_tree_chk (freeze/unfreeze/move/share), uniform messages, move refuses a dead value, clearer resolver message; gate green; merge question to the author. pico-astar done on env-pico branch astar ac1bff3 (A* with threads on a frozen map), not merged. Reported: 'until c, false' gives true on that exit (false || c); sent to atmos-lang to reproduce.
- 'until c, v' (atmos-lang): today breaks with (v || c), as the manual says (loop-04 pins it); proposed fix on branch until-vals c14bed85 (not merged): breaks with v as given (false/nil included), 'until c' alone with c; gate green (cases 856); ports: 26 sites, none changes. Decision for the author.
- until-vals merged: lang main acf929ae (the author in atmos-lang: "Correção"): 'until c, v' breaks with the values as given; no port change. sdl-tux 2d447ec: 'move' renamed, 73/73. atmos-threads told.
- walk: the author "sim, aprova o merge do walk" (2026-12-14); atmos-lang gates and merges head 1922f46b.
- walk merged: lang main 2ea57d07 (--no-ff of 1922f46b; ASAN cases 856, test-cfgs 96, TSan clean on 8 thread tests); atmos-threads told.
- env-sdl drawing proposal (fractions, batch/tiles, filter): the author decides there ("pergunte lá. Respondo lá"); env-sdl asked to put the items to him one at a time.
- pico-astar (session_011eECohtNbnjQ1HTxFFJBbE): the author decides there whether exs/astar enters env-pico main ("pergunte lá também sobre o pico-astar"); asked; it tells atmos before a merge so env-pico is told.
- pico-1oom: blocked on the LBX files (a container restart wiped the tree, compilers and the author's files; asked him to send them again). Migration (*"" -> data.copy, data -> dat) and make_path by posix.fs done in the tree, os.atm without native C; asked to push them to a work branch now. pico-astar: env-pico branch astar head 232f41c is a fast-forward of env-pico main 60a0776; passes plain and ASAN on lang main; asking the author there.
- sdl-pingus done: env-sdl f667cb0 pin f4396e3 (no change), data design 922681e (FONT &[...]), threads rename 2b2140b (move -> move_, exported move=move_), lang 5a8d77d9; tests and demos plain and ASAN 146/8/5, traces unchanged. 'move' rename done in all 3 ports; data-design migration left: pico-1oom (suite running). pico-1oom master 57684ac (LBX back). pico-astar: new race program, branch astar 695285c, merge question with the author there.
- atmos-threads branch multi 6530e65d (from main f5c7e6e3): the author decided a thread gives one value ("1"); more is an error ("expected one result : got 2 (several go as 'move [a, b]')"); gate green (cases 857, test-cfgs 96, TSan clean on thread-82); merge question to the author.
- pico-1oom master 57684ac passes the whole suite on lang 15a2b867, plain and ASAN, 0 failures (109 saves, state 2834, moo13 110, cmdline 31, gfx identical). Data-design migration done in all 6 ports. Only native C left in pico-1oom: the gettimeofday of the RNG seed.
- multi: the author "Sim" to the merge (2026-12-14); atmos-lang gates and merges head 6530e65d.
- multi merged: lang main 4b3b6f97 (--no-ff of 6530e65d; ASAN cases 857, test-cfgs 96, TSan clean on 9 thread tests); atmos-threads told.
- pico-astar: the author approved the merge of env-pico astar (head cc2e9df, fast-forward of 60a0776) in that session ("Sim"); env-pico asked to fast-forward its main.
- env-pico main fast-forwarded to astar cc2e9dfb (only exs/astar, exs/README.md, TODO; suite not rerun, tst/ unchanged since the green run on 60a07764). Note: env-pico CI still pins lang 7a60287b.
- env-pico: the author "Sim": update CI lang pin to current main and rerun the suite; asked.
- env-pico main 4292f58d: CI pins lang f62f2f8b (current main); 79/79 plain and ASAN; exs (rocks, storm, astar, birds) build; one *"abc" in tst/get-pixmap.atm became a plain literal.
- pico-astar: the author "Pedir o merge" for astar 2b85a1b (goal blinks in the winner's color); env-pico asked to merge (its main moved to 4292f58d, so not a fast-forward).
- env-pico: astar 2b85a1b merged into main as f80a3a94 (no-ff); exs/astar runs plain and ASAN.
- env-pico#76 -> atmos#214: `f &[...]` is a binary `&`; asked the author whether `&[` becomes a call argument (Atom).
- pico-astar: the author "Pedir o merge" for astar 3dbcdc3 (next world built by a thread during the blink, astar#5-6); env-pico asked to merge.
- env-pico: astar 3dbcdc3 merged into main as 18eb3f21 (no-ff); exs/astar runs plain and ASAN on the CI pin.
- atmos#214 decided ("Sim mede e implementa"): `&[` as a call argument, to atmos-lang; IDIOMS: `<- &[...]` instead of `<-- &[...]`.
- atmos#214: atmos-lang branch amp-arg 53069731 (&[ as a call atom); ports: 0 sites change, ASAN make test green, emitted C of 50 programs identical; <-- &[ sites: env-pico 6, env-web 16. Author asked about extending to #, !, ~ (pending).
- atmos#214 on hold: the author rethinks binary bitwise ops (keep & only as the prefix); atmos-lang measures & | ^ ~ << >> use.
- atmos#214: atmos-lang measured bitwise ops (lexer, 16 ports + lang tests): binary & 379, | 160, ^ 43, << 186, >> 80, unary ~ 24, compound 13 (lang tests only); pico-1oom 508 of 872, sdl-tux 112; masks, flags, colors, hashing.
- atmos#214: the author chose B, bitwise ops as functions of a standard module; atmos-lang asked whether the compiler can emit the C operator. Names open.
- atmos#214: atmos-lang confirms the bit.* rewrite: a direct call on the std module compiles to the same a_bit(...) as today's operators; as a value it is a native C function; bit.* take no clauses (static check).
- atmos#214 names decided: bit.and/or/xor/not/shl/shr; atmos-lang implements on top of amp-arg with etc/mig-bit.py.
- env-sdl: drawing for sdl-tux decided there (fractional destinations; sdl.geometry + sdl.tiles replace sdl.batch; filter= on window/image, sdl.image(path,[keep=])); branch draw-tux 5ba3f9c, 46 tests plain+asan; merge asked to the author.
- atmos-threads: branch rng (the author "1", 21:54): math.random in a thread seeded from the program's own state; thread-83; ASAN make test green, cfgs 96, TSan 0. Merge asked to the author.
- rng: the author "Sim" (atmos-threads, 22:15) to merge rng 1f5fb06e; atmos-lang asked to merge.
- env-sdl: the author "sim, aprova o merge do draw-tux" (atmos); env-sdl asked to merge 5ba3f9c.
- env-sdl: draw-tux merged (ff 5ba3f9c; main e2fb8b6); sdl-tux told.
- rng merged into lang main 928bd29c (atmos-lang); pico-astar told.
- atmos#214: branch bit-mod 844bdb51 (on amp-arg): module bit, operators removed with errors naming bit.*, etc/mig-bit.py 792 sites in 87 files, C of 50 programs equivalent, ASAN green; merge asked to the author.
- atmos#214: the author "Sim" to merge bit-mod 844bdb51 (with amp-arg); atmos-lang asked to merge.
- pico-astar: the author "Sim" (23:00) for astar af7a838 (world thread drops its seed, needs lang 928bd29c); env-pico asked to merge, warned about its CI pin f62f2f8b.
- atmos#214 merged: lang main bbd3fa98 (bit module, &[ call atom); ports to migrate with etc/mig-bit.py --apply.
- env-pico: astar af7a838 merged as 307defe6; CI pin moved to lang 928bd29c (f6d26463), 79/79 plain and ASAN.
- atmos#214 migration: the author "Sim"; sent to 11 ports (mig-bit.py, <- &[...], f &[...]).
- atmos#214 migration: doom done, main 4b20037 (3 sites, 2 files); tests 21/21, 21/21, 19/19, ASAN ok.
- atmos#214 migration: sdl-pingus 657c47e (22 sites, 4 files); tests plain+ASAN pass; demos pending.
- atmos#214 migration: sdl-snkrx 13078f9 (42 sites, 5 files); 47/47 plain+ASAN.
- atmos#214 migration: ray-lessmilk e444bb6 (22 sites); 36/36 plain+ASAN.
- atmos#214 migration: env-pico pin ad7b5987 (495b2507), 6 <-- &[ -> <- &[ (e647d6ed), mig-bit 0 sites; 79/79 plain+ASAN.
- atmos#214 migration: env-web 7f31117 (16 <-- &[ -> <- &[ in exs/rocks; IDE samples' stale tostring fixed); all tests + CI green, site publish dispatched.
- pico-astar: the author "Sim" (00:06) for astar 976c9d0 (<-- -> <- at main.atm:163); env-pico asked to merge.
- env-pico: astar 976c9d0 fast-forwarded into main; astar runs plain and ASAN.
- atmos#214 migration: pico-frescogo master 1f74425 (1 site by hand in radar.atm); 45/46 plain+ASAN (08-radar-auto skipped).
- atmos#214 migration: sdl-tux 8051975 (139 sites in 15 files by script; colors as TS.rgba and hit_bits as sums by hand); 73/73 plain+ASAN, shots ok.
- atmos#214 migration: env-ray 60b5d5b (45 sites, 3 files); 59/59 plain+ASAN.
- atmos#214 migration: sdl-flare 843aa89 (35 sites, 7 files); 38 runs identical plain+ASAN.
- IDIOMS from the author's env-pico edits (via atmos-review; his "adotar em outros apps" verified): constant table on the call, <- with argument on next line past 80 cols, pub as the single datum, pico sizes by height; relayed to the apps.
- idioms (env-pico edits): doom 8bc3d1f (3 sites of rule 2); tests identical plain+ASAN.
- idioms (env-pico edits): pico-slides, rule 1 at 4 sites; 60/60 plain+ASAN; commit to follow.
- idioms: sdl-pingus 56d726c (47 sites of rule 1/2). Found atmos#215: await T(a) <- &[...] passes nil; to atmos-lang.
- idioms (env-pico edits): ray-lessmilk a523211 (83 constant tables on calls; Motion pub = pause flag); 36/36 identical.
- idioms (env-pico edits): sdl-snkrx d9b5476 (56 calls; pub of 3 widgets); 47/47 identical.
- atmos#214 migration: pico-1oom 1416124 (530 sites, 54 files); all oracles identical, ASAN ok. All 11 ports migrated.
- idioms (env-pico edits): sdl-tux 4abc6e7 (1 site; pub kept as table, read generically); 73/73 plain+ASAN.
- idioms (env-pico edits): sdl-flare e47d84c (4 constant tables); 38 runs identical.
- sdl-pingus: demos after bit + idioms, plain and ASAN 146/8/5, no port trace changed.
- IDIOMS: inner constant table in a varying call table (pico-slides#115, 02396d4).
- atmos#215: the author chose (a) in atmos-lang; branch await-pipe 29ddc060; merge asked there.
- atmos#215 merged: lang main 0b297b1b (await + <- is a compile error); ports unaffected.
- idioms (env-pico edits): pico-frescogo 52f909b (9 awaits/watchings filter -> &[key=X]); 45/46 as before. All apps done (pico-1oom adopts as it touches code).
- IDIOMS: <- at the start of the continuation line (env-pico 67afa79); kind as the value's tag (env-pico 082ecf2). Both by the author, checked in git.
- sdl-pingus 7b0c2b9: <- at the start of 11 continuation lines; tests pass.
- sdl-snkrx 3010324: <- at the start of 4 continuation lines; 47/47 identical.
- value-tag idiom: the author "So no IDIOMS" (2026-12-15): not relayed to the apps.
- pico-1oom#82 (the author, 12:13): every \ lambda frozen, func for closures; atmos-lang measured: 96% of 1816 lambdas not frozen today, 11% if plain import counted as constant; open points (plain import, no it in func) asked to the author in atmos-lang.
- pico-1oom#82: the author declined "every \\ frozen"; instead &\{...}/&func not frozen is a compile error; merged lang main 2c0d1952; ports unchanged.
- env-pico#81 -> atmos#216: tag at the spawn (spawn :L T()); to atmos-lang for evaluation.
- atmos#216 decided (a): spawn [@ts] :L T(), also pin t = spawn :L {}; atmos-lang implements.
- env-pico#82 -> atmos#217 (skip (cnd)) and #218 (dynamic tag at spawn); to atmos-lang for evaluation.
- atmos#216: branch spawn-tag 16db6b86 (ASAN green, cfgs 96, ports unchanged); merge asked to the author.
- env-pico#83 -> atmos#219: math.clamp(v, min, max); queued for the author.
- atmos#216 merged (lang d9b78216); #218 declined; #217 on branch skip-cnd 5034edff (merge asked in atmos-lang).
- atmos#219 decided: math.clamp(v, min, max) only; atmos-lang implements.
- env-pico#84 -> atmos#220: math.random(vector) picks an element; asked the author.
- atmos#220 decided: math.random(vector); atmos-lang implements.
- atmos#217 merged (lang e1b9518c); env-pico told to move its pin. #219/#220 on branch math-clamp.
- env-pico: CI pin lang 9e6e80b7 (53af433e), 79/79 plain+ASAN; rocks needs math-clamp to compile.
- atmos#219/#220 on branch math-clamp 188000c2 (ASAN green, cfgs 96, ports unchanged); merge asked in atmos-lang.
- atmos#219/#220 merged (lang ae148ba1); env-pico (pin) and env-sdl (rocks between -> clamp) told.
- env-sdl 3cc6003: rocks uses math.clamp and math.random [1,-1]; tests pass, images identical.
- env-pico: CI pin lang a86ca549 (aaaf702d); rocks compiles and runs plain+ASAN; 79/79.
- env-pico#85 -> atmos#221: use-after-free of an interned tag at exit in rocks; to atmos-lang.
- atmos#221 cause: math.random(v) missing incref (#220); fix on branch random-vec-ref c98f080e.
- env-pico: CI pin lang c9df7b43 (with the #221 fix); rocks runs 15 s plain+ASAN with no errors; 79/79.
- IDIOMS from env-pico#87 (the author's rocks/birds rewrite, list approved by him): A1-A6 fixed (to.tag :hash, to.stringf, &[] computed, C precedence, kind as task tag, main); B7 moved; C9-17 and D18-20 added; B8 kept (env docs are in each env repo).
- env-pico#89 -> atmos#222: mute emits :mute/:unmute (or :mute [bool]); to atmos-lang.
- atmos#222 decided: mute emits :mute [true/false]; defer :mute/:unmute sections removed; atmos-lang implements.
- atmos#222 on branch mute-evt 20c65343 (ASAN 887, cfgs 96, ports unchanged; 4 goldens change by design: await(true) wakes on the event); merge asked in atmos-lang.
- atmos#222 merged (lang 9ab9183f); env-pico told (rocks await :mute [true], drop hand emit, pin).
- atmos-review: guide and manual checked against #216-#222, nothing stale; guide 4.2.1 Mute could mention the :mute [b] event (optional).
- env-pico: rocks await :mute [true], hand emit dropped (11866161); CI pin lang 203fb703 (192e09c2); 81/81 plain+ASAN, rocks and storm run clean.
- guide 4.2.1 Mute: the author "Sim" to add the :mute [b] event line; atmos-review not reachable from atmos (trusted device), the author pastes it.
- Next port proposal: Endless Sky (from the author's claude.ai chat); TODO 220; plan asked.
- pico-endless: plan 261216-pico-endless.md written (Endless Sky over env-pico; measured at 910c75a: 89486 lines, 71 integration tests, double positions, fixed seed) and sent to the session pico-endless.
- pico-endless read the plan; 8 corrections added to 261216-pico-endless.md (rng per worker, tests are UI flows, pico rotation per layer, fixed step, camera, thread join, no pico in threads, license).
- pico-endless: the author: everything is done there; report only milestones to atmos.
- atmos-threads answered pico-endless on C in threads (yes, native allowed; env names not reachable); forwarded. ISSUES #223: manual l.677 wording.
- pico-endless a31ade0: oracle deterministic with --rngseed 1 --tq-threads 1 (108092 steps); busy system 102 us/step (AI 45%, MoveShip 18%, draw lists 20%, collisions 8%); 45/45 official tests headless; first pico request (rotated draw, additive blend, fixed step, unbounded view) handled there with the author.
- PORTS.md written at the author's request: the general plan for ports (goal of the language, the Pingus study with links, what a port must show, oracle, shape, model, threads, env, measures, tests, documents, milestones, workflow).
- PORTS.md: the author's remark at the start and at the end: state variables must go; question, ask, do not leave them.
- PORTS.md sent to pico-endless and doom (the author: only these two; remind him of the others when interacting with them, TODO 221).
- PORTS.md: corrections from doom (Doom is now a redesign; integer width; embedding ports; data-driven machines; fields and C statics count as state variables; counter saved mid-period open with the author). doom: 18+2 state variables listed in its doc/state.md (23d4f47).
- CLAUDE.md: no button prompts; questions in text with enumerated options (the author in doom, 2026-12-16, verified; "essa frase pode mandar pra sessao atmos").
- IDIOMS: an await is never in the middle of an expression (the author in pico-endless, verified; applied there at 945da8f).
- atmos#224: C pointers under integer=32 (doom); answer relayed to doom; light pointer type asked to the author.
- PORTS.md sent to the other eight ports (sdl-pingus, sdl-snkrx, sdl-flare, sdl-tux, ray-lessmilk, pico-1oom, pico-frescogo, pico-slides): review the whole port against it and fix what was not done right, on their own; summaries to come.
- pico-slides review: 7 control variables found, 5 removed, 1 with the author (#116 there), 60/60 identical. PORTS.md: late joiners, toggles outside restarting loops, emptiness is data, sections for non-ports.
- pico-slides full review done: drawing tables built once per showing (6048155), words as slices (22e0c89); #116 with the author there.
- sdl-snkrx review: 58 state-variable kinds, 30 removed in 24 commits (47/47 identical), 18 left with the author there; PORTS.md notes added; atmos#225 (count of running tasks).
- ray-lessmilk review done (59185c1): 45 control variables in the JS originals, 12 left with the author (#20 there); tables per frame removed; C 85 lines; 36/36 identical. PORTS.md: do not edit sources while a suite runs.
- sdl-flare review (partial, b2cc2fa): ~35 state variables, 11 removed, traces identical; the enemy AI is with the author there (#33: keep traces vs relax). PORTS.md: explicit phases first, then ask.
- atmos-lang (2026-12-17): the author decided there that `pub` goes away in the events-with-a-source work (261217-handle.md, 261216-goto.md): data and events as `t.x`/`task.x`; nothing built; ~600 lines with pub in 11 ports/envs; transition still to decide; no port changes yet. IDIOMS and PORTS mention pub: to revise when it lands.
- doom milestone M2 (I1.2, a754100/1d19a1d): every door is a task with goto labels; thinker stub tied by a slot (handle); suites identical (21/19/21) and reload test identical to C; found the C save loses RNG indexes and targets (diverges at frame 274 with reloads). Next: lifts, ceilings, floors.
- ray-lessmilk: 0 control variables left (45 in the JS), questions settled by the author; one documented difference (Rabbits SPACE in a level change); games 3668 lines / 30337 tokens vs 3287 / 37669 JS (27ddbd1, 8c738ae).
- atmos-lang: session atmos-multi created (multiple arguments, plan 261217-multi.md). Events work (261217-events.md, c8896339) decided by the author: pub goes away at once (t.x / task.x); source events and labels as t::x; one value per event; await t gives v, await :any ts gives t, v, await :all ts nothing; one branch, one merge, ports break once; no port changes yet. IDIOMS and PORTS to revise at the merge.
- events (261217-events.md, 16bf7bbf), the author: E12 a task's event is @ (await @t :x, emit @t :x), :: only for labels/goto paths; E13 an emit with no @ is local to the task; E14 @:task invalid (32 lines in snkrx); E15 emit with a place has two audiences; E16 @tag/@n stay reaches; A5 no trace of pub/ret; A8 natives as places in this work (env-uv, env-iup later via atmos). Nothing built.
- sdl-tux review done (40cf660): badguy states as tasks, explosion/blocks/triggers/life as phases, C 114 lines; player kept as fields by the author ("1"); badguy class phases wait for label events ("2"); PORTS notes added; multi-value silent case sent to atmos-multi.
- sdl-pingus review done (137264d): pingu action as task state with request/reply events, level end on :pingu.out, scroll and music as tasks; demos 146/8/5 unchanged; nothing pending on the author; PORTS notes added.
- pico-1oom review done (d4ac87c..ff208c0): ~60 state variables found, 34 removed, logic loops calling the UI as tasks (#109, the author's "2"), all oracles identical; nothing with the author; PORTS notes added.
- pico-frescogo review done (e450cd9): state variables and clock/score polling removed (await of time, :placar event), goldens moved one frame with the author's approval; var saque kept (no key repeat flag, atmos#226). All eight ports reported.
- events merged (lang a18129be): pub gone, await t gives v, @t events, labels as events, natives as places; IDIOMS and PORTS revised to fields (task.x / t.x). Port migration to ask the author.
- events migration approved by the author ("A: 1"); sent to 10 ports (incl. pico-endless, milestone-only) and 7 envs (pico, sdl, ray, web, iup, uv, posix); iup/uv to propose natives as places to the author; frescogo told var saque goes after #226.
- IDIOMS: a field compared with a value goes in the pattern, a filter only for a computed condition (the author in env-iup#35, 94dd11e).
- atmos#227: tag(:x) == :x, proposed by the author in doom; sent to atmos-lang.
- the author in atmos: "multi merge" and #227 go ("quero que funcione o codigo"); both sent to atmos-lang.
- PORTS: no request/reply events; read the label or field (the author, "1"). sdl-pingus told to move would/order to state labels and show the code to the author there.
- atmos#228: a pipe per operand of an await combination (the author, env-pico); sent to atmos-lang.
- #227 merged (4794f540), relayed to doom. #228 evaluated: atmos-lang recommends no change (final value names the winner).
- #228 closed: the author in atmos-lang, "nao faca nada".
- atmos#229: pub back inside the task (pub.x, set pub = [...], emit @pub), t.x outside (the author); sent to atmos-lang.
- #229 decided: pub as self reference inside, t.x outside, spawn {} unchanged, at once; atmos-lang builds on a branch.
- #229 merged (2bbc8ab6, the author "sim" in atmos-lang); pub migration sent to 10 ports and 7 envs.
- sdl-flare PORTS review done (60e147f); told to replace its reply-payload emits by reads; PORTS section 10: uncapped wall time when no cap.
- pat-static (static pattern of ||): the author "Merge" in atmos; sent to atmos-lang, after the full gate.
- sdl-pingus: both migrations and would/order done (51e60aa); the author chose the field t.act (as in Céu), not state labels; PORTS line corrected.
- atmos#230: every dynamic value as a place (the author); sent to atmos-lang for evaluation.
- atmos#231: t ?? ::lbl:: (the author); labels kept in sdl-flare; sent to atmos-lang.
- inlining of one-expression funcs (for doom): the author "sim, faz o inlining num branch"; sent to atmos-lang.
- #231 decided in atmos-goto: t ?? ::lbl::, ::x:: as :tag.goto, data.path -> data.at; atmos-lang implements.
- inlining with vals: declined by the author ("2"); inline (one expression) pending his sim in atmos-lang; doom told.
- #231 merged (c2146385); migration sent to doom (does not compile), sdl-flare (data.path reads -> t ?? ::x::), pico-endless (saved paths). emit @t order: the author chose 1,2 with pruning (branch emitprune, merge pending).
- doom sight cost (~6,900 M, 200x C): the author "3", nothing now.
- PORTS section 0 "The idea of Atmos" (atmos-review draft 261218-atmos-idea.md); IDIOMS entry format. Open with the author: converting old entries, CI check tst/idioms.sh, process rule binding.
- atmos-native session created for #224 (the author).
- atmos-native: #224 naming decided (:native.resource, :native.pointer), prototype on branch claude/atmos224-ptr; atmos-tag unarchived (T1 fixed-index tags, T2 bit-prefix codes); atmos-values opened (value representation).
- PORTS section 0: the skeleton before the code is MUST (the author "3A").
- values-rename (84e60b00): the author "2": no migration sent; each port renames when it moves its lang pin.
- doom: a task born during emit @pool does not get that emit: by design (the author: "dois awaits diferentes (ou em loop) nao podem acordar na mesma reacao"); doom keeps its own loop for P_RunThinkers.
- IDIOMS.md converted: Id/Rule/Signal/Exceptions on all 66 entries (9 uncertain kept SHOULD), 6 obsolete examples fixed (pub, ::offered::, &[...], await value, -> vector -> run, field pattern).
- MIGRATE.md written: every breaking change since 2026-12-17, with silent ones marked and search patterns.
- IDIOMS: entry format matches the entries (title, then Id); 3 new MUST entries: phase-by-label, field-is-data, no-round-trip (the author).
- General review started (the author "Começa"): pilot env-ray then ray-lessmilk; 3A suspended in this phase.
- General review: the author "B,C,A vá em frente em sequência, sem interromper". Group B started: env-pico first (then slides, frescogo, 1oom, endless, env-web).
- Review env-pico done (b68fc365): migrate (65 C renames, 63 string comparisons -> is.deep, rocks ::done::), storm has_collided -> labels, test-idioms 0, SHOULD 572 -> 240. Note for the author: an operator for equal contents (60 is.deep in tests). Sent to pico-slides, pico-frescogo, pico-1oom, pico-endless, env-web.
- g15 merged (39cc55c3): a label emits only when marked `::x:: -> emit`; await @t ::x:: at an unmarked label is an error; no port change. atmos-sub created by atmos-lang.
- Review done: pico-slides (eebc468), env-web (ea14c53, ids as tags #88), pico-endless (c302f11, 14 plans equal). Language proposal for the final report (pico-endless D2): test a label of an enclosing/global task without an escape (S.planet kept as data).
- Review done: pico-frescogo (7ae1ba1; var modo and Sequencia -> labels; a silent string-identity bug fixed in serial.atm). Language proposal for the final report (frescogo D2, also hit by sdl-flare): allow a label after a declaration when no goto targets it (only ??/await), so phases after a task's setup can have labels.
- Review done: pico-1oom (b7dd0ee; 7 screens to labels, round-trip wheel event removed, RLE decoder by labels and goto; oracles identical). Group B complete. Proposals for the final report: a callback/context given with its data (1oom D4); a label after a declaration (frescogo D2, 1oom D6; MIGRATE note added).
- Review done: env-posix (docs only), env-iup (3a8b0d2+), env-uv (main; 42 await-statement fixed). MIGRATE 9.7: is.in with texts is by identity (silent); IDIOMS await-statement: pin at the await, unpin into the spawn.
- Review done: doom (01c9f86; 21 A_NIL_INIT, Glow/S15/S7/S3 to labels, 13 doubts kept conservative). Group C complete. Proposal for the final report (doom D6): a public C test that a task still runs in scope (a_task_running/a_status). Group A started: env-sdl first.
- Review done: env-sdl (a06340b), sdl-flare (55ebd52; ~440 string sites: 239 match cases became \{ is.deep(it, "x") } lambdas, enemy AI to labels). Note for the final report: the cost of qqbytes on texts read from data files (sdl-flare doubt 1, env-pico #94): an operator or match form for equal contents.
- Review done: sdl-snkrx (a14bb5a; stunned/silenced/aims/dashes to labels, Sorcery request/reply to label ::due::, 13 MUST fixed). field-in-pattern misses char literals: sent to atmos-idioms.
- IDIOMS: category-not-text (SHOULD, signal is.deep with a word), empty text #s == 0 (the author, from sdl-pingus).
- G17 merged (3ac27798, the author's "sim" in atmos-lang): a label after a declaration that no goto reaches is no error. Closes the final-report proposal (frescogo D2, 1oom D6, sdl-flare). MIGRATE note updated.
- sdl-flare (682f57f, the author's flag there): texts as tags at entry; ini.load gives sections and keys as tags, a new parse.tag converts enumerated values once; is.deep 470 -> 12 (real texts only). Plain+ASAN identical, 38 traces same, idioms 0 hits. The category-not-text idiom applied in full; weakens the final-report note on an operator for equal contents.
- General review COMPLETE: sdl-tux done (4e23f18; 73/73, ASan 73/73, idioms 0; 11 doubts; badguy phases to labels). Final report: 261219-review.md.
- sdl-tux applied G17 (323e5fb): BadGuy's kill in one branch, a label after the val; 73/73, ASan 73/73.
- pico-endless (133b513): all 45 prologue missions converted; 29 plans equal to the oracle (plain, ASAN), draws equal. Escort chain; new doubts D4 (flight abstraction), D5 (link order). No requests.
- atmos-threads: branch monitor (head 616941ea, from ce594c6d), the author's decisions of 12-19: monitor/unmonitor replace share/unshare (breaking); unmonitor closes at once; one condition per monitor (emit s inside lock wakes await lock s -> filter). ASAN make test green (1024), test-cfgs 96, TSan 0. Not merged: the author's go in atmos-lang.
- The author (2026-12-19): sugar for filters; sent to atmos-lang to evaluate the return of await/loop-on/await-lock 'until c' and 'while c' with it (value is the event; fixes old #146); cost, ambiguity, port sites.
- atmos-lang evaluated until/while after await patterns: recommends yes (same-line rule, last clause, lowered to loop+await, 18% cheaper than -> filter; 274 port sites, 23 while); await lock: no it, names only. Pending for the author: 2a it only / 2b it and the bound name.
- The author: until/while 2b (it and the bound name), in a branch; asks about until/while inside < > per alternative: sent to atmos-lang to evaluate before implementing that part.
- Merged on the author's 'sim' in atmos-lang: sub (11384754; ?? compares strings by content again, is.order, is.under/over, silent is.in flip and < of tags; MIGRATE 9 rewritten by atmos-lang) and monitor (a4249083; only env-pico astar uses share). MIGRATE: 9c monitors added, checklist refs fixed.
- atmos-lang: until/while 2b on branch awu (e89da3b7): predicate node, -16% vs -> filter, cases 1030 ASAN green; not yet IDIOMS/MIGRATE/gate. Inside < >: free at run time, but the parser needs c in parens; 0 port sites; recommends not now. Pending for the author: (a)/(b), and his 'sim' for awu in atmos-lang.
- The author: until/while inside < > not now (a); the ports wait for awu and migrate once (sub + monitor + awu).
- awu merged (eacbcc57, the author's 'sim' in atmos-lang): until/while after patterns. MIGRATE 9d and the IDIOMS header updated. Next: the ports migrate in small groups (sub + monitor + awu).
- atmos-idioms: MUST idiom await-until (the author) on claude/idioms-until, 299 hits; handed to atmos-lang, merges on his 'sim' there. MIGRATE 9d says MUST.
- env-pico merged astar and migrated to sub+monitor (main d76b47c4; 63 is.deep reverted, is.order; lang pin b7731eb0, before awu). Suite 81/81 plain+ASAN. New pin for the pico group and env-web: d76b47c4.
- The author: idioms-until 'sim' (relayed; atmos-lang asks him there); port migration (sub+monitor+awu) in 6 small groups, B: he checks after each. Group 1 sent: env-pico, pico-slides, pico-frescogo. Then: 2 pico-endless, pico-1oom; 3 env-ray, ray-lessmilk; 4 env-iup, env-uv, env-posix, env-web; 5 env-sdl, sdl-flare, sdl-pingus; 6 sdl-snkrx, sdl-tux, doom.
- Migration group 1 done: env-pico cf3ab142 (pin only), pico-slides e657154 (3 sites; 60/60), pico-frescogo 8513b97 (11 until, ?? back, 2 words to tags; 46/46). All plain+ASAN identical, test-idioms 0. Waiting for the author's check before group 2.
- The author: rename ::dead:: to ::void:: (and is.dead, error texts) so it is not confused with ::done::; sent to atmos-lang to evaluate.
- atmos-lang evaluated dead->void: yes; no clash (C void never reached); bug found: 'dead' not reserved as a label; ::dead::/:dead compile error with hint, is.dead raising with hint for one release; 11 port lines (doom 4, env-ray 4, lessmilk 2, sdl-tux 1) + env-sdl outputs; half a day. Groups 1-2 have no sites.
- Migration group 2 done: pico-endless 0e53718 (2 sites; 29/29), pico-1oom dda3259 (36 ?? back, 15 idiom-ok tag-not-string, 1 silent is.in bug fixed: tagged table; 3 until; all identical plain+ASAN). MIGRATE 9.7: tagged tables.
- The author: 'A': group 4 now (env-iup, env-uv, env-posix, env-web; sent); group 3 after the void merge, with void folded in.
- Migration group 4 done: env-posix 48292de (docs), env-uv 7090419 (16 ?? back, 3 until; 39 tests), env-iup 1434085 (+ #33 flake fixed) then 088da87 (the author: a list's :value is a number), env-web 1772485 (3 until, 3 ?? back; browser checks, site published). test-idioms 0 everywhere.
- void merged (96d3a579, the author's 'sim' in atmos-lang, no hints). PORTS ::void::, MIGRATE checklist refers to 9e. Group 3 ready (env-ray 4, lessmilk 2).
- Migration group 3 sent: env-ray, ray-lessmilk (sub+monitor+awu+void).
- Migration group 3: env-ray febace4 (4 void, 21 until; 59/59 plain+ASAN), ray-lessmilk 9afe4fd (2 void, 42 until/while; 36/36); lessmilk asked to repin env-ray febace4.
- Group 3 closed (lessmilk repinned env-ray febace4: 0fd403b). Migration group 5 sent: env-sdl, sdl-flare, sdl-pingus.
- env-sdl group 5 done (bef47dc; void texts, 1 until; 46/46). BUG from sdl-flare: 'val p = await :X until f(it)' gives nil when f exits by return (lang 7044fc00); sent to atmos-lang.
- gdone merged (611b8899, the author's 'sim' in atmos-lang): goto ::done:: in a task is return with no value. MIGRATE 9f. sdl-flare group 5: 7022c4d (12 ?? back, 2 is.order, 8 until; 38 traces), repinning env-sdl bef47dc.
- Migration group 5 done: env-sdl bef47dc, sdl-flare 73427dd (repinned env-sdl; 38 traces), sdl-pingus 4879a5a (5 ?? back, 1 is.order, 49 until/while; port traces unchanged). All plain+ASAN, test-idioms 0.
- gdlab merged (3168730e, the author's 'sim' in atmos-lang): ::done:: allowed as the last statement of a task. MIGRATE 9f. tend on hold (the author simplifies the rule).
- The author: task states as hierarchical tags (running, running.stacked, awaiting, awaiting.muted, running.muted, running.stacked.muted, done); option b; sent to atmos-lang to evaluate. Group 6 on hold until he says language changes are settled.
- The author: data.status gives :running, :running.stacked, :awaiting, :done; second value :muted or nil; read from the resume stack (fixes the par-branch defect); :suspended silent rename. Sent to atmos-lang to implement.
- tend merged (e3f42232): await true gone; breaks sdl-flare tst/engine.atm:24 and env-pico exs/storm/rain.atm:78 (held, the author: wait on language changes). status ready (dc730d30). The author: pub inside pin d = spawn {} stays the owner (B), sent to atmos-lang to evaluate, with spawn (task () {...})() as the way out (spawn task () {} () is a parse error today).
- The author: B for pinned spawn {} (pub is always the owner; spawn task () {...}() accepted for an own pub); atmos-lang implements in a branch. idioms-drop-until (until-in-loop removed) waits his 'sim' in atmos-lang.
- pubown (B) merged 0c32c42b: pub inside any spawn {} is the owner; own pub only by spawn (task () {...})() (the author's 6A: spawn task () {} () stays an error). idioms-drop-until merged 94e29641. MIGRATE 9g (tend), 9h (status), 9i (pubown) by atmos-lang. Group 6 still held.
- The author released: group 6 sent (sdl-snkrx, sdl-tux, doom; lang 53481da8, env-sdl bef47dc); sdl-flare and env-pico fix the 2 await-true sites (9g), env-pico drops val rect (9i).
- Migration group 6 done: doom 1ca2067, sdl-snkrx b2eea50 (84 until; idioms false positive fixed on claude/idioms-await-until), sdl-tux dbf025c (30 ?? back, 13 until). Fixes: env-pico fa2b9bf6 (9i birds), sdl-flare c53466b (9g engine). All plain+ASAN, test-idioms 0. All 6 groups migrated.
- The author distrusts content comparisons of texts: map in 261220-deep.md (64 lines, 27 groups, classes A content / B category / C empty), for a new session atmos-deep.
- atmos-deep map closed (G1-G5 decided by the author, plans 261220-deep.md, 261221-deep-pack.md): empty text by length; TRACE as numbers; the tag is born where the word enters (converters write tags; names not built as text); command words stay text (IDIOMS exception); combinations of settings: nested tables or a flat key tagged once, per site; sentinels: nil not text (doom slot, sdl-tux family), booleans as booleans (sdl-tux breakable). Relayed to the ports.
- Pin alignment done: all 17 on lang 6484b0a8 (envs: env-pico fa2b9bf6, env-sdl bef47dc, env-ray febace4), nothing differed. atmos-deep decisions applied: env-uv 431c4ae, env-web 49631f3, sdl-tux f7cf1a8/6dcfaa1/5a28c4d/999b1de, pico-1oom 9e36b69, sdl-pingus 64f64f8/b85fe25, sdl-snkrx e4a8998, env-iup fdcc974, pico-endless 4445a9f, doom 6548595.
- atmos-index closed (261221-index.md, 59e823c8): t[k] replaces t@k; f [..] is an index (call f <- [..]); [.[k]=v]; t[#], t[+], t[i,j]; @ only for places. Migration #10a: step 2 sent to atmos-lang (branch + rewrite script); step 1 (f [..] -> f <- [..], identical C) in small groups as before: group 1 sent (env-pico, pico-slides, pico-frescogo). The author's 'sim' for idioms-constants and idioms-natives relayed (he must say it in atmos-lang).
- Index: step 1 group 1 done (env-pico 0d7d4e15, pico-slides a07c3f7, pico-frescogo 1a84303; identical C). atmos-lang step 2 ready on local branch index (4a15fb89; etc/mig-index.py also rewrites f [..]); waits for the author to allow the push and confirm the error texts. The author: 'A': the remaining groups skip step 1 and run the step-2 script, one group at a time, he checks after each.
- Index step 2: group 1 passed on branches index (env-pico 974fffcf, pico-slides 023f078, pico-frescogo 0d01913; lang index 81a8ec0d). The author: '1, mandem fazer tudo e so te reportar no fim': sent to the other 14 at once (branch index in each repo, apps repin their env's index head before finishing, sdl-pingus tool patch), one reply each at the end.
- Index step 2 done in all 17 (branches index; unknown 0; all checks identical). Sent to atmos-lang with 3 script issues (t @ (e) with spaces; .md repo@commit refs and prose; old saves with @(:k)=v). Merge waits the author's 'sim' in atmos-lang; then the ports merge their index branches and pin lang main.
- Index merged to lang main (7ea6fa5f, main 35b026a0, the author's 'sim' in atmos-lang). Sent to all 17: bring index into main, pin lang 35b026a0 (apps: their env's main once merged), rerun checks, one reply each.
- Index migration COMPLETE: all 17 on main with lang 35b026a0+ (env-pico de2c6d7f, pico-slides 0ffe348, pico-frescogo da98af1, pico-endless 50ab330, pico-1oom 971dc9c, env-posix fdb12eb, env-iup 133d4e6, env-uv 30d10ff, env-web dbd6236, env-ray 8da08f8, ray-lessmilk 2306bfb, env-sdl e959650, sdl-flare baaf997, sdl-pingus f560156, sdl-snkrx 07e002a, sdl-tux 7a1c2cf, doom 05b742e). Pool order decided (261221-pool-order.md) and sent to atmos-lang to implement.
- Pool order on lang branch pool (3d44611f), with A.2 revised (a task enters its pool when its first step ends; silent for every pool, MIGRATE 9k.1). Sent to the 16 active ports to run their suites on it without committing; ray-lessmilk also tries the order (MvP, Save the City). Merge waits the results and the author's 'sim' in atmos-lang.
- lang pool (3d44611f): all 16 active ports identical, plain and ASAN; none depends on a task's first step. ray-lessmilk: MvP order reads well; Save the City with a top pool makes the city two tasks (reopens B? asked to the author). Merge waits his 'sim' in atmos-lang.
- Pool order B kept (the author: 'A'): no moving of tasks between pools; Save the City stays as in lessmilk main.
- pool merged to lang main (2907b6cf, the author's 'sim' in atmos-lang). ray-lessmilk asked to pin it and adopt tasks(40, f) in Man vs Penguins.
- atmos-concat closed and archived (the author: 'peça pra arquivar esta sessão'): decisions in TODO-concat.md, brought to main from claude/atmos-concat (2546883c); implementation with atmos-lang, which first counts the port sites where <++/++> receives a table with keys.
- Merged on the author's 'sim' in atmos-lang (main 3d1d76aa): until-lambda (422cac07; a lambda after until/while is called with all values of the event) and concat (1825cf1f; MIGRATE 9l, 9l.1 silent, 0 sites on the ports' mains). Port suites not run on it yet; pins of 15 ports still before pool.
- The author: 'sim, alinha os pins de todos' (2026-12-22): 17 repositories and the new session pico-lessmilk (session_011eECohLm4zty7zj837Suf4) asked to pin lang 362e041a (envs: env-pico de2c6d7f, env-sdl e9596501, env-ray 8da08f8c, env-iup 133d4e60, env-uv 30d10ff6, env-posix fdb12eb4); one reply each.
- Pin alignment COMPLETE (lang 362e041a, 2026-12-22): env-pico b938ab3a, env-sdl 3032ecc, env-ray 6ffab67, env-iup 687f676, env-uv 3f06288, env-posix 820e853 (the author's 'Sim' there), env-web 349c668, pico-slides 2a9d1d0, pico-frescogo 6f7f946, pico-endless 0bc93c3, pico-1oom f80dbdd, ray-lessmilk 6226b84, sdl-flare c43fc77, sdl-pingus 08e9553, sdl-snkrx 2cebb78, sdl-tux 8dacd44, doom c516551. No code change, all identical plain and ASAN, test-idioms 0. pico-lessmilk has no pin; checked on the same lang (21 comparisons equal, ASAN clean), one edit for 9l (`[] <++ obj`, c9a601a), 6 idiom hits as before. Its remark on 9l: `obj <++ dst` as the last line of a task makes obj the value of the task ("invalid escape : table pinned" in a caller with obj pinned in an inner block); `set obj ++= dst` has no value.
