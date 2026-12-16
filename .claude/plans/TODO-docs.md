# TODO of the session `atmos-docs`

Supports the author while he edits the documentation by hand (a meld of
the reference, the automatic edits, and his version). This session does
not write the documentation and never commits his version for him.

Last update: 2026-11-28.

## Documents in scope (map of 2026-11-28, `main` at ef93083)

| Document | Reference | First automatic commit | Automatic commits since the reference | Lines (reference to `main`) |
|---|---|---|---|---|
| `doc/manual.md` | atmos-lang/atmos@5977b07:doc/manual.md, copied unchanged in a31920b | ac02de2 (2026-11-10) | 153, plus 53 merges; last 6aa2014 (2026-11-27) | +2759 -749 |
| `doc/guide.md` | atmos-lang/atmos@5977b07:doc/guide.md (last changed there in a9fac62, same as their `main`) | 5d5ad76 (2026-11-26), a rewrite, not a copy | 1 after the port (15e51f0) | +5 since the port |
| `README.md` | none copied: written here in 3eb3e3e (over the author's initial commit a7d4a61); it "follows" atmos-lang/atmos's README | 3eb3e3e (2026-11-10) | 41 | +228 -36 |

Constraints: the examples of the guide are `tst/guide/*.atm`, checked by
`make test-guide`; env-web's step player needs the lead-in before each
example to end with a colon. Other repositories (env-web, env-* READMEs)
are not mapped yet: in scope only if the author says so.

## Items

| # | Item | State |
|---|------|-------|
| 1 | Map of the documents (above) | reported 2026-11-28 |
| 2 | Tracking scheme: a base commit per document, a status command, three files for meld | approved 2026-11-28 ("a"); built: `etc/docs.sh`, moved to `.claude/bin/docs.sh` by #12, the table "Bases" below |
| 5 | The commit of `main` that his merge in progress started from (to set the bases; until then the bases are the first versions, so the status lists every automatic commit) | asked 2026-11-28 |
| 6 | Three states per document: pending (his version differs from the "compared" commit, the commit of `main` he compared against; not "seen", his correction), new (`git diff <compared>..main`), done | in discussion 2026-11-28, step by step; `.claude/bin/docs.sh` to be adapted once settled |
| 7 | The reference (base) of `README.md` | decided 2026-11-28: atmos-lang/atmos@5977b07:README.md ("a"), not a7d4a61 (one line, `# ceu-atmos`) |
| 9 | The reference of every document is the `main` of atmos-lang/atmos (the author: the "truth"), today a06998a. 5977b07 is 4 commits ahead of it on the branch `ccr-438e7160-xrby3i`, with changes only in plans: `doc/` and `README.md` are identical in both | reported 2026-11-28 |
| 10 | An `ia/` directory for material that only sessions maintain: the section "Development" of the README as `ia/development.md`, `etc/docs.sh` as `ia/docs.sh`; `.claude/plans/`, `tst/`, `src/`, `rt/`, `doc/` stay | replaced by #12 |
| 11 | Move `src/` and `rt/` under `src/` (`src/compiler/`, `src/runtime/`), done by `atmos-lang` with every dependent repository updated at once | decided 2026-11-28 ("#11b, mas nao hoje"): not today; remind him on Wednesday 2026-12-02 (the scheduled reminder failed on 2026-12-02, access denied by the elevation, #30; deleted: remind him by hand); done by `atmos-lang` (13ef37a, merge of the branch `layout`, step 3 of atmos#48), as `atmos` told the new session on 2026-12-02 (atmos#63) |
| 12 | Instead of `ia/`, `.claude/` holds what only sessions maintain: the section "Development" of the README (Test, Layout, Differences) as `.claude/development.md`, `etc/docs.sh` as `.claude/bin/docs.sh` | decided 2026-11-28 ("#12a"); done (744fee70); the section removed from `README.md` too, at his word ("pode mexer em README.md tb"), in 77c96766 |
| 13 | `papers/` to leave the repository root too | done by #15 |
| 14 | "Sem scripts" (the author in `atmos-lang`) also for `.claude/bin/docs.sh` | decided 2026-11-28 ("#14a"): deleted; raw git commands only |
| 15 | `papers/` moves to `fsantanna/papers`, private, with its history | decided 2026-11-28 ("#15a. Já criei"); done: `git subtree split` of the 78 commits pushed as `main` of `fsantanna/papers` (e135414 = lang c1dd8b6), `papers/` removed from lang. The paper sessions are told through `atmos`; their TODOs stay in `.claude/plans/` of lang until they move them |
| 16 | The landing page of the site (`env-web/site/index.html`): the section "Academic papers" becomes "Research", the keywords of the example in bold, a "print" of the example | moved to `env-web` 2026-11-28 (the author: "Mande pra env-web. Mais nada aqui"); closed here |
| 17 | To remember (the author, 2026-11-28: "Lembrar de incluir pin na entrada e tb que gostei do SRC da landing page"): include `pin` on the landing page; he liked "Structured Reactive Concurrency" (SRC), the title of the landing page | noted here only ("#17b"), not sent to `env-web`; to remind him |
| 18 | The test badge of `README.md`, lost because lang has no CI | decided 2026-11-28 ("a. docs tb"); `atmos-lang` added `.github/workflows/test.yml` ("Tests", 8222e1b; jobs `test`: `make test`, `docs`: `make test-guide`), green from run #3 (b098594). Badge lines handed to the author for his README: `[![Tests][badge]][test]`, `[badge]: https://github.com/ia-atmos/lang/actions/workflows/test.yml/badge.svg`, `[test]:  https://github.com/ia-atmos/lang/actions/workflows/test.yml`. No check of `doc/manual.md` exists: its examples are fragments, not programs with outputs |
| 19 | The workflow for `README.md` (the author, 2026-11-29): `main` stays with this session, which commits and pushes there as usual (the texts other sessions send it); he works on the branch `261128-docs-readme` and pushes it himself; when ready he merges `main` into it, adjusts, and merges it into `main`. This session never touches his branch. What is new for him: `git log origin/261128-docs-readme..origin/main -- README.md` | adopted 2026-11-29 |
| 20 | His `README.md` is merged into `main` (60516d7, 2026-11-29). Where it is ahead of the compiler: `atmos --env=clock exs/hello.atm` (no `--env` option, only `-e <file>`; no `clock` environment, time is built in; `atmos` on the PATH needs the "Global" install, a TODO); also open in it: "TODO: add Try", Install "Local" and "Global" (TODO); no test badge (#18 lines not used) | reported 2026-11-29 |
| 21 | Tell `atmos-envs` that his README already uses `atmos --env=clock` and a `clock` environment, for its #17 on Wednesday | decided 2026-11-29 ("a"); sent, as information only |
| 22 | The next document: `doc/guide.md` (then `doc/manual.md`) | the author took the guide, 2026-11-29 |
| 23 | The guide: he copied the reference over `doc/guide.md` locally and wants the minimum taken back from the current one; `atmos-docs` lists the suggestions (`261129-guide-suggestions.md`, S0 to S10, each tested against `main`), and `casa-atmos-docs` presents them one at a time; he answers there | sent to `casa-atmos-docs` 2026-11-29; S0 (the tests of the guide) is his first decision |
| 24 | README: the logo and a "Try Atmos online" button (`<kbd>`, linking https://ceu-lang.org/new/atmos/guide/hello/) before About, aligned to the left | done at his word, bea756a, 304c8af |
| 25 | README: the top is the title, then the logo (a link to https://ceu-lang.org/new/atmos/) with the Try button beside it (`<img align="middle">`), then Experimental and the bar; the tagline and the three points stay only in About | done at his word, bb6770c to 3b85f3c, cde4a4e |
| 26 | README: the Try button as a shields.io badge | tried ("a", 764ec5b), then reverted at his word to `<kbd><big>` (1654fb0); settled ("ok") |
| 27 | Site (env-web `site/index.html`): the title "Structured Reactive Concurrency" bigger (1.6em -> 2.2em), the subtitle "[ Programming languages for reactive systems: games, interfaces, firmware, etc. ]" with literal brackets | decided 2026-11-30 ("a"); sent to `env-web` |
| 28 | The step player of env-web ("Try Atmos") reads doc/guide.md with visible `Output:` blocks; the author's guide (main 2f5a6e7) has a new format (visible and hidden programs, hidden `.out`), and the player finds 0 steps | decided 2026-11-30 ("A"); sent to `env-web`: adapt the player (one step per visible program, output from the hidden `.out`, exercises remapped), site pinned to lang ec17524c until then. Answers `casa-atmos-docs`: the player relied on both the `Output:` blocks and the colon |
| 29 | At the end (the author, 2026-12-01: "lembrar que no fim, vou querer ver novamente a sua ultima versao de README.md, doc/guide.md, doc/manual.md comparado com a versão final adaptada para ver se algo importante ficou de fora"): compare the last automatic version of each document with his final one, and list what was dropped that matters. The automatic versions: `README.md` 77c9676 (before his first edit, 5410880); `doc/guide.md` 15e51f0 (before 6b29787); `doc/manual.md` the last automatic commit before he starts (today a59023e, 2026-11-30). Command: `git diff <auto> <final> -- <doc>` | to remind him when the three are done |
| 32 | Catch-up of 2026-12-02 (the author: "verifique as mudancas nos docs nos ultimos dias"). His branches: `261129-docs-guide` (merged in 2f5a6e7, plus dcf5144: a "Try Atmos online" button at the top of the guide, not on `main`); `261130-manual` (from 3868978, last a0d4f64 2026-12-01): the manual back to the reference (2721 lines, `main` has 5047), `doc/manual.lua` and `manual-out.md`, DESIGN reorganized, FEATURES, tests of the guide named by section, README: threads out, Documentation with one line each; his plan `.claude/plans/261130-manual.md` (on his branch). New on `main` for him: 20 commits to `doc/manual.md` (+382 -143 since 3868978, all by `atmos-lang`, per atmos#47/#155); none to the guide or README. His plan says "no manual edits on `main` while open (#155)" and that an S-list `261130-manual-suggestions.md` was asked of `atmos-docs`, delivery unconfirmed: the file does not exist | reported 2026-12-02 |
| 33 | Write the S-list of the manual (`261130-manual-suggestions.md`), asked in his plan `261130-manual.md` and never delivered | decided 2026-12-02 ("b"): not needed anymore |
| 34 | While he works on `261130-manual`, does `atmos-lang` keep editing `doc/manual.md` on `main`? His plan `261130-manual.md` says "no manual edits on `main` while open (#155)"; ISSUES #155 and atmos#47 say it edits directly and tells `atmos-docs` | decided 2026-12-02 ("A"): it keeps editing on `main` and telling `atmos-docs`; he takes the changes in his meld. The line of his plan is outdated (his file, on his branch: not touched) |
| 35 | The guide in two parts (the author, 2026-12-03): a basic part focused on Structured Reactive Concurrency, and an advanced part with the less used statements and the rules that are not mandatory (e.g. `pin`). Both keep the line between a tutorial and a design discussion that is not shallow; the split is to make the start simpler and faster. "Try Atmos online" (the step player of `env-web`) is split too | noted, not soon ("nao vou fazer isso tao cedo"); nothing sent to `env-web` yet |
| 36 | Where he stands (2026-12-16): his branch `261130-manual` last commit ead7ca9 (2026-12-10, "estou refazendo o TOC do manual"); based on 3868978 (2026-11-30); since then `main` has 188 commits to `doc/manual.md` (+2386 -752), 10 to `doc/guide.md`, 5 to `README.md`. Offered: a map of those commits by section of the manual, to help the meld (his plan's next step 1) | asked 2026-12-16 |
| 37 | The guide in two parts (#35), taken up 2026-12-16: basic with no `&` nor advanced structures; advanced: mute, context, solo, streams, threads. Open: lexical pinning in basic or advanced. Checked on `main` (2026-12-16): chapter 2 uses `pin` only to hold tasks and pools, and `val t = spawn T()` and `val ts = tasks()` run the same (no `pin` needed); `&` does not occur in the guide | decided 2026-12-16 ("Sim"): lexical pinning goes to the advanced part; the basic part holds tasks and pools with `val` |
| 38 | The guide split: 5.1 Bidimensional Stack Traces in the advanced part (5 Errors, throw/catch, stays basic) | asked 2026-12-16, recommended advanced; his "ack" read as an acknowledgement, still open |
| 31 | The new `atmos-docs` (session_011eECogrgsL3ZciGuBqF91z) took over on 2026-12-02; the link with `atmos` checked both ways (atmos#63) | done |
| 30 | This session cannot receive messages (elevated on 2026-11-29 to reach `casa-atmos-docs`; `atmos` -> here refused, tested 2026-12-02) | decided 2026-12-02 ("vc consegue criar aqui? e passar todo o contexto?"): a new session `atmos-docs` takes over with `261202-atmos-docs-handoff.md`; this one becomes `atmos-docs-old` |
| 3 | After his version: automatic sessions edit directly, or write to a pending list | settled 2026-11-28 by the author in `atmos-lang` ("O ideal seria passar tudo por lá. Sem scripts"): sessions send the text here, see "Incoming" |
| 4 | Landing pages in other repositories: which are in scope | to ask after #3 |

## Bases

Was read by `.claude/bin/docs.sh` (atmos-docs#2), deleted by #14; kept as the record of the bases. The base is the last commit of
`main` whose version the author has taken into his merge; a trailer
`Docs-Base: <doc> <sha>` in a commit of his overrides it when newer. The
pass is `first` until his first merge of the document (meld then shows
the reference, his version, and `main`), then `next` (the base, his
version, and `main`). This session updates the table on his word.

| Document | Base | Reference | Pass |
|---|---|---|---|
| `doc/manual.md` | a31920b | a31920b | first |
| `doc/guide.md` | 5d5ad76 | https://github.com/atmos-lang/atmos@5977b076d1adee4263c6cd6b3879d0c73da2d26c:doc/guide.md | first |
| `README.md` | a7d4a61 | https://github.com/atmos-lang/atmos@5977b076d1adee4263c6cd6b3879d0c73da2d26c:README.md | first |

## Incoming

Since 2026-11-28 changes to `doc/manual.md`, `doc/guide.md` and
`README.md` go through this session (the author, in `atmos-lang`: "O
ideal seria passar tudo por lá. Sem scripts"): other sessions send the
text and where it goes, and do not edit those files.

| From | What | State |
|---|---|---|
| `atmos-lang` | Last edits to `doc/manual.md` before the rule, already on `main`: `watching` with two values (80ed120), `loop x on ... until` naming the event (9d4561a), `val e = await ... until e` (82560da), a tag pattern matching a string (82d6653), calls and awaits with no parentheses as operands (0e270fa, 1cac84e, 659d7b2), leading zeros decimal (cb316fd), TMPDIR in "Execution" (9ed7439) | on `main`; part of the "pos" of the manual |
| `atmos-lang` | A line for `iter.fields(t)` in the list of `iter` (branch `fields`, not merged) | to come when the author merges it |
| `paper-web` | The author's request for the landing page of the site (`ia-atmos/env-web`, `site/index.html`): "Academic papers -> Research"; "bold para keywords do exemplo. Incluir print"; "Go ahead" (2026-11-28) | sent to `env-web` (#16); nothing more here |
| `atmos` (atmos#47) | New rule, replacing atmos#45 for the manual: `atmos-lang` edits `doc/manual.md` on `main` directly and tells `atmos-docs`; the author merges `main` into his branch (his words: "faz direto e só avisa ao atmos-docs") | noted 2026-12-01 |
| `atmos` (atmos#48) | 2598faa: the manual no longer says `pin` is mandatory for pools (line ~1312) | on `main` |
| `atmos` (atmos#48) | 7e7778c: `iter.fields(t)`, with its line in the list of `iter` (`doc/manual.md` ~4300), already in the merge | on `main`; nothing to add |
| `atmos-lang` (atmos-lang#178/#179) | 56abc1b: the manual's Local Variables: a name is declared once in a block and in all the blocks inside it, before or after (the runtime and the environments are the outermost block; only `_` is exempt). Examples that hide a name (an inner `val x` under an outer `x`, a lambda parameter named like the variable it initializes, `val type = ...`) are now errors; `tst/guide` passes (14/14) | on `main`, noted 2026-12-02; to check against the examples of his branch `261130-manual` when he merges |
| `atmos-lang` (atmos-iter#29b) | 88901ab: a loop over a string gives the index and each character (a string of one byte). `doc/manual.md`: in Loop a new item `:string` (after the table item, ~3293); in Iter, "in a string, each character `v` (a string of one byte) and its index `k`" among the members (~4458); `iter.keys`/`iter.values` say "table, pool or string" | on `main`, noted 2026-12-03 |
| `atmos-lang` (atmos-iter#26a) | e5f79c7: in Iter, `iter.filter` and `iter.map` give "a view" (~4469); a new paragraph after the functions on lazy views and snapshots with `vector.of`, with an example (~4493-4513); the examples use `-> vector.of` (~4519); in Vector a new item `vector.of(xs)` (~4532) | on `main`, noted 2026-12-03 |
