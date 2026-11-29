# The Programming Language Atmos

TODO: add Try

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
    [Environments](#environments)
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

# Compile & Install & Run

Atmos requires `make` and a C compiler (also `python3` for tests).

- Install the dependencies:

```
sudo apt install git build-essential python3
```

- Compile:

```
git clone https://github.com/ia-atmos/lang
cd lang/
make
make test # runs all tests
```

- Install:

TODO

- Run:

```
./atmos --env=clock exs/hello.atm
```

We run the introductory "Hello World!" and rely on the builtin `clock`
environment, which provides timers to applications.

# Documentation

- [Guide](doc/guide.md)
- [Manual](doc/manual.md)

# Environments

An environment is an external component that bridges input events from the real
world into an Atmos application.

The standard distribution of Atmos provides a simple `clock` environment to
experiment with time.

All other environments are available as separate packages:

- Graphical:
    Graphical environments for window, mouse, key, and timer events.
    - [Pico](https://github.com/ia-atmos/env-pico/):
        Provides layers, anchors, and relative positioning.
    - [SDL](https://github.com/ia-atmos/env-sdl/):
        Supports the [Simple DirectMedia Layer][sdl] library.
    - [Ray](https://github.com/ia-atmos/env-ray/):
        Supports the [raylib][raylib] library.
- [IUP](https://github.com/ia-atmos/env-iup/):
    Supports the [IUP][iup] library to provide graphical user interfaces (GUIs).
- [UV](https://github.com/ia-atmos/env-uv/):
    Supports the [libuv][libuv] library to provide network communication.
- [Web](https://github.com/ia-atmos/env-web/):
    Provides DOM and `pico` events for web pages.

[sdl]:      https://www.libsdl.org/
[raylib]:   https://www.raylib.com/
[iup]:      https://www.tecgraf.puc-rio.br/iup/
[libuv]:    https://libuv.org/
