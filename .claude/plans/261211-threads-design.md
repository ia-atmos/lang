# Threads in Atmos: the design as implemented (2026-12-14)

Session `atmos-threads`, branch `threads`. Rewritten on 2026-12-14 from
the version of 2026-12-11, which predated the review, print-open, rule
U and the data design. The manual (section "Execution", the paragraphs
on `thread=true`) is the reference for users; this file says why, and
names the item of `TODO-threads.md` (`#N`) or of `TODO-data.md`
(`data#N`) that decided each rule.

## 1. What a thread is

- `thread (list) { ... }`, inside a task: the block runs as a function
  on a thread of its own, in parallel with the program; the task waits
  for its value, which arrives as an event of the loop. No `await` is
  written (data#17).
- A build option: `atm = [thread=true]` in the `.cfg` of the program
  (#7), POSIX only (#9.1). A build without it has no threads; the
  keywords `monitor`, `unmonitor`, `lock`, `move` stay reserved.
- Restricted, also in the functions that it calls: no task, pool,
  `await`, `emit`, `pin`, `unpin`, `share`, no new tag (#1, #8.2).
- Its own interpreter state (`A_TLS`). It never writes the header of an
  object it did not make (`A_THR_FOREIGN`); what it makes carries
  `clin = A_THR_MARK`, and the program adopts it at the delivery.
- It reaches only its list, the globals that hold a static value or a
  constant, declared before it (rule U), and frozen functions.

```
val k = &[1, 2, 3]
var t = data.copy(src)
val r = thread (&k, move t, n) {
    loop i in n { set t@i = t@i + k@0 }
    move t
}
```

## 2. The borders

| Border | In | Out |
|---|---|---|
| thread | `n` static; `&x` a constant or a frozen value; `move x` | static; `&e`; `move e` |
| lock | `k` static; `&cfg`; `move item`; what is made inside | static; `move e` |
| shared value | `share x` | `await unshare s` |

- `move x` (data#2): no copy; the value is an exclusive tree (each
  mutable object in it has one reference, from inside it); the tree is
  checked in its place, and only then the place is left with nil (the
  author, 2026-12-14). A frozen value inside goes by reference to a
  thread, and is an error for a box. A copy is explicit: `var c =
  data.copy(t)`, then `move c` (data#14).
- `&x` lends: the program holds a reference for the thread, which only
  reads. A value frozen by `data.freeze` is written again after its
  threads (`data.unfreeze`): the references go back at the delivery of
  the result (`args_free`), and a thread cannot freeze or unfreeze a
  value of the program (data#15).
- One walk, `tree_chk` in thread.c, for `move` and `share`.

## 3. The shared value

```
pin s = share [best=nil, n=0]
par :all {
    thread (&s) { lock s () { set s.n = s.n + 1 } ; 1 }
} with {
    lock s (move item) { set s.best = item }
}
val v = await unshare s
```

- `share x` moves a value into a box, with no copy (#3d); the box is a
  dynamic value that follows the `pin`, and goes to a thread by `&s`
  (#3f).
- One mutex per box, no global lock for data. `lock` blocks for it in
  the program as in a thread (the author, 2026-12-13): its body never
  awaits, so the wait is short.
- The body of a lock is a function of the same kind as a thread
  (`thread=2`): its list, `s`, frozen functions. No await, `emit`, task
  or other lock inside.
- What is made inside a lock is the box's (`A_THR_NEW` puts the mark of
  the box at the allocation). A box holds nothing of outside it: a
  string literal stored in it is an error, `data.copy("ana")` (the
  author, 2026-12-14).
- Out by a `throw` or an `escape`: only static values and strings that
  the box does not hold (the author, 2026-12-13).
- `await unshare s` waits for the threads that hold the box, gives its
  value and closes it; a bare `unshare` is a compile error (data#17).
- Cycles inside a box are broken when the box is freed (`shr_free`).

## 4. Abort and end

| Moment | What happens |
|---|---|
| The task of the thread is aborted | The program goes on at once (#5.1). The thread stops at its next loop step or call, or by a deferred cancel if blocked in the system (#6.5); cancel is off inside a lock |
| `thread=[kill=1000]` | After that time, an asynchronous cancel cuts it where it is; unsafe for C that allocates (#6.6.1) |
| A thread stuck in C | It stays stuck and holds what it holds; the end of the program does not wait for it (#6.4) |
| A value lent by `&`, whose block ended | Dead for the program; the thread reads it until it ends (#11.1) |
| C called by a thread | `atm_thread_stopped()`, `atm_thread_protect()` / `unprotect()` |

## 5. Costs

- `thread=true` with no thread running: +6.9% (binary trees), +5.1%
  (tables), +11.7% (a loop that calls a function), against a build
  without it.
- Four threads: 1.9x on a container with about two cores.
- The store check of `a_tab_set` exists only in the `-asan` libraries
  (`ATM_DEBUG`).

## 6. Left

- One walk for the exclusive tree, shared with `exclusive_chk` of main
  (duplication, not a hole).
- Fatal `exit(1)` paths of the runtime reached from a thread (stack
  overflow, too many tags).
- The mark of a box wraps after 16M boxes.
- The manual of the C API: C called by a thread must not call
  `atm_emit*` / `atm_step_*`.
- The boards: ESP-IDF has a partial pthreads (no `pthread_cancel`), the
  RP2040 has no pthreads (#9.1).
