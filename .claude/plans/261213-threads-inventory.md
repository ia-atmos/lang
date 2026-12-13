# Thread-safety inventory of the Atmos runtime (branch `threads`, read-only audit)

Method: every object symbol of `src/runtime/*.c` built with `-DATM_THREAD` was listed from the ELF
symbol tables (`.data`/`.bss` vs `.tbss`/`.tdata`), so the list of globals is complete (file- and
function-scope statics included). Reachability from a thread came from a relocation graph plus code
reading; suspicions were run under TSan. Probes and outputs are in
`/tmp/claude-0/-home-user-lang/cd830495-3eb3-540d-a792-69f915b02e6c/scratchpad/inv/` (`eN.atm`, `eN.err`, `run.sh`).
TSan caveat: the mutexes `TMX`/`TGMX`/stdout create happens-before edges, so a "clean" TSan run of
code that makes tags or prints proves little; only the lean probes are evidence.

## 1. UNSAFE, most severe first

**U1. `spawn` and `tasks()` are not refused in a thread: all the task machinery runs there. CONFIRMED (TSan, `e6.atm`, 53 reports).**
`thread () { val task T () { await 1h } ; val t = spawn T() ; 1 }` compiles and runs; the same inside a
frozen function called by a thread (`g1`, `g6`), and `val ts = tasks()` (`g2`). The resolver refuses
spawn/tasks only lexically inside `lock` (`chk_lock`, resolver.c:855); `a_spawn*`/`spawn_`/`a_tasks`
(task.c:2930-3160) have no `a_thr` guard. The task runs to its first await in the thread and
registers in the program's tree and clock. Races seen: `NEST`, `RSTK`, `LAZY` (`trail_resume`
task.c:1852-1869), `GPEND` (`solo_pend_clear` 2559-2565), `SPAWN_DEPTH`/`PEND` (`spawn_` 3049-3080),
`CLK_MIN` (`leaf_clk` 348), `TIME`/`EVT_*` (`emit_top` 2599), `emit_node_g` 2321. Inside such a task
every task construct is reachable (await, par, emit to itself, `thread`: `thr_start` only tests
`a_cur`). This is the one root cause that turns the whole PROGRAM-ONLY block of task.c (section 2)
into UNSAFE.

**U2. `XFER_OK`, `XFER_BAD`, `XFER_NPS` (`XFER_PS`) task.c:4050-4055. CONFIRMED (TSan, `e7.atm`).**
`a_blk_xfer` (task.c:4239) has no guard and is emitted at the exit of any block with a captured
variable (`box`, coder.c:1311-1324), not only with pins. Ordinary thread code
`loop { var c = 0 ; val g = func () { set c = c+1 } ; g() }` writes them. A thread resetting
`XFER_OK=1`/`XFER_NPS=0` between the program's mark and set phases can make a refused transfer pass.

**U3. `ADOPT_*` (task.c:3549-3622) through `a_hold` on a box. CONFIRMED (TSan, `e9.atm`).**
Objects of a shared box are `pinned=2` (`marks`, thread.c:807). Any store inside a `lock` in a thread
(`set s.l = *[i,[i]]`) goes `a_setindex_x -> a_chk_tab -> a_hold -> adopt_ok/adopt_rec/adopt_end`
(task.c:3812), which use `ADOPT_N`, `ADOPT_VIS` (realloc), `ADOPT_STK`, `ADOPT_EXT`, `ADOPT_BAD`,
`ADOPT_SHARED`, and temporarily overwrite `clin` of the visited objects. The box mutex does not cover
the program doing its own `a_pin`/`a_hold` outside the lock: heap corruption is possible (realloc).

**U4. Lazy standard modules: `atm_g_math/string/vector/iter/io/os/is/data` (std.c, l*.c). CONFIRMED (TSan, `e4.atm`).**
`import m` is `$import(n)` -> `atm_std_mod` (std.c:1995), which builds the module at first use, with
no lock. `thread () { import math ; ... }` (also in a frozen function, `h3`) builds it in the thread:
races on the global and on the table, and its objects are born with `clin = A_THR_MARK`, so every
thread counts them as its own (the `TEXTS` bug again; `a_freeze_lib` does not reset `clin`).

**U5. Program globals emitted by the compiler: `static AVal atm_G<n>_<name>` (coder.c:3769). CONFIRMED (TSan, `h4.atm`).**
A thread may name a frozen global declared later in the file (`h1` compiles: it reads nil). When the
program reaches `func g ...` while the thread runs, it writes the global (two stores: type, payload)
that the thread reads in `a_call`, with no publication barrier.

**U6. `FUNC_NAME[64]` val.c:989-992 (cache of `function :<tag>` in `a_typename`). CONFIRMED (TSan, `e1.atm`).**
Any error message about a tagged function, e.g. `1 + iter.kv(t)` in a thread and in the program.
`id` is published before `s`: a reader may get `s == NULL`; two writers leak or mix slots.

**U7. `a_nrets` task.c:4304. CONFIRMED (TSan, `e2.atm`), benign in effect.**
`a_free` (val.c:444) tests `a_nrets>0 && ... && a_thr==NULL`: the plain int is read by every free
of a table or string in a thread before the guard, while the program writes it in `ret_add`
(`set t.x = v` on a pinned table). Fix: test `a_thr==NULL` first.

**U8. `a_shr_emitting` thread.c:124. By code reading only.**
Written by the loop with no lock (`atm_thr_drain`, thread.c:1392-1395), read by `unpin_chk`
(task.c:3971), reachable from a thread by `unpin t.k` (`a_unpin` has no guard; `e8.atm` runs it, with
no writer in that probe). Pointer compare only: benign in effect.

**U9. `WAKE` envs.c:90 and `PIPE[2]` envs.c:66. By code reading only, uncertain.**
`unlock` in a thread calls `atm_env_wake` (thread.c:1238), which reads both; `atm_env_loop`
(envs.c:325-326) writes them after `atm_main` returned, when threads may already run. A thread that
reads the old values gives no wake; I did not establish whether the bounded sleep (envs.c:342) always
covers it.

## 2. All mutable globals, by class

**TLS (`A_TLS`)**: val.c `a_stk`:12, `a_top`:13, `a_pay`:15, `a_pay_n`:16, `PAY_CAP`:18, `ERR[512]`:19,
`a_lin`:21, `a_depth`:22, `TRACE_THROW`:28, `TRACE_CALLS`:29, `TRACE_N`:30, `TRACE_MORE`:31, `FDEPTH`:422,
`FQ`:423, `FQN`:424, `FQCAP`:425, `CALLS`:906 · task.c `a_cur`:9, `a_trl`:10, `a_join_key`:11,
`a_ndrop`:4273, `DROPS`:4274, `CDROPS`:4275 · std.c `count` (in `atm_rng_auto`):753, `RNG`:762, `DEEP`:863 ·
str.c `ids` (in `a_bytes`):126 · thread.c `a_thr`:121, `a_thr_box`:123, `a_shr_held`:125, `a_shr_leak`:126,
`a_thr_stop`:127, `a_thr_defer`:128, `PROTECT`:688, `PROTECT_OLD`:689, `LOCK_OLD`:745.

**LOCKED**
- str.c `TAB`:12, `CAP`:13, `CNT`:14 under `TMX`:22 (`intern`, `a_str_free`; only tags are interned).
  `a_str_quit` unlocked, at quit.
- val.c `TAGS`:690, `TEXTS`:691, `NTAGS`:692, `CTAGS`:693, `a_tag_parents`:694: written under `TGMX`:703
  (`TGONCE`:704). Read with no lock by design (`a_tag_str`, `a_tag_under` atmos.h:285): fixed capacity,
  index published last with release/acquire. `TEXTS` is read under the lock.
- thread.c `DONE`:133, `LAST`:134, `RUNS`:137, `RUN`:138, `PEND`:139, `WATCH`:620, `NOTES`:741, `SHR_IDS`:738
  under `MX`:130 (`CV`:131, `WCV`:619). Every access checked.
- envs.c `GEN`:132, `TFDS`:133, `TN`:134 under envs `MX`:128 (`CV`:129), shared with the `bridge` poll thread.

**INIT-ONLY**
- std.c `atm_g_print/type/tag/tonumber/tostring/assert/open/raw/import/super/super_task/env/G`:19-41,
  `atm_tag_todo`:13, `atm_tag_iter[]`:14: set in `atm_std_init`, cleared in `atm_std_quit` (skipped when a
  thread is stuck, val.c:1377). The *contents* of `atm_g_tostring`, `atm_g_tonumber`, `atm_g_G`, `atm_g_to`
  are mutable program state (see OPEN). `atm_g_to` is lazy too, but unreachable from a thread (the
  resolver excludes `to`).
- lvector.c `atm_g_slice`:8; liter.c `atm_g_evsrc/evstep/evget`:219-221; thread.c `atm_g_thread`,
  `atm_g_thread_ret`:1657-1658, `atm_g_lock_try/lock_call/lock_out/unlock`:1660, `atm_g_shr_free/unshare`:1661.
- task.c `MAIN`:52 (set in `a_main` before any thread; read by a thread in `a_hold` 3803), `ARGC`:53, `ARGV`:54.
- thread.c `atm_thr_kill_ms`:50, `atm_shr_audit`:1153; main.c `atm_test_mode`:11 (constants of the build).
- Generated: `atm_K[]` (coder.c:3782, filled in `atm_consts_init`), `atm_files[]`, `atm_F_*`;
  `static AVal atm_KT<n>` + `_Atomic int atm_KT<n>_ok` (coder.c:1046-1050): only the program writes,
  published by the atomic. `static const vs[]/ks[]` (coder.c:1096) are const.
- Never written (pointer arrays without `const` on the pointer): val.c `ARITH`:1078, `BITS`:1205;
  liter.c `R_NAMES`:1440; lload.c `US`:175; std.c `TO_NAMES`:1879; lio.c `FILE_KIND`:11; thread.c `KIND`:141,
  `KIND_SHR`:737.

**PROGRAM-ONLY** (true only once U1 is closed; reasons checked by tracing callers)
- task.c scheduler: `ROOT`:14, `TIME`:18, `CLK_MIN`:27, `CLK_TICK`:32, `CLK_LATE`:33, `EXIT`:57, `RSTK`:67,
  `NSOLO`:859, `CTX[]`:901, `NCTX`:902, `LIVE`:904, `INCTX`:906, `LAZY`:909, `EVT_TIME`:915, `EVT_VAL`:916,
  `PEND`:1133, `INMUTE`:1295, `NMUTEH`:1298, `NEST`:1835, `CAP`:2051, `GPEND`:2556, `SPAWN_PIN`:2926,
  `SPAWN_DEPTH`:2928, `SPAWN_MOD`:2940. Entry points: spawn (U1), await/par/mute/context/solo (refused in
  a function by `chk_susp`), `a_emit` (guard task.c:2780), the loop (`atm_emit*`, `atm_step`), and
  `a_free -> a_node_free` / `a_drop_flush -> blk_abort`, which need a task object or `a_ndrop>0` (TLS).
- task.c retire list: `RETS`:4301, `CRETS`:4302, `FRETS`:4303, `RETS_K`:4312, `RETS_O`:4313. Writers:
  `a_retire` (only from `a_tab_put` tab.c:612 on a pinned holder that is not a box; a thread has no pin:
  `a_pin` 3877, `a_pin_set` 4569), `a_ret_end` (via `a_pin_clr`, guard 4818), `a_ret_forget` (guard
  val.c:446). Only `a_nrets` leaks (U7).
- val.c `STEP_TRACE`:203, `STEP_IN`:208, `STEP_ST`:209, `STEP_PAY`:210: `atm_step_*`, called from
  envs.c:234/365 and `atm_emit*` (C API of the loop). No guard; C called by a thread must not call `atm_emit`.
- thread.c `PROG_BOX`:743: written and read only when `a_thr==NULL` (`lock_try`, `unlock`, `shr_cur` 757).
- envs.c `SNAP`:94, `NSNAP`:95, `TAKEN`:96, `TH_ON`:130; clock.c `carry`:43, `last`:44: the main loop, and
  `clock_sleep`/`atm_env_fds`, natives of an environment table (never frozen: `v->env`, resolver.c:1701).
- std.c `atm_envs[]`:1198, `atm_nenvs`:1199: `std_env` (`$env`, emitted only for an environment file), the
  loop and quit. No runtime guard.

**UNSAFE**: `XFER_OK`, `XFER_BAD`, `XFER_PS`, `XFER_NPS` (U2); `ADOPT_BAD`, `ADOPT_SHARED`, `ADOPT_VIS`,
`ADOPT_N`, `ADOPT_CAP`, `ADOPT_EXT`, `ADOPT_NEXT`, `ADOPT_CEXT`, `ADOPT_STK`, `ADOPT_NSTK`, `ADOPT_CSTK` (U3);
`atm_g_math`, `atm_g_string`, `atm_g_vector`, `atm_g_iter`, `atm_g_io`, `atm_g_os`, `atm_g_is`, `atm_g_data` (U4);
generated `atm_G*` (U5); `FUNC_NAME` (U6); `a_nrets` (U7); `a_shr_emitting` (U8); `WAKE`, `PIPE` (U9);
and all of PROGRAM-ONLY task.c through U1.

## 3. Natives

**OPEN**
- `print`: `print1 -> a_tostring_open` (std.c:49): reads the clause table of `atm_g_tostring`, and with a
  user clause calls it (`clause_call` writes its memo into the function's captures).
- `string.format` (`%s`): `a_tostring_open` (lstring.c:136).
- `raw.to.string(v)` for a table: `a_deepstring -> deep_table`, which converts nested keys and values by
  `a_tostring_open` (std.c:956, 983). For a non-table it is native (`a_tostring`). Not in the known list.
- `$open`, `$super`, `$super_task`, the clauses (`clause_call`), `to.*` (`to.string`, `to.number`,
  `to.vector`, `to.table`, `to.tag`, `to.bytes`): open by definition, excluded by the resolver
  (`builtin_konst`, `std_of` != "to"); no runtime guard.
- `$env`: `atm_envs`/`atm_nenvs`; no guard, compiler-emitted only.
- `$import`: lazy module init (U4).
- `$evsrc`, `$evstep`, `$evget` (liter.c:219): only from `await P -> f`; reachable through U1 only.
- Nothing else reaches `atm_g_tostring`/`atm_g_tonumber`/`_G`: `io.write`, `assert`, error messages and
  `data.dump` use the native `a_tostring`.

**UNSAFE-C**
- `os.exit`: `fflush(NULL)` + `_exit` from a thread ends the process under the program.
- `os.getenv`: `getenv` (safe only while nothing calls `setenv`; the runtime does not, C of an env could).
- `os.remove`, `io.open`, `io.lines` (errors): `strerror` (lio.c:36/184, los.c:65), not reentrant before glibc 2.32.
- `raw.to.number`, `data.load`, `string.lower/upper`: `strtod`/`toupper` read the process locale (the
  runtime never calls `setlocale`). Low risk.
- `print`, `io.write`: several stdio calls per line: output of threads interleaves (no data race).
- Fatal paths call `exit(1)` from any thread: stack overflow val.c:497, bad tag name str.c:208, too many
  tags val.c:769, val.c:1368.
- `os.clock`: CPU time of the whole process (semantics only).

**N/A-THREAD**
- `raw.to.tag` (`std_to_tag`): guard std.c:519. `share` (`a_share`): guard thread.c:957.
- `$thread`: `a_cur == NULL` -> "expected enclosing task" (thread.c:1519); passes inside a task spawned
  in a thread (U1).
- `$unshare`, `$shr_free`: no runtime guard; the parser refuses `unshare` in a thread body, and in a
  function it needs a pin variable, which a thread cannot have.
- Runtime entry points, for reference: `a_emit` 2780, `a_out_chk` 3494, `a_out_pub` 3515, `a_pin` 3877,
  `a_pin_set` 4569, `a_pin_clr` 4818, `a_pin_end` 5090 (task.c), `a_out_tab` 569, `a_out_next` 704 (tab.c),
  `a_name`/`a_unname` (atmos.h:1561/1583).

**FROZEN-OK** (arguments, TLS, locked tag tables only; calls only functions passed or captured)
- builtins: `type`, `tag`, `assert`, `raw.equal`, `raw.to.number`, `raw.to.vector`, `raw.to.table`,
  `raw.to.bytes`, `$slice`, `$lock_try`, `$lock_call`, `$lock_out`, `$unlock`, `$thread_ret`.
- math: `floor, ceil, abs, sqrt, sin, cos, tan, asin, acos, atan, atan2, exp, log, pow, min, max, random,
  randomseed` (the generator is per thread: a seed in the program does not reach a thread), `huge`, `pi`.
- iter: `kv, k, v, iv, i, nv, n, range, cycle, orbit, random, slices, map, filter, take, drop, nth, zip,
  chain, index, flatten, scan, dedup, slide, group, split, join, count, sum, mul, min, max, any, all, fold,
  partition, unzip, vector, table, run`, and their step functions (state in their own captures; an
  iterator is not `closed`, so it cannot cross by `&`).
- is: `deep, dot, in, sub, sup, tag, type`. data: `copy, load, loadx, dump`.
- string: `lower, upper`. vector: `clear, find, insert, join, remove, repeat, reverse, slice, slices, sort`.
- io: `open, close, write, read, lines`. os: `time, clock, remove`.

**Natives that write an argument without `a_setindex_x`**
- `vector.insert(t, i, v)` (3 arguments, table): `a_chk_tab` + `a_tab_set` (lvector.c:71-77), with no
  `a_shr_set`. CONFIRMED (`v1.atm`): `lock s () { vector.insert(s.l, 0, [2]) ; nil }` stores a table that
  is not of the box, in the program and in a thread, with no error in a normal build (only
  `--debug=asan` reports it, at the unlock, after the store). The 2-argument form uses `a_setindex`.
- `vector.remove`, `vector.clear`, `vector.sort`, `vector.reverse` on a table: direct
  `a_tab_set`/`a_tab_put`, but they only move or drop values already in the table. On bytes they write
  the buffer directly, after the frozen check of `arg_vec`.
- `tag(v, t)`: writes `hdr.tag` after the fin and frozen checks (fine under a lock).
- `io.close(f)`: `a_nat_close`. `$env(e)`: `a_tab_set` on `e.mode`.

## 4. Other things that looked wrong

- U1 also holds inside a `lock`: the lexical check does not see a frozen function that spawns, so tasks
  can run under the mutex of a box.
- `a_unpin`, `a_unpin_var`, `a_blk_xfer`, `a_spawn*`, `a_tasks`, `$unshare`, `$shr_free`, `$env`,
  `atm_step_*` have no `a_thr` guard, unlike their siblings.
- `s->closed` (AShr) is read by a thread in `lock_try` (thread.c:1030) with no lock, and written by the
  program under `MX` in `shr_fin` (the handle released while a thread holds `&s`). By code reading.
- Headers of frozen values that the program still names. A table frozen in place (`&f()`) stays unpinned,
  so `a_ceil` (task.c:3466-3467) and `ceil_up` keep writing `ceil` and `clin`, and `a_hold` may write
  `depth`, while a thread reads `clin` in every `A_THR_FOREIGN` and `depth` in `a_pdepth`/`a_born`. My
  probe `e3.atm` did not trigger it (the holder had already lowered the ceiling), so this is UNVERIFIED;
  the window I can argue for is an abort (the name `x` ends, the thread still runs) followed by a new
  name for the same value.
- A thread calls `a_hold` with the depth of a foreign value against its own tables (it starts at the
  depth of the task): a store of a deep program value into a thread table with two references can raise
  "pinned" spuriously. Not tested.
- Not covered: object-level races inside natives beyond the cases above (TSan is masked by the tag
  locks), C code of environments, and the `kill` path.
