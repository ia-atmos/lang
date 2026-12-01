# Guide

<a href="https://ceu-lang.org/new/atmos/guide/atmos/"><kbd><big>Try Atmos online &rarr;</big></kbd></a>

A tour of Atmos in short sections:

1. [Events](#1-events)
    - [1.1. Environments](#11-environments)
2. [Tasks](#2-tasks)
    - [2.1. Pools](#21-pools)
3. [Lexical Structure](#3-lexical-structure)
    - [3.1. Lexical Scheduling](#31-lexical-scheduling)
    - [3.2. Lexical Hierarchy](#32-lexical-hierarchy)
    - [3.3. Lexical Pins](#33-lexical-pins)
4. [Advanced Statements](#4-advanced-statements)
    - [4.1. Reactive Statements](#41-reactive-statements)
    - [4.2. Reaction Control](#42-reaction-control)
    - [4.3. Asynchronous Threads](#43-asynchronous-threads)
5. [Errors](#5-errors)
<!--
    - [5.1. Bidimensional Stack Traces](#51-bidimensional-stack-traces)
-->

# 1. Events

An `await` suspends a trail until a matching event occurs:

```
spawn {
    await :X
    print "trail awakes after the emit"
}
emit :X
```

The `spawn` starts a trail, which executes until the `await`, suspending and
returning control.
The `emit` that follows awakes the trail, which prints the message.

An `await` affects only its own trail, while an `emit` broadcasts the
event, awaking all trails awaiting it, and continues after they react.

## 1.1. Environments

An environment is an external component that generates concrete input events to
an application, such as key presses, network packets, and the passage of time.

Since time is central in reactive applications, Atmos supports a convenient
syntax for durations (e.g., `1s`):

<!-- tst/guide/02-clock.atm -->

```
print "Counts 5 seconds:"
loop in 5 {
    await 1s
    print "1 second..."
}
print "5 seconds elapsed."
```

<!-- tst/guide/02-clock.out
Counts 5 seconds:
1 second...
1 second...
1 second...
1 second...
1 second...
5 seconds elapsed.
-->

A program specifies its environment at compile time, and Atmos provides a
standard `clock` environment to run the example above (`count.atm`):

```
$ atmos --env=clock count.atm
Counts 5 seconds:
1 second...
1 second...
1 second...
1 second...
1 second...
5 seconds elapsed.
```

## 1.2. Hierarchical Tags

Tags represent unique human-readable values, and are similar to Lua strings or
[*symbols* or *atoms*][syms] in other programming languages.
Any identifier prefixed with a colon (`:`) is a valid tag, which is guaranteed
to be unique in comparison to others (i.e., `:x == :x` and `:x != :y`).

Tags are syntactic values that only exist at compile time.
During runtime, they are converted to strings and become indistinguishable from
them (i.e., `:x == 'x'`).

Tags are typically used as keys in table (e.g., `:x`, `:y`), or as enumerations
representing states (e.g., `:pending`, `:done`).

<!-- exs/03-tags.atm -->

The next example uses tags as table keys:

```
val pos = []           ;; a new table
set pos@(:x) = 10
set pos.y = 20          ;; equivalent to pos@(:y)=20
print(pos.x, pos@(:y))  ;; -> 10, 20
```

Tags can also be used to "tag" tables, introducing the notion of lightweight
user types in Atmos.
The constructor `:Pos [x=10,y=20]` is equivalent to `[tag=:Pos,x=10,y=20]`.

Tags can describe type hierarchies by splitting identifiers with (`.`).
For instance, a tag such as `:T.A.x` is a subtype of `:T`, `:T.A`, and
`:T.A.x` at the same time, as verified by the
[equivalence operator](#equivalence) `??`:

```
print(:T.A.x ?? :T)         ;; --> true  (:T.A.x is a subtype of :T)
print(:T.A.x ?? :T.A)       ;; --> true
print(:T.A.x ?? :T.A.x)     ;; --> true
print(:T     ?? :T.A.x)     ;; --> false (:T is not a subtype of :T.A.x)
print(:T.A   ?? :T.B)       ;; --> false
```

The operator `??` also works with tagged tables.
Therefore, tags, tables, and `??` can be combined as follows:

```
val t = :T.A [ a=10 ]      ;; [ tag=:T.A, a=10 ]
print(t ?? :T)              ;; --> true
```

[syms]: https://en.wikipedia.org/wiki/Symbol_(programming)

# 2. Tasks

Tasks are named units of execution in Atmos: unlike trails,
    they expose a public `pub` field and
    can be manipulated through a reference.
A `spawn` starts a task from a prototype:

<!-- tst/guide/01-tasks.atm -->

```
task T (i) {
    set pub = i         ;; public `pub` variable
    await :X
    print("task awakes: " ++ pub)
}

val t1 = spawn T 1     ;; starts `t1`
val t2 = spawn T 2     ;; starts `t2`
print(t1.pub, t2.pub)  ;; 1  2
emit :X
    ;; task awakes: 1
    ;; task awakes: 2
```

<!-- tst/guide/01-tasks.out
1	2
task awakes: 1
task awakes: 2
-->

We start each task `t1` and `t2` with a different argument, which we expose
with the special `pub` field.
The single `emit :X` awakes both tasks, which print the messages in spawn
order.

## 2.1. Pools

A pool, created with `tasks`, holds multiple tasks in the same scope.
A task leaves the pool automatically when it terminates:

<!-- tst/guide/13-pools.atm -->

```
task T (ms) {
    set pub = ms
    await ms
}

val ts = tasks()
spawn @ts T 100ms
spawn @ts T 200ms
spawn @ts T 300ms

await 150ms
loop _,t in ts {
    print t.pub     ;; 200000, 300000 (us)
}
```

<!-- tst/guide/13-pools.out
200000
300000
-->

We spawn three tasks into the pool `ts`, each waiting for a different period of
time.
We then await `150ms` and iterate over the pool to check which are still alive.

# 3. Lexical Structure

In Atmos, the lexical organization of tasks determines their lifetimes and also
how they are scheduled, which helps to reason about programs more statically,
based on the source code.

## 3.1. Lexical Scheduling

The reactive scheduler of Atmos is deterministic and cooperative:

1. `deterministic`:
    When multiple tasks spawn or awake concurrently, they activate in the order
    they appear in the source code.
2. `cooperative`:
    When a task spawns or awakes, it takes full control of the application and
    executes until it awaits or terminates.

Consider the following code, which spawns two trails concurrently that await
the same event `:X`:

<table>
<tr><td>
<pre>
print "1"
spawn {         ;; trail #1
    print "a1"
    await :X
    print "a2"
}
print "2"
spawn {         ;; trail #2
    print "b1"
    await :X
    print "b2"
}
print "3"
emit :X
print "4"
</pre>
</td><td>
<pre>
;; Output:
;; 1
;; a1
;; 2
;; b1
;; 3
;; a2
;; b2
;; 4
</pre>
</td></tr>
</table>

<!-- tst/guide/03-scheduling.atm
print "1"
spawn {         ;; trail #1
    print "a1"
    await :X
    print "a2"
}
print "2"
spawn {         ;; trail #2
    print "b1"
    await :X
    print "b2"
}
print "3"
emit :X
print "4"
-->

<!-- tst/guide/03-scheduling.out
1
a1
2
b1
3
a2
b2
4
-->

In the example, the scheduling behaves as follows:

- Main application prints `1` and spawns the first trail.
- The first trail takes control, prints `a1`, and suspends, returning the
  control back to the main application.
- The main application prints `2` and spawns the second trail.
- The second trail starts, prints `b1`, and suspends.
- The main application prints `3`, and broadcasts `:X`.
- The first trail awakes, prints `a2`, and terminates.
- The second trail awakes, prints `b2`, and terminates.
- The main application prints `4`.

### 3.1.1. Synchronous Timers

Determinism and predictability also extend to timers because they all advance
together due to the same clock ticks emitted by the environment.
The scheduler guarantees that timers in concurrent tasks respect the
specification and awake in perfect synchrony, regardless of the granularity of
ticks:

<!-- tst/guide/04-timers.atm -->

```
spawn {
    par :any {
        await 30ms
        print "30ms"        ;; never prints
    } with {
        await 10ms
        print "10ms"        ;; prints
        await 15ms
        print "15ms"        ;; prints, aborts the other branch
    }
}
emit @:global 30ms          ;; 30ms elapse at once
```

<!-- tst/guide/04-timers.out
10ms
15ms
-->

Although the `await` in the first branch appears first in the source and
matches the `emit`, both `await`s in the second branch expire first
(`10+15<30`).
The program prints `10ms` and `15ms`, but never `30ms` since the second
branch terminates and aborts the whole `par :any` composition.

## 3.2. Lexical Hierarchy

Tasks form a hierarchy based on the source position in which they are spawned.
Therefore, the lexical structure of the program determines the lifetime of
tasks.

In the next example, the outer trail terminates and aborts the inner trail
before it has the chance to awake:

<!-- tst/guide/05-hierarchy.atm -->

```
spawn {
    spawn {
        await :Y    ;; never awakes: aborted when :X occurs
        print "inner never prints"
    }
    await :X        ;; awakes, terminates, and aborts the nested trail
    print "outer terminates"
}
emit :X
emit :Y
```

<!-- tst/guide/05-hierarchy.out
outer terminates
-->

### 3.2.1. Deferred Statements

A task can register deferred statements to execute when they terminate or abort
within its hierarchy:

<!-- tst/guide/07-defer.atm -->

```
spawn {
    spawn {
        defer {
            print "nested task aborted"
        }
        await false ;; never awakes
    }
    print "outer terminates"
} ;; aborts the nested trail and executes the defer clause
```

<!-- tst/guide/07-defer.out
outer terminates
nested task aborted
-->

The nested trail never awakes, but executes its `defer` clause when
its enclosing hierarchy terminates.

Tasks and deferred statements can also be attached to the scope of explicit
blocks:

```
do {
    spawn {
        <...>   ;; aborted with the enclosing `do`
    }
    defer {
        <...>   ;; aborted with the enclosing `do`
    }
    <...>
} ;; executes defer clauses in the block and in nested trails
```

We attach a `spawn` and a `defer` to an explicit block.
When the block goes out of scope, it automatically aborts the trail and also
executes the deferred statement.
The aborted trail may also have pending defers, which also execute immediately.
The defers execute in the reverse order in which they appear in the source
code.

<!-- tst/guide/08-defer-block.atm
do {
    spawn {
        defer {
            print "task aborted"
        }
        await false
    }
    defer {
        print "first defer"
    }
    defer {
        print "second defer"
    }
    print "block terminates"
}
-->

<!-- tst/guide/08-defer-block.out
block terminates
second defer
first defer
task aborted
-->

## 3.3. Lexical Pins

The `pin` declaration attaches dynamic values to its enclosing block:

```
task T () {
    pin pos = [x=0, y=0]    ;; attaches `pos` to the task body
    ...
}
watching 1s {
    pin t = spawn T()       ;; attaches `t` to the `watching` block
    ...
}                           ;; after 1s, aborts and reclaims `t`, which reclaims `pos`
```

Pin declarations make the lifetimes of dynamic values explicit in the source
code.
A pinned value terminates exactly with its block, and cannot escape it, which
is verified during program execution.

Atmos relies on reference counting to reclaim values that are recreated while
in scope:

```
var t
loop {
    set t = [...]   ;; the previous table is reclaimed at once
    ...
}
```

# 4. Advanced Statements

Atmos provides advanced statements to compose trails and tasks, and control
how they react.

## 4.1. Reactive Statements

Reactive statements await events in a structured way:

- A `loop on` awaits an event at the beginning of each iteration:

```
loop on 1s {
    print "1 second elapses"    ;; prints every second
}
```

<!-- tst/guide/09-loop-on.atm
watching 350ms {
    loop on 100ms {
        print "100ms elapse"    ;; prints every 100ms
    }
}
print "done"
-->

<!-- tst/guide/09-loop-on.out
100ms elapse
100ms elapse
100ms elapse
done
-->

- A `watching` awaits the given body to terminate, or aborts when its first
  argument occurs:

```
watching 1s {
    await :X
    print "X happens before 1s" ;; prints unless 1 second elapses
}
```

<!-- tst/guide/10-watching.atm
spawn {
    watching 1s {
        await :X
        print "X happens before 1s"
    }
    print "watching terminates"
}
emit :X
-->

<!-- tst/guide/10-watching.out
X happens before 1s
watching terminates
-->

- A `par` spawns multiple trails concurrently and rejoins depending on its tag
  suffix:
    - a `par :all` rejoins after all trails terminate,
    - a `par :any` rejoins after any trail terminates, and
    - a `par` without any suffix never rejoins.

```
par :all {
    await :X
} with {
    await :Y
} with {
    await :Z
}
print "X, Y, and Z occurred"
```

<!-- tst/guide/11-par-all.atm
spawn {
    par :all {
        await :X
        print "X"
    } with {
        await :Y
        print "Y"
    } with {
        await :Z
        print "Z"
    }
    print "X, Y, and Z occurred"
}
emit :Z
emit :X
emit :Y
-->

<!-- tst/guide/11-par-all.out
Z
X
Y
X, Y, and Z occurred
-->

## 4.2. Reaction Control

### 4.2.1. Mute

A task can be muted (and unmuted) to remain alive but unresponsive (and back
to responsive) to upcoming events:

<!-- tst/guide/14-mute.atm -->

```
task T () {
    await :X
    print "awakes from X"
}
pin t = spawn T()
mute t(true)
emit :X     ;; ignored
mute t(false)
emit :X     ;; awakes
```

<!-- tst/guide/14-mute.out
awakes from X
-->

Just after we spawn the task, we mute it, making it unresponsive to events.
Therefore, the first `emit :X` is ignored by the task.
Then, we unmute the task, and the second `emit` awakes the task.

Atmos also provides a `mute on` statement, which awaits the given body to
terminate, while also observing its first argument as a boolean event:
When receiving `true`, the body is muted.
When receiving `false`, the body is unmuted.

```
spawn {
    mute on :X {
        loop on 100ms {
            print "100ms elapses"
        }
    }
}
print 'off'
emit :X [true]    ;; body above is muted
await 1s
print 'on'
emit :X [false]   ;; body above is unmuted
await 1s
```

<!-- tst/guide/15-mute-on.atm
spawn {
    mute on :Pause {
        loop on 100ms {
            print "100ms elapse"
        }
    }
}
await 250ms
print "pause"
emit :Pause [true]      ;; mutes the block above
await 300ms             ;; nothing prints
print "resume"
emit :Pause [false]     ;; gives it the events back
await 200ms
-->

<!-- tst/guide/15-mute-on.out
100ms elapse
100ms elapse
pause
resume
100ms elapse
100ms elapse
-->

### 4.2.2. Solo

`TODO: solo`

### 4.2.3. Context

`TODO: context`

## 4.3. Asynchronous Threads

Atmos complements its core deterministic concurrency model with multithreading
parallelism for CPU-bound computations.

The `thread` primitive offloads a computation to an isolated OS thread,
allowing CPU-bound work without blocking the Atmos cooperative scheduler.

The next example spawns two threads to calculate heavy `cpu` sums:

```
math.randomseed()

val func cpu (max) {
    var sum = 0
    loop i in max {
        set sum = sum + i
    }
    sum
}

val t = watching 20s {
    par :any {
        val v = thread {
            cpu(math.random 10000000000)
        }
        [worker="A", value=v]
    } with {
        val v = thread {
            cpu(math.random 10000000000)
        }
        [worker="B", value=v]
    }
}

if t ?? :number {    ;; timeout
    print "Computation timeout..."
} else {
    print(t.worker ++ " yields " ++ t.value)
}
```

A `thread` suspends the calling task until it terminates.
In the meantime, the other tasks can react to events normally.

In the example, the program terminates when either thread completes with the
result, aborting the other thread.
Also, if none of the threads complete, they are automatically aborted by the
enclosing timeout `watching`.

Threads are isolated: they may receive copies of upvalues, but cannot use
Atmos standard primitives like `await`, `emit`, or `spawn`.

# 5. Errors

Atmos provides `throw` and `catch` primitives to handle errors, which take in
consideration the task hierarchy, i.e., a parent task catches errors from child
tasks:

<!-- tst/guide/16-errors.atm -->

```
task T () {
    spawn {
        await :X
        throw :Y
    }
    await false
}

spawn {
    val ok, err = catch :Y {
        spawn T()
        await false
    }
    print(ok, err)
}

emit :X
```

<!-- tst/guide/16-errors.out
false	Y
-->

In the example, we spawn a parent task that catches errors of type `:Y`.
Then we spawn a named task `T`, which spawns a trail, which awaits `:X` to
finally throw `:Y`.
Outside the task hierarchy, we `emit :X`, which only awakes the nested trail.
Nevertheless, the error propagates up in the task hierarchy until it is caught
by the top-level task, returning `false` and the error `:Y`.

<!-- TODO: #13, cross-task trace

## 5.1. Bidimensional Stack Traces

An error trace may cross multiple tasks from a series of emits and awaits,
e.g.: an `emit` in one task awakes an `await` in another task, which may `emit`
and match an `await` in a third task.
However, *cross-task traces* do not inform how each task in the trace started
and reached its `emit`, i.e. each of the *intra-task* traces, which is as much
as insightful to understand the errors.

Atmos provides bidimensional stack traces, which include cross-task and
intra-task traces.

In the next example, we spawn 3 tasks in `ts`, and then `emit` an event
targeting the task with `id=2`.
Only this task awakes and generates an uncaught error:

```
task T (id) {
    await :X [id]
    throw :error
}

pin ts = tasks()
spawn @ts T 1
spawn @ts T 2
spawn @ts T 3

emit :X [2]
```

The stack trace identifies that the task lives in `ts` in line 6 and spawns in
line 8, before throwing the error in line 3:

```
==> ERROR:
 |  x.lua:11 (emit)
 v  x.lua:3 (throw) <- x.lua:8 (task) <- x.lua:6 (tasks)
==> error
```

-->
