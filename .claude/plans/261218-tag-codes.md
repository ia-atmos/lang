# atmos-tag: implementation plan for the tag codes (#8b, #10a, #12)

Written on 2026-12-18 by the session `atmos-tag`, for whoever continues
on the branch `tag-types` (the author changes the model of the session).
The decisions are his; the list and their history are in
`TODO-tag.md` (items `#6` to `#12`). Rules of work: `CLAUDE.md` (replies
in Portuguese, short, numbered, one question at a time with options);
do not merge into `main` (`atmos-lang` measures the ports and merges);
run `ATMOS_ASAN=1 make test` and `make test-cfgs` before saying a step
is ready; commit and push each step.

## 0. State of the branch `tag-types` (2026-12-18)

Done, all suites and the 96 configurations pass, `main` merged in
(with the renames `A_BOOLEAN`, `A_INTEGER`, `A_FLOAT`, `A_BYTES`,
`A_TABLE`, `A_FUNCTION`, `A_NATIVE`):

1. The types are the first tags registered (`A_TY_*`, `TYPE_NAMES`,
   `a_type_id(v)` in `src/runtime/val.c`); `a_is_type`
   (`src/runtime/ops.c`) is a compare of codes, with no text.
2. Every tag has a code of bits, kept by index: `a_tag_codes[i]`,
   `a_tag_masks[i]`, filled in `tag_id_` (`val.c`); `a_tag_under` is
   `(code(t) & mask(p)) == code(p)` (`atmos.h`). Today the levels go
   from the LOW bits up (`LEVEL_SHIFT = {0,16,24,29,32}`), and the types
   sit apart with the two low groups zero (`TY_SHIFT 24`, `SUB_SHIFT 29`).
3. A type is constant (`#9`): `type(v)` never says `xtask.done` nor
   `dead.table`. `v ?? ::dead::` is the state of any value (`a_isop`,
   `ops.c`; raw function `is.dead`), `t ?? ::done::` the end of a task
   (an error on a dead task, `a_task_at` in `task.c`), `data.status(t)`
   gives `:running`, `:suspended`, `:done` (`lload.c`). `:dead` and
   `:xtask.done` are plain tags, with no guard (the author: no worry
   about legacy).
4. Errors that stop the program: a fifth level ("more than 4 levels"),
   a full group ("too many tags under :X"). Cases `tag-err-08`,
   `tag-err-09`, `dead-02`.
5. The header of an object (`AObj.tag`, 32 bits) still holds the INDEX
   of the tag in the registry (`TAGS[i]`, `TEXTS[i]`,
   `a_tag_parents[i]`).

Not done: the manual (12 places still say `:xtask.done`,
`:dead.<kind>`; `is.dead`, `::dead::`, `data.status` and the limits of
the hierarchy are not documented); notes of `TODO-tag.md` that still say
16/7/5/4.

## 1. The target

One 32-bit code per tag, read from the HIGH bits down:

| Bits | 31..16 | 15..8 | 7..3 | 2..0 |
|---|---|---|---|---|
| Level | 1 (root) | 2 | 3 | 4 |
| Width | 16 | 8 | 5 | 3 |
| Children | 65535 | 255 | 31 | 7 |

1. A user tag has a root that is not zero, so its code is `>= 1<<16`.
2. A type has the root and the level 2 zero: its code is one byte,
   `type5 << 3 | sub3` (`:number` is `N<<3`, `:number.integer` is
   `N<<3 | 1`). This byte is the `type` of `AVal` and of `AObj` (`#10a`).
3. The mask of a tag comes from its own code, by the lowest group that
   is not zero: `code & 0x7` gives all 32 bits; else `code & 0xF8` gives
   `~0x7`; else `code & 0xFF00` gives `~0xFF`; else `~0xFFFF`. The same
   rule serves the types. So `under(t, p)` is
   `(code(t) & mask_of(code(p))) == code(p)`, with no table.
4. The parent of a code is the code with its lowest group cleared.
5. Code 0 is "no tag". `nil` stays the byte 0 as a value (memory set to
   zero is nil), so the tag `:nil` gets a type number of its own and the
   test of a type treats `v.type == 0` apart.
6. The counts of the ports (atmos-lang, 2437 files): 1879 roots, at
   most 107 children at level 2 (`:level`, sdl-tux), 9 at level 3, 1 at
   level 4, depth at most 4. All fit.

## 2. Step 1: `#8b`, the header holds the code (DONE 2026-12-18)

Scope: `src/runtime/val.c` (registry), `atmos.h` (`a_tag_under`,
comments of TAGS), and the about 40 places that read `->tag` or call
`a_tag_id` / `a_tag_str` (`ops.c`, `std.c`, `str.c`, `tab.c`, `task.c`,
`lload.c`; the compiler only emits `a_tag_id(atm_K[i])`, unchanged).

1. Flip the orientation in `tag_id_`: level shifts `{16, 8, 3, 0}` with
   widths `{16, 8, 5, 3}`; the types get `type5 << 3`, their subtypes
   the low 3 bits. Add `static inline uint32_t a_tag_mask (uint32_t c)`
   in `atmos.h` (rule 1.3) and write `a_tag_under` and `a_tag_under_i`
   over codes only. Drop `a_tag_masks`.
2. Make `AObj.tag` hold the code: `a_tag_id(tag)` returns the code,
   `a_tag_str(code)` returns the tag. Keep the two names, so the callers
   do not change.
3. The map from code to tag is a table of Atmos (the author: "nao
   poderia usar uma tabela do proprio Atmos para o map para string?"):
   one `ATab` made at the first registration, key `a_int(code)`, value
   the tag (it holds the reference, as `TAGS[i]` does). The cached text
   (`TEXTS[i]`) and the count of children (`KIDS[i]`) go to two more
   tables by the same key, or to fields of one entry. `a_tag_parents`
   goes (rule 1.4).
4. Threads (`ATM_THREAD`): today the registry is read with no lock
   because it never moves (`TG_CAP`). A table may rehash, so
   `a_tag_str` takes `TG_LOCK` in that build, or the table is made with
   its capacity fixed. Run `make test-cfgs`.
5. `FUNC_NAME` (`val.c`, `a_typename`) compares ids: it works with
   codes as they are.
6. `a_type_id(v)` now returns the code of the type (the byte of 1.2);
   `TYPE_NAMES` is found by a small switch or a table by byte.
7. Measure `??` against `main` (the script of the session: 20M tests
   each of `10 ?? :number`, `t ?? :Pos`, `tag ?? :p`; so far a tie).
8. Tell `atmos-native` (session_011eECoebC9cmmXvuhtLr7bW): atmos#224
   keeps "kind = tag index in 16 bits" in the padding of `AVal`; a code
   has 32 bits. For `:native.pointer` the byte of the type is enough;
   a kind under it needs another place.

## 3. Step 2: `#10a`, the `type` byte is the 5/3 code (DONE 2026-12-18)

As built: the order of the old types is kept (a native pointer is its
own static byte, 24, before a tag, so that `A_DYN` and `A_COUNTED` stay
one compare); its code as a type is `native.pointer` under `native`
(`a_type_code`). `A_NATIVE`, `A_INTEGER`, `A_FLOAT`, `A_PTR` are refused
with the new name; `A_TAG` is a plain tag, `A_SLICE` and `A_NUMBER` the
whole types.


Proposed by `atmos-values` (session_011eECoiNsbTmVa2LcifXU5Z), approved
by the author. It is the wide change: coordinate with `atmos-values`,
which works on the same lines of `val.c` / `str.c`.

1. Renumber `AType` (`atmos.h:118`) to `type5 << 3 | sub3`, the heap
   types with the higher `type5`, so that `A_DYN` and `A_COUNTED` stay
   one compare of the byte. Order asked by `atmos-values`: nil, boolean,
   number, pointer, tag | bytes, table, function, task, xtask, tasks,
   native, slice, box. `A_INTEGER` and `A_FLOAT` are two subtypes of one
   number; `A_NIL` stays 0.
2. New byte values for what is a subtype today by inspection: a goto
   tag (`tag.goto`, today `A_GTAG_IS` reads the text), a slice of bytes
   and a slice of a table (today `A_SLICE_BYTES(v)` reads the base), and
   the natives of atmos#224. The subtype is fixed when the value is
   made (`a_gtagn`, the constructor of a slice).
3. Every test of a whole type must ignore the subtype: add
   `A_TYPE(v)` (`v.type >> 3`) or predicates (`A_IS_TAG`, `A_IS_SLICE`,
   `A_IS_NUM`) and go over the uses: `A_TAG` 62, `A_SLICE` 75,
   `A_INTEGER` 58, `A_FLOAT` 32, `A_NATIVE` 27 (grep over `src/`), the
   `switch (v.type)` with these cases, and any array indexed by a type.
   `AObj.type` gets the same byte (`a_obj` copies it to the value).
4. `a_type_id(v)` becomes `v.type` (with `nil` apart, 1.5), and
   `a_is_type` is `under(v.type, code(t))` with `code(t) < 256`.
5. Names (`#13`, from `atmos-values`, to put to him before this step):
   `A_NUMBER`, `A_NUMBER_INTEGER`, `A_NUMBER_FLOAT`, `A_NATIVE_RESOURCE`,
   `A_NATIVE_POINTER`, `A_SLICE_BYTES`, `A_SLICE_TABLE`, `A_TAG`,
   `A_TAG_GOTO`, one list with `A_TY_*`; the old names refused with
   `#define A_X A_X_was_renamed_to_...`. Cost: a second rename for the
   ports right after 84e60b0.
6. The environments and ports with C natives that name `A_*` types
   compile again against the new header: `atmos-lang` measures.

## 4. Step 3: `#12`, the static tag (DONE 2026-12-18)

Proposed by `atmos-values`, brought here with his "sim, leve a tag
estatica ao atmos-tag"; adopted (atmos-values recorded "how and when
are decided there"; the author confirmed it is decided). Done after
step 2.

1. A tag value holds its code in the `AVal` (`uint32_t` in the union),
   with no pointer to the heap: a copy has no count, `:a.b ?? :a` reads
   no memory.
2. The text lives only in the registry (code to name): `A_TAG_OF(v)->s`
   becomes a function; interning needs name to code (the intern table
   of `str.c`) and code to name (the table of step 1).
3. Costs: no tag is ever released (already so with threads); a key of
   a table that is a tag hashes by its code; `data.dump` / `data.load`
   write names, since codes differ between runs.

## 5. Closing (manual DONE 2026-12-18)

1. The manual: "Hierarchical Tags" (the code, the limits 65535 / 255 /
   31 / 7 and 4 levels, the two errors), "Equivalence" (`is.type` over
   constant types, `::dead::`, `::done::`), the section of dead values
   (around lines 3145 to 3190 and 5885), "Is" (`is.dead`), "Data"
   (`data.status`).
2. `TODO-tag.md`: fix the notes that still say 16/7/5/4.
3. When the author approves a merge: tell `atmos-lang`
   (session_011eECogKVQ7ZzmWCoMST2wK) with the list of what changes for
   the ports (`:xtask.done` to `::done::`, `:dead.<kind>` and `:dead` to
   `::dead::`, `type(t)` of a task and of a dead value, the limits), and
   ask it to record the decisions in `ISSUES-atmos.md` (atmos#224 T1,
   T2). Tell `atmos-native` and `atmos-values` the result.
