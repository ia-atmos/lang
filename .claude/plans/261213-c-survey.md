# C still embedded in the projects: survey and plan (2026-12-13)

Status: a proposal by the manager. Nothing here is decided.

Source: the answers of the 15 projects asked on 2026-12-13 (the
author: "sim, pergunte aos projetos sobre o código C"); env-esp32 was not asked (other owner).
All line counts and "movable today" estimates are the sessions' own, not
checked by the manager.

## 1. What the projects reported

| Project | C (lines) | Atmos (lines) | Movable to Atmos today | Main reason the rest is C |
|---|---|---|---|---|
| env-pico | 2779 in env.atm (+5192 the pico-sdl library) | 126 in env.atm, 9102 tests and examples | ~500 | binding of pico-sdl, no FFI |
| env-sdl | 1624 in env.atm, 58 tool | 347 in env.atm, 775 tests, 480 Rocks | ~450 | binding of SDL, SDL_ttf, SDL_mixer |
| env-ray | 575 env, 461 games, 178 tools | ~10200 | ~360 of the games, once the env binds more | binding of raylib |
| env-uv | 1158 | 226 in env.atm, 1456 tests and samples | ~116 | binding of libuv (structs, callbacks, poll) |
| env-iup | ~960 in env.atm (+1148 C baseline, by design) | 94 in env.atm, 808 apps, 220 tests | 120 to 200 | binding of IUP (callbacks) |
| env-web | ~662 (C and JS) | ~2730 | ~60 | browser API, entry points called from JS |
| sdl-snkrx | 1654 (11% of the port), Box2D apart | ~13270 | ~300 | drawing engine over SDL, Box2D |
| sdl-flare | ~1740 | ~5600 | almost none | 32-bit float fidelity, pixel blits |
| sdl-tux | ~1260 | ~7290 | RNG (~80) | drawing bridge over env-sdl |
| doom | 1196 inline, 1151 files (oracle and test platform) | 2367 | cast table, save reading | embedding: the engine's C calls the program |
| ray-lessmilk | 391 | 6967 | ~150 | float32, raylib parts not in env-ray |
| pico-frescogo | ~117 | 1974 | none | POSIX serial, date, mkdir |
| pico-slides | 131 (one tool) | 1524 | none | image pixels, zlib |
| pico-1oom | 3 inline expressions (+2120 test oracles, by design) | 36899 src, 3800 tests | none | clock for the RNG seed, `access` and `mkdir` |
| sdl-pingus | 474 (engine/pingus.h 457, 17 natives) | 3776 | fonts (~118) | ground and images need pixels and byte buffers in env-sdl |

The game logic of every port is already Atmos. What stays C falls into
seven classes:

| Class | Where | Lines (rough) |
|---|---|---|
| A. Binding of a C library (handles, structs, callbacks) | all six envs, snkrx Box2D | ~6000 |
| B. Function missing in the standard library | frescogo, env-ray games, env-iup tests, snkrx | ~60 |
| C. Numeric fidelity (float32, int32 wrap, JS numbers) | flare, lessmilk, tux | ~1000 |
| D. Drawing the env does not offer | tux, flare, snkrx, lessmilk, slides | ~2800 |
| E. Embedding (C calls Atmos, wants a value back) | doom, env-web | ~1500 |
| F. Performance | env-ray raylife, part of D | ~100 |
| G. C by design (oracles, baselines, tests of C) | doom, env-iup study, test tools | ~2700 |

Class G is not a target. Class A is the largest, and most of it is
one-line glue around a C function.

## 2. Suggestions for lang

Ordered by cost. L1 and L2 are library work with no design risk; L5 and
L6 are design questions.

**L1. Additions to `os`.** `os.date` (local time, fields or a format),
`os.now` (monotonic wall clock), `os.mkdir`, `os.dir` (list a
directory), `os.exists` (pico-1oom's `access`), `os.execute` (run a
command). Revised by the author on 2026-12-14 (atmos-libs #39a, #40, #41a): `os.*`
is only standard C, so `os-more` (head ec11ad7, not merged) keeps only
`os.date([fmt [, t]])` as in Lua; `mkdir`, the directory listing and the
other POSIX functions go to the `posix` side (`env-posix`, with the
serial binding), and stay in the ports until it exists. Removes the C of frescogo
(date, mkdir, port listing), koala's date and the launcher in env-ray,
the test clock of env-iup, `open_url` of snkrx. Small, one branch by
atmos-libs.

**L2. The clock unit visible in Atmos.** env-iup needs `1ms` as a number
(today only C sees `A_CLOCK_US`). A constant in a module is enough.

**L3. Wraparound integers.** `math.i32(x)` and `math.u32(x)` (wrap to 32
bits), so RNGs and hashes port line by line: glibc `rand` in flare,
SuperTux's RNG in tux, mulberry32 and Phaser's generator in lessmilk
(lessmilk says masks already work; the helpers only make it readable).

**L4. 32-bit float results.** Three ports need the original's `float`
results bit for bit. Two ways, to be tried before any language change:
- a) `math.f32(x)`, which rounds a number to the nearest `float`. In a
  build with 64-bit reals, rounding after each `+ - * /` and `sqrt`
  should give the exact `float` result (to verify); the library
  functions need their `f` variants (`sinf`, `cosf`, `atan2f`, `powf`,
  `floorf`, `roundf`, `strtof`) as natives in `math`.
- b) build the port with `ATMOS_REAL=float` (exists since atmos-lang#3;
  sdl-tux already uses it). Then the opposite case appears: the two
  `double` computations that sdl-tux keeps native by decision (#44).

**L5. Less glue for bindings.** About 1500 lines across the envs are
one-line wrappers (env-pico 71 functions, env-ray 148 lines, env-sdl 79,
snkrx 48). Options:
- a) a tool that generates the wrappers from a C header (as
  `etc/mig-stringf.py` lives in lang): no language change;
- b) a declaration form in the language, for example
  `native func SDL_Delay (int)`, from which the compiler writes the
  wrapper;
- c) typed access to a field of a C struct from a native value.
Recommendation: a) first, on env-pico (`pico.h` is documented), and
judge b) and c) by what is left.

**L6. An Atmos function callable from C.** doom, env-web, env-iup and
env-uv write a C stub for every callback, which emits an event; doom
also needs the answer back in C (the responders). A restricted form
would be enough: a plain `func` (no `await`) exported under a C name,
with a return value. It touches the reaction model (when may C call
in?), so it is the last question to discuss, not the first.

**L7. Small items.** A C array of strings as a vector (doom); the kind
of a native value readable from Atmos (env-sdl checks).

## 3. Suggestions for the envs

**E1. One key table in Atmos, shared.** The same char/key/keypad/raw
model (#23) is written four times in C: env-sdl ~270 lines, env-pico
~180, env-ray ~110, env-iup. One Atmos module with the tables and the
matching, fed by three small natives per env (code of a key, its name,
the modifier state).

**E2. Test scripts in Atmos, shared.** Each env parses its own scripted
input in C (`SDL_ATM_*` ~130 lines, `PICO_ATM_*` ~120, `IUP_ATM_SCRIPT`).
The parsing is `os.getenv` plus string operations; only the injection
and the screenshot are natives.

**E3. Events built in Atmos.** env-sdl builds its event tables in C
(~140 lines); a native poll that returns raw values would leave the
tables to Atmos. Same for the time accounting of env-sdl and env-iup
(~40 to 100 lines), now that the loop is `sleep`/`step.pre`/`step.pos`
(atmos-envs#22).

**E4. env-sdl: a richer drawing API.** The largest payoff: three ports
keep ~2500 lines of C because env-sdl only has fill, part and text.
Asked for, in order of how many ports need it:
- pixels of an image or of the screen, and byte buffers (flare, tux,
  pingus ground and masks, slides, test tools);
- a batched draw of tiles and sprites, with rotate, scale, flip, tint
  and alpha (tux, snkrx, flare);
- software surfaces with blits (alpha, color mod, blend) (flare);
- triangle lists, render targets, per-vertex colors, masks (snkrx);
- text with metrics, rotation and scale (snkrx, flare);
- sound pitch, per-instance volume, length (snkrx); scancodes (flare).

**E5. env-ray: the raylib parts still missing.** Image pixels
(`ray.image_colors`), wave samples, 3D (camera, model, mesh), font
metrics, push/pop of a matrix. Frees ~360 lines of the games and ~70 of
ray-lessmilk.

**E6. env-pico.** Pixels of a layer (pico-slides); move to Atmos what
needs no C: colors, `pico.equal`, validation (~500 lines with E1 and
E2). The rest waits for L5.

**E7. Small ones.** env-uv: errors built in Atmos (~16 lines) and
`uv.now()` updating its own time; buffers only after measuring the cost
per read. env-web: base64 in Atmos (19 lines), the table walk of
`web.new` (~40); the Asyncify clock is not recommended (larger wasm).
env-iup: value conversions and attribute loops (~80 lines).

## 4. Alternatives for the apps

For each app: what can be done now, what waits, and a recommendation.

| App | A. Now, with nothing new | B. After lang or env work | C. Keep in C | Recommended |
|---|---|---|---|---|
| ray-lessmilk | port RNG, JS number text, wrapAngle, MAX_VALUE, StopSound (~150) | text and matrix after E5 (~70); transform after L4 (~110) | | A now |
| sdl-tux | port the RNG with masks (~80) | drawing bridge after E4 batched draw (~800) | the two `double` computations (decided, #44) | A now, B after E4 |
| sdl-snkrx | drop val.h for `$x:number`, file read/write by `io` (~60) | shapes, transform, text after E4; `open_url` after L1 | Box2D binding, as its own module | A now, B after E4 |
| sdl-flare | experiment: `geom.h` (94 lines) under L4a or L4b, compare traces | collision, A*, map after L4; blits and minimap after E4 | | the experiment first: it decides L4 |
| doom | cast table as Atmos data; save descriptions by `io` | callback stubs after L6 | engine, oracle `c/main.c`, test platform | A now; B only if L6 goes ahead |
| pico-frescogo | | date and mkdir after L1 (~10) | serial port: a binding, as a reusable module | B after L1 |
| pico-slides | | PDF in Atmos after pixels (E6) and a zlib binding | `tools/png2pdf.c` as a separate tool | C: keep the tool |
| env-ray games | transmission by string operations (the original's quirk emulated) | koala after L1; lmr, wave, retro after E5; launcher after L1 | raylife (250k cells per frame) | B as the env grows; raylife as a benchmark |
| env-iup apps, Rocks | already no C | | | nothing to do |
| sdl-pingus | bitmap fonts in Atmos (~118), glyphs by `sdl.draw_ex` | images, ground, minimap after E4 pixels (~330) | | A now, B after E4 |
| pico-1oom | | `mkdir` after L1 (`os.mkdir`, branch `os-more`); `access` needs an `os.exists`; the seed needs a sub-second clock (`os.now`) | test oracles in `tst/c` (by design) | B after L1; the 1993 graphical UI (~24.7k lines of the original) is planned over pico, not started |

## 5. Proposed order

1. **Now, no design needed:** column A above (lessmilk, tux RNG, snkrx
   val.h and io, doom tables, env-web base64, env-uv errors). Each port
   keeps its gate: outputs identical, plain and ASAN.
2. **L1 and L2** (`os` additions, clock unit): one branch by atmos-libs,
   port impact measured by atmos-lang, merge by the author.
3. **E1 and E2** (shared key table and test scripts): a design by
   atmos-envs, piloted in one env.
4. **E4** (env-sdl drawing API): the largest payoff; one question at a
   time, starting with pixels and the batched draw.
5. **L3 and L4** (int32, float32): the flare experiment decides the form.
6. **L5 and L6** (binding generator, functions callable from C): the
   largest design; discussed last, with env-pico as the pilot for L5.

## 6. Questions for the author

To be asked one at a time, each with its recommendation, when he wants:

1. Start column A now in the five ports? (recommended: yes)
2. L1: which functions enter `os`, and their names? (recommended: `date`,
   `now`, `mkdir`, `dir`, `execute`)
3. E1/E2: one shared Atmos module for keys and one for test scripts, in
   lang or in each env? (recommended: in lang, as standard modules)
4. E4: does env-sdl grow a richer drawing API, or do the ports keep
   their C engines? (recommended: grow, starting with pixels and batch)
5. L4: `math.f32` in a 64-bit build, or `ATMOS_REAL=float` per port?
   (recommended: decide after the flare experiment)
6. L5/L6: a generator tool first, or language forms? (recommended: the
   tool first)
