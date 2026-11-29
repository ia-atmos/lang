# The Programming Language Atmos

***Structured Event-Driven Concurrency***

**Experimental: work in progress.**

<!--
[
    [`v0.10`](https://github.com/ia-atmos/lang/tree/v0.10)
]

Stable branch is [`v0.10`](https://github.com/ia-atmos/lang/tree/v0.10).
-->

[
    [About](#about)                 |
    [Hello World!](#hello-world)    |
    [Install & Run](#install--run)  |
    [Documentation](#documentation) |
    [Environments](#environments)   |
    [Resources](#resources)
]

<img src="atmos-logo.png" width="250" align="right">

# About

Atmos is a programming language that combines *[Structured Concurrency][sc]*
and *[Event-Driven Programming][events]*, extending classical structured
programming towards "Structured Reactive Concurrency":

- Structured:
    tasks live in hierarchical blocks, which constrain their life cycles.
- Reactive:
    tasks communicate through events, with await and emit.
- Concurrency:
    tasks await side by side, with deterministic scheduling.

<!--
Atmos complements its core synchronous and deterministic concurrency model with
[Multithreading Parallelism][threads].
-->

Atmos is inspired by [Lua][lua] and [synchronous programming languages][sync]
like [Céu][ceu] and [Esterel][esterel].

<!--
- compiles to C, no VM, no interpreter
- lexical pins, reference counting, no tracing garbage collector
- stackless tasks with a record with its variables and point to resume
-->

[sc]:           https://en.wikipedia.org/wiki/Structured_concurrency
[events]:       https://en.wikipedia.org/wiki/Event-driven_programming
<!--
[threads]:      https://en.wikipedia.org/wiki/Thread_(computing)
-->
[lua]:          https://www.lua.org/
[sync]:         https://fsantanna.github.io/sc.html
[ceu]:          http://www.ceu-lang.org/
[esterel]:      https://en.wikipedia.org/wiki/Esterel

# Hello World!

During 5 seconds, counts endless ticks, one per second:

```
watching 5s {
    loop i {
        print("Tick " ++ i)
        await 1s
    }
}
print "Bye!"
```

The program body is a task in Atmos that behaves as follows:

- The `watching` clause aborts its nested block after 5 seconds.
- The `loop` prints a tick and awaits 1 before each new iteration.
- After 5 seconds, the programs prints a final "Bye!" and terminates.

# Install & Run

Atmos requires a C compiler and `make`:

```
git clone https://github.com/ia-atmos/lang
cd lang/
make
./atmos exs/hello.atm
```

The `make` builds the compiler `./atmos` and the runtime libraries in
`build/`.

The compiler translates a program to C, builds it, and runs it:

```
./atmos hello.atm [args]    # compiles, builds, and runs
./atmos -c hello.atm        # emits C only, to the standard output
./atmos -o hello hello.atm  # builds only
./atmos -t hello.atm        # enables test blocks
./atmos -e env.atm game.atm # includes an environment first
```

Environment variables:

- `ATMOS_CC`: C compiler (default `cc`).
- `ATMOS_CFLAGS`: C flags (default `-O1`).
- `ATMOS_LDFLAGS`: linker flags, which go after the program
  (e.g. `-lSDL2`).
- `ATMOS_ASAN`: if set, builds the program with the address sanitizer.
- `ATMOS_FLOAT`: if `32`, a float is a C `float` with 32 bits.

# Documentation

- [Guide](doc/guide.md): a tour in short steps, each a program that runs
- [Manual](doc/manual.md)
- [Examples](exs/)

# Environments

An environment is an external component that bridges input events from the real
world into an Atmos application.

The default environment only deals with time: it follows the real clock, and
terminates the program when there is nothing left to awake.

Other environments are written in C, in the Atmos program itself or in a file
that it includes:

- [`sdl.atm`](https://github.com/ia-atmos/env-sdl):
    An environment that relies on [SDL][sdl], with a window, keys, mouse,
    images, text, sounds, and timers.
- [`ray.atm`](https://github.com/ia-atmos/env-ray):
    An environment that relies on [raylib][raylib], with keys, mouse,
    textures, sounds, and fonts.
- [`pico.atm`](https://github.com/ia-atmos/env-pico):
    An environment that relies on [pico-sdl][pico], with layers, anchors,
    and positions relative to the window.

Each has a test mode with no screen, with a fixed number of frames and
scripted input.

An environment may have a compiler of its own, such as `atmos-pico`, so that a
program needs no `include`: `make env` builds one (see the
[manual](doc/manual.md#environments)).

[sdl]:          https://www.libsdl.org/
[raylib]:       https://www.raylib.com/
[pico]:         https://github.com/fsantanna/pico-sdl

# Resources

- [A toy problem][toy]: Drag, Click, or Cancel
- A simple but complete 2D game in Atmos:
    - [`exs/rocks/`](https://github.com/ia-atmos/env-sdl/tree/main/exs/rocks)
      of `env-sdl`
- Academic publications (Céu):
    - http://ceu-lang.org/chico/#ceu
- Mailing list (Céu & Atmos):
    - https://groups.google.com/g/ceu-lang

[toy]: https://fsantanna.github.io/toy.html
