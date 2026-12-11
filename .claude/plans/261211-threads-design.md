# Threads in Atmos: summary of the design (2026-12-11)

Session `atmos-threads`. Replaces `261202-threads-design.md` and
`261204-threads-shared.md`, which describe the strings of before
`lang-next` and the rules of before 2026-12-11. Nothing is implemented:
threads are on hold (the author, 2026-12-03). Each line names the item
of `TODO-threads.md` that decided it.

## 1. What a thread is

- A block of computation that runs in parallel with the program, in
  its own memory (#1, #2).
- Restricted: no `spawn`, `await`, `par`, `pin`; no `emit`, but for
  `emit s` on a shared box (#1, #3k.1).
- Written inside a task; the task awaits its result, which arrives as
  an event of the loop.
- It may call anything, C included (#6).
- It cannot create a tag at run time (`xto.tag(s)` is an error
  there); tag literals are fine (#8.2).
- A build option: `atm = [thread=true]` in the `.cfg` (#7). A build
  without it has no threads and pays nothing.

```
val k = &[1, 2, 3]                 ;; frozen
val t = [x=10, y=20]               ;; mutable
val n = 1000000

val r = thread (&k, *t, n) {       ;; by reference, by copy, static
    var acc = []
    loop i in n {
        <...>
    }
    *acc                           ;; a new value in the program
}
```

## 2. What crosses the borders

One rule for the three borders (the list of the thread, its result, the
shared box): a static value crosses bare; anything else carries a sign.

| Value | bare | `&` (same value) | `*` (copy) |
|---|---|---|---|
| static: `nil`, boolean, number, tag | yes (#4m.2) | accepted | accepted |
| frozen: string literal, `&[...]`, frozen function, library tables | no | yes | a mutable copy (#4k.1) |
| mutable: table, mutable string | no | error (#4j.1) | yes |
| open function; task, pool, native value | no | error | error |

Per border:

| Border | `&` | `*` |
|---|---|---|
| List of the thread | only a value already frozen; the list never freezes anything (#4j.1) | flat: frozen values inside by reference, a mutable string inside copied with it (#4i.1), a nested mutable table refused |
| Result of the thread | arrives frozen: a frozen value of the program is the same reference, one frozen inside the thread moves to the program (#4l, #4p.1) | with everything inside, nested tables too (#4n.1) |
| Shared box | not available: nothing in the box lives outside it (#3c A) | in and out (#3b.1) |

How `&` stays safe with no lock (#3f.1): frozen is deep; the program
does ref++ at the entry and ref-- when the thread really ends; the
thread reads the contents and never writes the header of a value of
the program. The cost is that test, in builds with threads only
(measured +1.2% to +4.7% with the old strings; to measure again).

A function passed by `&` must be frozen: it reaches only global `val`s
whose values are frozen or static (#4c.1); a function with a native
literal is always open (#4g).

## 3. The shared value

Data that the program and the threads change together. A monitor with
no conditions: the data owns its lock.

```
pin s = share [best=[], done=0]    ;; or `share t`: `t` is left with nil

par :any {
    thread (&s, n) {
        loop i in n {
            <...>
            lock s {
                set s.done = i
                emit s                     ;; wakes who waits for `s`
            }
        }
    }
} with {
    loop on 100ms {
        print(lock s { s.done })           ;; a number leaves bare
    }
}

val r = unshare s                  ;; the contents, no copy; `s` is nil
```

| Rule | Item |
|---|---|
| `share e` moves a value into a new box with no copy: a constructor, or a place holding the only reference, left with nil (as `unpin`) | #3d |
| The box is a dynamic value: it follows the `pin` and belongs to a block; it goes to a thread by `&` | #3f |
| Its contents are reached only inside `lock s { ... }`: no `await`, `spawn`, or nested `lock` inside | 2026-12-04 |
| What is in the box exists only in the box; a static value crosses bare, anything else as a copy with `*` | #3c A, #3b.1 |
| One mutex per box. In the program, taking it is an await; in a thread, a blocking mutex | #3g.2 |
| A native literal inside a `lock` in a thread is a compile error, allowed by `atm = [thread=[lock=:native]]` | #3g.a |
| `unshare s` gives the contents with no copy, destroys the box, leaves `s` with nil. It awaits while threads still hold the box; another reference in the program is an error | #3h, #3i.1 |
| Who waits for a box is woken only by an explicit `emit s`, inside its `lock`. `await s` / `loop on s` in the program come after the first version | #3k.1, #3e.1 |

Ideas for later, not decided: `await s` inside a thread (#3j);
`lock await s { ... }`, which waits and wakes inside the lock (#3l).

## 4. Abort and end

| Moment | What happens | Item |
|---|---|---|
| The task of the thread is aborted | The program goes on at once; it never waits for the thread | #5.1 |
| Stage 1, always | The flag and a deferred `pthread_cancel` together. Code in Atmos sees the flag at each loop iteration, each call, and at the entry and exit of a `lock`; C stopped in a blocking call is cancelled there. Cancel is disabled inside a `lock`. One cleanup handler for every way out: the memory of the thread is freed whole and the end reported | #6.5 |
| Stage 2, only with `atm = [thread=[kill=1000]]` | After that time in milliseconds, an asynchronous cancel cuts the thread where it is (never inside a `lock`). Unsafe for C that allocates: it may hang the whole program | #6.6.1, #7 |
| A thread stuck in C | It stays stuck; its memory and what it holds stay alive; nobody waits for it but an `unshare` (abortable) | #6.4 |
| A value passed by `&`, whose block ended | For the program it died with the block; the thread holds the memory until it really ends | #3f.1 |
| The end of the program | A short grace for the threads that see the flag; then the process exits | #6.4 |

## 5. Open

- The boards come later: the first version is for POSIX only, and
  `thread=true` on a board is a build error (#9.1). ESP-IDF has a
  partial pthreads whose `pthread_cancel` returns ENOSYS; the RP2040
  has one second core and no pthreads. There, stage 1 would be the
  flag only, and stage 2 the kill of the port.
- Costs to measure when implemented: the test of the header, the
  checkpoints.
- No port needs threads today; `pico-1oom` (the AI of a turn) is the
  only clear candidate (an estimate, no port code read).
