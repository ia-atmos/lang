# The lines of the ports that change with cli2 (atmos-cli, 2026-12-02)

Scanned by atmos-lang on clones of 2026-12-02 ~16h (main of each), for
what cli2 removes with no transition (the author, atmos-cli#30a): the
options -c, -o, -t, -e, --lex, --ast, --build, `--env <dir>` with no =,
and the variables ATMOS_* (FLOAT, INTEGER, CLOCK, PIN, CC, CFLAGS,
LDFLAGS, ASAN, HOME) and TMPDIR. Scripts, Makefiles, docs and comments;
not .atm code (only comments there). Left out as not the compiler's:
ATMOS_REV (a variable of setup scripts), env-web's site (ATMOS_TOOLS,
ATMOS_WEB, its TMPDIR), doom's C engine (TMPDIR), `rsync -e`.

| Repository | Lines |
|---|---|
| env-sdl | 22 |
| sdl-pingus | 6 |
| sdl-snxkx | 4 |
| sdl-tux | 7 |
| sdl-flare | 5 |
| env-uv | 7 |
| env-iup | 5 |
| env-pico | 5 |
| pico-frescogo | 4 |
| pico-slides | 7 |
| pico-1oom | 6 |
| env-ray | 3 |
| ray-lessmilk | 11 |
| doom | 4 |
| env-web | 5 |

Comments in .atm that name the variables: env-pico env.atm:2720,
env-ray ray.atm:9 and :391, env-sdl tst/clock.atm:4 and env.atm:73,
ray-lessmilk env/ray.atm:9.

## env-sdl

- `env-sdl/README.md:51: [ATMOS_ASAN] ATMOS_ASAN=1 tst/run.sh             # with the address sanitizer`
- `env-sdl/doc/design.md:228: [ATMOS_LDFLAGS] the libraries in 'ATMOS_LDFLAGS'. It does not need 'atmos-sdl',`
- `env-sdl/doc/learned.md:74: [ATMOS_CLOCK] | The compiler | the numeric options ('ATMOS_CLOCK=ms'); '--test' ('-t') with no window; the kinds of native values as '`
- `env-sdl/doc/api.md:60: [ATMOS_CLOCK,ATMOS_FLOAT,ATMOS_INTEGER] ('ATMOS_FLOAT=32', 'ATMOS_INTEGER=32', 'ATMOS_CLOCK=ms', formerly`
- `env-sdl/doc/api.md:61: [ATMOS_INT,ATMOS_REAL,ATMOS_TIME] 'ATMOS_REAL=float', 'ATMOS_INT=32', 'ATMOS_TIME=ms'; manual`
- `env-sdl/doc/inventory/snkrx.md:53: [ATMOS_HOME] ATMOS_HOME=$ROOT/ext/atmos`
- `env-sdl/doc/inventory/snkrx.md:54: [ATMOS_CFLAGS] ATMOS_CFLAGS="${ATMOS_CFLAGS:--O2} -I$ROOT -I$ROOT/ext/box2d/include"`
- `env-sdl/doc/inventory/snkrx.md:55: [ATMOS_LDFLAGS] ATMOS_LDFLAGS="$ROOT/ext/box2d/build/libbox2d.a -lSDL2 -lSDL2_image`
- `env-sdl/doc/inventory/snkrx.md:63: [ATMOS_ASAN] 'ATMOS_ASAN=1' with 'ASAN=1'.`
- `env-sdl/doc/inventory/flare.md:43: [ATMOS_CFLAGS] - 'ATMOS_CFLAGS="${ATMOS_CFLAGS:--O2} -I$ROOT"' (the '-I' is what`
- `env-sdl/doc/inventory/flare.md:45: [ATMOS_LDFLAGS] - 'ATMOS_LDFLAGS="-lSDL2 -lSDL2_image -lSDL2_mixer -lSDL2_ttf -lm"';`
- `env-sdl/doc/inventory/flare.md:47: [ATMOS_ASAN] run from the root). 'ATMOS_ASAN=1' builds with the sanitizer`
- `env-sdl/doc/inventory/flare.md:280: [ATMOS_ASAN] 'SDL_AUDIODRIVER=dummy' ('tst/run.sh:28'); 'ATMOS', 'ATMOS_ASAN',`
- `env-sdl/doc/inventory/flare.md:281: [ATMOS_CFLAGS] 'ATMOS_CFLAGS', 'ASAN', 'SKIP', 'UPDATE'.`
- `env-sdl/doc/inventory/pingus.md:44: [ATMOS_CFLAGS] - 'ATMOS_CFLAGS="${ATMOS_CFLAGS:--O2} -I$ROOT"' ('run.sh:27'): the`
- `env-sdl/doc/inventory/pingus.md:46: [ATMOS_LDFLAGS] - 'ATMOS_LDFLAGS="-lSDL2 -lSDL2_image -lSDL2_mixer -lm"'`
- `env-sdl/doc/inventory/pingus.md:48: [ATMOS_ASAN] - 'ATMOS_ASAN=1' is passed through to the compiler`
- `env-sdl/doc/inventory/pingus.md:49: [ATMOS_CFLAGS] ('tst/run.sh:41' uses it with 'ATMOS_CFLAGS="-O1 -g"');`
- `env-sdl/tst/run.sh:13: [ATMOS_ASAN] # Set ATMOS_ASAN=1 to run under the address sanitizer.`
- `env-sdl/tst/run.sh:50: [ATMOS_ASAN] # ATMOS_ASAN=1: ignores the leaks of the libraries under SDL`
- `env-sdl/tst/run.sh:51: [ATMOS_ASAN] if [ -n "$ATMOS_ASAN" ] && [ -z "$LSAN_OPTIONS" ]; then`
- `env-sdl/tst/lsan.supp:1: [ATMOS_ASAN] # Leaks of the libraries under SDL, reported with ATMOS_ASAN=1.`

## sdl-pingus

- `sdl-pingus/README.md:71: [-o] atmos -o pingus main && ./pingus                            # build once, run many times`
- `sdl-pingus/doc/bench.md:8: [-o] atmos -o /tmp/pingus main`
- `sdl-pingus/tst/demos.sh:12: [-o] [ -n "$PINGUS_BIN" ] || { "${ATMOS:-atmos}" -o out/pingus main || exit 1; PINGUS_BIN=$ROOT/out/pingus; }`
- `sdl-pingus/tst/run.sh:50: [-o,ATMOS_ASAN,ATMOS_CFLAGS] ATMOS_ASAN=1 ATMOS_CFLAGS="-O1 -g" "$ATMOS" -o "$OUT/pingus" main 2>/dev/null || exit 1`
- `sdl-pingus/tst/run.sh:52: [-o] "$ATMOS" -o "$OUT/pingus" main || exit 1`
- `sdl-pingus/tst/run.sh:113: [-t] "$ATMOS" -t -o "$OUT/$t" tst/$t > /dev/null 2>&1`

## sdl-snxkx

- `sdl-snxkx/doc/compiler.md:799: [ATMOS_ASAN] the runs; the 40 tests are identical, and with 'ATMOS_ASAN=1' no test`
- `sdl-snxkx/tst/run.sh:23: [ATMOS_CFLAGS] export ATMOS_CFLAGS="-O0 -I$ROOT"`
- `sdl-snxkx/tst/run.sh:24: [ATMOS_LDFLAGS] export ATMOS_LDFLAGS="-lm"`
- `sdl-snxkx/tst/run.sh:27: [ATMOS_ASAN] [ -n "$ASAN" ] && export ATMOS_ASAN=1`

## sdl-tux

- `sdl-tux/README.md:35: [ATMOS_FLOAT] objects, the badguys) is Atmos, with 32-bit reals ('ATMOS_FLOAT=32'), and`
- `sdl-tux/doc/bench.md:4: [ATMOS_FLOAT] 8c46149 with 'ATMOS_FLOAT=32', 'env-sdl' 85b23cc, the official game at`
- `sdl-tux/doc/bench.md:56: [ATMOS_FLOAT] 'ATMOS_FLOAT=32' (compiler 4565af1 and later), the reals of Atmos are C`
- `sdl-tux/tst/run.sh:14: [ATMOS_FLOAT] export ATMOS_FLOAT=32       # reals are 32-bit floats, as in the original`
- `sdl-tux/tst/run.sh:39: [ATMOS_CFLAGS,ATMOS_LDFLAGS] ATMOS_CFLAGS="-O2 -I$ROOT" ATMOS_LDFLAGS="-lm" \`
- `sdl-tux/tst/game.sh:13: [-o] "$ATMOS" -o "$BIN" game/main || exit 1`
- `sdl-tux/tst/play.sh:11: [-o] "$ATMOS" -o "$BIN" tst/play || exit 1       # tst/play.cfg`

## sdl-flare

- `sdl-flare/run.sh:9: [ATMOS_ASAN] #   ATMOS_ASAN=1 builds with the address sanitizer`
- `sdl-flare/run.sh:71: [ATMOS_PIN] export ATMOS_PIN="${ATMOS_PIN:-off}"`
- `sdl-flare/run.sh:73: [ATMOS_CFLAGS] export ATMOS_CFLAGS="${ATMOS_CFLAGS:--O2} -I$ROOT"`
- `sdl-flare/doc/todo.md:157: [ATMOS_ASAN] under 'ATMOS_ASAN=1' on 'fight' and 'maps' (2026-11-20).`
- `sdl-flare/tst/run.sh:29: [ATMOS_ASAN,ATMOS_CFLAGS] [ -n "$ASAN" ] && export ATMOS_ASAN=1 ATMOS_CFLAGS="-O1 -g"`

## env-uv

- `env-uv/doc/api.md:304: [ATMOS_CLOCK,ATMOS_FLOAT,ATMOS_INTEGER] ('ATMOS_CLOCK=ms', 'ATMOS_INTEGER=32', 'ATMOS_FLOAT=32', and the three`
- `env-uv/doc/bench.md:8: [ATMOS_CFLAGS] atmos --env=./ bench/echo.atm 1000 20       # with ATMOS_CFLAGS=-O2`
- `env-uv/tst/run.sh:20: [ATMOS_ASAN] [ "${ASAN:-1}" = "1" ] && export ATMOS_ASAN=1`
- `env-uv/tst/run.sh:25: [-o,ATMOS_ASAN] ATMOS_ASAN= "$ATMOS" --env=./ -o "$OUT/sample" "$f" 2> "$OUT/sample.err" ||`
- `env-uv/tst/run.sh:39: [-o] if ! "$ATMOS" $ENVS -o "$OUT/$t" "tst/$t.atm" 2> "$OUT/$t.err"; then`
- `env-uv/tst/pair/run.sh:35: [ATMOS_ASAN] [ "${ASAN:-0}" = "1" ] && export ATMOS_ASAN=1`
- `env-uv/tst/pair/run.sh:39: [-o] if ! "$LANG_DIR/atmos" --env="$ENV_IUP/" --env=./ -o "$OUT/$t" "$f" \`

## env-iup

- `env-iup/Makefile:23: [ATMOS_ASAN] ATMOS_ASAN=1 tst/run.sh`
- `env-iup/doc/api.md:220: [-t] Under '-t' ('atmos --env=./ -t prog.atm'), the 'test' blocks of the program`
- `env-iup/tst/run.sh:30: [ATMOS_ASAN] # 'ATMOS_ASAN=1', the programs run under the address sanitizer. GTK and`
- `env-iup/tst/run.sh:75: [ATMOS_CFLAGS] if ! ATMOS_CFLAGS="${ATMOS_CFLAGS:--O1}" \`
- `env-iup/tst/run.sh:76: [-o] "$LANG_DIR/atmos" $opts $opt -o "out/$t.exe" "$prog" > "out/$t.log" 2>&1; then`

## env-pico

- `env-pico/doc/api.md:836: [-t] With the flag '-t' ('atmos --env=<root>/ -t prog.atm'), which enables the 'test'`
- `env-pico/tst/run.sh:11: [ATMOS_ASAN] # the root). Needs xvfb-run. Set ATMOS_ASAN=1 to run under the address`
- `env-pico/tst/run.sh:27: [ATMOS_ASAN] # ATMOS_ASAN=1: ignores the leaks of the libraries under SDL`
- `env-pico/tst/run.sh:28: [ATMOS_ASAN] if [ -n "$ATMOS_ASAN" ] && [ -z "$LSAN_OPTIONS" ]; then`
- `env-pico/tst/lsan.supp:1: [ATMOS_ASAN] # Leaks of the libraries under SDL, reported with ATMOS_ASAN=1.`

## pico-frescogo

- `pico-frescogo/tst/run.sh:6: [ATMOS_ASAN] # ATMOS_ASAN=1 builds with the address sanitizer.`
- `pico-frescogo/tst/jogo.sh:11: [--build] "$ATMOS/atmos" --build "$BIN/build" -o "$BIN/jogo" tst/jogo.atm || exit 1`
- `pico-frescogo/tst/fluxo.sh:25: [--build] "$ATMOS/atmos" --build "$OUT/build" -o "$OUT/frescogo" frescogo.atm || exit 1      # built once`
- `pico-frescogo/tst/telas.sh:29: [--build] "$ATMOS/atmos" --build "$OUT/build" -o "$OUT/frescogo" frescogo.atm || exit 1      # built once`

## pico-slides

- `pico-slides/README.md:128: [ATMOS_ASAN] ATMOS_ASAN=1 tst/run.sh # under the address sanitizer`
- `pico-slides/slides:55: [--build] exec "$ATMOS/atmos" --build "$ROOT/build" "$ROOT/src/main" "$(basename "$file")" \`
- `pico-slides/slides:72: [-t] "$ATMOS/atmos" -t --build "$ROOT/build" "$ROOT/src/main" "$(basename "$file")" \`
- `pico-slides/tst/run.sh:15: [ATMOS_ASAN] # Requires ../slides (see ../setup.sh) and xvfb-run. Set ATMOS_ASAN=1 to`
- `pico-slides/tst/run.sh:31: [ATMOS_ASAN] # ATMOS_ASAN=1: ignores the leaks of the libraries under SDL`
- `pico-slides/tst/run.sh:32: [ATMOS_ASAN] if [ -n "$ATMOS_ASAN" ] && [ -z "$LSAN_OPTIONS" ]; then`
- `pico-slides/tst/run.sh:73: [--build] xvfb-run -a "$ATMOS/atmos" --build "$ROOT/build" \`

## pico-1oom

- `pico-1oom/tst/game_new.sh:24: [-o] "$ATMOS" -o "$TMP/atm" "$DIR/game_new.atm"`
- `pico-1oom/tst/state.sh:25: [-o] "$ATMOS" -o "$TMP/atm" "$DIR/state.atm"`
- `pico-1oom/tst/moo13.sh:26: [-o] "$ATMOS" -o "$TMP/atm" "$DIR/state.atm"`
- `pico-1oom/tst/save.sh:18: [-o] "$ATMOS" -o "$TMP/rt" "$DIR/save-roundtrip.atm"`
- `pico-1oom/tst/save.sh:19: [-o] "$ATMOS" -o "$TMP/st" "$DIR/save-text.atm"`
- `pico-1oom/tst/cmdline.sh:27: [-o] if [ -n "$ATM" ]; then cp "$ATM" "$TMP/atm"; else "$ATMOS" -o "$TMP/atm" "$DIR/../src/main.atm"; fi`

## env-ray

- `env-ray/doc/compiler.md:9: [ATMOS_HOME] | 2 | setup | The compiler keeps the path where it was built ('ATMOS_HOME'); if the checkout moves, it no longer finds '`
- `env-ray/tools/atmos.sh:11: [ATMOS_ASAN] [ -n "$ASAN" ] && export ATMOS_ASAN=1`
- `env-ray/tools/atmos.sh:12: [-o,ATMOS_CFLAGS] ATMOS_CFLAGS="${ATMOS_CFLAGS:--O2}" "$ROOT/build/atmos-ray" -o "$2" "$1"`

## ray-lessmilk

- `ray-lessmilk/doc/compiler.md:144: [ATMOS_ASAN] - Run! built with 'ATMOS_ASAN=1' runs its three runs (3900 frames, 12`
- `ray-lessmilk/tst/run.sh:21: [ATMOS_HOME] ATMOS_HOME=ext/ceu-atmos ext/ceu-atmos/atmos $t > "$OUT/lang-$n.out" 2>&1`
- `ray-lessmilk/tools/atmos.sh:11: [ATMOS_ASAN] [ -n "$ASAN" ] && export ATMOS_ASAN=1`
- `ray-lessmilk/tools/atmos.sh:12: [ATMOS_HOME] ATMOS_HOME="$ROOT/ext/ceu-atmos" \`
- `ray-lessmilk/tools/atmos.sh:13: [ATMOS_CFLAGS] ATMOS_CFLAGS="${ATMOS_CFLAGS:--O2} -I$RL/src -I$RL/examples/shapes" \`
- `ray-lessmilk/tools/atmos.sh:14: [ATMOS_LDFLAGS] ATMOS_LDFLAGS="$RL/build-mem/libraylib.a -lm -lpthread -ldl" \`
- `ray-lessmilk/tools/atmos.sh:15: [-o] "$ROOT/ext/ceu-atmos/atmos" -o "$2" "$1"`
- `ray-lessmilk/tools/play.sh:40: [ATMOS_HOME] ATMOS_HOME="$ROOT/ext/ceu-atmos" \`
- `ray-lessmilk/tools/play.sh:41: [ATMOS_CFLAGS] ATMOS_CFLAGS="-O2 -I$RL/src -I$RL/examples/shapes" \`
- `ray-lessmilk/tools/play.sh:42: [ATMOS_LDFLAGS] ATMOS_LDFLAGS="$LIB -lm -lpthread -ldl -lX11" \`
- `ray-lessmilk/tools/play.sh:43: [-o] "$ROOT/ext/ceu-atmos/atmos" -o "$OUT/$game" games/$game/main.atm \`

## doom

- `doom/Makefile:64: [-c] $(ATMOS)/atmos -c game.atm > $@`
- `doom/Makefile:80: [-c] $(ATMOS)/atmos -c var.atm > $@`
- `doom/doc/bench.md:87: [ATMOS_PIN] ('ATMOS_PIN=off': the same generated C, compiled with '-DATM_PIN_OFF',`
- `doom/doc/bench.md:94: [ATMOS_PIN] | 'ATMOS_PIN=off' | 256.3 M | 4819.1 M |`

## env-web

- `env-web/atmos-web:51: [ATMOS_CFLAGS] OPT=${ATMOS_CFLAGS:--O2}`
- `env-web/atmos-web:85: [-c] "$ATMOS/atmos" -c -e "$HERE/web.atm" "$NAME.atm" > "$OUT/$NAME.c"`
- `env-web/atmos-web:92: [-c] "$ATMOS/atmos" -c -e "$HERE/clock.atm" "$NAME.atm" > "$OUT/$NAME.c"`
- `env-web/atmos-web:101: [-c] "$ATMOS/atmos" -c -e "$PICO/pico.atm" "$NAME.atm" > "$OUT/$NAME.c"`
- `env-web/site/probe.sh:145: [-o] try lang/atmos -o hello hello.atm`

## Moved to cli2

| Repository | Commit | Note |
|---|---|---|
| env-sdl | 07755e9 | suite plain and --asan (--debug=asan); `ATMOS` stays as a variable of its own script (the path of lang) |
| env-iup | main (readme, doc: the new command line) | 16/16 plain and --debug=asan (iup-net with env-uv 8fe2a30), study 7/7; Makefile removed (atmos#56) |
| env-uv | 4ab945f..7de87a6 (env-uv#21) | suite plain and --debug=asan, 21 samples build, pair with env-iup; the four numeric options through an x.cfg; bench/echo.cfg replaces ATMOS_CFLAGS; #10/#18 protocol waits for its turn (env-uv#20) |
| env-pico | 3bb18e85 | 75/75 plain and --debug=asan; birds, storm, rocks run via their .cfg; LSAN suppressions keyed on PICO_ASAN |
| sdl-tux | e9580f1 | 73/73 traces identical, frames unchanged, C kernels under ASAN; ATMOS_* settings moved to tst/fall.cfg and tools/check.cfg |
| pico-slides | 334ad83 | 60/60 plain and --asan; one build dir at the root via `build =`; `./slides --debug=<list>` passes through |
| sdl-snxkx | fe87fbc | 43/43 plain and --debug=asan; a third environment port/ (registers nothing) for cc.inc and -lm, since tests have no .cfg; a per-directory .cfg would replace it (not needed) |
| sdl-pingus | 2b032fa | tst/run.sh plain and --debug=asan,syms (bomber-test, levels-test); 159 demos: no trace changed (146 as the official game, 8 deliberate, 5 not loaded) |
| pico-frescogo | 89e691e | 46/46 plain and asan; --build D -o X → --emit=exe:X; FRESCOGO_ASAN=1 → --debug=asan |
| pico-1oom | cccd766 (with the closed module) | tst/*.sh on --emit=exe:X, ATMFLAGS for options; with --debug=asan an LD_PRELOAD of a test needs ASAN_OPTIONS=verify_asan_link_order=0 |
| sdl-flare | 890790c | a .cfg beside every program (main.cfg and 9 for tst/tools); run.sh passes --debug from FLARE_DEBUG; tst/run.sh ASAN=1 as --debug=asan,syms; 38 runs pass; pin strict again (70f48a0, 4f0398f) |
| env-ray | 802c163 (in 4b979cb) | tools/atmos.sh = atmos --env=<root>/ --emit=exe:X (+ --debug=asan); -O2 in env.cfg cc.flags; 59/59 plain and asan |
| ray-lessmilk | 6a55e2a | env-ray by the .cfg of each program; no ATMOS_* left; 36 tests plain and asan |
| doom | 228a487 | atmos --emit=c:<dir> per program, every unit compiled and joined (cc -r); -I src/runtime; ATMOS_PIN=off → atm=[pin=:off] / --debug=pin |
