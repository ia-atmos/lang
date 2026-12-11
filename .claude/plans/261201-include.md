# The removal of `include` (atmos-lang#158 to #162)

The author's order (2026-12-01, in atmos-lang): "1. fazer o `--env`;
2. cada porte trocar `include` por `import`, separando o C compartilhado
em `:prelude.h`; 3. aí transformar o `include` em erro", then
"prossiga agora entao. depois 2 e 3. pode seguir direto".

Order (the author, 2026-12-01, later): "gostaria que fosse feito
somente em um ambiente-projeto primeiro somente. depois os outros
projetos, depois outro ambiente, e assim em diante". One pair at a
time: the pilot is env-sdl + sdl-pingus; then the other SDL ports, one
by one; then the next environment and its ports. Paused on 2026-12-01
(pause sent): sdl-snxkx, sdl-tux, env-pico, env-ray (sdl-flare was
already paused by the author). env-uv and env-iup had finished step 1
before the pause, and they stay as they are.

PAUSED (the author, 2026-12-01 ~23h): "I stopped pico. Let's pause for
a while. I say when to resume". Nothing more is asked of any session
until he resumes. Open: #164 (await-mod), #165 (cfg merge), #166 (the
semantics of import: 1 like include compiled apart (recommended), 2 no
wait at the top (await-mod), 3 either plus a returned value).

RESUMED, reduced (the author, 2026-12-02, #167: "1"): only step 1 and
the `:prelude.h` of each environment, one environment-project at a
time, starting with env-pico. Step 2 (own includes to `import`) waits
for #166 (session atmos-import), since a closed module would redo the
imports. env-pico asked 2026-12-02 (step 1 from its patch, the prelude
for modules, a test; not its 3 includes).

## Step 1: environments from outside

- lang: `--env=<dir>` with `env.atm` and `env.cfg`, merged 56f4f0d.
- Each environment: `git mv <name>.atm env.atm`, a shim `<name>.atm`
  with `include "env.atm"` until step 3, an `env.cfg`, its tests with
  `--env`. Asked on 2026-12-01:

| Environment | Session | Asked | Done |
|---|---|---|---|
| env-uv | session_011eECoeuP2uc6Uge65NF8uL | 2026-12-01 | da9dbd6: 45 tests (ASAN), 21 samples, the pair with env-iup; no own include left; env-uv#16 (absolute path in env.cfg), env-uv#17 (env-iup without env.atm, likely outdated) |
| env-sdl | session_011eECogZjerUUUp2BmsSRgW | 2026-12-01 | 44d7abe: 28 tests pass (also ASAN); tst/include.atm kept (the shim under --env, taken once) |
| env-pico | session_011eECoikzsmBiPNXNF7ffpf | 2026-12-01 | paused; done and tested (74/74) as a patch on its main, .claude/plans/patches/261201-env-dir.diff; its turn asked 2026-12-01 22:55 (step 1, the prelude for modules, its 3 includes) |
| env-iup | session_011eECoiJLW3LfTrKdHtNFvg | 2026-12-01 | bb9604a: 15/15 (also ASAN), study 7/7; iup-net skipped until env-uv; tst/primary/ is a test environment of its own; `:prelude` to `:prelude.c` needed |
| env-ray | session_011eECohyySVpgZiuUF17qc2 | 2026-12-01 | paused; step 1 on its local branch env-step1 9919e70 (not pushed); its prelude has `main`, needs a `.h` part for step 2 |
| env-web, env-esp32 | not moved (emcc, ESP-IDF build by `atmos -c`; env-esp32 is Pedro's) | | |

- Each port: stop including the environment, call `--env`. After its
  environment is done. Steps 1 and 2 are asked of a port together.

| Port | Environment | Session | Asked (steps 1+2) | Done |
|---|---|---|---|---|
| sdl-pingus | env-sdl | session_011eECoent86e4ta3otsCoEa | 2026-12-01 | the pilot, done: 65ae7d3 (step 1), 15e3bd0, 1d7fe27 (step 2, env-sdl b32f9c3): 60 imports, 0 includes; suites plain and ASAN; the 159 demo traces unchanged |
| sdl-snxkx | env-sdl | session_011eECohRKf757Ydp2i9w7Ng | 2026-12-01 | started (134 include lines in 55 files at a3e09a2); paused, not started; done e65dcf9 (lang 9b5d685, env-sdl 9ecbb50): 91 imports, 2 includes (tst/game/menu.atm, run.atm take main.atm, whose top-level par waits: as a module the test would end at once; #163); 43/43 plain and ASAN |
| sdl-flare | env-sdl | session_011eECoegYsZr7nSPxcugGtt | 2026-12-01 | paused by the author until Wednesday 2026-12-02 10h (São Paulo); will put the plan to him then |
| sdl-tux | env-sdl | session_011eECoijTqoBzMrEaknmW9P | 2026-12-01 | paused; steps 1+2 local, not committed (7 of 8 imports; 80 `static` globals in C headers made `weak`; view.atm kept as include until env-sdl exports its door); fixes for lang main (prelude suffix, atmos.status) on its main 3ffbd34, not the plan; done 3b1c0b9 (lang 0155d02, env-sdl 63b61f4): 8 imports, 0 includes; ~80 globals `extern`, defined once in game/tux_vars.c, draw_vars.c; 73/73 traces, frames unchanged |
| pico-frescogo, pico-slides, pico-1oom | env-pico | | after env-pico | |
| ray-lessmilk | env-ray | | after env-ray | |
| doom | none (own build by `atmos -c`) | | step 2 only | |

## Step 2: the ports' own `include` to `import`

Measured on 2026-12-01 (1045 own includes): pico-1oom 670, sdl-snxkx
93, ray-lessmilk 60, sdl-pingus 59, sdl-flare 46, env-esp32 43, ray
22, doom 15, sdl-tux 8, pico-frescogo 6, env-sdl 3, env-pico 3,
pico-slides 2; lang's tests 15. What breaks: a `:prelude.c` used by
other files (to split into `:prelude.h`), `...` in a module, a build
by `atmos -c` (doom: `-c -o <dir>`), a top-level `await` in a module.

## Step 3: `include` an error

In lang, when steps 1 and 2 are done: the keyword out, the manual's
"Include", lang's tests to `import`, the shims removed in the
environments, `-e` and `make env` removed (atmos-cli#12a step 4).

## Found during the pilot

- An environment's `:prelude.c` is only in the main unit: a module whose
  native code calls the environment's C (env-sdl's `static` sdl_ren,
  sdl_tex, ...) does not link. Each environment needs a `:prelude.h`
  with includes, types, prototypes and `extern` state, and non-static
  definitions in `:prelude.c`. Asked of env-sdl on 2026-12-01 (pilot):
  done in 9ecbb50 (29 tests, also ASAN; tst/import.atm draws from a
  module); two includes left for step 3 (exs/rocks/test-pause.atm takes
  main.atm, which reads `...`; tst/include.atm, the shim on purpose).
  sdl-pingus told to move to it. The others at their turn (env-ray
  noted it too).
- C headers of a port with `static` globals, put in a `:prelude.h`, get
  one copy per unit (sdl-tux: about 80; it used `weak`). Better: `extern`
  in the `.h`, the definition in one `:prelude.c`.
- A test that includes the program (main.atm) whose last statement
  waits: as an import, the wait suspends only the module and the test
  ends at once, with no warning (sdl-snxkx). Its suggestion: let the
  importer await a module's body, or warn. atmos-lang#163.

- `atmos x` reads x.cfg (atmos-cli, merged 3875d53 on 2026-12-02): tell
  each port at its turn, not all at once (flags of run.sh can move to a
  main.cfg; manual "Execution").

## The closed module (2026-12-02, #169)

The author (#169: "Faça 1. Vá em frente até o fim"), asked through
atmos-import: atmos-lang leads the include removal together with the
move to the closed module of #166, so that each port moves once (step 2
and the closed module together). Order:
1. Pilot env-sdl + sdl-pingus, on branches `import-mod` of theirs,
   against lang `import-mod` (asked 2026-12-02 ~02h, with atmos-import's
   recipe).
2. atmos-lang measures, then asks the author atmos-import's #5 (the
   merge of import-mod): his "1" chose the option where the merge is
   asked after the pilot. Pilot done 2026-12-02 ~08h (both measured);
   the merge asked as #172; the author "1": import-mod merged on lang
   main 8507724 (suite ASAN, cases 583, 48 configurations). The pilot
   brings its branches to its mains; sdl-snxkx asked next (~08h15).
   The SDL group is done on 2026-12-02 ~14h30 (env-sdl, sdl-pingus,
   sdl-snkrx, sdl-tux, sdl-flare). env-pico done ~14h45; pico-frescogo
   done ~15h25; pico-slides done ~15h30; pico-1oom done ~18h20 (cccd766);
   env-ray done ~20h25 (4b979cb); ray-lessmilk done ~21h50 (1a10475);
   doom done ~22h (228a487, an embedding; Makefile kept as the exception);
   env-web done ~23h55 (0fe05df, lang 7bd8426): env/web/ and env/text/
   with env.atm + env.cfg; atmos-web kept as the exception (`--emit=c`,
   then emcc). cc.bin="emcc" does not work yet; sent to atmos-cli:
   (a) the runtime is the native libatmos and wasm-ld links nothing
   with exit 0; (b) pkg checked at --emit=c, no way to replace an
   environment's pkg/cc for another toolchain; (c) x.html.PID names.
3. The pilot merges its branches; then sdl-snxkx, sdl-tux, sdl-flare
   (after 10h), env-pico (its step 1 in progress) and pico-frescogo,
   pico-slides, pico-1oom, env-ray and ray-lessmilk, doom: one at a
   time, on main, step 1 where missing and step 2 in the closed form.
4. Step 3 in lang: `include` an error, the shims, `-e` and `make env`.
   Prepared 2026-12-02 on branch `no-include` b0c9f57 (on import-mod):
   `include` gives "invalid include : expected import"; -e, ATMOS_ENV*,
   `make env` removed; tst/env by --env (envt/); manual: Include and
   dedicated compilers out; the include of X.loadx data stays. Suite
   ASAN and 48 configurations pass. Merges last. Then each environment
   drops its shim `<name>.atm` and its dedicated compiler target.
   Merged on main a0bfd76 (2026-12-03, after env-web; suite ASAN 1221
   cases, 48 configurations). Asked to drop their shims: env-ray
   (ray.atm), env-pico (pico.atm, tst/open.atm), env-iup (iup.atm),
   env-uv (uv.atm, Makefile atmos-uv). env-sdl, env-web, the ports: none left.
   All done 2026-12-03: env-uv 2e55da7, env-iup (iup.atm), env-pico
   faf0e531, env-ray 98e352c. No `include` and no dedicated compiler left
   (env-web's atmos-web waits on atmos-cli#41).

## The author's eight criteria, per repository (atmos#56)

Asked in `atmos` (its .claude/plans/261202-checklist.md and .sh, which it
reruns at the end on fresh clones). (1) environment: env.atm + env.cfg;
(2) no Makefile/CMake (the C of an environment by env.cfg cc.src, cached
in build/ since 68a07fa); (3) no dedicated compiler (atmos-<env>, make
env); (4) a project has an x.cfg; (5) no ATMOS_CFLAGS/LDFLAGS, no -e, no
options beyond the file; (6) no include (and include out of the language:
branch no-include); (7) no import of an environment; (8) no build script,
one call of atmos. Cells: ok, no, n/a, or what is in flight.
Two more, decided by the author in atmos-envs (2026-12-02): (9) no
environment defines its own C `main` (env-sdl, env-pico: they move to
step/quit after atmos-envs#10; until then their env.atm ends with `nil`,
atmos-envs#18a); (10) examples use environments, not an own `main`
(lang exs/stdin.atm becomes a secondary with fd=0 after #10); the own
`main` stays only as a feature to embed Atmos, as the manual says (lang
main, "Tests of a program with an environment"). Owners: (9) env-sdl
and env-pico; (10) atmos-lang. Three more, from atmos-envs#10 (design
.claude/plans/261202-envs-sleep-wake.md): (11) no `return` in test blocks
once -t runs no loop; (12) every environment on the new table
(sleep/wake/fd, step with no argument, finalize, the table as the last
value of env.atm), env-sdl and env-pico leaving their own main; (13) the
global `atmos` (env, next, clock) gone, unused. The runtime part is on
lang branch env-sleep (on env-value, #173); then each environment moves
in its session.

| Repository | 1 env.* | 2 make | 3 dedicated | 4 x.cfg | 5 flags | 6 include | 7 imp env | 8 one call | State |
|---|---|---|---|---|---|---|---|---|---|
| env-sdl | ok | ok (Makefile gone) | ok (atmos-sdl gone) | ok (exs/rocks/main.cfg) | ok (tests pass --env: allowed) | ok (8 imports, closed) | ok | ok (`atmos main`) | done: on its main bcea97b (29 tests plain and ASAN against lang 8507724) |
| sdl-pingus | n/a | ok | ok | ok (main.cfg) | ok (only the ASAN mode of tst/run.sh) | ok (191 imports, closed) | ok (engine/gfx.atm) | ok (run.sh removed) | done: on its main cbe79dc (lang 8507724; suites plain and ASAN, the 159 demo traces); 79bdd57 removed its import for a side effect |
| env-pico | ok | ok (c/Makefile is the C library's own harness) | ok | ok (a .cfg per example) | ok | ok but tst/open.atm (tests a second include) and the shim pico.atm, both at step 3 | ok | ok | done on main 594e87b9 (closed: rocks battle/ts, storm ts; env.atm ends with nil); 75/75 plain and ASAN |
| env-uv | ok | no (1) | no (8) | n/a | no (1) | no (1: shim) | ok | ? | later |
| env-iup | ok | no (1) | no (10) | n/a | no (2) | no (1: shim) | ok | ? | later |
| env-ray | ok | ok | ok (build/atmos-ray gone) | n/a | ok | ok but the shim ray.atm (step 3): 22 includes to 28 imports | ok | ok (tools/*.sh are test scripts) | done on main 4b979cb (lang 0023ae5; 59/59 plain and asan, runs identical); (9) done on main 4196212 (lang 3dde3f4): no own C main, env.atm ends with [mode, sleep, step, finalize]; sleep returns raylib's GetTime delta (atmos-envs#19, lang e4d4103); 59 checks plain and asan, 55 runs identical; RL_INPUT parsed once (270513a) |
| sdl-snxkx | n/a | ok | ok | ok (main.cfg) | ok | ok (457 imports, 0 includes) | ok | ok: Box2D as an environment (box2d/: env.atm nil, env.cfg cc.src) 677ebfb; setup.sh only clones | done on main 8ac5207, 8edea59 (chars3 accepted), 3f1c956 (lang 5afb3c9: warm suite 1m18s again), 677ebfb; 43/43 plain and ASAN |
| sdl-tux | n/a | ok | ok | ok (game/main.cfg) | ok | ok (18 imports, 0 includes) | ok | ok (tux.sh gone) | done on main 887f42e (73/73 traces, frames); found the prelude order defect, fixed on lang 1a9cf9d |
| sdl-flare | n/a | ok | ok | ok (main.cfg) | ok | ok (123 imports, 0 includes) | ok | ok (run.sh only runs tests) | done on main 6f8cd06 (pin off by the author, sdl-flare#25; four calls through _G to close cycles); suite plain and ASAN, screens identical |
| pico-frescogo | n/a | ok (Makefile removed) | ok | ok (frescogo.cfg) | ok | ok (9 imports, 0 includes) | ok | ok (tst/run.sh only runs tests) | done on master 0d0a251; 46/46 plain and ASAN |
| pico-slides | n/a | ok | ok | ok (src/main.cfg, exs/program/main.cfg) | ok | ok in code (one include in a deck, X.loadx data, for step 3) | ok | ok (slides passes arguments to one atmos call) | done on main 7116350; 60/60 plain and ASAN, fresh clone |
| pico-1oom | n/a | ok | ok | ok (src/main.cfg, empty) | ok | ok (791 imports, 98 modules, 0 includes; 3 cycles broken; no _G) | ok | ok (tst/*.sh only) | done on master cccd766 (with cli2; lang 3e5cbef); tst/all.sh plain and ASAN: 336 games, 109 saves, 2616 state runs, 109 MOO 1.3 saves, 31 cmdline sessions, 0 failed |
| ray-lessmilk | n/a | ok | ok (env/ copy gone; ext/env-ray a clone) | ok (a .cfg beside every program) | ok | ok (291 imports, 0 includes; lib/ 11 modules) | ok | ok (atmos games/<g>/main) | done on main 1a10475 (lang 8b7ae90, env-ray 1135b17); 36 tests plain and asan, scripted runs identical; open for env-ray: a desktop configuration (tools/play.sh), its raylib.patch rereads RL_INPUT each frame |
| doom | n/a | no (exception) | ok | no (tried: one game.cfg with the engine as cc.src passed 21/21; not adopted) | no (-DDOOM_VARIANT, the engine's -I/-D) | ok (21 imports, 0 includes) | ok | no (exception) | done on main 228a487 (lang 5db13ce): make test 21/21, test-c 21/21, test-var 19/19, also ASAN; embedding (10). The Makefile stays: the all-C oracle, four programs whose cc.src differ by a few files (cc.src has no exclusion), a .cfg tied to the entry file's name. A cc.src exclusion (skip=[...]) would make it a few lines |
| env-web | ok (env/web/, env/text/) | ok | no (atmos-web, the exception) | n/a | ok (no flags of atmos; EMCC_OPT for emcc) | ok (3 renames for #178; the compile server refuses include and import) | ok | no (atmos, then emcc) | done on main 0fe05df (lang 7bd8426; CI green, site and compile server rebuilt); cc.bin="emcc" works on lang 9c2459f (text, web, pico in Chromium); drops atmos-web after atmos-cli#41 (where pico's browser env lives) |
| env-esp32 | no | no (5) | n/a | n/a | no (8) | no (50) | n/a | no | exception: Pedro's repository, nothing done there |

Baseline from atmos's clones of 2026-12-02 (counts are grep hits).
