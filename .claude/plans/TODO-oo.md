# TODO-oo: functions of the same name dispatched by tag

Session `atmos-oo`. Material: `261118-oo.md`. Cases: `261118-oo-cases.md`.

Coordination (2026-11-24): status and questions for the author go to
the session `atmos` (session_011eECohhJbc4GMpAj3yyeEo); measurements on
the ports and merges into main stay with `atmos-lang`
(`.claude/plans/261124-atmos.md`).

Idioms (2026-11-26, relayed by `atmos` as its #29, not checked in its
transcript): read `.claude/plans/IDIOMS.md` before writing Atmos; a
general rule that comes out of a review by the author goes to `atmos`.

## Index of items

Items are `#N` (standing rule in `TODO.md`); from other sessions,
`atmos-oo#N`. A number is never reused or changed.

| # | Title | State |
|---|---|---|
| #1 | Is there a case that justifies syntax, or does a table/library do for now? | decided 2026-11-19: a table for now ("Tabela por enquanto") |
| #3 | A paragraph in the manual ("User Types") with the table idiom | closed 2026-12-03 by him ("feche #3, #5 e #6"): the paragraph and the tests stay on main; the manual now points to clauses, with the table as the alternative |
| #4 | The badguys of SuperTux as the test of inheritance of behavior | done 2026-11-20 by reading the port of `sdl-tux` (`261118-oo-inherit.md`): #1 stands |
| #5 | Suggestion to `sdl-tux`: split `badguy.atm` by class as records of closures (form B of `261118-oo-inherit.md`) | closed 2026-12-03 by him ("feche #3, #5 e #6"): overtaken by the clauses (#7) and by #10, which is of `sdl-tux` |
| #6 | Whether the manual also shows inheritance (form B: a class is a function that fills a record of methods) | closed 2026-12-03 by him ("feche #3, #5 e #6"): not written; the manual shows clauses and `super` instead |
| #7 | Clauses of a function chosen by the tags of its arguments (`func f (x :T)`, one or more parameters, tasks too): a prototype | on `oo` at `9991ed1` (2026-11-25): main merged in, the manual written, suite passing; measured by `atmos-lang` on 2026-11-25 (2197 files: same diagnostics, generated C the same once globals are renumbered; no port changes); done: merged into main by `atmos-lang` as `9c6458f` (2026-11-25, "#7 sim") (`261118-oo-clauses.md`) |
| #8 | A form to call the parent clause | decided 2026-11-23 ("Super"): `super(...)`, implemented on `oo` (`0ba6917`) |
| #10 | Update the ports that can use clauses (first `sdl-tux`, `badguy.atm`; then the `collision` and the characters of SNKRX) | passed on (2026-11-26): he said `sdl-tux` does `badguy.atm` ("sim, o sdl-tux faz"); told `sdl-tux`; nothing here |
| #11 | How `super()` works for tasks (his question, via sdl-tux#24) | answered (2026-11-26); he named it `Super` for tasks, `super` for functions; prototype on branch `oo-task` (not asked for: he wanted only the answer here), `await Super()` or `spawn Super()`; suite pass=1099 with ASAN; not to be merged unless he asks |
| #12 | Clauses on `func-val` (top-level `func` as constants): the question of atmos-import (atmos-lang#166), asked by him to be sent here | answered 2026-12-02: only `set f = $clause(f, ...)` rebinds; recommended gathering the clauses of `f` at compile time, per compile unit, so `f` is final from the start; `oo-task` merges into `func-val` and passes 1165. The decision is his, in atmos-import |
| #13 | Open functions: a tag in a parameter only with `var func`/`var task` (all clauses); a clause enters the function object (a growing list), so `f`, `m.f` from an import, and `tostring` are the same function; a `var func f (v :X)` on a visible open `f` adds to it; `tostring` born open | decided 2026-12-02 ("#13 sim"): only `var` for now, see later if the mechanism is used. released 2026-12-03 ("Liberado"); implemented on branch `oo-open` (`74875e5`): every `var func`/`var task` open, a tag only with them, `var func m.f`, a visible name extended, `var func f` declared ahead at the top, `tostring` open (print and %s through it), `raw`; suite pass=1172 with ASAN; `Super` brought from `oo-task` (`16e56d1`, his "pode levar Super do oo-task para o oo-open"); measured by `atmos-lang`: only the new global `raw` breaks 6 locals in env-sdl (3), sdl-tux (2), sdl-flare (1); tostring cost fixed (`bed1faf`, +1.8%); he chose "b." (keep `raw`, the repositories rename): asked of the three sessions 2026-12-03; done in sdl-flare `3ab97e0`, env-sdl `258d5a9`, sdl-tux `97de3c8`; new measurement of `16e56d1` asked of `atmos-lang`, with the port suites and the count of `super`/`Super` as names; `super` and `Super` keywords (his "sim, torne keywords", `f34c2c1`); measured by `atmos-lang` (16e56d1 with the port suites, f34c2c1 by scan): no new diagnostic, 13 suites identical, cost +1.5% at most; main with #180 merged in (`f7d0d34`, suite 1181), re-scan of `f7d0d34`: diagnostics identical; done: merged into main by `atmos-lang` as `35d930e` (2026-12-03, "#13 sim"); atmos-iter and sdl-tux told; the merge waits for the renames, a new measurement and his approval Added by atmos-iter#32a (2026-12-03, his "A"): a constant package `raw` with the native form of each runtime function born open (`raw.next`, `raw.tostring`, and later ones as `raw.<name>`); `super(...)` in a clause of such a function is its `raw.<name>`; in a thread, which has nothing by default, a loop walks natively |
| #14 | `loop k, v in e` through an open function `iter.of(e)` that gives the step function; today's rules (table, pool, function, numbers, ranges) as its default clauses, with the fast path kept; `iter.find`/`map`/... use it too | asked 2026-12-02 (his idea: "uma função iter polimórfica para simplificar o loop, deixar menos mágico e ser extensível"); recommended yes, after #13; nothing implemented. **Handed to `atmos-iter`** (2026-12-02, "sim, passe"; unarchived for it, "Consegue desarquivar?"; there it is atmos-iter#23, put to him, with the step of `iter.of` giving `k, v` as a table does); not to be implemented before #13 is released Replaced there by atmos-iter#30a (2026-12-03): no `iter.of`; one polymorphic `next(x, k)` (`var func next (q :Queue, k)`), built-in types keep their native walk, clauses of `next` gathered at compile time into one fixed table; Confirmed by him here, 2026-12-03 ("Sim"), with one change: no compile-time fixed table; `next` is open as in #13 (born open in the runtime, clauses enter the object at run time), since we do not close inside modules. Sent to `atmos-iter`, which is to review the effect on `&` |
| #15 | Polymorphic operations (Lua metamethods vs Atmos): what `#`, `@` and `++` do on a value walked by a `next` clause (user types; views wait for atmos-iter#72). Today they see its fields, while loops, `iter.*`, `to.*` and `<++` see its walk. 15a: `++` walks by `next`, `#`/`@` raise (recommended); 15b: open `#` and `@` as functions with clauses (Lua `__len`/`__index`); 15c: as now | asked 2026-12-06 (his "Queria ver todas as operações polimorficas"); survey on lang-next 3b3af88 with atmos and atmos-iter; overtaken 2026-12-07 by atmos-iter #73d/#75c (no `next`, iterators are lazy functions, a user type gives its own iterator function): `#`, `@`, `++` and loops no longer disagree; open functions left: `to.*` only. closed 2026-12-07 (his "Sim"): `#`, `@`, `==`, arithmetic, comparison and call stay closed until a port needs one |
| #16 | `++` after atmos-iter #75c (his "Mas e ++?"). Today (lang-next 3b3af88): tables and bytes only, a function (iterator) is an error; positional members appended, named keys merged with the right one winning; the tag of the result is the right one's, else the left one's (`:A [1] ++ :B [2]` is `:B [1, 2]`), not in the manual, which also says "iterations" where it reads fields. 16a: values only (tables, bytes), iterators by `iter.chain`; same tag or one untagged keeps it, two different tags an error; manual fixed (recommended). 16b: as 16a, but the tag rule as today, documented. 16c: `F ++ G` on iterators is a lazy chain too | decided 2026-12-07: 16a (his "A"); implemented on branch `oo-concat` (`f40320c7`, from lang-next 3b3af88; tag-01 updated, concat-tag-01 new; ASAN make test and test-cfgs pass); merged into lang-next as `c9a3c42` by atmos-lang (ASAN 714/0, test-cfgs 48, callgrind 0.000% on 22 benches; no port has `++` of two tag literals); nit left: a comment line over 80 columns in `a_cat_set`; atmos and atmos-iter told |
| #9 | An `await T(...)` whose spawn fails before the task exists marked the pattern as owning a task | done: on main (`a0f6262`, taken by `atmos-lang` on 2026-11-21); the branch `oo-own` is obsolete |

## Waiting for the author


To confirm or undo when he reads:

- **#1** was re-examined against SuperTux (#4) and stands.

## Next

- If syntax is reopened: tasks and closures as clauses first (the
  methods of a badguy are closures over a task); then what is
  dispatched on (a tagged table or also a bare tag); the parent clause;
  values with no tag; one argument or several; where clauses may be
  declared; the grammar of `x :Tag` with `atmos-args`; prototypes as
  names with `atmos-pin` (`261118-oo.md`, section 4).

## Known and not done

- The branch `oo` has the prototype of #7 and #8 (parser, runtime, 10
  test cases, the manual), over main of 2026-11-25. Not done: `super`
  in tasks, local and anonymous clauses, a cache.
- The originals (C++, Lua) were not read: what is said of them comes
  from the `Class::method` comments of the ports and from memory.

## Reported and not acknowledged

- #3 as settled by the session, #4, #5, #6, #7, #8 (2026-11-20).

## Decided by the author

- #1, 2026-11-19: "Tabela por enquanto". No syntax for dispatch by tag
  now; the table idiom is what the language offers.
- #7, 2026-11-20: "ok va em frente", to the prototype of clauses with
  one or more tagged parameters, chosen by specificity, with no
  grouping and no order. Not yet an approval to merge.
- #10, 2026-11-26: "sim, o sdl-tux faz": the ports do their own rewrites.
- #13, 2026-12-03: "#13 sim", the merge of `oo-open`.
- #13, 2026-12-02: "#13 sim": clauses only with `var func`/`var task`; the clause enters
  the function object; `tostring` open. Closed groups not done ("com o
  tempo, vemos se o mecanismo foi usado").
- #14 (atmos-iter#30a), 2026-12-03: "Sim": `next(x, k)` polymorphic, open as in #13,
  with no compile-time fixed table; no closing inside modules.
- #3, #5, #6, 2026-12-03: "feche #3, #5 e #6".
- #11, 2026-11-26: `Super` for tasks, `super` for functions; this session
  only answers, the game is done in `sdl-tux`.
- #8, 2026-11-23: "Super": the parent clause is called by `super(...)`.
- #7, 2026-11-25: "#7 sim", the merge of clauses and `super` into main.
- #7, 2026-11-23: merge the clauses and update the ports that can use
  them, but wait until next week ("agora iremos aguardar").

## 2026-12-03 reply to atmos#71/#73 (features plan)

Sent: nothing pending to merge (#13 on main 35d930e; oo-task obsolete).
Follow-ups not done: no clause-choice cache; `Super()` without await/spawn
only caught at run time; `Super(a,b)` args evaluated twice. No conflict with
the order: const #8a refuses open functions, consistent with #13; whoever
removes `tostring` (#33d/#39a) must open `to.string` the same way.
Not implemented.

2026-12-04, from atmos (atmos#77): on `lang-next`, `tostring` became an open
`to.string`, and `to` is being renamed `into` (`into.string` born open,
`raw.into.string`). The notes above on `a_tostring_open`, the Clauses
section and tests clause-open-01, clause-super-01, func-val-01 apply to
`into.string`. No reply asked.

2026-12-04, asked by atmos: the three follow-ups of #13 done on branch
`oo-follow` (bcda98d, from lang-next 59bc64d), handed to atmos-lang:
clause choice cache (last choice per open function, by argument tags and
types; 0.62s -> 0.26s on 3M calls with 4 clauses), `Super(...)` outside
await/spawn a compile error, `Super(a,b)` args evaluated once.
ASAN make test and make test-cfgs pass.
Cache made 4 entries with a miss budget (8d949c2). Merged into lang-next
as 11c245d by atmos-lang: alternating 3-tag site -61%, same-tag -57..-67%,
worst case (5 tags cycling) +1.35%; port scan unchanged. #13 follow-ups
closed.

2026-12-04, atmos#98 (approved by the author, per atmos): lnx +15.5% on
lang-next. Branch `oo-next-fast` (8068739, from lang-next 5eb03ba): a call
whose arguments only the default clause can take skips the choice; cache
keyed by tag id. lnx -15.4% vs 5eb03ba (+4.9% vs main 5999a74). Handed
to atmos-lang.
Merged into lang-next as 9d0c409 by atmos-lang: lnx -12.7% (+0.9% vs
main, was +15.5%), op0 -17.6%, opn -8.7%, op1 -1.8%; op5 (5 tags cycling,
cache off) +2.1% (+3.7% vs main), accepted. #98 closed.
