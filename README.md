# The Programming Language Atmos

<p>
<a href="https://ceu-lang.org/new/atmos/"><img src="atmos-logo.png" width="250" align="middle"></a>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
<a href="https://ceu-lang.org/new/atmos/guide/hello/"><kbd><big>Try Atmos online &rarr;</big></kbd></a>
</p>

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
    [Install](#install)             |
    [Documentation](#documentation) |
    [Environments](#environments)
]

# About

Atmos is a programming language that combines *[Structured Concurrency][sc]*
and *[Event-Driven Programming][events]*, extending classical structured
programming towards *Structured Reactive Concurrency*:

- Structured:
    tasks live in hierarchical blocks, which constrain their life cycles.
- Reactive:
    tasks communicate through events, with await and emit.
- Concurrency:
    tasks await side by side, with deterministic scheduling.

Atmos complements its core deterministic concurrency model with
*[Multithreading Parallelism][threads]* for CPU-bound computations.

Atmos is inspired by [Lua][lua] and [synchronous programming languages][sync]
like [Céu][ceu] and [Esterel][esterel].

<!--
- compiles to C, no VM, no interpreter
- lexical pins, reference counting, no tracing garbage collector
- stackless tasks with a record with its variables and point to resume
-->

[sc]:           https://en.wikipedia.org/wiki/Structured_concurrency
[events]:       https://en.wikipedia.org/wiki/Event-driven_programming
[threads]:      https://en.wikipedia.org/wiki/Thread_(computing)
[lua]:          https://www.lua.org/
[sync]:         https://fsantanna.github.io/sc.html
[ceu]:          http://www.ceu-lang.org/
[esterel]:      https://en.wikipedia.org/wiki/Esterel

# Hello World!

During 5 seconds, counts endless ticks, one per second:

```
watching 5s {
    loop i {
        print("Tick", i)
        await 1s
    }
}
print "Bye!"
```

The program body is a task in Atmos that behaves as follows:

- The `watching` clause aborts its nested block after 5 seconds.
- The `loop` prints a tick and then awaits 1 second.
- After 5 seconds, the program prints a final "Bye!" and terminates.

# Install

## Dependencies

A C compiler and `make`, `git` to clone, and `python3` for the tests:

```
sudo apt install git build-essential python3
```

## Build

```
git clone https://github.com/ia-atmos/lang
cd lang/
make
make test # runs all tests
```

## Run

```
./atmos --env=clock exs/hello.atm
```

Runs "Hello World!" with the `clock` environment, which provides timers.

## Vim

Syntax highlighting, with the API of the environments of a program, is in
[`etc/vim/`](etc/vim/syntax/atmos.vim), a Vim package:

```
mkdir -p ~/.vim/pack/atmos/start
ln -s /path/to/lang/etc/vim ~/.vim/pack/atmos/start/atmos
```

with `filetype plugin on` and `syntax on` in `~/.vimrc`.

## VS Code

Syntax highlighting, with embedded C and environment APIs, is in
[`etc/vscode/`](etc/vscode/package.json), a local VS Code extension:

```
mkdir -p ~/.vscode/extensions
ln -s /path/to/lang/etc/vscode ~/.vscode/extensions/atmos
```

Then reload the VS Code window (`Developer: Reload Window`).

# Documentation

- [Guide][guide]
- [Manual][manual]
- [Website][website]: publications, resources, and news

[guide]:    doc/guide.md
[manual]:   doc/manual.md
[website]:  https://ceu-lang.org/new/atmos/

# Environments

An environment is an external component that bridges input events from the real
world into an Atmos application.

The standard distribution of Atmos provides a simple `clock` environment to
experiment with time.

All other environments are available as separate packages:

- [Pico][env-pico]:
    2D graphics with layers and anchors, with [pico-sdl][pico].
    - Alternatives, for users of their libraries:
        [SDL][env-sdl] ([SDL][sdl]) and [Ray][env-ray] ([raylib][raylib]).
- [Web][env-web]:
    web pages, with the browser DOM or the [pico-sdl][pico] API.
- [UV][env-uv]:
    network communication, with [libuv][libuv].
- [IUP][env-iup]:
    graphical user interfaces, with [IUP][iup].

[pico]:     https://github.com/fsantanna/pico-sdl
[sdl]:      https://www.libsdl.org/
[raylib]:   https://www.raylib.com/
[libuv]:    https://libuv.org/
[iup]:      https://www.tecgraf.puc-rio.br/iup/

[env-pico]: https://github.com/ia-atmos/env-pico/
[env-sdl]:  https://github.com/ia-atmos/env-sdl/
[env-ray]:  https://github.com/ia-atmos/env-ray/
[env-web]:  https://github.com/ia-atmos/env-web/
[env-uv]:   https://github.com/ia-atmos/env-uv/
[env-iup]:  https://github.com/ia-atmos/env-iup/
