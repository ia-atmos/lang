# TODO of the session `atmos-cli`

The command line of Atmos: the program `atmos`, its options, how it is
configured, built, installed, and told which environment to use. The
material is `261120-cli.md`. The implementation goes to the branch
`cli`; this file and the plans go straight to `main`.

Last update: 2026-12-02.

## Index of items

| # | Item | State |
|---|------|-------|
| #1 | What the author has in mind for the command line | Answered 2026-11-21: "Não quero -x, quero --xyz" (long options instead of short ones) |
| #2 | The names of the long options | Deferred by the author (2026-11-25) until separate compilation. Settled in `atmos-cc` on 2026-11-26 (`import`, one C unit per module; seen on branch `cc`, `3755ef5`: `-c -o <dir>` writes one C file per module, `-c` alone is an error for a program with modules). Asked again 2026-11-26; the author: "Ack. Vamos decidir depois" (still open, his to bring back); recommended: `--emit-c` to the standard output, `--emit-c --out=<dir>` for the files, `--out=<exe>` to build, `--test`, `--env` |
| #4 | Why `--emit-c` and not `--c`; who uses `-c` today | Answered 2026-11-21: two ports, `doom/Makefile` (lines 63, 79) and `env-esp32/esp32/main/CMakeLists.txt` (line 62), both to build the C themselves; none of the other 14 repositories of `ia-atmos` nor the tests of `lang` |
| #3 | What becomes of `-c`, `-o`, `-t`, `-e` | Decided by the author (2026-11-25): "remove all short aliases". Done on `cli` (`d0d9a99`) |
| #5 | The order of the migration of the ports to the long options | Decided by the author (2026-11-26): "remover as curtas": one merge, no period with both forms; the ports move at the merge. Suite on `cli` after the removal and the merge of `main`: lex 33, ast 96, cases 519, golden 443, env 1, cli 26, with ASAN |
| #6 | When to merge `cli`: now, with the names of the branch, or after `#2` | Decided by the author (2026-11-26): "#6a" (he first typed "#6b", interrupted it, and sent "#6a"): after `#2`. The branch waits, kept over `main`; the ports move once, at the merge |
| #7 | The pair `x.atm` + `x.env`, and how `--env` finds it | Proposed 2026-12-01 (`261201-cli-env.md`, through `atmos#50`, for Wednesday 2026-12-02 with `lang#153`). Decided by the author in `atmos` the same day (`atmos#52`): an environment is a directory given as `--env=A/` with the pair inside, loaded only from outside (never included nor imported). The names inside `A/`: he answered "#7c" (the name of the directory), then, after `#14`, decided: "acho entao que #7b é melhor: `env-sdl/env.{atm,cfg}`": fixed names `env.atm` and `env.cfg` |
| #14 | The repositories are `env-sdl` and the files `sdl.atm`: which gives way | Withdrawn 2026-12-01: `#7` ended as fixed names. His question "para erros, nao vem o nome do dir tb?": yes, an error names the file by the path given (` v  ../env-x/env.atm:2 (throw)`, run here) |
| #15 | `atmos x` reads `x.atm` and, if present, `x.cfg` (his suggestion of 2026-12-01 in `atmos`, `atmos#54`) | Asked 2026-12-01 (`261201-cli-env.md`, section 4); recommended: the format of `env.cfg` plus `env`; one-off choices stay on the command line; lists accumulate (env.cfg, x.cfg, variables), `atm` of an env.cfg is a requirement, `atm` of x.cfg a default a variable overrides. **Decided by the author (2026-12-01): "A"**. Implemented on branch `cfg` (`210d578`, tests `09f8d99`, manual `bae169a`), over `main` `f48c324`; not merged. Measured by `atmos-lang` (2026-12-01): merges cleanly with `main` `45a3e7c`; suite with ASAN and 48 configurations pass; `sdl-pingus` 40 ok with `cfg`, with ASAN, and built from a `main.cfg` alone (same level traces). Waits for his approval |
| #16 | The merge of `cfg` into `main` | Decided by the author (2026-12-02): "#16a, mas confirme la se é o momento certo": merge now, after `atmos-lang` confirms the timing; `atmos-lang` confirmed the moment and merged it: `main` `3875d53` (suite with ASAN, 48 configurations); the ports are told one at a time, with the include work |
| #17 | `--env=clock` (atmos-envs#17d) | Merged by atmos-lang with the author's approval (#168): main 0696039 (runtime, env-clock-rt), 80f2dc0 (env-clock). The test `--env=clock --env=sec/` is on branch `env-clock-test` (75b867b); it fails on a runtime bug, reported to atmos-lang: after the program ends, the steps of the later environments still run in the same round (dead pinned table). Merge of the test after the fix |
| #18 | Merge of `env-clock-test` (the tests of #17) | Decided by the author (2026-12-02): "Sim" (#18a). Runtime fix on main c6555fe; branch ba79a2d measured by atmos-lang (ASAN suite, 5 runs of tst/env, 48 configurations); merged by atmos-lang: main 369d56a |
| #19 | `--cfg=<file>` in place of the variables (the author's proposal in sdl-pingus, 2026-12-02, "sim, leve para atmos-lang"; atmos-lang#171) | Design confirmed by the author (2026-12-02, "#19a"). Implemented on branch `cfg-opt` (0317551..cce9876): repeatable, after x.cfg; a name with no `/` is `etc/cfg/<name>.cfg` (`--cfg=asan`); new fields `cc.bin`, `atm.asan`; a --cfg overrides x.cfg, against an environment it is an error (decided by the author in atmos-lang#171: "yes", checked); the variables still work (transition, removed with the ports); lang's tst/run.sh uses `--cfg=asan`, the NAME.env of 8 cases became NAME.cfg. Suite passes. Waits for atmos-lang's measurement, then the author's approval of the merge |
| #20 | Where each thing goes: .cfg or argument | Decided by the author (2026-12-02): .cfg holds what the project almost never changes, even for tests; arguments, what changes during development; both only where both make sense; no inline cfg. Division approved ("Sim"): args --test, --out, --emit-c, --env (also env in x.cfg), --asan, --debug, --help, --version, --; .cfg only: build dir, atm numbers, cc/ld; -e and the ATMOS_* variables go (ATMOS_HOME, TMPDIR stay). So --cfg (#19) has no role: cfg-opt is not merged as is. Names: one by one (open) |
| #21 | Test blocks (`-t`) | Decided by the author (2026-12-02, "A"): argument `--test` only; no .cfg form (a .cfg would make the program never run normally) |
| #22 | Build without running (`-o <exe>`) | Decided by the author (2026-12-02): argument only, no .cfg form. Name open (recommended `--out=<exe>`) |
| #23 | Emit only the C (`-c`, `-c -o <dir>`) | Decided by the author (2026-12-02): argument only, no .cfg form. Name open (recommended `--emit-c`; the destination dir follows #22) |
| #24 | Environments | Decided by the author (2026-12-02, "A"): both, `env=[...]` in x.cfg (permanent) and the argument `--env=<dir>` (testing an environment, pairs, trying another); they add up, x.cfg first (#17c) |
| #25 | The directory of the C and objects of the modules (`--build <dir>`) | Decided by the author (2026-12-02, "A"): .cfg only (permanent; a cache), no argument; default `build/`. Field: `build="<dir>"` at the top of the .cfg ("#25a"; it holds the C, the objects and the executable, not only cc's) |
| #26 | float, integer, clock, pin (`ATMOS_*` and `atm=[...]`) | Decided by the author (2026-12-02, "A"): the four in .cfg only, no argument. To remember for the future (the author): `pin` as an argument too (checks on during development, off to measure) |
| #27 | C compiler, flags, linker (`ATMOS_CC/CFLAGS/LDFLAGS`, `cc`/`ld`) | Decided by the author (2026-12-02, "A"): .cfg only (`cc.bin`, `cc.flags`, `ld`...), no generic argument; the per-run cases get their own (`--debug`, `--asan`); replaces atmos-cc's `--cc-*`/`--ld-*` idea |
| #28 | The address sanitizer (`ATMOS_ASAN`) | Decided by the author (2026-12-02, "A, mas vamos rever os nomes"): argument only, no .cfg form; name `--asan` for now, all names reviewed later |
| #29 | No optimization and debug symbols (`ATMOS_CFLAGS="-O0 -g"`) | Decided by the author (2026-12-02, "A, mas vamos rever o nome"): argument only (`-O0 -g` after every .cfg flag), no .cfg form; name `--debug` for now, reviewed later |
| #30 | What goes, and when | Decided by the author (2026-12-02, "A, mas vamos rever os que ficam"): `-e` and ATMOS_FLOAT/INTEGER/CLOCK/PIN/CC/CFLAGS/LDFLAGS/ASAN go in the same merge as the new arguments, no transition, the ports with it; ATMOS_HOME and TMPDIR to review (#31) |
| #31 | ATMOS_HOME and TMPDIR | Decided by the author (2026-12-02, "a"): ATMOS_HOME goes, no replacement (the runtime is found beside `atmos`, or where it was built; a .cfg would hold a path of one machine); TMPDIR goes: a program that runs at once is built in `build/` of the current directory (#25), as the modules; a current directory that cannot be written is an error (the fallback to /tmp goes too) |
| #32 | Help, version, `--`, `--lex`/`--ast` | Decided by the author (2026-12-02): arguments only. Names: `--help`, `--version`, `--` decided (the common ones; no `-h`/`-V`); `--lex`/`--ast` open |
| #34 | Names of the stages: what the compiler stops at and where the result goes | Decided by the author (2026-12-02, "a"): one option, `--emit=<lex|ast|c|exe>[:<path>]`; with no path: lex, ast, c to the standard output, exe to `./<name of the program>`; `--emit=c:<dir>/` one .c per module. Replaces `--lex`, `--ast`, `-c`, `-o` (names of #22, #23, and lex/ast of #32). Running is the default (no `--emit`) |
| #35 | Names of how to build (#28 asan, #29 -O0 -g, pin) | Decided by the author (2026-12-02, "a"): one option, `--debug=<syms,asan,pin>` (a list; `syms` = -O0 -g; `asan` = the sanitizer, runtime -asan; `pin` = pin unchecked: no checks, same semantics, to isolate a problem). `atm.pin` stays in .cfg as well (on/unchecked/off; off only there). Replaces `--asan`/`--debug` of #28/#29 and updates #26 (pin also as an argument). `--debug` with no value is an error (the author, "#35c": say what to debug) |
| #36 | `--verbose`: show which phase the build is in (the author's request of 2026-11-23; handed over by atmos-cc) | Decided by the author (2026-12-02, "sim, formato de colunas"): argument only; one line per phase on stderr, in columns separated by ` : `, `atmos : <phase> : <what> : <time>`: read (files, imports), resolve, c (units), cc (compiled vs from build/, and each C command line), link, run |
| #37 | `atmos x` reads the binary `x` when both `x` and `x.atm` exist (found by pico-frescogo, relayed by atmos-lang 2026-12-02: "line 1 : invalid character") | To fold into the rework: with no extension, `x.atm` first (as #15a intends), `x` only if it has no `.atm` beside it. A fix of a bug, no new design |
| #38 | The new command line, implemented | Branch `cli2` (e3e6c00..72f2f4f) over main 0af9c2e: #20..#37 as decided; supersedes `cfg-opt` and `cli` (not to be merged). make test passes (lex 33, ast 99, cases 585, golden 443, env 1, cli 40, guide 14). Measured by atmos-lang (72f2f4f: make test, 48 configurations, sdl-pingus builds and runs); the port lines: .claude/plans/261202-cli2-ports.md (101 lines, 15 repositories). Waits for the author's approval of the merge |
| #39 | The merge of `cli2` and the ports | Decided by the author (2026-12-02, "a"). Merged by atmos-lang: main e92107e (Pin text of atmos-pin kept with the new names). Lines sent to the 11 ports already on --env; env-ray, ray-lessmilk, doom, env-web get theirs with their turn in the include plan (they pin lang). Branches cfg-opt and cli superseded, left in place |
| #40 | From env-web (cc.bin="emcc", via atmos-lang 2026-12-02) | Fixed on branch `cli-cc` (45056a0, 8120a0c), no new field: (a) with cc.bin, the runtime is compiled by it as objects in build/<hash>/rt (no archiver); (b) --emit=lex|ast|c runs no pkg-config; (c) --emit=exe links in place (emcc side files named after it). make test passes (cli 46). Then: C main of the program with cc.bin (weak main, a1085bd) and escapes in .cfg strings (4cc09da). Merged by atmos-lang on main 9c2459f (under its rule #95, as fixes), measured: make test, 48 configurations; env-web: text, web and pico with emcc in Chromium |
| #41 | How an environment builds with another toolchain (env-pico under emcc: SDL is -sUSE_SDL=2, not pkg-config) | Open, the author undecided (2026-12-03: "o pkg por si so ja nao e portavel ... ainda nao sei como resolver"). pkg-config, and in part flags and ld, describe one toolchain (the native one). Next step when he takes it up: survey what each environment needs per target (sdl, pico, ray, web, esp32) |
| #42 | A cfg shared by several programs in one directory (env-pico 2026-12-11, atmos#213: exs/birds has birds-01..11.atm, each with a one-line birds-NN.cfg `[ env=["../../"] ]`; the author moved the talk here, checked in env-pico) | Decided by the author (2026-12-11): `--cfg=<file>`, argument only ("estou inclinado a --cfg"; the #20 rule is about change, here the matter is sharing), and it replaces x.cfg ("b, substituir"). Given once; paths relative to its directory. Branch `cli-cfg` (a0550bb, over `env-replace`); cli tests 55 pass. Then: make test, atmos-lang measures, the author approves the merge; tell env-pico the commit |
| #43 | `--env` and the `env` of x.cfg: added (cfg first) or replaced | Decided by the author (2026-12-11, "A, substituir"): any `--env` replaces the `env` of x.cfg as a whole. Branch `env-replace` (14bf97b): the other fields of x.cfg still hold (confirmed by the author: "Só o env, o resto do cfg vale"); cli tests 51 pass; tst/env updated (2 lines relied on the addition); make test passes. Then: make test, atmos-lang measures, the author approves the merge |
| #8 | The format of `env.cfg` | Proposed; recommended: a table with the phases `pkg`, `cc` (`inc`, `src`, `flags`), `ld` (`lib`, `dir`, `flags`), `atm`; paths relative to the file. Approved by the author through `atmos-lang#159` (his "sim") and merged as `56f4f0d` (`atmos-lang#160`, his "prossiga"): `--env=<dir>` with `env.atm` and `env.cfg` on `main` |
| #9 | `--env` on the command line | Proposed; recommended: `--env=<dir>/`, repeatable, the first is the primary. Approved by the author through `atmos-lang#159` (his "sim") and merged as `56f4f0d` (`atmos-lang#160`, his "prossiga"): `--env=<dir>` with `env.atm` and `env.cfg` on `main` |
| #10 | What becomes of `make env`, `-e`, `ATMOS_CFLAGS`, `ATMOS_LDFLAGS` | Proposed; recommended: `make env` and the dedicated compilers removed, the two variables kept for the user's own flags. Approved by the author through `atmos-lang#159` (his "sim") and merged as `56f4f0d` (`atmos-lang#160`, his "prossiga"): `--env=<dir>` with `env.atm` and `env.cfg` on `main` |
| #11 | How a test runs | Closed by the author (2026-12-02, "pode fechar"): nothing new (`--test`); the test rule of the environments was decided in atmos-envs (#17e) |
| #12 | The migration of the environments | Closed by the author (2026-12-02, "pode fechar"): done through `--env`, one environment at a time; `make env` goes after the last |
| #13 | The simplest environment, for the pilot | Proposed; recommended: `env-uv` (1 library, no C of its own, 20 lines of Makefile, no display, no other repository calls it). **Decided by the author (2026-12-01): "A", `env-uv`** (env-sdl already moved, by `atmos-lang#159`). Found already done the same day by `env-uv` (`3915400` to `2dde039`, `atmos-lang#158`): `env.atm`, `env.cfg` = `[ pkg = ["libuv"] ]`, tests through `--env`; left there: the shim `uv.atm` and the target `atmos-uv` of its Makefile, for step 3 |

## Branch `cli`

Names by the session, deferred by the author (`#2`); no short forms,
decided by him (`#3`). Not merged.

- `--emit-c`, `--out`, `--test`, `--env`, with the value after `=` or
  as the next argument; `-c`, `-o`, `-t`, `-e` are unknown options.
- `--help` and `--version` on the standard output, status 0 (the
  version is `git describe` of the checkout); `--` ends the options.
- Errors say what is wrong before the usage: `unknown option '--xyz'`,
  `missing the value of '--out'`, `missing the input after '--'`.
- `tst/cli/run.sh` (`make test-cli`, in `make test`); manual
  ("Execution", tests) and README.
- Measured by `atmos-lang` (2026-11-25, `b65535b` against `1175264`):
  suite with ASAN and 48 configurations pass; `atmos -c` over 2197
  `.atm` files gives the same diagnostics and C as `main`;
  `sdl-pingus` (`run.sh` suite, `-t tst/bomber-test.atm`) and `env-sdl`
  (`make`, `tst/run.sh`) pass. `env-pico` and `env-uv` fail the same
  way on `main` (dependencies missing in the container); `env-ray`,
  `doom`, `env-esp32` not run. From a copy with no `.git`,
  `--version` prints `atmos unknown` (an install from a tarball would
  pass `VERSION=` to `make`).
- Not changed: `--emit-c` with `--out` still ignores `--out`; a lone
  `-` is still an unknown option (no standard input).

## Observed on 2026-11-20 (`main` at `5123f9a`)

Each option and each variable was run once. Facts, not items: one
becomes an item only if the author takes it up.

- `--help` and `--version` are unknown options: the usage, on the
  standard error, with status 1. So does `--`, `-` (the standard
  input), and `-o` with nothing after it, with no message of its own.
- `-c -o out f.atm` prints the C and ignores `-o` silently.
- Options after the input go to the program (`atmos f.atm -t` passes
  `-t`), as documented.
- A run of a one-line program takes 0.1 s, all of it the C compiler
  (`-c` alone takes 1 ms). The first run with `ATMOS_REAL=float` took
  5 s: it built `libatmos-f32.a` in the checkout.
- `ATMOS_HOME` pointing nowhere prints the error of `make`, then
  `runtime not found`, then `C compilation failed`.
- A copy of the executable alone, somewhere else, still works: it falls
  back to the checkout where it was built.
- An error in a native literal points at the `.atm` file; the lines of
  the generated C that follow point at `/tmp/atmos-XXXXXX/main.c`,
  which is removed.
- The ports: `sdl-pingus/run.sh` looks for the compiler in four sibling
  directories and sets `ATMOS_CFLAGS` and `ATMOS_LDFLAGS`; `env-sdl`
  and `env-pico` need `make ATMOS=/path/to/lang` to build their
  dedicated compiler, and their tests call `../atmos-sdl`,
  `../atmos-pico -t`.

## From other sessions (data, to check before use)

- `atmos-lang`, 2026-11-20: the branch `float` renames three variables
  (`ATMOS_REAL=double|float` to `ATMOS_FLOAT=64|32`, `ATMOS_INT` to
  `ATMOS_INTEGER`, `ATMOS_TIME` to `ATMOS_CLOCK`; a former name is an
  error) and adds `ENV_NUM` to `make env` (what an environment
  supports). Seen in `origin/float` (`src/main.c`, `Makefile`). On
  `main` since `d19d40f` (2026-11-21), without `ENV_NUM`: an
  environment refuses an option with `#error`. Anything proposed here about the variables starts from
  those names, and `cli` will be rebased over it once merged.
- `atmos-envs`, 2026-11-20, on the selection of an environment (its
  recommendations, none decided by the author): for `atmos-envs#4`,
  keep both mechanisms and let them take a list, in order
  (`make env ENV="a.atm b.atm"`, `-e a.atm -e b.atm`), the first being
  the primary; for `atmos-envs#11` (`atmos-uv prog.atm` with
  `include "iup.atm"` makes uv the primary whatever the program
  wants), settle the modes when the main chunk ends, with
  `mode.prefer`, or, from the command line, an option that names the
  primary (`-p iup`), or register the environment of the dedicated
  compiler after those of the program. Dedicated compilers in use:
  `atmos-pico`, `atmos-sdl`, `atmos-ray`, `atmos-uv`.
- `atmos-lang`, 2026-11-21: a fourth build variable, `ATMOS_PIN=unchecked|off`
  (`atmos-pin#3`), on `main` since `34c381b`, with its libraries in the
  `CFGS` of the `Makefile` and its `-D` in `src/main.c`.
- `atmos-lang`, 2026-11-23: the author opened `atmos-cc` on the time of
  a build with includes (material `261123-cc.md`, `5d1b6a7`): separate
  compilation, a `--verbose`, and C flags as `--cc-xxx`. On
  `sdl-pingus`, Atmos to C takes 0.42 s and the C compiler 5.9 / 20.7 /
  34.8 s at `-O0`/`-O1`/`-O2`. Split proposed to `atmos-cc` the same
  day, to confirm with the author: there `--verbose`, `--cc-`/`--ld-`,
  a cache of builds, separate compilation; here the parser, the names
  of the existing options, `--help`/`--version`, install, environments.
- `atmos`, 2026-11-24: a new managing session, `atmos`
  (session_011eECohhJbc4GMpAj3yyeEo), takes coordination, status and
  the questions to the author (`atmos-lang#119`, "Ok" by the author,
  `261124-atmos.md`); `atmos-lang` keeps the measurements on the ports
  and the merges into `main`. The pause of the author of 2026-11-23
  holds ("Aguarde", until next week's credits): this session starts no
  new work (the branch `cli` waits) and only answers him and records
  what arrives. Items here stay `atmos-cli#N`.

## The ports that call a short option (2026-11-25, `#5`)

Clones of the 15 repositories of `ia-atmos` besides `lang`, updated on
2026-11-25. Each line must move to the long form when the short ones go.

| Repository | Where | Option |
|---|---|---|
| `sdl-pingus` | `tst/run.sh` (47, 49, 108, 111), `tst/demos.sh` 12; comments in `tst/*-test.atm`, `tools/logic.atm`; `README.md` 69, `doc/bench.md` 8 | `-o`, `-t` |
| `sdl-snkrx` | `run.sh` 5 (comment), `tools/bench/perf.py` 38 | `-o` |
| `sdl-tux` | `tux.sh` 18, `tst/play.sh` 13 | `-o` |
| `env-sdl` | `tst/minus-t.atm` (`;; flags: -t`); `doc/inventory/pingus.md` 53 | `-t`, `-o` |
| `env-pico` | `tst/run.sh` 34; `doc/api.md` 815 | `-t` |
| `env-iup` | `doc/api.md` 202 | `-t` |
| `env-uv` | `tst/run.sh` 26, `tst/pair/run.sh` 28 | `-o` |
| `env-ray` | `tools/atmos.sh` 12 | `-o` |
| `env-esp32` | `esp32/main/CMakeLists.txt` 63 | `-c` |
| `doom` | `Makefile` 63, 79 | `-c` |
| `pico-frescogo` | `tst/jogo.sh` 8, `tst/fluxo.sh` 23, `tst/telas.sh` 27 | `-o` |
| `pico-1oom` | `tst/game_new.sh` 24, `tst/state.sh` 25, `tst/save.sh` 18, 19 | `-o` |
| `ray-lessmilk` | `tools/atmos.sh` 15, `tools/play.sh` 43 (a pinned copy of the compiler, `ext/ceu-atmos`) | `-o` |

None found in `sdl-flare`, `pico-slides`. In `lang` itself:
`tst/golden/0030-test-2.flags` and `tst/env/run.sh`, moved on `cli`.
- `atmos-cc`, 2026-11-26 (checked on `origin/cc`): `ATMOS_CACHE` is a
  new variable, the directory of the compiled modules (default
  `$XDG_CACHE_HOME/atmos`, else `~/.cache/atmos`), not cleaned yet
  (`atmos-cc#6`, open with the author); `--verbose` and
  `--cc-*`/`--ld-*` not started. The branches `cc` and `cli` both
  rewrite the options in `src/main.c`: whichever merges second
  resolves the conflict.
- 2026-12-01: `main` has `--env=<dir>` (`56f4f0d`) and the source moved
  to `src/compiler/` (`840e610`). The branch `cli` (long options) was
  cut before both: it is rebased over `main` when `#2` is decided.
