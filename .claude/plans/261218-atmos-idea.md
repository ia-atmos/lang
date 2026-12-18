# The idea of Atmos (draft for PORTS.md, 2026-12-18)

Draft by atmos-review, at the author's request. To go at the top of
PORTS.md, before any rule. Then a proposed format for IDIOMS.md and a CI
check.

---

## The idea of Atmos

Atmos is structured synchronous concurrency: the program is written as it
runs in time. A port that is a line-by-line translation of C, with a state
variable and a switch per frame, compiles but misses the language. Read this
page before porting anything with phases, modes or states.

1. **The state is where the code is.** A phase is a stretch of code. It
   has a name, its label (`::stance::`). It does not also have a variable
   that repeats it (`h.state = STANCE`). Code outside reads it with
   `t ?? ::stance::`.
2. **A transition is a sequence or a nesting.** What comes next is the
   next statement. What may interrupt a phase is a `watching` around it.
   Where an event may not interrupt, it is not watched, so it is ignored
   without an `if`. The shape of the code is the table of valid transitions.
3. **Orders are events, reads are labels or data.** To change a task, emit
   an event at it (`emit @(h.task) :hero.hit`). To read it, test a label
   (`??`), or a field that is data in itself (a position, a score). Never a
   field that says "what to do next" (`h.next`), and never a check of it
   after every `await`.
4. **Lifetime is scope.** What belongs to a phase is spawned, pinned and
   ended inside it. A `defer` undoes it. A flag that says "still alive" is
   the task itself (`await t`, `t ?? ::done::`).
5. **One step, one place.** A per-frame step is an `await` in the stretch
   that needs it. It is not a central loop that dispatches on a state.

### Before and after: the hero of sdl-flare

Before (the C state machine, translated):

```
task Stance (h) {
    set h.state = STATE.STANCE
    set h.next  = nil
    loop {
        await :hero.step
        if h.next { break h.next.act }      ;; polls the order of outside
        ...
        until pressing_move(h) && move(h), Move
    }
}
;; Move, HPower, HHit, HDead, HCorpse: the same shape
;; outside: if (h.state == STANCE) || (h.state == MOVE) { set h.next = ... }
;;          if (t.state == DEAD) { return }   ;; guards on the copy of the state
```

After (the structure accepts only the valid transitions):

```
::life:: loop {                                 ;; respawn: a new turn
    ::alive:: watching :hero.dead {             ;; death aborts any live phase
        ::fight:: loop {
            ::up:: watching :hero.hit {         ;; hit aborts stance, move, power
                ::act:: loop {
                    val p = ::ctl:: watching :hero.power {   ;; power only here
                        ::cycle:: loop {
                            ::stance:: loop { await :hero.step ; ... ; until pressing_move(h) && move(h) }
                            ::move::   loop { await :hero.step ; ... ; until !pressing_move(h) }
                        }
                    }
                    ::power:: loop { ... ; until is_last(h.cur) ; await :hero.step }
                }
            }
            ::hit:: ...                         ;; back to ::stance:: by the loop
        }
    }
    ::dying::  loop { ... ; until played(h.cur) >= 1 ; await :hero.step }
    ::corpse:: watching :hero.respawn { loop { await :hero.step ; ... } }
}
;; outside: emit @(h.task) :hero.power [id, target]
;;          h.task ?? ::alive::         ;; no guard: a dead hero ignores :hero.hit
```

The field `h.state`, the field `h.next`, the three guards and the check
repeated after each step all go.

### Process rule

Before porting a state machine, an agent writes its transitions as a
table (from, event, to), then the nested skeleton with `...` for the
bodies, as above. The author reviews the skeleton before the code is
written.

---

## Proposed format of an IDIOMS.md entry

```
### <id>. <short name>

- Rule: MUST | SHOULD. One sentence.
- Signal: what gives it away in code, with a search pattern if one exists
  (`rg -n '<regex>'`), or "review only".
- Before / After: the smallest real example, with its port and file.
- Exceptions: when the rule does not apply (for example, a whole path
  saved to a file stays a path).
```

The current entries keep their text. Each one gains the Rule and Signal
lines. Entries with no pattern are marked "review only".

## Proposed CI check: `tst/idioms.sh` in each port

A script, kept in lang (`tst/idioms.sh`) and called by each port's CI,
runs the Signal patterns of the MUST entries over `*.atm`. It fails with
file:line and the entry id. A line can opt out with a comment
`;; idiom-ok <id>: <reason>`, which a reviewer then sees in the diff.

First patterns (from the reviews so far):

| Entry | Pattern (sketch) | Catches |
|---|---|---|
| state copy | `\.state\s*=` outside the task that owns it | a variable repeating the phase |
| next order | `\.next\s*=`, `if \w+\.next \{ break` | an order in a field, polled after each step |
| path by index | `data\.(path\|at)\([^)]*\)@` | a phase read by position, not by `??` |
| done flag | `set pub\.\w+ = true` right before `await false` | a flag instead of the label or the end |
| round-trip ask | `emit @\S+ :\w+\.ask` (or equivalent) | asking a task with a round-trip event |

Compiler warnings (for example on `data.at(t)@n`) can come later. They are
not part of this proposal.
