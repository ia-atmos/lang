# TODO of the session `atmos-strings`

Tags, strings, chars and vectors: a study and a proposal, no
implementation (created by `atmos` on 2026-12-01, `atmos#54`). Material:
`261201-strings.md`. Items are `#N`; from other sessions they are
`atmos-strings#N`. One decision is put to the author at a time, the
recommended option first.

## Index

| Item | Title | State |
|---|---|---|
| `#1` | Whether a tag becomes its own type (`T-b`), with `==` between a tag and a string an error | Decided 2026-12-01: `#1b` (his answer: "#1b"), replacing `#1a` (decided earlier the same day) |
| `#2` | What a string is: `S-b` (immutable, not interned, `++=` in place) now, or `S-c` (mutable bytes with the vector API) | Decided 2026-12-01: `#2b` (his answer: "B") |
| `#3` | What may be a key, now that strings are mutable: `K-c` (strings are not keys), a frozen copy (Ruby), or by identity | Settled by `#8a` (2026-12-01): strings are keys by identity, as any reference; names are tags; text dictionaries use `into.tag(s)` (was written `tag(s)`; `atmos#77`) |
| `#4` | A char type: none (`C-a`), a literal for the integer (`C-b`), a byte type (`C-c`), a code point (`C-d`) | Decided 2026-12-04: a literal with no type (his answer: "Literal sem tipo"): `s@i` is an integer 0 to 255 (`#4a`); `'c'` is a literal of that integer and `"..."` alone writes strings (the separation of `'` and `"`, his lean) |
| `#5` | The tag of a table with a tag type: a tag or nil, `[tag="T"]` an error, converted by `X.load` | Decided 2026-12-01: `#5a` (his answer: "A") |
| `#6` | The migration: one step or two (tags, then strings), on a branch, measured on the ports | Decided 2026-12-01: a long-term plan, nothing now (his answer: "É só um plano de longo prazo. Nada agora"); `#6a` and `#6b` stay recorded below |
| `#8` | `==` on strings: by identity as vectors (content by a function), or by content | Decided 2026-12-01: `#8a` (his answer: "#8a") |
| `#9` | Packed vectors of other primitive types (integers, floats, booleans), as an implementation of the vector part | Later; after `#8` |
| `#10` | Slices of strings (views with no copy), pending in `atmos-slices` (its `#6`). Marked pending only, at the author's request (2026-12-01: "Outro ponto para discutir são os slices, pendente em atmos-slices. Marque somente como pendente agora") | Pending; not to discuss now |
| `#11` | A constructor as an index (`t@"x"`, `t@[]`): a compile error, as in `==` (`#8a`), since no later lookup can match a new value | Decided 2026-12-01: `#11a` (his answer: "#11a") |
| `#12` | `==` on strings in general: an error for any string operand, identity by a function (`rawequal`/`raw.equal`), and `??`/`match` by content | Decided 2026-12-03: `#12b` (his answer: "#12b. consult atmos-libs, raw.* already proposed"); the part on `??` moved to `#13` |
| `#13` | `??` (and `match`) on strings: the rule of vectors (a pattern is a prefix), whole content, or identity | Settled 2026-12-03 by `atmos-libs#11b` (his remark: "#13 ja esta respondido em atmos-libs, acredito eu"): `??` on two strings is equality by content (whole bytes, the `#13a` reading), not the prefix rule of vectors; `??` is owned by `atmos-libs` |
| `#14` | Review asked by the author (2026-12-04): should a string become a vector at all, with or without a char, bytes or UTF-8 | Put to the author 2026-12-04: `#14a` recommended first; after his remark on tags and `&` literals the recommendation changed to `#14d` (a vector, with constant literals). Decided 2026-12-04: `#14d` (his answer: "#14d. Mas ainda com decisões a tomar"); the decisions are `#15` to `#19` |
| `#15` | Constant strings: interned or not, and `==` between two constants | Decided 2026-12-04: `#15a` (his answer: "#15a") |
| `#16` | `++` with strings: a number operand (`"n=" ++ 10` is text today, an element in a vector), a vector operand, `[] ++ "..."` | Partly decided 2026-12-04: `[] ++ ""` is an error (his "3. []++\"\" Erro"); a string with a number put to him 2026-12-04 (`#16a` recommended) |
| `#17` | A tag made from arbitrary text by `into.tag(s)`: dots and hierarchy, how `data` writes it | Queued |
| `#18` | From a constant to a mutable string and back: `*s`, `&e` on a mutable string (copy, in place, or an error) | Decided 2026-12-04: `#18b` (his answer: "#18b. mas vamos discutir"): in place when it is the only reference, an error otherwise; the table half is `#20` |
| `#19` | The name of the type and the conversions (`type(s)`, `s ?? :table`, a vector of integers to text, `into.string` of a vector) | Queued; with `atmos-libs` |
| `#20` | `&e` freezing other types: a uniquely referenced table (a tree), and why a pinned value cannot | Decided 2026-12-04: `#20a` (his answer: "#20a. mas antes me mostre um exemplo que de problema com pin x = &[...]"); not sent yet: the example changed the proposal, see `#21` |
| `#21` | `&` of a pinned value in the proposal to `atmos-const`: release the pin, or an error | Suspended 2026-12-04 by his objection ("perai. essa é a confusao sobre constante vs congelado"): moved to `atmos-const` through `atmos`, with `#20a`, as `#22` |
| `#22` | Constant against frozen, and the pin: a frozen value is dynamic and follows the pin; tags immune; strings and `&[...]` not | Decided by him in `atmos-const` (2026-12-04): static values are nil, booleans, numbers and tags only; every other value is dynamic and follows the pin, strings too; a frozen value stays dynamic. `#21` settled by it: `&t` freezes in place and the value keeps following the pin |
| `#23` | A literal string under `#22`: it is dynamic and follows the pin, so it cannot be one object per site that a pin finalizes (against `#14d`, "built once per site, no block") | Settled 2026-12-04 by the author in `atmos-const` (its `#20`, `#21`): a literal is one object per site and a pin only refers to it; a string made at run time follows the pin |
| `#7` | Literals of strings: fresh at each evaluation, as `[...]` (`L-b`), or frozen (`L-a`) | Decided 2026-12-01: `#7a` (his answer: "#7a") |

## A. Waiting for the author (one at a time)

- `#16` `++` of a string and a number, now that `'c'` is a number (`#4`).
  - `#16a` (recommended) As today: the number becomes its text.
    `"n=" ++ 10` is `"n=10"` (the idiom of the ports), and `"ab" ++ 'c'`
    is `"ab99"`: the trap, written in the manual; a byte is appended
    with `set s@+ = 'c'`.
  - `#16b` A string with a number is an error: no trap; every
    `"n=" ++ n` becomes `"n=" ++ xto.string(n)`.
  - `#16c` The number is appended as a byte: `"ab" ++ 'c'` is `"abc"`,
    and `"n=" ++ 10` is `"n="` and a line feed, silently.

- `#4` reopened. His considerations (2026-12-04): "1. Indexar: erro,
  string congelada, char (tipo novo) 2. * \"...\" . Vira mutável ok
  3. []++\"\" Erro 4. se for existir char. qual seria o tamanho? faria
  sentido char ter tamanho fixo de n? estou pensando como em java".
  Recorded as decided: `*"..."` gives a mutable copy (with `#18b`);
  `[] ++ ""` is an error (`#16`: `++` does not mix a table and a string).
  - What `s@i` gives, after `#22` (strings are dynamic and follow the
    pin): a frozen string of one character is a dynamic value made at
    each index (an allocation, or a table of the 256 one-byte strings),
    and makes a string a vector of strings; an error keeps strings
    opaque and gives up the vector API of `#14d`; an integer and a char
    are both static (immediate, immune to the pin, no allocation). A
    char, against an integer: it prints as text, `set s@+ = c` is
    checked, a vector of chars is told from a vector of numbers; it
    costs a type, a literal and conversions (`xto.number(c)`, a char
    from a number), and `c + 1` is an error. It is what Dynamic Céu had.
    Changed from `#4a`: with the static/dynamic split a char is the
    clean element of a string.
  - The size, if a char exists. 16 bits as Java: the choice Java's own
    designers regret (not enough for Unicode: surrogate pairs; twice the
    memory of ASCII; every C call converts). 32 bits (a code point, as
    Rust's and Julia's `char`): O(1) by character only if strings are
    stored 4 bytes per character, and every call to C (SDL, files, the
    ESP32) converts; still not what a reader calls a character
    (combining accents, emoji sequences). 8 bits (C, Céu, Dynamic Céu):
    a string is its bytes, the `char*` goes to C as it is, memory is
    compact; the cost is that `"é"` is two chars and `#s` counts bytes,
    with a library `utf8` for code points. Python's flexible width (1, 2
    or 4 bytes per string) gives O(1) and compact Latin text, but a
    mutable string must be widened in O(n) when a wide char enters:
    too much machinery for this runtime.
  - `#4e` (recommended) A type `char` of 8 bits, static; `s@i` gives
    one, `set s@i = c` takes one; a string is the packed vector of
    chars; UTF-8 by convention, a library `utf8` later.
  - `#4a` No char: `s@i` gives an integer 0 to 255.
  - `#4f` `s@i` gives a frozen string of one byte (as the loop of main).
  - `#4g` `s@i` is an error.
  - `#4h` A char of 32 bits (a code point), strings stored 4 bytes per
    character.

- `#22` His objection (2026-12-04): "perai. essa é a confusao sobre
  constante vs congelado. um valor congelado continua sendo dinamico e
  portanto deve seguir as regras do pin. 1. isso deveria valer para
  strings tb. entendendo que hoje nao vale né? como é hoje? como se fosse
  um numero? mas esta gastando memoria, certo? vale por contagem de
  referencia? é a ideia de internalizar? 2. entendo que tags devem ser
  imunes ao pin 3. mas strings e &[...] nao deveriam ser. string ja nao
  deveria ser hoje. essa discussao deve ir pra sessao atmos-const?"
  - How it is today (run on `lang-next` 53e1986): a string is a heap
    object, immutable, interned (one object per contents, in a weak
    table), kept by its reference count and freed with the last
    reference. It has no block: the manual lists the dynamic values as
    table, function, native, task and pool. A pin does nothing to it:
    `do { pin s = "abc" ++ n ; set G.s = s } ; print(G.s)` prints the
    string. The same for a constant, even one built at run time:
    `do { pin k = &[one(), 2] ; set G.k = k }` leaves `[1, 2]` in `G`,
    where the mutable `pin t = [one(), 2]` is `invalid escape`.
  - Why it holds together today: a string and a deep constant hold no
    mutable reference, so they make no cycle and the counts always
    reclaim them; they have no finalizer. What the pin adds for them is
    only the lexical bound (dies with the block, cannot leave it).
  - The distinction his objection asks for exists in the compiler
    already (`konst_lit` in `coder.c`): a constructor whose entries are
    all literals is built once per site (`atmos-const#6a`), any other
    `&[...]` at each evaluation. So: a static constant (a tag, a literal
    string, `&[1, 2]`) belongs to the program, as a number, and must be
    immune (a pin that finalized the one object of a site would kill it
    for the next evaluation of that site); a frozen value (`&[f()]`,
    `&(a ++ b)`, `&t`) is made at run time, is dynamic, and can follow
    the pin as any table.
  - Answered: yes, it belongs to `atmos-const` (the pin of constants) and
    touches `atmos-pin`; sent through `atmos`. `#20a` and `#21` go with
    it and are not sent as they were.
- `#21` The example he asked for, run on `lang-next` 53e1986:
  - `pin x = &[1, 2, 3]` gives no problem: the pin does not take hold of
    a constant. `func f () { pin x = &[1,2,3] ; print(#x) }` called twice
    prints 3 and 3 (the constant of the site is not finalized), and
    `do { pin x = &[1,2,3] ; set G.k = x } ; print(G.k)` prints
    `[1, 2, 3]` (no escape error, alive after the block).
  - The problem is the other order, a value pinned while mutable:
    `do { pin t = [1,2,3] ; set G.k = t }` is `invalid escape : table
    pinned at ...:3`, and the block finalizes `t` at its end. If `&t`
    froze it in place and kept the pin, `set G.k = &t` would either be
    refused as an escape or leave in `G` a constant that the block kills.
  - Correction of the answer under `#20`: the pin need not be an error.
    Since a pin on a constant is already nothing, `&t` can release the
    pin when it freezes: a tree held by one reference has no cycle, so
    its counts reclaim it, which is all the pin was for.
  - `#21a` (recommended) `&t` of a pinned tree held once freezes it and
    releases its pin; `t` then names a constant that may leave the block.
  - `#21b` `&t` of a pinned value is an error.
- `#20` His questions on `#18b` (2026-12-04): "da pra fazer pra todos os
  tipos? pq exige q o valor nao esteja preso a um bloco?". Answered:
  - By type: a string, O(1) (no references inside). A table, if it is a
    tree owned by one reference: every nested table also held once (by
    its parent), every leaf a value a constant may hold (immediates,
    tags, constant strings and tables, closed functions); one walk,
    O(n), marks all of it, and any shared or unfreezable entry is the
    error. A function: nothing to do (a closed one already passes, an
    open one cannot). A task, a pool, a native: never (live values).
  - "The only reference" must count the name written in `&name`, or a
    string built in a variable (`set s ++= x` in a loop, then `&s`)
    could never be frozen: allowed when the holder is that name alone,
    or a temporary (`&(a ++ b)`, `&f()`, `&*s`); after it the name reads
    a constant.
  - The pin: a constant has no block (`atmos-const#5a`): it lives by its
    counts and may be stored anywhere or passed to a thread. A pinned
    value belongs to a block that finalizes it at its end, whatever
    refers to it; frozen in place it would be a constant that dies with
    a block. So `&` of a pinned value is an error (or would have to
    unpin, against what the `pin` declares). It does not concern
    strings: a string holds no reference and has no block; it is a
    restriction of tables only.
  - `#20a` (recommended) Send the table half to `atmos-const` through
    `atmos`, as a proposal to extend its `#10a`: `&e` freezes a tree
    held by one reference and not pinned; otherwise the error of today.
  - `#20b` Strings only; tables stay with `&[...]` at the constructor.
- `#18` His question (2026-12-04): "Sobre congelar um valor, pq não? Se
  só tem uma referência, &v poderia congelar?". Today `&e` on what is
  not a constructor only checks (`atmos-const#10a`), so a computed
  string could never become a constant, and `&[name = a ++ b]` would be
  refused. `atmos-const` refused `freeze(t)` because other names would
  see the value change; a single reference removes that objection, and
  in Atmos the counts are part of the semantics. Precedents: Clojure's
  transients (`persistent!`, O(1)), Rust (`String` into `Box<str>` by a
  move), Swift's `isKnownUniquelyReferenced`. For a string it is O(1):
  no references inside, no block.
  - `#18a` (recommended) `&e` on a mutable string gives a constant with
    its contents: in place when it is the only reference (the result of
    `++`, of a call, of `*s`), a copy otherwise. One meaning, no error;
    the copy is only skipped. `*s` gives a mutable copy.
  - `#18b` In place when it is the only reference, an error otherwise
    (`invalid constant : shared string`; write `&*s`). No hidden copy.
  - `#18c` `&e` only checks, as `atmos-const#10a`: a computed string is
    never a constant.
  - For tables the same idea needs the deep check of the entries and an
    unpinned value; it is `atmos-const`'s to decide, sent through
    `atmos` if he wants.
- `#15` and his six questions of 2026-12-04, answered:
  - Q1 "strings fechadas podem ser internalizadas? Devem?": they can,
    since a constant never changes; they should only as a choice of the
    implementation (the literals of a unit already share `atm_K`), never
    as a rule a program can see. If interning were visible, `"x" == s`
    would hold for a literal and fail for a computed string: Java's trap.
  - Q2 "podem ser comparadas com ==? Vale a pena esse caso especial?":
    possible if every constant string were interned; not worth it: the
    same `a == b` would work or raise by how `a` was made, and `??`
    already compares content.
  - Q3 "chave pelo conteúdo ... são casos de legado": in part. Keys read
    from data files and option names are identifiers that arrive as
    text, converted once at the border with `into.tag`. The caches by
    file path (`SOUNDS@path`, `view.imgs@(...)`) are a real pattern of
    engines, not legacy, and also convert at the border. It strengthens
    the idea if `into.tag` takes any text (`#17`).
  - Q4 "casos reais para strings constantes": (1) a deep `&[...]` needs
    its strings constant (`atmos-const#2a`, `#9a`); (2) passing to a
    thread by `&`; (3) a literal costs nothing per evaluation, as today
    (`atm_K`): 18.5k sites, per-frame draws, the ESP32; (4) a stable
    `char*` for C. Corrected: the memory argument of `#14a` was wrong for
    strings; a string holds no reference, so it makes no cycle and needs
    no block, constant or not (as `atmos-const#5a` says of a constant).
    The cost of the constant literal: `val s = "abc"` cannot be edited,
    `*"abc"` copies.
  - Q5 "virar não constante, [] ++ \"...\"? outras interações": `[] ++ s`
    gives a generic vector of integers, not a string; the copy is `*s`
    (or `s ++ ""`). Interactions to settle: `"n=" ++ 10` (text today,
    1082 uses of `++` with strings; an element in a vector) `#16`;
    `set s@+ = v` takes only an integer 0 to 255; `vector.*` and `iter.*`
    over strings give integers; `into.string([104,105])` (text or
    `[104, 105]`) and `type(s)` `#19`; `<` exists for strings only;
    `data` loads strings mutable; `&e` on a mutable string `#18`;
    `s.x` an error; slices `#10`.
  - Q6 "print, format etc": with a constant literal nothing allocates
    and nothing needs the optimization of `#7a`: `print("x")` and the
    format string pass the constant; a computed string (`++`,
    `string.format`) is one allocation with no interning, cheaper than
    today.
  - Term: "constant" (`atmos-const`: born so at its constructor, deep).
    "Frozen" is an existing value made immutable later (Ruby `freeze`,
    refused as `atmos-const#1c`); "closed" is of a function that reaches
    no mutable state (`atmos-threads`). Not the same; `atmos` asked to
    fix the vocabulary for all sessions.
  - `#15a` (recommended) A constant string may be shared by the
    implementation, never observably: `==` on strings stays an error
    (`#12b`) and a literal as an index too (`#11a`), constant or not.
  - `#15b` Every constant string is interned, and `==` and keys work
    between constants (an error if either is mutable).

- His review of the page of the comparison
  (https://claude.ai/artifact/3PJb6Zj9GLqjEMeZDPUgn4, version 3): "falta
  eu revisar o artefato" (2026-12-01). Nothing to ask; wait for his
  remarks. (This note was lost in an edit of 2026-12-01 and restored.)
- `#14` His request (2026-12-04): "Gostaria que você revisasse a proposta
  e diga se string deve ou não virar vetor? Com ou sem char? Char, Utf-8
  ou outro?". The review of this session:
  - Against the vector (`#2b`). Each decision after it patched a
    consequence, and each patch made strings unlike vectors again: `==`
    by identity (`#8a`), then an error on constructors, then on any
    string (`#12b`) with `raw.equal`; `??` by whole content and not the
    rule of vectors (`#13`); a literal as an index an error (`#11a`);
    text dictionaries through `into.tag(s)`, which interns arbitrary
    text as tags that have no literal and get a hierarchy from their
    dots (`"a.b.png"`); a loop over a string that disagrees with `s@i`;
    a constant string as `&"..."`. What stays shared with vectors is
    indexing and appending.
  - The memory rules. A reference type lives under `pin` and the
    ceilings; strings are the values most stored (41% of the 18514
    literals of the ports go into a constructor, 27% to a user function).
  - The other languages. Every language that began with mutable strings
    moved towards immutable ones (Ruby: frozen literals, chilled in 3.4;
    Scheme: immutable literals); Swift mutates only as a value; none
    went the other way. Python, Go, Java, Julia keep two types: text
    (immutable) and a buffer of bytes (mutable, a vector).
  - What the vector was for is kept apart: a packed vector of bytes is
    the first case of `#9` (his own idea: the API of vectors with a
    special implementation), for buffers (pico-1oom), with conversions
    in `into`; building is `set s ++= x` in place when the string is
    held once (`S-b`).
  - With the tag type (8a) strings lose the roles of name, key of a
    field and enumeration, so interning every string is no longer
    needed, and what is left is text.
  - `#14a` (recommended) A string stays an immutable value: `==` and
    keys by content, free to store, not interned (`S-b`). No char type:
    `s@i` and a loop give a string of one character, `string.byte` an
    integer (as main 88901ab). Bytes, UTF-8 by convention, O(1) indexes;
    a library `utf8` later (characters, length, code points as
    integers). A mutable packed vector of bytes comes with `#9`. It
    replaces `#2b`, `#7a`, `#12b` and the string half of `#8a` and
    `#11a` (the compile error stays for tables: `t == []`, `t@[]`).
  - `#14b` Keep `#2b` (a mutable vector of bytes) and its rules.
  - `#14c` `#14a` with a char type or code points in the core.
  - His reply (2026-12-04): "Considerando que temos tags, em que
    contexto queremos strings imutáveis? Lembrando que literais [podem]
    ser consideradas &. Isso muda alguma coisa na avaliação?". It does.
    With a literal as a constant (`atmos-const`: `&[...]` is deep, has
    no block `#5a`, is built once per site `#6a`):
    - the memory argument falls: the literals (the strings most stored)
      have no block; a computed string (`++`, `string.format`, a read)
      is a fresh value stored as a fresh `[...]` is today;
    - "frozen literal" is no longer a state only strings have: it is
      the `&` that tables get; `#7a` (a new string per evaluation) and
      its optimization are replaced by the constant;
    - the design becomes Ruby's after 3.4 (symbols for names, constant
      literals, mutable computed strings), which works in practice.
    Where an immutable string is still wanted, once tags take names,
    fields and enumerations: (1) a key by content (the ~500 text
    dictionaries), (2) comparing text read from outside with words,
    (3) passing to a thread, (4) a `char*` kept by C. (2) is `??` by
    content (`atmos-libs#11b`), (3) and (4) are met by `&`; only (1)
    is left, through `into.tag(s)`.
    What stays as a cost of the vector: `==` on strings is an error
    (`#12b`: compare with `??`), unlike every other language; text keys
    go through `into.tag(s)`, so a tag made from arbitrary text needs a
    definition (its dots must not make a hierarchy, and `data` needs a
    way to write it); `??` on strings is whole content, not the rule of
    vectors.
  - `#14d` (recommended now) A string is a packed vector of bytes, the
    first case of `#9`. A literal `"..."` is a constant (`&`): no block,
    built once per site, a write is an error; a computed string is
    mutable; `*s` copies. `s@i` and a loop give an integer byte (the
    loop of main 88901ab changes); no char type; UTF-8 by convention and
    a library `utf8`. Keeps `#8a`, `#11a`, `#12b`, `#13`; replaces
    `#7a`. Opens the definition of a tag made from text.

## Recorded options of `#6` (not to put again unless he asks)

- `#6` How the decisions reach the language (`#1a`, `#2b`, `#5a`,
  `#7a`, `#8a`; `#4` skipped, `#9` later, `#10` pending). This session
  does not implement (its brief); by the standing rule, a language
  change is made on a branch, measured on the ports by `atmos-lang`, and
  merged with his approval.
  - `#6a` (recommended) Two steps. First the tags: the type `tag`,
    `tag(s)`, names (`t.x`, `[x=]`, `@:x`) as tag keys, the error of a
    tag against a string, the tag of a table (`#5a`), `X.load`/`X.dump`,
    and the environments sending tags for events and enumerations. Then
    the strings: mutable vectors of bytes (`#2b`), literals as
    constructors (`#7a`), `==` by identity and the compile error
    (`#8a`), strings in the memory rules. The first is needed by the
    second (names must be tags before strings compare by identity), and
    each is measured apart: the first touches comparisons (~527 in the
    ports, 82 `a_strz` in C), the second the memory rules and the C that
    keeps `A_STR_OF(v)->s` (136).
  - `#6b` One step with everything: each port and environment migrated
    once, but a larger branch, and two kinds of breakage mixed.

## B. Done by the session

- 2026-12-01: survey of 17 languages, design space and counts over 16
  repositories of `ia-atmos` (`261201-strings.md`); told `atmos`.

## D. Decided by the author

- `#1` (2026-12-01): `#1a`, then `#1b` the same day. A tag is its own
  type `tag`: interned, compared by identity, `tag(s)` and `tostring(t)`
  convert, `X.dump` keeps tags, and `==` between a tag and a string is
  `false`. His reason: "comparar tags e strings não deve dar erro, pois
  serão usos bem diferentes"; a string literal as an operand of `==` is
  already a compile error by `#8a`.

- `#2` (2026-12-01): `#2b`. A string is mutable, by reference, a vector
  of bytes with the vector API (`s@i` an integer byte, `set s@i = b`,
  `set s@+ = b`, `set s ++= x`, `vector.*`), bytes packed (`==` by
  content was written here; replaced by `#8a`, identity); strings follow the memory rules of tables. `#7` (literals)
  and `#3` (keys) follow from it.

- `#8` (2026-12-01): `#8a`. `==` on strings is by identity, as on
  vectors and every reference; content by a function (`X.eq`); `==`/`!=`
  with a constructor as an operand (`s == "x"`, `t == []`) is a compile
  error. `#3` follows: strings are keys by identity; names are tags.
  It came from his proposal (2026-12-01): "Mas será que queremos == para
  strings? Vetor não tem. Talvez fosse o caso de uma função? Idealmente,
  gostaria que string e vetor tivesse a mesma API. Tipo Haskell, só que
  com uma implementação interna especial para strings. Aliás, a mesma
  ideia para qq tipo primitivo seria bem interessante." (answered: in
  Haskell `==` is structural for lists too; the precedents for identity
  are Dynamic Céu and JavaScript; the primitive types became `#9`).

- `#7` (2026-12-01): `#7a`. `"abc"` is a constructor, as `[...]`: a new
  mutable string at each evaluation, and a constructor for the error of
  `#8a`; the compiler may pass a shared constant to a callee that only
  reads and does not keep it.

- `#4` (2026-12-01): skipped ("Pular essa"). Open, with `#4a` (no
  char type) recommended; not put again unless he asks.

- `#5` (2026-12-01): `#5a`. The tag of a table is a tag or nil; a
  string is an error (`tag(s)` converts), in programs and in `X.load`.

- `#6` (2026-12-01): "É só um plano de longo prazo. Nada agora". The
  decisions are a long-term plan: no branch, no migration, no request to
  `atmos-lang` now.

- `#11` (2026-12-01): `#11a`. A constructor as an index (`t@"x"`,
  `t@[]`, `[@("x")=1]`), in a read or a write, is a compile error, the
  same rule as `==` in `#8a`. Found while comparing with other languages
  (page https://claude.ai/artifact/3PJb6Zj9GLqjEMeZDPUgn4).

- `#12` (2026-12-03): `#12b`. `==`/`!=` with a string on either side is
  an error (at compile time for a literal, at run time otherwise);
  identity by `raw.equal(a, b)`, in the module `raw` of `atmos-libs`
  (`atmos-iter#32a`: the native form of the open functions); content by
  `X.eq`. `atmos-libs` told the same day; it answered: no conflict,
  `raw.equal` is the native form of `==` (Lua's `rawequal`), added to its
  table (`TODO-libs.md`); `to.tag(s)` and the global `tag(v)` are two
  functions, both kept; related: `atmos-libs#8` (named parts of `??`). Note: conversion from a string
  is `to.tag(s)` in the plan of `atmos-iter#39a` (the global `tag` of
  `main` reads the tag of a table), not `tag(s)` as written in the
  material.

- `#13` (2026-12-03): settled in `atmos-libs` (`#11b`, "confirmo"):
  `a ?? b = is.type(a, b) || is.tag(a, b) || is.sup(b, a)`, with
  equality of strings by content (citing `#12b`). So two strings match
  when their bytes are equal, and a string literal may be a pattern of
  `match`; the dot prefix of strings (`'x.y' ?? 'x'`) joins `is.tag`
  when tags are a type. Further questions on `??` go to `atmos-libs`.

- `#15` (2026-12-04): `#15a`. A constant string may be shared by the
  implementation, never observably: `==` on strings stays an error and a
  literal as an index too, constant or not.

- `#18` (2026-12-04): `#18b`. `&e` on a mutable string freezes it in
  place when it is the only reference, and is an error otherwise
  (`invalid constant : shared string`; write `&*s`). `*s` gives a
  mutable copy.

- `#22` (2026-12-04, in `atmos-const`, relayed by it): "* estático:
  somente valores não dinâmicos (nil,true,number,etc). a única exceção
  são as tags (lang-next). * dinâmicos: todos os outros. devem respeitar
  o pin, mesmo strings! isso ja deveria ser assim. mais um motivo pra
  separar tags/strings. * dinâmicos congelados: representam uma ideia,
  mas continuam sendo dinamicos." The reasons for frozen values, which he
  confirmed there: threads; an emitted event shared by its receivers;
  data that a module or library exposes; passing internal data with no
  defensive copy; deep and acyclic, reclaimed by counts. The fix of
  strings escaping the pin today went to `atmos-pin`. `#20a` and `#21`
  fit: `&t` freezes in place and the value keeps following the pin. The
  discussion stays in `atmos-const`.
  Consequence for this session: the split proposed under `#22` (a
  literal string and `&[1, 2]` as static) is not his: only tags are
  static. `#14d` said a literal string is "a constant: no block, built
  once per site"; that is now open as `#23`.

- `#4` (2026-12-04): "Literal sem tipo". No char type: `s@i` gives an
  integer 0 to 255 and `set s@i` takes one (the rule of symmetry: a write
  takes what a read gives); `'c'` is a literal of that integer, fixed at
  compile time (as C, Go, Erlang), and strings are written with `"..."`
  only. A string is then a mutable packed buffer of bytes, read as text
  by `print`, `string.*`, `??`, `<` and `++`. Migration: the 1703 literals
  in single quotes of the ports; the 346 longer than one character become
  compile errors (loud), the 1357 of one character change meaning in
  silence (1216 in env-pico: `'!'`, `'%'`, `'#'`, its unit markers).

## C. Notes

- 2026-12-04, his reading of `#4a` (not a decision; `#4` stays open):
  "se index retorna numero. o que estamos fazendo com string é
  basicamente um array de char que pode ser interpretado depois de varias
  formas diferentes? o \"\" é só um construtor conveniente, mas
  verdadeiramente, uma string é um buffer de char mutavel?". Answered:
  yes. With an integer at each index a string is a mutable packed buffer
  of bytes, and text is an interpretation given by the functions
  (`print`, `string.*`, a library `utf8`, C); it is Lua's and C's view of
  a string, plus mutation. What the type `string` still carries is the
  default reading as text: how it prints, `??` by contents, `<` by byte
  order, `++` as text.
  His next question: "e atribuicao de index? como ficaria consistente?".
  Answered with one rule: a write takes exactly what a read gives, so
  `set s@i = (s@i)` is always valid. With `#4a`: an integer 0 to 255
  (`set s@0 = 72`); a float, a number out of range, a string (even of one
  byte) or any other value is an error. Positions as in a vector, minus
  the holes a string cannot have: `i` in `0..#s-1` replaces, `s@+` (or
  `i == #s`) appends, beyond it is an error, a key that is not an integer
  (`s.x`) is an error; `nil` at the last position removes it, as in a
  vector, and anywhere else is an error. A literal or a frozen string
  refuses every write. The cost in reading (`72` for `H`) is what the
  literal of `#4b` or the char of `#4e` would pay for.
  His next question: "poderiamos ter literais char sem o tipo char. mais
  ou menos como C? uma string de um caractere poderia ser uma coisa ou
  outra dependendo do contexto? fica confuso?". Answered: a literal with
  no type, yes (C, Go and Erlang do it: the literal is the integer, fixed
  when the program is compiled); a one-character string that is a string
  or a number by context, no: Atmos has no static context, so it would be
  a coercion at each operation (`set s@0 = "H"` accepted, and then
  `s@0 == "H"` false or an error), the kind of rule JavaScript and PHP
  are known for. The syntax is the cost: `'a'` is a string today. In the
  ports, 1703 literals use single quotes (5% of 31777), 1357 of them
  with one character already (1216 in env-pico: `'!'` 670, `'%'` 430
  and `'#'` 81, the unit markers of its positions, read in C as
  strings), 346 longer. Options: `'a'`
  for the integer and `"..."` alone for strings (C, Go, Rust, Dynamic
  Céu), with those 1703 to review; or a prefix as Erlang's `$a`, with
  nothing to migrate.
  His lean (2026-12-04): "Acho que faz sentido separar ' e \"", then
  "Como ficaria ' no contexto de string, ex ++?". Answered: with no char
  type, `'c'` is the integer 99 and nothing at run time tells it from
  `99`. Today `++` turns a number into its text (`"n=" ++ 10` is
  `"n=10"`), so `"ab" ++ 'c'` would be `"ab99"`. The three ways out, all
  for `#16`: keep it (the trap, with `set s@+ = 'c'` or
  `"ab" ++ string.char('c')` to append); `++` appends a number as a byte
  (`"abc"`, but `"n=" ++ 10` becomes `"n="` and a line feed: breaks the
  idiom the ports use); `++` of a string and a number is an error (no
  trap, every `"n=" ++ n` takes `xto.string(n)`). Also `print('a')`
  shows `97` and `print(s@0)` a number. Only a char type (`#4e`) makes
  `"ab" ++ 'c'` be `"abc"` and `"n=" ++ 10` be `"n=10"` at once, since
  the run time then knows which is which: this question is the case for
  the type.

- 2026-12-04, from `atmos-const`, decisions of the author there that
  settle `#23` and confirm `#15a` and `#12b`:
  - its `#20`: a literal `"..."`, as `&[...]`, is one object per site,
    with no interning per program;
  - its `#19`: `==` only by identity; `#12b` stands (`==` on strings is an
    error, `raw.equal` the identity, `??` the contents);
  - its `#21` (option 3.3): a pin of a literal only refers to it; the
    literal belongs to the program, as a tag. A string made at run time
    (computed, or frozen by `&`) follows the pin as any dynamic value.
  It was passed to `atmos-pin` (its `#38`). So `#14d` holds as written
  for the literal ("no block, built once per site"), and the rule "only
  tags are static" of `#22` has the literal as its second exception for
  the pin.

- 2026-12-04, from `atmos-const`: the author decided there that a tag is
  never collected, computed ones included ("seria nunca coletar, mesmo
  para tags calculadas. é importante por causa do load, que pode trazer
  'novos tipos'"), so `xto.tag(s)` may create new tags, with no
  "existing only" form. It settles that part of `#17`. The branch `tag`
  needs no change for it: `xto.tag` already takes any text; a tag that
  tags an object is kept for the run (`a_tag_id`), and one that nothing
  refers to is freed and made again equal, which no program can tell
  (identity is by name). Keeping every tag alive would only change the
  memory, and may be done if he wants the rule literal.

- 2026-12-04, step 8a implemented (asked by `atmos`, plan `atmos#73`,
  after the author's answers `atmos#80`: a tag shows with its colon; `<`
  on tags by name; `#`, `++`, `@` on a tag are errors). Branch `tag`,
  one commit b8b06d5 over `lang-next` 53e1986; `ATMOS_ASAN=1 make test`
  passes (lex 33, ast 102, cases 621, golden 443, env, cli 49, guide 14)
  and `make test-cfgs` passes (48 configurations). Handed to `atmos-lang`
  to measure and merge; nothing on `main`. Strings are untouched (step b
  on hold).
  - What it does: type `A_TAG`, interned apart from strings; `:x == "x"`
    is false (`#1b`; the message of `atmos` said "an error", the author's
    decision is false); names (`t.x`, `[x=1]`) are tag keys; `type(v)`
    gives a tag; `xto.tag(s)` and `raw.xto.tag`; `tag(v, x)` takes a tag
    or nil (`#5a`); `xval.load`/`dump` keep tags and strings apart; C:
    `a_tagn`, `a_tagz`, `A_TAG_OF`.
  - Choices of the session, to be confirmed (sent to `atmos`):
    (1) `??` on two strings is equality only, the hierarchy is of tags
    (`'x.y' ?? 'x'` is false); `xis.dot` takes two tags or two strings.
    (2) `xto.tag(s)` uses the text as it is, any text, with no colon
    stripped, so `xto.tag(xto.string(:x))` is not `:x`; a value that is
    not a string or a tag gives nil.
    (3) Nothing gives the name of a tag with no colon: `k ++ v` over the
    keys of a table is an error, and `xto.string(k)` gives `":k"`; four
    tests wrote that and were adapted.
    (4) `string.join` and the other `string.*` refuse a tag, as `++`;
    `%s` of `string.format` shows `:x`.
    (5) A string key shows as `@("k")=` in `xto.string` and `xval.dump`.
    (6) No native kind `:tag` (a C string to a tag) yet.
  - Measured in lang's tests: 531 files changed; 469 expected outputs
    only gained the colon of a printed tag (199 of them golden cases,
    now different from the reference by that colon: a note in
    `tst/adapt.py` and `ADAPTED.md`); about 25 cases changed by rule
    (`:x == "x"`, `type(e) == 'string'`, `"x.y" ?? "x"`, a string where a
    tag is awaited); 8 cases built events or keys with `a_strz` in C and
    now use `a_tagz`.
  - Merged by `atmos-lang` into `lang-next` as c964498 (2026-12-04), its
    suite and 48 configurations green; callgrind against 53e1986: within
    +1.5%, except `string.format("%s", :tag)` +12% (an allocation per
    conversion). Fixed on `tag` as 6d244af (a stack buffer for a short
    name), suite green, handed back to `atmos-lang`. The choices (1) to
    (6) below go to the author as `atmos#82`.
  - 6d244af merged into `lang-next` by `atmos-lang` (ASAN green): the
    bench of `string.format` with a tag is +8.9% against the base before
    the tag type (was +12.0%); what remains is the interning of ":name"
    at each conversion. Its suggestion, not blocking and not done: keep
    the ":name" string in the tag (a field in every `AStr`, or a side
    table). Left as it is: only the conversion of a tag to text pays.
  - What the ports will meet: `a_strz` for a field, an event or an
    enumeration in C; `type(x) == 'table'`; `x == "s"` with a tag;
    `k ++ ...` with a key; `io.read(f, "all")`; every printed tag.

- 2026-12-04, `atmos` (`atmos#77`, the author): the module `to` is
  renamed `into`, so the converter of step (a) is `into.tag(s)` (native
  `raw.into.tag`), not `to.tag` or `tag(s)`. Step 8a (the tag type) is
  in the integration plan, as the base for strings later; the open
  questions of step (a) (below, 2026-12-03) go to the author through
  `atmos` when 8a's turn comes.

- 2026-12-03, `atmos` (`atmos#71`/`#73`, `261203-features.md`): step (a),
  the tag type and `to.tag`, is step 8a of the integration plan, after
  `atmos-libs`; step (b), mutable strings, is on hold ("Estou em dúvidas
  sobre ... strings como vetores"), decided after the rest is merged.
  Nothing to implement. Answered with these points:
  - Since `#180` (main 75663be, 28b06e7) the tag of a value is read by
    `tag(v)` and set by `tag(v, :T)`, and `t.tag`/`tag=` is an ordinary
    key. So `#5a` reduces to: `tag(v, x)` accepts a tag or nil; the
    error on `[tag="T"]` no longer applies. The converter is
    `to.tag(s)`, not `tag(s)`.
  - Step (a) stands alone: strings stay immutable and keys by content;
    `#8a`, `#11a`, `#12b`, `#7a` belong to step (b). With step (a) only,
    names (`t.x`, `[x=]`) become tag keys, so `t.x` and `t@"x"` are two
    keys: the main breaking point of step (a), with the event names and
    enumerations sent by C (82 `a_strz`).
  - Not yet put to the author, for step (a): `to.string(:x)` (recommended
    `"x"`), `print(:x)` (`x`) against `X.dump`/`data` (`:x`); `<` on tags
    by name; `#`, `++`, `@` on a tag an error; `is.prefix` on tags folds
    into `is.tag`.
  - Conflict for step (b): main 88901ab (`atmos-iter#29b`) makes a loop
    over a string give one-byte strings, while `#2b` gives `s@i` an
    integer byte; it is the skipped `#4` (char), and `it == "l"` in that
    test is an error under `#12b`.
  - `atmos-const`: until step (b), strings stay constant values; with
    (b), a string literal is a constructor, so a constant string would
    be `&"..."` as `&[...]`.

- Counts are by regular expressions over shallow clones, read only; the
  commits are in section 4 of the material.
- The optimization of `#7a` (his question, 2026-12-03: "what are the
  common cases for the optim? wonder if worth it"). The 18514 string
  literals of the ports, by context: stored in a constructor 41%, an
  argument of a user function 27% (the callee may keep it: no sharing
  without analysis), format string of `string.format` 5%, operand of
  `++` 5%, `print`/`io.write` 5%, `match` pattern 4%, assigned to a name
  3%, `==` operand 2% (an error by `#12b`), other library calls 1%,
  `throw`/`error`/`assert` 1%, other 5%. Sharable with no analysis:
  about 21% of the sites; the hot ones are format strings and `print` in
  per-frame code. Answered: not worth it now; it cannot be observed, so
  it may be added after a measure.
- `atmos-slices#6` (views of strings) depends on `#2`: with `S-c` a
  view of a string is a view of a vector of bytes.
