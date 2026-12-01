# The removal of `include` (atmos-lang#158 to #162)

The author's order (2026-12-01, in atmos-lang): "1. fazer o `--env`;
2. cada porte trocar `include` por `import`, separando o C compartilhado
em `:prelude.h`; 3. aí transformar o `include` em erro", then
"prossiga agora entao. depois 2 e 3. pode seguir direto".

## Step 1: environments from outside

- lang: `--env=<dir>` with `env.atm` and `env.cfg`, merged 56f4f0d.
- Each environment: `git mv <name>.atm env.atm`, a shim `<name>.atm`
  with `include "env.atm"` until step 3, an `env.cfg`, its tests with
  `--env`. Asked on 2026-12-01:

| Environment | Session | Asked | Done |
|---|---|---|---|
| env-uv | session_011eECoeuP2uc6Uge65NF8uL | 2026-12-01 | |
| env-sdl | session_011eECogZjerUUUp2BmsSRgW | 2026-12-01 | 44d7abe: 28 tests pass (also ASAN); tst/include.atm kept (the shim under --env, taken once) |
| env-pico | session_011eECoikzsmBiPNXNF7ffpf | 2026-12-01 | |
| env-iup | session_011eECoiJLW3LfTrKdHtNFvg | 2026-12-01 | bb9604a: 15/15 (also ASAN), study 7/7; iup-net skipped until env-uv; tst/primary/ is a test environment of its own; `:prelude` to `:prelude.c` needed |
| env-ray | session_011eECohyySVpgZiuUF17qc2 | 2026-12-01 | |
| env-web, env-esp32 | not moved (emcc, ESP-IDF build by `atmos -c`; env-esp32 is Pedro's) | | |

- Each port: stop including the environment, call `--env`. After its
  environment is done. Steps 1 and 2 are asked of a port together.

| Port | Environment | Session | Asked (steps 1+2) | Done |
|---|---|---|---|---|
| sdl-pingus | env-sdl | session_011eECoent86e4ta3otsCoEa | 2026-12-01 | |
| sdl-snxkx | env-sdl | session_011eECohRKf757Ydp2i9w7Ng | 2026-12-01 | started (134 include lines in 55 files at a3e09a2) |
| sdl-flare | env-sdl | session_011eECoegYsZr7nSPxcugGtt | 2026-12-01 | paused by the author until Wednesday 2026-12-02 10h (São Paulo); will put the plan to him then |
| sdl-tux | env-sdl | session_011eECoijTqoBzMrEaknmW9P | 2026-12-01 | |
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
