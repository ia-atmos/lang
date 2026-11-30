# doc/guide.md: suggested changes from the new version to the reference

Prepared by `atmos-docs` on 2026-11-29 for `casa-atmos-docs`, at the
author's request (atmos-docs#23): he copied the reference guide
(atmos-lang/atmos `main`, `doc/guide.md`, 620 lines) over `doc/guide.md`
in his checkout, and wants the minimum of changes taken back from the
current one (`origin/main:doc/guide.md`, 807 lines, ported in 5d5ad76).
Present them to him one at a time, each with its title, why, and text;
he answers each one.

Each block of the reference was compiled and run with the compiler of
`main` (2026-11-29). "Needed" means the reference is wrong or does not
compile here; "optional" means it is only better.

## S0. First, the tests of the guide (decide before S2)

Today `make test-guide` (also the job `docs` of the CI on `main`) needs,
for every `tst/guide/NAME.atm`, a marker `<!-- tst/guide/NAME.atm -->`
in the guide followed by the program and an `Output:` block equal to the
files, and the paragraph before each marker ending with a colon (the step
player of env-web splits the steps by it). The reference has none, so the
check fails until one of:

- a. the tests follow his text: complete programs get a marker and an
  `Output:`, fragments stay fragments, and `tst/guide/` is rewritten to
  match (recommended by `atmos-docs`);
- b. no test of the guide for now (`atmos-lang` removes the check from
  the CI until he finishes).

Only `main` runs the CI: his branch may be broken until the merge.

## S1. Links to the manual (needed)

Why: `manual-out.md` does not exist in this repository; the manual is
`manual.md`. Three links: `#declarations-and-assignments` (section 1),
`#hierarchical-tags` (section 1), `#literals` (section 2); the three
anchors exist in the current manual (checked).

Text: replace `manual-out.md` by `manual.md`.

## S2. Section 2: no `require` (needed)

Why: there is no `require` in this implementation (`include` joins files
at compile time); the time is built in, and the author's README now says
`atmos --env=clock`. Both examples of section 2 fail with `undeclared
variable require`. The rest of the example runs (`loop _ in 5` is valid).

Text, for the paragraph "The environment is loaded through `require`..."
and its example: drop them, or

> A program names its environment when it is compiled (`atmos --env=x`),
> and then awaits the events that the environment emits:
>
>     await :X.A          ;; awakes when "x" emits "X.A"

and for the clock example: remove the line `require "atmos.env.clock"`,
and say "the built-in `clock` environment (`atmos --env=clock`)" instead
of the link `atmos/env/clock/`, which does not exist here.

Note: `--env` does not exist yet in the compiler (atmos-docs#20, to be
discussed in `atmos-envs` on Wednesday); `./atmos prog.atm` already has
the clock.

## S3. Section 3.1: the tasks terminate (optional)

Why: after `a2` and `b2` the two tasks reach their end and terminate; the
reference says "suspends".

Text: "The first task awakes, prints `a2`, and terminates." and the same
for `b2`.

## S4. Section 3.2: the `TODO: pin` (optional)

Why: the reference leaves `TODO: pin (not for anon/compounds)`. The new
guide fills it with a section "3.2.1. Pinned Tasks", which renumbers the
next one to 3.2.2.

Text (from the new guide):

> ### 3.2.1. Pinned Tasks
>
> A task lives at most as long as the block that spawns it.
> A `spawn` that is a statement, as in the examples so far, attaches the
> task to the enclosing block.
> To hold a task in a name, the name is declared with `pin`, which also
> attaches the task to the block of the declaration:
>
>     task T (name) {
>         defer {
>             print(name ++ " is aborted")
>         }
>         await false     ;; never awakes
>     }
>     do {
>         pin t = spawn T("t")
>         print "block terminates"
>     }                   ;; aborts `t`
>     print "after the block"
>
> In the example, the task `t` never awakes by itself. When the `do`
> block terminates, it aborts `t`, which executes its `defer` clause.

Or only remove the TODO line.

## S5. Section 3.2.1: the defer example does not compile (needed)

Why: in this implementation a `spawn` that is the last statement of its
block, and may await, is a compile error ("invalid spawn : task aborted
at end of block"): the nested task would be aborted at once.

Text, the smallest change: the outer task awaits before it ends.

    spawn {
        spawn {
            defer {
                print "nested task aborted"
            }
            await(false) ;; never awakes
        }
        await :X
    } ;; on :X, aborts the nested task and executes the defer clause
    emit :X

## S6. Section 5.2: when a task leaves a pool (needed, to confirm)

Why: the reference says a terminated task is removed from the pool "only
between environment steps"; the new guide says only "When a task
terminates, it leaves the pool". To confirm with `atmos-lang` before
taking it, if he wants certainty.

Text: "When a task terminates, it leaves the pool."

Also, if the example is to be tested: `math.random(500,1500)` makes the
output change at each run; the new guide uses `(i+1) * 100` and 4 tasks.

## S7. Section 5.3: `toggle` is `mute` (needed)

Why: `toggle` does not exist here (`toggle t(false)` fails with
"expected parentheses"); it is `mute`, with the boolean inverted: `true`
mutes.

Text:

- title "5.3. Muting" (and in the index);
- `toggle t(false)` becomes `mute t(true)`, `toggle t(true)` becomes
  `mute t(false)`;
- "toggled off/on" becomes "muted/unmuted";
- the statement: `mute on :X { ... }`, with `emit(:X [true])` to mute
  and `emit(:X [false])` to unmute; "When receiving `true`, the body is
  muted. When receiving `false`, it gets the events back."

Optional (new guide): "While muted, the body gets no clock: its timers
stop, and go on from where they were when it is unmuted."

## S8. Section 6.1: the trace is not bidimensional here (needed)

Why: the example runs, but the trace printed is only

    ==> ERROR:
     v  x.atm:3 (throw)
    ==> error

(no line of the `emit`, of the task, nor of the pool). The cross-task
trace is open (atmos-lang `#13`).

Text: either the trace above in place of the reference's, with the title
"6.1. Stack Traces" and without the claim of the cross-task and
intra-task traces; or the new guide's 6.1, whose example (a throw inside
a call inside an awaited task) shows `(await)`, `(call)`, `(throw)`.

## S9. Section 7: streams and threads do not exist here (needed)

Why: `atmos.streams`, `::` and `thread` are not part of this
implementation (the README says so). Every example of section 7 fails.

Text: remove section 7 and its two entries of the index, or replace it
with the new guide's "7. Events as Data" (7.1 Loops over Events, the
filter of `:V` with a `loop e on`, and the awaits of a task sequence;
7.2 Functions over Collections, with `iter`).

## S10. Small, optional

- The new guide's opening paragraph (what the guide is, where the
  programs are, a link to the manual).
- The new guide's "8. Where to Go Next".
- The colons before each example (only needed with S0a).
- Section 3.2.1, second example (`do` with `<...>`): it is a fragment
  and stays one; the new guide makes it a complete program with two
  defers and shows the order.
