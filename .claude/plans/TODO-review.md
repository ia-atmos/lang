# Review of the examples (the author, 2026-12-11)

The author reviews every example, one by one, and marks the reviewed ones
with comments. Only the changes he asks for are applied, one example at a
time, with `make test` (ASAN) green.

Status: `todo` (to review), `ok` (reviewed, no change), `changed`.

## Example sets in lang main

| # | Set | Where | Examples | Tested by |
|---|---|---|---|---|
| A | exs | `exs/` | 2 (`hello.atm`, `stdin.atm`) | `tst/exs` |
| B | guide | `doc/guide.md` | 20 blocks (5 chapters) | `tst/guide` (14) |
| C | manual | `doc/manual.md` | 220 blocks | `tst/golden` (extracted) |
| D | README | `README.md` | 5 blocks | none |

Manual blocks per chapter: DESIGN 9, EXECUTION 11, LEXICON 15,
TYPES & VALUES 23, EXPRESSIONS 134, STANDARD LIBRARIES 27, SYNTAX 1.

Outside lang (not in scope unless asked): examples of the env repos, such as
`env-pico/exs/rocks`.

## Order

The author's next steps (2026-12-11):

1. env-pico examples: birds, storm, rocks.
2. `pico.open [dim=...]`: done by env-pico (fcde392, a9d94c6, 180bd62): `open [dim=d]` creates window and world with `d`; `set.app [dim=d]` resizes the window only; examples write `pico.open [ title=..., dim=[...] ]`.
3. Check the pins (smallest scope of all uses, as in birds 2255951b): storm done by atmos-review (env-pico 1 commit, see storm row); birds and rocks done by the author; no other change found.
4. storm: general simplification; it looks more complicated than it needs. Proposed a-l (atmos-review, 2026-12-11), the author: ok; a-j first, k (collision grid) and l (`phy` as the pico rect) as separate questions; split of `ts.atm` in phy, car, rain, light, collisions approved (#6), after a-j, in its own commit; both sent to env-pico.

atmos-review edits, commits and pushes the examples itself, also in env-pico, and tells the relevant sessions (the author, 2026-12-11, replacing #3).

Then the sets of lang: exs, README, guide, manual.

## Inventory

| Example | Status | Comment |
|---|---|---|
| env-pico `exs/birds` 01-11 | changed | done by the author (env-pico 430277bc..98f5887e): fewer parentheses and blank lines (01, then 02-11); title in `pico.open [title=...]`; sine derived from `x` (no `ang` state, wing by `cos`); one `birds.cfg` with `--cfg`; seedless `math.randomseed()`, no `os` import; `watching bird` with no parentheses; then (2255951b, cecf1be8) pins in the smallest scope: `pin pct` next to `up`/`dn` (07-11), `var img` inside the flying phase (08-11), `pin base = &[...]` before the track loop (10, 11), pause values pinned (11); excerpts #52, #53, rule #54 sent to atmos |
| env-pico `exs/rocks` | changed | by the author (6fabf47f, 2fef0cad): pins in the smallest scope (frozen pinned positions and constants, `pin points`, `pin V = &[...]`, ship `vel`/`acc` pinned, key up zeroes `acc` in place); START/PAUSE: moved out of all loops by #54, then returned to the block of their single draw (locality wins; rebuilt at each iteration); excerpts #57, #58 |
| env-pico `exs/storm` | changed | a-j by env-pico (81c8953); split of `ts.atm` into physics, car, rain, light, collisions by atmos-review (f2dd117); k: grid kept, built by funcs (#7, env-pico 81769b8); l (`phy` as the pico rect): not now (#8); pins: closures pinned, the remaining vals escape (pub, pool); colors and line points then moved onto the calls (#22, env-pico d25c65b), after the #65 fix `&([...])` (0b8c346) |
| lang `exs/hello.atm` | changed | `"Tick " ++ i` failed (`++` refuses a number); now `print("Tick", i)` (#10); back to `print "Bye!"`: the author prefers no parentheses when possible (#15) |
| lang `exs/stdin.atm` | ok | runs ok; both exs in `make test-exs`, part of `make test` (#11) |
| README block 1 (Hello World) | changed | the same bug as `exs/hello.atm`; now the same text, and `make test-exs` checks that README shows `exs/hello.atm` |
| README blocks 2-5 (install, build, run, vim) | changed | sections Local and Global (`TODO`) removed; run with `./atmos` (#13), also in `exs/README.md` |
| guide ch. 1 Events (3 blocks) | changed | block 1 now tested (`tst/guide/00-events`); shell `./atmos` (#15) |
| guide ch. 2 Tasks, Pools (2 blocks) | changed | `pin t1`, `pin t2`, `pin ts = tasks()` (#16); also `pin ts` in the hidden 5.1 (its trace text is stale: the runtime prints only the throw line, with val or pin) |
| guide ch. 3 Lexical Structure (6 blocks) | ok | 3.3 `var t` outside the loop is right: `t` may be used after the loop (#18) |
| guide ch. 4.1, 4.2.1 (loop on, watching, par, mute) | ok | all tested, pass |
| guide 4.3 Threads | skipped | the example does not compile (`thread` is only reserved in main); the author: skip (#20) |
| guide 4.2.2 Solo, 4.2.3 Context | todo | only `TODO:`; the manual documents both |

Hoisting pinned constants (the author, 2026-12-11, via the session "Unidades
de tamanho no @storm/", refines env-pico #54): a constant used inside a loop
may be declared before that loop while it stays inside its own trail (the
`par` branch or block about that one thing), never hoisted to where it becomes
a global with no context (birds pause/track branches: ok; rocks START/PAUSE at
module level: rejected). Values shared by every instance of a task stay in the
module. The storm pins (f2dd117..1610b3e) follow it: colors and points are
pinned at the top of their draw branch.

Static arguments inline (the author, 2026-12-11/12, env-pico 6f547f5,
received late from casa-env-pico): a constant argument goes on the call
itself, not in a `pin` declared away from its use: the last argument with
`f(a) <-- &[...]` (rocks), another one with `,` (birds `draw.line(&[...],
rect)`), never swapping arguments to use the arrow. `f(a) <- &[...]` does not
parse (env-pico#65, with atmos-lang). Also env-pico 5fb5863, 1c9a9e7:
`pico.open` one field per line, W/H only inline in `dim=`.

birds-07..11 (the author to env-pico, 2026-12-12): the rect takes w=0.15,
h=0.16 and the pause w=0.3, h=0.41, with no `pico.get.image` (env-pico
bd274bc4, pushed after atmos's go). So #64 (`get.image` of a layer) is no
longer needed by birds. Do not edit those lines meanwhile.

rocks (the author to env-pico, 2026-12-12, env-pico 332c54c1): images
resized (meteor/ship frames 48x48, bg 640x480, pause 192x192); rects
w=0.075, h=0.1, ship y clamped to 0.05..0.95; bg w=1,h=1, pause w=0.3,h=0.4.
Then cf2ab72e: rocks sprites back to the 30x30 originals, centered in 48x48
frames; 5a667fb4: birds images 72x72, rects w=0.1125, h=0.15 in 01..11.

Sizes by height (the author, #23, 2026-12-13): an image size gives only `h`
(the natural measure on screen) and `w` follows the image: draws take
`['%', ..., h=0.15]`, a rect used in collisions takes
`pico.get.image(['%', h=0.15], up)` (env-pico, birds and rocks). Rocks sprite
frames stay fixed. #64 (`get.image` of a layer) was already done in env-pico.

get.* argument order (the author, #24, 2026-12-13): the object first, as in
draw.*: `get.image(path|layer [, dim|mode])`, `get.text(text, dim)`,
`get.video(video [, rect|mode])`; done by env-pico b202c987 (binding, doc,
HISTORY, tests, birds-07..11), reviewed by atmos-review: ok, birds run.

Dead birds in their own pool (the author, #25, 2026-12-13, env-pico
6ceb624): in birds-08..11 a colliding bird spawns `Dead(rect)` in the pool
`deads` and terminates; `pub` keeps only `rect`, no `alive` flag. 08-10:
`deads` at the top; 11: inside `mute on :Pause`, passed to `Bird`.

Then the author (env-pico 11bb8e6, f75f0ee, 2026-12-13): in birds `pub` is
the rect itself (`set pub = ['%', ...]`, `Dead(pub)`); pools on top in
04..11 (11: inside the mute); `math.randomseed()` next to the spawn loop;
collision test inline in the `if`; `draw.line(bird.pub, &[...])`. Also
d056b95: storm `string.format` -> `to.stringf` (lang 7a60287b).

storm Car and Boom (the author, #26, env-pico 501f49f): `pub` is the
physics state itself (`G.car.pub`, `boom.pub`); Cloud, Drop keep tables.

birds-11 pause (the author, #27): `draw.image("res/pause.png") <-- &[...]`,
no `pin img`/`pin r` (a string literal and a frozen literal are static).

birds-11 Main (the author, env-pico 0623e5c, #72 there): a `task Main` holds
the pools and the `par`; the pause stays outside it, `pin main = spawn
Main()` and `mute main(true/false)` as in rocks; no `:Pause`, no `mute on`.

rocks keys (env-pico 60a07764, atmos-envs#23 key rule): a key with a char
and no tag has its char as `key`, so ts.atm uses `it.key` alone (was
`it.key || it.char`).

Pipe of a frozen literal (env-pico e647d6ed): `f(a) <-- &[...]` is now
`f(a) <- &[...]` in rocks (5) and birds-11 (1), since lang #65 parses it.

Constant tables as frozen literals (the author, env-pico eb39666, 0636709,
052cd8a, de2e696, 2026-12-14): `pico.open &[...]`, `pico.set.pencil &[...]`,
`await :key.dn &[char='p']`, `watching :key.* &[...]`; `<-` argument on the
next line past 80 columns; rocks Battle imported as the task, shorter
comments. 2026-12-15: idioms sent to atmos (IDIOMS, relay to the apps);
env-web synced with env-pico de2e696 (env-web c0b2a9c: rocks-09 from the modules by sync.py, steps by gen.py; birds steps taken directly; tests and CI green), reviewed by atmos-review: ok. Storm/astar in env-web: no, only birds and rocks (the author, #28).

2026-12-15 (the author): env-pico 082ecf2, rocks kinds as value tags (`pub =
:M [rect=]`, `tag([rect=], V.tag)`, `:L [...]`, shots `:L.shot`/`:R.shot`,
same side by `??` on the hierarchy, `V.pos` -> `V.x`); 67afa79, `<-` at the
start of the continuation line (rocks, birds-11). Correction sent to atmos
(the 80-column rule had `<-` at the end).

env-pico 826ffc0 (the author, 2026-12-15): rocks `shots = [L=tasks(3),
R=tasks(3)]`; `watching :any ships` gives the ship `t` and `match t.pub`
picks the winner, so `Ship` returns nothing; battle comments shortened.

env-web resync asked (the author, #29, 2026-12-15) for env-pico 082ecf2,
67afa79, 826ffc0; done in env-web 27e0f47 (rocks 1-9 regenerated, steps 4-6
name the top-level pools `shot_pools`; tests, Chromium and CI green), reviewed: ok.

rocks rewrite (the author, env-pico 12af9ac..0f0b0e4, 2026-12-15, with lang
atmos#216-#221): ships `[L=spawn :L Ship, R=spawn :R Ship]`, `await <L || R>`
gives the dead tag; `spawn :M`, `skip (...)` in the collision loop; `pub` is
the rect in Ship/Shot/Meteor; ship parameters in ts `ships.L/R`, found by
`tag(task)`; `math.clamp(x) <- (lo, hi)`, `math.random [1,-1]`, `+=`,
`until`; Meteor from `[x=:W|:E, y=:N|:S]`; draws in a `spawn`; constants
inlined. env-web still pins env-pico 826ffc0.
Candidates elsewhere (atmos-review, 2026-12-15): `+=` in birds-10/11, storm
car/rain, rocks ts (2 left); `math.clamp` in storm rain/light; `until` for
`watching true -> filter` in birds-05..11. Sent to the session uerj-env-pico
(the author, 2026-12-15). env-web resync: reminder set for 2026-12-16 09:00.
Checked 2027-01-02: already done. env-web ab30e0d pins env-pico 9dd36386, its
main; sync.py and gen.py give the same rocks 1-9; guides/birds.md agrees with
birds 8-11 (only step 9 does not say that `::dead::` is now `::fall::`).

Style (the author, #15): `print` with no parentheses when it can (one literal
argument), as `print "Bye!"`; to apply in the manual (23 `print("...")`).

## env-pico handoff from uerj-env-pico (2026-12-15)

- env-pico main 8dc065e0; its TODO #79-#88 and #90 closed.
- #89 = atmos#222, DECIDED in atmos (the author, "Sim e remover secoes"): `mute` emits
  `:mute [true/false]` to its target; defer `:mute`/`:unmute` sections removed.
  atmos-lang implements on a branch; the merge waits for the author.
  After it: rocks ts.atm `await :mute [true]`, drop the hand emit in main.atm and in
  the pause test of exs/rocks/test.atm.
- Not committed: `emit @battle :mute` before `mute <!:draw> battle(true)` in
  exs/rocks/main.atm (only in the author's tree; 8dc065e0's message mentions it).
  Without it a move key released in the pause stays pressed. test.atm does not catch it.
- birds and storm have no test.atm.

## TODO: labels in birds/rocks (the author, 2026-12-17)

- Use labels (`::name::`, manual "goto"/await at a label) in env-pico birds and rocks:
  as comments that name the phases of a task, and maybe for the dead case.
- Note: birds now splits Bird (fly) and Dead (fall, blink); Dead could carry
  `::fall::` / `::blink::`. A one-task version would be `::fly:: ... ::dead::`.
- Not started; to discuss with the author.

## Rules of this session for a review (the author, 2026-12-21)

1. A decision of a review is checked in all the ports, here, locally: the
   same pattern is searched in every port, and each hit is applied or
   reported.
2. A decision may become a new IDIOMS rule (drafted here, sent to atmos).
