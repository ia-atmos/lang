# TODO of the session `atmos-iter`

Iterators, loops and functions over iterables. Material:
`261120-iter.md` (from `atmos-lang`). Items are `#N` (standing rule of
2026-11-18): those born here are `atmos-iter#N` from other sessions.
The branch of this session is `iter`.

## Contacts

- 2026-12-02: this session works on the branch `iter2`. Correction of
  2026-12-03: `main` was not rewritten; the clone here was shallow, so
  git saw no common history. The old `iter` stays (sessions do not
  delete branches).

- 2026-11-24: coordination, status and questions for the author go to
  the session `atmos` (session_011eECohhJbc4GMpAj3yyeEo, handoff
  `261124-atmos.md`, `atmos-lang#119`); measurements on the ports and
  merges into `main` stay with `atmos-lang`. The pause of 2026-11-23 ended on
  2026-11-25 (his words, relayed by `atmos`). Nothing approved is left
  to do here; `#10` to `#13` closed on 2026-11-26.

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Where the functions over iterables live: a library `iter`, globals, or the library of each collection | Decided 2026-11-22: `#1a`, a library `iter` (his answer: "A"); on the branch `iter` |
| `#2` | What an iterable is: the library takes exactly what `loop ... in` takes; whether a user value can say how it is walked | Decided 2026-11-22: `#2a`, and ranges at once (his words: "#2a, mas pq nao aceitar intervalos ja?"); on the branch `iter` |
| `#3` | Which functions (`find`, `filter`, `map`, `any`, `all`, `count`, `fold`, more) | Decided 2026-11-22: `#3f` (his answer "F"); on the branch `iter` |
| `#4` | The element of a walk: the first variable of `loop` is the key over a table or a pool and the value over a function or a number; the library has `f(v, k)` | Decided 2026-11-22: `#4b`, `loop k, v` stays as it is (his words: "acredito que a forma atual k,v deve ser mantida pq e unica e causa menos confusao") |
| `#5` | Eager (a new vector) or lazy (an iterator), under the rules of `pin` | Decided 2026-11-22: `#5a` (his answer "A"), as on the branch |
| `#6` | The forms of `loop`: four spellings of a counter, a range as a value, a loop that builds a list | Decided 2026-11-22: `#6b` (his answer "b"); on the branch `iter`; measurement asked of `atmos-lang` |
| `#7` | Changing a table while it is walked: no rule, an element is skipped in silence | Decided 2026-11-22: the body must not change the table it walks; the implementation may assume it |
| `#8` | `val t = await :tick until find(ts, f)` (`atmos-lang#1`) keeps working, or gets another spelling | Closed: `await :tick until iter.find(ts, f)` is on `main` since `7c64f69` (`find-01`); `atmos-pool` told |
| `#10` | Whether a loop over a table separates the vector part from the other keys (as Lua's `ipairs` and `pairs`), or tables split into two types | Closed 2026-11-26: one kind of table for both, vectors and dictionaries (his words: "vamos manter so tabelas para ambos") |
| `#11` | The syntax of `#10` | Closed 2026-11-26: one kind of table for both, vectors and dictionaries (his words: "vamos manter so tabelas para ambos") |
| `#12` | Part 1 of `#10d`: how the kind of a table is known, by the content of `[...]`, by a syntax for every constructor, or by the content with a mark for the empty dictionary | Closed 2026-11-26: one kind of table for both, vectors and dictionaries (his words: "vamos manter so tabelas para ambos") |
| `#13` | Part 2 of `#10d`: the mark of `#12b`, and the names of the kinds (`:table.vector`, `:table.dict`, his "table.vector, table.xxx") for `type`, `??` and `match` | Closed 2026-11-26: one kind of table for both, vectors and dictionaries (his words: "vamos manter so tabelas para ambos") |
| `#14` | A tagged table walks its `tag` as a key (`:T [10, 20]` gives `0 1 tag`) | Decided 2026-11-22: `#14a` (the walk does not visit `tag`); on the branch `iter` |
| `#15` | Defect: a table changed while walked. Appending to its vector while its other keys are walked visits the same key again and again (an endless loop); removing a key and adding others, which compacts the hash part, skips a key that was not removed | Closed 2026-11-22 by `#7`: a walk over a changed table is undefined, not a defect |
| `#16` | `iter.keys(t)` and `iter.values(t)`, iterators over the keys only and the values only | Decided 2026-11-22: `#16a` (his answer: "a"); on the branch `iter` |
| `#17` | A more primitive form of `tag` (his musing, 2026-11-22): out of the keys, in the header of the table | Moved 2026-11-22 to a session `atmos-tag` (his words: "passe pra sessao atmos-lang e mande ela abrir uma sessao atmos-tag. iremos fazer la"); opened by `atmos-lang` as session_011eECogjajEpy59YjN42Max, material `261122-tag.md`. There he decided `atmos-tag#1b` (2026-11-22, his "B", checked in its transcript): the tag becomes a field of the header of a table, never a key. The skip of `#14a` stays on `iter` until the branch `tag-rebased` is merged, then is dropped (`atmos-tag#2a`: `t.tag` and `t@("tag")` both reach the header, no walk sees it) |
| `#18` | What else goes into `iter`: `sorted`, and the rule between `iter` (any iterable, not changed) and `vector` (changes a vector) | Decided 2026-11-22: no `sorted` (his words "sem sorted. com zip"): `iter` gains nothing from `vector` |
| `#19` | `iter.zip` and `iter.enumerate` | Decided 2026-11-22: `iter.zip`, no `enumerate`; on the branch `iter` |
| `#20` | `loop in 10 {...}`, a loop with no variable (his question, 2026-11-22) | It works today (the grammar is `ID*`); the ports write `loop _ in` 83 times in Pingus and SNKRX, `loop in` 0; an example added to the manual on the branch `iter`. Decided 2026-11-22 (his "sim para ambos"): the ports write `loop in n` instead of `loop _ in n`; `atmos-lang` tells them |
| `#21` | Reading of `#7`: assigning an existing key while walking a table is allowed, adding or removing is not | Decided 2026-11-22: `#21a`; stated in the manual, case `loop-set-01` |
| `#22` | `iter.map` with a result `nil`: left out (on `main`), an error, or positions kept | Decided 2026-11-22: `#22b`, an error (`invalid result to 'map' : unexpected nil`); case `iter-err-06` |
| `#23` | A polymorphic `iter.of(e)` behind `loop ... in e` and the functions of `iter`, extensible by clauses (`atmos-oo#14`, handed over 2026-12-02) | Put to him on 2026-12-02, recommended `#23a`; not to be implemented before `atmos-oo#13` is released |
| `#24` | Lazy `map`, `filter` (and the like) as views walked through `iter.of` | Decided with `#26` on 2026-12-03 (views on the branch `iter3`, before `#30a`: native views, no clauses needed) |
| `#25` | The protocol of `#23` out of the module, a global like `print` (his "mais facil retirar do modulo como uma funcao especial tipo print"): its name | Decided 2026-12-02 `#25a` (`walk`), then replaced the same day by `#30a` (a polymorphic `next`) |
| `#26` | The layout of the functions over walkables: sources, lazy adapters, sinks; one module or submodules; against `string` and `vector` | Decided 2026-12-03: lazy (his "sim lazy"), revising `#5a`; on the branch `iter3` (`7f0db21`): `iter.map`/`iter.filter` give views (walked by `a_next` with the position of their collection, walkable again, an error if called), `vector.of(xs)` the snapshot; `make test` with ASAN passes; measured by `atmos-lang` (2026-12-03): 6 sites in 3 repositories, 4 need `vector.of` (sdl-snxkx `src/save.atm:67`, `:71`, saved with `X.dump`; pico-slides `src/slides.atm:924`, `:1188`, indexed, and `:1188` has effects that would rerun on each walk), each caught by a test of the port; pico-frescogo `radar.atm:86` walked once, fine; merge approved 2026-12-03 ("Sim"); merged by `atmos-lang` on `main` as `e5f79c7` (ASAN, 48 configurations); sdl-snxkx and pico-slides asked to wrap their 4 sites in `vector.of` |
| `#27` | `walk` with one argument; a file walks its lines natively; named sources stay (`io.lines`, `iter.keys`, `string.split`) | Decided 2026-12-02: `#27a` (his "faz mais sentido ter construtores fora mesmo") |
| `#28` | Whether any dynamic value can be tagged (today only tables), for `walk` and clauses in general | His idea `tag(v)` get, `tag(v, :T)` set; he said "pode mandar" (2026-12-02); `atmos-tag` is archived, so routed by him to `atmos-lang`, which answered him there as `atmos-lang#180` (relayed by `atmos`, 2026-12-03): no tags on numbers, booleans or strings; natives by their C `kind` at no cost (recommended there); functions and tasks would need the tag in the object header (+4 bytes per non-table, -16 per table), set at creation only; clauses already match type names (`:table`, `:string`, `:native`). Moved there |
| `#29` | A loop over a string, today an error (his "pq string nao pode hoje em loop? parece simples e sem problemas"): `#29a` index and byte code, as `string.byte` and as `atmos-strings#2b` plans `s@i`; `#29b` index and a string of one byte | Decided 2026-12-02: `#29b` (his "#29b, pq seria a? pensando em string hoje, o q o usuario quer?"); on the branch `iter2` (`c954b57`); measured by `atmos-lang` on 2026-12-03 (runtime only, the ports' C cannot change; no port relies on the error; lang, env-uv, env-pico pass); merge approved 2026-12-03 ("sim, pode fazer o merge do #29b"); `iter2` at `567e8ba` with the latest `main`, `make test` with ASAN passes; merged by `atmos-lang` on `main` as `88901ab` (ASAN, 48 configurations); ports told |
| `#30` | The minimum between `walk` and `next`: one polymorphic `next(x, k)` instead of `walk` (his "qual seria o minimo entre walk, next? da pra ter um next polimorfica e resolver tudo? talvez o loop teria que ser o for generico de lua?") | Decided 2026-12-02: `#30a` (his "#30a mas ainda quero discutir"): one polymorphic `next(x, k)`, open by clauses; `walk` (`#25a`) dropped; implemented 2026-12-03 on the branch `next`, from `oo-open` (`atmos-oo#13`, released by him: "Liberado", checked), `make test` with ASAN passes; measured by `atmos-lang`: the ports' C unchanged; with `oo-open` `bed1faf` merged and the clause path out of line (`5c48b7b`), callgrind here against `oo-open` built the same way: a table loop +1.9%, an explicit `next(t, k)` +7.4% (the dispatch of an open function); merge approved 2026-12-03 ("Sim"), `next` at `bd0aa0c`; `oo-open` merged as `35d930e`; the approved part moved to the branch `next-open` (`1470cdc`, with `main`), sent to `atmos-lang` to merge (the branch `next` has later, unapproved commits: `#37a`, `#39a`); confirmed by him in `atmos-oo` on 2026-12-03 with one change (checked in its transcript: "nao vamos fazer a ideia de fechar dentro de modulos, certo?", then "Sim"): no table of clauses fixed at compile time; `next` is an open function as in `atmos-oo#13`, born open in the runtime, clauses added at run time from any module; implemented on `next-open`; merged by `atmos-lang` on `main` as `5dc71d1` (2026-12-03, `make test` passes: cases 606, golden 443) |
| `#31` | With `next` open (`#30a` as changed), `next` is a `var`, not constant: what that means for `&` and threads | His idea (2026-12-03): "a next nem existiria na thread pq eu nao consigo passar ela pra dentro, certo? a minha ideia era thread nao ter nada por padrao. sendo assim, poderia ter uma funcao raw_next?"; decided 2026-12-03 as `#31d` with the name of `#32a`: `raw.next`; confirmed by him in `atmos` 2026-12-03 (checked in its transcript: "Claro que dentro de threads pode ser percorrido diferente, basta documentar"): a loop in a thread (and in a constant) walks natively with `raw.next`, ignoring a `next` clause; an implicit `loop ... in` does not make a function open, only an explicit `next` or `to.*`; the manual of `next` must say so |
| `#32` | A package `raw.*` for the native forms of the functions born open (`next` by `#30a`, `tostring` by `atmos-oo#13`) | His question on 2026-12-03 ("tem outras raw? seria o caso de um pacote raw.*?"); Decided 2026-12-03: `#32a` (his answer "A"): `raw.next`, `raw.tostring`, and any function born open gets `raw.<name>`; the package is constant; not implemented (waits for `atmos-oo#13`); told `atmos-oo` and `atmos` |
| `#33` | The name of the snapshot: `vector.of` (on `iter3`), `tovector`, or a module `to.*`, polymorphic, with raw forms | His answer (2026-12-03): "a ideia e mudar tudo para to.*. quais seriam todos? ... nao e so stream que vira vector ... interessante ser polimorfico?"; Decided 2026-12-03: `#33d` (his "#33d"), a module `to`, open, with `raw.to`; not implemented ("ainda precisamos fechar antes de comecar"); revised 2026-12-04 by `atmos#77` (his "#77 1" in `atmos`, checked): the module is named `into` (`into.string`, `into.number`, `into.vector`, `into.table`, later `into.tag`; `raw.into.*`), since `to` collides with about 55 locals and parameters in the ports under `atmos-lang#178` (`into` with about 6); merged into `lang-next` as `e194847` (ASAN green; no `into` collision in the ports) |
| `#34` | Events and the walks: pull (`next`, `iter`) against push (`emit`, `loop on`); whether a push source enters `iter` | His question on 2026-12-03; discussion, nothing proposed to change |
| `#35` | Names and types of the parts of a walk: views of `map`/`filter` are functions today; the vocabulary (source, adapter or combinator, sink; or streams) | Decided 2026-12-03: `#35a` with his words "source, combinator, sink"; not implemented |
| `#36` | What iteration, iterator and iterable are; whether there is a tag `:iterable` | Decided 2026-12-03: `#36a` (his "sim"): no tag `:iterable`; iterable is what `next` walks (a capability), an iterator a stateful function walked once, an iteration the walk |
| `#37` | What a combinator gives (a view): a tagged table walked by a native clause of `next`, its tag, and which sources become views too | Decided 2026-12-03: `#37a` (his "a"): a combinator gives a tagged table (`:iter.map`, `:iter.filter`, `:iter.keys`, `:iter.values`, `:iter.fields`) walked by a native clause of `next`, walkable again; `:iter.values` gives the element first; `zip` stays a closure; implemented on the branch `next` (`29ad2a0`): walked natively by `a_next` with the position of their collection (one test per step on a tagged table), an explicit `next` over one is an error (stated in the manual); ASAN passes |
| `#38` | The migration of the ports for `to.*` and the rest: breaking, one environment or project at a time (his "iremos fazer mudancas que quebram ... um env/projeto de cada vez") | Decided 2026-12-03: `#38b` (his "B"): the merge removes the old names at once; each port is migrated in its turn |
| `#39` | The set of `to.*` (`#33d`) and what goes: `to.string`, `to.number`, `to.vector`, `to.table` now, `to.tag` with the tag type; `raw.to.*`; `tostring`, `tonumber`, `vector.of` removed | Decided 2026-12-03: `#39a` (his "#39a, mas quero abrir uma sessao atmos-libs para discutir de forma mais geral as libs padrao"); implemented on the branch `next` (`8b48cee`): `to` with `string`, `number`, `vector`, `table`, open, natives in `raw.to`; `tostring`, `tonumber`, `vector.of`, `raw.tostring` removed; lang's own tests and manual migrated, ASAN passes; the ports break (34 files with `tostring`, 12 with `tonumber` in 4 clones), to migrate one by one (`#38`); material for `atmos-libs` in `261203-libs.md`, opened by `atmos` as `atmos-libs` (session_011eECoi25xCHU1yqM5yj6FY), which knows this session keeps `next`, `iter` and `to.*`; revised 2026-12-04 by `atmos#77` (his "#77 1" in `atmos`, checked): the module is named `into` (`into.string`, `into.number`, `into.vector`, `into.table`, later `into.tag`; `raw.into.*`), since `to` collides with about 55 locals and parameters in the ports under `atmos-lang#178` (`into` with about 6); merged into `lang-next` as `e194847` (ASAN green; no `into` collision in the ports) |
| `#40` | Map and filter in place (a sink that writes over the original) | His question on 2026-12-03 ("como fazer map, filter inplace? ou seja um sink que sobrescreve o original"); `#40a`/`#40b` missed it ("minha pergunta nao foi essa"); put again as `#40c`; decided 2026-12-03: `#40c`, and his correction of the session's reading: "nao e o contrario. a linguagem nao se preocupa e faz cegamente o inplace. nao e assim em um loop qd o programador mexe na tabela?": the sink writes into the destination as it walks, with no snapshot; the rules of `#44a` apply as to a loop (a chain that would write ahead of what it reads is undefined); at the end the destination keeps only what was written; not implemented |
| `#41` | `zip` as a tagged table too: two positions in one slot (a small table per walk) | Decided 2026-12-03: `#41a` (his "#41a"); revised by `#51a` (the two positions were a hidden cursor, not pure) |
| `#42` | What is a source: the iterable value itself; `keys`, `values`, `fields`, `zip` are combinators; the tags of the results (`:iter.*` against a `:Iterable`) | Decided 2026-12-03: `#42a` (his "#42a"): a source is the iterable value; `keys`, `values`, `fields`, `zip` are combinators; tags stay `:iter.*` |
| `#43` | `next` as a global or `iter.next` | Decided 2026-12-03: `#43a` (his "#43a"): `next` stays global |
| `#44` | The rule of `#7` corrected (his "#7 e falso. o proprio lua permite isso. a regra deveria ser criar ou remover chaves ou indices nao?"): as in Lua, a loop may assign or clear existing keys, not create (nor move, `vector.insert`/`remove`) | Decided 2026-12-03: `#44a` (his "#44a"); on the branch `walk-clear`: on `main` clearing the last index skipped the other keys (`[1,2,3,x,y]`, clear `@2` at 2: `x` skipped); fixed by a bit for positions in the other keys |
| `#45` | An explicit `next(t, k)` with the current key just cleared: today an error (the key is gone), while a loop keeps its position; keep a cleared key in the other keys until the next rehash (as Lua's dead keys), and a cleared last index continues into the other keys | His question on 2026-12-03 ("pq next nao guarda? ... nao seria o caso de levar isso pra next?"); decided 2026-12-03: `#45a` (his "#45a"); not implemented |
| `#46` | One sink for tables (his "o controle do que chega ate to.vector poderia ser anterior ... to.table deveria funcionar para todos os casos normais ... combinador poderia ajeitar os casos menos comuns"): `to.table` puts positional members in sequence (integer keys, renumbered, or the members of an element-first iterable) and keeps named keys, the rule of `++`; `to.vector` removed | Decided 2026-12-03: `#46a` (his "#46a"); revised the same day by `#50a`: `to.vector` stays and renumbers, `to.table` is strict; not implemented |
| `#47` | A combinator that renumbers, the key of each member replaced by its position in the walk (`iter.indexed`, Python/Rust `enumerate`), from pico-slides#109: after a lazy `filter`, `map` gets the original key (nil over a range `#n`), so a count of the kept items needs a snapshot | Put to him on 2026-12-03 with the table of what each function passes on; recommended `#47a`; left for later by `#50a` (a combinator that renumbers is not pure: `next(indexed, k)` cannot find where its source stopped); a homemade counter in a closure does it, stateful, as an iterator |
| `#48` | The protocol of `next`: what it must receive and give. Today the first value is both the state passed back and the key shown (as in Lua), so a number or an iterator has its element as the state and no value, and `iter` swaps for them ("element first"); `filter` must keep the key because it is the state of its source; a combinator that changes the key (`indexed`) or has two sources (`zip`) needs a state of its own. `#48a` keep (Lua); `#48b` separate the state: `next(x, s)` gives `s2, k, v`, every iterable has a key and a value (a number `i, i`, an iterator a count and its value), the loop hides `s` | His ten questions of 2026-12-03; then his rule "recebe x,k (nil significa inicio); devolve k' e mais o que quiser (nil significa fim)" and "quero entender se essa regra e completa": complete for a loop, not for combinators, which need to know which value is the value; `#48c` added: a third rule, the second value is the value, and when there is none it is `k'` itself (a number gives `i, i`, an iterator of one result `a, a`); recommended `#48c`; then his framing ("o consumidor chama next de alguem ... o que ele faz dentro e irrelevante para o protocolo"): `#48d`, the protocol is his two rules (receives `x, k`, nil the start, the same `k` gives the same answer; gives `k'` and more, nil the end), each combinator documents what it reads and gives; he leans to `#48d` but first asked whether `filter` can renumber (`#49`); decided 2026-12-03: `#48d` (his "#48d", then `#49`/`#50` settled his condition: no combinator renumbers) |
| `#49` | A `filter` that renumbers (his sketch: `x -> filter -> to.table`: filter asks `next(x, nil)`, gets `0, a`, fails, asks `next(x, 0)`, gets `1, b`, passes, gives `0, b`). Possible: the second call `next(filter, 0)` must find where `x` stopped; by the pure rule only by walking `x` again (quadratic), or with a composite `k'`; the loop and the sinks keep a hidden cursor, so the native walk renumbers at no cost. Which keys: those of the vector part (`0..#x-1`) and the elements of one-value sources, renumbered among themselves; named keys and sparse numbers kept. Then `to.table` can be strict and pico-slides needs no `indexed` | Put to him on 2026-12-03, recommended `#49a`; his "nenhuma solucao e pura" (a composite `k'` neither: the loop would show a table as the key); closed as `#49b` by `#50a`: `filter` keeps keys |
| `#50` | Who renumbers (his "me parece que a mais certa e o sink fazer isso, ja que ninguem chama o next dele ... agora o to.vector faz sentido"): combinators keep keys; `to.vector` gives the elements in walk order at `0, 1, 2...`; `to.table` keeps exactly the keys it gets. `#50b` the same plus `iter.indexed` now. pico-slides#109: `-> to.vector` before `map` (a snapshot, as today), or a counter in a closure (his "podem existir solucoes caseiras que usam combinadores stateful"), or a `loop` | Decided 2026-12-03: `#50a` (his "a"); revises `#46a`, closes `#49` as `#49b`, leaves `#47` for later; not implemented |
| `#51` | A pure `zip` (his "o zip em particular, como pode funcionar de maneira pura?"): `#41a` kept both positions in a hidden cursor. `#51a` composite `k' = [ka, kb]` then `a, b`, any source, a small table per step (`loop _, a, b in iter.zip(xs, ys)`); `#51b` by index `k' = i`, indexable sources only; `#51c` keep `#41a`; `#51d` drop `zip` | Decided 2026-12-03: `#51a` (his "A"); revises `#41a`; not implemented |
| `#52` | `iter.values` is not pure: its `k'` is the value, so `next(values, v)` cannot find the position (values may repeat). `#52a` drop it (`loop _, v in t`); `#52b` composite `k' = [k, v]`; `#52c` keep it impure | Decided 2026-12-03: `#52a`, by his remark "values seria um sink, mas parece exatamente igual ao vector": as a sink it is `to.vector`; `iter.values` removed; not implemented |
| `#53` | The pure `zip` of `#51a` gives three values (`[ka, kb]`, `a`, `b`), and a loop fills only two names today. `#53a` a loop takes a third name (a path of its own for three names; one or two names unchanged); `#53b` the value is the pair `[a, b]` (two tables per step, no change to the loop); `#53c` keep `zip` as an iterator until decided | Put to him on 2026-12-03, recommended `#53a`; his "Loop poderia aceitar quantos fossem?" (in `atmos`, checked) added `#53d`, N names; evaluated (protocol unchanged: his rule 2 already gives `k'` and more); decided 2026-12-03: `#53d` (his "#53 1" in `atmos`, checked): a loop takes N names as multiple returns, the first goes back to `next`, missing ones nil; `zip` of N iterables gives `[k1, k2, ...]` then the elements; `filter` passes all values on, `map` gives the key and one result, functions get `f(v, k, ...)`; implemented on `iter-next` (`915a7fb`, `5391e43`): loops of one or two names generate the same C; callgrind, 100k steps: table loop, function loop and the program without loops unchanged (+415 instructions in all), a 3-name zip 1475 instructions a step against 687 for the old closure zip (the table of keys per step); `iter-next` merged into `lang-next` as `828b933` by `atmos-lang` (2026-12-03, ASAN green); `atmos-lang` raised with `atmos` that the name `to` (a common parameter, e.g. env-sdl `music(path, loops, from, to)`) now hides the module `to` by `atmos-lang#178` |
| `#55` | The views as clauses of the open `next`: each subtag (`:iter.map`, `:iter.filter`, `:iter.keys`, `:iter.fields`, `:iter.zip`) gets a pure clause, so an explicit `next(vs, k)` works (`#37a` made it an error); loops and `iter` keep the native walk. `#54` (subtag by operation `#54a`, or by source type `#54b`) is closed by it as `#54a` | Decided 2026-12-04: `#55a` (his "#55a"); not implemented; his doubt on 2026-12-05: "estou na duvida se os iter devem ser stateful ou nao" |
| `#56` | `map` over a source whose element is its key (a number, a range, a function): it changes the key, so `next(vs, k)` cannot find where the source stopped. `#56a` `map` keeps the key of the source and gives the result after it (`iter.map(3, f)` gives `0, f(0)`, `1, f(1)`...), as `#53d` says; sinks unchanged; a one-name loop over it sees the key (`loop _, x in` for the result); `#56b` it keeps changing the key and an explicit `next` over it raises | Decided 2026-12-05: `#56a` (his "A."); not implemented |
| `#57` | Views with or without state: `#57a` without (as now: a view is a description walked again, pure `next`); `#57b` with (one-use iterators, cheaper); `#57c` both, with a cursor | His answer 2026-12-05, three rules: "1. O loop nao deve guardar nada, deve confiar 2. Todos usam o protocolo correto que exige que a chave percorra a cadeia inteira 3. Os valores apos a chave podem ser modificados": without state, `#57a`; a combinator keeps the key of its source, or builds it from the keys of its sources (`zip`); the values after the key may change. Session's notes, to be confirmed: the runtime may keep a position as a shortcut when it gives the same result as `next(x, k)` (tables, after `#45a`); a function iterator stays stateful (the loop calls it with no key) |
| `#58` | The key of a pool under rule 1 of `#57`: today the position among the live tasks, which shifts when a task ends during a walk. `#58a` the key is the task itself (`next(pool, t)` finds `t`, gives the next live one); `#58b` the spawn number; `#58c` the pool stays an exception with a hidden position | Decided 2026-12-05: `#58a` (his "#58a poderia dar indice depois?"); breaks `loop i, t in ts` (becomes `loop t, i in ts`); not implemented |
| `#59` | The index after the task of `#58a`: `#59a` the position among the live tasks at that step; `#59b` the spawn number of the task (fixed, with holes when tasks end) | Decided 2026-12-05: `#59b` (his "B"); revised the same day, after `#60` (a count of the steps of a loop: by hand `#60a`, or a loop form `#60b`): no index at all (his "acho que pode simplesmente nao ter o i"): a pool gives only the task, its key (`loop t in ts`); a count is written by hand; `#60` closed with it; not implemented |
| `#61` | The key of a function iterator (his idea: a stateful iterator answers `true` as its key, and is always called again with `true`). `#61a` as now: its first value is the element and stands as the key, which `next` ignores; `#61b` the iterator returns `true, values...`; `#61c` the runtime presents a function's values as `true, values...`. His "julgue sem considerar codigo legado": the session recommended `#61b` with two extensions: `next(f, k)` calls `f(k)` (a function is its own `next`: a stateful one ignores `k` and answers `true`, a pure one uses it), and the element of a step is its value if it has one, else its key (no list of types where the element is the key) | Decided 2026-12-05: `#61b` with both extensions (his "#61b"); breaks every loop over an iterator (`loop _, v in f`) and every hand-written iterator (`(true, v)`); not implemented |
| `#62` | `iter.random(seed)` (his question 3: "faz sentido iter.random(seed)? se sim, pode eliminar math.random?"): a pseudo-random generator is a pure function of its state, so it is a pure, infinite source whose key is the state: `next(rs, s)` gives the next state and its number. `#62a` add `iter.random(seed [, a, b])` (integers in `[a, b)`, exclusive by `atmos-slices#14b`) and keep `math.random`, both on the same generator; `#62b` only `iter.random` (each draw carries its state by hand); `#62c` neither | Decided 2026-12-05: `#62a` (his "A"); `math.random` stays for a draw in an expression, as "a `next` whose state is kept for you"; not implemented |
| `#63` | What else for `iter` (his question 4), by the rules of `#57`: `#63a` `until`, `chain`, `count`, `reverse`; `#63b` only `until` and `count`; `#63c` none | Decided 2026-12-05: `#63a` (his "#63a: take, drop, first tb?"), plus `drop(xs, n)` (pure: only the first `next` skips; his "drop ok") and `first` (his "pode entao renomear iter.find -> iter.first?": `iter.find` renamed `iter.first(xs [, f])`); `chain` builds a composite key `[i, k]`, which waits on `#65`; not implemented |
| `#64` | `take(xs, n)`: pure only with a composite key `[i, k]` (`#64a`), or none (`#64b`, `iter.zip(n, xs)` / `until`) | Kept pending by him ("ficam pendentes na sua lista pra guardar: take, zip, indexed"); decided 2026-12-05 with `#65`, `#67d`: `take(xs, n)` with the key `[i, k]`, and by `#68a` also `take(xs, f)` (while `f`) |
| `#65` | No composite key in the standard library, as a rule (his "remover iter.zip e nao deixar nenhum com chave composta? como uma regra da stdlib?"): `zip` (`#51a`), `take` (`#64`), `chain` (`#63a`) and `indexed` (`#47`) all need one | Kept pending by him: take, zip, indexed; decided 2026-12-05 (his "#68a, #67d, #65 tudo como sugerido"): composite keys are allowed, since `#67d` makes them cheap; `zip`, `take`, `chain`, `index` (was `indexed`, `#47`), and also `flatten(xs [, f])` (key `[k, k2]`) and `cycle(xs)` (key `[lap, k]`); still out by rule 1: `unique`, `window` |
| `#66` | A pool, a number and a range give each member as the key and also as the value, `(k, k)` (`atmos#130b`, the author in `atmos`, checked: "isso vale pra qq iterador cuja chave e o valor? ... o usuario espera haver um ... para trabalhar. a chave ele nao muda", then "sim") | Implemented on the branch `iter-kk` (`cd4a872b`, from `lang-next` `7d8a26cb`) |
| `#67` | The cost of a composite key (his "no caso das chaves compostas, que sao tabelas, o next nao poderia reusar elas a cada passo?"): reusing the table breaks rule 1 of the protocol when the key is kept. `#67a` do not build the key when nothing uses it (a loop whose first name is `_`, a sink with no function); `#67b` reuse the table in a loop only (a kept key changes silently); `#67c` nothing | Pending with `#64`/`#65` (his "Ack"); his "e se pensarmos que a regra do iter se refere ao valor pleno fotografado? ... teria algum problema pratico em fazer a chave mutavel?" added `#67d`: a composite key is mutable, one table per walk (`next(z, nil)` creates it, `next(z, k)` updates `k` and returns it), none when the first name of a loop is `_`; the key of a step is valid until the next step; `into.table` refuses a composite key; decided 2026-12-05: `#67d` |
| `#68` | One grammar per role (his "seria interessante usar a mesma regra gramatical em todos (separados por) source,combinator,sink?"): sources are nouns (`keys`, `fields`, `random`), combinators verbs (`map`, `filter`, `zip`, `chain`, `take`, `drop`, `cycle`, `reverse`, `flatten`, `index`), sinks their result or a quantifier (`first`, `count`, `sum`, `min`, `max`, `any`, `all`). `#68a` with `flat` as `flatten`, `indexed` as `index`, `until` folded into `take(xs, f)` / `drop(xs, f)`, `fold` the one exception; `#68b` no exception; `#68c` no rule | Decided 2026-12-05: `#68a` (his "#68a, #67d, #65 tudo como sugerido"); then asked for another name for `fold` (`#69`); not implemented |
| `#69` | Another name for `fold` under `#68a` (his "outro nome para fold?", "e acc?", "teria algum subst para fold?"): `aggregate` (`#69a`), `total` (`#69b`), keep `fold` as the exception (`#69c`), `acc` (`#69d`), or `fold` read as a noun, "the fold of xs" as "the sum of xs" (`#69e`) | Decided 2026-12-05: `#69e` (his "#69e"): `fold` stays, and `#68a` has no exception |
| `#70` | His question 5 ("qual o tipo de source,combinator,sink mesmo?"): a source is any value `next` walks (no type `:iterable`, `#36a`); a combinator takes an iterable and gives a view, a table tagged `:iter.<name>`, itself a source; a sink gives a final value; a range `(a, b, s)` is three arguments, not a value. By type `keys` and `fields` are combinators (`#42a`), yet `#68a` named them as sources. `#70a` keep them as nouns: the grammar of `#68a` follows what is read ("the keys of t"), the type stays a view; `#70b` verbs | Decided 2026-12-05: `#70a` (his "#70a") |
| `#71` | The startup of every program grew from 510k to 565k instructions (`atmos-lang`, lang-next `55e3bff`), building `iter` at init; `#71a` leave it, `#71b` build `iter` on first use | His answer 2026-12-05: "1. e se usassemos o import? 2. isso resolveria o problema de xis,xto,raw,etc que podem conflitar com nomes de vars, mesmo qd nao sao usados 3. como diferenciar stdlib de arquivo? 4. seria tabelas normais mesmo? 5. qto mais respeitar as regras normais e expectativas, melhor / acho que pode mandar direto pra sessao atmos-libs"; sent to `atmos-libs` (its `#30`); decided there 2026-12-05: `atmos-libs#30a`: the standard libraries become modules, `import iter` declares `iter`, built (functions, tags, clauses of `next`) at the first import, so a program that does not import it pays nothing at startup; scheduled by `atmos`; not implemented |
| `#72` | A type for the views (from `atmos#151`, the review Q14, decided there `#151a` for now: the manual warns; his "acho que iremos precisar de um tipo 'iter'? Avise a sessao atmos-iter para discutirmos as opcoes la"): a view is a tagged table (`#37a`, `#55a`), so `#vs` is the size of its table and `vs@0` its source. `#72a` a runtime type `iter` (as `A_SLICE`): `type` gives `:iter`, `#` and `@` raise, `??` by its tag (`:iter.map`...), print as the call, `next`/loops/`xto.*` unchanged; `#72b` keep tables, `#` and `@` raise on a view tag; `#72c` as now (`#151a`) | Put to him on 2026-12-06, recommended `#72a`; then `#72d` (views as pure closures of `k`) and his turn to a simpler model, `#73`-`#75` |
| `#73` | The protocol of iterators, after `#72` (his "Se vai marcar pra closure, entao tb poderia abrir mao totalmente da pureza do next? ... O loop e sinks simplesmente chamam uma f() cegamente", "iter.kv(t) -> iter.map(f) -> iter.filter(g) / A minha ideia era esse encadeamento retornar um F lazy") | Agreed 2026-12-07 (his "Sim"): `#73d`, a chain returns a lazy `F`, used once; each stage gets exactly what the previous returns, `map(F, f) = \{ f(F()) }`, `filter(F, g)` the values of `F()` for which `g(...)` holds; loops and sinks call `F()` with no key; to walk again, a function that builds the chain; revises `#48d`, `#55a`, `#57`, `#61b`, `#65`, `#67d` (no composite keys, no `true` key) |
| `#74` | A collection given to a combinator: `#74a` an explicit source always; `#74b` default as the loop gives it | Decided 2026-12-07: `#74a` (his "A"): a combinator given a collection raises an error; the source is always explicit |
| `#75` | Whether `next` exists: `#75a` open for collections; `#75b` native only; `#75c` none | Decided 2026-12-07: `#75c` (his "Ficariam iter.* primitivos em vez do next", "Sim"): no `next`, no `raw.next`, no clauses; primitive sources in `iter` (which ones, to decide); a loop over a collection is sugar for its default source; then his "Gostaria de dividir iter em 3 subs" |
| `#76` | Split `iter` in three (his "Gostaria de dividir iter em 3 subs") | Decided 2026-12-07: `iter.source` (a collection to an `F`), `iter.pipe` (an `F` to an `F`, his "Pipe"), `iter.sink` (an `F` to a value); `to.*` stays (his "to.* Ok"); note from `atmos-oo` (its `#16a`, branch `oo-concat`): the manual, section Concatenation, points to `iter.chain` for joining iterators: when implementing, it becomes `iter.pipe.chain` |
| `#77` | The contents (proposed 2026-12-07, open in parts): `iter.source`: `kv`, `k`, `v`, `iv` (vector part), `i`, `nv` (named keys, was `fields`), `n`, `range(a, b [, s])`, `reverse(v)`, `random(seed [, a, b])`, `cycle(t)`, `repeat(x)`, `split(v, sep)`; `iter.pipe`: `map`, `filter`, `take`, `drop`, `zip`, `chain`, `index`, `flatten`, `join`; `iter.sink`: `first`, `count`, `sum`, `min`, `max`, `any`, `all`, `fold`; `to`: `string`, `number`, `tag`, `bytes`, `vector(F)`, `table(F)`. Iterators carry no tag (his "Sim": any function that ends with nil is one). `to.table(F)`: `t[k] = v` from each step. `to.vector(F)`: `#77a` one form, the first value of each step appended at `0, 1, 2...`; `#77b` also `i, v` steps placed at `i`, an error if `i` skips | Decided 2026-12-07: no tags; `#77a` (his "A"); the source names `k`, `v`, `iv`, `i`, `nv`, `n` proposed, not confirmed |
| `#78` | The source of the named fields: `#78a` `nv` only; `#78b` none (a filter); `#78c` `nv` and `n` | Decided 2026-12-07: `#78c` (his "C"); the names `kv`, `k`, `v`, `iv`, `i`, `nv`, `n` confirmed with it |
| `#79` | The default source of a loop: table `kv`, string `kv` (index, byte), pool `v`, number and range `range`; `#79a` one value for pools and numbers (`#130b` revised); `#79b` keep `(t, t)`, `(i, i)` | Decided 2026-12-07: `#79a` (his "A", and "nao existe quebrar, estamos no modo break things": breaking changes weigh nothing in the recommendations) |
| `#80` | `iter.pipe.index`: the counter before the values of the step (`#80a`, `i, k, v`) or after (`#80b`) | Decided 2026-12-07: `#80a` (his "A") |
| `#81` | Pipes over push streams (his "como transformar um pull stream para push? de modo que eu possa usar loop on"; then "B": pipes on `loop on`, not a buffered source). The loop drives both: pull gets the next element with `F()`, push with an await; then it feeds the same stages, which take one element and give 0, 1 or more, or the end (transducers; his "No fim, os dois sao pull, mas o loop controla os passos do pull, nao?": yes). `take(n)`, `take(f)`, `zip` end the loop; `map`, `filter`, `drop`, `index` never. Events are joined by the pattern (`<:Key || :Mouse>`, or a hierarchical tag); timing (debounce, combineLatest...) stays with tasks and `par` | Decided 2026-12-08: `#81a` (his "A"): stages as transducers, the same for pull and push (revises the shape of `#73d`: `map` no longer calls `F()`); syntax: the pattern between `<>` then `->` (his "<>"): `loop x on <:Item> -> iter.pipe.filter(g) {...}`; not implemented. Revised 2026-12-09 (his "manda a decisao pro atmos-await entao"): pull and push separate, each with its own rules; `iter.pipe` stays pull (iter-pull); a new `iter.push` (transducers, `:more`/`:end`) with map, filter, take, drop, index, scan, dedup, slide; no zip/chain in push; the pattern is the push source; no push sinks for now (`await` with stages is `first`); a `->` after a pattern looks bare names up in `iter.push`; handed to atmos-await |
| `#82` | More stages (his question 1, one at a time): `scan(acc, f)` (his "Sim"); `dedup` | Decided 2026-12-08: `scan`; `dedup(mode [, f])` with the mode required, `:seq` (consecutive repeats, as Rust and Unix `uniq`) or `:all` (every repeat), no default (his "dedup([:all, :seq], ...) sem default?") |
| `#83` | The neighbours of each element (`pairwise`, `windows`): `#83a` `slide(n)`, a verb; `#83b` `pairs` | Decided 2026-12-08: `#83a` (his "A"); `last` skipped (his "pula esse"); then he asked for a review of `iter.*` against Haskell's library |
| `#84` | The predicate of patterns (`until c`) filters, while `until c` in a loop ends it (his "estou cogitando retirar o until em favor do filter/map"). `#84a` rename it (`when`); `#84b` remove it; `#84c` keep; `#84d` his idea: after a pattern, `->` starts stages (`await :X -> filter(c)`, `loop x on :Key -> filter(c) -> take(3)`), the pattern `until` goes, `<>` no longer needed, a counted pattern `(3, :X)` is `:X -> drop(2)`; an expression with `->` inside a pattern needs parentheses; an `await` ends at the first element out of its stages | Decided 2026-12-08 with `#85` (`#84d`, his "a" to `#85a`) |
| `#85` | Bare stage names in every `->`/`-->`: after `->` or `-->`, a name that is not declared is looked up in `iter.pipe` (`iter.source.v(t) -> filter(g) -> map(f)`); a declared name wins; sources stay qualified (their names are single letters) | Decided 2026-12-08: `#85a` but only `iter.pipe`, not `iter.sink` (his "a, mas sink nao. somente pipe"); with `#84d` in patterns; the implicit import of `iter` for such names (atmos-libs#30a) to settle when implementing |
| `#89` | The library part of pipes on events, moved from atmos-await (2026-12-09, his "A" there): protocol `nil, :todo` / `nil, :done` (`nil` alone = `:done`), every pipe passes it on with its state in captures; the old sinks (`count`, `sum`, `fold`...) become pipes that give one value at `:done`; one loop pulls until `:done` and gives the last value | Decided 2026-12-09 (his "O resto ok"); the loop is named `run` (his "Run") |
| `#90` | One module: no `iter.source`/`iter.pipe`/`iter.sink`; the sources of collections (`kv`, `k`, `v`, `iv`, `i`, `nv`, `n`) direct in `iter` (`iter.v(t)`) | Decided 2026-12-09 (his "não tiramos o pipe? Só não deve aceitar a fonte inicial certo?"): after `->`, a bare name is looked up in `iter`, except the sources (a compile error) |
| `#91` | `first` | Decided 2026-12-09: removed, `take(1) -> run` |
| `#92` | `await` takes the first value, `run` the last | Decided 2026-12-09: accepted |
| `#93` | `to.vector`/`to.table` and the pipes | Proposed 2026-12-09: the pipes are `iter.vector` and `iter.table`; `to.vector(F)` over an iterator is `F -> iter.vector -> run` (his "o to.*, para o caso de uma função/iter, chamaria o iter.vector.run?"); decided 2026-12-09 (his "#93 ok, pode implementar"); merged into lang-next 9fc57a9 with #89-#94 |
| `#94` | `iter.table` over a step with one value | Decided 2026-12-09: an error (requires `k, v`) |
| `#95` | Values kept in captures (`zip`, `slide`, `iter.vector`) vs the `pin` rules | To check (atmos-iter) |
| `#96` | With one module, keep `#68a` (sources and results nouns, pipes verbs), go back to subs, or results as verbs | Decided 2026-12-09: keep one module, the word class tells the role (his "A"); stages that may need more than one pull keep their loop (his "Ok"): the pull is the hot path |
| `#97` | Leftovers: the bare stage names after `->` in the manual and the tests (#85a, his "Sim", merged lang-next f07f5a6; the rule sent to `atmos` for IDIOMS); `next` left in `builtin_konst` of resolver.c | Decided 2026-12-09 (his "Sim, tire"); merged into lang-next 696e867 |
| `#98` | atmos#181.2: a sink used as a value with no `-> run` fails far away (sdl-snxkx finding 48). A compiler rule refused (his "mas por conta do :todo agora todos sao pipes", "regra magica", "e se outros operadores entrarem como lib externa?") | Decided 2026-12-09 (his "ok"): tags `:iter.source`, `:iter.pipe`, `:iter.pipe.sink` (his "pq nao :iter.pipe.sink?"); an error names the tag of a function; the manual says sinks; a line in IDIOMS (sent to atmos); branch iter-tags (71e1ed8f), handed to atmos-lang |
| `#99` | atmos#181.1, #181.3, #181.4: nested searches with two `run`; "the first that"; words of a text | Decided 2026-12-09 (his "A" to each): kept as they are, with lines in IDIOMS (sent to atmos): a nested search is a named function; `filter -> take(1) -> run`; `slices -> filter \{ #it > 0 }` |
| `#100` | `iter.nth(i)` (from atmos-await): `drop(i) -> take(1)`; in an await the same as `drop(i)` | Decided 2026-12-09: created (his "desculpe, é pra criar sim", revising his "ok" to not creating it); branch iter-nth, on top of iter-tags |
| `#101` | `bufferCount(n)` of Rx has no stage (atmos-marbles, exs/marbles/04-pairwise.atm used a counter in `group`) | Decided 2026-12-10 (his "ok, obrigatório, pode implementar"): `slide(n, s)`, the step required; `s < n` windows (full only), `s = n` blocks (the last shorter), `s > n` skips; branch iter-slide |
| `#102` | atmos#37 `iter.fields(t)` (pico-slides#81), moved here by the author ("#37 passe para atmos-iter para fecharmos lá") | Decided 2026-12-11 (his "A"): done by `iter.nv`/`iter.n` (#76); branch `fields` (built on `next`) not merged; its test redone as iter-fields-01 on branch iter-fields |
| `#86` | Gaps against Haskell's Prelude/Data.List (his A.2): `iterate` (source), `group(f)` (pipe, consecutive equal neighbours), `product` (sink) recommended; `partition`, `span`, `unzip` later | Decided 2026-12-08, one at a time: `group(f)` in `iter.pipe` (neighbours with the same `f(x)`; with no `f`, the elements); `product` named `mul` (his "product -> mul"); `unzip` a sink (the inverse of `zip`); `partition(f)` kept, a sink giving two vectors (his "partition: mantem"); `split(sep)` becomes a pipe; `cycle(t)` stays a source over a collection, no copy (an `F` goes through `to.vector` first); `repeat(x)` goes, it is `cycle([x])` (from atmos-libs: tell it when implementing); `reverse` leaves `iter` for `vector.reverse(v)` in place, a backward walk is a `range` with a negative step; the name of `iterate` open (`successors`, as Rust, is a noun; else keep `iterate`) |
| `#87` | `split` and `words`: `split` as a pipe would copy each piece (a stream comes one element at a time), while a source over a vector gives slices, no list and no copy; his "e se tirasse words, criasse vector.split e tivesse iter.pipe.split?": `string.words` goes; `vector.split(v, sep)` (a vector of slices); `iter.pipe.split(sep)` (any stream, copies); no `:blank` separator (his "sem blank": words are `vector.split(s, " ")` and a filter of the empty pieces). `#87a` only those two; `#87b` also keep the source `iter.source.split(v, sep)` (no list, no copy, for a large vector) | Decided 2026-12-08: `#87b` (his "b"); revises `#86` on `split` (a pipe and a source) |
| `#88` | Names: the source `iterate(x, f)` (`x, f(x), f(f(x))...`) and the source `split` | Decided 2026-12-08: `iter.source.orbit(x, f)` (his "orbit"); `iter.source.slices(v, sep)` (slices of `v`, no list, no copy), `vector.slices(v, sep)` (was `vector.split`: a vector of slices), `iter.pipe.split(sep)` (copies) (his "ok"); a rule for `vector.*`: a verb changes the vector in place (`insert`, `remove`, `sort`, `reverse`), a noun gives something new (`slice`, `slices`) |
| `#9` | The cost of a call per element, measured on `doom` and `snxkx` | Measured on 2026-11-22: about 10 ns more per element than a loop by hand; no port calls `iter` yet |

## Received from other sessions

- 2026-12-04, `atmos-slices#14b` (the author: "acho que vamos ter que mudar tudo para exclusivo: loop, slice, libs, etc", then "#14b"; checked in its transcript): every range end becomes exclusive: `loop i in (a, b)` and ranges given to `iter.*` go from `a` to `b-1`; with a step, `(10, 0, -2)` is 10..2, `(0.0, 1.0, 0.25)` stops at 0.75; done at once by `atmos-lang` with a script over the ports. In `iter`: the ranges of `a_next` (ops.c, inline and slow), the docs of `iter` (members of a range) and of `loop`.

## A. Waiting for the author (one at a time)

- `#25`, `#26` (2026-12-02, his "1. mais facil retirar do modulo como
  uma funcao especial tipo print. 2. quero repensar a api. separar as
  lazy. ver as que sao source e sink. talvez submodules? qual seria o
  nome de fora? como compete com outros modulos tipo string e
  vector?"). Uses of `iter` in the ports today (clones of 2026-12-02):
  sdl-pingus `any` 9, `find` 1; snxkx `map` 2; sdl-flare and
  ray-lessmilk none. On main since: `iter.fields` and ranges with a
  step `(a, b, s)` (other sessions).
  `#25`: `#25a` a global `walk(x)` (the word of the manual: "what a
  loop walks"), module `iter` kept (recommended); `#25b` a global
  `iter(x)` as in Python, the module renamed (`seq`); `#25c` `each(x)`.
  `#26`: `#26a` by kind, no submodules: `iter` holds what reads a
  walkable and does not change it, its adapters lazy (`map`,
  `filter`, `zip`, `keys`, `values`, `fields`) and its sinks
  (`find`, `any`, `all`, `fold`, `sum`, `min`, `max`); `vector` holds
  what builds or changes a vector, with a collector `vector.of(xs)`
  (the snapshot of `#5a` becomes `-> vector.of`); `string` text
  (recommended); `#26b` both forms, as submodules (`iter.lazy.map`
  beside an eager `iter.map`); `#26c` as today.
  His next question: "mostre a api inteira walk, iter, vector, string,
  algo mais? somente lazy, que pode ir pra vector.of, certo?". Shown
  (2026-12-02): globals with `walk`; `iter` never builds a table, its
  results are lazy walkables (`keys`, `values`, `fields`, `map`,
  `filter`, `zip`) or one value (`find`, `any`, `all`, `fold`, `sum`,
  `min`, `max`); `vector` builds or changes a vector (`of`, `insert`,
  `remove`, `clear`, `sort`); `string` as today (`split` gives a vector,
  `join` takes any walkable); `io.lines` lazy; `X` unchanged. A lazy
  `filter` keeps the keys (the vector of today drops them); before
  `walk` an adapter is a one-shot iterator, after it a view walkable
  again.
  His next questions (2026-12-02): "A. o que mudaria com a discussao em
  atmos-string; B. sobre string.join, qq percorrivel? explique. entao
  pq esta em string.*?; C. nao seria o caso de io.lines e outros irem
  para walk? walk pode receber mais args certo?; D. posso taggear qq
  tipo dinamico? seria importante para walk e polimorfismo em geral?
  mandar pergunta para atmos-lang?". Answered: A, the decisions of
  `atmos-strings` (a long-term plan, nothing now) make a string a
  mutable vector of bytes with the vector API, so `walk` of a string
  gives its bytes, `vector.*` work on strings, `==` on strings is by
  identity (`iter.find(xs, \{ it == "x" })` becomes a compile error,
  `X.eq` instead), names are tags (`iter.fields` walks tag keys), and a
  text collector is needed beside `vector.of` (`string.join`). B, rule:
  a function lives in the module of what it builds: `vector.of`
  builds a vector, `string.join` a string, from any walkable. C, `#27`:
  `loop v in x` calls `walk(x)` with one argument; extra arguments
  would bring back the magic; a file (a native of `io`) walks its
  lines in a default clause, and `io.lines(path)` stays for a path
  (a string walks bytes). D, `#28`.

- `#23` (2026-12-02). From `atmos-oo#14`, handed over at his request
  ("Passar #14 para sessao atmos-iter?" "sim, passe", in `atmos-oo`).
  His idea: "Pode ter uma funcao iter polimorfica para simplificar o
  loop, deixar menos magico e ser extensivel?". The proposal of
  `atmos-oo`: `loop k, v in e` asks an open function `iter.of(e)` for
  a step function; today's rules of `a_next` are its default clauses
  (fast path kept); a type extends it with `var func iter.of (q
  :Queue) {...}`, and `loop` and every `iter.*` then walk it. Depends
  on `atmos-oo#13` (decided, on hold: "Nao implemente ainda nada").
  Point found here: what the step gives. A function walked today gives
  its element first (`iter.find(io.lines(f), g)` sees each line); a
  table gives the key first. A user collection should look like a
  table: `#23a` the step of `iter.of` gives `k, v` as a table, and
  `iter.*` take `v` as the member (recommended); `#23b` it gives the
  element first, as a plain function; `#23c` no `iter.of` (`#2a`
  stands: a user value is walked by giving a function). It revisits
  `#2`, where he chose `#2a` over `#2c` (a field saying how a value is
  walked): a clause is the open form of `#2c`.
  His remarks (2026-12-02): "Guardar dentro de iter vai impedir que o
  modulo seja & constante" and "as funcoes map, filter, etc sao lazy?
  Se nao, poderiam ser com essa mesma ideia do of?". Answered: an open
  `iter.of` that grows at run time is not constant (the plan of import,
  `261201-import.md`, notes that `atmos-threads#4c` would let only `val`
  globals pass by `&`); since the compiler sees the whole program, the
  clauses of `iter.of` can be gathered at compile time into one table
  fixed before the program starts, so `iter` stays constant (the
  gathering that `atmos-oo` recommends for a top-level `f`). The other
  way is a field of the value (`#2c`). `map` and `filter` are eager
  (`#5a`); with `iter.of`, a lazy form is a value (a view) that `iter.of`
  walks, walkable again, with no `#` or index (`#24`).

- `#3` (2026-11-22). Loops by hand in Pingus and SNKRX, classified by
  regular expressions (approximate): about 33 build a list from each
  member (a `map`), 18 a list of some members (`filter`), 16 sum or
  count, 8 tell whether any member passes (`until ..., true` with `||
  false`), 5 search (`find`), 2 keep the least (`closest_enemy` in
  `snxkx/src/attack.atm:78`). `#3a` add `map`, `any`, `count`
  (recommended); `#3b` also `all`, `fold`, `min`/`max` by a function;
  `#3c` nothing more. All with `f(v, k)` and the collection first; `map`
  gives a vector (`#5a`).
  His answer: "acho que teria que ser um conjunto funcional minimo. tem
  alguma referencia de uma linguagem minima?". References given: Lua
  (none: `pairs`, `ipairs`, `table.*`); R7RS small Scheme (`map`,
  `for-each`, `member`; `filter` and `fold` in SRFI 1); Go 1.21
  `slices` (`IndexFunc`, `ContainsFunc`, `DeleteFunc`, `SortFunc`,
  `MinFunc`, no `Map` or `Filter`); Python (`map`, `filter`, `any`,
  `all`, `sum`, `min`, `max`; `reduce` moved out to `functools` in
  Python 3, as loops read better); Smalltalk-80 (`do:`, `select:`,
  `reject:`, `collect:`, `detect:`, `inject:into:`); in theory `fold`
  alone (Hutton, "A tutorial on the universality and expressiveness of
  fold", 1999). New options: `#3d` `find`, `filter`, `map`: what a loop
  writes badly; `any` is `iter.find(xs, f) != nil`, and what
  accumulates (count, sum, the least) stays a loop with a `var`
  (recommended); `#3e` `fold` alone, the others written with it; the
  earlier `#3a` to `#3c` stand.
  His next question: "o conjunto de python mais as suas sugestoes e mais
  fold, como ficaria?". Sketched as `#3f`: `find`, `filter`, `map`,
  `any`, `all`, `fold(xs, acc, f)` with `f(acc, v, k)`, `sum(xs)`,
  `min(xs [, f])`, `max(xs [, f])` (giving `v, k`, or `nil` when
  empty), plus `keys`, `values`: 11 names. Not implemented.
- `#10` (asked by him before `#2`). Options: `#10a` one type of table,
  and a loop that can say which part it walks (recommended); `#10b`
  two types, vector and dictionary; `#10c` nothing changes. Facts run
  on `main` (2026-11-22): the walk is the vector part, then the other
  keys in the order of insertion (a key removed and set again goes to
  the end), so the order is fixed, unlike Lua's `pairs`; a tagged
  table gives its tag as a key (`:T [10, 20]` walks `0 1 tag`); after
  `set w@1 = nil` in `[1,2,3]`, `#w` is `3` and the walk gives two
  elements; `set u@5` on a vector of two is a key of the other part,
  walked after the vector; with one variable the loop gives the key.
  In the ports (Pingus, SNKRX) the names say the intent: 22 `loop i,
  v` and 15 `loop k, v`; 195 `loop _, v`, mostly over vectors.
- `#10d` (his idea, 2026-11-22: "o problema e ter que usar
  iter.vetor/dict em vez de nada... seria possivel detectar o subtipo na
  criacao e dar erro depois?"). Internally a table already keeps the two
  parts apart (`arr`/`an` and `ents`, `rt/tab.c`): no flag, no scan;
  `#t` is `an`. The kind would be a flag set by the first key: a
  constructor with positions makes a vector, one with names a
  dictionary, `[]` waits for its first write (`@0` or `@+` makes a
  vector). A vector refuses a key that is not its next index, a nil
  that is not the last, and keeps its tag aside (`:T [10, 20]` stays a
  vector); `loop v in vs` gives the value. Read in Pingus and SNKRX
  (outside `data/`): 1155 constructors with positions only, 1196 with
  names only, 80 tagged with names, 163 empty, none mixed; 2 loops with
  one variable over a table. Not known: tables made empty and then
  given both kinds of keys at run time, and dictionaries with numbers
  as keys from `0`, which the first write would take for a vector;
  that needs a counting runtime over the suites of the ports
  (`atmos-lang`).
- `#4` (2026-11-22). He wants to keep one table, and asked whether its
  inconveniences can be solved: having to write `iter.vector`/`iter.dict`
  instead of nothing, and `i, v` when only `v` is wanted. `#4a`: with
  one variable a loop gives the element (the value of a table, the task
  of a pool; a function and a number as today), with two the key and
  the value (recommended); `#4b` as today. Read in Pingus and SNKRX:
  2 loops with one variable over something that is not a number or a
  function (`extra.atm:373`, `shop.atm:65`, both numbers). With `#4a`
  and `#14`, a vector with no names walks only its elements, so the
  part selectors are needed only for tables that mix both, which no
  constructor of the two ports does. His names (`iter.idxs`,
  `iter.keys`, `iter.vals`) wait for that: with `#4a`, `iter.vals` is
  `loop v in t`, and the selectors would be views that a loop walks as
  a table (not functions, whose first value would be the key).
- `#4`, his "mas e se quiser percorrer as chaves somente? ainda fica
  confuso" (2026-11-22): `#4a` now includes `iter.keys(t)`, an iterator
  over the keys only (the indexes, then the other keys, in the order of
  the walk), as `keys` in Python and JS: `loop k in iter.keys(d)`. A
  function, so `iter.find(iter.keys(d), f)` works too. In Pingus and
  SNKRX: 195 `loop _, v` (values only), 6 `loop k, _` (keys only, e.g.
  the `Tween` of `snxkx/eng/anim.atm:108`, `worldmap.atm:55` and `:72`).
- The walk of a table (`rt/tab.c`, 2026-11-22), as he asked: the
  vector part (`arr`, `an` = `#t`) from `0` to `#t-1`, skipping holes
  (`nil` in the middle); then the other keys (`ents`), in the order of
  insertion; a removed key leaves a tombstone, skipped, and dropped
  when the part grows (`rehash`, which keeps the order); a key set
  again after removal goes to the end; an index past the end lives
  with the other keys until the gap is filled, then moves into the
  vector (`[0,1]`, `@3`, `.x`, `@2` walks `0 1 2 3 x`); a float with
  an integer value is that integer (`d@(1.0)` is `d@1`); a negative
  index is one of the other keys. The position of a walk is one
  counter over both parts (`pos < an` in the vector, `pos - an` in the
  other keys), which is what breaks in `#15` when `an` changes or the
  other keys are compacted while walked.
- `#13`, his syntax `#[]` and `%[]` (`@[]` refused by him, it reads as
  an index): `#[1,2,3]` is today the length of a constructor (`3`), and
  `x %[1]` is a modulo by a table (an error at run time); neither is in
  the code of Pingus and SNKRX (149 matches, all inside strings). A
  call with no parentheses (`f #[1]`) would need a rule, as `f [1]` has.
- `#12` (2026-11-22, his "diferenciar por sintaxe? table.vector,
  table.xxx? vamos por partes"). `#12a` by the content, `[]` decided
  by its first write; `#12b` by the content, `[]` is an empty vector
  and an empty dictionary has a mark (recommended); `#12c` a syntax for
  every constructor (as in dynamic Ceu, `#[...]` and `@[...]`). Read in
  Pingus and SNKRX: of 85 `x = []` given a name, about 53 are filled
  as vectors (`@+`, `vector.insert`) and about 32 as dictionaries,
  most with strings as keys (caches by name), and `ids@(o.id)` in
  `game.atm:180`, numbers as keys, the case that `#12a` would take
  for a vector. `??` does not know the subtypes of numbers today
  (`1 ?? :number.integer` is false).
- `#11`, after `#10a`: `#11a` two iterators in `iter`, `iter.vector(t)`
  (indexes `0..#t-1`) and `iter.dict(t)` (the other keys, without the
  tag?), native so that they cost no closure (recommended); `#11b` a
  mark in the header of the loop; `#11c` the default walk changes to
  the vector part only (touches the 1490 loops).


## Settled by the session, to be confirmed (rule `atmos-lang#95`)

On the branch `iter`, reversible by not merging:

- `#1a` (2026-11-21): the commits of `atmos-pool` on its branch
  `pool-find` (`find`, `filter`, their cases, the manual), taken as
  they were, then moved into a table `iter`: `iter.find(xs, f)`,
  `iter.filter(xs, f)`, still over a table or a pool only, with
  `f(v, k)`. The manual has a section "Iter"; the await over a pool
  reads `await :tick until iter.find(ts, f)`. A case chains them with
  `->`. `make test` with `ATMOS_ASAN=1` passes (`tst/run.sh`
  pass=1015). No port names a variable `iter` (Pingus, SNKRX read).
  Not measured on the ports yet: nothing in them calls it.
- 2026-11-21: `main` at `d19d40f` (the branch `float`) brought into
  `iter` (`535efb0`) with no conflict; `make test` with `ATMOS_ASAN=1`
  passes. The prototype has no word "real" to change.

- `#2a` (2026-11-22): `iter.find` and `iter.filter` also take a number
  (`v` from `0` to `n-1`, `k` nil) and a function (`v`, `k` the first
  two values of each call), through the same `a_next` as `loop`;
  `nil` is left out (a walk with no end). Case `iter-01`; `make test`
  with `ATMOS_ASAN=1` passes; branch at `6bcd61d`.

## Merged

- 2026-11-22, his "sim para ambos" (the merge, and `loop in` in the
  ports): `main` brought into `iter`, `make test` with `ATMOS_ASAN=1`
  passes (`tst/run.sh` pass=1067 on `main` after the merge), merged as
  `7c64f69`. Asked of `atmos-lang`: migrate the tests if needed, tell
  the ports (`iter`, `#6b`, `#14a`, `#7`, and `loop in n` for `loop _ in
  n`). Still open after the merge: the skip of `#14a` goes when
  `tag-rebased` merges; the readings of `#7` (assigning an existing key
  while walking is allowed) and of `map` (a nil result is left out),
  stated to him with the merge and not objected to.

- 2026-11-22: `tag-rebased` merged into `main` (`98e4787`), the tag is
  no longer a key; the skip of `#14a` in `a_next` removed on `iter`
  (`526031c`, a fast-forward of `main`), `make test` with
  `ATMOS_ASAN=1` passes; merged by `atmos-lang` into `main` as `63ddd69` (cases 500, golden 443 with ASAN, 48 configurations).

- 2026-11-22: `#21a` and `#22b` merged into `main`. No port calls
  `iter` yet (measured earlier), so nothing in them changes.

## Notes on `#30` (discussion with him, 2026-12-02/03)

- Where the state of a walk lives: in the loop as the key `k` (a
  stateless `next(x, k)`: tables, strings, numbers, views as
  `:Iter.Idx [src=t]` for an `ipairs`), in a closure (a function
  iterator: `io.lines`, `zip`, a random generator), or in the object
  (a file's position; two loops on it interfere). Simulated with
  today's language: two nested walks of one view, each with its `k`.
- His question "uma closure ou um k que e uma tabela?" (for a state
  that is not a key, as `zip`): answered a closure. A table as `k` is
  the closure under another name (one allocation per walk if mutated in
  place, one per step if not), and the loop shows it to the user as
  the key: `loop _, a, b in iter.zip(xs, ys)` instead of `loop a, b in
  ...`. Rule proposed: the state goes in `k` when `k` means something
  to the user (an index, a key), in a closure when it is internal.

- His question "sobre os casos especiais do loop, por desempenho?"
  (2026-12-03). Measured on `main` `cb812cc`, 1000 members, 3000
  rounds, ns per member: a native loop over a vector 8, a dictionary
  11, a number 5.7; the same walk with `next(t, k)` called from Atmos
  40 and 45; with an Atmos function as the step 52 to 60. So about 5
  to 10 times. Besides speed: a pool needs its position inside (abort
  and spawn while walked, a task removed has no key to resume from);
  a table walked by key fails if the current key is removed (in Lua,
  "invalid key to next"), the position does not. Proposed: the
  built-in types keep their native walk, and `next(x, k)` called by
  hand gives the same members; clauses only for tagged values.

- His question "e aqui, se a tabela tiver tag que case com next?"
  (2026-12-03). Proposed: the loop decides once, when it starts: a
  value whose tag (or a dot prefix of it) has a clause of `next` is
  walked by the clause; any other, by the native walk. The tag is read
  at the start only. `next(t, k)` called by hand chooses the same way.
  Inside a clause, `super(x, k)` reaches the native walk of a table
  (the default clause). The check costs one lookup per loop, not per
  member, in the table of clauses fixed at compile time. A table
  tagged with no clause keeps the native speed (`:Pos [...]`).

- `#31d` (2026-12-03): `raw_next(x, k)`, the native walk only, never
  the clauses: constant, so it passes into a thread by `&`. The `loop`
  is polymorphic through the `next` in scope: in a thread, which has
  nothing by default, it walks natively (as `raw_next`); outside, a
  value whose tag has a clause is walked by it. `super(x, k)` in a
  clause of `next` is `raw_next(x, k)`. Precedent: Lua's `rawget`,
  `rawequal`, `rawlen`, and its `next` itself, which ignores `__pairs`.

- His questions of 2026-12-03 ("estamos no modo pull de streams certo?
  como integrar com eventos? um push seria um source? em vez de
  vector.of, pq nao tovector? ... um modulo to.*? polimorficas? versoes
  raw?"). Answered: yes, pull: the consumer (a loop, a sink, `vector.of`)
  asks one member at a time, and a view asks its collection. Events are
  push: `emit` drives, `loop on` and `await` consume, only in tasks. A
  function cannot await, so a push source cannot be a `next`; the
  bridges are tasks: push to pull, a task that buffers events into a
  vector; pull to push, a task that walks and emits. The original Atmos
  (Lua) had functional streams over events, not in this implementation.
  `#33`: the polymorphism is in `next`; `vector.of` walks through it, so
  a type with a clause of `next` gets `vector.of`, `iter.*` and `loop`
  with no clause of its own: a `to.*` needs no clauses and no raw forms.

- `#33d` sketched (2026-12-03): a module `to`, every function open
  (a clause per tag), the native forms in `raw.to`: `to.string(v)` (now
  `tostring`, 219 uses in 4 ports), `to.number(v)` (`tonumber`, 15),
  `to.vector(xs)` (now `vector.of`, on `iter3`), `to.table(xs)` (new: the
  keys and values of a walk, the pair of a lazy `filter` that keeps
  keys), `to.tag(s)` (the `tag(s)` planned by `atmos-strings`). Not in
  `to`: `string.join` (it takes a separator), `X.dump`/`X.load`
  (serialization). `tostring`/`tonumber` kept as names of the same
  functions, so the ports need no change. His point taken: what becomes
  a vector is not only a walk (a `:Set` walks `(e, true)` but converts
  to its elements), so the conversion is open apart from `next`; its
  default walks with `next`.
- `#35`: the view of `map`/`filter` is a function today (`type` gives
  `function`; it errs if called); the sources of `iter` (`keys`,
  `values`, `fields`, `zip`) are closures; the sinks are plain
  functions. Vocabulary in other languages: Rust iterator, adapter,
  consumer; Java source, intermediate and terminal operations; Rx
  observable, operator, subscriber; FP combinator for a function built
  from functions. `#35a`: the manual says source, adapter, sink (the
  words of pull iterators; "stream" left to events, `#34`), and with
  `#30a` a view becomes a tagged table walked by a native clause of
  `next` (`type` gives `table`, the tag `:iter.map`).

- His question (2026-12-03): "como fica chamar next que ja terminou? ...
  se o next retorna nil, nao tem o que passar pra ele dar erro? e tentar
  novamente seria passar o mesmo valor anterior? ... combinar com filas
  preenchidas por loop-on". Answered and run on `main`: `next(q, last)`
  gives nil again and again; after `set q@+ = 30` the same call gives
  the new member (resumes from the last key); `next(q, nil)` starts
  over. A queue filled by `loop e on :Hit` and drained at each `:tick`
  by a task that keeps its last key works. Caveats: an iterator
  (`io.lines`, `zip`) has state and stays at its end; consuming by
  `vector.remove(q, 0)` moves the indices and loses the key; clearing
  the consumed members leaves the front of the vector empty (memory);
  a ring buffer as a type with a clause of `next` is the clean form.

## Measured

- `atmos-lang`, 2026-11-22, `iter` `3ee56a0` against `main` `a664b68`,
  2197 `.atm` files of the ports: the same diagnostics in all; the C
  differs in 127 files only by the renumbering of globals (the new
  global `iter`) and the check of `#6b` before each `loop ... in e`;
  `loop ... in nil` written: 0; a name `iter` in code: 0; `#14a` not
  countable statically. sdl-pingus: `tst/run.sh` passes, and its
  bomber test. The risks at run time (a loop over a field nil by
  mistake, a loop that saw `tag`) are for the suite of each port.
- `#9`, here, 1000 tables, 3000 rounds, `-O2`, ns per element:
  a count by hand 28, `#iter.filter` 38, `iter.fold` 38 to 42; a
  search by hand 25, `iter.find` 34. About 10 ns more, the call of the
  closure. For the pools of the cases of `atmos-pool` (tens of
  members, every tick) it is below a microsecond per frame.

## D. Decided by the author

- `#10` to `#13` (2026-11-26): closed, "vamos manter so tabelas para
  ambos": one kind of table for vectors and dictionaries, no kinds, no
  new syntax; the parts are walked with `iter.values` and `iter.keys`.

- `#6` (2026-11-22): `#6b`. On the branch (`3ee56a0`): `loop ... in e`
  with `e` nil raises `invalid loop : unexpected nil` (the coder checks
  the iterator before the walk); `loop i {...}` stays the counter with
  no end (it walks nil inside, with no check); the manual and
  `loop-nil-01`. A loop over a field that is nil by mistake used to
  hang, and now throws. Asked of `atmos-lang`: the count of `in nil` in
  the 15 repositories, the diagnostics and the C over the ports, any
  name `iter`, the suite of sdl-pingus.

- `#18`, `#19` (2026-11-22): "sem sorted. com zip". On the branch
  (`a5b914d`): `map` (a nil result is left out, as a vector has no nil:
  the session's reading, to be confirmed), `any`, `all`, `fold(xs, acc,
  f)` with `f(acc, v, k)`, `sum` (numbers only, `0` when empty),
  `min`/`max` (by `<`, by `v` or by `f(v, k)`, the first of those that
  tie, `nil` when empty), `zip(xs, ys)` (an iterator of `vx, vy`, until
  the shorter ends; tables give their values, numbers and functions
  their first values). A range comes as two numbers before the rest of
  the arguments: `fold((1, 4), 0, f)`, `min((3, 7))`. `make test` with
  `ATMOS_ASAN=1` passes. On the way: a first version that kept the
  position of the walk in a struct lost a reference (a task kept by
  `val` and then walked again was never freed; an element of a pinned
  table walked by `sum` with an error leaked), only at `-O2`, with no
  report of valgrind on uninitialized memory; the version with local
  variables, as the loop of `pool-find` had, does not. Not understood:
  to look at again if a walk in C ever leaks.

- `#3` (2026-11-22): `#3f`: `find`, `filter`, `map`, `any`, `all`,
  `fold(xs, acc, f)`, `sum`, `min(xs [, f])`, `max(xs [, f])`, `keys`,
  `values`. With it he said "mas ainda quero discutir outras coisas":
  `vector.sorted` into `iter` (`#18`), what else is outside, `zip`,
  `enumerate` (`#19`).

- `#5` (2026-11-22): `#5a`, a function that gives a collection gives a
  vector; `keys`, `values` and the functions of the user stay lazy.

- `#14` (2026-11-22): `#14a`. On the branch: `a_next` skips the key
  `tag` of a table, so neither `loop` nor `iter` visit it; `t.tag`,
  `??`, `++`, `X` still see it (they walk with `a_tab_next`); no case
  of the suite changed; `make test` with `ATMOS_ASAN=1` passes.
- `#7` (2026-11-22), his words: "o usuario nao deve alterar a tabela
  durante a travessia. a implementacao deve assumir isso se for
  vantajoso". So `#15` is no defect. The manual on the branch says the
  body "must not add or remove keys"; reading his rule as allowing to
  assign an existing key (`loop i, v in t { set t@i = v*2 }`, which the
  implementation walks safely) is the session's, to be confirmed. Pools
  keep their rule (abort and spawn while walked).

- `#16` (2026-11-22): `#16a`, `iter.keys(t)` and `iter.values(t)`. On
  the branch: native iterators over a table or a pool (a pool gives
  positions and tasks), in the order of the walk; they hold the
  collection as a closure would, so they do not escape the block of a
  pinned one (`iter-err-02`); `make test` with `ATMOS_ASAN=1` passes.

- `#4` (2026-11-22): `#4b`, the variables of `loop ... in` keep their
  meaning (one variable over a table is the key). He noted that with
  `#4a` an `iter.values` would be needed too.

- `#2` (2026-11-22): `#2a`, `iter` takes what `loop ... in` takes but
  `nil` (a table, a pool, a number, a function), plus a range `(a,
  b)` as two numbers before the function; a user value is walked by
  giving a function. On the branch: a range spreads into two
  arguments, as in any call (`iter.find((3, 9), f)`, `(1, 4) ->
  iter.filter(f)`); a call that gives two values is cut to its first
  when it is not the last argument, as in Lua, so `r() ->
  iter.find(f)` walks `0..r-1`, not the range.

- `#1` (2026-11-22): `#1a`, the functions over iterables live in a
  library `iter`, the collection first.

## Received

- `atmos-pool` (2026-11-20): the branch `pool-find` with only `find`
  and `filter`; the branch `pool` no longer has them, so
  `atmos-lang#1` now depends on this session. Its notes: `find` must
  give the member (5 of the 6 cases of Pingus need it); `f(v, k)`
  because predicates ignore the key; the key returned second because
  Lessmilk and SNKRX remove the found entity by key; `filter` drops the
  keys, which loses names in a table; SNKRX, Flare and Lessmilk keep
  entities in tables, not pools; `await :tick until loop _, t in ts {
  until f(t), t }` already works with no library.

## B. What was run (2026-11-20, `main` at `8658dae`)

- Every form of `loop`, a search by hand, lambdas through `->` and
  `-->`: as the manual says.
- `loop v in t` with one variable gives the key (`0 1 2 x y`); over a
  pool, the index; over a function, the value; over a number, the
  number. So `loop k, v in 4` gives `v == nil`, and a library written
  in Atmos over `loop k, v in xs` works for a table and a pool and
  fails for a number and a function (`#4`, `#2`).
- `x -> f(y)` puts `x` first and `f(y) <-- x` puts it last: a library
  with the collection first chains with `->` (`xs -> iter.filter(f) ->
  iter.map(g)` ran, with a table `iter` written in Atmos).
- `vector.remove(t, i)` inside `loop i, v in t`: the element that
  follows is not visited, with no error (`#7`).
- A string is not iterable (`invalid loop : unexpected string`).

## Work known, not done

- (Closed by `#7`.) `#15`, the fix. The position of a walk must stop depending on `an`
  and on the compaction of the other keys. Easy part: a position that
  says which part it is in (a bit), so that a vector that grows does
  not move the walk of the other keys. Hard part: `rehash` drops the
  tombstones and moves the live keys left, and the walk cannot tell by
  how much; resuming from the last key fails when that key was the one
  removed (the case of `#15`). Candidates: count the walks in progress
  on a table and not compact while there are any; or keep the
  tombstones until the part is twice as large. Not started: the
  promise it keeps (keys added are visited, removed are not, the
  others once) is a rule for `#7`.

## C. What was read in the ports (sdl-pingus, snxkx)

- Loop headers outside `data/`: 389 `loop ... in`; 195 are `loop _, v
  in`, 31 name both variables, 6 are `loop k, _ in`; 157 have one
  variable, 125 of them over a number.
- Searches by hand in Pingus: `game.atm:275` (the first pingu that can
  be a bomber), `zone.atm:11`, `extra.atm:159`, `extra.atm:232`,
  `smasher.atm:9` (any pingu in a zone, with `, true` and `|| false`),
  `options.atm:82` (the index of a choice), `worldmap.atm:55`.
- Filters by hand: `snxkx/src/attack.atm:67` (`enemies_in_circle`),
  `game.atm:152` (the actions of a level), `levels.atm:102`;
  `snxkx/src/info.atm:41` (remove a member by identity, loop and
  `break`).
