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
