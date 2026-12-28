# Items of the session `atmos-lang`

The sequence of `atmos-lang` (`atmos-lang#N` from outside). The session
`atmos` has its own, in `ISSUES-atmos.md` (the author, 2026-11-25:
"Aqui tb deve ser diferente do lang"). `#120` to `#124` were used by
`atmos` by mistake and are now `atmos#1` to `atmos#5`: they are not
reused here, `atmos-lang` continues from `#125`.

Every item, by its number. A number is never reused nor
changed: an item that closes, or that moves to another session, keeps
it. Inside this session an item is `#N`; from another session it is
`atmos-lang#N`. The convention is `#71`, and is in `TODO.md`, "Standing
rules". The details of the open ones are in `TODO.md`.

States: **open** (waits for the author here), **work** (known, not
started, no decision needed), **moved** (another session handles it),
**done**, **closed** (settled with no change).

| # | Item | State |
|---|------|-------|
| 1 | `await` over a pool with a condition ("a pingu enters my zone") | moved: `atmos-pool` |
| 2 | Phases inside a tick, instead of the order of creation | moved: `atmos-pool` |
| 3 | 32-bit reals | done 2026-11-19 (4565af1, the build option `ATMOS_REAL=float`, chosen by the author in `sdl-tux`); what follows moved: `atmos-float` |
| 4 | An `emit` that names its receiver, instead of `emit @2` | closed 2026-11-26 by the author in `atmos-pool` ("ok"): the premise was wrong (a `watching`, a `par` or a `spawn {}` does not change the level of `emit @n`, which counts named tasks only); no change of the language; a clause in the manual ("Emit") and the case `emit-level-01`, merged |
| 5 | An optional `task main` as the entry point | closed 2026-11-17: no (decided in `atmos-envs`) |
| 6 | The event of termination of transparent blocks | done 2026-11-23: `blocks` merged by `atmos-blocks` as 95946fe on the author's "#2a" (atmos-blocks#2); measured by `atmos-lang` on 8801b76 (same code): port diagnostics and C identical, sdl-pingus passes, a loop of `par :all` twice as fast; the ports told |
| 7 | Iterating a tagged table gives the field `tag` | closed: kept, as the reference |
| 8 | `await x` needs `await(x)`; `loop n {}` is not a counted loop | closed: became #31 |
| 9 | Indexing a string is an error (the reference gives `nil`) | closed: kept |
| 10 | The names `:value`, `X.nin`, `include` | closed; later `:value` became `:atmos` and `X.xin` became `X.in` (2026-11-17) |
| 11 | Mouse events in `lib/sdl.atm` | closed 2026-11-16: the library left for `env-sdl` |
| 12 | Tweens and springs as a library | work |
| 13 | The trace of an error with the tasks it crossed | done 2026-11-20 (main f52579e, the branch `lang`; approved by the author, `#99a`) |
| 14 | `X.dump` with indentation | closed: not until someone needs it |
| 15 | Faster compilation (24 s in Pingus) | work |
| 16 | Slimmer `ATask` and `ANode` | closed: not now |
| 17 | The examples of `pico-sdl` | done by `env-pico` |
| 18 | Branch `trails` | done 2026-11-15: deleted by the author |
| 19 | Branch `ccr-566b5373-ag7186` | done 2026-11-15: deleted by the author |
| 20 | Images and sounds of Rocks in this repository | closed; Rocks left for `env-sdl` on 2026-11-16 |
| 21 | Three changes of style in the port of Rocks | closed: kept |
| 22 | Mark the plan of Pingus as done | open: the author tests the game first (`sdl-pingus` gives him the steps) |
| 23 | Pingus still uses workarounds no longer needed | done 2026-11-18 by `sdl-pingus` |
| 24 | The README of Pingus points its plan to an old branch | done 2026-11-15 |
| 25 | The session of SNKRX waits for an answer | closed: moved to the table of sessions |
| 26 | The session of Flare: three items to confirm, a permission | closed: moved to the table of sessions |
| 27 | SuperTux, taken up again as `sdl-tux` | moved: `sdl-tux` |
| 28 | The session of pico waits for an answer | done by `env-pico` |
| 29 | The dynamic slot: SNKRX | closed: chosen |
| 30 | The C/C++ slot: Flare (Doom was added) | closed: chosen |
| 31 | `await x` for a variable or a field | moved: `atmos-args` |
| 32 | `await :all ts` on an empty pool never awakes | done 2026-11-18 (`cab49e2`) |
| 33 | Time emitted to a pool or a task (slow motion) | decided 2026-11-26 by the author in `atmos-pool` ("#33a, mas colocar a opcao #33b em TODO na sessao atmos-lang"): `#33a`, not now, the global factor of the environment stays; `#33b` kept as future work: `emit @ts (dt)` / `emit @t (dt)`, time passes only for the timers under the target (the case is the slow motion of SNKRX; the nearest timer `CLK_MIN` would be per subtree; open: which clock an `await 1s` listens to; today `invalid emit : expected global`; departs from the reference; worth it when a second port needs two clocks; `261120-pool-proposals.md`, section #33) |
| 34 | A constructor nested in a pinned one is not pinned with it | done 2026-11-15 |
| 35 | Performance (dispatch of events, tables, small tables) | work |
| 36 | A `spawn` that dies with its block, silently | done 2026-11-14 (session `spawn-check`) |
| 37 | Doom: how far to go after the flow of the game | moved: `doom` |
| 38 | The paper on structured reactive concurrency in games | moved: `paper-games` |
| 39 | `grab` and `context` (issues 22 and 21 of `atmos-lang/atmos`) | moved: `atmos-grab`, `atmos-context` |
| 40 | The rules of `pin` | moved: `atmos-pin` (2026-11-18) |
| 41 | The escape error does not say what escaped | done 2026-11-15 |
| 42 | The environment for IUP | moved: `env-iup` |
| 43 | The environment for libuv | moved: `env-uv` |
| 44 | `await(n, :e)`, an await with a count | done |
| 45 | A snapshot of the tasks by the runtime | open (to talk about; Doom is the case) |
| 46 | The vocabulary of the events of an environment | done 2026-11-17 (decided in `atmos-envs`; the order inside a frame stays there) |
| 47 | The binding of raylib and its games share one repository | moved: `atmos-envs` (its A5) |
| 48 | A `skip` for loops | done 2026-11-14 (session `skip`) |
| 49 | The picture of the organization and the social preview | open: the author's to do, in the settings of GitHub |
| 50 | (not recorded: used in the conversation before this list had it) | closed |
| 51 | One shared environment for SDL | closed: became #55 |
| 52 | Environments this backend lacks: the browser, embedded boards | moved: `atmos-envs` (its A7); the ESP32 is #70 |
| 53 | (not recorded: used in the conversation before this list had it) | closed |
| 54 | The assets of Lessmilk have no known license | open: ask Thomas Palef (the author's to do) |
| 55 | The three SDL games use the environment `env-sdl` | moved: `env-sdl` |
| 56 | Whether `raylib.atm`, `rl`, `:rl.` follow the name `ray` | moved: `atmos-envs` (decided with #46: one vocabulary; `env-ray` renames) |
| 57 | Two environments in one program | done 2026-11-17 (`atmos.env`, `81986e7`); what is left is in `atmos-envs` |
| 58 | `test` blocks to test a game | moved: `atmos-envs` (its A3); see #72 |
| 59 | How a program selects its environment | moved: `atmos-envs` (its A4) |
| 60 | Where the exception of `emit @t` goes | done 2026-11-25: to the emitter, as main already did (the author in `atmos-pool`: "Confirmo"); the manual paragraph and the cases merged as 7af7971 |
| 61 | Master of Orion (`pico-1oom`) | moved: `pico-1oom` |
| 62 | A task whose value is dropped outlives its block | done 2026-11-15 |
| 63 | A `pin` of a task that ends a loop body is not flagged | moved 2026-11-20: `atmos-pin` (asked to prepare it on `pin`) |
| 64 | An architecture of snapshots and commands | moved: `paper-snapshots` |
| 65 | `t@0.x` does not compile | done 2026-11-20 (main f52579e, the branch `lang`; approved by the author, `#99a`) |
| 66 | A paper on `pin` | moved: `paper-pin` |
| 67 | A paper on snapshots and commands | moved: `paper-snapshots` |
| 68 | FrescoGO! over pico | moved: `pico-frescogo` |
| 69 | The six exit names as keywords of the lexer | done 2026-11-20 (main 61979ce, the branch `args`; approved by the author, `#99a`) |
| 70 | Atmos on the ESP32 | moved: `env-esp32` |
| 71 | The numbering of items: `#N`, never reused, for everything put to the author | done 2026-11-18 (this file) |
| 72 | The tests of the projects with `test` blocks and emits: what still needs a trick | open (answered on 2026-11-18; the adoption is `atmos-envs`, its A3) |
| 73 | Two branches with nothing outside `main`, to delete: `lang` `ccr-6e380402-ae5ue6`, `sdl-pingus` `ccr-d59a6b51-1a4san` | open: the author's to do (a session cannot delete a branch) |
| 74 | No port has a `test` block: the twelve drive their tests from outside, with about ninety environment variables | open (remark; follows `#76`) |
| 75 | What a `test` block cannot do alone: keep the environment from opening a window or sound, set polled input, read pixels, reach a C callback | open (the adoption is `atmos-envs`, its A3) |
| 76 | A pilot: one port moves one test from a variable to a `test` block, to measure what is left | done 2026-11-19 (`sdl-pingus#15`, its `tst/bomber-test.atm`): logic, time, frames, keys work with `test` and emits; left: window and audio under `-t` (`atmos-envs` A3), switches read with `getenv` |
| 77 | Merge of `pin` b80bcd1 (`atmos-pin#11`: the warning of a pin given away sees `until c, v` and `while c, v`) | done 2026-11-19 (907fee9; approved by the author) |
| 78 | The trick left by the pilot `#76`: the environment opens a window and the audio also under `-t` | moved: `atmos-envs` (its A3) |
| 79 | What a test may want to set must be a parameter or a global, not `getenv` | open (remark; for the convention of `atmos-envs`) |
| 80 | The 25 sessions of the project awakened at the author's request | done 2026-11-19 |
| 81 | Merge of `pin` (`atmos-pin#1`: `set :out`, and the use of finalized data is an error) | done 2026-11-19 (tip 64005fd merged; approved by the author in `atmos-pin`, "Pode juntar o #1 à main"; suite and 12 ports pass) |
| 82 | The measurement of the branch `args` 6ba7568 on the ports (`atmos-args#3`): 2100 of 2105 trees identical, 5 files of `env-pico` become an error (`key = f [...],` in a table) | done 2026-11-19 (sent to `atmos-args`; the design is its) |
| 83 | The 25 sessions awakened a second time at the author's request | done 2026-11-19 |
| 84 | The second measurement of `args`, at 823d843 (single-atom rule, `atmos-args#8`): trees and generated C identical for all 2105 files of the ports | done 2026-11-19 (sent to `atmos-args`; the merge waits for the author there) |
| 85 | Three findings of the board build of `env-esp32`: no `nanosleep` on the host, a manual example that leaks, warnings of `-Wall` in the generated C | done 2026-11-19 (ee17162 `ATM_NO_CLOCK`, dc94c6f `a_set` in the manual, 7b0bf06 `A_UNUSED`) |
| 86 | Merge of `args` 823d843 (`atmos-args#6`: `f x`, `f t.x`, `f 10`, `await t`) | done 2026-11-19 (approved by the author in `atmos-args`, "Ok, lá"; suite passes after the merge) |
| 87 | The rules of `pin` declared stable by the author (`atmos-pin#9`): told to the 14 ports and the 6 language sessions | done 2026-11-19 (`TODO-pin.md`, section "Stable", on main 71f7d17) |
| 88 | How `#58` was settled: the language side closed with no change, the adoption by the environments is not done | done 2026-11-19 (answered; the author asked for the adoption proposal, requested of `atmos-envs`, its #3) |
| 89 | Configurable real and integer types for other systems (ESP32, Arduino) | moved: `atmos-float` (`261119-float.md`) |
| 90 | Is the await over a pool with a condition (`#1`) still pending? | answered 2026-11-19: yes, in `atmos-pool`, waiting for the author's choice (`#1a` recommended) |
| 91 | Explain `#60` (where the exception of `emit @t` goes) | answered 2026-11-19 with a program run on main; the decision stays `#60`, in `atmos-pool` |
| 92 | A loader of data that accepts names, `loadx` (the author, through `pico-slides`) | done 2026-11-20 by `atmos-loadx`: `X.loadx(s)` on main (d27805c), names as values with a deep copy per use, no spread; suite checked here |
| 93 | The measurement of the branch `float` 3bec041 (`ATMOS_INT`, `ATMOS_TIME`, libraries built on demand) on the ports, default configuration: nothing changes | done 2026-11-20 (sent to `atmos-float`; the merge waits for the author there) |
| 94 | The branch `float` merged by `atmos-float` (692af43: `ATMOS_INT`, `ATMOS_TIME`, libraries on demand): main checked, the 15 ports and the 8 language sessions told | done 2026-11-20 |
| 95 | Work with no input: review every session and propose work that needs no decision of the author; the sessions may also go on with their own suggestions | done 2026-11-20: rule written (`TODO.md`, "Standing rules"); proposals sent to the 28 sessions; here, `#13` and `#65` prepared on the branch `lang` |
| 96 | The cost of a broadcast: about 180 instructions per emit for each task that awaits another event (measured by `doom`, its program e40); an index from the tag to the trails that await it would remove it, keeping the order of awaking | open: after the branches that change `rt/task.c` (pool, grab, context) merge; `doom` also measured its variant with a door and the zombieman as tasks: 711.7 M against 263.4 M instructions, about 40% in the traversal, and 2.2 thousand per directed emit into nested awaits |
| 97 | `atm_emit_to`: an exit raised by a task that the emit ended outside the target was lost (reported by `env-uv`) | done 2026-11-20 (7e3b7b5, case `env-emit-to-02`) |
| 98 | A warning for a binary operator at the start of a line (`x` then `-1` is `x - 1`; reported by `doom`); the row is in the manual, "Ambiguities" | open (the author's; recommended: no warning, the row is enough) |
| 99 | Branches ready and measured, waiting for the author's merge | open: `lang` and `args` merged on 2026-11-20 (`#99a`). Left, his: `float` (the variables renamed; asked there), `pool` (now 9199baf; `#60` no longer for merge, see `atmos#2`; the grid; `find`/`filter` split off to `pool-find` 0c1a6ec, for `atmos-iter`), `context` (merged 2026-11-22 by `atmos-context`, b71fbe4, on the author's "merge"; measured by `atmos-lang`: generated C of the 2197 port files unchanged, cases, golden, 48 configurations and sdl-pingus pass), `grab` (merged 2026-11-22 by `atmos-grab`, f416c03, on the author's "aprovado": `toggle` replaced by `mute`, `stage`, `solo`; the ports to rewrite are `#115`) (breaks a parameter `grab` of `env-sdl`), `envs` (two designs), `pin-out` (`#102`), `oo` 895aedd (clauses by tag, a prototype; no port changes). Merged 2026-11-22: `iter` (by `atmos-iter`, 7c64f69, the author's "Sim para ambos") and `tag-rebased` (by `atmos-lang`, 98e4787, the author's "Sim" in `atmos-tag`; same diagnostics and C on the 2197 port files, sdl-pingus and sdl-tux suites identical; 15 ports told); `blocks` merged 2026-11-23 (95946fe, the author's "#2a"); 2026-11-25: `oo` merged (9c6458f, "#7 sim"), `pool` merged as docs and cases (7af7971; the grid moved to `pool-grid`, not for merge) |
| 100 | Merged with no input, as defect fixes, documentation and tests: `atmos-loadx` (the include that is not a file), `atmos-oo` (the table idiom in the manual), `atmos-pin#7` (the two leaks of the cycle collection) and `#12` (a warning, no port gets it), `atmos-envs` (the manual on environments); main 8c46149, suite and sdl-pingus pass; the ports asked to run their suites on it | done 2026-11-20; confirmed by the author on 2026-11-20 (`#100a ok`): the warning of `atmos-pin#12` and the paragraph of `atmos-oo#3` stay |
| 101 | The frame loop of `sdl-snxkx` about 12% slower since the ceiling of 2026-11-17: `a_unname_x` called for every slot of a block at the end of each step | done 2026-11-20 by `atmos-pin` (#14, main 23a063e): the slots are tested inline |
| 102 | `set :out` written in a function or an `if` is cleared when that block ends, silently (`atmos-pin#16`) | the author chose `#16b` (the place lasts until the value ends) in `atmos-pin`, 2026-11-21; `pin` 319c947 measured (no port changes, no cost); the merge into main asked to him here as `#110` |
| 103 | The command line of the language (asked by the author) | moved: `atmos-cli` (`261120-cli.md`) |
| 104 | Explain `find` / `filter` of `atmos-pool` | answered 2026-11-20 |
| 105 | The measurement of `float` 1bb1edf (the variables renamed: `ATMOS_FLOAT`, `ATMOS_INTEGER`, `ATMOS_CLOCK`): the default build is untouched (2197 files); `sdl-tux` (three scripts) and `env-esp32` (its Makefile) set the old names and must change at the merge | done 2026-11-20 merged 2026-11-21 (d19d40f) |
| 106 | A library for iterables, instead of `find`/`filter` as globals; iterators, loops and functions to be organized (asked by the author) | moved: `atmos-iter` (`261120-iter.md`) |
| 107 | Archive `atmos-args` (asked by the author in it) | done 2026-11-20: checked in its transcript, all closed, branch equal to main |
| 108 | The C names renamed too on `float` (`A_TIME_US` to `A_CLOCK_US`, `AReal` to `AFloat`, the `-D` macros): seven repositories would fail to build | done 2026-11-21: `float` merged by `atmos-float` (d19d40f) after the seven were ready (six compatible on their main, sdl-tux pushing at the merge); suite and sdl-pingus pass on it (with env-sdl at 94cb414 or later); every session told |
| 109 | The branch `blocks` d2825ef (the author's `atmos-blocks#1a`: the end of a transparent block is no longer an event; a `par` is woken directly) measured: no port changes (2197 files; no `await true`, `:xtask` or predicate over any event in the ports); sdl-pingus passes; a loop of short blocks with 30 idle tasks about 8 times faster | done 2026-11-21 (sent to `atmos-blocks`; the merge waits for the author there) |
| 110 | Merge `pin` 319c947 (`atmos-pin#16b`) into main | done 2026-11-21 (a80a77f; the author approved it in `atmos-pin`, "Pode juntar a main o #16"; suite and sdl-pingus pass); sdl-flare and sdl-snxkx told |
| 111 | Merge `pin` (`atmos-pin#17`, the ceiling only on the value, and `#3`, `ATMOS_PIN=unchecked|off`), approved by the author in `atmos-pin` | done 2026-11-21 (34c381b), after the warning of the on-demand build was fixed (0228ece); suite from clean and sdl-pingus pass; the ports asked to run their suites |
| 112 | Are `grab` and `context` used in any project? No: both are only on their branches, with reduced copies of the cases | answered 2026-11-21; `#112a` approved by the author: the real cases rewritten on branches of the ports (sdl-snxkx: the shop with `grab`, the stars with `context`; env-iup: the dialog of 7GUIs with `grab`; env-pico: the current layer with `context`), not merged, reported to the sessions of the features. Done 2026-11-21: sdl-snxkx exp-grab 1167084 (the shop no longer buys behind the modal; +8 lines; misfits reported) and exp-context 88da713 (canvas switches 24.72 to 4.86 per frame; +16 lines) |
| 113 | Merge `pin` (`atmos-pin#18`: the collection of unpinned cycles removed in every mode) | done 2026-11-21 (f999c52; the author in `atmos-pin`: "#18. Sim, main", "Checagem sai de todo modo"); suite, 48 configurations and sdl-pingus pass; the ports asked to run under ASAN for leaks |
| 114 | Merge `pin` 443736c: `atmos-pin#19` (a warning for `var g` holding a function that refers to `g`), `#23` (`set :out pub = v`), `#29` (the manual: deterministic reference counting is part of the semantics) | merged 2026-11-22 (author: "merge"), 0b5b8ad: cases 463, golden 443 with ASAN, 48 configurations, no new diagnostic on the 2197 port files, sdl-pingus passes |
| 115 | The ports rewrite for `mute`, `stage`, `solo` (lang main f416c03): 7 sessions told on 2026-11-22 with their lines: env-ray (21 files, 17 toggle lines), sdl-pingus (4 files, 3 lines, 2 emits), sdl-snxkx (2 lines, 6 emits), env-sdl (2 files), env-pico (2 files, 2 emits), ray-lessmilk (a local `mute`), doom (a local `stage`) | done 2026-11-22: all 7 rewrote and pushed (doom 9182b14, env-sdl, env-pico 1e68b0c6, ray-lessmilk c9284df, sdl-snxkx 2b41ab0, sdl-pingus 4aed063, env-ray 4c713f2), each with its suite identical on the new main; checked by `atmos-lang` on the updated clones: no `toggle` left, no syntax error under main, sdl-pingus suite passes |
| 116 | Slices: `#116a` `vector.sub` (a copy), `#116b` a syntax `t@(i, j)`, `#116c` a view with no copy | decided 2026-11-22, the direction `#116c` (his words: "Crie sessão atmos-slices. A ideia é não ter cópia"); moved to `atmos-slices`, material `261122-slices.md` |
| 117 | `atmos-iter` merged `#21a`/`#22b` (a8f067b: `iter.map` raises on nil; a loop may assign the keys it walks) on the author's choice of options, with no explicit approval of the merge | decided 2026-11-22: it stays (his answer: "#117 sim"); measured: 48 configurations, no port C changes |
| 118 | `env-js` or `env-web` | answered 2026-11-24: `env-web` (the author created `ia-atmos/env-web`; session `env-web`) |
| 119 | A new session `atmos` that manages all the others; `atmos-lang` keeps the implementation | decided 2026-11-24 (his answer: "Ok"); session `atmos` created, handoff `261124-atmos.md`; from `#120` this index is kept by `atmos` |
| 125 | Where `atmos-lang` reports its measurements and merges, now that `atmos` manages | decided 2026-11-25 (his words: "Relatos aqui somente, exceto quando precisar reportar pra gerente"): to the author here, in `atmos-lang`; to `atmos` only what the manager must act on |
| 126 | `string.format` takes `%u` (asked by `pico-1oom`, which used `%d` in about 6 places) | decided 2026-11-26 (his answer: "#126 sim"); done on main: `rt/lstring.c`, the manual, case `string-format-u-01`; `pico-1oom` told |
| 127 | `emit @x` with `x` nil delivered to the whole current task (nil was the default target); asked by `sdl-snxkx` | decided 2026-11-26 (his answer: "Sim"): a target that evaluates to nil sends to no one; merged (branch `emit-nil`, case `emit-nil-01`); `sdl-snxkx` told |
| 128 | `set t@# = v` on an empty vector wrote the index `-1` | decided 2026-11-26 (his answer: "Erro"): an error, `invalid index : no last element`; done with `#129` |
| 129 | Merge of the branch `at-err`: `#128`, and `spawn @p` with `p` nil as an error (his proposal: "Erro, assim como spawn @nil") | decided 2026-11-26: merge, with `set t@# = nil` on an empty vector kept with no effect (his choice); merged; cases `index-last-err-01`, `spawn-pool-err-01`; the ports told |
| 130 | A third element of a range is silently ignored (`(0, 10, 2)` walks by 1); the author asked, in `sdl-pingus`, for a descending range or a step | decided 2026-11-26 (his answer: "#130. sim"): `(a, b, s)` is the step, in loops and `iter`; no drift for floats; step 0 is `invalid loop : step is 0`; merged (branch `step`, case `loop-step-01`); `sdl-pingus` told |
| 131 | `t@(k)` with a plain name where `t@k` would do: 5229 uses against 1188 of `t@k`, almost all in `pico-1oom` (4971) and `sdl-snxkx` (147); the author asked in `sdl-snxkx` ("Pq usar T@(i) em vez de T@i? Tem como avisar pra cima sobre isso?") | decided 2026-11-26 (his choice: "Uma nota no manual, e os dois portes reescrevem"): the manual says `t@i` is the idiom for a name and `t@(e)` is for an expression; `pico-1oom` and `sdl-snxkx` told to rewrite (a mechanical substitution, checked by an identical generated C) |
| 132 | The value of a `watching` that ends by its condition is the value of the condition (the time past a timer), not `nil`, so `val res = watching 5s {...}` cannot tell a timeout from a result (`env-uv#14`) | prototype approved 2026-11-26 (his answer: "Sim, na ordem do catch"): `val ok, v = watching P {...}` gives `true` + the values of the block, or `false` + the value of the condition; `par :any` and `loop` unchanged. Branch `watching` (00631c4), case `watching-val-01`; suite with ASAN, 48 configurations; 2308 port files: no new diagnostic; 22 places where a `watching` has a destination: 7 use the value (doom `fi.atm:381`, `flow.atm:269`; sdl-pingus `game/objs/guillotine.atm:7`; pico-frescogo `frescogo.atm:437`; env-sdl `exs/rocks/battle.atm:55`; env-pico `exs/rocks/battle.atm:56`; env-esp32 `app/wifi_sta.atm:23`), 15 are the last statement of a task whose result no one takes; sdl-pingus and env-sdl suites pass with their line rewritten. merged 2026-11-26 as 80ed120 (`#133`); the ports told, each with its lines |
| 133 | Merge of the branch `watching` (`#132`) | decided 2026-11-26 (his answer: "#133: merge"): merged as 80ed120; suite with ASAN passes on `main` |
| 134 | Performance against Lua 5.4 (`paper-pin#17`, his question there: "Atmos continua pior. Não tem como melhorar?"): diagnosis given (the cost is the trips of each value through memory and the table paths, not the number of instructions); `perf2` merged as e687bd2 under `#95` (values stored field by field; a scalar operator writes the variable); numbers in `papers/pin-bench/micro/`. Asked: go on with the fast path for fields and vectors? | decided 2026-11-26 (his answer: "continua"): branch `perf3` (inline `a_index` and `a_setindex` for a place that exists) merged under `#95`: n-body 2.12 to 1.41 s (Lua 0.82), fannkuch 0.46 to 0.35 (Lua 0.19); numbers in `papers/pin-bench/micro/README.md` |
| 135 | In `loop m on :E until c`, the filter cannot name the event as `m` (`sdl-pingus#39`, sent at his request): one event has two names on a line | prototype approved 2026-11-26 (his answer: "#135 sim recomendacao. Deixe o outro item para depois."): only in `loop x on`; the variant `val e = await ... until e...` is left for later. Branch `on-name`, case `loop-on-name-01`; no port file changes its diagnostics or its C; merged 2026-11-26 as 9d4561a (`#136`); `sdl-pingus` told |
| 136 | Merge of the branch `on-name` (`#135`) | decided 2026-11-26 (his answer: "Sim"): merged as 9d4561a; suite with ASAN passes on `main` with `perf3` |
| 137 | The variant left out of `#135`: `val e = await P until e...` | prototype approved 2026-11-26 (his answers: "O val/until está implementado ou não?", then "Sim agora"): in a declaration whose value is an `await`, a predicate that is an expression may name the event as the first name declared; a `set` is unchanged. Branch `await-name` (ee5a845), case `await-name-01`; suite with ASAN, 48 configurations; no port file changes its diagnostics or its C. merged 2026-11-26 as 82560da (`#138`) |
| 138 | Merge of the branch `await-name` (`#137`) | decided 2026-11-26 (his answer: "#138 merge"): merged as 82560da; suite with ASAN passes on `main` |
| 139 | A tag is a string, so `v ?? :T` is also true for the string `'T'` (`pico-slides#82`; his question there: "Tag poderia ser um tipo novo? Ou um subtipo? string.tag?"). Answered in `pico-slides`: a new type is cheap in the runtime and a migration of every environment and port (tags built as strings in C, about 360 comparisons with string literals, `type(v) == 'table'`, `X.dump`/`X.load`); a subtype of string cannot work with interned strings (`'List'` and `:List` are one object); today `v ?? :T []` asks for a table tagged `T` | decided 2026-11-26 (his answer: "Mantém tag igual a string. Usar o seu truque por enquanto. Manter a ideia de outro tipo ou subtipo aqui registrada"): tags stay strings; the idiom `v ?? :T []` is in the manual ("Equivalence") and sent to `atmos` for IDIOMS.md. **Kept as an idea (future work): a tag as its own type, or a subtype of string**, with the costs above; to plan, if ever, as one migration with `atmos` |
| 140 | `v ?? :T []` builds and frees a table at each test: the compiler could test a constant tagged-table pattern with no allocation (no rule changes) | decided 2026-11-27 (his answer: "#140: nao. Essa recomendacao vai sair dos idioms"): not done; `atmos` told that the idiom `v ?? :T []` leaves IDIOMS.md |
| 141 | `await X op e` with no parentheses reads as `(await X) op e` with no diagnostic (`pico-frescogo#29`, `atmos#33`: `await CONF.radar.resaque * 1ms` waited about 1 us); `await a \|\| b` is already an error; no port file has the form (2217 files scanned) | asked 2026-11-26; his question "#141 como é com chamada de função?" (the same: `f x + 1` is `f(x) + 1`, documented, silent); decided 2026-11-27 (his answer: "Erro nos dois"): `f x op e` and `await x op e` with no parentheses are errors (`invalid call|await : use parentheses to disambiguate`). Branch `bare-op`, ast tests `call-jux-err-1` to `3`, `await-err-6`/`7`, case `call-jux-err-01`; suite with ASAN, 48 configurations; no port file has the forms (2308 files, diagnostics identical). merged 2026-11-27 (`#145`) |
| 142 | Moved from `atmos-context#16` (the author there, 2026-11-27: "Deixe parada. Mova issue para atmos-lang."): (1) aborting a pool inside a context switches once per task (each aborted task runs its defers inside the context, then `ctx_here` goes back: 10 tasks = 10 enter/leave pairs; the lazy switch of the emit traversal, LAZY in rt/task.c, is not used by abort); env-pico `tst/ctx-layer.atm` (2026-11-22): 64 switches in 20 frames, 22 from `:quit` aborting a pool of 10; fix: defer the switch back until the abort of the pool ends, as emit does; (2) `ctx_chain` walks from the trail to the root on each resume while any context is alive (could be cached at spawn; delicate since `atmos-context#23`: from the task, its pool or blocks); never measured as relevant (env-ray: about 9 us per frame for all of context). No wrong result. Tests to watch: `context-03`, `context-28` to `33` | **parked** by the author: not to do until a port feels the cost |
| 143 | Merge of the branch `bare-op` (`#141`) | his answer 2026-11-27: "#143: adicione aos idioms, mas nao avise", with a question on the form, settled by `#145` |
| 145 | The idiom for a call as an operand: `f(x) + 1` or `(f x) + 1`; and the merge of `bare-op` without telling the ports | decided 2026-11-27 (his answer: "Por fora. Pois queremos usar a forma sem parenteses. Exemplo: set x = f y"): merged; the manual writes `(f x) + 1`; the idiom sent to `atmos`; the ports not told |
| 146 | `1 + f x` is valid but, by symmetry, should be `1 + (f x)` (his remark, 2026-11-27); 1 port line has the form (`uv/tst/tcp-01.atm:13`, `... ++ await uv.stream.read(c)`), no call | decided 2026-11-27 (his answer: "erro"): the right operand too is an error. Branch `bare-op2`, ast `call-jux-err-4`, `await-err-8`; suite with ASAN, 48 configurations; port diagnostics: only that line changes. merged 2026-11-27 (`#147`); the ports not told |
| 147 | Merge of `bare-op2` (`#146`) | decided 2026-11-27 (his answer: "Merge. E adicionar iter.fields em todo"): merged; suite with ASAN passes on `main` |
| 148 | `iter.fields(t)`: an iterator over the named fields only of a table, after its positional part (`pico-slides#81`) | his answer 2026-11-27: "adicionar iter.fields em todo", meant as the TODO list (his correction: "Era pra adicionar na lista de todos. Agora adiciona como feito mas pendente"). **Done but pending**: branch `fields` (e150abc): `loop k, v in iter.fields(t)` skips the keys that are numbers; tables only; case `iter-fields-01`; suite with ASAN, 48 configurations, port diagnostics unchanged. Not merged, not announced (`#149`: "Ainda não") |
| 149 | Merge of `fields` (`#148`) | his answer 2026-11-27: "Ainda não"; then, in `atmos` 2026-12-01 (atmos#48, his "1" to "posso mandar esta ordem para atmos-lang, com o merge de iter.fields (passo 1) liberado já?", checked in its transcript): merged; `pico-slides` told (his "ao final, avisar a pico-slides? (somente avisar)") |
| 151 | Merge of `pin` (atmos-pin#35: `set :out` only for tasks and pools owned by a block; a task ends in two steps, `:xtask.dead` then `:xtask.dead.gone`; `type()` gives the state and `??` takes a type prefix; `atmos.status` removed) | decided 2026-11-27 in `atmos-pin` (his answer "Merge agora" to its question "Portas primeiro" or "Merge agora", checked in its transcript): merged; suite with ASAN and 48 configurations pass; measured before: env-sdl and sdl-pingus pass, port diagnostics unchanged; flare, lessmilk, snxkx, env-ray and sdl-tux break until they migrate (guide `261127-out-migration.md`); the ports **not** told by `atmos-lang` (atmos-pin asks the author how) |
| 152 | Answer `pico-frescogo#35` (a spawn only when there is a radar: a pool or `pin t = if c => spawn T() => nil`) and `#36` (`emit e` in a named task stays in it; `emit @:parent e`; no warning is feasible) | decided 2026-11-27 (his answer: "mande mas talvez não faça diferença"): sent |
| 153 | A generic way to run a program of an environment (his question 2026-11-28: "Existe uma forma genérica que posso passar o ambiente, o programa e tudo funciona?"); today `atmos-pico`, or `atmos -e env.atm` with `ATMOS_CFLAGS`/`ATMOS_LDFLAGS` | moved to `atmos-envs` (his words: "acho que seria o caso de enviar a `atmos-envs`", with his idea: `env-xxx/env.atm`, `env-xxx/env.lib` with the flags, several `--env` on the command line, primary and secondaries; "nao quero implementar nada ainda. apenas discutir na quarta-feira"): for discussion on Wednesday 2026-12-02, nothing to implement; sent to atmos-envs on 2026-12-02 with what exists (--env, env.cfg, x.cfg 3875d53) ("ok, mande para a atmos-envs") |
| 154 | A `watching` lost a tie to an `await` inside it with fractional time (`env-web#77`): timers counted down in `double`. Branch `clock-whole` (111b2b2): whole units with a carry, durations rounded up; passes the suite, 48 configurations, env-sdl, sdl-pingus | his answers 2026-11-28: "A solução poderia fazer tudo em inteiros?", then "Gostaria de mudar pra int. Algo estranho pra mim. Se a arquitetura não tem int grande, pq ela teria float? Não faz sentido. Gostaria de discutir as decisões antigas e como se relacionam com esse problema. De qq forma a implementação vai ficar pra quarta": material `261128-clock-int.md`; decided 2026-12-01 in `atmos` (atmos#49: "lets do step 2?", then "1. erro" to "a computed duration with a fraction: 1. error at run time, 2. the language rounds"): branch `clock-int` merged (time whole, int64 inside; a fraction is a compile error in a literal, a run-time error in an await or an emit; `rt/main.c` emits whole units); suite with ASAN, 48 configurations, env-sdl, sdl-pingus, env-pico pass; only `sdl-snxkx` told of its places (his words: "mandar somente para o sdl-snxkx. nao acordar mais ninguem"); his positions (2026-11-28): "1. Tamanho ser int mas configurável, fazendo ms ainda relevante? 2. Não aceitar fração nem na espera nem na emissão. Remover isso da linguagem", in section 6 of the material, with the count of what it touches |
| 155 | How a change of the manual reaches the author's branch | decided 2026-11-30 (his proposal: atmos-lang keeps `main` and commits normally; he works on `261128-docs-readme`, merges main into it, adjusts, and merges back; his answer: "faz direto e só avisa ao atmos-docs"): atmos-lang edits `doc/manual.md` on main and tells `atmos-docs` what changed. First: atmos-pin's doc-only fix (pin not mandatory for pools), merged as 2598faa |
| 156 | Two-dimensional error traces (asked by `uerj-atmos-docs`, its #13; guide section 6.1 commented out on `261129-docs-guide` until then): the line of the `emit` that woke the failing task, and `<- f:N (task) <- f:N (tasks)` (where the task was spawned and its pool declared); today only `v x.atm:3 (throw)` | his answer 2026-11-30: "nao hoje. agende para quarta-feira": scheduled for Wednesday 2026-12-02 09:00 (America/Sao_Paulo), trigger trig_018ovKnifUQK9YA8nWB76C4V; then, when merged, uncomment 6.1, add `tst/guide/17-traces`, tell `atmos-docs` |
| 157 | Step 3 of atmos#48 (atmos-docs#11): `src/` to `src/compiler/` and `rt/` to `src/runtime/` | his question 2026-12-01: "Pode seguir com passo 3? Não avisar ninguém?": done; merged; suite with ASAN, 48 configurations, port diagnostics, env-sdl (dedicated compiler) and sdl-pingus pass; nobody told. Outside lang, `doom` (Makefile, `-I$(ATMOS)/rt`, 2 lines) and `env-esp32` (CMakeLists.txt, `${ATMOS_LANG}/rt` and `/src`, 4 lines) build from the old paths and break until they follow; a mention in env-sdl `doc/inventory/flare.md:36` |
| 158 | Remove `include`? Measured (atmos#53): 24 includes of environments, 1045 of the program's own files (pico-1oom 670, sdl-snxkx 93, ray-lessmilk 60, sdl-pingus 59, sdl-flare 46, env-esp32 43); `import` instead: sdl-pingus and env-pico pass unchanged, env-sdl breaks (`...` in a module), sdl-tux breaks (`:prelude.c` not shared), doom cannot build (`atmos -c`) | his order (2026-12-01): 1. `--env`, 2. each port `include` to `import` with shared C in `:prelude.h`, 3. `include` an error; "prossiga agora entao. depois 2 e 3. pode seguir direto" |
| 159 | Step 1 of #158: `--env=<dir>` with `env.atm` and `env.cfg` (atmos-cli#7b, #8a to #10a as proposed) | his "sim": branch `env-dir` |
| 160 | Merge of `env-dir` | his "prossiga" (#162): merged; suite with ASAN and 48 configurations; env-sdl and env-pico pass through `--env` on copies |
| 161 | Test also on env-uv? | superseded by #162 |
| 162 | How to go on | his answer 2026-12-01: "prossiga agora entao. depois 2 e 3. pode seguir direto": the environments get `env.atm` and `env.cfg` (each in its session), then the ports use `--env` and `import`, then `include` becomes an error |
| 144 | Merge of the branch `cc` (atmos-cc#1 to #6: `import`, one C unit per module, `:prelude.h`/`:prelude.c`) | decided 2026-11-27 in `atmos-cc` (his answer to its #7: "Merge agora"; then "Mas nao é pra avisar a todos da mudanca. Deixa eles precisarem de uma versao nova"), checked in its transcript: merged as eb2c350; suite with ASAN and 48 configurations pass; 167 of 2308 port files stop at the `:prelude` error, as accepted; the ports are **not** told, by his instruction |

## #163: an await at the top level of a module (2026-12-01)

sdl-snxkx: tests that take the program `main.atm` (whose last statement
waits) as an import end at once, with no warning. Options: 1. error,
2. warning, 3. the importer awaits the module. The author: "1".
Branch `await-mod` 0f66fbb: `chk_susp` in the resolver refuses `await`
and `par` (so also `watching`, `loop on`) in a module's body outside a
`spawn {...}`; the compiler's own `await(false)` at the end is exempt.
Suite under ASAN and 48 configurations pass; import-02's module moved
its wait into a spawn; import-err-05. The moved ports compile (216
importers); in the copies with all includes as imports, only doom
frames.atm:8 and snxkx main.atm (still an include) wait at the top.
Merge: #164.

## #164: superseded (2026-12-02)

The branch `await-mod` is superseded by atmos-import's `import-mod`
(e4c393b): the author decided the closed module there (#166, its #1 to
#4). Its merge is its #5 (the ~200 imports of env-sdl, sdl-pingus,
sdl-snxkx, sdl-tux break: they redo step 2 with `val m = import`).

## #168: the clock as an environment (atmos-envs#17d, 2026-12-02)

Decided by the author in atmos-envs (#17d: "A. E env clock seria
erro?", then "Ok" to: `--env=clock` names the built-in clock as a
primary-only environment, an error if not first). Runtime on branch
`env-clock-rt` (2db87b8, 7fe579f with src/env/clock/env.atm; first
pushed as `env-clock` by mistake: refused, that name is atmos-cli's,
8014ee0, the `--env=clock` of the compiler): clock.c (`atm_clock_step`, `atmos.clock()`);
main.c's loop calls it; alone as before; with secondaries a 1 ms
bound and whole units elapsed. Suite ASAN 571 cases, 48 configurations;
tst/cases/env-clock-01..04; 300ms measured at 303 to 304 ms. The name
`--env=clock` is atmos-cli's. Measured together (env-clock-rt + 8014ee0):
works, suite ASAN and 48 configurations pass; one conflict in the
manual's clock paragraph (keep atmos-cli's text, add atmos.clock() and
the 1 ms bound). Merge both, mine first: asked as #168; the author "1" (2026-12-02): merged 0696039, 80f2dc0 (main 3f2aedf).
#17e (atmos-envs): the test rule of every environment, manual 2f33289.

## #170: the include of the data of X.loadx (2026-12-02)

The author: "o ideal seria usar import tambem. teria alguma diferenca
semantica?". Before: both includes were textual; the data's one has
first-definition-wins (an includer overrides a default of the file).
Options: 1. `import` with the same semantics (recommended); 2. a closed
import, as the language (needs field access in data, loses overrides);
3. keep `include`. Asked as #170. The author: "1 (mas continuar marcado
como TODO para reavaliar)": done on no-include (loadx reads `import`,
same open semantics). TODO: reconsider (a closed import for data).

## #171: --cfg in place of the variables of the compiler (2026-12-02)

The author's proposal, through sdl-pingus ("sim, leve para atmos-lang"):
`--cfg=<file>` repeatable after the program's .cfg; a bare name from a
library of cfgs (etc/cfg/asan.cfg); new fields atm.asan and cc.bin; the
variables ATMOS_* go (ATMOS_HOME keeps its default; TMPDIR stays). Sent
to atmos-cli to implement on a branch. Open point for the author, #171
(after #170): a --cfg against the program's .cfg overrides (recommended)
or is an error; against an environment's requirement, an error. The author answered "yes"; atmos-cli's cfg-opt measured
by atmos-lang (all pass). Then ON HOLD (atmos-cli#20, 2026-12-02): .cfg
holds only what the project almost never changes; what changes during
development goes to arguments (`--asan`, `--debug`); no inline cfg; the
ATMOS_* variables go (ATMOS_HOME, TMPDIR stay). atmos-cli reworks
cfg-opt and its cli into one branch; do not merge cfg-opt.

## atmos-envs#18: env.atm gives its table (2026-12-02)

Decided by the author in atmos-envs ("Sim, pode encaminhar ao
atmos-lang"): an environment's env.atm ends with its table, which the
compiler registers (x.cfg env, then --env); atmos.env leaves the public
API. Not implemented yet: env-sdl and env-pico have their own C main and
end with other values (an API table, a test block); options sent back to
atmos-envs for the author: (a) such an env ends with nil (recommended),
(b) register only a table with mode, (c) they move to step/quit.

## atmos-envs#10: sleep, wake, fd (2026-12-02)

The author's design in atmos-envs (lang .claude/plans/261202-envs-sleep-wake.md).
Implemented on branch `env-sleep` c6f9b92, on top of env-value (#18):
envs.c (the loop with sleep, the emit of the time by the runtime,
atm_env_wake, atm_env_fds, a bridge thread for a primary with wake),
the clock with sleep, finalize, no loop under -t (atm_test_mode).
Suite ASAN 584 cases, 48 configurations; env-sdl passes. Choices sent
to atmos-envs: sleep true ends; wake is a native box; the bound also
for a secondary that only polls (the author: "Sim", accepted as they
are). env-ray (the author, "Sim"): its sleep is EndDrawing(), dt
ignored (a timer up to one frame late), no wake. So every primary will
have sleep: then the old path, atmos.next() and the table atmos go. The
merge of env-value and env-sleep: asked together as #173 (reworded).

## #175: when to start #156 (2026-12-02)

The scheduled reminder of #156 (two-dimensional traces) fired on
Wednesday 12h. The author, #175: "2": after the include migration ends.
#153 was settled the same morning with atmos-envs.

## Note: the flags of an environment's cc.src (2026-12-02)

sdl-snkrx (Box2D as an environment): the tests' ATMOS_CFLAGS -O0 also
compiles the environment's cc.src at -O0 (the library was -O2): 10 s
more per warm suite. An env.cfg cc.flags kept for its own cc.src (not
overridden by the user's flags) would recover it. Not needed now; to
weigh with atmos-cli#20 (the variables go, --debug/--asan arguments).

## atmos-errors created (2026-12-02)

The author, through atmos-import ("#6. peca pra atmos-lang criar"): a
session to standardize and improve the error messages of compiler and
runtime (`invalid <what> : <reason>`; the missing export named, a
missing field of a module). First step: an inventory and a single
format proposed to him. Session atmos-errors,
session_011eECoeaHKyka7RcL6ZMyvv. Also from atmos-import: export tables
that repeat names stay as they are; only the suggestion `[.Walker, .W]`
is kept on record (lang 261201-import.md).

## func-val measured on the ports (2026-12-02)

atmos-import's func-val 28f3d66 (#7 there: a top-level func/task is a
constant; a name declared twice at a file's top is an error), measured
by atmos-lang with no port session: the front end of main and func-val
on 421 files of fresh clones of 8 repositories (env-sdl, sdl-pingus,
sdl-snkrx, sdl-tux, sdl-flare, env-uv, env-iup, env-pico), each with its
environment. One new error: sdl-flare src/play.atm:37 `val Enemy`
declared twice (two different Enemy; a real clash). Sent to atmos-import.

## The new atmos-pin (2026-12-02)

A new session, now named `atmos-pin` (session_011eECofuNpbVDLyJkKyxU1G),
replaces the old one, renamed `atmos-pin-old`, which can no longer
receive (atmos#60). Pin matters go to the new one; its items stay
`atmos-pin#N`, from #36. Its branch pin is even with main.

## cli2 merged (2026-12-02)

atmos-cli's new command line, approved by the author (atmos-cli#39a: "a",
merge now, then the ports): merged e92107e (main a4c48e5), measured
before (suite, 48 configurations, sdl-pingus). Manual conflict (Pin):
atmos-pin's corrected text kept with cli2's names. The lines of
261202-cli2-ports.md and the mapping sent to the 11 ports that moved;
env-ray, ray-lessmilk, doom, env-web get theirs with their include turn.
cfg-opt and cli superseded (not deleted: sessions do not delete branches).

## atmos-pin#36 merged (#95, 2026-12-02)

An emit to a task of an unpinned pool, or to the pool, is accepted when
the event's block is at or outside the pool's ceiling; the pool's floor
and the receivers' mindepth rise to it (sdl-flare's case). Branch pin
e8e8f84, merged after the suite and the 48 configurations.
cli2: env-uv, env-pico, sdl-tux, pico-slides and sdl-snxkx moved
(261202-cli2-ports.md).
## no-shadow (#178: 1, 2026-12-02)

The total rule: a name is declared once in a block and in all the blocks
inside it, before or after; the runtime and the environments are the
outermost block; only `_` is exempt. Branch no-shadow 06daafa,
merged into main (#179: 1) after the suite and the 48 configurations. A same-block duplicate is "already declared"
everywhere; a parameter with a modifier (`var x`, `pin x`) and the name
of `val e = await P until e...` are the same name (Tk.same). Cross-file:
only the runtime and the environments are checked. Tests: 23 cases and
15 golden renamed (0041-block-1 and var-02's hiding became error cases),
hide-01 and hide-err-01..05 new; manual (Local Variables) rewritten.
Suite passes. Ports: 155 sites in 11 ports (261202-shadow.md); env-ray,
ray-lessmilk, env-web and doom measured after their include turn.

## pico-1oom closed (2026-12-02 ~18h20)

pico-1oom on the closed module and cli2 (master cccd766): 670 includes
to 791 imports (98 modules), 3 cycles broken, no _G; all criteria hold.
Its notes, not defects: (a) a module's top-level `pin` table cannot be
exported nor stored in another module's table (invalid escape); (b) an
exported top-level `val` table is adopted by a `pin` that wraps it in
another module's function, and dies with it; both solved with a pinned
module table that holds the module's tables (sent to atmos-pin for the
manual). (c) --debug=asan with an LD_PRELOAD needs
ASAN_OPTIONS=verify_asan_link_order=0. Next in the plan: env-ray, then
ray-lessmilk. Renames of #178 (41 sites) come in its next commit.
no-shadow renames so far: env-sdl 42ebe19, pico-slides 9bce626, env-iup,
env-uv bd8da20, env-pico 3ffca867, sdl-snkrx 200b365, sdl-tux 01f08e5,
sdl-pingus e93cebe; pico-frescogo waits for the author; sdl-flare,
pico-1oom pending.
sdl-flare 024ea1d: cli2 (890790c), pin strict again (the author, after
atmos-pin#36), #178 renames (17 sites, plus the second Enemy removed).
All 11 measured ports are now on cli2.
pico-1oom 7f60020: #178 renames (31 declarations in 15 files for the 41
sites: several sites pointed at one later declaration). 10 of 11 ports
done; pico-frescogo waits for the author.
pico-frescogo 944ba2d: #178 rename (1 site, a lambda's parameters). All
11 measured ports done with #178.

## sleep-ret merged (#181: 1, 2026-12-02)

atmos-envs#19 (the author's idea there, "sleep poderia retornar o
valor?", then "ok"): the primary's sleep may return the units that
elapsed, emitted instead of the measure; nil measures as before; any
other value is `invalid sleep`. Branch sleep-ret 6bcd052, measured
(suite, 48 configurations; tst/env fx/ and fxbad/), merged with the
author's #181: 1. Unblocks env-ray's criterion (9) (env-ray#53).
doom done (228a487, embedding, Makefile kept); env-web asked last.

## Step 3 of #158 merged (2026-12-03)

env-web done (0fe05df; atmos-web kept as the exception; cc.bin="emcc"
fails: the native runtime is linked as nothing, pkg checked at --emit=c,
odd side-file names; sent to atmos-cli). no-include merged on main
a0bfd76 (#162 "pode seguir direto", #169 "até o fim"): `include` is an
ordinary name, -e and `make env` gone; suite ASAN, 48 configurations.
Shims to drop: env-ray, env-pico, env-iup, env-uv (asked).
ray-lessmilk's failure of hello.atm was its old ext/ceu-atmos (8b7ae90,
before e4d4103); on 087ffba its 36 tests pass.
cli-cc merged on main 9c2459f (#95, atmos-cli#40): with cc.bin the
runtime is compiled by it (objects, `main` weak); --emit=lex|ast|c runs
no pkg-config; --emit=exe links in place; .cfg strings take escapes.
env-web built text, web and pico with emcc and atmos alone (pico needs
-O2 or a larger ASYNCIFY stack). Left: where pico's browser environment
lives (atmos-cli#41, with the author); then env-web drops atmos-web.
env-uv (2e55da7) and env-iup dropped their shims; env-ray, env-pico left.
Shims all gone (env-pico faf0e531, env-ray 98e352c): step 3 complete.
iter2 (atmos-iter#29b, loop over a string) measured: runtime only, no
port relies on the error; lang suite, env-uv 39, env-pico 75 pass;
waits on the author.
iter2 merged on main 88901ab (atmos-iter#29b; the author's "sim, pode
fazer o merge do #29b", checked in atmos-iter); suite ASAN and 48
configurations; ports, environments and atmos-docs told.

## #180 reconsidered (2026-12-03)

The author: "A. sobre as tags e cabecalho fixo. nao seria o caso somente
para valores constantes &? nao vejo problema em mudar a tag para os
valores que ja sao mutaveis... B. tag(v), tag(v,:T), ok se nao tiver
problema C. tag vs string.. teria algo como totag, como so outros to?
D. reconsiderar #180". Facts: a table's tag already changes
(`set t.tag = :Q`); AObj is 20 bytes, a 4-byte tag index fits the
padding of most objects (ATab 96 loses its 16-byte AVal tag); the only
conflict of `tag(v)` was atmos-strings #1b's `tag(s)` (string to tag),
which C renames to `totag(s)`. Asked again as #180 with: 1. a tag in the
header of every object, `tag(v)` / `tag(v, :T)`, an error only on
immediates and on `&` constants, natives born with their C kind,
`totag(s)` (recommended); 2. tables and natives only, no header change;
3. nothing. Not relayed to atmos-strings or atmos-const until he decides.
Also measured today: iter3 (4 sites need vector.of: sdl-snxkx save.atm
67/71, pico-slides slides.atm 924/1188) and oo-open (the global `raw`
hides 5 names in env-sdl, sdl-tux, sdl-flare: 240 of 712 files fail;
tostring +24%); pico-slides tst/theme.slides still had an include
(asked).
#180, the author (2026-12-03): "quando entrar função tag, podemos remover
o t.tag, já que é estranho parecer com um campo". Measured: the ports
read `.tag` about 140 times, set it 3 times, and give `tag=` in 29
constructors (env-web 52/24, env-pico 31/2, sdl-tux 24, env-sdl 13/2,
sdl-pingus 6/1/1, sdl-snxkx 5/2, pico-slides 5, env-iup 4, sdl-flare 2,
env-uv 1); lang's tst and exs 33. Proposed with #180: `t.tag`,
`set t.tag`, `t@("tag")` and `tag=` give a compile error pointing to
`tag(v)` (not a plain field at once, which would read nil silently);
`:T [...]` stays.
iter3 merged on main e5f79c7 (atmos-iter#26a; the author's "Sim" to
"posso pedir o merge do iter3 ... e do next (depois do oo-open)?",
checked); suite ASAN, 48 configurations. sdl-snxkx (save.atm 67, 71)
and pico-slides (slides.atm 924, 1188) asked for vector.of; the rest
told. `next` (bd0aa0c) approved, waits for oo-open's approval in
atmos-oo (the `raw` names open).
#180, option 1 revised with the author (2026-12-03, his "Ok" to the
wording; #180 itself still undecided): a function's tag is given at
creation (`:T func (x) {...}`, `:T \(x) {...}`, `func :T f (x) {...}`)
and never changes, so a function needs no `&` for it and closures could
be shared safely (his point: a function has no fields; Lua 5.2/5.3
cached closures, 5.4 dropped it; Atmos allocates one AFunc per
evaluation, coder.c:2375). Tables, tasks, pools: `tag(v)` reads,
`tag(v, :T)` changes (an error on `&` constants). Natives: born with
their C kind, read only. Numbers, booleans, nil, tags: no tag,
`tag(v)` is nil. `totag(s)` converts a string; `t.tag` goes (an error
pointing to tag(v)). Syntax of `&` waits on atmos-const #11.
#180 DECIDED (2026-12-03), the author: "1. Só que vai ser to.tag como
combinado com sessão atmos-libs E outras". Option 1 as revised above,
with `to.tag(s)` (261203-libs.md, #33d/#39a: the `to` package, with
the tag type) in place of `totag(s)`. Next: a branch of lang, measured
on the ports before asking for the merge.
#180 syntax (the author, 2026-12-03: "Lambda com tag tbm. O resto está
ok"): the tag right after the name, before `(`, as a parameter's
`x :T`: `func f :T (x)`, `val/pin func f :T (x)`, `func m.f :T (x)`,
`task T :K (x)`; anonymous `func :T (x)`, `task :K (x)`; lambdas
`\:T (x) {}`, `\:T x {}`, `\:T {}`. A task's instances are born with
its prototype's tag and may change it; only the declaration that
creates a `var func` may give its tag (a clause with another tag is an
error). Branch `tag-obj`.
#180 the key "tag" (the author, 2026-12-03, option "2"): `t.tag`,
`[tag=...]` and `func m.tag` are the ordinary key "tag", never the tag
(no compile error for old code, which changes meaning in silence).
#180 MERGED (2026-12-03, the author: "pode fazer o merge"): tag-obj
75663be + 28b06e7. Tag in the AObj header (registry index, padding);
tag(v), tag(v,:T); natives' C kind; `:X (e)` only for tables; X.dump
errors on a tag not written as `:X`. make test, test-cfgs (48) pass;
callgrind vs main: call -2.0%, prt -0.6%, lpt/lnx 0, str +0.1%.
Ports NOT told yet (the author: "não vamos mandar ainda pra ninguém").
Sites: 157 `.tag`/`tag=` lines in 10 ports (rocks examples use `tag`
as a plain key and stay right; events read by `e.tag` become nil and
need tag(e)); names `tag` still fail by #178: ray-lessmilk
lib/physics.atm:671, sdl-snxkx eng.atm:291, env-web env.atm:549.
The author (2026-12-03): "nao quero que acorde outras sessoes de ambiente
e projetos"; "as sessoes atmos-* estao fora da restricao". So no message
to env-* or port sessions; atmos-* sessions are fine.
pico-slides found #180 by itself (it pins lang main) and migrated
(1681553: 5 `n.tag` to `tag(n)`, its local `tag` renamed; 60/60).
oo-open measured for atmos-oo (2026-12-03): 16e56d1 by the port suites,
f34c2c1 (super/Super keywords) by scan, C identical to 16e56d1; base
4d061db. Scan 712 files: no new diagnostic. Suites identical on 13
ports (doom no WAD, env-web no emcc, pico-1oom no MOO1 data not run).
callgrind f34c2c1: call/lnx/lpt 0, prt +1.5%, str +1.0%. super/Super as
names in the ports: 0. oo-open must rebase on #180 before its merge.
#20 of atmos-envs (the author's "sim", checked in its transcript): a
pending `await :clock` makes a_clock_next() give 1 unit; branch
clock-tick 0c088d7, make test passes, case clock-tick-01; port suites
of the 7 runnable ports that await :clock in progress; then the merge
is asked of the author (picking the design is not a merge approval).
X.tostring/X.print crashed on a cycle (atmos-libs): fixed on main
a7cc716 as `<cycle>` (#95), atmos-libs told.
oo-open merged on main 35d930e (atmos-oo #13; the author's "#13 sim" to
the merge question, checked in atmos-oo's transcript). Re-scan of
f7d0d34 vs main 32d93ce: diagnostics identical, C in 290 files (295
before), so no suites. No conflicts with a7cc716 (X.tostring cycle);
make test passes on the merge. atmos-oo told; it tells atmos-iter and
sdl-tux. `next` (bd0aa0c, approved after oo-open) is now unblocked:
merge it when atmos-iter asks, after a rebase on main.
next merged on main 5dc71d1 as the branch next-open (1470cdc, asked by
atmos-iter): bd0aa0c (the approved next) with main merged in, checked by
merging bd0aa0c into main here (same files, two declarations in atmos.h
in another order). make test passes. The branch `next` (#37a tagged
views, #39a module `to`) is NOT approved and not merged.
Note: a push of HEAD:main prints "HEAD -> main"; check for "-> main".
#20 of atmos-envs merged on main 2af266c (the author's "Sim", here):
clock-tick 4f68a29 (0c088d7 with main merged in). Port suites of the 7
ports that await :clock measured on the pre-#180 base 4d061db (b54667e,
the commit cherry-picked there): identical to res-oo/res-base
(frescogo's 3 timing tests and snxkx's 8 game-* as before). On the base
75eeac2, #180 alone breaks env-iup/env-pico/env-uv (e.tag), sdl-pingus
(m.tag == :entrance, the camera stays at 0 0) and sdl-snxkx (`tag` name,
#178): to tell when the author lets ports know of #180. atmos-envs told.
lang-next (atmos#71a, #73: the author's "#73 1", checked in atmos's
transcript): integration branch created from main 5999a74. From now on
features merge into lang-next only (each session's branch, in plan order
of 261203-features.md, make test with ATMOS_ASAN=1); main gets one merge
at the end, when the author decides. Proposed to atmos: #95 fixes keep
going to main, then main is merged into lang-next. Dry-run: next and
walk-clear conflict with lang-next in doc/manual.md (next also in
resolver.c); they merge lang-next in first.
Flow decided (the author's "3. Ok" in atmos, 2026-12-03, checked in its
transcript): #95 defect/perf fixes with no language rule change keep
going to main; then main is merged into lang-next. Also decided in atmos:
a loop inside a thread walks with raw.next (documented); const#11 is the
sign `&`; step 8a (tag type) is in. Implementation waits for #74.
iter-next (atmos-iter 5391e43) merged into lang-next 828b933 (plan steps
2b-3; walk-clear, #37a, #39a, #52a, #50a, #40c, #45a, #53d/#51a).
ATMOS_ASAN=1 make test passes (cases 613, golden 443). Port scan, 712
files, lang-next 5999a74 vs 828b933 (recorded, not sent): first errors
187 -> 432 (245 new files, 0 fixed), C differs in 207 of the files that
compile on both. Causes: (1) `to` as a name now hides the runtime
module (#178): env-sdl/env.atm:1320 `music(path, loops, from, to)` alone
breaks every SDL port; pico-1oom ui.atm:132; about 26 `to` declarations
in 6 ports (sdl-pingus 10, sdl-snxkx 9, pico-1oom 4, env-sdl, env-ray,
doom). (2) tostring/tonumber/vector.of removed: 343 uses in 14 ports
(ray-lessmilk 151, sdl-snxkx 63). Scan in scratchpad scan-ln-828b933.tsv.
into (atmos-iter 6d6ea6d, atmos#77: the module `to` renamed `into`)
merged into lang-next e194847. ATMOS_ASAN=1 make test passes (613, 443).
Port scan: first errors 187 (5999a74) -> 432 (828b933) -> 291 (e194847);
the 104 new files vs 5999a74 all stop at tostring (27) or tonumber (77);
no `into` collision. Scan in scratchpad scan-ln-e194847.tsv.
libs (atmos-libs 16710f6, plan step 4) merged into lang-next bcc5b24.
ATMOS_ASAN=1 make test passes (613, 443); make test-cfgs 48 pass. Port
scan: first errors 291 (e194847) -> 394; 103 new files: X undeclared
(40), and the new modules hide port names by #178: `data` (61 files;
pico-1oom lbxgfx.atm:9 and uidefs.atm:41, sdl-tux and sdl-snxkx data.atm:3,
env-ray gameplay.atm:1578) and `is` (2, sdl-snxkx classes.atm:6); about
68 `data`/`is` declarations in 6 ports. Raised with atmos (as #77 for
`to`). C differs in 265 files that compile on both (deep into.string,
??). Scan in scratchpad scan-ln-bcc5b24.tsv.
rename (atmos-libs aa3044c, atmos#79: data/is/into -> xval/xis/xto,
#178 unchanged) merged into lang-next d77b489. ATMOS_ASAN=1 make test
passes (613, 443); test-cfgs 48. Port scan: first errors 394 -> 342
(base 5999a74: 187); the 155 new files vs the base stop only at removed
names: tonumber 74, X 62, tostring 19; no module collision left.
Scan in scratchpad scan-ln-d77b489.tsv.
const (atmos-const 100f16b, plan step 5: &[...], A_KONST, closed
functions, sealed library tables) merged into lang-next 53e1986.
ATMOS_ASAN=1 make test passes (cases 620, golden 443); test-cfgs 48.
callgrind vs d77b489: call +0.28%, prtx +0.05%, lpt +0.01%, str/lnx 0,
wr (field and index writes, new bench) 0. Port scan: first errors
342 = 342, no new or fixed file; C differs in 124 files that compile on
both. Its history has old plan commits twice (merge -s ours on its side;
code is lang-next + the const commits).
tag (atmos-strings b8b06d5, plan step 8a: A_TAG, names are tag keys)
merged into lang-next c964498. ATMOS_ASAN=1 make test passes (cases 621,
golden 443); test-cfgs 48. callgrind vs 53e1986: call +0.14%, lnx
+0.12%, lpt +0.02%, prtx +0.77%, wr +1.48%, str +12.0%: a tag to string
(%s, print) builds ":name" by malloc + intern + free each time (val.c
a_tostring case A_TAG, ~530 instr.); suggested a stack buffer or a cached
":name" in the tag. Port scan: 342 = 342 (the breakage is at run time:
:x == "x", t@("x") vs t.x, C fields/events need a_tagz; the scan of
compile errors does not see it). C differs in 368 files.
tag fix (atmos-strings 6d244af: a tag to string with a 64-byte stack
buffer) merged into lang-next 1438b2d; ATMOS_ASAN=1 make test passes. str
bench 99.4M -> 96.7M instr. (vs 88.8M on 53e1986: +12.0% -> +8.9%); the
rest is the intern of ":name" per conversion; a cached ":name" in the
tag would remove it.
no-atmos (atmos-envs b0ce2f9, atmos#83: the global atmos removed,
environment files register by $env, atm_env_clock) merged into
lang-next eac6f08. ATMOS_ASAN=1 make test passes (cases 623, golden
443); test-cfgs 48; callgrind vs 1438b2d within 0.12%. Port scan: 342 ->
405; the 63 new files stop at the environment files that still use
`atmos`: env-uv env.atm:1774 (56), env-iup env.atm:1038 (7); they migrate
at the final merge (recipe in 261202-envs-sleep-wake.md).
tag 8a+ (atmos-strings e514194: atmos#82a/c/f, #17a `:"a b"`, tags never
collected, the text of a tag kept with it) merged into lang-next
c4c3b5f. ATMOS_ASAN=1 make test passes (cases 624, golden 443);
test-cfgs 48. callgrind vs eac6f08: str -6.0% (90.9M; vs 88.8M before
the tag type: +2.4%, was +12.0%), call -0.24%, prtx +0.14%, rest 0. Port
scan 405 = 405.
Standing rules (atmos#88, #89, 2026-12-04): string table keys compare by
identity (no content compare in a_setindex/a_index); ports are paused:
port breakage does not hold a merge into lang-next, the port scan is
information only; tests, ASAN and performance gate. pin-str 1d61741 held:
callgrind writes +21.8%, string keys +18%, call +6% (inline memcmp in
a_tab_place grew a_setindex 67 -> 223 lines); atmos-pin redoes it per #88.
pin-str (atmos-pin 66cc7c0, #38 + atmos#88: strings under the pin, not
interned, literals one object per site, string keys by identity, == by
content) merged into lang-next d155c16. ATMOS_ASAN=1 make test passes
(cases 626, golden 443); test-cfgs 48. callgrind vs c4c3b5f: wr +1.9%
(was +21.8% on 1d61741), call +3.1%, lpt +2.9%, prtx +0.8%, str -0.6%,
lnx -1.4%, sk2 (keys by xto.tag(s, true), == on strings) +10.1%. Where:
call, the pin walk (pin_kid/adopt_rec/pin_deep ~+30M, strings now
followed by the pin); sk2, malloc/free of each string (no interning).
Inherent to #38; hot spots sent to atmos-pin. Port scan 405 = 405.
const frozen values (atmos-const 2711a20, step 3 of atmos#86: ATab.frozen,
&[...] per site, run-time frozen follows the pin, &e in place) merged
into lang-next adaa16a. ATMOS_ASAN=1 make test passes (cases 627, golden
443); test-cfgs 48. callgrind vs d155c16: wr +1.42% (the fast path tests
pinned!=A_FIN && !frozen), the rest within 0.07%, same outputs. Port
scan 405 = 405.
atmos-const#22a (ATab.slow: one test in the write fast path; set with
frozen and where clr_deep sets A_FIN, the only place) merged into
lang-next 41bf43a. ATMOS_ASAN=1 make test passes; test-cfgs 48.
callgrind: wr -1.40% vs adaa16a, 0.00% vs d155c16; rest within 0.4%.
strings step b (atmos-strings 2b74c37, #14d: a string is a mutable
packed byte vector, literals frozen per site, == with a string an error,
'c' a byte, hash by identity) merged into lang-next d4f523d (its commit
15e9522 says "work in progress"; open with the author: atmos #91-#93).
ATMOS_ASAN=1 make test passes (cases 632, golden 443); test-cfgs 48.
callgrind vs 41bf43a, same outputs: cat (s = s ++ "ab") -68.5%, prtx
-3.6%, str -1.6%, sk3 -1.0%, lpt +1.1%, lnx +0.4%, call/wr 0. Port scan
(information, #89): 405 -> 519; new: `== constructor` 62+5 (e.g.
`type(x) == :table` style), multi-byte single quotes 28+.
strings-mut (atmos-strings 2691363: #91d `*"..."` a new mutable string
per evaluation, `*` elsewhere a compile error; #92c xto.string always
frozen) merged into lang-next 59bc64d. ATMOS_ASAN=1 make test passes
(ast 103, cases 635, golden 443); test-cfgs 48. callgrind vs d4f523d,
same outputs: all 8 benches within +0.07%. Port scan unchanged (519).
pin-perf (atmos-pin dd1d1e2: A_TAG before A_BYTES so A_DYN is one compare)
merged into lang-next 5e44b12. ATMOS_ASAN=1 make test passes (cases 635,
golden 443); test-cfgs 48. callgrind vs 59bc64d, same outputs: call
-3.8%, lpt -2.8%, wr -2.6%, cat -1.0%, sk3/prtx/opn/str -0.3..-0.6%, lnx 0.
Port scan unchanged (519).
oo-follow (atmos-oo bcda98d, clause choice cache) held: ASAN and
test-cfgs pass; same-type call sites -60..-69%, lnx -42%, but a call site
whose argument tag alternates (opn: f(a)+f(c)+f(i), 4 clauses) is +12%:
the one-entry cache misses every call. Asked atmos-oo for a cheap miss.
oo-follow (atmos-oo 8d949c2: clause cache of 4 entries, off after many
misses; Super only in await/spawn; Super args once) merged into lang-next
11c245d. ATMOS_ASAN=1 make test passes (cases 639); test-cfgs 48.
callgrind vs 5e44b12, same outputs: same-tag call sites -57..-67%, the
alternating 3-tag site -61% (was +12% with one entry), lnx -39%; worst
case 5 tags over 6 clauses (cache off) +1.35%; other benches within
+0.4%. Port scan unchanged (519).
bytes (atmos-strings 6ef3664, #28i: the string type is named bytes,
type(s) is :bytes, native kind `:bytes e`) merged into lang-next 68ea44f.
ATMOS_ASAN=1 make test passes (cases 639, golden 443); test-cfgs 48.
callgrind vs 11c245d: 0.00% on all 10 benches, same outputs. Port scan
(information, #89): 519 -> 546, the 27 new are one env-ray native
`:string TextSubtext(...)` reached by 27 files; 26 others now stop at it.
seqlib (atmos-libs 9ad4ead, #20a-#25a: vector find/slice/repeat/split/
join on tables and bytes, string = format/lower/upper/words, xto.bytes)
merged into lang-next 5eb03ba. First head 5cd95cc held: on bytes the new
split/join/slice were +44/+65/+37% per call vs string.split/join/sub;
9ad4ead adds a bytes fast path: now split -4.2%, join -15.8%, find
-37.7%, slice -0.9% (net of the loop). ATMOS_ASAN=1 make test passes
(cases 640); test-cfgs 48. callgrind vs 68ea44f: other benches within
+0.22%, same outputs. Port scan unchanged (546): removed string.*
functions fail only at run time, which the scan does not reach.
#90 lang-next 5eb03ba vs main 5999a74 (callgrind, instructions):
call -1.0%; lpt (table loop) +3.6%; lnx (next loop) +15.5%; wr (table
writes) +3.0%; str (string.format) +1.3%; sj (split/join/find/sub ->
vector.*) -12.9%; cat (s = s ++ "ab") -68.6%; pn (tostring/xto.string of
numbers and a tag) +2.7%; opn (open function, 3 alternating tags) -60.9%;
op5 (5 tags over 6 clauses) +1.6%; tg (`v ?? :A`, `?? :A.B` on tagged
tables) +28.5%; startup (print(1)) +6.9% (+32k instructions).
Total -13.3%, geometric mean -14.6%. prt/prtx not comparable (old
tostring of a table printed its address). sk3 has no old form.
Causes of the slower: tg: `??` goes a_is_sub -> a_dot -> memcmp on the
tag text (+17M of 103M); lnx: clause_call of the open `next` 16.5M ->
59.5M. Merge lang-next into main: git merge-tree is clean; main has 183
commits after 5999a74, all under .claude.
tag-is (atmos-strings 5325352, atmos#98: each tag keeps its parent's
index, `??` and xis.dot walk indexes, no memcmp) merged into lang-next
8481bac. ATMOS_ASAN=1 make test passes (cases 641); test-cfgs 48.
callgrind vs 5eb03ba, same outputs: tg (`??` on tags) -31.1% (vs main
5999a74 now -11.5%, was +28.5%); startup +0.9%; the rest within 0.1%.
oo-next-fast (atmos-oo 8068739, atmos#98: an open function call whose
arguments can only match the default clause skips the choice; the cache
keys by type + tag id) merged into lang-next 9d0c409. ATMOS_ASAN=1 make
test passes (cases 642); test-cfgs 48; port scan unchanged (546).
callgrind vs 8481bac, same outputs: lnx -12.7% (vs main now +0.9%, was
+15.5%), op0 -17.6%, opn -8.7%, op1 -1.8%, op5 (5 tags over 6 clauses,
cache off) +2.1%, the rest within 1.2%.
doc-tags (atmos-strings 9a2d4df, manual only: xis.sub pseudo-code gives
xis.dot to tags and deep equality otherwise; text dictionaries keyed by
xto.tag(s, true)) merged into lang-next b9a0580. ATMOS_ASAN=1 make test
passes (guide 14 examples, 0 differences). No code changed, so no
callgrind or scan.
cycle (atmos-libs 514d824, #27a: cyclic tables in ??, xis.deep/sub/in no
longer segfault; xval.copy of a cycle is an error) merged into lang-next
61064eb (same tree as my local merge 780ed21: a manual conflict with
doc-tags resolved to doc-tags' wording, as atmos-libs did). The repro
`a.me = a; b.me = b; a ?? b` crashed (rc 139) and now prints true.
ATMOS_ASAN=1 make test passes (cases 644); test-cfgs 48; scan unchanged.
callgrind vs b9a0580, same outputs: table-pattern ?? +1.5%, xis.deep +
xis.in + xval.copy +1.9%, tag ?? +1.1%, the rest 0.
fmttag (atmos-libs c2cdd45, #28a: string.format `%s` of a tag writes its
name without the colon, `%t` with it) merged into lang-next 805e81f.
ATMOS_ASAN=1 make test passes (cases 645); test-cfgs 48; scan unchanged.
callgrind vs 61064eb: str (format "%s %s" with a tag) -3.8% with the
expected shorter output; the rest 0.
atmos-slices#11g decided by the author (2026-12-04, "#11g", then "Ok" to
the revision; verified in atmos-slices): dead data has type
`:dead.<kind>` (`:dead.table`, `:dead.bytes`, `:dead.function`,
`:dead.tasks`, `:dead.native`), `v ?? :dead` matches any; task states
`xtask.running`, `xtask.suspended`, `xtask.done` (terminated, in scope),
and `:dead.xtask` out of scope (was `xtask.dead.gone`); `await`/`watching`
of any `:dead.*` returns at once. Not implemented; no branch yet. Ports:
7 `?? :xtask.dead` (env-ray 4, ray-lessmilk 2, sdl-tux 1) change.
atmos-slices#14b decided by the author (2026-12-04, verified in
atmos-slices: "acho que vamos ter que mudar tudo para exclusivo: loop,
slice, libs, etc", then "#14b"): exclusive ends everywhere. `loop i in
(a, b)` is a..b-1 (steps and floats too, also in iter.*); vector.slice
(v, i, j) has #result = j - i, default j = #v; vector.find gives (i,
i + #sub); math.random(a, b) is a..b-1; `t@#` unchanged. Transition at
once, with a script over the ports that rewrites (a, b) to (a, b+1) and
adjusts vector.slice/find and math.random, each port's tests as the net
(accepted risk: a missed site is off by one silently). Not implemented;
no branch yet. The port script is for atmos-lang once the language branch
is merged; ports stay paused (#89) and are not touched before the author
says so.
keys-doc (atmos-strings 2b76392, atmos#100b manual: keys by value for
numbers/booleans/tags, by identity for references; #103a: `++` with a
number says "use `set s@+ = c`") merged into lang-next ebf65e3.
ATMOS_ASAN=1 make test passes (cases 646); test-cfgs 48; scan unchanged.
callgrind vs 805e81f: cat (++) +0.5% (one test more), the rest 0.
exclusive (atmos-lang cac4c86, atmos-slices#14b: exclusive ends
everywhere) merged into lang-next (fast-forward). Changed: `loop ... in
(a, b)` and `(a, b, s)` (integers and floats) stop before b, also in
iter.* over a range and in a pipe `(a, b) -> iter.*`; vector.slice(v, i,
j) excludes j, default j = #v, #result = j - i; vector.find's second
result is the end + 1, so slice(v, find(v, sub)) is the match (find of
"" gives 0, 0); math.random(a, b) is a..b-1, and random(a, a) is now an
"empty interval" error; `t@#` and `loop i in n` unchanged. Rewrite: (a,
b) -> (a, b+1); integer step s>0 -> b+1, s<0 -> b-1, float step by hand;
slice(v, i, j) -> (v, i, j+1), j = -k -> -(k-1), j = -1 -> omitted;
find: +1 where the second result is kept; random(a, b) -> (a, b+1).
Manual (Loop, Iter, Math, Vector), 12 cases and 2 goldens rewritten by
the rule with the same outputs, find outputs updated, new case
exclusive-01. ATMOS_ASAN=1 make test passes (cases 647, golden 443);
test-cfgs 48. callgrind vs ebf65e3: two-number ranges 0, negative step
-0.5%, float step -0.5%, iter.sum over a range 0, the standard set 0
(|delta| <= 0.07%). Found on the way (#95, not from #14b): iter.sum over
a range costs +69% on lang-next vs main 5999a74. Ports (local copies,
nothing pushed, #89), by 261204-exclusive/rw14.py: 194 ranges, 83
slice ends (plus 16 string.sub with no j: rename only), 54
math.random(a, b), 25 find with only the first result kept (rename
only), 0 step ranges; by port: pico-1oom 90 ranges/30 slices, env-ray
28, env-pico 24/4/16 random, sdl-flare 15/7, sdl-snxkx 11/5/2, sdl-tux
5/11, sdl-pingus 5/4/15, env-web 4/0/15, env-uv 4, doom 3/2, env-iup
2/5, pico-slides 2/8, pico-frescogo 1/3, ray-lessmilk 0/3, env-sdl 0/0/6.
The rewrite applied to the copies adds no compile error (166 of 712
files compile on lang-next; 18 of them change C); copies restored. Not
found by the script: a range held in a variable or returned by a call.
eq-id (atmos-strings 9f294d6, atmos#105c: `==`/`!=` on strings by
identity, a_err_eq gone, constructor compile error kept) merged into
lang-next abc37f6. ATMOS_ASAN=1 make test passes (cases 647); test-cfgs
48. callgrind vs cac4c86: lnx -0.45%, the rest 0.
tagtext (atmos-libs 028fcd7, atmos#107a, manual only: a tag into a text
by string.format %s/%t, `++` refuses a tag, xto.string(t, true))
merged into lang-next d08bb1c; examples checked on the build.
ATMOS_ASAN=1 make test passes (cases 647, guide 14); test-cfgs 48.
bytes-api (atmos-strings 7032a6c over eq-id, atmos#109a: C API
a_strz/a_str/a_strn renamed a_bytesz/a_bytes/a_bytesn, no alias; `:bytes
e` emits a_bytesn; tst/rt/tab.c keys by a_tagz) merged into lang-next
4b5549e. One conflict, in vec_slice (exclusive length vs the rename),
resolved with both. ATMOS_ASAN=1 make test passes (cases 647); test-cfgs
48. callgrind vs abc37f6: 0. Scan unchanged at --emit=c; the
environments' natives stop compiling in C until atmos-envs migrates its
82 uses.
iter-fast (atmos-iter 4030b61 over 4b5549e, atmos-lang#95: walk keeps
the inline step of a_next, a_next_x inline with the slow path only for a
function or a tagged table; views read collection/function/limit/step by
position, lim and step at 2 and 3, internal) merged into lang-next
638e7c8. ATMOS_ASAN=1 make test passes (cases 647); test-cfgs 48.
callgrind vs 4b5549e: iter.sum over a range -39.5% (now +2.4% vs main
5999a74), rng -14.9%, the rest 0. The #95 iter.sum regression is closed.
dead (atmos-lang 997f49e, atmos-slices#11g, the author's go "1" to
atmos-lang implementing it) merged into lang-next (fast-forward from
638e7c8). A dead value has the type dead.<kind> under :dead (dead.table,
dead.bytes, dead.function, dead.task, dead.tasks, dead.native, and
dead.xtask for a task out of scope, was xtask.dead.gone); a task that
terminated in scope is xtask.done (was xtask.dead); a dead value is no
longer of its kind (`x ?? :table` false). await/watching of a dead value
returns at once: a task with its value as before, a pool (:any/:all) as
drained, any other value with itself (a dead table or string waited
forever, a dead function or native was an error). Manual (Dead Values,
`??`, type), 16 cases and 3 goldens renamed, new case dead-01.
ATMOS_ASAN=1 make test passes (cases 648, golden 443); test-cfgs 48.
callgrind vs 638e7c8: the standard set 0, tg -1.1%; `??` with a tag that
begins with d (`:draw`) or `:dead` over a live value about +5
instructions (micro +2.6%/+3.0%), with a_is_dead inline. Ports, by
261204-dead/review11g.py (read-only): 7 `?? :xtask.dead` (env-ray 4,
ray-lessmilk 2, sdl-tux 1), all "alive" tests that now need
`!(t ?? :xtask.done) && !(t ?? :dead)`; sdl-pingus's own `:dead` tag on
11 lines, unaffected between tags.
slices2 (atmos-slices d6f5c26 over 997f49e: #113a/#114c slices, views of
tables and bytes with no copy, t@(i, j) and vector.slice, types
slice.table/slice.bytes, writes to the base, length follows the base;
#11g dead.slice.<kind>; #115a a_bytes_c for C; #118b readers take a
slice in place) merged into lang-next 0d12617. ATMOS_ASAN=1 make test
passes (cases 661, golden 443); test-cfgs 48. callgrind vs 997f49e: cp1
+1.0%, call +1.0%, cat +0.5%, cp2 +0.5%, pn +0.5%, prtx +0.4%, sj -2.4%,
rng -0.5%, str -0.3%, sk3 -0.3%, the rest 0; all within 2%. Scan
unchanged (166 of 712 compile, same C).
iterseq (atmos-libs 7ad2a39 over 0d12617, atmos-libs#29b: lazy
iter.split (pieces as slices), iter.join and iter.repeat (the elements
one by one); vector.split/join/repeat kept as the fast forms; view kind
by tag minus the first) merged into lang-next 461298a. ATMOS_ASAN=1 make
test passes (cases 662); test-cfgs 48. callgrind vs 0d12617: nop
(startup) +1.0%, the rest 0. Scan unchanged.
slices-text (atmos-slices 3d31659 over 461298a, #120a: a_text(v), the
checked text of bytes in a native expression, and $x:text in embedded
C) merged into lang-next b56b252. ATMOS_ASAN=1 make test passes (cases
663, golden 443); test-cfgs 48. callgrind vs 461298a: 0 on all 11
benchmarks (call cat lnx lpt nop prtx str tg wr sj pn), same outputs.
Scan unchanged (166 of 712 compile).
slices-text #121b (atmos-slices c5c54f4 over b56b252: the manual and the
a_bytes_c error hint name xval.copy(s) as the copy of a slice; xval.copy
of a bytes slice makes one copy, not two; new case slice-09) merged
into lang-next cf8807a. ATMOS_ASAN=1 make test passes (cases 664);
test-cfgs 48. callgrind vs b56b252: 0 on all 11 benchmarks. Scan
unchanged. reviewslices.py does not match the hint text.
lit-index (atmos-strings 09a3a0f over 461298a, atmos#122c: no language
change; `"abc"@1`, `"..."@(i, j)` and `*"abc"@1` give a parse error that
suggests `("...")@i`; manual Indexing and Slices) merged into lang-next
e414ef8 over cf8807a. Conflict in the manual's Slices list with #121b,
resolved by keeping both items. ATMOS_ASAN=1 make test passes (cases
667); test-cfgs 48. callgrind vs cf8807a: 0 on all 11 benchmarks. Scan
unchanged.
eq-hint (atmos-strings 40cf6e7 over e414ef8, atmos#123a: no language
change; the error of a constructor in == or != ends with "use `??` to
compare contents"; manual Bytes; strvec-err-03) merged into lang-next
4ac47b6. ATMOS_ASAN=1 make test passes (cases 668); test-cfgs 48. The
benchmark executables are byte-identical to e414ef8's. Scan: 166 of 712
compile as before; the first error of 100 files gains the hint (pico-1oom
86, sdl-tux 10, sdl-snxkx 2, env-pico 2), no other change.
tagkey (atmos-libs e85dd72 over 4ac47b6, atmos#125a: manual only; a text
that names a key is converted to a tag once, where it enters the
program, at Hierarchical Tags, Tables and xto.tag) merged into lang-next
45b8a81. ATMOS_ASAN=1 make test passes (cases 668, guide 14); test-cfgs
48. No code change: no callgrind or scan.
tagkey #126a (atmos-libs ff23750 over 45b8a81, manual only: xis.in as
the test of membership in a set, at xis.in and iter.any; the example
checked by hand) merged into lang-next d869d98. ATMOS_ASAN=1 make test
passes (cases 668, guide 14); test-cfgs 48.
slices-hash (atmos-slices 975aab2 over 45b8a81, #127a: in `t@(i, j)` a
`#` is the last position only when `,` or `)` follows, else the length
operator, so `s@(#s - #suffix, +)` parses; parser only; slice-10)
merged into lang-next 95768f5 over d869d98 (manual auto-merged).
ATMOS_ASAN=1 make test passes (cases 669); test-cfgs 48. The benchmark
executables are byte-identical. Scan unchanged, file by file.
iter-pure (atmos-iter 85d9b8c over 95768f5, TODO-iter #58a/#59 revised:
a pool gives the task as its key, no value, `loop t in ts`; #56a: map
keeps the key of its collection, also over a number; #55a: each view is
a pure clause of next) merged into lang-next 7d8a26c. ATMOS_ASAN=1 make
test passes (cases 672, golden 443, guide 14); test-cfgs 48. callgrind
vs 95768f5 (full set): nop +3.1% (startup, +16k instructions once), prtx
+1.1%, lnx -0.7%, the rest within 0.1%; same outputs. Scan unchanged:
the breaks (`loop i, t in pool`, a one-name loop over iter.map) are at
run time, so the C scan cannot see them.
iter-kk (atmos-iter 04d5c76 over 7d8a26c, atmos#130b: a pool, a number
and a range give each member as the key and as the value, `(k, k)`, in
loops, next/raw.next and the views) merged into lang-next 26027fd.
ATMOS_ASAN=1 make test passes (cases 673); test-cfgs 48. callgrind vs
7d8a26c (full set): rng +2.4% (range loops, the second write per step),
lpt -1.1%, the rest within 0.6%; same outputs. a_put on the key is safe:
loop names cannot be set. Scan not run (runtime only).
concat-in (atmos-lang 6fdbaf7 over 26027fd, atmos#131a: `a <++ b` appends
the members of the iterable `b` to `a`, `a ++> b` puts the members of `a`
at the start of `b`, in place, giving the side that changes, a mutable
table or bytes; keys ignored; members read before the first change; in
bytes a string gives its bytes, an integer 0..255 one byte, and a number
as the whole other side is an error (`s <++ 65`); level of ++, left
associative; manual Concatenation in place, precedence, ambiguities)
merged into lang-next 0fabf6c. ATMOS_ASAN=1 make test passes (cases
675); plain make test; test-cfgs 48. callgrind vs 26027fd: 0 on the full
set. 20000 appends of [i, i]: `v <++` 37.9M, `set v ++= ` 37.4M,
`set v = v ++ ` 2486M; bytes `b <++ "ab"` 5.42M, `set b ++= ` 5.24M.
Scan unchanged.
concat-in #131b (atmos-lang 750eea5: a number as the walked side of <++
and ++> is an error in tables too, with hints `set t@+ = v` and
`xto.vector(n)`) merged into lang-next 0eb0e03. ATMOS_ASAN=1 make test
passes (cases 675); test-cfgs 48.
iter-more (atmos-iter 1482aab over 0eb0e03, TODO-iter: a one-name loop
calls a_next1 and skips the value over integers; #61b a function is its
own next, f(k), an iterator with a state answers `true, v`, io.lines
gives `true, line`; #63a/#68a iter.first (was find), iter.count, take,
drop, chain, reverse, index, flatten, cycle as clauses of next; #65/#67d
a composite key is one table per walk, tagged :iter.key, reused; #62a
iter.random, math.random on xorshift32) merged into lang-next 55e3bff.
ATMOS_ASAN=1 make test passes (cases 677); test-cfgs 48. callgrind vs
0eb0e03 (22): nop +7.5% (startup: +39k instructions once, 526k to 565k,
the new functions and tags of iter), tg -1.8%, cby -1.5%, wr -1.4%, prtx
+1.1%, the rest within 0.8%; same outputs. Ports: iter.find 1 file
(sdl-pingus), io.lines 10 uses in 4, math.randomseed 23 uses in 5 (other
sequence); hand-written iterators not countable.
pin-unpin (atmos-pin ffb0adc over 0eb0e03, atmos-pin#39; the author's
approval in ISSUES-atmos #129 and his "Sim. E mantém o unpin
obrigatório, mesmo como último valor" in atmos-pin, 11:08: `unpin
<place>` over a field or a pin variable, single reference, deep, tasks
and pools refused; a pin as the last value of a block still raises,
the warning hints `unpin x`) merged into lang-next ba71a71 over 55e3bff
(manual, coder.c, atmos.h auto-merged). ATMOS_ASAN=1 make test passes
(cases 678); test-cfgs 48. callgrind vs 55e3bff: 0 on all 22. Scan vs
55e3bff identical file by file. (Scan note: iter-more changed the C of
30 port files that compile, from a_next1; the scan after concat-in did
not show it because iter-more was not scanned.)
rng-mix (atmos-iter 4c7ad9c over ba71a71, sdl-snxkx finding 35, a fix
of #62a: the seed is mixed with the murmur3 finalizer before the first
xorshift32 step, so small seeds do not start near 0; case rng-seed-01)
merged into lang-next ff855d8. ATMOS_ASAN=1 make test passes (cases
679); test-cfgs 48. callgrind vs ba71a71: prtx +0.2%, pn +0.1%, the
rest 0; same outputs.
builtin-msg (atmos-lang d264cc2 over ff855d8, sdl-snxkx finding 39, an
error message, no design change: a set or func over a name of the
runtime gives "invalid func : 'next' is a builtin and cannot be
redefined", and for the open next ": a clause is 'var func next (x :T,
k)'", where it gave "expected mutable variable"; cases builtin-err-01/02)
merged into lang-next 136a18a. ATMOS_ASAN=1 make test passes (cases
681); test-cfgs 48. Compiler only. Scan unchanged.
loop-true (atmos-iter 020c6b1 over 136a18a, atmos#133c: a one-name loop
over a function whose step answers `true` as its key raises "invalid
loop : a function iterator gives (true, v) : use `loop _, v in`"; a pure
function that gives its own key stays valid; case loop-true-01) merged
into lang-next 6454ac6. ATMOS_ASAN=1 make test passes (cases 682);
test-cfgs 48. callgrind vs 136a18a (22): rng +1.2%, op0 -1.6%, opn
-1.2%, op1 -1.2%, the rest within 0.4%; same outputs.
modules (atmos#134a, atmos-libs#30a + #31a: atmos-libs stdmods-doc
52e1af9, manual and guide, plus atmos-lang bf35184 compiler and runtime
and 0483aee tests, over 6454ac6) merged into lang-next cbcb518. `import
iter` declares a val, `import math, vector` several, `val it = import
iter` is an expression, an unknown name is a compile error; globals
print, type, tag, assert, next, raw, _G; each module built at its first
import (`$import(i)`), owned and frozen; xto/xis/xval are to/is/data,
raw.xto is raw.to; `t@(i, j)` calls `$slice`, no import. atmos-lang's
choice, to confirm with the author: a name that already is the same
module may be imported again (an environment and the program, two
blocks); any other redeclaration follows #178. Tests: 134 files get
`import ... ;` on line 1 (1109 uses, 535 renames), new cases stdmod-01/02,
stdmod-err-01..04. ATMOS_ASAN=1 make test passes (cases 688, golden
443); test-cfgs 48. callgrind vs 6454ac6 (22): nop -33.1% (565k to 378k;
all 9 modules imported: 563k), cby -3.5%, sk3 +1.2%, rng +1.2%, prtx
+0.9%, the rest within 0.5%. Scan (not sent): as they are, 44 port files
stop compiling (166 to 122: env-pico 27, pico-1oom 11, sdl-snxkx 2, one
each env-sdl, pico-frescogo, sdl-flare, sdl-pingus); after
261205-modules/stdmods.py (imports on line 1 and renames; 309 files, 3190
uses) the same 166 compile, file by file.
stdmods-doc 8736e26 (atmos-libs, manual only: the two error texts of
import, `t@(i, j)` needs no import) merged into lang-next 9ba6ab1;
test-guide 14 pass. The "same module again" choice is put to the author
by atmos-libs as atmos-libs#32 (a allowed, as implemented; b error; c
environment imports not visible).
hide-all (atmos-lang eb015c5 over 9ba6ab1, sdl-snxkx finding 40 relayed by
atmos, diagnostics only: every declaration that hides a name or is
already declared is reported, one message each, and the compile stops
with exit 1 after the resolver, where it stopped at the first; case
hide-all-01) merged into lang-next 32d35da. ATMOS_ASAN=1 make test passes (cases
689); test-cfgs 48. Compiler error path only: callgrind and scan not run.
hide-target (atmos-lang cd6204e over 32d35da, sdl-snxkx finding 44 relayed
by atmos, diagnostics only: a refused declaration is no longer a name,
so a later hiding points to the declaration that holds, the import at
line 1 and not the refused `val to` at line 2; case hide-all-02) merged
into lang-next cc947d6. ATMOS_ASAN=1 make test passes (cases 690); test-cfgs
48. Compiler error path only.
261205-modules/stdmods.py (sdl-pingus finding 10, sdl-snxkx 43, relayed
by atmos; tool only): self-contained (mask inlined, no review14), header
documents `git ls-files -z '*.atm' | xargs -0 python3 stdmods.py` for
paths with spaces, and `--after-comment` puts the imports at the start
of the first line of code after the leading comments (still no new
line; line 1 stays the default). Same output as before on the tests (134
files, 1106 uses).
reimport (atmos-libs d617efb, manual only: the same standard module may
be imported again, atmos-libs#32a decided by the author, as implemented
in modules) merged into lang-next 030a77d; test-guide 14.
importname (atmos-libs f777cf7 + c947f2b, manual only: a module under
another name on a conflict, `val conv = import to`, and imports first on
their own lines after the heading comment, with `val data = import
"data.atm"` beside `val ser = import data`; atmos-libs#33b and #34a
decided by the author, verified in TODO-libs) merged into lang-next 57b41c9;
test-guide 14; both examples compiled and ran on it.
review-fixes (atmos-lang a0086cd + 52d8f8f + 82809b9 over 57b41c9,
atmos#135 approved by the author, defects of 261205-review.md sections 8
and 10 relayed by atmos): D-L1 unpin past the first of a hash chain;
D-L2 pool abort goes on after a throwing defer; D-L3 wide string.format;
D-L4 to.string writes other keys as `@(k)=v`; D-L5 a_free by queue past
1000 levels, to.string/data.copy/`&` fail past 5000 ("too deep"), is.deep
and `??` stop as on a stack overflow; D-L6 nested spawns past 5000 fail
with "stack overflow"; D-L7 a loop with no name; D-L8 vector.repeat
length; D-L9 large float literal is inf, hex wraps; D-L10 assert message
of any length; D-L11 runs of constants from a static array (20000
elements 118 s to 0.2 s), no line buffer, nesting past 1000 is an error,
operators read in linear time, NUL byte is an error; D-L12 no false
undeclared after a hides error. Plus a parked A_JOIN keeps its par :any
(sdl-pingus, relayed by atmos: an emit from a watching that the same
event aborts gave an empty error). 19 cases; x-err-01 now prints.
Merged into lang-next 5bcb36a. ATMOS_ASAN=1 make test passes (cases 707);
test-cfgs 48; callgrind set B against 57b41c9 at most +1.23% (cp1),
prtx +1.20%; scan 166 of 712 as before, 35 with other C (constant runs).
Residual: is.deep and `??` past 5000 levels exit; a table that is its own
key leaks (as before).
mandocs (atmos-libs b73682d over 5bcb36a, manual only, atmos#135 review
section "Manual and guide"): D-M1 iter.first; D-M3 `x<-y` is `x(y)`;
D-M4 `++=` on a mutable string appends in place, on a frozen one it is
an error; D-M5 SYNTAX gains import (both forms), unpin, frozen `&`,
slices with Pos, context, counted pattern; D-M6 is.deep example with
pinned keys; D-M8 a standard module may be imported in any block, a file
only at top level. Claims checked on 5bcb36a. Merged into lang-next
eb9c7f4; test-guide 14. D-M2 (every) and D-M7 (guide) go to the author
through atmos.
guidefix (atmos-libs 4adc621 over eb9c7f4, docs only; atmos-libs#35a and
#36a decided by the author, verified in TODO-libs): manual writes `every`
as `loop on` and drops it from the waiting forms, and "inside a thread"
from next; guide loses 4.3 thread with its contents entry and the empty
Solo/Context sections, and prints with `"off"`/`"on"`. Merged into
lang-next c778f11; test-guide 14; `loop on 16ms {...}` checked.
threadback (atmos-libs d7a1ca6 over c778f11, docs only; #36a revised by
the author, "retorne com thread como estava", verified in TODO-libs):
guide 4.3 Asynchronous Threads with its contents entry, and "inside a
thread" in the manual's next, restored as at eb9c7f4 (no thread
difference left against it); print and no Solo/Context stay. Merged into
lang-next af4eb65; test-guide 14.
threadback c4f296d (atmos-libs, docs only; the author, "retorne com as
secoes vazias solo/context", verified in TODO-libs): the empty Solo and
Context sections of the guide back; the guide now differs from eb9c7f4
only by print "off"/"on". Merged into lang-next 084ebb7; test-guide 14.
tagstr (atmos-lang 83ae22e + 371e0fd over 084ebb7; #139 approved by the
author, "#139 aprovo", relayed by atmos): `??`, `!?`, `==`, `!=` and the
cases of a `match` with a tag literal on one side and a string literal on
the other are a compile error, "invalid comparison : tag and string : use
:R or "R" on both sides"; a variable on either side stays a run-time
comparison; a string literal still matches its type (`"x" ?? :bytes`).
`==`/`!=` with a string literal were already errors (constructor). is.in
not done (optional). Manual Equivalence updated; tagtype-01 and match-02
use a string variable; cases tagstr-01, tagstr-err-01 to 05. Merged into
lang-next 3f694c6. ATMOS_ASAN=1 make test passes (cases 713); test-cfgs
48; generated C identical to 084ebb7 for set B and the 166 compiling port
files, so callgrind unchanged. Scan: no port site caught (166 of 712 as
before; no literal pair found by grep either). The motivating site,
sdl-snxkx src/shop.atm:819 (`match e.key { "R" => ... }`), has a
variable subject and is not caught by the rule.

## atmos#143: dead values reached through set :out (deadref, 2026-12-06)

The author decided "Com" (ISSUES-atmos 143, Q6): one manual sentence ties
the memory rule to Dead Values. Branch deadref (atmos-libs, 3480c6e): after
the `set :out` exception (manual ~388), "A dead value is reached only
through such a place: the task or the pool in it, or data that a name read
through it (as the `pub` of the task) before its block terminated." Manual
only. Merged into lang-next 4eb4e53 (tree equal to deadref); test-guide 14,
0 differences.
Follow-up (branch neither, 17b6437): the next sentence no longer starts
with "Neither": "A string literal and a literal frozen table, as `&[1, 2]`,
follow no block either: ...". Merged into lang-next b1d7a7c; test-guide 14.

## atmos#175: a bare string literal is not an operand of a comparison (strlit, 2026-12-06)

The author decided (ISSUES-atmos 175, "sim dos dois lados", no exception):
a bare string literal is not an operand of `==`, `!=`, `??`, `!?`, nor the
head or a case of a `match`, on either side; `("x")` is, and compares
contents (`("x") ?? :bytes` included). Error: "invalid comparison :
unexpected string literal : use ("x")", reported with err_go so every site
is listed. `==`/`!=` with `("x")` stay the constructor error (no_ctor is
skipped for a bare literal, one message per operand). #139 (tagstr) is
undone: lit_strip/no_tag_str and cases tagstr-* removed. Cases rewritten
with parentheses, same outputs: cat-01, dump-01, eq-01, is-01, iter-01,
pin-str-01, slice-03, strvec-01, strvec-02, strvec-err-03, tagtype-01,
tagtype-03. New: strlit-01, strlit-err-01 (6 messages), strlit-err-02.
Manual: Bytes, Equivalence (the #139 paragraph replaced), Match; guide had
no sites. Branch strlit 96bf028, merged into lang-next a204f10.
ATMOS_ASAN=1 make test passes (cases 710), test-cfgs 48, test-guide 14;
generated C for set B identical, so callgrind unchanged. Port lang-next
scan (read-only exports, pingus 7ff3e9a, snxkx 67b898f): 18 sites.
sdl-pingus 12: engine/engine.atm 49, 50, 301, 302, 309, 329, 352 (twice:
"" and "none"); game/game.atm 30; game/pingu/pingu.atm 151;
screens/credits.atm 26, 32. sdl-snxkx 6: src/spawn.atm 150, 155, 163, 173,
178, 183. Ports not touched.

## atmos#160: $x:int and $x:number in native literals (natint, 2026-12-06)

The author approved #160 with #160b ("B", ISSUES-atmos 160). `$x:int` is
`a_cint($x, "x")`, the number as AInt (int64_t, or int32_t with
ATM_INTEGER_32); `$x:number` is `a_cnum($x, "x")`, as AFloat (double, or
float with ATM_FLOAT_32). Inline fast path on the exact type; slow paths
a_cint_x/a_cnum_x in val.c. Like `$x:text`, an error goes to `st` (the
first stays) and the C goes on with 0. Errors: "invalid argument 'x' :
expected number : got nil"; for :int a float that does not fit (inf, nan,
1e30) is "invalid argument 'x' : integer out of range : got 1e+30". Float
to :int is truncated toward zero, as the C cast in sdl_int, pg_int and
eg_int (raising on 2.5 would force a floor at every coordinate). #160b:
no default form; the manual shows `val a = alpha || 255` before the
literal. coder.c: the typed reads are a table (NAT_TYS). Cases native-15,
native-16. Branch natint 6a26ca4, merged into lang-next 68cedbc.
ATMOS_ASAN=1 make test passes (cases 712), test-cfgs 48, test-guide 14;
set B C identical and callgrind 0.000% on all 22. Scan (read-only exports,
env-sdl 85cde56, pingus 7ff3e9a, snxkx 67b898f): 220 replaceable sites on
a `$x`: env-sdl 54 sdl_int (default 0: 51, 255: 2, -1: 1), pingus 39
pg_int (engine/gfx.atm), snxkx 46 eg_int + 81 eg_dbl (eng/eng.atm,
eng/phys.atm). Not replaceable: env-sdl 2 sdl_int on a C value, 3 sdl_fld
on table fields. Also 14 inline `a_isnum($x) ? a_dbl($x) : 0.0` (env-sdl
7, snxkx 7). The helpers give a default for nil; the typed reads raise.

## atmos#140c: a par branch ends with its value (parvalue, 2026-12-06)

The author decided #140c (ISSUES-atmos 140): no language change, a manual
note next to `par :any`. Branch parvalue (atmos-libs, 1872fd0): a branch
ends with the value of its last expression; `return` in a branch leaves
the whole task, so the code after the `par` does not run; D-S1 example
(`(e.x, e.y)`, not `return`). Checked with a runnable variant on lang-next.
Manual only. Merged into lang-next 18e6e07 (tree equal); test-guide 14.

## atmos#144a: no cycle collector (cyclemem, 2026-12-06)

The author decided #144a ("A", ISSUES-atmos 144): no language change, a
manual note. Branch cyclemem (atmos-libs, df5a8a6), Lexical Memory
Management: no cycle collector; `val a = [1]` then `set a.me = a` is never
reclaimed; pin a cyclic structure in the smallest block that holds it;
`--debug=asan` reports a leaked cycle at exit (checked: LeakSanitizer
reports the example; anchor #execution exists). Manual only. Merged into
lang-next ce4601c (tree equal); test-guide 14.

## atmos#164c: to.number(x, t) (tonum, 2026-12-06)

The author decided #164c ("Sim", ISSUES-atmos 164, math.trunc part).
Branch tonum (atmos-libs, c7a0c6a + 9727ca0): `to.number(x, t)` with t
`:number`, `:number.integer` (the exact integer or nil, as Lua's
math.tointeger) or `:number.float`; another target raises "invalid
to.number : expected :number, :number.integer or :number.float". The
target path is out of line (noinline), `to.number(x)` pays one test.
Manual: to.number entry and a line in the numbers section with the
idiom `to.number(x // 1, :number.integer)`. Case to-number-target-01.
Merged into lang-next 3b3af88. On the merge: ATMOS_ASAN=1 make test passes
(cases 713), test-cfgs 48, test-guide 14; callgrind set B 0.000% on all
22 against 68cedbc (atmos-libs: +0.19% on a 400k to.number(x) loop).

## atmos-oo#16a: ++ keeps one tag (oo-concat, 2026-12-07)

The author decided 16a ("A", TODO-oo #16). Branch oo-concat (atmos-oo,
0f4bcdc + f40320c): `a ++ b` and `set a ++= b` on tables keep the same
tag, or the tag of the operand that has one; two different tags are an
error "invalid operation '++' : different tags :A and :B" (before, the
right one won silently); `++=` raises before any change. Manual
Concatenation: `++` reads the entries of tables (not "iterations"),
iterators are joined with iter.chain, the tag rule. Cases concat-tag-01
new, tag-01 updated. Merged into lang-next c9a3c42 (tree equal). On the
merge: ATMOS_ASAN=1 make test passes (cases 714), test-cfgs 48,
test-guide 14; callgrind set B 0.000% on all 22 against 3b3af88. Port
scan (text, origin/main of 15 ports and lang-next of env-sdl, pingus,
snxkx): no `++` between two tag literals (2 false hits); a mismatch of
tags held in variables is only seen at run time.

## atmos-iter#73d, #76, #79a, #74a, #77a: the pull core of iter (iter-pull, 2026-12-09)

Decided by the author (TODO-iter #73d "Sim", #74a, #76, #79a, #77 in
part). Branch iter-pull (atmos-iter, head d0c02bc): an iterator is F(),
used once; iter.source / iter.pipe / iter.sink in src/runtime/liter.c; a
loop over a function calls F(); pool, number and range give one value;
next, raw.next, the views, the composite keys, the #133c check and
iter.repeat removed; io.lines gives the line; AFunc `closed` is uint8_t
with `step` beside it. First head 600a723e was held (the author,
"Segurar"): callgrind set B rng +20.6%, a sum over a range +73%. With the
fast path of d0c02bc (sinks step a range or a collection source with no
call): merged into lang-next a25492f (tree equal). On the merge:
ATMOS_ASAN=1 make test passes (cases 699), test-cfgs 48, test-guide 14;
callgrind set B against c9a3c42: rng -8.0% (as iter.sink.sum(
iter.source.range(0, 1000))), the others +1.7% to -5.2%; lnx uses `next`
and is out of set B. Port compile scan unchanged (166/712, 150 with other
C); removed API in ports' main: next( 3, iter.* 20, io.lines 10.

## atmos-iter#86, #87b, #88: vector.slices, vector.reverse (vecslices, 2026-12-09)

Decided by the author (TODO-iter #86, #87, #88). Branch vecslices
(atmos-libs, 7e956fb + fe7357c + 9189954): vector.split -> vector.slices
(pieces are slices of v, no copy), vector.reverse(v) in place (table,
bytes, slice), string.words removed; manual (vector, string, the
verb/noun rule); cases vector-seq-01, slice-08, string-01, string-join-01
updated, vector-reverse-01 new. Held twice at callgrind: 7e956fb set B sj
(vector.slices) +6.06% (join over slices, a_slice_len out of line, slice
create/free); fe7357c cin +2.11% (vlen out of line). With 9189954, merged
into lang-next 4569bc5 (tree equal). On the merge: ATMOS_ASAN=1 make test
passes (cases 700), test-cfgs 48, test-guide 14; callgrind set B against
a25492f: sj -1.37%, the others within -0.11% to +0.07%. Ports (lang-next,
untouched): sdl-pingus engine/engine.atm:47, :300, game/game.atm:33, :34,
screens/options.atm:21; sdl-snxkx eng/text.atm:46, src/info.atm:183; main
of the 15 ports: none.

## atmos-iter#89-#94: one iter module, nil/:todo, run (iter-run, 2026-12-09)

Decided by the author (TODO-iter #89-#92, #94; #93 was "to confirm" in
TODO-iter and confirmed to atmos-lang 2026-12-09, "Confirmo"). Branch
iter-run (atmos-iter, b39918b + a9655ac): one module (iter.v, iter.range,
iter.map, ...; no iter.source/pipe/sink); `nil, :todo` is "no value yet",
every pipe passes it on (runtime global atm_tag_todo, a_is_todo); a loop
over a function calls again after :todo; the old sinks are pipes that
give one value at the end, iter.run is the one loop; first removed;
to.vector(F) is F -> iter.vector -> iter.run, to.table(F) requires a key
and a value. Merged into lang-next 9fc57a9 (tree equal). On the merge:
ATMOS_ASAN=1 make test passes (cases 701), test-cfgs 48, test-guide 14;
callgrind set B against 4569bc5: rng -2.57% (as (iter.range(0, 1000) ->
iter.sum -> iter.run)), lpt +1.73%, nop +0.36%, the others within 0.03%.
atmos-iter reports micro benchmarks: fold over a range +3%, zip +5%, loop
over a function +2.5% (the :todo test per call).

## atmos-await: pipes after await, watching and loop on (await-pipes, 2026-12-09)

Decided by the author in atmos-await (TODO-await, 2026-12-09, items 1-10
"3. Ok", "5 ok, resto todos ok"). Branch await-pipes (atmos-await,
34c3cef + 147c96a): `await P -> f`, `loop xs on P -> f {...}`,
`watching P -> f {...}` (a parse-time desugar over a C source of events,
`nil, :todo` while empty); a bare undeclared name of an iter pipe after
`->`/`-->` is `iter.<name>`, an iter source a compile error; `until`,
`while`, the count `(n, P)` and the event name leave patterns (`->
filter`, `-> drop(n-1)`); an event the pipes reject awaits again with the
previous await's time (Patt.keep). Behaviour changes: `await true ->
filter(c)` waits for an event; an event `nil` is not seen by pipes. Dead
runtime code left: a_pt_pred, a_pt_cnt, a_await_cnt. Cost (atmos-await,
100000 emits): `-> filter` +25% against `until`, `-> drop(9)` +85%
against `await(10, :X)`; asked to the author, merge accepted as is ("Merge
agora"), the cost a follow-up for atmos-await. Merged into lang-next
c7cf05e (tree equal). On the merge: ATMOS_ASAN=1 make test passes (cases
705), test-cfgs 48, test-guide 14; callgrind set B against 9fc57a9
within 0.23%. Ports (lang-next, untouched): about 167 `until`/`while` in
patterns (sdl-pingus 80, sdl-snkrx 85, env-sdl 2), 6 counts, 1 base-less.

## atmos-iter#85a: bare stage names in the manual and the tests (iter-bare, 2026-12-09)

Decided by the author (TODO-iter #85a). Branch iter-bare (atmos-iter,
fe193e8): docs and tests only; the manual and 11 cases use bare stage
names after `->`, only the source keeps `iter.`, a stage inside an
operand of `<++` keeps its parentheses; two manual examples that hid
their own name fixed. No src change. Merged into lang-next (tree equal);
on the merge, cases 705 pass under asan (parallel runner), test-guide 14.

## atmos-await: fast path for pipes after a pattern (await-fast, 2026-12-09)

The follow-ups of 261f4e1. Branch await-fast (atmos-await, fa69aa9): a
runtime pattern PK_PIPE pulls the pipes when the await starts and at each
event that P matches, without waking the task while they give `nil,
:todo`; the await takes the step with `$evget`; Patt.keep and the
re-await are gone; the predicate `$evstep` is a native step with no
a_call. Dead code removed: a_pt_pred, a_pt_cnt, a_await_cnt, ARoot.cnt,
APatt.n0, PK_UNTIL, PK_WHILE (task.c about -130 lines). Cost (atmos-await,
100000 emits; before pipes 9fc57a9 / c7cf05e / await-fast): no pipes
224.97M / 224.97M / 222.47M; filter 1 in 100 257.7M / 371.0M / 315.2M;
filter 1 in 2 328.3M / 409.7M / 407.9M; drop(9) 188.1M / 348.3M /
309.2M; what remains is the pull per event. Merged onto lang-next f07f5a6
as 74f21de (clean; differs from the branch only by iter-bare). On the
merge: ATMOS_ASAN=1 make test passes (cases 705), test-cfgs 48, test-guide
14; callgrind set B against c7cf05e within 0.12%.

## atmos-iter#73d: next leaves builtin_konst (no-next, 2026-12-09)

Branch no-next (atmos-iter, 65685ef): resolver.c builtin_konst no longer
lists `next` (removed from the runtime by #73d, iter-pull). One line and
its comment. The author's "Sim, tire" is relayed by atmos-iter (not in
TODO-iter). Merged into lang-next; on the merge: ATMOS_ASAN=1 make test
passes (cases 705), test-cfgs 48, test-guide 14; generated C for set B
identical to 74f21de, so callgrind unchanged.

## atmos-oo#17a: raw and raw.equal in the manual (oo-raw, 2026-12-09)

The author decided 17a ("a", TODO-oo #17). Branch oo-raw (atmos-oo,
0afba9b): the manual says `raw` holds the native forms of the open
`to.*`, and also `raw.equal`, the identity (`==` with no constructor
check; `==` is not open); checked: `raw.equal([], [])` is false, `[] ==
[]` is the constructor error. The over-80 comment of a_cat_set (noted on
#16a) wrapped. No code change. Merged into lang-next 495996e (tree
equal); test-guide 14.

## TODO atmos#183: the compiler reports every error in one compile (not scheduled, 2026-12-09)

From the author in atmos-await (2026-12-09, on its #21: "b. mas talvez
adicionar um TODO de o compilador it ate o fim para todos os casos?"),
relayed by atmos. The compiler goes to the end and reports all errors,
of every kind, in one compile, as it already does for hidings (#40/#44)
and bare string literals (#175, err_go). Replaces the pattern-only
request atmos-await #21b. A TODO only, not scheduled.

## atmos-await: test of a loop's filter named as the loop variable (await-param, 2026-12-09)

Branch await-param (atmos-await, 938b2f8), test only: tst/cases/
loop-on-param-01 covers `loop e on P -> filter \(e) {...}` (the filter's
parameter named as the loop variable; no hiding error), kept by the
author ("ok deixa assim", relayed by atmos-await). Its commit cites
atmos#183, which in ISSUES.md is the compile-all-errors TODO; told
atmos-await. No src change. Merged into lang-next 365d84e (tree equal);
the case passes under asan.

await-ref (atmos-await, dbe77ccd): comment-only; loop-on-param-01 now
cites atmos#182 and atmos-await#20 instead of atmos#183 (the old commit
message keeps the old number). Output unchanged; the case passes.
Merged into lang-next a695eaf (tree equal).

iter-tags (atmos-iter#98, atmos#181.2; decided in atmos-iter, "ok" by the
author 2026-12-09): every function iter makes is tagged `:iter.source`,
`:iter.pipe` or `:iter.pipe.sink` (io.lines and `$evsrc` are sources);
a_typename names a tagged function with its tag in errors, a_typename_raw
keeps the bare name for type(), ?? and matching. Manual says "sinks";
new iter-06, io-01 message updated. Gate on the merge: asan test green
(rt 36, lex 103, cases 707, golden 443, env 1, cli 49, guide 14),
test-cfgs 48. Callgrind set B vs 365d84e: all within +0.5% except nop
+0.89% (about 3k Ir fixed at start). Merged into lang-next c439ef1.

iter-nth (atmos-iter#100, TODO-iter: created, the author's "desculpe, é
pra criar sim"): `iter.nth(F, i)`, the step at position i, then the end,
a pipe tagged `:iter.pipe`; "nth" in ITER_PIPES (no port uses the name).
Manual line, new iter-07 (also `await :X -> nth(2)`). Gate on the merge:
asan test green (cases 708, golden 443, rt 36, lex 103, cli 49, guide 14,
env 1), test-cfgs 48. Callgrind set B: the same as iter-tags (nothing
added). Merged into lang-next f97d155.

#153 (decided as Lua, "ficamos com lua", after the #153b cost report):
#153b withdrawn, branch `holes` (4e53011) kept, not merged. Its numbers:
set B within -1.9%..+0.14%; a middle cut/rejoin O(n - i) (cut at 500 of
1000 and rewrite, ~680x; free and reuse an id in a table of 200, the
sdl-snxkx phys `w.objs` pattern, ~18x); stack unchanged. Port sites: 0
change output (snxkx 4 `set x@i = nil`, 1 costlier; pingus 0). Manual
sentence in Table: "With holes, the length `#` is any border, as in Lua:
a sequence has no holes." (branch holes-doc 952b457).

#185 (approved by the author): the manual writes the source of a chain as
a stage (`es -> iter.v -> ...`, `(0, n) -> iter.range`), in Concatenation,
an await over a pool, String, Iter, Vector and the reference of is.sub;
the nested equivalences of vector.slices/join stay (#93). The guide has no
chains. New iter-08 covers every form used (asan ok). test-guide 14/0.
Branch holes-doc 15dbc77, merged into lang-next 9e54a64 (tree equal).

#90 final, lang-next 9e54a64 vs main 5999a74 (2026-12-09).
Callgrind (instructions; main binaries of 2026-12-04, the same programs in
each dialect; outputs equal except pn and prtx, where to.string of a tag
and of a table changed format): call +0.4%, lpt (table loop) +2.1%, wr
(table writes) +2.4%, str (format) -2.9%, sj (split/join/find/sub ->
vector.*) -15.5%, cat (concatenation) -68.4%, prtx (to.string of a table,
new format) +23.6%, pn (to.string) +3.1%, op0/op1/opn (oo, tags) -63.9% /
-67.2% / -64.2%, op5 (5 tags, cache off) +3.6%, tg (tags ??) -12.7%,
rng (ranges and iter sum) -4.8%, nop (startup) -21.7%; lnx (next loop)
dropped, `next` is gone. Total -30.0%, geometric mean -26.5%.
CLBG (user+sys, best of 5, alternating; papers/pin-bench at 92c4776~1,
argument fixed, adapted to lang-next: imports, exclusive ranges, renamed
globals, vector.slice/join in fasta; outputs equal): binarytrees -3.2%,
fannkuch -18.5%, fasta -9.4%, fib -6.4%, mandelbrot -25.4%, nbody -2.0%,
spectralnorm -11.2%. Total -8.5%, geometric mean -11.2%.
Merge-tree with main clean; main has no code change since 5999a74.

slices-end (atmos-slices#19a; the author in atmos-slices, 2026-12-09: "pra
mim o # virava o que é o + . o + some", then "sim"): in `t@(i, j)`, `#`
alone, only as `j`, is the end (the length): `v@(0, #)` is all of v;
`+` is no longer a slice position (compile error "invalid slice :
unexpected '+' : the end is '#'"); `#` alone as `i` is an error. Outside
slices nothing changes (`v@#`, `v@+`, `#expr`). Parser only; manual
grammar and Indexing; tests adjusted, new slice-err-06/07. Gate on the
merge: asan test green (cases 711, golden 443, rt 36, lex 103, cli 49,
guide 14, env 1); compiler only, no cfgs/callgrind needed. Ports: 26
`@(i, +)` sites in 16 repos break at compile time (mechanical `+` -> `#`);
none uses `@(i, #)` with the old meaning (my copies: env-sdl 1, sdl-pingus
3, sdl-snxkx 3). Merged into lang-next (tree equal with 528a7322).

G1 from atmos-issues (the author, "#G1: sim"; the author approved the
merge here, "Merge agora"), branch g1 3cd3c34:
- #154: an abort finalizes the children of a block in the reverse order
  of their start, as a normal end and as the manual says (trail_abort and
  the leftovers of trail_end walk the children backwards, a pool aborts
  its tasks backwards). 9 outputs flip (7 cases, 2 golden); with several
  throwing defers in a pool, the error caught is now the first spawned.
  New abort-order-01.
- #177: a pin of a frozen literal is bound as a val (gen_dcl_chk), the
  same C. 5M iterations: pin inside 349 -> 182 instructions per iteration
  (val 182, pin outside 105). New pin-lit-01, outputs as before.
Gate: asan test green (cases 713, golden 443, rt 36, lex 103, cli 49,
guide 14, env 1), test-cfgs 48; callgrind set B unchanged.
Merged into lang-next (tree equal with g1).

#162 (1) (atmos-issues; the author, "#162: sim"): manual, Environments,
after "Callbacks of a library in C may emit from inside a `step`": a
primary's `sleep` may also emit (input, a frame event) before the runtime
emits the time, so a frame-based environment gets input/frame, time, then
the draw of its `step`. Docs only; test-guide 14/0. Branch env-sleep-162
44ed8e9, merged into lang-next (tree equal). #162 (2), env-sdl's own
`main`, stays pending until the environments move to lang-next.

#149 A (atmos-issues; the author, "A"): no new emit target. Manual, Emit:
the bullet of `n` now says the levels are the named tasks and the pools
(it said only named tasks), and a paragraph: from a task in a pool, the
pool is the first level up, as `:parent`, so `emit @2` reaches the owner
of the pool. New test emit-pool-level-01 (@:parent and @1: nothing; @2:
the owner; @3: the owner and outside), asan ok; test-guide 14/0. Branch
emit-pool-149 d0b6f66, merged into lang-next (tree equal).

#196 (atmos; the author, "Sigo as recomendações"): manual warnings that
the end is excluded, unlike Lua's math.random and former Atmos, in Loop
(the `(a,b)` range: a loop from 1 to n is `(1, n+1)`) and in Math
(`math.random(0, 1)` is always 0, a coin is `math.random(0, 2)`); both
point to the new etc/review-ranges.py [dir ...], which lists with file
and line each loop over `(a, b [, s])`, `iter.range` with 2-3 arguments
(call or after `->`), `math.random(a, b)` and `iter.random(seed, a, b)`,
marking literal `b == a + 1` as "(one value)"; read only, skips comments
and strings. Port lang-next copies: sdl-pingus 10, sdl-snxkx 13, env-sdl 6.
Branch ranges-196 fe18cd1, merged into lang-next (tree equal); test-guide
14/0.

## atmos#205 phase 1: lang-next into main (2026-12-09)

The author, in atmos-envs (checked): "o lang-next ja está decidido.
gostaria de migrar tudo para ele. os main antigos vao falhar, mas nao
tem problema", then "quis dizer migrar tudo de lang-next -> main";
confirmed to atmos-lang ("Sim, merge agora"). main 0d6d32e merges
lang-next 4c1455d; main had only .claude commits since 5999a74 (726),
and the code is tree equal to lang-next. Gate on the result: asan make
test (cases 714/0, golden 443/0, ...), test-cfgs 48 configurations,
test-guide 14/0. lang-next is kept. From now on language work lands on
main. The old mains of environments and ports are expected to fail.

## atmos-envs#22: step.pre(dt), the time, step.pos() (env-prepos, 2026-12-09)

Design: 261202-envs-sleep-wake.md, "Proposal: step.pre and step.pos";
implementation approved by the author in atmos-envs ("Sim, manda").
envs.c: after the primary's sleep, each environment runs step.pre(dt)
(the whole units elapsed since the last round), the runtime emits the
time, each runs step.pos(). A step that is a function is its pre. A true
from pre ends at once (no time, no pos); a true from pos ends after the
round; the runtime stops at the first true. The time is measured at
every round (for pre) and emitted only in a round that began with a
timer or an await :clock, as before; the fraction is carried. New C
call atm_env_round(dt, &end): one round with a given time, for -t
(sdl.test.frame). Manual: the loop, the table, the tests. Tests:
tst/env pr/, prq/, progpr, progpt. Gate: asan make test, test-cfgs 48,
test-guide 14/0. Branch env-prepos 448c43e, merged into main 7602b75
(tree equal).

## atmos#204.1, #204.1b: declared pipe names after ->, spawn blocks as block values (pipe-decl-204, 2026-12-09)

Decided by the author in atmos-204 (checked): #204.1 "a, sim"; #204.1b
"a, mas como assim 'que pode esperar'? ... nao precisa dessa restricao".
#204.1: after -> or -->, a declared name (bare, or the head of a call)
that is also a pipe of iter is a compile error: "invalid pipe : 'max' is
declared here; write 'iter.max' for the pipe of iter, or '(max)' for
this one". The escape (max) did not work before (the parser marked a
name in parentheses as a stage too, and the declared name won anyway);
now a name in parentheses is never the pipe of iter, so `-> (sum)` with
no `sum` declared is "undeclared variable". pipe-iter-01 (which said "a
declared name wins") now uses (filter). Tests pipe-decl-01,
pipe-decl-err-01..05. The empty error message of pico-frescogo is not
addressed (still open in ISSUES-atmos #204.1).
#204.1b: a spawn block (no pool) that is the last statement of a block
whose value is used (val/pin x = if/do/match ...) is a compile error,
awaits or not: "invalid spawn : a spawn block has no value and dies with
its block; use a named task". spawn T() there is unchanged. Tests
spawn-blk-val-01, spawn-blk-val-err-01..05. Manual: Iter and Tasks.
Gate on the result with #22: asan make test (cases 726/0, golden 443/0,
cli 49/0, env 1/0, guide 14/0). Branch pipe-decl-204 6fb5412, merged
into main 08854a7. Ports may break where a declared name follows ->.

## atmos#204.2: type(e) compared with a tag that is not a type (type-lit-204, 2026-12-10)

Decided by the author in atmos-204 (checked, "a, sim"): no change to ??.
resolver.c: `type(e) == :x`, `:x != type(e)` and a case `:x` of
`match type(e)` are compile errors when :x is not a type of type(v): a
basic type or a listed subtype (number.integer/float, xtask.running/
suspended/done, slice.table/bytes, dead.<type>). Messages: "invalid
type : ':foo' is not a type"; for :string "... ; a string is ':bytes'".
`type` must be the basic function (not shadowed). Manual, Equivalence:
the type of a string is :bytes; for a tag value both rules of ?? apply
(ty ?? :tag and ty ?? :number for ty = :number.integer); use is.type or
is.sub. Tests type-lit-01, type-lit-err-01..03. Gate: asan make test
(cases 730/0, golden 443/0, cli 49/0, env 1/0, guide 14/0). Branch
type-lit-204 504dcee, merged into main 995756e (tree equal). Ports:
lang-next branches 0 sites; old mains 2 (pico-slides main
src/slides.atm:86, pico-frescogo master frescogo.atm:92, both
`type(x) == :string`).

## atmos#204.2: the compile error removed (type-lit-revert, 2026-12-10)

The author, asked here after the merge ("#204.2: erro de compilacao???"),
chose "Tirar o erro": resolver.c is back as before 995756e (type(e) ==
:x compiles for any tag), type-lit-err-01..03 removed. Kept: the manual
note in Equivalence (a string is :bytes; a tag value under both rules
of ??; is.type/is.sub) and type-lit-01. asan cases 727/0, guide 14/0.

## atmos-envs#22 step table: merged into main 6a9118e7 (2026-12-10)

The author: "step = func deveria ser erro. nao tratar como pre". step is
nil or [pre=func (dt) {...}, pos=func () {...}], both optional. The loop
with sleep and atm_env_round fail with "invalid environment : step :
expected a table [...] : got function (use step.pre or step.pos)". The
loop of a primary with no sleep (main.c run_envs) is unchanged. Branch
step-table e5e083e + 554aa55b (env-clock-02/05 migrated to step.pre).
asan make test all 0 fail (cases 727, golden 443, env 1, cli 49, guide
14), test-cfgs 48.

## atmos-envs#22 step table, the loop with no sleep: merged into main d0d62d34 (2026-12-10)

The author ("1. sim, erro também"): one rule everywhere. main.c run_envs
runs atm_env_round(0) per round: step.pre(0), step.pos(); a function
step is the same error. The step no longer receives the mode. Branch
step-table-2 f8ee4906; tst/cases/env 01a, 01b, 02, 04, 05, c03, e02,
e03, t1a, t1b migrated (env-01 prints dt 0). asan make test 0 fail
(cases 727), test-cfgs 48.

## #204.1b uniform rule (#204.1c): merged into main 74a3faf0 (2026-12-10)

The author ("sim, regra uniforme"; "#204.1c sim"): every spawn { ... }
with no pool as the last statement of a block is "invalid spawn : task
aborted at end of block", awaiting or not. Branch spawn-blk-uniform-2
b5d46544. Tests whose point is the task keep it with a `nil` after it
(native-08, spawn-end-04, spawn-end-07, tra-err-01, golden 0160, 0364,
0366, 0412); spawn-end-04 and spawn-blk-val-01 drop the old-rule cases;
new spawn-blk-end-err-01, 02; guide 07-defer outer spawn is a do; manual
Tasks. 0 sites in ports and exs. asan make test 0 fail (cases 729).

## #204.3 single quotes in data: merged into main 2c01f024 (2026-12-10)

The author ("a, sim"; #204.3b "A"): data.load/loadx read 'x' as the byte,
as code; '', 'ab', 'é' and '''...''' fail with "invalid load : line N : a
literal between single quotes holds exactly one byte (a string is between
double quotes)"; import takes double quotes. Branch data-byte-204
a57d2174. Ports: only pico-slides (18 '%'/'!' now bytes, accepted by its
code; 22 '''...''' switched to """ by pico-slides 2f60280). asan make
test 0 fail (cases 728), test-cfgs 48.

## env-iup#31 the tag with no name: merged into main 0557e401 (2026-12-10)

The author ("Erro", then "Restringir, mas mantenha em todo.md"):
to.tag("", true) and an empty slice fail with "invalid argument to
'to.tag' : expected a name". data.load reads `:` (the dump of :"" now
loads back); a printed table with that key writes @(:)=. to.tag already
took slices (atmos-slices#118b). The broader option (an error everywhere)
is in TODO.md with its cost (sdl-pingus 5 levels, env-pico keyboard key).
Branch to-tag-empty d680ea7d; asan make test 0 fail (cases 731), cfgs 48.

## mute of a pool documented: merged into main 74a4d027 (2026-12-10)

From the mute/solo/context table of atmos-clock; the author ("Sim,
documenta"). mute ts(b) already worked on a pool: muted as a whole, also
for tasks spawned afterwards; an emit aimed at a task inside it is not
silenced (it does not traverse the pool, as with a solo). Manual Mute,
test mute-06. Also answered atmos-clock: no task form of solo (IDIOMS:
the task enters solo itself on a request); context binds only at
creation by design.

## atmos-iter#101 slide with a required step: merged into main 1c0f2c70 (2026-12-10)

The author in atmos-iter ("ok, obrigatório, pode implementar"):
iter.slide(F, n, s); s < n overlapping full windows, s = n blocks (the
last shorter), s > n skips; slide(n) is an error ("expected size and
step"). atmos-iter's 8757b124 (from lang-next) cherry-picked onto main;
it had replaced the existing iter-08 (atmos#185 chains): restored, the
slide test is iter-slide-01 (f2a72796). 0 iter.slide sites in the ports.
asan make test 0 fail (cases 732), test-cfgs 48.

## atmos#174 / sdl-tux: no quoted tags, to.tag with :name and :hash: on main 4d0034a5 (2026-12-10)

The author in atmos-lang: quoted tags forbidden everywhere ("a ideia é
proibir, sem manter o to.tag"), form A ("A, e to.tag(s) sem modo lê o
literal"), a 64-bit hash shared with the intern table, a non-string is
an error, the compile error text approved ("sim, pode fazer o merge").
Branch tag-hash a2bef9f7, landed as 4d0034a5 (linear: the push retry
rebased the merge commit after main moved with plans only; tree equal
to the branch): `:"..."` an error in code and data; to.tag(s, :name) /
to.tag(s, :hash) (`:h` + 16 hex, FNV-1a 64, a_hash64); to.tag(s) reads
the literal; to.tag(s, true) kept for one step (name, else hash). New
case tag-err-06. asan make test 0 fail (cases 733), test-cfgs 48.
Plan 261210-tag-hash.md; step 2 (true an error, a_tagn refuses
non-plain names) after env-pico/env-sdl rename their keys and the
ports migrate.

## env-pico side note (atmos#174): a tag key named like a number in print: merged into main 108ee8a0 (2026-12-10)

`print([@(:0)=10])` showed `[10]`: the table layout of to.string took
any key that reads as a number (knum) as positional. Now only a number
is; a tag whose name starts with a digit is written `@(:0)=`. The
author: "sim, pode fazer o merge". Branch tag-key-num dea560de, case
tag-key-num-01. asan make test 0 fail (cases 734), test-cfgs 48; the
combined tree with atmos-vim's etc/vim (main moved) make test 0 fail.

## atmos#174 step 2: to.tag(s, true) an error, a name from C must be plain: merged into main 2d6839a2 (2026-12-10)

The author: "sim, pode começar", "Aborta como Atmos" (a name from C
that is not plain stops the program with an Atmos error report, as a
stack overflow), "Pode fazer o merge". Branch tag-hash-2 77a12166:
`to.tag(s, true)` raises "expected :name or :hash"; a_tagn/a_tagz of a
name that is not plain print "==> ERROR: / ==> invalid tag : expected a
name (letters, digits, _ and .) : got '...'" and exit 1; tag_quote gone.
Cases tag-err-07, tagtype-02. asan make test 0 fail (cases 735),
test-cfgs 48; tree equal to the branch. At the merge, still pending in
ports (relayed): env-ray koala_seasons/title.atm:337 `true` -> `:name`;
env-iup env.atm:335 `a_tagz("?")` for a button out of 1..5.
ray-lessmilk migrated (3167a12).

## atmos-stmts: aimed emit and its filters, documented: merged into main 52bfcc60 (2026-12-10)

The author in atmos-stmts ("Sim, as duas", verified in its transcript):
the filters of an emit follow its path, so `emit @t` is not filtered by
what is above `t` (muted pool or mute block, stage with an active solo,
enclosing watching); only a mute of `t` silences it; a context follows
where the task lives and applies to an aimed emit. Manual Emit, Mute
and Context; cases emit-aim-mute-01, emit-aim-ctx-01 (emitter inside
and outside the context). Merge approved here ("sim, pode fazer o
merge"). asan make test 0 fail (cases 737); tree equal to the branch.
Found while writing the test, open: `pin v = in X, spawn {B}` compiles
the block as a trail of the enclosing task, so `emit @v` reaches
nothing (a named task, or `spawn { in X, do {B} }`, works).

## in-spawn-blk: pin t = in X, spawn {...} is a task of its own: merged into main c2fa11ab (2026-12-11)

Found while writing emit-aim-ctx-01. `pin t = spawn {...}` promotes the
block to an anonymous task only when the right side starts with
`spawn`; with `in X,` before it, the block stayed a trail of the
enclosing task, and `emit @t` reached nothing. Now promoted too; `val t
= in X, spawn {...}` raises the existing "invalid assignment :
unexpected transparent task" (it compiled to nothing before). The
author: "Sim". Branch in-spawn-blk 7fb3a6de, cases in-spawn-blk-01 and
in-spawn-blk-err-01; asan make test 0 fail (cases 739); tree equal.

## hold-top: a top-level value confines no holder: merged into main 9eb43492 (2026-12-11)

sdl-flare (2026-12-10): `func one (ret, v) { set ret@+ = [t = v] }`
raised `invalid escape` when `v` came from a table pinned at the top
level. Cause: `a_hold` raises a holder's floor only when `rc==1`, and
the parameter counts in `rc`. Option A (the author: "A"): a value whose
floor is the top level of the program or of a module (`p <= MAIN->depth`)
is accepted by any holder, since it lives until the end. A value pinned
in an inner block still errors. Option B (count value-holders apart from
names) is in TODO.md. Branch hold-top 5cbb89ef, cases hold-top-01 and
hold-top-err-01, manual note in the escape section; asan make test 0
fail (cases 741), test-cfgs 48; tree equal.

## step-pay: an error of an emit in a step keeps its message: merged into main e3f49e03 (2026-12-11)

sdl-flare (2026-12-11): an uncaught error raised in a reaction to an
env-sdl event printed the trace and a blank `==>`. Cause: `atm_step_chk`
sets the payload aside when `atm_emit` fails inside a step, and
`atm_step_end` dropped it when the step also gave an error status (env-sdl
gives the status of its emits: `st = sdl_frame()`). Now the first error,
payload and trace, is always restored. The author: "sim, pode fazer o
merge". Branch step-pay 8b46cd72, case env-step-err-01 with fixture
env/e04; asan make test 0 fail (cases 742), test-cfgs 48; tree equal.

## stmts2: context replaces in; solo and stage creation forms: merged into main 3681a0f4 (2026-12-11)

From atmos-stmts; the author there: "sim, sem alias", "sim, sem o do",
"Sim" (no await form), "Pode implementar então?"; the merge approved
here. `context [<P>] X {...}` replaces `in X, do {...}`; `context [<P>]
X, spawn T() / spawn {...} / tasks(n)` replace the `in` forms; `in X,
await T()` dropped (`context X { await T() }`); `in` only in loops.
`solo|stage [<P>], spawn T() / spawn {...} / tasks(n)`: the task or the
pool is the solo or the stage, with its reference; a solo pool captures
while it exists, even empty; a solo with no stage raises before the task
exists. AST dump writes `context`. Branch stmts2 (10986336, 66190e30);
asan make test 0 fail (cases 749, ast 106), test-cfgs 48; tree equal.
Port files with `in X,` (snapshots of 12-10): env-pico tst/ctx-layer.atm:41,
sdl-snkrx src/shared.atm:92, env-ray classics/platformer.atm:184.
Item 4 (defer sections :mute/:unmute/:exit) on branch stmts3 ce4a2916
(local), gated (cases 754, ast 110, cfgs 48), waiting for the merge.

## stmts3: defer sections :mute, :unmute and :exit: merged into main 6c1dd488 (2026-12-11)

From atmos-stmts; the author there: "Sim, defer :mute unmute", "Qq um",
"Não" (a solo capture does not fire), "Poderia ter um :exit na B?" /
"Sim" (the sections); here: "Só na transição", "sim, pode fazer o merge".
`defer { :mute {...} :unmute {...} :exit {...} }`: sections only or code
only, each at most once; `defer { B }` is `defer { :exit { B } }`.
:mute/:unmute fire when any mute (task, pool, with a pattern, mute on
block) covers or uncovers the scope, only on the changes, in the order
the scopes started; they run as functions, and emit/spawn/abort/mute
inside raise `inside :mute or :unmute of a defer`. Branch stmts3
ce4a2916; asan make test 0 fail (cases 754, ast 110), test-cfgs 48;
tree equal.

## sdl-tux#44: 64-bit math in a float=32 program: native block (2026-12-11)

sdl-tux asked for a way to compute in double where SuperTux does
(`check_movement_unisolid` slope, `vy > 0.1` in `rectangle_aatriangle`)
with `atm=[float=32]`. The author: "sim, mantenha o bloco nativo": no
`math.f64` nor double literal; the native block is the accepted idiom,
as `` `:boolean (double) (float) a_dbl($vy) > 0.1` ``. Relayed via atmos.

## cli-cfg: --cfg=<file>, --env replaces the env of x.cfg: merged into main cb67940e (2026-12-11)

From atmos-cli (#42b, #43a; atmos#213 for env-pico). The author there,
asked "Do you approve atmos-lang merging the cli-cfg branch into main?":
"Sim". `--cfg=<file>` reads that file in place of x.cfg, paths relative
to its directory; any `--env` replaces the `env` of x.cfg as a whole.
Branch cli-cfg b7f1677e (implemented in atmos-cli). Gated here on main
+ cli-cfg: asan make test 0 fail (cases 754, cli 55); tree equal to the
gated one. Port snapshots of 12-10: no program run with --env has env
in its own cfg. My draft of --cfg (local cfg-opt 27032745) is dropped.

## iter-fields: test iter-fields-01 closes atmos#37: merged into main 4c5ab51c (2026-12-11)

From atmos-iter (TODO-iter #102). The author there answered "A" to the
option "close #37 as done by `iter.nv`/`iter.n`, no merge of the old
branch `fields`". Branch iter-fields 7a49f4fa adds only the test
tst/cases/iter-fields-01 (fields of a table by iter.nv and iter.n, the
pico-slides#81 case). No runtime change. Gated: asan make test 0 fail
(cases 755, cli 55). Merged with approval here ("Sim"). The old branch
`fields` stays unmerged and is kept.

## rngseed: math.randomseed() and iter.random(nil) seed on their own: merged into main fdd6aaf3 (2026-12-11)

From atmos-libs (#37a, #38a). The author said "sim" in atmos to "Libero a
implementação da #37a e da #38a?" (go), and "sim, pode fazer o merge" here.
`math.randomseed()` with no argument, and `iter.random()` or
`iter.random(nil, a, b)`, take a seed of their own (atm_rng_auto: time,
CPU clock, address of a local, a count, mixed as atm_rng_seed). With no
call, math.random starts the same at each run; iter.random keeps its own
state, same algorithm. New case rng-auto-01; manual updated. Branch
rngseed 5a2f489d. Gated here on main + rngseed: asan make test 0 fail
(cases 756), test-cfgs 48; tree equal to the gated one.

## #65 amp-pipe: &[...] only literals, &(e) freezes, &e checks; prefix with a single pipe needs parentheses: merged into main 77995ebf (2026-12-12)

From casa-env-pico #65 (`<-` rejects unary; `f(a) <- &[...]`), via atmos
and atmos-review. Decided by the author here, step by step: reject the
ambiguity of a prefix and a single pipe; `&[...]` stays a separate
literal form; `&x` only checks; `&(x)` freezes (he kept the parentheses
over a data.freeze); "sim, pode implementar"; "sim, pode fazer o merge".
- `-x->f`, `!t->f`, `&x->f`, `f <- -x`, `f <- &x`: compile errors asking
  for parentheses; `-x --> f` stays `(-x) --> f`.
- `&[...]` / `:T &[...]`: only literals, negative numbers included (on
  main `&[1, -1]` was rebuilt at each evaluation); other entries: compile
  error `invalid frozen literal : expected literal : use &([...])`.
- `&[...]` is a primary: `&[1] -> f` and `f <- &[1]` are `f(&[1])` (on
  main the first was `&(f([1]))`).
- `&(e)` freezes in place or raises; `&e` raises
  `invalid '&' : expected frozen value : got ...` unless static/frozen.
Branch amp-pipe bf3928c8 + acf98354; the first try, pipe-unary 8e926dcb
(f <- -x as f(-x)), is dropped and kept unmerged. Gate: clean build,
asan make test 0 fail (ast 116, cases 757), test-cfgs 48; merged tree
equal to the branch. Fresh port clones (2414 files): 0 uses of a prefix
with a single pipe or of bare `&e`; 5 lines need `&([...])`: env-pico
exs/storm/light.atm:106-107, sdl-pingus engine/engine.atm:278,
sdl-snkrx eng/text.atm:22 and src/seeker.atm:70.

## --debug=on sets _G.DEBUG: merged into main af7219e2 (2026-12-13)

From env-pico B.19 (a warning for scaled sprites only while debugging),
via atmos. The author proposed `_G.DEBUG` over a new `debug { }` block,
chose option A (only `--debug=on` sets it; the other `--debug` values
do not), and "ok, pode fazer o merge do debug-on depois do gate".
- `--debug=on` (combinable, `--debug=on,asan`): the generated `atm_main`
  sets `_G.DEBUG = true` before the first module, environments
  included, executes; otherwise `_G.DEBUG` is `nil`.
- No new syntax, no runtime change (the generated C only). The manual
  example of `_G` became `_G.score`.
Branch debug-on 011f98cf. Gate: clean build, asan make test 0 fail
(18 fsanitize; lex 36, ast 116, cases 757, golden 443, env 1, cli 59,
guide 15); merged tree equal to the branch. No `DEBUG` in the ports.

## print-open: string.format is a compile error (to.stringf), print open: merged into main 7a60287b (2026-12-13)

From atmos-libs, via atmos. Author approval verified in the atmos
transcript ("sim" to 1, compile error for `string.format`; 2, migration
of the ports by script; and the merge after 1), then here: "sim, pode
fazer o merge do print-open".
Branch print-open 72ce72a1. Gate on main (with debug-on) + print-open:
clean build, asan make test 0 fail (18 fsanitize; lex 36, ast 116,
cases 760, golden 443, env 1, cli 59, guide 15), test-cfgs 48; merged
tree equal to the gated one.
Migration: etc/mig-stringf.py (1e0c9747), report by default, `--apply`
rewrites; on fresh port clones it changes 1042 calls in 166 files and
skips 5 files with a local `to`, to rename by hand: sdl-snkrx
src/attack.atm, env-ray koala_seasons/main.atm, just_do/main.atm,
retro_maze_3d/main.atm, sdl-tux game/object.atm. The ports are not
touched by lang; each port session migrates when it updates.

## Rule U (reach): code reaches a global only after its declaration: merged into main 25166829 (2026-12-13)

From the review of threads, via atmos; implemented by atmos-threads on
branch `reach` (225ebfe5, rebased on main 00a6fd28). Author approval
verified in the atmos transcript (18:07 "sim, aprova o merge da regra
U"). Rule, errors, the clause-by-index limit: .claude/plans/TODO-reach.md.
Gate on main + reach: clean build, asan make test 0 fail (18
fsanitize; lex 36, ast 116, cases 771, golden 443, env 1, cli 59, guide
15), test-cfgs 48; merged tree equal to the gated one.
Ports (fresh clones, 48 programs, --emit=c, measured on d9b5bf37): 47
compile; pico-1oom src/options.atm:64 is refused (`show_usage` reaches
`options_show_usage`, line 298, through the top-level table
`cmdline_options_early`; a cycle, so reordering fails). Fix, for
pico-1oom: `var options_show_usage` before `func show_usage`, `set
options_show_usage = func () {` at 298 (verified on a scratch copy).

## data (main part): constants and frozen values, data.freeze/unfreeze, no `*`: merged into main 15a2b867 (2026-12-14)

The design of atmos-data (branch `data`, 261214-data-ops.md section 6;
data#4, #7, #8, #10, #11, #13, #15, #16, #19), the part for main,
distributed by atmos (author 12:58 "sim, confirma a distribuição").
Reviewed by atmos-data: one soundness bug (unfreeze of a part) fixed
with a root mark. The author, here, to the 3 choices left to him and
the merge: "sim" (to.string gives a constant; `&[a ++ b]` is an error,
mutable bytes; unfreeze of a mutable or static value is a no-op).
- States of `frozen`: 0 mutable; A_FROZEN_ROOT / A_FROZEN by
  data.freeze(x) (in place, exclusive tree; the root may have one
  reference besides the call; an earlier root inside is taken in);
  data.unfreeze(x) only on a root; A_CONST born (`&[...]`, string
  literals, libraries, to.string), unfreeze refused.
- `&[e1, e2]`: entries evaluated, each static or a constant (literals:
  one object per site; computed: a new constant each evaluation).
  `&e` / `&(e)`: only a check of a constant. The freeze `&(e)` is gone.
- A closure whose captures are `val`s of known constants is frozen.
- `*` is only the product: `*"..."` is a compile error; a mutable
  string is data.copy("...") with `import data`.
- Errors name the state (`invalid set : constant table` / `frozen`).
Branch data-main 23460783 + 334f2613. Gate: clean build, asan make
test 0 fail (18 fsanitize; ast 116, cases 772, golden 443, cli 59,
guide 15), test-cfgs 48; merged tree equal to the gated one.
Ports (48 programs, --emit=c): 29/48 unmigrated; etc/mig-strmut.py
then 5 hand changes give 48/48: `&([...])` -> `&[...]` at sdl-pingus
engine/engine.atm:278 and sdl-snkrx eng/text.atm:22, src/seeker.atm:70;
a param `data` to rename in pico-1oom src/lbx.atm (71, 244, 427, 444)
and ray-lessmilk lib/engine.atm:139 before the script.

## os-more: os.date as in Lua; os.* only standard C: merged into main 6de11851 (2026-12-14)

From atmos-libs (atmos-libs#39a, #40; pico-frescogo L1), branch os-more
ec11ad7d, cut from an older main and merged onto current main (rule U,
data-main) with no conflict. Author approval verified in the atmos
transcript (14:00 "sim, aprova o merge do os-more").
- os.date([fmt [, t]]) as in Lua: default "%c", a leading `!` for UTC,
  "*t" / "!*t" a table; os.exit by _Exit; no os.mkdir / os.dir (they
  went to env-posix).
Gate on main + os-more: clean build, asan make test 0 fail (18
fsanitize; ast 116, cases 773, golden 443, cli 59, guide 15),
test-cfgs 48; merged tree equal to the gated one.

## threads: thread, share, unshare, lock, move: merged into main 75bc29a1 (2026-12-14)

From atmos-threads, branch threads at 45964dde (code at 26a26a5a, main
6de11851 merged in). Author approval verified in the atmos-threads
transcript (14:57 "Sim" to "autorizar o merge de threads na main").
- Threads under atm=[thread=true]; `move`, `share`, `unshare`, `lock`
  are keywords for every program.
- Ports (measured at f7498ca7): 9 of 48 programs use `move` as a bare
  identifier, in 5 files (ray-lessmilk crazy_snake/play.atm:110,
  the_three_hearts/play.atm:224; sdl-pingus game/pingu/body.atm:77;
  sdl-tux game/rect.atm:56, game/session.atm:227); a local rename gives
  48/48, emitted C identical to main. atmos tells the ports.
Gate on main + threads 5d7dfc50: clean build, asan make test 0 fail (19
fsanitize, thread.c is one more file; ast 116, cases 855, golden 443,
cli 72, guide 15), test-cfgs 96. Merged with 45964dde: the tree differs
from the gated one outside .claude by one manual line (prose).

## until-vals: `until c, v...` breaks with the values as given: merged into main acf929ae (2026-12-14)

Reported by atmos-threads (pico-astar): `until c, false` broke with
`true` (manual: `break (... || c)`, coder did so, loop-04 pinned it).
The author, in this session (2026-12-14): "Correção".
- `until c, v...` = `if c { break v... }` (false/nil kept, as `while`);
  `until c` alone breaks with `c`. Manual "Loops" updated; loop-04.out
  line 2 is `:ok false`; new case until-vals-01.
- Ports: 26 `until c, v` sites, none with a false/nil value: no change.
Gate on branch c14bed85 (from main 4314dd4c): clean, asan make test 0
fail (19 fsanitize; cases 856, golden 443, cli 72, guide 15); main
moved only in .claude since; merged tree equal to the gated one.

## walk: one tree walk for freeze, unfreeze, move, share: merged into main 2ea57d07 (2026-12-14)

From atmos-threads, branch walk 1922f46b (main acf929ae merged in).
Author approval verified in the atmos transcript (16:25 "sim, aprova o
merge do walk").
- a_tree_chk in tab.c (modes FREEZE / UNFREEZE / LEND / OWN) replaces
  exclusive_chk and thread.c's tree_chk; move/share messages take the
  form of freeze ("invalid move : shared table at @1"); a move refuses
  a dead value; the resolver message for a global that a thread reaches
  suggests the constant forms; 10 thread .out files regenerated.
Gate on main + walk: clean, asan make test 0 fail (19 fsanitize; cases
856, golden 443, cli 72, guide 15), test-cfgs 96, TSan 0 warnings and
expected output on thread-19, 36, 38, 59, 73, 76, 79, 81; merged tree
equal to the gated one outside .claude.

## multi: a thread gives one value: merged into main 4b3b6f97 (2026-12-14)

From atmos-threads, branch multi 6530e65d (from main f5c7e6e3). Author
approval verified in the atmos transcript (19:15 "Sim" to "aprova o
merge do multi no main?").
- More than one result of a thread is an error: "invalid thread :
  expected one result : got 2 (several go as 'move [a, b]')"; manual
  line; new case thread-82. Ports use no threads: no change.
Gate on main + multi: clean, asan make test 0 fail (19 fsanitize; cases
857, golden 443, cli 72, guide 15), test-cfgs 96, TSan 0 warnings and
expected output on thread-19, 36, 38, 59, 73, 76, 79, 81, 82; merged
tree equal to the gated one outside .claude.

## rng: math.random in a thread: merged into main 928bd29c (2026-12-14)

From atmos-threads, branch rng 1f5fb06e (code 89625d46). Author approval
verified in the atmos-threads transcript (22:15 "Sim" to "Autoriza o
merge da `rng` na main da linguagem?").
- math.random in a thread starts from a seed that the program draws;
  new case thread-83.
Gate on main a860d16f + rng: clean, asan make test 0 fail (19 fsanitize;
cases 858, golden 443, cli 72, guide 15), test-cfgs 96, TSan 0 warnings
and expected output on thread-59, 81, 82, 83.

## bit: bitwise operators as the module bit (atmos#214): branch bit-mod 844bdb51, merged into main bbd3fa98 (2026-12-14)

On top of amp-arg 53069731. Names by the author (atmos, 21:51 "sim,
bit.and, or, xor, not, shl, shr").
- Module `bit` (and, or, xor, not, shl, shr); the resolver rewrites a
  direct call on the module into the old E_BIN/E_UNO, so the C is the
  same a_bit/a_bnot; as a value it is a native function; `var func
  bit.*` and a wrong arity are compile errors.
- `& | ^ << >>`, `~` and `&= |= ^= <<= >>=` are errors that name their
  function; `&` stays the constant prefix and the `f &[...]` atom.
- etc/mig-bit.py: by the old precedence; on the 16 port clones 792
  sites in 87 files, none skipped or failed; every program with a .cfg
  (50, with env-posix cloned) compiles; emitted C identical (437 files)
  or equal after normalizing the `import bit` lines and numbering (176);
  doom and env-ray by hand also equal; env-sdl/pingus/tux/flare test
  runs identical before and after.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 867, golden
443, cli 72, guide 15), test-cfgs 96.
Merge (with amp-arg 53069731): author approval "Sim" here, 2026-12-14.
Gate on main af872732 + bit-mod: clean, asan make test 0 fail (19
fsanitize; cases 868, golden 443, cli 72, guide 15), test-cfgs 96;
main moved by plans only, merged again as bbd3fa98, tree equal to the
gated one outside .claude. Ports migrate now (pico-1oom in its session).

## await-pipe: a bare await followed by <- or <-- is an error (atmos#215): merged into main 0b297b1b (2026-12-15)

From sdl-pingus's finding: `await T(a) <- x` read as `(await T(a))(x)`.
The author chose option (a) here ("A") and approved the merge ("sim").
Branch await-pipe 29ddc060 (from main 11a7966c).
- "invalid await : use parentheses to disambiguate" after a bare await,
  as for `await x * 1ms`; `-->` unchanged; manual Await paragraph and an
  Ambiguities row; cases await-err-04/05, await-call-01.
- Ports: 0 sites; compile errors of the 50 programs equal on main and
  branch.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 871, golden
443, cli 72, guide 15), test-cfgs 96; main moved by .claude only, merged
tree equal to the gated one outside .claude.

## lam-amp: & of an open function written in place is a compile error (atmos-lang#82): merged into main 2c0d1952 (2026-12-15)

From pico-1oom #82 (author, via pico-1oom): every `\` frozen by rule.
Measured: 1751 of 1816 `\` in the ports are not frozen today (1582 only
for plain `import` globals; 200 if `import` counted); the author said
"Não" and chose instead: `&\{...}` / `&func () {...}` checked at compile
time ("Sim"), then approved the merge ("Sim").
Branch lam-amp 10629429 (from main).
- resolver amp_all after closed_all: "invalid '&' : expected constant :
  got open function : 'm' is not a constant" (or "native code"); the
  runtime used the same `closed`, so only programs that failed at run
  time now fail earlier. Manual Checking paragraph; cases amp-fn-01,
  amp-fn-err-01..04.
- Ports: no `&\`; compile output of the 50 programs equal on main and
  branch.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 876, golden
443, cli 72, guide 15), test-cfgs 96; main moved by .claude only, merged
tree equal to the gated one outside .claude.

## spawn-tag: a task instance born with the tag of its spawn (atmos#216): merged into main d9b78216 (2026-12-15)

From env-pico#81 (rocks): `tag(spawn T(), :L)` came after the first step.
The author chose option (a), a literal tag ("Sim opcao a", in atmos), and
approved the merge here ("faca o merge"). Branch spawn-tag 16db6b86.
- `spawn [@ts] :L T(...)`, `pin t = spawn :L {...}`: the tag is taken by
  the runtime (`a_spawn_tg`, read and cleared at the start of the spawn)
  before the body runs; only that instance gets it. The tag is the
  instance's when a name, `(` or `{` follows it in the same line:
  `spawn :X [T]@0()` stays a tagged table (Ambiguities row). A
  transparent `spawn :L {...}` is a compile error.
- Manual: Spawn grammar and paragraph, tags, Ambiguities. Cases
  spawn-tag-01/02, spawn-tag-err-01; ast spawn-tag-1.
- Ports: compile output of the 50 programs equal on main and branch.
- atmos#218 (a tag from a value, `spawn (e) T()`): declined ("nao").
Gate: clean, asan make test 0 fail (19 fsanitize; cases 879, golden
443, cli 72, guide 15), test-cfgs 96; main moved by .claude only, merged
tree equal to the gated one outside .claude.

## skip-cnd: a conditional skip (atmos#217): merged into main e1b9518c (2026-12-15)

From env-pico#82 (rocks battle.atm:62). The author approved it here
("#217: sim") and the merge ("sim"). Branch skip-cnd 5034edff.
- `skip cnd` is `if cnd { skip }`: one condition, a statement argument
  with or without parentheses; `skip a, b` is "invalid skip : expected
  a single condition"; bare `skip` and `skip()` unchanged. Manual Skip
  and Statement Arguments; case skip-cnd-01; skip-err-04/05 updated.
- Ports: compile output of the 50 programs equal on main and branch;
  43 sites of `if cnd {` / `skip` / `}` could use it (not migrated).
  env-pico rocks at 78e509e compiles with it.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 880, golden
443, cli 72, guide 15), test-cfgs 96; main moved by .claude only, merged
tree equal to the gated one outside .claude.

## math-clamp: math.clamp and math.random of a vector (atmos#219, #220): merged into main ae148ba1 (2026-12-15)

From env-pico rocks (#83, #84). The author decided them in atmos ("Sim
so clamp", "Sim como proposto") and approved the merge here ("sim").
Branch math-clamp 188000c2 (42671f78 clamp, 188000c2 random).
- `math.clamp(v, min, max)`: value first (`x -> math.clamp(lo, hi)`),
  keeps the subtype; min > max is "invalid argument to 'clamp' : empty
  interval".
- `math.random(v)`: an element of a vector or of a slice of a table, the
  same generator, `v@(math.random(#v))` for the same seed; errors "empty
  vector", "expected number or vector : got dictionary|bytes|...",
  "expected a single vector".
- Manual Math; cases math-clamp-01, math-random-vec-01. Ports: compile
  output of the 50 programs equal.
Gate on the branch: asan 0 fail (cases 881), test-cfgs 96. main had
moved (skip-cnd), so the merged tree was gated again: clean, asan make
test 0 fail (19 fsanitize; cases 882, golden 443, cli 72, guide 15),
test-cfgs 96.

## random-vec-ref: math.random(v) keeps the reference of its element (atmos#221): merged into main 141559ad (2026-12-15)

From env-pico#85: rocks crashed at quit (heap-use-after-free in a_dec,
or malloc_consolidate) after shots. Cause: #220 pushed the picked element
with `a_push` (owned) and no `a_inc`, so each pick dropped a reference
of an interned tag (:W/:E/:N/:S), table or bytes. Fix: `a_pushc`.
Author approval here ("sim"). Branch random-vec-ref c98f080e.
- rocks (env-pico 0f0b0e4, CI keys, xvfb, ASAN): main fails at quit
  frames 600/800/900; the fix has 0 errors at 450..1500.
- Case math-random-vec-02: fails under ASAN on main, passes on the fix.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 883, golden
443, cli 72, guide 15), test-cfgs 96; main moved by .claude only, merged
tree equal to the gated one outside .claude.

## mute-evt: mute emits :mute [true]/[false], defer sections removed (atmos#222): merged into main 9ab9183f (2026-12-15)

Decided in atmos ("Sim e remover secoes"); merge approved here ("sim").
Branch mute-evt 20c65343.
- `mute` emits `:mute [true]` to its target before silencing it; unmute
  emits `:mute [false]` after the zero tick; only on a change. The
  delivery (MUTE_TIME) skips what is muted inside, whatever its pattern;
  `mute on` blocks through their trail. A reaction that mutes the target:
  "invalid mute : expected unmuted task"; one that ends it: the target
  counts as muted, with nothing to silence.
- Defer sections `:mute`/`:unmute` and the runtime hooks removed; `:exit`
  and plain defer stay; `defer { :mute {...} }` points to the event.
- `await(true)`/`watching true` wake on it: golden 0194, 0195, 0486 and
  cases/mute-03 outputs changed.
- Cases mute-evt-01..05, mute-evt-err-01, defer-exit-01,
  defer-err-mute-01/02; ast defer-exit-1. Manual Defer and Mute.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 887, golden 443),
test-cfgs 96; ports: compile output of the 50 programs equal. main moved
by .claude only, merged tree equal to the gated one outside .claude.

## events: pub gives way to fields, events at a place, labels as events: merged into main a18129be (2026-12-17)

Plan 261217-events.md (E1-E16, A1-A9, by the author); implementation
asked here ("pode implementar"), merge approved here ("sim, faz o merge
quando o gate passar"). Branch events 01eb2bdd (backup on
ccr-566b5373-ag7186).
- P1: `pub` is gone; data is a field of the task (`t.x`, `task.x`),
  `pub` and `ret` are plain names. `set :out t.x` stays allowed.
- P2: results: `await t`/`T()` give `v`; `:any ts` gives `t, v`; `:all
  ts` gives nothing.
- P3: events at a place: `emit @t :x` / `@task` (two audiences),
  `await @t :x`, `:any @ts :x` (`t, e`), `:all @ts :x`; a tag or number
  after `@` is a reach; `@:task` is an error; `!` over `@` is an error;
  a pinned event that cannot reach the owner's subtree stays inside.
- P4: labels of the body are events at the task: `await @t :lbl` holds
  at the label or after it, at once if so, false again after a jump
  back; an ended task gives its value; `await @t :done` is `await t`;
  `::done::` is an error; `data.path` gives `:done` for an ended task.
- P5: paths with elements, `await @t :fly [true, :land]`, as a goto
  path (a table after a label name is always a path).
- P6: native values as places (`emit @b :x`, `await @b :x`,
  `atm_emit_to(b, evt)`); owner: the task whose block pins the native
  (the author's choice here), else global; `atm_emit_to(t)` gains the
  second traversal.
- P7: IDIOMS entry (a phase that ends is a label); TSan 0 warnings.
- Tests: 33 cases and 17 golden rewritten for fields (ADAPTED rows),
  at-evt-*, await-lab-*, await-res-01, task-field-02, goto-err-28, env
  test na/progna.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 964, golden
443, cli 72, guide 15), test-cfgs 96; ports: the only new compile errors
are `pub` (env-pico 66 sites, env-sdl 14, pico-frescogo 3, sdl-pingus 29
plus 4 `.ret`, sdl-snkrx 42 plus 25 `@:task`). main moved by .claude
only, merged tree equal to the gated one outside .claude.

## 2026-12-17 nat-exit: emit to a native, an exit that leaves its owner goes up (env-uv#35)

Merged into main as e241fe97 (branch commit dd385b56), on the author's
"sim" in env-uv (verified in its transcript, 2026-12-17 18:02).
- Defect: `atm_emit_to(native, evt)` from a step started at the owner of
  the native (the task whose block pins it), but an exception that left
  the owner did not go to who holds it, so it escaped the `catch` around
  (the shape of every request of env-uv). A native pinned in the main
  chunk was not affected.
- Fix: emit_to1 takes the chain of holders from the owner of a native,
  as from a target task, and delivers what leaves it upwards.
- Test: env-emit-to-nat-01 (env e06), owner 2 levels deep.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 965), test-cfgs
96. main moved by .claude only; merged tree equal to the gated one
outside .claude.

## 2026-12-17 multi: a head and the rest, n values (plan 261217-multi, M1 to M9)

Merged into main as 25f67258, on the author's "merge multi" (2026-12-17,
in atmos-lang), with "3: B" (the values after a time are ignored).
- M1, M2: `emit` takes a head and the rest (`emit :X, 1, 2`,
  `emit(g())` passes all); the head stays (`await :X` gives `:X, 1, 2`;
  `escape :X, 1` gives `:X, 1`). C API: `atm_emit_n`, `atm_emit_to_n`.
- M3, M4: a task gives n values (`await t` gives `a, b`; `:any ts` gives
  `t, a, b`); `&&` takes the first of each side, `||` gives n.
- M5: pipes after a pattern see the n values (`filter \(e, a, b)`);
  `await P -> f` gives all the values of the step; an event `nil` is
  still not seen by the pipes.
- M7: time results as today; values after a time are ignored.
- M8: manual rule and IDIOMS entry (several values or a tagged table).
- M9: the lambda of `if`, `ifs` and `match` gets n values; the test is
  on the first; a test lambda of `match` gets them all, and its result
  takes the place of the first value for the lambda of its branch.
- Tests: emit-n-01..03, emit-n-err-01, task-n-01, await-pipe-n-01,
  if-n-01, native-emit-n-01; escape tests and golden 0023-0025, 0030,
  0502, 0503 rewritten with `val _, x =` (ADAPTED rows).
Gate: clean, asan make test 0 fail (19 fsanitize; cases 973, golden 443,
cli 72, guide 15), test-cfgs 96, TSan 0 warnings in 8 thread cases;
ports: compile errors identical to main; runtime: env-pico birds-10/11
`val bird = do :Track` with `escape(:Track, b)` now gives `:Track`
(already broken by `pub`), migrate to `val _, bird = do :Track`.
main moved by .claude only; merged tree equal to the gated one outside
.claude.

## 2026-12-17 tag-self: tag(:x) gives :x (atmos#227)

Merged into main as 4794f540 (branch commit 58ac6693), on the author's
"sim, merge tag-self" (2026-12-17, in atmos-lang), after "#227: quero que
funcione o codigo" in atmos.
- `tag(v)` of a tag is the tag itself (`tag(:x)` is `:x`, was nil), so
  `tag(e)` names an event that is a tag or a tagged table alike (doom:
  `DIRS@(tag(data.path(t)))`, `match tag(e)`).
- `is.tag` follows its definition in the manual: `is.tag(:x.y, :x)` holds.
- Dispatch of open functions by the tag of an argument: unchanged.
- Tests: tag-02 and tagtype-01 updated, tag-self-01 new; manual rows.
- Ports: no comparison of `tag(..)` with nil that a tag reaches.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 974), test-cfgs
96. main moved by .claude only; merged tree equal to the gated one
outside .claude.

## 2026-12-17: atmos#229, pub is the running task (merged 2bbc8ab6)
Decided by the author in atmos (name `pub`; `spawn {}` unchanged, `pub`
there is the owner; at once, no transition); merge on his "sim" here.
- Compiler: `pub` keyword, E_ME (`pub.x`, `@pub`, `spawn Kid(pub)`);
  `task` as a value no longer compiles (generic parse error).
- `set pub = e` (only destination, `=`): a_pub_set -> a_fields_set; a
  table replaces the fields whole, nil clears, else "invalid set :
  expected table".
- Tests: 85 files moved to `pub`; pub-01, pub-err-01..04 new. Manual,
  guide, IDIOMS, PORTS.
- Ports: each program that uses `task.x` or task-as-value stops at its
  first site (env-pico, env-sdl, sdl-pingus, sdl-snkrx); atmos sends the
  mechanical migration.
Gate: clean, asan make test 0 fail (19 fsanitize; cases 979), test-cfgs
96. Merged tree equal to the gated one.

## 2026-12-17: build lock (merged a782c5fc)
pico-1oom: two builds at the same time in one cwd shared build/<hash>
and broke each other. build_units now takes flock(LOCK_EX) on
<build dir>/lock (EINTR retried) around the build; a second build
waits. The race was not reproduced here, with or without the lock.
Merged on the author's "sim". Gate on the merged tree: clean, asan
make test 0 fail (19 fsanitize; cases 979), test-cfgs 96; main then
moved by .claude only.

## 2026-12-17: static pattern of `||` (merged c2cf7b79)
doom measured ~3,470 instructions per wake for `await <:tic || :end>`:
the pattern tree was calloc'd and freed per await. Now a pattern with
no spawn keeps its nodes in an arena of the trail (ATrailX.pa); with
tags only under `!`/`&&`/`||` (patt_const), the shape is built once
per trail and site and each await only resets its state. Per wake, 300
tasks x 1000: directed 3,468 -> 1,806, `emit @ts` 2,861 -> 1,200 (plain
`await :tic` 1,474 / 867). The free list alternative was declined.
Merged on the author's "sim". Gate: asan make test 0 fail (19
fsanitize; cases 981), test-cfgs 96; TSan 8 cases 0 warnings; port
compile identical to main.

## 2026-12-17: emit at a place out of its block (merged 238bd7c9)
sdl-flare: `emit @pub :x` from a task of a module's pool did not wake
`await @(mod.t) :x` in main. The second traversal of an emit at a
place covered only the subtree of the holder of the place (at_owner);
a `set :out` or a module takes the reference out of it (also in one
file: a pool pinned in a task, `set :out g.t = ...`). Now a place marked
by `set :out` (ANode.out), or held by a module's task, is looked for
from the root. Cases at-mod-01, at-out-01; manual, events at a place.
Merged on the author's "sim". Gate: asan make test 0 fail (19
fsanitize; cases 983), test-cfgs 96; TSan 8 cases 0 warnings.

## 2026-12-18: tables and mutable bytes are places, atmos#230 (merged fbfeec15)
`emit @tbl :x` and `await @tbl :x` with a table (a vector too) or
mutable bytes, by the rule of a native value: only who awaits at it sees
the event; owner of the second traversal, the task whose block holds its
depth among the ancestors of who emits (else the root); a finalized value
is no place. Constants (`&[...]`, string literals) refused: "invalid
emit|await : unexpected constant"; slices refused; functions not
included. C API atm_emit_to takes them too. Cases place-tab-01..05,
place-tab-err-01..02 (at-evt-err-06 adjusted); manual, emit targets and
events at a place. Merged on the author's "sim, merge places". Gate:
asan make test 0 fail (19 fsanitize; cases 990), test-cfgs 96; TSan 8
cases 0 warnings; port compile identical to main.

## 2026-12-18: calls of one-expression funcs expanded in place (merged 7e64da4b)
For doom (call cost). A call of a func of the same module (immutable,
no clauses, `...`, tag, task or thread) whose body is one plain
expression (names of parameters or globals, literals, operators,
indexes, plain calls, an if/ifs of such, native code reading its names
by type and naming nothing of a function frame) is compiled in the
caller; arguments to temporaries, or named with no copy when nothing can
change them; an error gives the same trace (a_call_trace). No language
change. Per call: id 350 -> 106, doom has 571 -> 242, abs 495 -> 247,
native accessor 479 -> 246. Doom demo1 -1.1% (hot functions declare
vals). Cases inline-01..04, inline-err-01. Merged on the author's "1"
(sim). Gate: asan make test 0 fail (19 fsanitize; cases 988), test-cfgs
96; TSan 8 cases 0 warnings; doom 26 traces, env-sdl, sdl-pingus pass;
sdl-tux, sdl-flare as main; merged tree cases 995 pass.

## 2026-12-18: goto tags, `t ?? ::x::`, data.at, atmos#231 (merged c2146385)
G1 to G13 of atmos-goto. `::x::` is a value, a tag of type `:tag.goto`,
printed, dumped and loaded as `::x::`; a path is a goto tag or a pair
`[::x::, [elements]]` (no tagged table). `goto` takes goto tags only; a
plain tag is an error (compile time for a literal, run time for data).
`t ?? ::x::` and `data.at(t, p)`: the task is at the label, at any
depth; an unknown name is an error; an ended task is at `::done::`
only; a path right of `??` is an error; `v ?? ::x::` with no task is an
error. `data.path` renamed `data.at`. `await @t ::x::` is "is at": now,
or when the task crosses the label; the end does not count (replaces
D25); `await @t` takes a goto tag only, and `await @t :done` is an
event (the author's 1A, 1B, 1C in atmos-lang). Label names unique in a
task or function (G13). Cases: 52 migrated, 8 new. Merged on the
author's "2.1". Gate: asan make test 0 fail (19 fsanitize; cases 1002),
test-cfgs 96; TSan 8 cases 0 warnings; port compile identical to main
($S/ports, sdl-flare, sdl-tux). Ports to migrate: doom (does not compile
with `goto :x`; a migrated scratch copy passes 26/26 traces, patch
kept in atmos-lang's scratchpad, g31/doom-231.patch), sdl-flare
(data.path reads), pico-endless (data.at, saved paths change format).

## 2026-12-18: an emit at a place, the second traversal skips the place (merged 767899e6)
The author's "3.4" of the order of `emit @t`. The first traversal, inside
the place, also awakes who awaits at the place from inside it (`await
@pub :X`), in the order of the tree; the second one, from the owner,
skips the subtree of the place. Who awaits from outside sees the place
after its reaction, as before. Change: a `await @t :X` inside `t` wakes
in the first traversal, before a reaction of `t` that would end it (it
was lost before). Callgrind, 1000 emits: 300 kids in the place, -17.4%;
with 10 sibling tasks of 300 kids, -7.9%. Case at-order-01; manual,
events at a place. Merged on the author's "sim, merge emitprune". Gate:
asan make test 0 fail (19 fsanitize), test-cfgs 96; TSan 8 cases 0
warnings; doom (migrated scratch copy) 26 traces; env-sdl, sdl-pingus
pass; sdl-tux, sdl-flare as main. The prototype of a single traversal
(branch emit1, the author's "3.3") was not taken.

## 2026-12-18: full names for the value types (merged 84e60b00)
Branch claude/values-rename (d621fc28) of atmos-values: A_BOOL to
A_BOOLEAN, A_INT to A_INTEGER, A_NUM to A_FLOAT, A_STR to A_BYTES, A_TAB
to A_TABLE, A_FUNC to A_FUNCTION, A_NAT to A_NATIVE, and their _OF
macros; A_TASKS stays. The old names fail to build, with a message
naming the new one. Merged on the author's "4.1", knowing that the
natives of most ports use the old names (env-sdl, sdl-pingus, sdl-flare,
sdl-tux by the hundreds or thousands; doom, env-*, sdl-snkrx, pico-1oom
fewer) and do not build until renamed. Gate: asan make test 0 fail (19
fsanitize; cases 1003), test-cfgs 96.

## 2026-12-18: `??` sees where the task is (merged 405299ac)
From sdl-flare: a `var` at the top of a `spawn {}`, before its first
label, made `t ?? ::x::` false for the labels inside. Such a label is not
entered from outside, so data.at (the path that a goto restores) gives
`true` for the level above it; `??`, `data.at(t, p)` and an await at a
label used that same path. Now they see the labels where the task is;
data.at is unchanged. A label that holds a level keeps its exemption
from "unexpected declaration before it" (D5). The second finding (`val
_, p = watching ...` before a label is that error) is intended. Case
at-now-01; manual, Goto. Merged on the author's "3.1". Gate: asan make
test 0 fail (19 fsanitize; cases 1004), test-cfgs 96; TSan 8 cases 0
warnings.

## 2026-12-18: the label before a level is optional (atmos-goto G14)
G14 replaces G12 and D5 (sdl-tux's proposal "B", game/badguy.atm). A
level with no label before it gets a label with no name in the tables,
so that the labels inside have their levels: `??` and `await @t ::x::`
see them at any depth, and a branch of a `par :all` that ended keeps its
last label. No path names it: a goto into it is a compile error
(`invalid goto : ::x:: is in a level with no label`), and data.at (also
`data.at(t, p)`) is an error while a trail is at one of its labels
(`invalid path : incomplete path`). A block that ends takes its trail
back to its last label before the statement (the coder tracks it), also
with no label there; lblkhold is gone. Cases goto-err-06 and goto-err-26
rewritten for the new error; new goto-err-30, goto-lvl-01; manual, Goto.
Merged on the author's "sim". Gate: asan make test 0 fail (19
fsanitize; cases 1006), test-cfgs 96; TSan 8 cases 0 warnings; port
compile identical to main ($S/ports, sdl-tux, sdl-flare, doom).

## 2026-12-18: nil has a byte of its own (atmos-tag #16/#17, tag-nil)
The type byte 0 is no value (A_INVALID); nil has a byte of its own, and
zeroed memory is made nil where the runtime reads it. Risk for natives: a
C `static AVal` with no initializer was nil and is now no value (doom 21
declarations, env-iup 1); only a sanitizer build catches a read of one.
Merged (691429a7) on the author's "sim". Gate: asan make test 0 fail (19
fsanitize; cases 1011), test-cfgs 96; TSan 0 warnings; port compile
identical to main; callgrind p 231.28 M (main 231.25), q 860.62 M (main
860.50).

## 2026-12-18: tst/idioms.sh, the CI check of the MUST idioms (atmos-idioms)
claude/idioms-ci (643b5744, 73eb1831): tst/idioms.sh reads the MUST
entries of IDIOMS.md with a regex Signal and reports each hit over *.atm
(opt-out `;; idiom-ok <id>: <reason>`); `make test-idioms`, in `make
test`, checks one hit per rule over tst/idioms/sample.atm and none over
exs/. Merged (bccb56c8) on the author's "sim"; 3ba7cd3b adds sample lines
for the three rules that came to main meanwhile (6f46a9b2), 23 rules.
Gate: asan make test 0 fail (19 fsanitize; cases 1011), test-cfgs 96.

## 2026-12-18: `??` never compares texts; `<` of numbers only (qqbytes)
The author (2026-12-18, via atmos-idioms, then here: "comparação de
strings implícita, nunca"; "erro de compilação quando for estático,
comparação de ponteiros nos outros casos"). A string literal, in
parentheses or not, as an operand of `==`, `!=`, `??`, `!?`, or inside a
pattern of `??`, `await` or `catch`, at any depth, is a compile error
pointing to `is.deep`; in the head or a case of a `match`, one pointing
to `to.tag(k, :name)`. At run time `??` compares bytes and slices of
bytes by identity, as `==`, at any depth (is.sub). `<`, `<=`, `>`, `>=`
order numbers only: two strings raise "use string.compare", tags have no
order; vector.sort and iter.min/max with no `f` follow. New
`string.compare(a, b)`: `:lt`, `:eq`, `:gt`, byte by byte unsigned, a
prefix first. Manual (Tag, Operations, Bytes, Equivalence, match, String,
iter, vector, is.sub), IDIOMS content-with-qq (Id kept) and
tag-not-string, MIGRATE 9, exs/stdin.atm with a filter; 16 cases
rewritten, new qq-str-01, qq-str-err-01. Merged (447ff1ff) on the
author's "sim". Gate: asan make test 0 fail (19 fsanitize; cases 1013),
test-cfgs 96; TSan 0 warnings; callgrind p 231.276 M, q 860.619 M (main
the same); ports: only the new string literal errors (at least 468 `??`
and 362 `match` in the first file of each program).

## 2026-12-19: a label emits only when marked (atmos-goto G15, G16)
The author (via atmos-goto, rows G15/G16 of 261216-goto.md). A label is
an event at its task only when marked, `::x:: -> emit` (or `-->`): the
coder calls a_label only there, and a label with no mark is the write of
`tr->lab`, never a traversal of the owner's subtree (before, every label
of every task traversed while any `await @t` was pending: a micro
benchmark of 50 tasks crossing labels with one await at a place pending,
2267 M instructions on main, 105 M now). `await @t ::x::` (and at a
pool) at a label with no mark is an error, "invalid await : ::x:: emits
nothing": at compile time when t is `val`/`pin t = spawn T()`
(labels.c), else at run time when the await starts. `??`, data.at,
::done:: and an explicit `emit @t ::x::` unchanged. No port awaits at a
label (2026-12-19). Manual, IDIOMS phase-label, MIGRATE 9b; cases
await-lab-* marked, 6 new. Merged on the author's "sim". Gate: asan make
test 0 fail (19 fsanitize; cases 1019), test-cfgs 96; TSan 0 warnings;
port compile identical; callgrind p/q identical to main.

## 2026-12-19: a label that no goto reaches is no error (atmos-goto G17)
The author (via atmos-goto, row G17 of 261216-goto.md). Labels serve
`??`, `await @t` and data.at, not only goto: chk_labels and its error
"invalid label : unexpected declaration before it" are gone. Entering
such a label from outside stays refused (a goto: "is out of reach"; a
path: the enter flag). goto-err-16 rewritten; manual, Goto. Merged on the
author's "sim". Gate: asan make test 0 fail (19 fsanitize; cases 1019),
test-cfgs 96; port compile identical (compiler only, no TSan).

## 2026-12-19: tags ordered by `<`, is.under/over, `??` by content (atmos-sub S1-S10)
The author (via atmos-sub, plan 261219-sub.md, rows S1-S10). is.dot is
gone: `<` `<=` `>` `>=` of two tags is the hierarchy (`:a.b < :a`,
unrelated false both ways). is.sub/is.sup are is.under/is.over, and
is.under of two bytes compares contents. `??` is is.match: is.type ||
is.tag || is.under, plus ::dead:: and goto tags, so two strings match by
content at any depth, and a string literal operand of `??`, `!?`, match,
await, catch is valid again in parentheses (atmos#175): this undoes the
qqbytes errors. `==` unchanged (its literal hint says is.deep). is.in(v, t)
is is.match(v, x) for some x of t (direction flipped, Silent). is.order
(:lt :eq :gt or nil) replaces string.compare; `<` of bytes errors with
"use is.order". Manual (is, Equivalence, Operations, Bytes, String),
IDIOMS content-with-qq, MIGRATE 9 rewritten. Merged on the author's
"sim" (11384754). Gate: asan make test 0 fail (19 fsanitize; cases 1019),
test-cfgs 96; TSan 0 warnings; callgrind p 231.276 M, q 860.619 M (main
the same); ports: every qqbytes error gone, no new error.

## 2026-12-19: monitor with one condition (atmos-threads)
Branch monitor (code 616941ea, head 0da3944b) by atmos-threads. `share`/
`unshare` are `monitor`/`unmonitor`; `await lock s (...) -> filter \{ c }
{ ... }` waits for an `emit s` until the condition holds in the lock.
Breaking: the only port site is env-pico exs/astar/main.atm:140 (`pin
falses = share []`, now "undeclared variable"; its `lock falses (...)`
lines stay). Merged on the author's "sim" in atmos-lang, after sub
(a4249083). Gate on the merge: asan make test 0 fail (19 fsanitize;
cases 1024), test-cfgs 96; TSan 0 warnings (thread-19 ... thread-88, 15
programs); callgrind p 231.276 M, q 860.619 M (main the same); ports
identical but that site.

## 2026-12-19: `await P until c`, `while c` (the author, via atmos, 2b)
A condition after the pattern, in the same line, as the last clause:
`await P until c`, `loop e on P until c {`, `watching P until c {`,
`await lock s (...) until c {`; `while c` is `until !(c)`. `it` is the
event, and so are the names that the await gives (`val e = await :X until
e.n > 3`, 2b); in `await lock` there is no event, only the monitor and
the names of the list. Lowered to a predicate of the pattern (PT_PIPE
with a plain function; the runtime skips the initial pull for it): no
source, no iter, -16% against `-> filter \{ c }` (callgrind, 1M events).
Errors: after pipes ("use '-> filter'"), inside `< >`, in the filters of
solo/stage/mute/context. Per alternative inside `< >` deferred
(TODO-await #86, the author: "A, não agora"). Manual "Until and while".
Merged on the author's "sim" (eacbcc57). Gate: asan make test 0 fail (19
fsanitize; cases 1030), test-cfgs 96; TSan 0 warnings (17 thread
programs); callgrind p 231.276 M, q 860.619 M (main the same); port
compile identical. atmos-idioms holds the idiom await-until
(claude/idioms-until) for after this merge.

## 2026-12-19: MUST idiom await-until (atmos-idioms)
Branch claude/idioms-until (6d8260f7) by atmos-idioms: IDIOMS entry
await-until (a `-> filter \{ c }` that is the only and last pipe of
await / loop on / watching, or of `await lock`, is `until c`), with the
Signal of atmos-lang; field-in-pattern also over `until it.x == :y`; a
sample line. make test-idioms: 24 rules, one hit each; exs/ clean. Ports:
299 hits (a sample of 12, all true). Merged on the author's "sim".

## 2026-12-20: `::dead::` is `::void::` (the author, via atmos)
The state of a value whose block ended is no longer confused with
`::done::`: `::dead::` is `::void::`, `is.dead` is `is.void`, and the
texts say "void" (`invalid access : void <kind> [pinned at ...]`,
`invalid ?? : unexpected void task`, `invalid status : unexpected void
task`). `void` is reserved as a label, as `done`; `dead` is a label as any
other (before, a label `::dead::` compiled and `t ?? ::dead::` tested the
state, not the label). No hint for the old names (the author: "sem o
passo 3"). Manual "Void Values" and its links, IDIOMS, MIGRATE 9e; tests
goto-err-31, dead-03. Ports: 11 lines of `::dead::`/`is.dead` (doom 4,
env-ray 4, ray-lessmilk 2, sdl-tux 1), env-sdl tst/texts.out 10 lines.
Merged on the author's "sim" (96d3a579). Gate: asan make test 0 fail (19
fsanitize; cases 1032), test-cfgs 96; TSan 0 warnings (17 thread
programs); callgrind p/q = main; port compile identical.

## 2026-12-20: `until c` lost the event after a `return` (sdl-flare)
Reported by sdl-flare in its migration (via atmos): `val p = await :X
until ok(it)` gave nil when `ok` left by `return`. The plain predicate of
PT_PIPE ran with the event in the runtime payload, which the `return`
replaced. pred() in task.c now saves the payload around the call
(dropped if the predicate raises). Affected: await/while/loop on with
until; not watching (no value), await lock (no pattern predicate), nor
`-> filter`. Cases await-until-02, thread-91. Until bench +1.7% (still
-15% against the filter). Merged on the author's "sim" (ae219ca6). Gate:
asan make test 0 fail (19 fsanitize; cases 1034), test-cfgs 96; TSan 0
warnings (18 programs; thread-84 differed once in output, 10 reruns
identical); callgrind p/q = main.

## 2026-12-20: `goto ::done::` is the `return` of a task (the author)
`goto ::done::` ends a task as `return` with no value: its defers run,
and `await t` (as `await @t ::done::`) wakes. The parser turns it into a
call to `return`; the resolver refuses it outside a task (`invalid goto :
unknown label ::done::`). Accepted wherever a `return` is (also in a
defer, unlike a plain goto). Manual section Goto and its error list;
cases goto-done-01, goto-err-32. Merged on the author's "sim"
(611b8899). Gate: asan make test 0 fail (19 fsanitize), test-cfgs 96;
port compile identical (compiler only: no TSan, no callgrind).

## 2026-12-20: `::done::` by hand as the last statement of a task (the author)
The label `::done::` may be written as the last statement of the body of
a task, where the task ends anyway (the author's "B"): labels.c drops it
(done_last). Anywhere else, marked (`-> emit`), in a function or in a
`spawn {}`, it stays reserved, with the new error "invalid label :
'done' is reserved : only as the last statement of a task" (confirmed by
the author). Manual section Goto; cases goto-done-02, goto-err-33,
goto-err-28 (new text). Merged on the author's "sim" (3168730e). Gate:
asan make test 0 fail (19 fsanitize), test-cfgs 96 (compiler only: no
TSan, no callgrind).

## 2026-12-20: the end of a task goes to its one awaiter; `await true` is gone (the author)
The end of a task awaited by one trail goes only along the path to that
trail (task.c, `task_end_emit`, the ONLY_* globals); it goes to all when
two awaits or more see it, when a pool is awaited by `:any`/`:all`, or
when the task has a tag. A task awaited by none emits nothing. `!p` no
longer sees a directed end. `await true` is gone (the author's "B"):
`await true`, `watching true`, `every true`, `loop e on true` and `true`
inside `< >` are the compile error "invalid await : unexpected true"
(confirmed by the author), and a `true` as data raises it at run time;
the zero tick of `mute t(false)` wakes no await. 166 cases migrated.
MIGRATE 9g; port sites: sdl-flare 1, env-pico 1. Merged on the author's
"sim" (e3f42232). Gate: asan make test 0 fail (19 fsanitize), test-cfgs
96; TSan 18 programs, 0 warnings, same output; callgrind p +0.9%, q
-1.1%, task-end bench -51% (6.66 G to 3.28 G).

## 2026-12-20: `data.status` reads the resume stack (the author)
`data.status(t)` gives `:running` (a trail of `t`, any trail, runs the
current code), `:running.stacked` (a trail of `t` resumed what runs now),
`:awaiting` or `:done`, and a second value, `:muted` (a mute on the
task, its pool, an enclosing task, or a `mute on` block above) or `nil`
(task.c `a_task_state`, `a_task_muted`). Fixes the par-branch defect (a
task running in trail 1 while trail 0 awaits was `:suspended`).
`:suspended` is now `:awaiting`: MIGRATE 9h.1, Silent, no port sites.
Case status-01; dead-02 updated. Merged on the author's "sim" (dc730d30).
Gate: asan make test 0 fail (19 fsanitize), test-cfgs 96; TSan 18
programs, 0 warnings, same output; callgrind p and q equal to tend;
port compile identical to tend.

## 2026-12-20: IDIOMS until-in-loop removed (the author)
Branch claude/idioms-drop-until (atmos-idioms, 60b30792): the entry and
its sample line go, since `watching true` is a compile error since tend.
Merged on the author's "sim" (94e29641); make test-idioms ok, 23 rules.

## 2026-12-20: a `spawn {}` block never has a `pub` of its own (the author, option B)
Inside a pinned block (`pin t = spawn {...}`), `pub` is its owner, as in
an unpinned one: the task that spawned it, past nested blocks (task_new
keeps it in `ATask.owner`, one reference; `a_pub_task` serves `a_me` and
`set pub`). The block keeps its tag, labels (`t ?? ::x::`, `data.at(t)`,
`goto`), reference and end. A task literal has its own pub: `pin t =
spawn (task () {...})()`; `spawn task () {...} ()` stays an error (the
author's "6A"). Fixes the env-pico birds-09 trap. MIGRATE 9i.1 (Silent,
no port sites in 28 pinned blocks). Cases pub-own-01, spawn-tag-01,
native-emit-n-01, golden 0343. Merged on the author's "sim" (0c32c42b).
Gate: asan make test 0 fail (19 fsanitize), test-cfgs 96; TSan 18
programs, 0 warnings, same output; callgrind p and q unchanged; port
compile identical.

## 2026-12-20: IDIOMS await-statement stops at until/while (the author)
Branch claude/idioms-await-until (atmos-idioms, b28c74e9): the third
alternative of await-statement no longer takes an `await ... until` (a
false positive in sdl-snkrx src/shop.atm:105); tst/idioms/check.sh fails
on a hit among the lines that must not hit. Merged on the author's "sim"
(1501736a); make test-idioms ok, 23 rules.

## 2026-12-21: IDIOMS checker skips native C (the author)
Branch claude/idioms-natives (atmos-idioms, 67605484): tst/idioms.sh
takes inline and fenced natives out of the code for all rules (a false
positive of data-as-fields on a C variable `task` in doom); a rule marked
"(over natives)" reads only native C (native-text-arg). Merged on the
author's "sim" (3f49b61b); make test-idioms ok, 23 rules; ports 611 hits before
and after.

## 2026-12-21: IDIOMS from the review of ray-lessmilk (the author)
Branches claude/idioms-lessmilk (2b65dde9) and its tune (d79e5a69), from
atmos and atmos-idioms: import-block (SHOULD), constants-in-table (SHOULD,
signal), key-transitions (MUST; signal `await :update\b[^;]*\b(key_down|cursor_down)\(`,
also the `-> filter` form), module-prefix (no lib_), &[] for data
nothing writes. Merged on the author's "sim" (edd9ceb6); make test-idioms ok,
24 rules. Ports (default branches, 2026-12-21): key-transitions 0 (ray-lessmilk
already converted), MUST hits 4 before and after; constants-in-table 1364
(pico-1oom 1155, doom 70, sdl-tux 64, env-ray 15, env-pico 11,
ray-lessmilk 11, sdl-pingus 11, env-esp32 10, sdl-snkrx 10, env-sdl 3,
env-uv 2, pico-frescogo 1, sdl-flare 1).

## 2026-12-21: IDIOMS constants-in-table on resource prefixes only (the author)
Branch claude/idioms-constants (atmos-idioms, 20cbebc0): the Signal of
constants-in-table (SHOULD) is `^(val|pin) +(IMG|SND|SFX|FONT|MUS|TEX)_[A-Z0-9_]+ *=`
(the author's "sim, só os prefixos de recurso"). Merged on the author's
"sim" (726ef4c4); make test-idioms ok, 24 rules; ports (default branches,
2026-12-21) 5 hits: pico-1oom 3, ray-lessmilk 2.

## 2026-12-21: Indexing is `t[k]`; `@` is only a place (atmos-index, step 2)
Branch `index` (9ffba4ae, plan 261221-index.md): `t[k]`, `t[#]`, `t[+]`,
`t[i, j]`; a computed key is `.[k]=v`; `f [..]` is an index; `@` is only a
place (spawn/emit/await @t, on @b). No hints for `@` (the author: no
legacy); data.load/dump and to.string use `.[k]=`. etc/mig-index.py
rewrites the ports (MIGRATE 9j); claude/idioms-strings (atmos-idioms)
folded in (81a8ec0d). Merged on the author's "sim" (7ea6fa5f); gate 96/96,
TSan 18/18, callgrind unchanged (p 233.35 M, q 850.76 M), generated C of
the ports identical; all active ports pass on their `index` branches.

## 2026-12-21: IDIOMS from the Man vs Penguins review (the author)
Branch claude/idioms-lessmilk2 (atmos-idioms, 1f5433cd): emit-direct (MUST,
in the CI; Signal `=\s*\\\{\s*emit\b[^}]*\}`), state-table (SHOULD),
no-name-suffix (SHOULD, imports only). Merged on the author's "sim"
(3d55d51a); make test-idioms ok, 25 rules. Ports: emit-direct 4 hits, all
ray-lessmilk, all true (its CI fails until fixed).

## 2026-12-22: The order of a pool (atmos-pool)
Branch `pool` (3d44611f, plan 261221-pool-order.md): `tasks(n, f)`, where
`f(new, old)` puts a new task before an old one (default: at the end);
`vector.sort(ts [, f])` sorts a pool; a task of any pool enters it when
its first step ends (A.2, MIGRATE 9k.1, silent). Cases pool-order-01..04.
Merged on the author's "sim" (2907b6cf); gate 96/96, TSan 18/18,
callgrind p 233.38 M, q 853.93 M (+0.37%); generated C of the ports
identical but for the new argument of `a_tasks`; the 16 active ports
identical, plain and ASAN.

## 2026-12-22: A lambda after until/while of a pattern (pico-lessmilk)
Branch `until-lambda` (cae96e85): `watching :c until \(_, b) { ... }` calls
the lambda with all the values of the event, as `-> filter`; before, it was
a true value, with no error. Parser only; case await-until-03. Merged on
the author's "sim" (422cac07); gate 96/96, generated C of the ports
identical.

## 2026-12-22: One law for tables in `++` `++=` `<++` `++>` (atmos-concat)
Branch `concat` (0b62442c, the author's "1B 2A 3A" and then "B";
TODO-concat.md on `claude/atmos-concat`): a table on the other side of
`<++` and `++>` gives its entries, keys and tag; on a key of both, what
enters wins; `++=` never makes a new value; void operands are errors; one
wording of the errors. MIGRATE 9l (9l.1 silent). Cases concat-law-01 and
02, concat-void-01. The main branches of the 19 ports had one `<++`
(sdl-pingus, an iterator, no change) and no `++>`. Merged on the author's
"sim" (1825cf1f); gate 96/96, TSan 18/18, callgrind p 233.38 M, q 853.93 M.

## 2026-12-22: A function literal in the condition of await lock
Branch `lock-until` (6f4e0725): `await lock s (...) until \{ c } {...}`,
and `while`, is a compile error (`invalid await lock : expected condition :
got function`): there is no event to call it with, and it was always true.
Parser only; cases lock-err-until-02 and 03. Merged on the author's "sim"
(252ee28b); make test.

## 2026-12-23: A `-` at the start of a line, and `;` (from doom)
Branch `line-minus` (ce8848d5, the author's "1"): a `-` that starts a line
is unary, as `&`, but directly inside `(...)` or `[...]`; no operator, pipe
or `where` goes on after a `;`; a `;` inside a text or a comment is no
separator. Refused: no operator at all at the start of a line (179 correct
sites in the ports), and no operator after the `}` of a statement (3 of the
6 bugs; breaks `loop {...} || false`). MIGRATE 9m (9m.1 silent). Cases
line-minus-01, line-semi-err-01 to 04. Of the 19 ports, the AST of 6 lines
changes, all of them errors before. Lexer and parser only; merged on the
author's "1" (97126cdd); make test.

## 2026-12-23: A file as a task (atmos-import, atmos-lang#166)
Branch `import-task` (bda7462f): `task import "f"` gives a task whose body
is the file; `spawn import "f" (...)` and `await import "f" (...)` start it,
anywhere. The imports of the file run once, also inside an expression, and
the names that receive them are local to each run. Errors: a file that
starts itself (a cycle), and a file imported both as a module and as a task.
Known: in such a file, `pin g = import "x"` of a table that already has a
name fails at run time (`invalid pin`): use `val`. Parser only; cases
import-task-01 and 02, import-task-err-01 to 05. The AST of the 19 ports is
identical. Merged on the author's "sim" (99fe8002); make test.

## 2026-12-23: A file as a task or a block, in place (atmos-import, #166)
The author's redesign of the entry above. Branches `import-task2`
(0d7746e8) and `import-do` (a6d472b0): `import task "f"` is
`task (...) { <f> }` and `import do "f"` is `do { <f> }`, written in their
place, anywhere: the file sees the names around it, and its own imports go
to the top of the importing file and run once. In a block, `return`,
`break`, `await`, `pub`, and `...` are of who has the import. The forms
`task import`, `spawn import` and `await import` are gone; no port used
them on main. Errors: a file that imports itself in place, and a file both
as a module and in place. Parser only; cases import-task-01, 02, err-01 to
03, import-do-01, err-01 to 03. The AST of the 19 ports is identical.
Merged on the author's "sim, merge do import-do" (95b25356); make test.

## 2026-12-24: The least integer in data.dump and data.load (from doom)
Branch `load-min` (7b18be8f): `-9223372036854775808` in a text
(`-2147483648` with integers of 32 bits) is read as an integer; it was a
float, since the reader checked the digits before the minus. `data.loadx`
has the same reader and changes with it. Not changed, the author's choice:
the literal in a program, and `to.number` of a text, are still floats.
Cases load-int-min-01 and 02 (32 bits). Merged on the author's "sim"
(7097b7dd); gate 96/96, TSan 18/18.

## 2026-12-24: C diagnostics as errors (from doom)
Branch `c-diag` (1855499d, the author's "A e A"): the C of the preludes and
natives is no longer compiled with `-w`. incompatible-pointer-types,
implicit-function-declaration and int-conversion are errors, at the line of
the .atm; the other warnings show. `cc.src` and the runtime keep `-w`. A
class is turned off by `cc.flags`. Checked with gcc 13, gcc 14 and clang 18.
No program of the 19 ports has one of the three; env-sdl env.atm:434 gives a
warning (format-truncation), which the suites over env-sdl that compare
stderr will see: MIGRATE 9o. Cases in tst/cli. Merged on the author's "sim"
(69b00c83); gate 96/96, TSan 18/18.

## 2026-12-25: Reads of fields with no search (from doom)
Branches `static-fields` (242983d7) and `site-cache` (346c63b3), the meaning
of a program does not change:
1. `m.x`, of `val m = import "f"`, reads the variable of the module, when the
   whole program only reads the table: no `set m.x`, no `unpin m.x`, no other
   name for it, no `$m` in a native.
2. `K.x`, of a literal `&[...]`, is its number or its boolean, or is read at
   the entry where the constructor puts it (`a_index_at`, which checks the
   key). So is a field of a module that is not a name.
3. Each other `t.x`, read or set, remembers the entry of its last hit, in 2
   bytes, and checks the key there (`a_index_site`, A_SITES). Off on the
   boards (not measured on a board; -DA_SITES=1 turns it on), and with
   threads.

doom, demo3 with no drawing, in instructions: 15,152 M before, 13,491 M with
1 and 2 (-11.0%), 11,034 M with the three (-27.2%); 3465 places, 7 KB. Its
75 tests pass. No static guess for the other tables (0.3%).
Cases fields-01 to 06, err-01, 02, and tst/cli. Manual: Import, constants,
and, in Emit, the effect in a task of an outer pool (idiom effect-task).
Merged on the author's "Sim"; gate 96/96, TSan with no warnings.

The case thread-84 depends on the time: the thread may end between the
`await` and the `until`, and `seen` is then 3 or 4 (4 of 220 runs under
TSan, also without the change). Fixed on 2026-12-25: the count and `done` are
read in one lock.

## 2026-12-27: A spawn block in a pool, and as the value of a block (from pico-lessmilk)
Branch `spawn-block` (0d3fe410). Both forms promote the block to a task, as
`pin t = spawn {...}`, with `pub` as its owner:
1. `spawn @p {...}`, also with a tag: the task, or nil if the pool is full.
2. `pin t = if c { <...> ; spawn {...} }`, also in a `do` or a `match`. With a
   `val`, or no holder, it is an error as before.

The author's choices: (a) the block is part of its task, so the pool must be
inside that task, also when the block does not name `pub`; if not, the spawn
raises `invalid spawn : the pool is outside the task of the block; use a named
task`. It is a run-time error, since the pool may be an argument, and in a
function the task is the one of the caller. (b) `[a = spawn {...}]` and
`f(spawn {...})`, which were a silent nil, are the compile error `invalid spawn
: a spawn block has no value; use a named task`; no port has one.
MIGRATE 9p. Cases spawn-block-01 to 06, err-01 to 10. Merged on the author's
"sim, merge do spawn-block quando os testes passarem"; gate 96/96, TSan 18/18.

The manual then says that a block never outlives its own task, but may outlive
another task that it only refers to, with an example (branch `spawn-doc`,
manual only, merged on the author's "sim, merge do spawn-doc também",
2026-12-28).

## 2026-12-28: An abort awakes who awaits the task (abort-wake)
Asked by the author ("sim, usa :done e :done.aborted e manda implementar os
dois"):
1. `abort t` and `abort ts` awake who awaits the task or the pool, inside the
   `abort`, after all that ends with them ended. Only what the `abort` names:
   the nested tasks, and what ends with its block, stay silent.
2. The end of a task or a pool that a `set :out` took out of its block awakes
   who awaits it anywhere, also at the end of the block. What the ending
   block still holds does not awake.
3. `data.status(t)` gives `:done.aborted` for any end that is not the end of
   the body (an abort, also of itself, the end of the block, an error that the
   task threw).

`loop t in ts { abort t }` also visits the tasks that who awakes spawns, as any
loop over a pool, and may not end; `abort ts` visits none (in the manual).
A task with a tag that no await named so far ends with no emit to all (AW_TAGS).

Cost, in instructions, 200,000 tasks with no waiter: `abort t` +2.5%, `abort ts`
+1.5%, with a tag +2.7%, natural ends +1.6%.
MIGRATE 9q (all silent). Cases abort-wake-01 to 08, out-end-01 to 05; task-end-01
changes. Gate 96/96; doom 75 of 75; env-uv, env-sdl, sdl-pingus and sdl-flare as
with main. TSan 17/18, with no warnings: the case thread-89 depends on the
time, as thread-84 did, also without the change. Fixed on 2026-12-28: the
count and `done` are read in one lock (0 of 400 runs differ under TSan, 4 of
400 before).
Merged on the author's "sim, merge do abort-wake quando os testes passarem".

## 2026-12-28: The states of a task, in a table (state-table)
From atmos-pin#40: the manual, in Void Values, has a table of the states of a
task (running or ended, in or out of its scope), and says that the scope of a
task of a pool is the block of the pool. Manual only.
Merged on the author's "sim, merge do state-table".

A pool as an operand of `++`, `++=`, `<++`, and `++>` stays accepted, and gives
a copy, a table of its tasks at that moment: the author, 2026-12-28, "mantém ++
com pool sem erro". The error that had been asked for (branch `pool-concat`,
not published) is not merged.

## 2026-12-28: A void task is done, and keeps its status (void-done)
From atmos-pin#40, which changes a part of atmos-tag#9:
1. `t ?? ::done::` and `data.at(t, ::done::)` are true for a void task. Any
   other label is still an error (`invalid ?? : unexpected void task`).
2. `data.status(t)` of a void task gives the status of its end, `:done` or
   `:done.aborted`.

Both were errors, so no program has to change (no MIGRATE item). Case dead-02.
Gate 96/96, TSan 18/18.
Merged on the author's "sim, merge do void-done quando os testes passarem".

## 2026-12-28: The CI failed since 2026-12-24, by a test (ci-cd5)
The case cd5 of tst/cli (1855499d) had an incompatible pointer in a C file of
`cc.src`, to check that such files show no diagnostics. From gcc 14 on that is
an error by default, and the runner (ubuntu-26.04) has a newer gcc than the
gcc 13 of the gate. The case now has an overflow, a warning in every version.
Checked with gcc 14: the old case fails as in the CI, the new one passes.
From now on: test-cli also with gcc 14 before a merge, and a look at the CI
after each push to main.
Merged on the author's "sim, merge do ci-cd5".
