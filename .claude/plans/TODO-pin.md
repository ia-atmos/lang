# TODO: session `atmos-pin`

The session that discusses, decides, and implements `pin`, on the
branch `pin` of this repository (since 2026-11-18; before, the rules were
decided here and implemented by `atmos-lang`: `261115-pin.md`,
`261118-pin-handoff.md`). This session cannot push to `main`:
`atmos-lang` fast-forwards `main` to `pin` after each approved change.

Last update: 2026-12-04.


> Owner since 2026-12-02: session `atmos-pin` (session_011eECofuNpbVDLyJkKyxU1G), which replaces the old session, now named `atmos-pin-old` (session_011eECogSDhkVfyt7qme5DLh). atmos-pin-old can send but no longer receive messages (limited to the author's trusted devices, atmos#60). The numbering goes on as `atmos-pin#N`, from #36.

## Index of the items (`atmos-pin#N`)

Identifiers used before the rule of 2026-11-18 (decisions 1 to 6, cases
A to H, E1 to E4, "item 2") stay valid for what was written with them.

| # | Title | State |
|---|---|---|
| #1 | An outer place that holds a value of an inner block (case E) | decided 2026-11-19: `set :out place = value` (the place goes back to `nil` at the end of the block of the `set`), plus the state "finalized" of data, whose use is an error (`invalid access : finalized table pinned at f:N`). Implemented and merged in `main` (`8361f88`, 2026-11-19), after 12 ports passed with no `invalid access : finalized`. See below |
| #2 | env-pico: the finalizers of a layer and of a font reset the current layer and the pencil's font, instead of the binding's own count | done by `env-pico` (`9df0db43`, 2026-11-19): 67 of 67 tests, ASAN clean, the three games run, screenshots unchanged. Kept by design: a layer or a font that nobody pinned lives while it is the current one (the binding holds it as a name would). To recheck if the runtime changes how it closes a pinned value: the finalizers drop the binding's reference to the box being finalized |
| #3 | A compile flag that removes the costs of pin | approved by the author with both levels (2026-11-21), merged into `pin`; waits for the measurement and the merge by `atmos-lang`. Two levels: `ATMOS_PIN=unchecked` (no checks, no ceiling or floor; the semantics stays: finalization at the end of a block, deep pin, cycles collected) and `ATMOS_PIN=off` (also, `pin` only for tasks and pools, as the author asked; no collection of cycles). Measured with #17 (min of 5, s; main / normal with #17 / unchecked / off): binary-trees 0.74 / 0.29 / 0.24 / 0.23; a loop that writes numbers 0.86 / 0.78 / 0.70 / 0.68; one that writes tables 1.52 / 1.27 / 1.26 / 0.78; 20M table reads 0.61 / 0.58 / 0.51 / 0.50; 2M pinned tables 0.81 / 0.84 / 0.80 / 0.45. So the checks cost 5 to 15%, the semantics the rest: the finalization of pinned data (2M pinned tables) and the collection of cycles (the loop that writes tables) |
| #4 | Choices of the implementation: a task owns its `pub` and its final value; an emitted event is owned by the emit, and a receiver cannot pin it; a native declares what it holds (`a_nat_holds`) | confirmed by the author, 2026-11-19 |
| #5 | The `spawn` statement as the only implicit pin | confirmed by the author, 2026-11-19: it stays |
| #6 | sdl-snxkx: the second migration and the contacts sent only to the two tasks | closed, 2026-11-21: migrated (36 pins to `val`); its main (`ad37d31`) now has `contacts-pinout`: contacts to their two tasks, springs lent with a conditional `set :out`, the program-wide registry gone; 40 tests identical on `lang` after #17 and #3, no `invalid pin : shared` |
| #7 | (superseded by #18) The two leaks of the collection of cycles: a cyclic value that a call returns and that is dropped without a name; a cyclic value given to a task of a pool of an outer block, when the task ends | fixed on `pin`, 2026-11-20 (by the session, under the rule "work with no input"; a defect, no rule changes): a reference that goes and is not a name (a temporary, a result that is dropped, an entry of a value that is freed) runs the same trial deletion on a value with no name that something else still holds; the parameters of a task do it when the task ends, whatever the ceiling, giving up beyond 256 values. No measurable cost. Test `cycle-02`. Waits for the measurement on the ports and the merge by `atmos-lang` |
| #8 | Remarks of the ports: env-uv (a function that creates a handle and gives it away declares it with `val`, the weaker word; on a throw in the middle the handle is closed by the count, not by the block); Doom and env-uv (the same lines changed three times in three days) | closed, 2026-11-21 (reassessed with the author): on a throw, the block of the function unwinds and its `val`, the only reference, goes there, so the handle closes at the same point as with a `pin`, and the function is not the owner (who receives it decides); the churn was answered by the declaration of stability of 2026-11-19 and the lists of migration since. Answered to env-uv |
| #9 | Declare the rules stable again, and tell `paper-pin` and the ports | done: the author declared the rules of `pin` stable on 2026-11-19, as they are in `main` `8361f88` (see "Stable" below). Told to `paper-pin` and, through `atmos-lang`, to the ports. The flag (#3) is outside: it changes no rule |
| #10 | The ports on `8c9453c` (refined adoption, the ceiling of an argument of a task, the wider warning): look for `invalid pin : ... named at <a task's line>` | closed, 2026-11-20: no anomaly in sdl-pingus, env-uv, ray-lessmilk, env-ray (reported here), and in sdl-flare, doom, sdl-tux, env-iup, env-sdl, env-pico, pico-frescogo, pico-1oom (their suites on `4199167` or later, reported to `atmos-lang` for `atmos-lang#81`). sdl-snxkx is #6 |
| #11 | The warning of a pin given away missed `until c, v` and `while c, v` (found by sdl-pingus: `pin r = await Game(path)` ... `until !again, r`, a live defect that only the replay of the demos reached) | done on `pin` (2026-11-18): the values after the condition are checked against the pins of the loop; test `warn-pin-02` |
| #12 | `atmos-lang#63`, here since pin moved: a `pin` of a task that is the last statement of its block (`pin t = if c { spawn T() }` at the end of a loop body) dies at once and was not flagged | done on `pin`, 2026-11-20 (by the session, under "work with no input"): a compile-time WARNING, `task aborted at end of block (a pin that ends its block)`, for a `pin` whose value is a spawn (directly, or the last expression of the branches of an `if`, of a `do`) of a task that awaits, when the declaration is the last statement of a block whose value is not used. The spawn statement in that position stays an error. Test `warn-spawn-01`; `task-06` gains the warning. In `main` (`daab0b7`); the author confirmed that the warning stays (2026-11-20, in `atmos-lang`, its `#100a`) |
| #13 | The warning of a pin given away pointed only at the line that gives the value away, not at the declaration to change (sdl-snxkx, 36 sites) | done on `pin`, 2026-11-20 (by the session): the message ends with `(expected 'val' at line N)`, the line of the declaration |
| #14 | sdl-snxkx: the logic of its frame loop is about 12% slower between its old tree on `3a6ffe9` and its new tree on `c4e99c4` | fixed on `pin`, 2026-11-20 (by the session; a defect of performance, no rule changes). Diagnosed by sdl-snxkx with a standalone program: the compilers from `8c9453c` on do not differ; the time is `a_unname_x` at the end of each step of a loop, which called `ceil_up` for each of the 23 slots of the block (names and temporaries), almost all numbers. Now `a_unname` tests the slot inline and only calls for an unpinned value with a ceiling at the block: its program goes from 134 to 108 ns per step. Waits for its measurement in the game, and the merge by `atmos-lang` Closed, 2026-11-21: remeasured by sdl-snxkx after #17 and #18 (stress scenario, logic, median of 3): lang 7db3c99 2.937 s, main 95b0d0b 2.985 s, within the spread; 40 tests identical, no ASAN leak |
| #15 | Two escapes that no warning sees (sdl-snxkx) | closed, 2026-11-21 (reassessed with the author): the first is the ceiling doing its job; a warning for the second (a field of a pinned value put into a value that leaves) needs to follow values across variables, with false positives, and the error at run time already names the line of the pin. Not done |
| #16 | `set :out` written in a function or in an `if` lasted only that block (sdl-flare, sdl-snxkx) | decided by the author, 2026-11-21: #16b, the place lasts until the VALUE ends (pinned data: when its block finalizes it; a task: when it terminates; a pool: when aborted), wherever the `set :out` is written; unpinned data still leaves at the end of the block of the `set`. The branch `pin-out` is merged into `pin`; waits for the measurement and the merge by `atmos-lang`. Evidence: sdl-flare (five places, traces identical, no slowdown), sdl-snxkx (contacts and springs, 40 tests identical, no slowdown). It only extends the life of a place (see the note in the history of this item) |
| #17 | The ceiling cost two walks of a whole value per name (binary-trees, which pins nothing, 0.74 s against 0.23 s with no pin) | approved by the author (2026-11-21), merged into `pin`: the ceiling is set and reset on the value only; when a pin adopts, a visit counts the references among the values it would adopt, and a value held elsewhere is only referenced, with what it holds; pinning explicitly a value held elsewhere is `invalid pin : shared table` (it was `table named at`, for a value inside a named one). Also: no search for cycles from a released value before the first write of a reference, and that search gives up beyond 256 values. Binary-trees 0.74 -> 0.29 s. Full suite passes (pin-err-06 says `shared table`). Waits for the measurement on the ports and the merge by `atmos-lang` |
| #18 | Remove the collection of unpinned cycles | decided by the author, 2026-11-21 ("Tire a checagem"; paper-pin had relayed "não checar"): back to the rule "a cyclic structure must be pinned; without a pin, reference counting applies and an unpinned cycle leaks". Removed: the trial deletion at the end of a block, the orphan path (temporaries, entries, task arguments), the write counter and its snapshots, the collection of the globals. `cycle-02` removed, `cycle-01` now pins its cycles. Found and fixed with it: `pin var x` with no initial value did not register the pin, so what it got later was not finalized (a recursive closure through `pin var g` leaked). Supersedes #7. Measured by `atmos-lang` (no anomaly); merge approved by the author, 2026-11-21 ("#18. Sim, main"; "Checagem sai de todo modo": from every mode). On main at f999c52. doom (ASAN, 16+15 tests): identical traces, no leak; demo1 with no rendering -1.8% / -1.4% instructions |
| #19 | A forgotten pin on a cycle leaks silently (only ASAN sees it); the common case is a recursive closure through `var g; set g = func ... g ...` | done on `pin`, 2026-11-21 (approved by the author: "Ok"): a warning at compile time when a function that refers to a `var` is assigned to that same `var` (`unpinned cycle : the function refers to 'g', which holds it (expected 'func g' or 'pin var g')`). Other cycles still leak silently. Test `warn-cycle-01`. Merged into main 2026-11-22 (author: "merge"), measured by `atmos-lang` |
| #20 | A global event cannot carry a value of an inner block (programs send ids instead) | open, bad case, by design (an event with a pinned value only reaches targets inside its block) |
| #21 | `set :out` does not take `@+` | done on `pin`, 2026-11-26: accepted by the author in atmos-ppp ("O @+ com :out fica aceito, mas deve ser implementado lá", correcting an earlier relay): the place is the index `#v` at the set, back to nil when the value ends (a hole, #22). Test `out-next-01`. Merge approved by the author, 2026-11-26 ("#21 ok") |
| #22 | `set :out` leaves nil holes in a vector when the value ends | closed, accepted: decided by the author in atmos-ppp, 2026-11-26: `set :out` keeps writing nil in every form of place, indexes included (rejected: refuse `:out` on indexes, an error if the value is still there, a `:dead` marker). The only port where it can happen: sdl-flare `loot.dropping@(#loot.dropping)` (loot.atm:259), reset each frame |
| #23 | `set :out pub = v` (the whole `pub`) is not accepted | done on `pin`, 2026-11-21 (approved by the author: "Ok"): the pub of the running task, held by the entry of the registry with the task; it goes back to nil when the value ends, or, for unpinned data, when the block of the `set` ends. Test `out-pub-01`. Merged into main 2026-11-22 (author: "merge"), measured by `atmos-lang` |
| #24 | The errors of pin are only found at run time; the warnings cover part of them | open, bad case, by design |
| #25 | An explicit pin of a value held elsewhere is `invalid pin : shared table` | open, bad case, inherent to a single owner |
| #26 | A C global that holds Atmos values needs a finalizer written by hand | not now, decided by the author, 2026-11-26. With the API used correctly (`a_inc`/`a_dec`), the worst case is a use of a dead value: `invalid access : finalized ...`, or `a_nat_ptr` NULL for a closed native; memory stays valid. A registration `a_out_c(&global, v)` (the `set :out` of C) would only turn that error into a nil; env-pico needs its finalizer anyway (back to the world layer) |
| #27 | The `pub` of a task that ended stays until its pool ends | open, bad case. Moderate: release it when the task ends and no one refers to the task |
| #28 | The receiver of an event cannot pin its value | open, bad case, by design (the emit owns it) |
| #29 | Rule 4 and the finalization of retired values are worded by reference counting ("at once"); paper-pin proposed wording by block | decided by the author, 2026-11-21: deterministic reference counting is part of the semantics. The manual keeps "at once" and says so |
| #30 | `set :out` registry: quadratic (ray-lessmilk, via atmos-lang, 2026-11-22): a `set :out` of a value of an outer block adds an entry per execution, until the value ends, and each finalization scanned all entries (Dark Blue: 34% of its instructions) | fixed on `pin`, 2026-11-22 (by the session; a defect of performance, no change of meaning): the entries of a value are chained and found through a hash of the values, and a `set :out` of the same value to the same place adds no second entry. Repro (16000 tasks): 0.37 s -> 0.005 s. Test `out-04`. Decided by the author, 2026-11-22: neither an error nor a plain `set` ("Ok, sua recomendação"); ray-lessmilk asked whether to go back to its original code |
| #31 | The list of retired values (RETS) was scanned linearly at each end of a pin (`a_pin_clr`) and each free of a holder (ray-lessmilk, Dark Blue in its old form: `a_ret_forget` 15.6% and `a_ret_end` 11.5% of its instructions, 2026-11-22) | fixed on `pin`, 2026-11-22 (by the session; a defect of performance, no change of meaning): the entries are chained by place and found through a hash of the places and one of the values. Repro (20000 retired values kept alive, then 20000 pins that end): 0.79 s -> 0.0017 s. ray-lessmilk keeps its current form (one pinned table per tween, one `set :out`) on its merits: clearer, the task owns its state, 27% fewer instructions. Waits for the merge by `atmos-lang` |
| #32 | The checks of pin cost +19% to +32% against `ATMOS_PIN=off` on CLBG (paper-pin, `papers/pin-bench/`, lang main 1175264, 7 programs, 210 runs); `unchecked` is about `off`, so the cost is the checks; `fib` allocates nothing and still pays +31%: the inline tests of type in `a_name`, `a_unname`, `a_chk`, `a_chk_store` (callgrind +15% instructions) | reduced on `pin`, 2026-11-25 (by the session; a defect of performance, no change of meaning). The end of a block unnames only its variables, not its temporaries, which are empty by then; and an assignment or declaration whose value is never an object (arithmetic, comparison, constants) emits no `a_name` and no `a_chk_store`. CLBG against `ATMOS_PIN=off` (min of 3, `-O2`), before -> after: binary-trees +19% -> +8%, fannkuch +23% -> +5%, fasta +19% -> +4%, fib +24% -> +10%, mandelbrot +31% -> +3%, n-body +28% -> +16%, spectral-norm +16% -> +1%. Left: the parameters of a call (fib) and the end-of-block unname of variables that only hold numbers (n-body), which needs to know every write of a variable |
| #33 | A test of a dead value (was atmos-ppp#7, handed to atmos-pin by the author on 2026-11-26): a finalized table or pool keeps its type, and any use raises `invalid access : finalized ...`, with no test before use but `catch`; a dead task has `atmos.status(t) == :dead` | closed by #35 (the author, 2026-12-04, in atmos): the reference stays valid, a use of the content is an error, `atmos.status` is removed, `:xtask.dead` / `:xtask.dead.gone` |
| #34 | The pinned `pub` of a task of a pool was never finalized when the task ended and was freed while a `set :out` place still referred to the pub (sdl-flare, 2026-11-27): the free only decremented it, so the pub outlived its pool and the place kept it forever, against the manual | fixed on `pin`, 2026-11-27 (by the session; a defect, no change of meaning): when a task is freed, its pinned pub or final value that something else still refers to is retired into its pool, and ends with the pool, as if the task still held it (#27); with no pool, it ends at once. Test `out-pub-02`. Waits for the merge by `atmos-lang` |
| #35 | Rethink of `set :out`: only for tasks and pools that a block owns, no reset to nil; one rule for a dead value (the reference stays valid, a use of its content is an error); a task ends in two steps (`:xtask.dead` when it terminates, with its `pub` and final value kept while in scope; `:xtask.dead.gone` when it leaves its scope); the state of a task as a subtype of its type; `atmos.status` removed | implemented on `pin`, 2026-11-27, approved by the author ("Sim"; "Remover Atmos.status"; the two steps: "confirmo o resto"). Design in `261127-out-tasks.md`, migration of the ports in `261127-out-migration.md`. #35a (body data in `pub` by a plain `set`) withdrawn. Cases `out-01..03`, `out-pub-01`; 12 cases and 5 golden cases adapted (status, `type(x) == 'xtask'`). Full suite and 48 configurations pass. Merge into `main` approved by the author, 2026-11-27 ("Merge agora"), knowing the ports break until they migrate. The ports are NOT told: the author chose "Depois" (they find out when they build against `main`). Affected: sdl-flare, ray-lessmilk, sdl-snkrx, env-ray (`set :out` of data, 44 of 66 uses), sdl-tux (`atmos.status`, game/main.atm:102). `paper-pin` not told either. Closes #22, #33; #27 stays as it is (the `pub` lasts while the task is in scope) |
| #36 | An `emit` with a pinned value to a task of a pool that only names hold was `invalid escape : pinned table` (sdl-flare, via atmos-lang, 2026-12-02): a task of an unpinned pool had no block for the check, though the pool ends with its names | fixed on `pin`, 2026-12-02 (by the session; a defect, no change of meaning): as for the arguments of a spawn, the event is accepted up to the ceiling of the pool, whose floor rises to the block of the event, and the receivers cannot leave it (`mindepth`), so a pool that would carry the event out of its block is `invalid escape : task pinned at <the pin>`. Test `emit-pin-02`. Full suite passes |
| #37 | Report of sdl-flare on strict pin (2026-12-02, branch `exp-strict-pin` of ia-atmos/sdl-flare, 7e4c0d0; 38 runs identical, suite passes with pin on; +65 -50 in 9 files). Eight cases of an outer place that refers to an entity of a map: a hazard keeps its source; a spawn request its summoner; combat the enemy last hit; the hero the enemy under the mouse; the HUD the enemy shown (10 s, also dead); loot the enemies dead in the frame; the HUD the lists of the map; an event carries the hero to every enemy. What worked: the place keeps the task (`set :out p = e.task`, readers `p.pub`); the hero became `pin h` (`set :out` needs a pinned task); the vector of enemies became the pool (`pin es = tasks()`, `set :out hud.ens = es`); the emit to the pool needed #36; two local lists of loot back to `pin var`. Observations: (a) a place of type "task or plain table" (the source of a hazard, which may be the StatBlock of an event) has no direct form; the port wraps it in a helper that tests `r.pub != nil` and does `set :out t@k = ...` (shown to the author as a bad excerpt, sdl-flare#29), and the call site loses the rule; (b) the one-frame hand-offs are messages in disguise, but an event cannot carry an inner entity outward, so a place is needed; (c) the port thought the end of a task needed `atmos.status`: answered, `t ?? :xtask.dead` / `:xtask.dead.gone` (#35) | open, for the author: observations only, no change planned. Recommended: no change of the language for now |
| #38 | Strings escape the pin (the author, 2026-12-04, relayed by atmos-const: "dinâmicos: todos os outros. devem respeitar o pin, mesmo strings! isso ja deveria ser assim"; "quem deve resolver a questao de strings hoje ja estarem erradas é a atmos-pin"). Static: nil, booleans, numbers, tags; dynamic: everything else, strings and every `&[...]` included; frozen values are still dynamic. Today (main e96e8cb): `do { pin s = "abc" ++ tostring(n) ; set G.s = s }` passes and `G.s` is alive; a string is an immutable heap object, interned (one per contents, weak table), freed by its count, with no block, and `==` and table keys compare strings by pointer, which relies on the interning. A pin cannot finalize an object that unrelated blocks share, so strings follow the pin only if they stop being interned. Options: A, with the strings migration of atmos-strings (#6a, second step: strings as vectors, not interned, literals fresh `#7a`, `==` by identity `#8a`), where the pin rules apply with no special case; B, now, on today's strings: no interning, `==` and keys by content, tag literals kept interned, reverted later by `#8a`; C, the whole migration of atmos-strings now (tags, then strings). Coordinate with atmos-const (frozen tables, `A_KONST`, its #5a/#6a) | waiting, decided by the author 2026-12-04 ("nao. vamos aguardar"). Discussed: he wants one object per contents, shared and compared in O(1) ("nao quero dois objetos. o pin é só uma regra de escopo para o usuario entender"), so neither A nor B nor a copy at the pin. Proposed: the pin of a string lives in the reference, not in the object (a block in the padding of `AVal`): escape checks as for tables, deep pin into a holder, no dead state (nothing escapes), concatenation unpinned; the rest of pin unchanged, since a string has nothing to finalize. Not to implement until he asks Later the same day, in atmos-const (relayed by it): #20, a literal `"..."` or `&[...]` is one object per site; #19, `==` only by identity; #21 (= 3.3), a pin of such a literal only refers to it, the literal belongs to the program as a tag (no block, may escape); rejected 3.1 (block in the reference: "two mechanisms of pin") and 3.2 (a pin copies). So: literals immune to the pin, computed strings follow the pin in their object, no interning. Implementation still waits for the author For atmos plan #73: when made, on a branch from lang-next, told to atmos, merged after atmos-strings 8a+ Implemented 2026-12-04 on branch `pin-str` (from lang-next eac6f08; 2369d003, 740eeb53), after the author's "Vá em frente" and atmos#87: strings not interned (tags still are), `==` and keys by content until the strings step (atmos-strings answer: #82e, #12b and #8a in step b), a literal one constant object per site (A_KONST, `a_str_lit`), a computed string a dynamic value (`A_DYN`) under every rule of the pin, dead after its block (`:string.dead`, `invalid access : dead string` on `#`, `++`, print and conversion, the string library; `==` still compares). Tests `pin-str-01`, `pin-str-02`, `tst/rt/str`; `ATMOS_ASAN=1 make test` green; manual. Waits for atmos-strings 8a+ before atmos-lang merges it Then atmos#88 "2" (the author, 2026-12-04): string keys by identity, `==` by content; head 66cc7c08. Merged into lang-next as d155c16 by atmos-lang (ASAN green, 48 configurations; callgrind vs c4c3b5f: writes +1.9%, call +3.1%, string-heavy +10.1%). Left for a later look (not blocking): the pin walk of call.atm costs more (pin_kid, adopt_rec, pin_deep, clr_deep) with no strings Hot spots resolved (plan #73, asked by atmos): branch pin-perf dd1d1e23 from lang-next 59bc64d, A_TAG before A_STR in AType so that A_DYN is one compare; merged into lang-next as 5e44b12 (callgrind vs 59bc64d: call -3.8%, table loop -2.8%, writes -2.6%, concatenation -1.0%) |
| #39 | `unpin(t, k)` (the author, 2026-12-05, via atmos, ISSUES-atmos #129; sdl-pingus copies a text out of a pinned value: `xval.copy(head.levelname)`, `xval.copy(choice)`): take a field out of a pinned value, leaving `nil`, and give it unpinned, to be adopted outside with no copy. Discussed: semantics, deep, tasks and `pub`, frozen, slices, cost; offered the name `xval.take` and waiting for a case | implemented 2026-12-05 on branch `pin-unpin` (from lang-next 0eb0e038; e5a87ed2), the author's choice "3" (the name `unpin`) with "só deveria ser aceito para valores com uma única referência": a builtin `unpin(t, k)`; the field must be the only reference (`invalid unpin : value with more than one reference`); deep on the same terms (a held value with another reference stays pinned and keeps the floor in the block: `invalid escape` on the store outside); not a task or a pool (`invalid unpin : expected data`), not a frozen table; a static value or a literal is taken out as is; no retire of the old field. Test `unpin-01`; `ATMOS_ASAN=1 make test` green, 48 configurations; manual (Pin, Unpin; builtins). Waits for atmos-lang to merge into lang-next |

## Stable (2026-11-19)

The author declared the rules of `pin` stable, as implemented in `main`
at `8361f88` and described in `doc/manual.md` ("Lexical Memory
Management", "Pin", "Set"). No project needs to expect another migration
of the same lines. A later change that breaks programs says what
migrates (the remark of Doom and env-uv, #8).

- Two states: pinned (owned by a block) and unpinned, with a floor (what
  it holds) and a ceiling (who names it). `pin` is optional: `val` and
  `var` hold unpinned values, and `pin val` / `pin var` / a parameter
  `pin x` / `pin func` own. A bare `pin` is `pin val`.
- A store only goes where the block of the value lasts at least as long
  as the place. A pinned value never leaves its block, not even as its
  result. The pin is deep; a named value is adopted by a holder at the
  block of its name or outside, and only referenced by one inside.
- Reassigning an owned place retires the old value. The floor of an
  unpinned value may rise while only its name refers to it. An
  argument of a task that outlives its spawner has its ceiling at the
  block that ends the task.
- Without a pin, reference counting applies, and an unpinned cycle
  leaks: a cyclic structure must be pinned (#18, 2026-11-21; from
  2026-11-18 to #18, unpinned cycles were collected).
- An event with a pinned value only reaches a target attached inside
  the block of the pin. An emitted event is owned by the emit. A task
  owns its `pub` and its final value. A native declares what it holds.
  The `spawn` statement is the only implicit pin.
- `set :out place = value`: a place outside refers to a value until the
  value ends (#16b, 2026-11-21; before, until the block of the `set`
  ended). Finalized data may not be used (`invalid access : finalized
  ...`).
- `ATMOS_PIN=unchecked` (no checks, same semantics) and `ATMOS_PIN=off`
  (`pin` only for tasks and pools) (#3).

### Cases of the suite for each sentence (audit of 2026-11-20)

| Sentence | Cases (`tst/cases/`) |
|---|---|
| Pinned and unpinned, floor and ceiling | `floor-01`, `floor-02`, `ceil-01`, `pin-err-01`, `pin-err-04` to `06` |
| `pin` is optional; `val` and `var` hold unpinned values | `pin-val-01`, `pin-val-02`, `ceil-01` |
| `pin val`, `pin var`, a parameter `pin x`, `pin func` | `pin-val-01`, `par-mod-01`, `par-mod-02`, `pool-val-01` |
| A bare `pin` is `pin val` | `stable-01` |
| A store only goes where the block of the value lasts | `pin-01` to `03`, `pin-err-02`, `pin-err-03` |
| A pinned value never leaves its block | `xfer-01`, `xfer-02`, `warn-pin-01`, `warn-pin-02` |
| The pin is deep | `deep-01` to `05` |
| A named value: adopted at the block of its name or outside, referenced inside | `deep-06`, `deep-07` |
| Reassigning an owned place retires the old value | `repin-01` to `04` |
| The floor rises while only the name refers to the value | `floor-up-01` |
| An argument of a task that outlives its spawner | `deep-07` |
| A cyclic structure is pinned (an unpinned one leaks) | `cycle-01` |
| An event with a pinned value reaches a target inside the block of the pin | `emit-pin-01` |
| An emitted event is owned by the emit | `stable-01` |
| A task owns its `pub` and its final value | `stable-01`, `pin-await-01`, `deep-04` |
| A native declares what it holds | none here (it needs C): covered by `env-pico` (`tst/life`, `tst/life-loop`) |
| The `spawn` statement is the only implicit pin | `stable-01`, `task-06`, `warn-spawn-01` |
| `set :out` | `out-01`, `out-02`, `out-err-01` |
| Finalized data may not be used | `out-02` |
| An unpinned pool held by a `val` | `pool-val-01` |

## #1, as decided

- The path: the block form that restored the previous value was unsound
  with `par`; a `:weak` set needed a list of places per value; a check
  of who reads needed the owner in each pinned value; a context
  (`atmos-context`) keeps the hierarchy but does not serve a reader
  outside (the hero of Flare); the author's own form (the value born in
  the field of the outer table, plus a `defer` that sets `nil`) works
  today with no mechanism, but a reader outside keeps the value alive
  and running, silently.
- Decided: `set :out place = value` (the author chose `:out`; the other
  names were `:weak`, `:lend`, `:export`, `with`, `val place = value`).
  The place is a field or index of a table, or a variable of an outer
  block (not a pin, not a whole `pub`). No check of an escape and no
  adoption. At the end of the block of the `set`, the place goes back to
  `nil` if it still refers to the value.
- A name outside that outlives the block refers to a finalized value.
  Data that its block finalized is now marked (`A_FIN`, one more value
  of the state byte of the header, no new field): an index, a write, a
  length, an iteration, a call, and a spawn into a finalized pool raise
  `invalid access : finalized <type> pinned at f:N`. A dead task stays
  as it was.
- Measured: no cost (20 million table reads: 0.70 s before, 0.68 s
  after; binary-trees and the write loop unchanged). Tests: `out-01`,
  `out-02`, `out-err-01`.
- Not done: `set :out pub = v` (the whole `pub`); #1d (the context) is
  with `atmos-context`.

## Done on the branch `pin` (all in `main`)

- `b42c853`, `f83b46e`: the collection of cycles of unpinned values at
  the end of the block of their names (trial deletion; only the edges
  of what counting cannot free are cut; runs only after a write of a
  reference).
- `5125c9c`: `emit` with a pinned value checked by two depths, with no
  walk up the tree of tasks.
- `d9d7217`: a named value is adopted by a holder at the block of its
  name or outside; the ceiling of an argument of a task of an outer
  pool (a soundness hole).
- `8c9453c`: the warning of a pin given away sees constructors, `break`,
  `escape`, and each value of a `return`; the manual on `pin var`.
