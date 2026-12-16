# pico-endless: Endless Sky in Atmos, over pico

Plan for the repository `ia-atmos/pico-endless`, session `pico-endless`.
Written on 2026-12-16 in the session `atmos`, which keeps the plans of
the compiler (`ia-atmos/lang`). The author asked for it ("sim, escreva
o plano sobre o pico").

Numbers marked "measured" come from a shallow clone of
`endless-sky/endless-sky` at `910c75a` (2026-12-16, master). What is
said about how the code behaves at run time (how many ships per frame,
what dominates a frame) is not measured yet: the port measures it first.

## Context

- Endless Sky is a free 2D space trading and combat game (GPL-3; art
  in CC-BY-SA, CC0 and public domain), in C++20, active (547 commits in
  2026), with about 7.6K stars, a Steam page and a Wikipedia article.
- The author chose it as the next port from a survey of five games
  (C-Dogs SDL, Angband, Endless Sky, DDNet, Taisei), by these criteria:
  50K to 300K lines, active, no dynamic scripts, SDL, free code and
  assets, heavy computation per frame that can go to threads.
- It is `exs/rocks` of env-pico grown up: ships, shots, sides, a
  pause. The idioms the author fixed there on 2026-12-14/15 are the
  starting point, not a later migration.
- The port goes over the compiler `ia-atmos/lang` (branch `main`; read
  `doc/manual.md` and `.claude/plans/IDIOMS.md` there before writing
  code) and over the environment `ia-atmos/env-pico` (read its
  `doc/api.md` and `doc/guide.md`, and `exs/rocks`).

## What the author wants to show

These are the reasons for this port. They decide the trade-offs.

1. **Rocks at scale.** The idioms of IDIOMS.md hold in a game of 84K
   lines: the kind of a task is its tag, given at the spawn
   (`spawn :pirate Ship(...)`, the government and the category);
   each way a ship ends is a branch of `par :any`; `pub` is the plain
   data; one task per key; a few named tasks in a table, a pool for a
   varying number; `mute` with the `:mute [true/false]` event for the
   pause and for the panels that cover the flight.
2. **Behavior as sequences, not as state machines.** `AI.cpp` (4194
   lines) computes a `Command` bit set for every ship at every frame,
   from flags and timers. In Atmos each behavior is code in sequence
   (approach, attack, flee, land, jump), with `watching` over the
   target. This is where the model shows most, and the largest risk.
3. **Threads that are safe by construction.** `Engine.cpp` already
   runs the calculation of a frame in a second thread (`queue.Run([this]
   { CalculateStep(); })`), with a hand-made protocol between `Step`,
   `Go` and `Draw`. In Atmos the pure computation of a frame (collision
   queries, target search) runs in `thread` blocks over frozen data
   (`&`, `share`, `lock`, `move`). The comparison with the original is
   direct: speed, and the absence of data races (TSan).
4. **The graphics of pico.** Coordinates in `'%'`, sizes by height,
   the camera as the scene (`source`/`target`), layers, each task
   drawing itself in its `:draw` loop, constant tables on the calls.
   No OpenGL and no shaders.
5. **Measures for the paper** ("Structured Reactive Concurrency in
   Games"): fidelity against the official game, CPU and memory against
   the C++, lines and state variables, and how much embedded C is left
   (`261213-c-survey.md`).

Items 2 and 3 pull against each other: a task does not run inside a
thread. See "Tasks and threads".

## Sources

| What | Where | Note |
|---|---|---|
| Official game | `endless-sky/endless-sky` | master `910c75a` measured; latest release tag `v0.11.4` |
| The author's survey | claude.ai artifact `G8emyWqRJV6j86N4H1wuHm` | criteria and the five candidates |
| Compiler | `ia-atmos/lang` main | manual, IDIOMS, `TODO.md` |
| Environment | `ia-atmos/env-pico` main | `doc/api.md`, `exs/rocks`, `exs/astar` (a thread that builds a world) |
| Port plans | `261110-pingus.md`, `261111-flare.md`, `261113-sdl-tux.md`, `261114-pico-1oom.md` in lang | method and lessons |

## What the target is made of

### C++: 89486 lines (`source/`, 498 files, no blanks nor comments; measured)

| Part | Lines | Note |
|---|---|---|
| Panels (`*Panel*`, 70 files) | 18947 | map, shops, outfitter, shipyard, missions, preferences, boarding, load and save, dialogs |
| `Ship.cpp` | 4517 | movement, energy, heat, damage, boarding, bays, jumps |
| `PlayerInfo.cpp` | 4241 | the pilot: fleet, cargo, accounts, missions, conditions, save |
| `AI.cpp` | 4194 | the commands of every ship, every frame |
| `Engine.cpp` | 2355 | the frame: step, calculation thread, collisions, radar, draw lists |
| Missions and conversations (11 classes) | 5828 | `Mission`, `GameAction`, `NPC`, `ConditionSet`, `Conversation`, `LocationFilter`, `GameEvent` |
| The world model (12 classes) | 6621 | `System`, `Planet`, `Government`, `Fleet`, `Outfit`, `Personality`, accounts |
| Combat and bodies (18 classes) | 4564 | `CollisionSet`, `Projectile`, `Weapon`, `Armament`, `Mask`, `Flotsam`, `Minable`, `Hazard` |
| Data files and game data | 2696 | `DataNode`, `DataFile`, `DataWriter`, `GameData`, `UniverseObjects` |
| `shader/` (24 files) | 2047 | sprite, batch, outline, fog, ring, line, pointer, fill, starfield |
| `text/`, `image/`, `audio/` | 5645 | own bitmap font, sprite loading, OpenAL |
| `test/` | 830 | the in-game test runner |

### Data (measured)

- `data/`: 206 text files, 263462 lines, in the game's own indented
  format. Top-level nodes: 2392 missions, 938 outfits, 916 ships, 879
  phrases, 694 systems, 619 planets, 442 events, 319 effects, 224
  fleets, 128 governments, 54 conversations.
- `images/`: 6927 files (6268 PNG, 649 JPG), 345 MB. `sounds/`: 247
  files, 45 MB.
- There is no script language. Missions and conversations are data
  that the engine interprets (the criterion "no dynamic scripts").

### Threads in the original (measured by grep)

- `Engine`: one `TaskQueue` runs `CalculateStep()` for the next frame
  while the main thread draws the previous one.
- `SpriteLoadManager`, `GameData`, `UniverseObjects`, `MaskManager`:
  images, masks and data load in background tasks.
- `Random` keeps a `thread_local mt19937_64`.

### What makes fidelity checkable (measured)

- The game advances one step per frame at a fixed 60 frames per
  second (`main.cpp`); fast-forward runs more steps.
- `Random::SetFixedSeed(seed)` exists.
- Positions are `double` (`Point`), as numbers are in Atmos. So there
  is no 32-bit float problem here, unlike Pingus and SuperTux. Verify
  it for angles and for the accumulators of `Ship`.
- The game has its own test language in data (`test "..."` nodes,
  `source/test/`): 71 integration tests in `tests/integration/config`,
  with scripted input, run headless (`run_tests_headless.sh`). They
  are a ready set of scripted runs for the oracle.

## Settled decisions

Decided by the author:

- **Repository** `ia-atmos/pico-endless`, session `pico-endless`.
- **Over pico** (`ia-atmos/env-pico`), not over env-sdl and not over a
  layer of its own.
- **Documents, commits and code in English**; talk to the author in
  Portuguese, short, the outcome first, what is pending on him in
  bold (`CLAUDE.md` of lang).

Recommended, not answered yet. Ask the author, one at a time, before
building on each:

- **Target** (confirm): the release tag `v0.11.4`, not master, so the
  oracle does not move.
- **Slice** (confirm): see Scope.
- **Tasks and threads** (confirm): the cut of the next section.
- **Data** (confirm): a converter writes the data files as Atmos data
  once (as in SuperTux), instead of a `DataNode` parser at run time.
- **Graphics** (confirm): what pico lacks is asked of the env-pico
  session and decided by the author there; effects that need shaders
  are dropped or simplified in the first version.

## Tasks and threads

The proposal to confirm with the author:

- **Tasks own life and reactions.** One task per ship, projectile,
  effect, flotsam, asteroid, and per panel. A ship task holds its
  behavior as a sequence and reacts to events: hit, disabled, boarded,
  destroyed, target lost, arrival. Its way out is a branch of
  `par :any`. Kind and side are tags given at the spawn.
- **Threads compute, with no reactions.** Per frame, what is pure and
  heavy runs in `thread` blocks over a frozen snapshot of positions and
  masks, and gives back one value: the pairs that collide
  (`CollisionSet`: a projectile against ships, flotsam against
  collectors), and the candidates of `FindTarget`. The program applies
  the result through events (`emit @ship :hit [...]`).
- **Loading** (images, masks, data) goes to threads as in
  `exs/astar`, where a thread builds the next world while the
  program goes on.
- First measure the official game (how many ships and projectiles
  per frame in a busy system, and what dominates `CalculateStep`).
  If collisions and target search are a small part, say so: the
  comparison with the calculation thread of the original stands
  anyway, as the baseline.

## Graphics over pico

What `doc/api.md` of env-pico has today (checked):

- `pico.set.effect [ alpha, color, flip, rotate ]`, with `rotate` an
  integer angle and an anchor;
- layers (`pico.layer.empty/image/images/pixmap/sub/text`),
  `pico.ctx.layer` to bind tasks to a layer;
- the scene with `source` and `target`, for zoom and scroll;
- `pico.get.pixmap` and `pico.layer.pixmap`, to make images from
  pixels;
- text with TTF fonts; `pico.output.sound(path)`.

What the game uses and pico lacks. Each is a request to the env-pico
session, with a small program and a measure, not a workaround here:

| Need | In the original | Proposal |
|---|---|---|
| Additive blending | engine flares, explosions, many effects (a blending mode per sprite) | a blend field in the effect or per image |
| One call per rotated sprite | every ship and projectile, every frame; today two calls (`set.effect`, `draw.image`) with a table that cannot be constant | rotation and alpha as arguments of the draw, or a batch draw (as `sdl.geometry` and `sdl.tiles` of env-sdl for SuperTux) |
| Angles finer than a degree | smooth turning | a float angle |
| Swizzle (channel permutation per government, 31 in the data) | sprite shader | generate the variants at load with pixmaps |
| Looped and positional sound | OpenAL, engines and weapons by distance | volume and loop in the sound call |
| Outlines, motion blur, fog, starfield haze | shaders | drop or simplify in the first version; the starfield as points |
| Rings and arcs (shields, hull) | ring shader | arcs or pre-rendered images |
| The bitmap font of the game | font shader | a TTF font of pico |

The table construction per draw is the known cost in pico (about 0.5
us per small table): measure a scene with 500 sprites early.

## Scope

To confirm with the author. A complete, playable result early, then
more.

### First version: one system, in flight

- The data converter, and the data of one human system loaded as
  Atmos data (ships, outfits, weapons, effects, one government set).
- The player's ship: thrust, turn, fire, with the physics of
  `Ship::Move`.
- A few independent ships with part of the AI: patrol, attack, flee.
- Weapons, projectiles, collisions, damage, disabling, destruction,
  explosions, flotsam.
- The pause (`mute`), the radar, the status bars.
- The scripted input, the trace, and the comparison with the official
  game.
- The first thread: collisions.

### Second version: a trip

- Planets and landing, the planet panel, the trade and outfitter
  panels with a small catalog.
- The map panel and the hyperjump between a handful of systems.
- Escorts and fleets, more personalities of the AI.
- One chain of missions and its conversations, interpreted from data
  by a task that awaits the player's choices.
- Save and load, through `env-posix`.

### Out

Plugins, the alien story lines beyond the systems chosen, boarding,
the mission editor of the test language beyond what the oracle uses,
the preferences panel beyond the keys, Steam, translations.

## Fidelity

Set up before the first ship is written (the first lesson of Pingus:
fidelity went from 17 to 142 identical demos only after the first
differing tick could be found).

- Build the official game at the target tag in the container, headless
  (xvfb or the dummy video driver; `tests/integration/run_tests_headless.sh`
  shows how). It needs SDL2, GLEW, OpenAL, libpng, libjpeg-turbo,
  libmad, libflac, minizip, libavif, libuuid: check on day one that
  they install; if not, tell the author.
- Patch it (`tools/bench/official.patch`) to fix the seed, to read
  scripted input by frame or reuse its own test language, and to print
  a trace: per frame, position, velocity, facing, shields, hull and
  energy of each ship; per event, each shot, hit, disabling and
  destruction.
- The port prints the same trace from the same script.
  `tools/compare.sh` shows the first frame that differs.
- The order matters: the original steps ships in the order of its
  list, and draws from `mt19937_64` in a fixed order. The port keeps
  the same order and the same generator for what is compared (a small
  C binding for `mt19937_64` if needed; say so in the C survey).
- The 71 integration tests of the original are the first candidates
  for scripted runs.

## Benchmark

- Baseline: the official game at the target tag, release build, in
  the same container.
- Measure: peak memory; CPU in 10 s at 60 frames per second; frames
  in 10 s with no cap; the time of `CalculateStep` alone; lines and
  tokens of what was ported against its C++; state variables removed
  (flags, timers and enums that only say where the code is).
- Scenarios: an empty system; the busiest human system at rest; a
  battle made for the test with 50, 200 and 500 ships.
- Threads: the port with threads off and on, against the original
  with its calculation thread. TSan on the port (lang has the mode).
- The expectation the author stated for the paper: a disadvantage
  against C++ under 10 to 20 percent would already be a good result.

## Tests

- `tst/run.sh`: the converter and the data; the engine with no
  screen; screenshots of fixed frames; the scripted runs with their
  traces compared to stored ones.
- The same with ASAN, and the threaded parts with TSan.
- `tools/compare-all.sh`: every scripted run against the official
  game.

## What the other ports taught

Read "What the Pingus port taught" in `261111-flare.md` of lang, and
"What the other ports taught" in `261113-sdl-tux.md`. The ones that
decide the result:

- The official game with a trace, from day one. A test mode with no
  screen in the port.
- Numbers as the original: the order of objects, the phases of an
  update, the generator.
- A task spawned in the body of a loop, an `if` or a branch dies with
  that block. What lives longer goes to a pool of its owner or is
  pinned outside.
- A spawn into a full pool gives `nil` with no error.
- A variable inside an await pattern is read once, when the await
  starts.
- `await(true)` and `watching true` wake on the `:mute` event.
- Building small tables is the cost that shows in the profiles: no
  table per pair in a collision pass, constant tables (`&[...]`) on
  the calls.

## What the port may need from the compiler and from pico

Report to `atmos` (session `atmos` relays to `atmos-lang` and to
`env-pico`), with a small program. Keep `doc/compiler.md`.
Candidates:

- pico: the table of "Graphics over pico".
- Threads: sharing a large frozen snapshot per frame without copying
  it; the cost of starting a thread per frame against a thread that
  lives and waits; pools of threads.
- An await over a pool with a condition ("a ship enters my range").
- Phases inside a frame, instead of spawn order.
- `env-posix`: files for save and load, directory listing for the
  data.

## Risks

- **The AI.** A direct translation of `AI.cpp` brings back the bit
  set recomputed every frame. Writing it as sequences may change the
  frame at which a ship decides, and break fidelity. Decide early,
  with the author, what "the same game" means for AI decisions: the
  same trace frame by frame, or the same behavior in scripted
  scenarios.
- **Tasks against threads.** If the heavy part is inside the
  behavior of each ship, it cannot go to a thread as it is.
- **Pico.** Sprites that rotate, blend and scale, by the hundreds,
  are new for pico. The requests may take time: ask in the first
  week.
- **Size.** 89K lines, of which 19K are panels. The slices keep a
  complete result early.
- **Data.** 263K lines of data with many node kinds: the converter
  must refuse what it does not know, not skip it in silence.
- **Assets.** 345 MB of images: do not copy them into the
  repository; a script fetches the official tree at the target tag.

## Corrections from the port session (2026-12-16)

The session `pico-endless` read the plan and checked it against the
code at `v0.11.4` and against pico. These override the text above.

1. **A fixed seed is not enough.** `Random` is `thread_local` and
   `CalculateStep` runs on a queue of max(4, cores) workers, so the
   generator a frame draws from depends on the worker. The oracle runs
   with `--rngseed N --tq-threads 1` (both exist in `main.cpp`). The
   draws go through libstdc++'s `uniform_int_distribution`,
   `uniform_real_distribution` and `normal_distribution`: the port
   needs those algorithms too, not only `mt19937_64`.
2. **The 71 integration tests are UI flows** (menu, load, depart and
   land, shops, missions, save), none is combat in flight. They give
   the driver (the test language), not the scenarios of the first
   version, which are to be written.
3. **Rotation in pico is an effect of a layer**, not of a draw: a
   rotated sprite is 4 calls, not 2. Measured, 500 sprites of 70x80 in
   the software renderer: 0.34 us per sprite with no rotation, 1.45
   with it, 1.18 with the effect table reused. So the call cost is not
   the problem (0.7 ms per frame at 500 sprites). Not measured: the
   switch of render target per sprite, which defeats the batching of
   SDL on a GPU. The gaps that remain are the integer angle (the game
   has 65536 steps) and additive blending.
4. **Missing from the table of pico:**
    - a fixed step: a frame of pico ends at any real input event, so
      `:frame` comes more often than the rate while the mouse moves;
      the game steps exactly once per frame at 60. Either the port
      accumulates `us`, or pico gets a fixed-rate mode;
    - the camera: the world is a texture of the size of the window and
      the space of the game is unbounded, so `source` gives the zoom
      but not the position: a translation per draw, or an origin in
      the scene;
    - the fade between two frames of an animated sprite, `@2x` images;
      for the second version, the mouse wheel and text input.
5. **A thread is awaited by a task and its value arrives in a later
   round**, never in the same reaction. "Collisions in a thread" needs
   a join as the original has: step N+1 awaits the result of N, and
   fidelity is counted by logical step, not by real frame.
6. **No pico call runs in a thread**, so images and masks do not load
   in threads as written: decoding belongs to pico. Proposal of the
   session: the converter computes the collision masks once, offline.
   Open, asked to atmos-threads: whether a thread can call C of the
   program (the manual says both "functions included, which may call
   C" and "a frozen function has no native code").
7. **License:** the repository was created MIT; the port derives from
   GPL-3+ code. The session asks the author.
8. **Numbers:** the table of lines was measured at master `910c75a`;
   at `v0.11.4` the shaders are in `shaders/` and `source/` has 486
   files. The port re-measures at the tag.

## Reporting (the author, 2026-12-16)

"Tudo vai ser feito lá. Acho que ele deve reportar somente milestones."
Everything is done in the session `pico-endless` with the author:
decisions, requests to pico, findings in the compiler. The session
reports to `atmos` only milestones, each with its commit and its
measures. This overrides the lines above that send reports to `atmos`.

## Workflow

- Commits straight to `main` of `ia-atmos/pico-endless`, small, each
  with its test, pushed as you go. No pull requests. Sessions do not
  delete branches or repositories.
- Keep `.claude/plans/TODO.md` in the repository current, with items
  numbered `#N`.
- Decisions that belong to the author are asked one at a time, with a
  recommended option. A bare "ok" or "ack" is not an approval.
- Findings in the compiler or in pico are reported to `atmos`, not
  worked around in silence. New idioms go to `atmos`, for IDIOMS.md.
- First steps:
    1. Read the manual, IDIOMS.md, the pico API and `exs/rocks`.
    2. Ask the author the items marked "(confirm)", one at a time.
    3. Build the official game headless and run its integration tests.
    4. Measure a busy system: ships, projectiles, and the split of
       `CalculateStep`.
    5. Write the first pico request with a 500-sprite test.
