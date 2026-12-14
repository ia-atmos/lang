# atmos-threads: the shared value, a proposal (2026-12-04)

Asked by the author ("A dúvida principal é sobre o shared. Proponha o
design"). A proposal by the session: nothing here is decided, except
what section 0 quotes. Threads stay on hold; nothing is implemented.

## 0. Agreed by the author on 2026-12-04

"As suas recomendações estou de acordo", on the list of 2026-12-04:

- #3a: a shared value holds data (numbers, strings, tables), reached
  only inside `lock v { }`, copied at the border.
- The result of a thread is copied to the program, its strings
  re-interned.
- An abort of the task abandons the thread: its result is dropped, the
  `&` values are held until it really ends.
- The result arrives as an event of the loop, between two events.
- An option of the build, so that a program with no threads pays
  nothing.

Not covered (no recommendation was made): `print` / `io` inside the
block, the boards.

## 1. What it is

A box with three things: its own heap (neither the program's nor a
thread's), a mutex, and an atomic count on its header. It holds one
root value, usually a table. An abandoned thread may hold it after the
task that made it ended, so its life cannot end with a block alone:
see section 7.

In the table of groups it is the row "shared": `&s` passes it into a
thread, `*s` is refused.

## 2. Access: only inside `lock`

    lock s { ... }

Inside the body, `s` reads and writes as the root value. Outside a
`lock`, any use of `s` but passing it (`&s`, an argument, a store) is
an error.

The body is the same subset as a thread's block: no `await`, `spawn`,
`emit`, `par`, and no `lock` inside (lexically at compile time, through
calls at run time: `invalid lock : nested`). The value of the body is
the value of the `lock` expression.

## 3. The border: what crosses is a copy

| Value | Into the box (a store under the lock) | Out of the box (a store to an outer place, the value of the `lock`) |
|---|---|---|
| immediate | the value | the value |
| string, closed function | copied, implicitly (it has no identity to lose) | copied, implicitly, interned in the reader's table |
| table | only as `*t` (an explicit deep copy); a bare `t` is `invalid store : table into shared` | only as `*s.t`; a bare one is `invalid escape : shared table` |
| constant table `&[...]` | copied implicitly; its identity changes (`==` on constants is identity, `atmos-const#7a`) | the same |
| task, native, another shared | refused | refused |

Why strings are copied and not shared, unlike `&str` into a thread:
the box is written by both sides. A field that holds the program's
string could be overwritten by the thread, which would then release a
header of the program's heap. So what the box holds is the box's.

The check is the one pin already has: a value of the box's heap is
marked as belonging to the body of the `lock`, and `a_chk_store`
refuses it in an outer place. The copy is the unary `*e`, the pair of
the unary `&e` of `atmos-const#10a`.

Under the lock, the counts of what the box holds are plain: the mutex
gives the exclusion. Only the header of the box is atomic.

## 4. Taking the lock

| Where | How | Why |
|---|---|---|
| in the program | an await: if the box is busy, the task waits for an event that the loop emits when a thread releases it | the loop never stalls; and an abort of the task only reaches it while it waits, when it holds nothing |
| in a thread | a blocking mutex | a thread has nothing else to do |

Consequences:

- In the program a lock is never held across a reaction: the body has
  no await, so it runs to its end once it starts. An abort never finds
  a lock held, and nothing has to be undone.
- A thread is never aborted in the middle either (it is abandoned and
  runs on), so it always releases.
- An error inside the body releases the lock on the way out, as a
  `defer` would.
- With no nested lock, a holder never waits for another lock: no
  deadlock is possible. Taking two at once (`lock a, b { }`, in a fixed
  order) can come later if a program needs it.
- Two tasks of the program never dispute a box with each other (one
  runs at a time, and a body ends before the next starts). The dispute
  is program against threads, and thread against thread. The order
  among threads is not deterministic, as the time a thread ends is not.

## 5. Sketch

    val prog = shared [done=0, best=[]]     ;; `shared`: a placeholder

    par :any {
        val sum = thread (&prog, &heavy) {
            var s = 0
            loop i in 1000000 {
                set s = s + heavy(i)
                lock prog {
                    set prog.done = i
                }
            }
            s
        }
        print("sum", sum)
    } with {
        loop on 100ms {
            val n = lock prog { prog.done }     ;; a number crosses freely
            print("progress", n)
        }
    }

    val b = lock prog { *prog.best }            ;; a table leaves as a copy

## 6. Points for the author

| # | Question | Recommended |
|---|---|---|
| #3b | Tables at the border: an explicit `*` and an error without it, or an automatic copy | explicit `*`: the cost of a copy is written where it is paid, as in `thread (*t)` |
| #3c | A constant table through the box loses its identity | accept it and state it; the other way is an atomic count on every constant |
| #3d | The constructor: a keyword (`shared [...]`), a sign, or a function of the library | a keyword before the constructor, as `&` is for a constant |
| #3e | Waking on a change: `await s` (or `loop on s`) awakes the task when a thread releases the box after writing | yes, later: it replaces polling with an event, in the reactive style |

## 7. After the rules of 2026-12-04 in `atmos-const`

Told by `atmos-const` on 2026-12-04 (decisions of the author there):
static values are `nil`, booleans, numbers and tags; every other value
is dynamic and follows the pin, strings too; a frozen value (`&...`,
the word that replaces "constant") stays dynamic. A frozen literal
(`&[1,2]`, `"abc"`) belongs to the program; one made at run time
follows the pin in its object. This replaces `atmos-const#5` ("belongs
to no block"), on which section 1 leaned.

What it changes here:

- `atmos-const#16`, left for this session: a pinned frozen value passed
  into a thread by `&`, whose block may end while the thread reads it.
  The author leans to #16b, the thread holds the block of the value
  until it ends, over #16a, an error at the start of the thread. #16b
  is the line already in the design ("the `&` values are held until
  the thread really ends").
- The shared box takes the same rule: it follows the pin as any dynamic
  value, and a thread that received it by `&` holds it until the thread
  ends. No rule of its own is needed.
- Tags are static: they cross as numbers do.

| # | Question | Recommended |
|---|---|---|
| #3f | (`atmos-const#16`) A pinned value passed by `&` whose block ends before the thread | #16b for frozen values and for the shared box alike: the thread holds them until it ends |
