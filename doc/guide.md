# Guide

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

An `await` suspends a block until a matching event occurs:

```
spawn {
    await :X
    print("block awakes after the emit")
}
emit :X
```

The `spawn` starts the block, which executes until the `await`, suspending and
returning control.
The `emit` that follows awakes the block, which prints the message.

The identifier `:X` is a [tag](manual-out.md#hierarchical-tags) that identifies
the event.

An `await` affects only its own block, while an `emit` broadcasts the
event, awaking all blocks awaiting it, and continues after they react.

# 1.1. Environments

An environment is the external component that bridges input events from the
real world into an Atmos application.
These events can be timers, key presses, network packets, or other kinds of
inputs, depending on the environment.

A program specifies its environment at compile time (`atmos --env=x`), making
the application ready to handle events:

```
await :X.A          ;; awakes when environment "x" emits "X.A"
```

The environment internally executes a continuous loop that polls external
events from the real world and forwards them to Atmos through `emit` calls.
The main body of the program is an anonymous task that can await and react to
the environment.

The next example relies on the `clock` environment, which comes with Atmos
(`atmos --env=clock`), to count 5 seconds:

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

In the example, `1s` is a [clock duration](manual-out.md#literals), a
unit-suffixed number of microseconds, allowing Atmos to await time.

# 2. Tasks

Tasks are the basic units of execution in Atmos.

The `spawn` primitive starts a task from a task prototype:

```
task T (i) {
    set pub = i         ;; public `pub` variable
    ...
}
val t1 = spawn T 10     ;; starts `t1`
val t2 = spawn T 20     ;; starts `t2`
print(t1.pub, t2.pub)   ;; 10  20
```

Each task has a special variable `pub` that is visible from outside.

<!-- tst/guide/12-pub.atm
task T (i) {
    set pub = i         ;; public `pub` variable
}
val t1 = spawn T 10     ;; starts `t1`
val t2 = spawn T 20     ;; starts `t2`
print(t1.pub, t2.pub)   ;; 10  20
-->

<!-- tst/guide/12-pub.out
10	20
-->

```
spawn T 1
spawn T 2
emit :X
    ;; "task 1 awakes on X"
    ;; "task 2 awakes on X"
```

<!-- tst/guide/01-tasks.atm
task T (i) {
    await :X
    print("task " ++ i ++ " awakes on X")
}
spawn T 1
spawn T 2
emit :X
    ;; "task 1 awakes on X"
    ;; "task 2 awakes on X"
-->

<!-- tst/guide/01-tasks.out
task 1 awakes on X
task 2 awakes on X
-->

Therefore, based on the `await` and `emit` primitives, Atmos supports
*reactive scheduling* for tasks.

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

Consider the following code, which spawns two anonymous tasks concurrently
that await the same event `:X`:

<table>
<tr><td>
<pre>
print "1"
spawn {         ;; task #1
    print "a1"
    await :X
    print "a2"
}
print "2"
spawn {         ;; task #2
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
spawn {         ;; task #1
    print "a1"
    await :X
    print "a2"
}
print "2"
spawn {         ;; task #2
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

- Main application prints `1` and spawns the first task.
- The first task takes control, prints `a1`, and suspends, returning the
  control back to the main application.
- The main application prints `2` and spawns the second task.
- The second task starts, prints `b1`, and suspends.
- The main application prints `3`, and broadcasts `:X`.
- The first task awakes, prints `a2`, and terminates.
- The second task awakes, prints `b2`, and terminates.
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

In the next example, the outer task terminates and aborts the inner task before
it has the chance to awake:

<!-- tst/guide/05-hierarchy.atm -->

```
spawn {
    spawn {
        await :Y    ;; never awakes: aborted when :X occurs
        print "inner never prints"
    }
    await :X        ;; awakes, terminates, and aborts the nested task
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
} ;; aborts the nested task and executes the defer clause
```

<!-- tst/guide/07-defer.out
outer terminates
nested task aborted
-->

The nested spawned task never awakes, but executes its `defer` clause when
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
} ;; executes defer clauses in the block and in nested tasks
```

We attach a `spawn` and a `defer` to an explicit block.
When the block goes out of scope, it automatically aborts the task and also
executes the deferred statement.
The aborted task may also have pending defers, which also execute immediately.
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

# 4. Reactive Statements

Atmos provides many compound statements built on top of tasks:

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

- A `par` spawns multiple bodies concurrently and rejoins depending on its tag
  suffix:
    - a `par :all` rejoins after all bodies terminate,
    - a `par :any` rejoins after any body terminates, and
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

# 5. More about Tasks

## 5.1. Task Pools

A task pool, created with the `tasks` primitive, allows that multiple tasks
share a parent container in the hierarchy.
When the pool goes out of scope, all attached tasks are aborted.
When a task terminates, it is automatically removed from the pool but only
between environment steps.

```
task T (id, ms) {
    set pub = id
    print(:start, id, ms)
    await (ms * 1ms)
    print(:stop, id, ms)
}

do {
    pin ts = tasks()
    loop i in 10 {
        spawn @ts T(i, math.random(500,1500))
    }
    await 1s
}
```

In the example, we first create a pool `ts`.
Then we use `spawn @ts` to spawn and attach 10 tasks into the pool.
Each task sleeps between `500ms` and `1500ms` before terminating.
After `1s`, the `ts` block goes out of scope, aborting all tasks that did not
complete.

It is possible to iterate over a task pool to traverse its currently attached
tasks:

```
loop _,t in ts {
    print t.pub
}
```

If we include this loop after the `await 1s` in the previous example, it will
print the task ids that did not awake.

<!-- tst/guide/13-pools.atm
task T (id, ms) {
    set pub = id
    print(:start, id, ms)
    await (ms * 1ms)
    print(:stop, id, ms)
}

do {
    pin ts = tasks()
    loop i in 4 {
        spawn @ts T(i, (i+1) * 100)
    }
    await 250ms
    loop _, t in ts {
        print(:pending, t.pub)
    }
}                   ;; aborts the tasks still in the pool
print "done"
-->

<!-- tst/guide/13-pools.out
start	0	100
start	1	200
start	2	300
start	3	400
stop	0	100
stop	1	200
pending	2
pending	3
done
-->

## 5.2. Task Muting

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

# 6. Errors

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
Then we spawn a named task `T`, which spawns an anonymous task, which awaits
`:X` to finally throw `:Y`.
Outside the task hierarchy, we `emit :X`, which only awakes the nested task.
Nevertheless, the error propagates up in the task hierarchy until it is caught
by the top-level task, returning `false` and the error `:Y`.

<!-- TODO: #13, cross-task trace

## 6.1. Bidimensional Stack Traces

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

# 7. Multithreading Parallelism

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
