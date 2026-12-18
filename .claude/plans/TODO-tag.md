# TODO of the session `atmos-tag`

Whether the tag of a table gets a more primitive form (`atmos-iter#17`,
moved here on 2026-11-22). Material: `261122-tag.md` (from
`atmos-lang`). Items are `#N`; those born here are `atmos-tag#N` from
other sessions. The branch of this session is `tag-rebased` (the author, 2026-11-22: the remote `tag` keeps an old base and is not used).

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Where the tag lives: a plain key `"tag"` (today, with the skip of `atmos-iter#14a`) or a field in the header of `ATab`, out of the keys | Decided 2026-11-22: `#1b` (his answer: "B") |
| `#2` | How a program reaches the tag: `t.tag` and `t@"tag"` both reach the header, only `t.tag`, or a new form | Decided 2026-11-22: `#2a` (his answer: "A"); on the branch `tag-rebased` |
| `#3` | What a tag may hold: a string or nil only (the prototype), or any value | Decided 2026-11-22: `#3a` (his answer: "a"); on the branch |
| `#4` | Whether a tag is its own type at run time, or stays a string (`:x == 'x'`) | Decided 2026-11-22: `#4a` (his answer: "a"), a string as today |
| `#6` | T1 (from `atmos-native`, atmos#224, 2026-12-18): the types as the first tags, at fixed indexes, so that `is.type` is the walk of `a_tag_under` | Prototype on `tag-types`; measured; put to him, recommended `#6a` |
| `#7` | T2: bit-prefix codes for the hierarchy of tags | Decided 2026-12-18: adopt, 32 bits split 16/8/5/3, the types apart in the last 5/3 with the first two groups zero (his answers "16/7/5/4", then "tem que mudar pra 16/8/4/4 ... 4/4 so para os tipos", then "16/8/5/3"); prototype on `tag-types` |
| `#9` | `dead` and the status of a task: not in the type, which is constant | Decided 2026-12-18 (his "B", then "C"): a type is constant; `:dead` is a state that `??` tests apart with `is.dead(v)`, with no subtypes; `:xtask.done` and the other states go, `t ?? ::done::` says it; `::x::` on a dead task is an error; a dead table is still `:table`, and its use is an error; on `tag-types` |
| `#8` | What the header of an object holds for its tag: the index in the registry (the prototype, codes in a table by index) or the code of bits itself | Decided 2026-12-18: `#8b`, the code (his answer: "B"); done on `tag-types` (step 1 of `261218-tag-codes.md`): the header and the tag hold the code, read from the high bits down, a table of Atmos maps code to index; all suites and 96 configurations pass; `??` a tie with main |
| `#10` | From `atmos-values` (2026-12-18, his "sim, leve o byte 5/3 ao atmos-tag"): the `type` byte of AVal and of AObj is the 5/3 part of the type code | Decided 2026-12-18: `#10a` (his "#10A"); done on `tag-types` (step 2): AType is 5/3, names with the subtype (`#13a`), the code of a type is the byte of its values but for nil and a native pointer; all suites and 96 configurations pass |
| `#11` | The plan for `#8b` + `#10a`: the code read from the high bits down, the type in the last byte | Decided 2026-12-18: approved (his "sim"); the plan is `261218-tag-codes.md` |
| `#12` | From `atmos-values` (his "sim, leve a tag estatica ao atmos-tag"): a tag value holds its code, with no pointer | Decided 2026-12-18: adopt (his "sim, leve a tag estatica ao atmos-tag"; atmos-values recorded "how and when are decided there"; his "nao decidido? confira"); done on `tag-types` (step 3): a tag value holds its code, its name lives in the registry (`a_tag_ostr`), `A_BYTES_OF`/`A_TAG_OF` of a tag go there; `A_COUNTED` is `A_BYTES` in every build; all suites and 96 configurations pass; `??` and copies a tie with main |
| `#13` | From `atmos-values` (his "1.1", 2026-12-18): C names with the subtype (`A_NUMBER_INTEGER`, `A_NATIVE_RESOURCE`, `A_SLICE_BYTES`, `A_TAG_GOTO`...), one list with `A_TY_*`; a second rename for the ports | Decided 2026-12-18: `#13a`, the names with the subtype, with step 2 (his "#13a") |
| `#14` | Merge of `tag-types` (`#6` to `#13`, steps 1 to 3 and the manual) | Decided 2026-12-18: approved (his "A"); merged on main as 44750eb1 (atmos-lang), ISSUES-atmos row 224 at 0e2483fd |
| `#15` | From `atmos-values` (his "sim"): pointer and tag swapped, `native` on the frontier, so that the byte of a native pointer is its code | Decided 2026-12-18: now, with the merge (his "troca ponteiro e tag ja, junto com o merge"); done, head ffe3c885 with the fix of :clock (his "4.1" in atmos-lang) |
| `#16` | From `atmos-values`: `nil` with a byte of its own, byte 0 invalid, so that byte == code for every type | Decided 2026-12-18: adopt (his "sim"), a step of its own on the branch `tag-nil` (his "B" over the offset byte + 8): nil is (1<<3), byte 0 is A_INVALID; zeroed memory is made nil where read (globals A_NIL_INIT, the generated globals and constants, frames, trails, patterns, roots, threads); A_CHK stops on a value of byte 0 in the builds of the tests |
| `#17` | Merge of `tag-nil` (`#16`) | Decided 2026-12-18: approved (his "A"); merged on main as 691429a7 (atmos-lang), ISSUES 909c892f |
| `#18` | The C natives of the ports with `static AVal` and no initializer (doom 21, env-iup 1) | Decided 2026-12-18: `atmos-lang` hands them to the sessions of doom and env-iup (his words) |
| `#5` | Merge of `tag-rebased`: hand it to `atmos-lang` to measure the ports and merge | Decided 2026-11-22: approved (his answer: "Sim"); handed to `atmos-lang` |

## A. Waiting for the author (one at a time)

(nothing)

## Reopened 2026-12-18 (atmos-native, atmos#224)

- `#6` T1. Prototype on the branch `tag-types` (on main ccf2541): the 32 type
  names (`nil` ... `dead.slice.table`) are registered first (A_TY_*),
  `a_type_id(v)` gives the index of the type with its subtype, and
  `a_is_type` is `j<=A_TY_LAST` then the parent walk. Measured (20M
  `??` each, 3 runs, main vs T1): no difference beyond the noise (about
  5 to 12 ns per test either way). Gain: one mechanism, no FIRST table
  and no memcmp; `a_typename_sub` can become `TYPE_NAMES[a_type_id(v)]`.
  `ATMOS_ASAN=1 make test` passes. `#6a` adopt; `#6b` keep the text.
- `#7` T2. Bit prefixes: O(1) `under`, but the walk is 0 to 3 steps in
  real hierarchies, a width per level adds an error ("too many tags under
  :X"), and the dense registry would need a second field. `#7a` adopt;
  `#7b` no (recommended). He asked to reconsider (2026-12-18): the
  state of a value stays in the object, so the code of a type is made at
  the test, not kept in the AVal; 32 bits, not 64 (the header of every
  object would grow from 24 to 32 bytes). Counts of the ports
  (atmos-lang, 2437 files): 1879 roots, depth at most 4 (one tag,
  `:Bad.Walking.Spiky.Sleeping`), at most 107 children at level 2
  (`:level` in sdl-tux), 9 at level 3, 1 at level 4; `to.tag(...,
  :hash)` adds roots with the assets. He chose 16/7/5/4 (65535 roots,
  127, 31, 15), then 16/8/5/3 (`#7`, the final split). Prototype: the index stays in the header, a_tag_codes
  and a_tag_masks by index; `under` is one mask compare; a fifth level or
  a full group stops the program ("more than 4 levels", "too many tags
  under :X"); cases tag-err-08, tag-err-09. `??` measured: a tie with
  main, within the noise.

- `#9`, on the branch (2026-12-18): `type(v)` is constant (`:xtask`,
  `:table`, never `:xtask.done` nor `:dead.table`); `:dead` is a
  registered tag that `a_is` tests first (a_tag_dead); `is.dead(v)`;
  `a_task_at` errors on a task out of scope ("unexpected dead task"); no
  guard for the old `:xtask.done` and `:dead.table` (the author: no
  worry about legacy), they are plain tags. Tests
  rewritten: `:xtask.done` to `::done::`, `:dead.<kind>` to `:dead`
  (and `&& ?? :<kind>`); golden 0183 by a `sub` in adapt.py. Manual not
  updated yet (after his approval).

- 2026-12-18, his answers to the review: `data.status(t)` stays
  (`:running`, `:suspended`, `:done`; an error on a dead task);
  the state of any value is `::dead::`, reserved as `::done::` (`v ??
  ::dead::`), so `:dead` is a plain tag again and `is.dead` stays as
  the raw function. On the branch, with main merged (the renames
  A_BOOLEAN...); case dead-02; all suites and 96 configurations pass.
- Plan for `#8b` + `#10a` (to confirm): the code read from the high
  bits down (root 16, then 8, 5, 3 in the lowest byte), so that the code
  of a type is its byte `type5<<3 | sub3`, the mask of a tag comes from
  its code (the lowest group not zero), the header holds the code, and
  the map from code to tag is a table of Atmos (ATab by integer).

## Settled by the session, to be confirmed

On the branch `tag-rebased`, reversible by not merging:

- `#1b` + `#2a` (2026-11-22): `ATab` has a field `tag`; `a_tab_get`
  and `a_tab_set` send the string `"tag"` to it, so `t.tag`,
  `t@("tag")`, `[tag=...]`, `:T [...]` and `X.load` reach it and no
  walk sees it (`next(t,"tag")` is an unknown key). `??` over a table
  and `toggle_evt` read the field with no lookup. A pattern with a tag
  (`a_is`, `a_gte`) checks it apart. `X.copy` copies it; `a ++ b`
  takes the tag of `b`, else of `a` (as the keys did). `X.dump` writes
  a tag that is not an identifier as the first field
  (`[tag="not a tag!", 1]`, was last; `dump-01.out` changed). Manual:
  a paragraph in "Hierarchical Tags". Cases `tag-01`, `tag-err-01`,
  `tag-err-02`.

## D. Decided by the author

- `#1` (2026-11-22): `#1b`, the tag is a field in the header of
  `ATab`, never a key.
- `#2` (2026-11-22): `#2a`, the name `tag` is reserved: `t.tag`,
  `t@("tag")`, `set t.tag` and `[tag=...]` all reach the header.
- `#3` (2026-11-22): `#3a`, a tag is a string or nil; any other value
  is an error (golden `0243` accepted as a departure).
- `#4` (2026-11-22): `#4a`, a tag stays a string at run time.
- `#5` (2026-11-22): merge approved; `atmos-lang` measures the ports
  and merges `tag-rebased`; then `atmos-iter` drops the skip of `#14a`.

## Later (not yet put to him)

- `atmos-iter` told on 2026-11-22 that `#1b` is decided; it drops the
  skip of `#14a` when `tag` merges.
