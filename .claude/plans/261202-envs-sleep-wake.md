# The table of an environment: `sleep`, `wake`, `fd` (#10)

Decided by the author in the session `atmos-envs`, 2026-12-02. With #18
(an `env.atm` gives its table as its last value; the compiler registers
it in the order of `x.cfg` `env`, then `--env`).

## The table

```
[
    mode     = [primary=true, secondary=true], ;; the modes it accepts (#17b)

    sleep    = func (dt) { ... },  ;; primary, optional: waits up to dt, in
                                   ;; the unit of the clock (nil: no timer,
                                   ;; no bound); returns early on input or
                                   ;; on wake; may return the elapsed time in clock
                                   ;; units, nil: the runtime measures (#19)
    wake     = `:pointer my_wake`, ;; primary, optional: a C function
                                   ;; void(void) that ends the sleep; called
                                   ;; from another thread or an interrupt
    fd       = 7,                  ;; secondary, optional: a descriptor (or a
                                   ;; list) readable when it has input

    step     = func () { ... },    ;; optional: drains input and emits; never
                                   ;; waits; no argument; true ends the
                                   ;; program (#9)
    finalize = func () { ... },    ;; optional: releases, in reverse order,
                                   ;; also after an error (was `quit`)
]
```

An `env.atm` with its own C `main` ends with `nil` (#18, option a),
only until env-sdl and env-pico migrate (#18, option c).

## C

```c
void atm_env_wake (void);            // anyone: wakes the primary
int  atm_env_fds  (int* fds, int n); // a primary that waits on descriptors
                                     // takes the fds of the secondaries, plus
                                     // one of the runtime's own (a self-pipe)
                                     // through which atm_env_wake reaches it
```

## The loop of the runtime

```
loop
    dt = the nearest timer (nil if none)
    if a secondary has fd and the primary has neither wake nor atm_env_fds:
        dt = min(dt, BOUND)
    primary.sleep(dt)        ;; with fd and wake: a C thread of the runtime
                             ;; polls the fds and calls wake
    emit the time elapsed    ;; by the runtime, not by each environment
    each environment, in order: step()
```

- No threads in the language. The bridge thread is C in the runtime,
  created only when a secondary has `fd` and the primary has `wake`.
  Without pthread (board, browser), the bound applies.
- With no environment, or `--env=clock`: a built-in primary whose
  `sleep` is `poll`/`nanosleep`, with no `step`.
- A primary that waits on descriptors (clock, posix, uv) needs no
  `wake`. `wake` serves those that cannot (SDL, pico, IUP, esp32).

| Primary | `sleep(dt)` | wake |
|---|---|---|
| clock, posix | `poll(fds, dt)` | the runtime's descriptor |
| uv | `uv_run` with a timer of dt | `uv_poll` on the fds, or `uv_async_send` |
| sdl, pico | `SDL_WaitEventTimeout(dt)`, keeps the event for `step` | `SDL_PushEvent` |
| iup | `IupLoopStepWait` with a timer of dt | `IupPostMessage` |
| ray | none: the frame is its wait | none needed |
| esp32 | the semaphore, with a timeout of dt | gives the semaphore |

## Under `--test`

The runtime runs no loop: no clock, no `sleep`, no `step`, no time
emitted. Time and input come only from the test. At the end of the
file, an `await` still unanswered ends the program silently. A `return`
in a test is no longer needed (once the runtime implements this).

## What goes away

| Item | Replaced by |
|---|---|
| `atmos.env` | the value of `env.atm` (#18) |
| `atmos.next()` | the `dt` given to `sleep` |
| `atmos.clock()` | internal to the compiler (`clock` is reserved, #17d) |
| the global `atmos` | nothing: it is empty |
| the argument `mode` of `step` | nothing: `step` never waits |
| `quit` | `finalize` |
| each environment emitting the time | the runtime, after each `sleep` |
| the own `main` of env-sdl and env-pico | `sleep`/`step`/`finalize` |

## Transition

An environment with no `sleep` runs as today (its `step` waits, gets the
mode, uses `atmos.next()`) until it migrates. Each environment migrates
in its own session, after the runtime is ready.

## Migration recipe for an environment (no global `atmos`, final merge)

For each external environment (env-sdl, env-pico, env-iup, env-uv, env-ray,
env-esp32, env-web) and each port, at the final merge into main:

1. `env.atm` ends with its table (#18), not `atmos.env([...])`. An
   environment that still has its own C `main` ends with `nil` until it
   moves to the table.
2. The primary has `sleep = func (dt)`: it waits up to `dt` (nil: no
   bound) instead of calling `atmos.next()` inside `step`. It may return
   the elapsed units (#19). A primary that cannot be woken by a
   descriptor gives `wake` (a native box of a C function).
3. `step = [pre = func (dt), pos = func ()]` (#22): never waits; `step = func`
   is an error; `quit` is renamed `finalize`.
4. A secondary with input on a descriptor gives `fd`.
5. Time is no longer emitted by the environment: the runtime emits it
   between `step.pre` and `step.pos`.
6. `--env=clock` replaces any `atmos.env(atmos.clock())`; `clock` is a
   reserved name of the compiler.
7. Tests: no `return` needed in `test` blocks; under `--test` no loop
   runs (no clock, no `sleep`, no `step`).
8. C strings (lang-next 4b5549e, atmos#109a): `a_strz`, `a_str` and
   `a_strn` are gone, with no alias. Classify each use: a key, a name or
   an event tag becomes `a_tagz` (string keys are by identity since #88,
   so an `a_strz` key silently found nothing); real text becomes
   `a_bytesz`, `a_bytes` or `a_bytesn`. Known uses: 82 (env-pico 13,
   env-web 11, env-esp32 10, env-uv 10, others; env-sdl already done on
   its lang-next).
9. Exclusive ends (#14b, atmos#110a): ranges, slices, `find` and
   `math.random` changed their end. Review each environment and port
   with the one-time script `.claude/plans/261204-exclusive/review14.py`
   (lang main 52cb451; it changes nothing):
   `python3 review14.py <dir or file>...` prints `file:line: kind: code
   ;; note` per site, counts on stderr. Kinds: range, range-step (b+1
   for s>0, b-1 for s<0; floats by hand), range-var, iter-spread, slice
   (notes for `slice(s,i,i)`, `#s-1`, negative j), find (second result
   kept), random. It does not see a range built at run time. Checked on
   sdl-snxkx (the 20 sites of bad906e). Port copies on main: range 201,
   slice 83, random 54, find 0.
10. String slices (#114c, branch slices2; #115a): a string slice
    (`:slice.bytes`) is not a NUL-terminated string. Every read of
    `A_STR_OF(v)->s` on a value that comes from Atmos moves to the
    checked accessor `a_bytes_c(v)`, which raises an error on a slice.
    Known uses: 136 (env-pico 25, env-web 25, env-uv 21, doom 14,
    env-sdl 14, sdl-tux 12, env-iup 10, others).
11. Slices in Atmos code (atmos#116a): `string.sub` becomes a slice.
    Review with `.claude/plans/261204-exclusive/reviewslices.py` (lang
    main dcef209, next to review14.py, which it imports; it changes
    nothing): `python3 reviewslices.py <dir or file>...` prints
    `file:line: spot|kept|check: string.sub(...) -> suggested form ;;
    reason`, counts on stderr.
    - spot: `s@(i, j)`, the result read on the spot (operand of `++`, a
      comparison, `#`, a condition, an argument of print, string.*,
      xto.*, tonumber, vector.find/split/join, iter.*).
    - kept: `xval.copy(s@(i, j))` (atmos#121b; was `*"" ++ s@(i, j)`),
      the result assigned, stored, used as a key, returned or the value
      of a block (a branch of `if` takes the context of the whole `if`).
      `xval.copy` of a bytes slice gives `:bytes`, of a table slice
      `:table` (checked on lang-next 461298a).
    - check: both forms, for an argument of another function: the view
      if it only reads it, the copy if it keeps it or is native.
    Ends: `string.sub(s, i, j)` becomes `s@(i, j+1)` (a trailing
    constant folded); j = -1, j = #s-1 or no j becomes `+`; j = -2
    becomes `#`; vector.slice keeps j. Port copies on main: 99 sites
    (40 spot, 37 kept, 22 check; pico-1oom 33, sdl-tux 14, sdl-flare 11).
12. String equality (#105c, atmos#124c): `==` and `!=` compare strings
    by identity; content is `a ?? b` (`!(a ?? b)` for `!=`). A string
    literal in `==` is already a compile error with a `??` hint (#123a).
    Review the rest with `.claude/plans/261204-exclusive/revieweq.py`
    (lang main d22cfc0, next to review14.py; it changes nothing):
    `python3 revieweq.py [--likely] <dir or file>...` lists each
    `==`/`!=` unless an operand is obviously not a string, as `likely`
    (text-like names, string.*, vector.slice, xto.string, io.*, slices,
    `++`) or `maybe` (the rest).
13. Programs: nothing changes unless they call `atmos.*`; `atmos.env`,
   `atmos.next`, `atmos.clock` have no use left in a program.

## Proposal: `step.pre` and `step.pos` (#22, design only)

Decided by the author 2026-12-09 as the design of #22; not implemented. The
names are `pre` and `pos` (not `post`).

```
loop
    dt = the nearest timer (nil if none)
    primary.sleep(dt)               ;; nil: measured; a number: that time (fixed steps)
    each environment: step.pre(dt)  ;; input, :frame; dt = the real elapsed
    emit :clock                     ;; always the runtime, never an environment
    each environment: step.pos()    ;; :draw, present, screenshots
finalize, in reverse order
```

- `step = func` is an error (author, 2026-12-10); a one-phase environment
  (e.g. uv, posix) writes `step = [pre = func (dt) {...}]`.
- A `true` from `pre` ends at once: no time emitted, no `pos`. A `true` from
  `pos` ends after the round. The runtime stops at the first `true`.
- A wake that is not a frame (a timer due before it): `pre` and `pos` do
  nothing; the environment knows it from its `sleep`. The runtime still emits
  the time.
- `us` of `:frame` is the time since the last frame: the environment adds the
  `dt` of the rounds with no frame.
- Fixed frames (tests, `SDL_ATM_FRAMES`, `PICO_ATM_FRAMES`): every round is a
  frame; `sleep` ignores `dt` and returns the fixed step.
- A time scale (session `atmos-clock`) is read at the emission, after `pre`,
  so a factor set in `:frame` applies to the same frame.
- Under `--test`, a C call runs one round with a given `dt` (`pre`, time,
  `pos`), for `sdl.test.frame` (name open, e.g. `atm_env_round`).
- env-pico expert mode (no fps): a timer then wakes the program (today it
  does not); a doc change.
- Removes the deviation of env-pico 67f7ce25 and env-sdl 5c69aec/c7fc6ee
  (`sleep` returns 0, `step` emits the time) and their own time code.
- Time with no timer (checked by `atmos-lang` on lang-next 4c1455d): a
  `loop dt on :clock` re-arms `await :clock` in the same reaction, so every
  frame is counted. Time is dropped only while nothing waits for time (e.g.
  the body waits for `:key` with no timer): at most one frame, by design.
  A timer that splits a frame runs `loop dt on :clock` more than once in it,
  with the dts adding up to the elapsed time.
