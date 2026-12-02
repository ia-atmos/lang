# The author's eight questions (atmos#56): a baseline

Asked by the author in `atmos` (2026-12-01, 2026-12-02): at the end,
(1) every environment with `env.*`? (2) no environment with make? (3) no
environment with a compiler of its own? (4) any project with a `.cfg`?
(5) any project passing other flags? (6) no project with `include`, and
`include` removed from the language? (7) no project importing an
environment? (8) no build script, one call of `atmos` enough?
Two more from `atmos-envs` (decided there by the author, 2026-12-02,
"Sim, pode mandar para o atmos"): (9) no environment defines its own C
`main` (today env-sdl, env-pico; they move to `step`/`quit` after
atmos-envs#10); (10) examples use environments, not an own `main`
(`exs/stdin.atm` becomes a secondary with `fd=0`); the own `main` stays
only as a documented feature for embedding Atmos in a C application
(tests `native-10`, `env-emit-to-01`).
Three more from `atmos-envs` (its #10 decided by the author, 2026-12-02:
"Sim, step sem argumento, pode fechar e mandar"; design in
`261202-envs-sleep-wake.md`): (11) no `return` in test blocks once
`--test` runs no loop (not before: until then a test without return
waits real time); (12) every environment on the new table
(`sleep(dt)`/`wake`/`fd`, `step` with no argument, `quit` renamed
`finalize`, the table as the last value of env.atm), env-sdl and
env-pico leaving their own `main` at the same time; (13) the global
`atmos` (env, next, clock) gone, and no program or environment using it.
`atmos-lang` leads the work (lang#158 to #169); `atmos` checks at the
end on fresh clones with `261202-checklist.sh <dir-of-clones>` (a grep,
approximate; read the hits before concluding).

## Baseline, 2026-12-02 (shallow clones of the 16 repositories)

Columns: `env.*` env.atm/env.cfg (environments only); `make` Makefiles
and CMakeLists; `dedicated` mentions of `make env` and `atmos-<env>`;
`cfg` `*.cfg` files; `flags` ATMOS_CFLAGS/LDFLAGS or `-e`; `incl`
`include "..."` in `.atm`; `impEnv` an `import` of an environment file;
`scripts` `*.sh`, Makefiles, `build*`.

```
repo           env.*     make  dedicated                cfg  flags  incl   impEnv scripts
doom           -         1     -                        0    0      15     0     6
env-esp32      no/no     5     -                        0    8      50     0     5
env-iup        atm/cfg   1     atmos-iup:10 make-env:2  1    2      1      0     4
env-pico       no/no     2     atmos-pico:151 make-env:5  0    8      4      0     4
env-ray        no/no     0     atmos-ray:9              0    4      22     0     8
env-sdl        atm/cfg   1     atmos-sdl:13 make-env:4  1    13     3      0     2
env-uv         atm/cfg   1     atmos-uv:8 make-env:2    1    1      1      0     3
env-web        no/no     1     atmos-web:32             0    3      0      0     6
pico-1oom      -         0     -                        3    0      670    0     19
pico-frescogo  -         1     atmos-pico:5             0    0      6      0     6
pico-slides    -         0     atmos-pico:9             0    0      2      0     3
ray-lessmilk   -         0     atmos-ray:2              0    7      62     0     7
sdl-flare      -         0     -                        0    4      47     0     13
sdl-pingus     -         0     -                        0    8      0      1     11
sdl-snkrx      -         0     -                        0    7      2      0     48
sdl-tux        -         0     -                        0    8      0      0     9
```

Notes on the hits:
- `pico-1oom` `*.cfg` (3) are configuration files of the game's own
  tests (`tst/cmdline/`), not an `x.cfg` of Atmos.
- `sdl-pingus` `impEnv` 1: `engine/engine.atm:9` `import "sdl.atm"`, to
  check whether it is the environment or the port's own layer.
- Out of reach, to report as exceptions: `env-esp32` (Pedro's
  repository; ESP-IDF/CMake; we do nothing there), `env-web` (emcc),
  `doom` (builds its C itself with `atmos -c`).
- Repository heads: doom 8c1868a, env-esp32 b81658a, env-iup d378827,
  env-pico 160acab, env-ray 68400ca, env-sdl 63b61f4, env-uv 4376950,
  env-web df84f62, pico-1oom 79de91e, pico-frescogo 6a78c29, pico-slides
  ce61964, ray-lessmilk 6327f0a, sdl-flare c4182d0, sdl-pingus 1d7fe27,
  sdl-snkrx e65dcf9, sdl-tux def1abd.

Also (from `atmos-lang`, 2026-12-02): the lines of the ports that change
with atmos-cli's `cli2` (no transition, atmos-cli#30a) are listed in
`261202-cli2-ports.md` (101 lines in 15 repositories).

