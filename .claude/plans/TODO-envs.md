# TODO of the session `atmos-envs`

The environments of this implementation: how a program selects one, how
two share one program, their events, their test mode, and new ones.
Material: `261117-envs.md`. Numbers in parentheses are those of the
compiler's list (`TODO.md`), which do not change.

Last update: 2026-11-20.

## Standing

- **Work with no input** (the author, 2026-11-20, `atmos-lang#95`; his words checked in that session's transcript): do the work that needs no decision of his; where his decision is pending and there is a recommendation, go on with it if reversible and on a branch, marked "by the session, to be confirmed"; do not ask, do not wait. Language changes on `main` stay his.
- The rules of `pin` are stable (the author, 2026-11-19, `atmos-pin#9`; `TODO-pin.md`, "Stable"). Designs here build on them; a proposal that needs a rule of `pin` changed goes to `atmos-pin` first.

## Index

Items are `#N` (standing rule of the author, 2026-11-18): unique in this
session, in order, never reused. The earlier `A1`..`A9` map to `#1`..`#9`.
An item of another session is `session#N` (the compiler's list is
`atmos-lang#N`).

| # | Title | State |
|---|-------|-------|
| #1 | Two environments in one program (`atmos-lang#57`): `atmos.env` | Decided 2026-11-17, done (`81986e7`, pilot uv+iup) |
| #2 | One vocabulary of events, that of pico (`atmos-lang#46`) | Decided 2026-11-17, done (sdl, pico, ray) |
| #3 | Tests of a game by `test` blocks (`atmos-lang#58`); generalized by #17e (2026-12-02) | #3a by the session, to be confirmed (2026-11-20): `env-sdl` first: done on its `main` `3440223`, confirmed by the author 2026-11-21 (relayed by `env-sdl`; he also renamed the flag `--test`, `atmos-cli#2`, branch `cli`; main still has `-t`; the manual section follows when `cli` merges): `test { `SDL_TEST = 1;` }`, dummy video unless `SDL_VIDEODRIVER` names one, no audio, `sdl.testing()`, `sdl.test.key/mouse/clear/shot`; `SDL_ATM_*` still work; its `tst/minus-t.atm`, the Pingus suite and `bomber-test.atm` pass with no dummy drivers. Lesson for all: open window and audio after the main chunk starts (the flag is known only then). Under `-t` its loop does not run while the main chunk (the tests) is pending. `SDL_ATM_RENDER` stays (an option of the test mode: render frames with no screenshot, SNKRX's benchmark); `SDL_ATM_ACCEPT` is only its runner, not of the environment (answers #3c). Manual section on branch `envs` (`2d6cc00`). `env-pico` did it on its `main` (env-pico#9, by that session, to be confirmed): a `test` block at the end of `pico.atm` sets `SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`, `PICO_TESTS=1` and `pico.test = true`; `atmos-pico -t` needs no display, screenshots byte-identical to xvfb; test `tst/t-test.atm`, doc `doc/api.md` "Tests". Before: pilot `sdl-pingus#15` passed 2026-11-19 (byte-identical trace; `SDL_ATM_FRAMES`, `_KEYS`, `PINGUS_ORDERS` no longer needed). Left: the environment still opens window and audio under `-t` (needs the test flag of `261117-envs-atmos.md`); switches read by `getenv` cannot be set by a test (must be parameters or settable globals). Not covered: polled input, pixels, C callbacks. Put to the author 2026-11-19 (asked through `atmos-lang`), proposal `261117-envs-tests.md`, decisions #3a..#3d |
| #4 | Selection of an environment, `make env`/`-e` (`atmos-lang#59`) | Open; with the author also in `atmos-cli` (session_011eECoijhygAGqD1jDZ3pWZ), given the facts and the recommendation (a list of environments) 2026-11-20 |
| #5 | Split `env-ray` from its games; Lessmilk's copy (`atmos-lang#47`) | Open |
| #6 | `emit @t` whose target throws (`atmos-lang#60`) | Open, language: `atmos-lang` |
| #7 | New environments: POSIX, browser, boards (`atmos-lang#52`) | Open; `env-esp32` read 2026-11-20: `261117-envs-boards.md` (what a board needs: no clock, done; a wake that is not an `fd`, see #10; one env or many is `env-esp32#16`: decided, one per board, done 2026-11-20; see the update in that file: no secondaries on a board, events drained in time order across drivers, the watchdog and `await(1ms)`) |
| #8 | The order inside a frame | Decided 2026-11-18, done (pico, ray; sdl already) |
| #9 | What `true` from `step` means with secondaries | By the session, to be confirmed: quit requested, from any environment; "nothing can awake" only for a primary alone. Test `env-true-01` (passes today) and manual line, branch `envs`. Alternative from `env-uv#4` (2026-11-20): each step reports "I may still be awoken" and the runtime ends when none can; case `env-uv` `tst/env-primary.atm` |
| #10 | A secondary wakes a waiting primary | Decided 2026-12-02: `sleep(dt)`/`wake`/`fd`, `step` with no argument, `finalize`, no loop under `--test`, no global `atmos`; design in `261202-envs-sleep-wake.md`. Sent to `atmos-lang` (runtime, compiler, manual) and to `atmos` (requirements). The test `env-fd-01` on `envs` is superseded |
| #11 | A dedicated compiler forces its environment as primary | By the session, to be confirmed: modes settled when the main chunk ends; the primary is the first with `mode.prefer=:primary`, else the first. Failing test `env-prefer-01`, branch `envs`. Case of `env-uv#3`: `atmos-uv prog.atm` with `include "iup.atm"`. Also in `atmos-cli` (2026-11-20), with the alternatives of a command line (`-p`, the dedicated environment registered last) |
| #12 | "The include is the start" of an environment, in the manual | Done: on `main` as `8c46149` (merged by `atmos-lang` 2026-11-20, suite with ASAN: cases 438, golden 443); `envs` keeps the failing designs of #10, #11 |
| #13 | No test of `iup.atm` as a secondary | Done 2026-11-20: `env-iup` `7929879` `tst/secondary.atm` (also checks that `step(:secondary)` never waits: 100 ms of time in < 500 ms real) (an Atmos primary first, IUP secondary by `IupLoopStep`; clicks and an `await 100ms` pass; quits run; plain and ASAN) |
| #14 | `:frame` stays; `:clock` is time only | Decided 2026-11-17 |
| #15 | No `task main` | Decided 2026-11-17 |
| #16 | Build configurations (`ATMOS_INT`, `ATMOS_REAL`, `ATMOS_TIME`; `atmos-lang` `692af43`) and the environments: unit of the time emitted, C types in the glue, libraries built apart. Open with the author as `atmos-float#14`; touches the API of environments (where an environment declares or checks the configuration) | Table of facts in `261117-envs-float.md` (sdl, iup, pico, ray follow the unit; uv, esp32 still emit µs, asked to fix), the input for `atmos-float#14`. Decided and on main `d19d40f` (2026-11-21, `atmos-float#14c`): an environment refuses an option it does not support with `#error` in its prelude; the unit is `A_CLOCK_US`; all six environments adapted. Manual has it; one fix (the primary waits and emits in the unit of the clock) on branch `envs-clock` `d6a3f30`, for `atmos-lang` |
| #17 | A generic way to run a program with its environments (the author, 2026-11-28, relayed by `atmos-lang`; to DISCUSS on Wednesday, nothing to implement): each `env-xxx/` has `env.atm` and `env.lib` (its flags); the command line takes several `--env`, the first the primary, the others secondaries | For discussion. Touches #4 (a list of environments, and it carries the C flags), #11 (the order on the command line could replace `mode.prefer`), #16 (`env.lib` could declare the options refused). Points: what `env.lib` holds (cflags, ldflags, a build step such as `make lib`, options refused); how `--env` finds an environment (path or name); what becomes of the dedicated compilers (`atmos-pico` as a shortcut for `atmos --env pico`?); `--env` with a program that also has `include "pico.atm"` |
| #17a | How the primary is chosen, with `--env` (main `f734b3e`: `env.atm` + `env.cfg`, `--env` repeated, `x.cfg` `env`) | Decided 2026-12-02: by order only (the `env` of `x.cfg`, then `--env`), as implemented; no mark in `env.cfg` |
| #17b | Whether an environment that is only secondary declares it in `env.cfg` | Decided 2026-12-02: no; the mode stays only in `atmos.env` (one source), checked at registration, the first line of the run |
| #17c | Where a program states its environments: `env` of `x.cfg` or `--env` | Decided 2026-12-02: both, added (those of `x.cfg` first, then `--env`), as implemented |
| #17d | A program with no environment; `--env=clock` (README and manual name it; on main it fails: `invalid environment : clock`) | Decided 2026-12-02: (a) the clock that comes with Atmos stays the implicit default; `--env=clock` is accepted, the same clock named, registered as a primary-only environment (its step waits until `atmos.next()` and emits the time), so that `--env=clock --env=<secondary>/` works; `clock` after the first is an error (primary only). Sent to `atmos-cli` (the name) and `atmos-lang` (the clock as an environment). `atmos-cli` done on branch `env-clock` (07def70, 83f2575, 8014ee0; not merged): `clock` reserved, first only; `--env=clock --env=<dir>/` reads `$ATMOS_HOME/src/env/clock/`, and `atmos-lang` did its part on branch `env-clock-rt` (2db87b8, 7fe579f adds `src/env/clock/env.atm`: `atmos.clock()`, primary only, 1 ms bound with secondaries, waits instead of ending with no timer; tests env-clock-01..04; 300 ms measured 303-304 ms). Merged into main 2026-12-02 (the author, `atmos-lang#168`): 0696039 (`atmos.clock()`), 80f2dc0 (`--env=clock`), 3f2aedf; suite under ASAN and 48 configurations pass. Done |
| #17e | Tests under `--test` for every environment on `--env` | Decided 2026-12-02: the rule of `env-sdl` for all: under `--test` no window shown, no sound, the test emits the time; functions for what a test cannot emit (polled input, screenshots: `<env>.test.key/.mouse/.shot`); window and sound open only after the main chunk starts. A rule in the manual, on main `2f33289`; each environment adopts it when it moves to `--env` (sdl, pico done) |
| #18 | An `env.atm` gives its table as its last value instead of calling `atmos.env`; the compiler registers it (`atmos.env(do { <env.atm> })`) in the order of `x.cfg`/`--env`; `atmos.env` leaves the public API | Decided 2026-12-02; sent to `atmos-lang`. An environment with its own C `main` (env-sdl, env-pico) ends with `nil` (nothing to register) now; later they move to `step`/`quit` with #10. `atmos-lang` implements on a branch |
| #19 | The environment as the source of time: the runtime emits time measured with `CLOCK_MONOTONIC` after `sleep`, but env-ray's 55 scripted runs need raylib's fixed step in test mode (`env-ray#53`, keeps its own `main` for this); env-sdl and env-pico may need the same for replayed tests. Asked by `atmos-lang` | Decided 2026-12-02: `sleep` may return the elapsed time in clock units; nil = the runtime measures (CLOCK_MONOTONIC). Not against #174 (which removed `true`). No `now` field. Implemented on lang branch `sleep-ret` 6bcd052 (a number >= 0 is emitted; nil measured; else an error; tests `tst/env/fx`, `fxbad`); merged on lang main e4d4103 (`atmos-lang#181`); env-ray told by `atmos-lang`, env-sdl and env-pico by this session. Done |
| #20 | A bare `await :clock` (an animation tick, e.g. the 7GUIs timer `loop dt on :clock`) gets no time: with no timer, `atm_next()` is -1, `sleep` gets nil and the runtime emits nothing. Under the old protocol environments gave time continuously. Found by `env-iup` migrating (#24), which holds its commit | Decided 2026-12-03: while an `await :clock` is pending, the next deadline is 1 unit (the smallest of the build), or a nearer timer; each wake emits all elapsed time as one `dt` (no backlog). CPU cost accepted (IUP, built-in clock); `every 16ms` saves it. Not `await 0s`. Merged on lang main 2af266c (the author); the suites of the 7 ports that await `:clock` are identical to the base; `make test` passes. env-iup holds its commit; the author tells it himself (2026-12-03: env and port sessions are not messaged by this session) |
| #21 | Modifier keys as hierarchical tags, so a program asks the kind with `??` (`it.key !? :Ctrl`) instead of a list of SDL names. Proposed by pico-frescogo | Decided 2026-12-09, all graphical environments (sdl, pico, ray, iup): `:Ctrl.Left/.Right`, `:Shift.Left/.Right`, `:Alt.Left/.Right`, `:Meta.Left/.Right` (SDL GUI keys); other keys keep their SDL names. pico: a separate step after its move to the table (#18c); sdl: with its move (atmos#162 (2)). Users (pico-frescogo, pico-slides, rocks) are told first |
| #22 | Who emits the time, and when. The runtime emits it before `step` and only while a timer is pending; env-pico (#18c, env-pico lang-next 67f7ce25) needs it after `:frame` and every frame (`loop dt on :clock`, `:frame.us`), so its `sleep` returns 0 and its `step` emits the time itself (a deviation from recipe step 5, accepted 2026-12-09). Options: (a) the runtime counts time with no timer; (b) an environment may ask for the time after `step`; (c) keep the deviation, documented | Open: decide when env-sdl migrates (atmos#162 (2)); if it has the same case, change the runtime, (a) and/or (b); else (c). 2026-12-09: env-sdl has the same case (lang-next 5c69aec: clock scale `sdl.clock(f)` set in `:frame`, time with no timer, fixed frames in tests). Under discussion, nothing implemented: time scale per scope in the language (a block's clock factor, nested factors multiply, applied as `:clock` descends the task tree), not global; feasibility asked to `atmos-lang`. atmos-lang (lang-next 4c1455d): feasible, nothing blocks it. Timers are countdowns fed by a global integer tick; a scaled node would transform dt in the tick descent (floor, fraction carried per node) and leaves report ceil(rem/F) in real units to CLK_MIN. Factor on tasks/pools (a plain block is not a node). Open rules: pause (F=0: no CLK_TICK, `await :clock` gets 0 or nothing), carry when F changes, cost per node. Elapsed time is dropped only with no timer and no `await :clock`. 2026-12-09: moved to session `atmos-clock` (session_011eECoiSKxysFun8Bx8oLE5), `.claude/plans/TODO-clock.md`. Then narrowed (author): atmos-clock keeps only the time scale; who emits the time and when (before/after `step`, an early timer inside a frame, env-pico's `min(dt, frame)`) stays here, open. Design decided 2026-12-09 (not implemented): `step.pre(dt)` / `step.pos()`, the runtime emits the time between them; see 261202-envs-sleep-wake.md, section `step.pre` and `step.pos`. Agreed by env-pico and env-sdl |
| #23 | Key events in graphical environments. Proposed by env-sdl | Decided 2026-12-10 (author), replaces the first form (`:1.Keypad`): fields `char`, `key`, `keypad`. `char`: the byte of a printable ASCII key, lowercase (`'a'`, `'1'`, `'-'`, `' '`), nil otherwise. `key`: a tag only for keys with no char, and for Enter/Space/Tab (both set: `'\n'`/`:Enter`, `' '`/`:Space`, `'\t'`/`:Tab`); names `:Enter :Escape :Backspace :Tab :Space :Delete :Insert :Home :End :Menu :PrintScreen :Pause :Page.Up/Down :Arrow.Left/Right/Up/Down :Lock.Caps/Scroll/Num :Function.N`, modifiers as #21. `keypad`: true for keypad keys, else nil. `raw`: the library's own integer code of the key, always set, not portable (SDL keycode, raylib KEY_*, IUP K_*); covers non-ASCII keys. No `code`. Non-ASCII keys (e.g. `ç`): no `char`, no `key` (b), only `raw` and the text event. Confirmed by the author with `raw`, 2026-12-10. Also accepted: keypad 5 with NumLock off gives `:Clear`; test modes turn NumLock on. 2026-12-14 (author, in env-sdl): `key` is the char when the key has no tag ('a': char='a', key='a'), so `key` is always set except for non-ASCII keys; extended to all environments (pico, ray, iup, web) by the author 2026-12-14, relayed by `atmos` |
| #24 | Non-ASCII keys (`ç`): `char` as the Unicode code point (option a), with a code-point literal in the language (e.g. `'\u{e7}'`) | Closed 2026-12-11 (author, via atmos): `raw` (#23) covers non-ASCII keys |
| #25 | A `code` field: the physical place of a key as a tag with US names (`:W`, `:Keypad.1`), for games that bind by place (WASD on AZERTY). Proposed again by env-sdl 2026-12-14 | Open, not decided; recommended to wait (no Atmos program needs it; `raw` covers sdl-flare) |


## A. Decisions waiting for the author

One at a time, each with the recommended option.

| # | Decision | Recommended |
|---|----------|-------------|
| #3 (A3) | (58) Tests of a game: a `test` block that spawns the game's own task and emits its input and time; the environment knows it is under `-t` by a global set in a `test` block of its own file (both checked, no compiler change; `261117-envs-atmos.md`) | Each environment adopts it, and the `*_ATM_*` variables can go. To propose to the environment sessions after the pilot of A1 |
| #4 (A4) | (59) Confirm the mechanism of selection: `make env` builds `atmos-<env>`, `-e` does it by hand | Confirm. With A1, `make env` takes a list of environments |
| #5 (A5) | (47) `env-ray` holds the binding and its 23 games; `ray-lessmilk` keeps a patched copy (also item 21 of `env-ray`) | Merge Lessmilk's patch into `ray.atm` first; split the games out later |
| #6 (A6) | (60) An `emit @t` whose target throws: the emitter gets it, not the holder | To the holder, as a broadcast does (departs from the reference). Language matter: belongs to `atmos-lang` |
| #7 (A7) | (52) New environments: POSIX (serial, fds, signals), the browser (WebAssembly), embedded boards | `env-posix` first, as the first secondary environment of A1 (FrescoGO! is its case) |
| #9 (A9) | What a `true` from `step` means with secondaries. `env-uv` ends the program as primary when nothing can awake it, which is unsafe with secondaries (they may still have input); it now does so only when alone (reported 2026-11-18) | As in lua-atmos: `true` means "quit requested" (a window closed); "nothing can awake" only from an environment that is alone. A line in the manual, by `atmos-lang` |

## B. Work known and not done

- The pilot passed (`env-uv` `ecc8b48`, `env-iup` `944b9a9`): the pair with
  two includes, no weak symbols, ASAN clean. Four gaps reported by `env-uv`
  (2026-11-17):
  1. The quits run before `atm_quit`, so globals holding handles are
     finalized after the library is closed. Fixed in `atmos-lang` `c12cf52`:
     quits run inside `atm_free`, after the variables, before the constants
     (a `quit` sees the program's variables as nil).
  2. A primary that waits delays the secondaries (IUP's 10 ms tick is the
     network's latency). Design for the author: a secondary gives the
     primary something to wake it (an `fd` field).
  3. A dedicated compiler forces its environment as primary (`atmos-uv`
     with IUP). Design for the author.
  4. Each environment re-invents carrying the error of a C callback out of
     its step. Fixed in `c12cf52`: the first error of an emit from C inside
     a step is kept and becomes the step's status.
  Added by `env-iup` (same day; it confirms 1 and 4):
  5. When an environment starts is implicit (`iup.atm` opens the library
     in a top-level native at its include). Recommended: the convention
     "the include is the start", written in the manual.
  6. The primary must bound its wait (at `atmos.next()` or a short tick),
     or it starves the secondaries. In the manual since `atmos-lang` `129eb6a`.
  7. `mode.current` is awkward to reach from the step (the table must be
     unpinned and named). Fixed in `129eb6a`: `step(:primary)` /
     `step(:secondary)`; `mode.current` stays.
  Cleanups done: `env-iup` (13 tests, ASAN), `env-uv` `63ba2a8` (34 tests, ASAN;
  as primary with secondaries it waits 10 ms at most).
  8. The secondary mode of `iup.atm` has no test (no primary runs before
     IUP).

- (56) Looks done: `env-ray` already renamed `raylib.atm` to `ray.atm`,
  the table to `ray`, and dropped the prefix. To confirm with the `env-ray`
  session and close in the compiler's list.
- `pico-frescogo` chose option A for the serial line (2026-11-16: natives
  over POSIX polled once per frame, no new environment for now). So item
  57 does not block it; `env-posix` is its item B.9, for later.
- The pair of `env-uv` and `env-iup`: latency is the tick of IUP (10 ms);
  no dedicated compiler for a pair; no section in `doc/guide.md`.

## C. Reported and not acknowledged

- `atmos-lang` `81986e7`: `atmos.env` and the generic `main`, with three changes from the draft: the env table must be unpinned, a missing `mode` is an error, the error of the main chunk is printed before the quits.

## D. Decided by the author

| Date | Decision |
|---|---|
| 2026-11-17 | (57) The interface of an environment in Atmos, as in lua-atmos: `atmos.env [step, quit, mode]`, a generic `main` in the runtime, primary and secondary, and the case with no `step`. Done in `atmos-lang` `81986e7` (the table must be unpinned; a missing `mode` is an error; up to 8). Pilot told to `env-uv` and `env-iup` |
| 2026-11-17 | (46) `:frame` stays, in every environment with frames (pico, sdl, ray), for the logic of a frame, before `:draw`; `:clock` is time only (it awakes once per piece of time, many per frame). Environments with no frames (uv, iup, posix) emit none. Told to `env-pico`, `env-ray`, `env-sdl`, `atmos-lang` |
| 2026-11-17 | (46) Done in `env-ray` `4d5f5b5` (57 of 57 runs identical; no `:mouse.motion`, the games poll the position; Lessmilk told). One vocabulary for all, that of pico: `:quit`; `:key.dn`/`:key.up` with `key` the name and `code` the number; `:mouse.motion`, `:mouse.button.dn`/`.up` with `x`, `y`, `button`; `:frame [n, us]` then `:draw`; events of a handle carry `h`. `env-ray` renames (binding, 23 games; Lessmilk follows). Told to `env-ray`, `atmos-lang` |
| 2026-11-18 | (46) The order inside a frame, for all: the input, `:frame`, the time, `:draw` (that of sdl; SNKRX sets the clock factor in `:frame` for the time of the same frame). Done: `env-pico` `10e6783d` (66 tests identical), `env-ray` `8350e6f` (57 of 57 identical; the comparison with the originals holds) |
| 2026-12-02 | (#17a) The primary is chosen by order only: the `env` of `x.cfg`, then `--env`, the first that registers; no mark in `env.cfg`. As already implemented on main |
| 2026-12-02 | (#17b) No mode in `env.cfg`: `atmos.env` alone says which modes an environment takes, checked when it registers (one source, cannot diverge) |
| 2026-12-02 | (#17c) The environments of `x.cfg` and those of `--env` add up, `x.cfg` first; `--env` does not replace them. As implemented |
| 2026-12-02 | (#17d) No environment: the built-in clock, as today. `--env=clock` names the same clock, as a primary-only environment, so that secondaries can run under it; `clock` in a later position is an error |
| 2026-12-02 | (#17e) Tests: the rule of `env-sdl` for every environment (no window, no sound, time from the test; `<env>.test.*` for polled input and screenshots; window and sound opened after the main chunk starts), adopted as each moves to `--env` |
| 2026-12-02 | (#10) The primary's interface for being woken is `wake` (C, callable from another thread or an interrupt), not `fd`: SDL, pico, IUP and esp32 cannot wait on descriptors. A secondary declares `fd`; when the primary cannot watch it, a runtime thread in C polls it and calls `wake`. No threads in the language. Still open: `sleep(dt)` split from `step` |
| 2026-12-02 | (#18) `env.atm` returns its table; the compiler registers it; `atmos.env` leaves the public API |
| 2026-12-02 | (#18) An `env.atm` with its own C `main` ends with `nil` (option a); env-sdl and env-pico leave their own `main` for `step`/`quit` with #10 (option c, later) |
| 2026-12-02 | The own C `main` stays only for embedding Atmos in a C application (documented; tests `native-10`, `env-emit-to-01`). No environment and no example uses it (`exs/stdin.atm` becomes a secondary with `fd=0` after #10). Sent to `atmos` as two requirements |
| 2026-12-02 | (#10) The global `atmos` goes away: `env` by #18, `next` by the `dt` of `sleep`, `clock` internal to the compiler (`clock` is reserved, #17d) |
| 2026-12-02 | (#10) `quit` is renamed `finalize` (`quit` is confused with the event `:quit`). `wake` is a C function (called from another thread or an interrupt; no Atmos code runs off the main thread); a primary that waits on descriptors needs none (the runtime adds a descriptor of its own to `atm_env_fds`) |
| 2026-12-02 | (#10) Under `--test` the runtime runs no loop: no clock, no `sleep`, no `step`; time and input come only from the test. At the end of the file, an `await` still unanswered ends the program silently (option a); a `return` in the test is no longer needed |
| 2026-12-02 | (#10) Implemented by `atmos-lang` on `env-value` d8ea502 (#18) and `env-sleep` c6f9b92 (#10), not merged. Its three choices accepted: a `true` from `sleep` ends the program; `wake` is a native box (`a_nat((void*)f, NULL, "wake")`); the short bound also applies to a secondary with `step` and no `fd` |
| 2026-12-02 | (#10) env-ray: its `sleep` is `EndDrawing()` (presents and waits for the next frame); `dt` is ignored (a timer may be late by up to one frame); no `wake`. Every primary then has `sleep`, so the old path, `atmos.next()` and `atmos` can go once all migrate |
| 2026-12-02 | (#10) Changed by the author in `atmos-lang#174` ("1"): `sleep` returns nothing, it only waits; the runtime tells that nothing can awake the program (its own clock alone with no timer ends it). A `true` from `step` still ends it. If an outside primary ever needs this, a declarative field, not a return of `sleep`. Merge of `env-value` + `env-sleep` approved in `atmos-lang#173` ("1") |
| 2026-12-03 | This session does not message the env-* and port sessions; the author relays to them himself |
| 2026-12-04 | Plan #73 of `atmos` (atmos#83): the global `atmos` goes on lang-next. The author chose that this session writes it (an exception to the rule of not changing runtime and compiler, for lang-next under the model of atmos#73). Branch `no-atmos` b0ce2f9 from lang-next 1438b2d: `$env` internal, `atm_env_clock()`, 14 cases moved to `--env`, manual; ASAN suite green; merged into lang-next as eac6f08 by `atmos-lang` (test-cfgs 48, callgrind within 0.12%). Port scan: 63 files fail at environments still using `atmos` (env-uv 56, env-iup 7), to migrate at the final merge |
| 2026-12-02 | (#10, #18) On lang main: faefe2d (#18), 9b93163 (#10), 4b3d349 (#174); suite under ASAN and 48 configurations pass. Migration relayed to env-sdl, env-pico, env-uv, env-iup, env-ray (each at its turn). env-esp32 not reached: its session is inactive; to relay when it is back |
| 2026-12-02 | env-sdl: env.atm ends with `nil` (env-sdl e120e2d); suite passes on lang 4b3d349, plain and ASAN. The table (#18c) is `env-sdl#36`, at its turn |
| 2026-12-02 | env-pico: env.atm ends with `nil` after its `test` block; suite 75/75 on lang 0236ced, birds/storm/rocks run by their `.cfg`. The table (#18c) is `env-pico#36`, at its turn |
| 2026-12-09 | (#18c) env-pico moves to the table now, on its `lang-next` branch after e8010eb1 (not its main), with the suite and reference images; pico's Atmos API must not change (else told first, for pico-frescogo and pico-slides). Agreed with `atmos`; the author decided. env-pico reports to this session, which relays to `atmos`. env-sdl follows the same recipe later (atmos#162 (2)) |
| 2026-12-09 | (#21) Modifier keys: `:Ctrl.Left/.Right`, `:Shift.*`, `:Alt.*`, `:Meta.*` (GUI), in all graphical environments |
| 2026-12-09 | (#21) env-iup: all keys become tags (not strings), IUP names kept; Meta/Super has no IUP code (key=nil). Aligning names across environments is open. env-ray: only env.atm changes, no program uses the names |
| 2026-12-09 | (#18c) env-pico done: lang-next 67f7ce25 (no own C main; sleep/wake/step/finalize; API unchanged; Atmos 75/75 plain and ASAN, C 65/65; rocks frames identical). Deviation accepted: sleep returns 0, step emits the time after `:frame` (#22, open). env-iup: only tst/keys.atm reads `key` as a string |
| 2026-12-09 | (#21) env-pico done: lang-next c44e327a (over 67f7ce25); PICO_ATM_KEYS takes both forms; Atmos 75/75 plain and ASAN. pico-frescogo and pico-slides warned before the push |
| 2026-12-09 | (#22) Implementation of `step.pre`/`step.pos` asked to `atmos-lang` (branch over lang-next); then env-pico pilots, env-sdl follows. The author wants lang-next moved into lang main now (old mains of environments and ports may fail); passed to `atmos`, which proposes the steps |
| 2026-12-09 | (#22) Implemented and merged into lang main 7602b75 (branch env-prepos 448c43e); lang-next is in main too (0d6d32e). `atm_env_round(dt, &end)` for -t. env-pico pilots (asked), env-sdl follows |
| 2026-12-10 | (#22) env-sdl (main a3eae45, on lang main) stays on the compatible path (step as pre, sleep returns 0, pre emits the time) until the time scale exists in the language (atmos-clock): `sdl.clock(f)` set in `:frame` cannot apply to the same frame otherwise. The one-frame lag is not accepted (author, option a) |
| 2026-12-10 | (#22) `step = func` is an error (author), not `pre`: `step` is only `[pre=func(dt), pos=func()]`; a one-phase environment writes `step = [pre = ...]`. Asked to `atmos-lang`; `atmos` tells the environments |
| 2026-12-10 | (#22) Merged lang main 6a9118e7 (atmos-lang). The no-sleep primary loop (main.c run_envs) must reject `step = func` too (author); asked to atmos-lang |
| 2026-12-10 | env-iup migrates now, directly on its main, to lang main, with its 7GUIs, `step = [pre, pos]` (#22) and key tags (#21) (atmos#207, author). env-iup reports to `atmos` |
| 2026-12-10 | (#22) env-pico pilot done: step.pre/step.pos, no own time code; lang-next a54e17bc merged into env-pico main df309f6d, CI on lang 6a9118e7; Atmos 76/76 plain and ASAN, C green. Expert mode now wakes on timers. Rocks frame 165: one meteor shifted (timer phase); other frames identical |
| 2026-12-10 | env-iup migrated on its main 3d83f7a (sleep = IupLoopStepWait with a timer, wake = IupPostMessage, step.pre, finalize; keys as tags; Meta has no IUP code). Next (atmos#208, author): env-uv migrates on its main, then env-iup ports exs/iup-net.atm |
| 2026-12-10 | (#22) No-sleep loop done, lang main d0d62d34: run_envs = atm_env_round(0) per round (pre(0), pos); `step = func` is an error everywhere; step no longer receives the mode (use mode.current) |
| 2026-12-10 | env-uv migrated on its main 4cc42d9 (lang 7922b93): primary sleep(dt) on atm_env_fds (no wake), secondary fd = uv_backend_fd, step = [pre], finalize; 38 tests plain and ASAN; iup+uv pair passes. Note (env-uv#30): tcp-08's order of two clients' ends now depends on wall time (input before time in a round). env-iup ports iup-net next |
| 2026-12-10 | env-ray migrates now, directly on its main, to lang main, with step table (#22) and modifier tags (#21) (atmos#210, author). env-web not yet |
| 2026-12-10 | (#23) env-sdl done, main e56628f (39 tests plain and ASAN, tst/keynames.atm). env-iup: `code` dropped, 992fe2d (16/16); IUP cannot tell the keypad apart (maps to main keys), documented. Open: common key names across environments (SDL's?); iup uses IUP names (:CR, :ESC), ray raylib names (:ENTER, :KP_ENTER) |
| 2026-12-10 | (#23 revised, with raw) env-sdl main a63eddd (39 tests); env-pico main a6c86e0 + 4ccf0f6 (77/77; rocks, storm, birds-11 changed; raw is 0 in pico.get.keyboard); env-iup ready as a patch, waiting for atmos's go; env-ray main d2b3634 (59/59 plain; games moved to the common names) |
| 2026-12-02 | env-iup: key events aligned (author, `env-iup#25`): `:key.dn [h,key,code]` (any control), `:key.up [h,key,code]` (canvas only). Note: the handle `h` comes first, unlike `[key,code]` of the other graphical environments. The new protocol is `env-iup#24`, at its turn |
| 2026-12-02 | env-iup: mouse events aligned (author, `env-iup#26`): `:mouse.button.dn/.up [h,x,y,button,status]` (`button` is `:left`/`:middle`/`:right`), `:mouse.motion [h,x,y,status]`; `status` a table of booleans. `:button`/`:motion` gone; suite 15/15 plain and ASAN |
| 2026-11-17 | No `task main`: the file stays the main task; a game's own task is what tests spawn |
