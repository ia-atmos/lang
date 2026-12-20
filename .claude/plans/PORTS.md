# Porting a game to Atmos: what matters and how to do it

> **State variables must go!!!**
> Question the ones that remain. Ask. But do not leave them there.
> (the author, 2026-12-16; see section 2 for what counts as one)

A general plan for every port, kept by the session `atmos`. Written on
2026-12-16 at the author's request, from what the ports taught so far
(Pingus, SNKRX, Flare, Lessmilk, Doom, SuperTux, Master of Orion,
FrescoGO, and the start of Endless Sky) and from what the author said
along the way.

A session that starts a port reads this file, then the plan of its own
port, `doc/manual.md`, and `IDIOMS.md`. The plan of a port says what is
particular to its game; what is general is here.

A program that is not a port of a game (pico-slides, an example of an
environment) reads sections 0 to 3, 7, 8 and 11: the model, the
idioms and the state variables apply; the oracle, the measures against
an original and the documents of a port do not.

Contents: 0. The idea of Atmos; 1. Why we port; 2. The Pingus study; 3. What a port must
show; 4. Choosing the game and the slice; 5. The oracle, before any
code; 6. The shape of a port; 7. Writing the game; 8. Threads; 9.
Graphics and the environment; 10. Measures; 11. Tests; 12. Documents;
13. Milestones; 14. Working with the author and the other sessions;
15. Common failures; 16. Sources.

## 0. The idea of Atmos

Atmos is structured synchronous concurrency: the program is written as it
runs in time. A port that is a line-by-line translation of C, with a state
variable and a switch per frame, compiles but misses the language. Read this
page before porting anything with phases, modes or states.

1. **The state is where the code is.** A phase is a stretch of code. It
   has a name, its label (`::stance::`). It does not also have a variable
   that repeats it (`h.state = STANCE`). Code outside reads it with
   `t ?? ::stance::`. A trail keeps its last label after the stretch ends:
   a phase that others read with `??` ends at the next label (`::idle::`),
   not at the end of its block (sdl-pingus).
2. **A transition is a sequence or a nesting.** What comes next is the
   next statement. What may interrupt a phase is a `watching` around it.
   Where an event may not interrupt, it is not watched, so it is ignored
   without an `if`. The shape of the code is the table of valid transitions.
3. **Orders are events, reads are labels or data.** To change a task, emit
   an event at it (`emit @(h.task) :hero.hit`). To read it, test a label
   (`??`), or a field that is data in itself (a position, a score, or a
   value chosen from a table that drives what runs, as `t.act` in
   sdl-pingus). Never a
   field that says "what to do next" (`h.next`), and never a check of it
   after every `await`.
4. **Lifetime is scope.** What belongs to a phase is spawned, pinned and
   ended inside it. A `defer` undoes it. A flag that says "still alive" is
   the task itself (`await t`, `t ?? ::done::`, and `t ?? ::void::` once
   it left its scope).
5. **One step, one place.** A per-frame step is an `await` in the stretch
   that needs it. It is not a central loop that dispatches on a state.

### Before and after: the hero of sdl-flare (the author, atmos-review, 2026-12-18)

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

After (the structure accepts only the valid transitions; sdl-flare
c7c785a, simplified; only the phases have labels, since a label before a
level is optional, atmos-goto G14):

```
var ok, p = nil, nil                    ;; the last order of a power
loop {                                  ;; a respawn starts again
    watching :hero.dead {               ;; death aborts any live phase
        loop {
            watching :hero.hit {        ;; a hit aborts stance, move, power
                loop {
                    set ok, p = watching :hero.power {   ;; a power only here
                        loop {
                            ::stance::
                            loop { await :hero.step ; until stance_step(h) }
                            ::move::
                            loop { await :hero.step ; until move_step(h) }
                        }
                    }
                    ::power::
                    loop { until power_step(h, p) ; await :hero.step }
                }
            }
            ::hurt::
            ...                         ;; a hit again restarts it; then back to ::stance::
        }
    }
    ::dying::
    loop { until dying_step(h) ; await :hero.step }
    ::corpse::
    watching :hero.respawn { loop { await :hero.step ; ... } }
}
;; outside: emit @(h.task) :hero.power [power=id, target=xy]
;;          h.task ?? ::corpse::        ;; no guard: a dead hero ignores :hero.hit
```

The field `h.state`, the field `h.next`, the three guards and the check
repeated after each step all go.

### Process rule: the skeleton before the code

SUSPENDED during the general review of 2026-12-18 (the author: "sim suspende a 3A"): the port writes the table and the skeleton in `doc/<name>-labels.md` and goes on; the author reads them at the end.

MUST (the author, 2026-12-18: "3A"). Before porting a state machine, an agent writes its transitions as a
table (from, event, to), then the nested skeleton with `...` for the
bodies, as above. The author reviews the skeleton before the code is
written.
This holds in every port, for every state machine (phases, modes,
states), new or reworked; the code waits for his review.
A state machine is any variable or field whose value selects what the
code does next (`state`, `mode`, `phase`, `act`, `next`), or a `switch` /
`match` on it in a per-frame step.
The table and the skeleton are kept in the port, in
`doc/<name>-labels.md` (as sdl-flare's `doc/hero-labels.md`), with the
author's decision.

## 1. Why we port: the goal of the language

Atmos extends classical structured programming towards *Structured
Reactive Concurrency* (README, "About"):

- **Structured**: tasks live in hierarchical blocks, which bound their
  lives, as blocks bound local variables.
- **Reactive**: tasks communicate through events, with `await` and
  `emit`.
- **Concurrency**: tasks await side by side, with deterministic
  scheduling.

It adds lexical memory management (pins, no tracing collector) and
threads for CPU-bound work, and it compiles to C.

The goal behind it: reactive programs, such as games, written as
structured code. The behavior of each thing is a sequence in a lexical
scope; the position in the code is the state; the block is the
lifetime. No state machines, callbacks, observers and manual lifetimes
written by hand. And this at a cost close to the C or C++ original.

A port is how this is tested and shown:

- **It is the evaluation.** The paper in preparation, "Structured
  Reactive Concurrency in Games", has the ports as its case studies.
  The claim is expressiveness at an acceptable cost. The author's
  bar: a disadvantage against C++ under 10 to 20 percent "would
  already be an unexpectedly good result", with Sweeney's argument
  (The Next Mainstream Programming Language, POPL 2006) of paying 10
  percent for productivity. Coroutines and async/await in today's
  engines are framed as an incomplete trend towards the same place;
  synchronous languages have been there since the 1980s.
- **It is the test bed.** Every port found defects, missing features
  and idioms. A language change is decided on the code of the ports
  and measured on them before it merges.
- **It is the showcase.** A known game, playable, the same as the
  original, with code that a reader can compare side by side.

So a port is not a translation. A line by line translation of the
original brings back its state machines and proves nothing. A port
that plays differently from the original proves nothing either.
Both have to hold: the model, and the same game.

## 2. The Pingus study

The reference for the method is the author's case study of 2018:

- Francisco Sant'Anna, "Structured Synchronous Reactive Programming
  for Game Development: On Rewriting Pingus from C++ to Céu",
  SBGames 2018, pp. 591-600, DOI 10.1109/SBGAMES.2018.00036.
- Full text of the study, with every case side by side:
  <https://fsantanna.github.io/pingus/>
- The rewrite: `fsantanna/pingus` (the Céu code in `ceu/`, the notes
  on state variables in `cmp/state.md`).
- Its port to Atmos: `ia-atmos/sdl-pingus`, plan `261110-pingus.md`.

Read the study before designing a port. It names five control-flow
patterns of games. Each has a fixed translation in Atmos, to apply
everywhere:

| Pattern | In C++ | In Atmos |
|---|---|---|
| Finite state machines | state fields and a `switch` in `update` | sequential code with `await`; the state is the position in the code |
| Continuation passing | a callback, or a screen pushed, for "what comes next" | `await Screen()`, and what comes next is the next line; the result is the value of the task |
| Dispatching hierarchies | `draw` and `update` forwarded by hand, class by class | every task awaits `:draw` and `:clock` itself; the tree of tasks is the dispatch |
| Lifespan hierarchies | containers with add and remove, manual deletes | lexical scope, `pin`, pools (`tasks`); the block is the lifetime |
| Signaling mechanisms | observers, flags polled every frame, singletons | `emit` and `await` of tags, with targets |

And three idioms it also discusses:

| Idiom | In Atmos |
|---|---|
| Wall-clock timers | `await 1s`, `watching 500ms { ... }`, `loop us on :clock { ... }` |
| Pausing | `mute t(true)`, which emits `:mute [true]` to `t` first |
| Acquiring and releasing a resource | `pin` of a native value, or `defer` |

The study also classifies every field of every unit. The same classes
decide what happens to each variable in a port:

| Class | Examples | Rule |
|---|---|---|
| Data only | position, velocity, direction | stays, as a field |
| Control only | `sound_played`, `first_bash`, phase enums | removed: the position in the code holds it |
| Counters for periods | `delay_count`, "every 3 frames" | removed: a loop that awaits |
| Sprite state | current frame, `is_finished` | removed from the user: the sprite is a task that ends |
| Change of action | `set_action(x)` | removed: the action is a task that returns the next one |

Review rule for every file: a `var` that is only read by an `if` or a
`match` to decide what to do next is a state variable. A field of a
table and a C variable in a prelude count the same. Remove it. If
one seems impossible to remove, ask the author: a comment that
justifies it is not a way to keep it.

Two cases where what looks like a state variable is data (from the
Doom port, 2026-12-16):

- **A machine that is data of the game.** When the states of an
  entity are rows of a table that data files patch (the `states[]` of
  Doom and DeHackEd), a kind with behavior of its own becomes a task
  with phases, and the generic kinds are one task that plays the rows:
  the row index is then data, not a state variable.
- **A counter that must be saved in the middle of its period.** Open,
  asked to the author in the doom session: when the game saves at any
  tick, the time left of a period may have to be data of the record,
  and only there.

Also data, not a flag: the emptiness of a collection (`#word > 0`).
A `nil` used to mean "open" or "closed" is a flag.

## 3. What a port must show

These are what the author looks at. They decide the trade-offs of a
port; say in its plan how the game serves each.

1. **The programming model.** One task per thing that lives; its
   behavior as a sequence; each way to end as a branch of `par :any`;
   events in place of polling; the pause as `mute`; lifetimes by
   scope. The hardest part of the original (its AI, its collisions,
   its screens) is where this must show, not only the easy parts.
2. **The idioms.** `IDIOMS.md` applied from the first line, not as a
   later migration. `exs/rocks` and `exs/birds` of env-pico are the
   author's own code and the model of style.
3. **The environment.** The game over a shared environment (pico,
   SDL, raylib), with its graphical approach: each task draws itself,
   layers, relative coordinates. What the environment lacks is added
   there, for every program, not hidden in the port.
4. **Threads**, where the game has heavy pure computation: safe by
   construction, and compared with what the original does.
5. **Measures.** Fidelity against the original, cost against the
   original, size and state variables against the original, and how
   little C is left.

## 4. Choosing the game and the slice

Criteria the author used for the last choice (Endless Sky,
2026-12-16):

- between 50K and 300K lines; in active development; known;
- no dynamic scripts (when there are, as Squirrel in SuperTux, the
  scripts become Atmos code or data, never an embedded interpreter);
- over SDL or similar; code and assets free;
- for threads, heavy computation per frame.

On scope:

- **Decide the scope up front, with the author.** In Pingus the plan
  said one thing and he then wanted all the official data: put the
  later items in the milestones from the start.
- **Slice vertically.** A first version that is complete and playable
  (one level, one system, one screen flow), then more. Not all the
  data structures first.
- **Pin the target** at a release tag or a commit. The oracle must
  not move.
- **Say what is out**: plugins, editors, translations, network,
  alternative backends.
- Two kinds of port exist, and the plan says which: a **redesign**
  with the patterns of section 2 (Pingus, SuperTux, Flare, Endless
  Sky, and Doom since 2026-12-16: the whole logic rewritten, with the
  same behavior frame by frame), or **one to one** with fidelity
  first (Master of Orion), where the structure of the original is
  kept and the model enters from the top down.

## 5. The oracle, before any code

The first lesson of every port, in the words of the Pingus session:
reading the C++ found 3 differences; the traces found about 15.
Fidelity went from 17 to 142 identical demos only after the first
differing tick could be found. So, on day one:

1. **Build the official game in the container**, at the pinned
   target, with no screen (dummy video driver or xvfb, software
   renderer). Check that its dependencies install; if they do not,
   tell the author at once.
2. **Make it deterministic.** A fixed seed is not enough: check how
   the generator is used. In Endless Sky it is `thread_local` and the
   step runs on any worker, so the oracle needs one thread. Run it
   twice and compare byte by byte.
3. **Patch it to print a trace** (`tools/bench/official.patch`, kept
   in the port; the checkout stays outside the repository): per step,
   the position and state of each object; per event, what happened.
   Flushed, in the exact format the port prints.
4. **Scripted input** by step, the same script for both sides. Use
   the original's own recordings or test language when it has one.
5. **`tools/compare.sh`** runs both and shows the first step that
   differs.
6. **Measure the original before designing**: how many objects per
   frame, and where the time of a frame goes. Design decisions
   (what goes to a thread, what must be fast) follow from numbers,
   not from memory of the game.

And numbers as the original:

- the same float width (C++ `float` is 32 bits, Atmos numbers are
  doubles; where positions are compared, the arithmetic may need C);
- the same integer width and overflow (Doom computes in int32 fixed
  point that wraps, and in uint32 angles): a build with 32-bit
  integers, or small C;
- the same random generator and distributions, drawn in the same
  order;
- the same order of objects, the same phases of an update (move,
  then react), the same moment input applies inside a step;
- the clocks of the original copied exactly.

Decide early, with the author, what "the same game" means where the
redesign changes the moment a decision is taken (an AI written as a
sequence): the same trace step by step, or the same behavior in
scripted scenarios.

When the original is itself a state machine that the trace must match
step by step (an AI tested in a fixed order, with random draws between
the tests): first try explicit phases that keep that order (one event
per phase of the step, awaited by the tasks in turn), and remove what
they allow. Ask the author only for what is left, with the two ways
out: keep the trace, or relax fidelity to behavior in scenarios (from
sdl-flare, 2026-12-17).

## 6. The shape of a port

- **Its own repository** (`<env>-<game>`: `sdl-pingus`,
  `pico-endless`), with commits straight to `main`. Its `README`
  points to the plan and to the original.
- **License**: a port derives from the original. A GPL original
  means a GPL port.
- **Assets** are not copied when they are large or not free: a
  script fetches the official tree at the target. Master of Orion
  needs data of an original copy: nothing of it is ever fetched or
  committed.
- **Data** of the game becomes Atmos data, written once by a
  converter (`tools/convert.*`), not parsed at run time by a reader
  of the old format. The converter refuses what it does not know; it
  does not skip in silence. It keeps the real values (a converter
  that rounded positions broke fidelity in Pingus).
- **Layout** that worked:

```
main.atm            the sequence of screens
engine/             what the game needs over the environment
screens/            one file per screen
game/               the game screen, the world
    objs/           one file per kind of object
data/               converted data
tools/              converter, bench, compare
tst/                the suite
doc/                the documents of section 12
.claude/plans/      TODO.md and the notes of the port
```

- **What stays C.** The game logic is Atmos. The survey of the C left
  in 15 projects (`261213-c-survey.md`) found seven classes: bindings
  of a C library (the environment's job); functions missing in the
  standard library (ask for them); numeric fidelity (float32, int32);
  drawing the environment does not offer (ask the environment); the
  embedding of C that calls Atmos; performance of hot pixel loops;
  and C by design (oracles, baselines). Each piece of C in a port
  names its class in a comment, and the port keeps the count.
- **Keep up with lang.** Pin the commit of lang (and of the
  environment) that the port builds with, in its setup and its CI.
  When the language changes, lang ships a migration script
  (`etc/mig-*.py`); run it, run the suite, move the pin.

## 7. Writing the game

The model, as the ports settled it. `IDIOMS.md` has each rule with
its example; this is the map.

**Entities**

- One task per entity; its life is the task. No `alive` flag.
- Each way an entity ends is a branch of `par :any`, with its
  consequence inside the branch.
- The state machine of an entity is a loop over tasks: each state is
  a task that returns the next one. No state enum is stored.
- The kind of an entity (a side, a sort) is the tag of its task,
  given at the spawn (`spawn :L Ship(...)`); tests go through the tag
  hierarchy.
- The data of an entity are fields of its task (`set pub.x = v`,
  read as `t.x`); the value it gives at its end is awaited
  (`await t`). Its events are awaited at it (`await @t :x`), and a
  phase it reaches is a label others await (`await @t :lbl`).
- What is visible while something lives is a task spawned by it; the
  drawing goes in a `spawn { }` at the start, and the body reads as
  the life, in sequence.

**Groups and lifetimes**

- A few named tasks go in a table; a pool (`tasks`) is for a varying
  number. A pool is declared where its awaiter sees it.
- The level ends, the block ends, everything in it goes. Pin a
  dynamic value in the smallest scope that holds it.
- Draw order is spawn order: one pool or block per layer.

**Events**

- A condition is an event that someone awaits, not a flag someone
  polls. An end that depends on the state is an `until` in the loop
  that changes it.
- A press and a release are two awaits in sequence; one task per key.
- Collisions: decide early how they are dispatched. One broad phase
  per step that emits an event to each task involved, not each task
  scanning a pool (the part of Pingus that still reads poorly).
- The order inside a step, when it matters for fidelity, is carried
  by explicit phases (two events), not by accident of spawn order.

**Time and pause**

- A rhythm in time is `watching` and `await`, not arithmetic over a
  clock. What runs once per step awaits the event of the step, since
  a `:clock` await awakes at each timer that expires.
- The pause is `mute` of the part that stops. A task that must undo
  something at the pause awaits `:mute [true]`.

**Data and style**

- A symbol is a tag, not a string. Text is not a key.
- A table of literals passed to a call is a constant on the call
  (`f &[...]`), so it is built once. Building small tables is the
  cost that shows in every profile: no table per pair in a collision
  pass, none per tile, none per sprite per frame.
- The names of a module go by its prefix. A small function is a
  lambda. A constant used in one place is written there.

**Traps** that cost the ports days (all in `IDIOMS.md`, "Traps"):

- a task spawned inside an `if`, a loop body or a branch dies with
  that block;
- a spawn into a full pool gives `nil`, with no error;
- a plain `emit` inside a named task stays in that task; an emit from
  a task in a pool to its parent reaches the pool, not the owner;
- a variable inside an await pattern is read once, when the await
  starts;
- `await(true)` and `watching true` wake on every event, the `:mute`
  event included;
- a sprite of one frame that never ends leaks into its pool.

**From the review of sdl-snkrx** (2026-12-17):

- A drawing that goes on and off is `mute <:draw> on :X { ... }` (a
  blink, a hover background), not a `shown` flag.
- "A new X ends the old X" is an event that both emit: the new one
  emits it at its start and the old one awaits it (it replaces
  tokens and generation counters).
- Elapsed time is a task of the animation library (`anim.During`),
  not a variable that accumulates.
- More traps: a `spawn { }` inside an `if` or a loop body is aborted
  at the end of that block (write `spawn { if c { ... } }`); a table
  pinned in a task cannot ride an emit to a target above it (send an
  index); a local named `run` shadows the pipe sink (write
  `iter.run`).
- "At least one task of a kind is running" (a health bar shown while
  hits overlap): when those tasks have a pool of their own, `#pool`
  gives the count and `await :all pool` waits for none left; a cap is
  `tasks(n)`. When they live in a shared pool, or must end with their
  spawner, a counter with `set x.n += 1` and `defer { set x.n -= 1 }`
  is what exists today, and it is data of the object, listed as such
  (atmos#225: no new construct for now, to be confirmed by the
  author).

**From the review of sdl-tux** (2026-12-17):

- A change of state asked from inside the state it ends: an `emit`
  that ends a `par :any` aborts the emitter itself, so it cannot end
  its own state at once. The event is caught by a branch that ends the
  state at the next update (as the original's pending state).
- When fidelity forbids a mode from becoming a task (the original
  changes it in the middle of an update and others read it at once),
  and the author decides to keep it, the field stays and `doc/state.md`
  says why. Ask first; it is never kept silently.
- Trap: a task gives back one value (`val a, b = await T()` gives the
  value and `nil`), and `set a, b = match ...` takes one value, both
  with no error (sent to atmos-multi).

**From the review of sdl-pingus** (2026-12-17):

- Do not ask a task a question with an event that comes back (emit a
  payload with a reply field, `ok=false`, that the receiver sets): it
  replaces reading a variable with a round trip (the author: "se for
  isso, pessimo!", 2026-12-17). Read the task instead. A phase of
  linear code is its label: `t ?? ::down::` (atmos#231, proposed by the
  author; until then `data.path(t)`, as sdl-flare). A value that is
  already data is a field the task writes, as `pingu.current_action` in
  Céu: in sdl-pingus the action loop writes `pub.act` and the others
  read `t.act` (440a2e9); `t.resp` in sdl-tux.
- `math.clamp(v, min, max)` raises an error when `min > max`.

**From the review of pico-1oom** (one to one, 2026-12-17):

- A result decided at the input and returned after the frame that
  shows it: `until <cond>, <value>` (or `break(value)`), so the loop
  gives the value and no variable holds it.
- In a port that keeps the frame of the original, a "leave" flag set
  in the middle of a frame becomes a `break` only once the rest of the
  frame is shown to do nothing for that input (one cursor reset had to
  move before the break).
- When the logic of the original calls the interface and waits (a
  battle, an audience): the logic loop becomes a task, the hooks that
  wait become tasks in every interface, and one call at the top runs
  the task.
- Trap: a table pinned in a function cannot ride an emit to a task
  above it; make it a `val`.

**From the review of pico-frescogo** (2026-12-17):

- Two kinds of condition, two forms: a condition over time is an
  await of time (`await 30s`, `watching`), not `await :frame` with
  arithmetic over the clock; a condition over data (a score) is an
  event emitted by what changes the data (`emit :placar`), not a
  function read every frame.
- Traps: `task X.Y` needs a table `X` declared before it; a task
  spawned into a pool cannot be pinned (`pin x = spawn @pool ...`
  fails at run time).
- A key held down: the environments give no repeat flag on key
  events, so "a command once per press" may keep a variable (asked
  of the environments, atmos#226).

**When a state becomes an event** (from pico-slides, 2026-12-16):

- A task spawned later does not see the value that was emitted before
  it existed. Whoever owns the value emits it again after each spawn.
- A task that holds something on (a toggle such as fullscreen) must
  live outside a loop that restarts (a new layout), or it loses it.

## 8. Threads

For games with heavy pure computation per frame, or long work that
must not stop the frames (building a level, loading).

- A `thread` block runs in parallel and the task awaits it. It gets
  its data by `&x` (constant or frozen, read with no copy), `move x`
  (given away) or a shared box (`share`, `lock`), and gives one value
  back. No task, pool or `emit` exists inside it.
- It may run C of the program (a function with a native literal),
  and the standard library. It reaches no name of an environment:
  no `pico.*` call in a thread.
- Its value arrives in a later round, never in the same reaction. A
  computation of the frame in a thread therefore needs a join by
  logical step (step N+1 awaits the result of N), and fidelity is
  counted by step, not by real frame.
- Each thread has its own random generator, seeded by the program.
- The cut that works: tasks own lives and reactions; threads compute
  pure functions over a frozen snapshot, and the program applies the
  result through events.
- Measure the original first. If the candidate for a thread is a
  small part of a frame, say so, and do not force it.
- Compare with what the original does (its own threads, its locks),
  with threads off and on, and run the thread sanitizer.
- `exs/astar` of env-pico is the example to read.

## 9. Graphics and the environment

- A port goes over a shared environment, named in its repository.
  The environment owns the window, the input and the main loop; its
  events have no prefix (`:draw`, `:key.dn`).
- The exception is an **embedding** (Doom): the C `main` of the
  original calls the program, and the oracle is the same engine with
  the C logic. Such a port keeps its own build and its test platform
  in C. Its glue state (flags that say a task exists, an answer
  returned through a C variable) is listed, and waits for the
  language: an emit that returns a value to its C caller, an Atmos
  function as a C symbol.
- **The environment grows with the port.** What the game needs and
  the environment lacks is a request to the environment's session,
  with a small program and a measure, decided by the author. It is
  not a private layer in the port. So SuperTux gave env-sdl
  `sdl.geometry` and `sdl.tiles`.
- Ask early, in the first week: the environment has other clients
  and its own queue.
- A test mode with no screen is part of the environment: frames to
  run, scripted input by frame, a screenshot at a frame, no frame
  cap, the frame count at exit. Every test and benchmark uses it.
- In pico: coordinates in `'%'`, sizes by height, the camera as the
  scene, layers bound to pools with `pico.ctx.layer`.
- Effects of the original that need shaders are dropped or
  simplified first, and listed as differences.

## 10. Measures

Fix the list at the start and record it from the first milestone; the
paper needs the history, not only the end.

| Measure | How |
|---|---|
| Fidelity | scripted runs with a trace identical to the original, out of the total |
| Peak memory | `VmHWM`, sampled to the end |
| CPU per second of play | CPU time in 10 s, both sides capped at the same rate; the whole frame, and the game logic alone |
| Frames with no cap | frames in 10 s |
| Time to the first frame, time to load | from the start of the process |
| Size | lines and tokens of what was ported against its original; binary size |
| State variables | the table of section 2, per unit: original against port |
| Mechanisms | occurrences of each (`await`, `par`, `watching`, pools, `emit`, `defer`); state machines and callbacks removed |
| Defects of the original made impossible | each with its place in the original |
| C left | lines, by class of section 6 |

- Both sides in the same container, one after the other, alone; the
  noise is about 10 percent anyway.
- If the test mode of the port has no frame cap (env-sdl's frames
  mode), compare uncapped wall time per scenario instead of CPU per
  second capped, and say so (sdl-flare).
- Scenarios: the engine idle; a typical scene; the largest scene; a
  stress scene made for the test.
- Report each as a ratio to the original, per scenario. The goal is
  not to beat C++: it is to know the cost of the model, per entity
  and per frame, and where the time goes.
- If a ratio is bad, profile before changing the design. The first
  suspects are the awaits per frame and the tables built per frame.
- Only measured numbers go into the documents, each with its commit.

## 11. Tests

- No screen, always. Fixed frames, scripted input, a fixed seed.
- `tst/run.sh`: the data loads; the engine; screenshots of fixed
  frames; the scripted runs against stored traces. Stored traces
  caught every regression in Pingus.
- The same under the address sanitizer; threaded parts under the
  thread sanitizer.
- `tools/compare-all.sh`: every scripted run against the official
  game. It is slow (15 to 20 minutes for 159 demos in Pingus): run it
  in the background, and the benchmark alone.
- Do not edit sources while a suite runs when its runs share an
  output directory: the build is corrupted (ray-lessmilk).
- When the suite takes hours (pico-1oom: about 3 h with ASAN), run
  the oracle of the code touched after each commit, and the whole
  suite, plain and ASAN, once per batch.
- After any change of lang or of the environment: the whole suite,
  plain and ASAN, before moving the pin.

## 12. Documents a port delivers

In `doc/` of the port, kept current, not written at the end:

- `state.md`: the state variables, original against port.
- `fidelity.md`: the scripted runs, which are identical, and each
  known difference with its cause.
- `bench.md`: the measures of section 10, with commits.
- `loc.md`: sizes, original against port.
- `compiler.md`: what the port found in the compiler and in the
  environment, each with its small program and what became of it.
- **The case study**: a set of behaviors, each with the original
  code, the Atmos code and an analysis, as the Pingus study does.
  Choose them from the five patterns: a state machine, a
  continuation between screens, a dispatch, a lifespan, a signal;
  and the hardest behavior of the game.

## 13. Milestones

A sequence that fits most ports; the plan of each adapts it.

| # | Milestone | Done when |
|---|---|---|
| M0 | The oracle | the official game builds, runs with no screen, is deterministic, prints the trace; the original is measured |
| M1 | Data and engine | the converter runs on all the data of the slice; a screen draws in test mode; the first requests to the environment are sent |
| M2 | The first entity | one entity moves with a trace identical to the original over a scripted run |
| M3 | The slice, playable | the first version of the scope plays from start to end |
| M4 | Fidelity | the scripted runs of the slice are identical, or each difference is explained |
| M5 | Measures and documents | section 10 and section 12 are complete for the slice |
| M6 | More | the next slice, threads, the effects left out |

Report each milestone with its commit and its numbers.

## 14. Working with the author and the other sessions

- **Commits** straight to `main` of the port, small, each with its
  test, pushed as you go. No pull requests. No branch or repository
  is deleted by a session.
- **`.claude/plans/TODO.md`** in the port, current, with items
  numbered `#N`: decisions that wait for the author (each with a
  recommended option), work known and not done, what was reported
  and not acknowledged.
- **Questions to the author** one at a time, each with a
  recommendation. A bare "ok" or "ack" is an acknowledgement, not an
  approval. What needs him: installing packages, scope beyond the
  plan, what "the same game" means, licenses, and what to do next.
  Design and fidelity details are settled by the session and written
  down.
- **Replies to him** in Portuguese, short, the outcome first, what is
  pending on him in bold (`CLAUDE.md` of lang). Documents, commits
  and code in English.
- **Findings** in the compiler or in an environment are reported to
  their sessions with a small program, never worked around in
  silence, and never fixed from the port: a port does not change
  lang or an environment. Where reports go (to `atmos`, or straight
  to the session with the author's word) is set for each port; by
  default, a port reports milestones to `atmos`.
- **New idioms**, and corrections by the author in the code of the
  port, go to `atmos` for `IDIOMS.md`.
- **Privacy**: nothing of a port goes upstream to the original
  project unless the author says so; some originals forbid
  AI-generated code (1oom).

## 15. Common failures

- Translating `update` methods one to one: the state machines come
  back, and the port shows nothing.
- Writing the game first and the oracle later: differences pile up
  with no way to find the first one.
- A private engine in C under the port: the C count grows, and the
  environment learns nothing.
- Polling in tasks: each task scanning a pool every step, which
  costs and reads like the original.
- Tables built per frame; tasks per tile or per pixel.
- Scope that grows by itself, or a slice that is never playable.
- Numbers quoted from memory. Measure, and give the commit.
- A workaround for a compiler defect that hides it from the compiler
  session.

## 16. Sources

In `.claude/plans/` of `ia-atmos/lang`:

- `261110-pingus.md`: the Pingus plan (patterns, state variables,
  benchmark method).
- `261111-flare.md`: "What the Pingus port taught", ten items.
- `261113-sdl-tux.md`: the redesign of a large C++ game; scripts;
  "What the other ports taught".
- `261114-pico-1oom.md`: a one to one port, fidelity first.
- `261113-doom.md`, and `261216-doom-logic.md` and
  `261216-doom-impl.md` in `ia-atmos/doom`: an embedding, now a
  redesign of the whole logic.
- `261216-pico-endless.md`: the latest plan, with tasks against
  threads and the requests to pico.
- `261213-c-survey.md`: the C still embedded, by class.
- `IDIOMS.md`: every idiom and trap, with examples.
- `TODO-paper-games.md`: the paper, its measures and the author's
  positions.

Outside: the Pingus study, <https://fsantanna.github.io/pingus/>;
`doc/manual.md` of lang; `doc/api.md` and `exs/` of the environment.

## Before you close a file

> **State variables must go!!!**
> Question the ones that remain. Ask. But do not leave them there.
> (the author, 2026-12-16; see section 2 for what counts as one)
