# Texts that became tags, texts that stayed texts (2026-12-21)

The author (2026-12-21, in `atmos-deep`, on G3 of 261220-deep): "quero
discutir o contrario nesse caso. quais strings que viraram tags e pq?
depois fazer um pack de ambos os lados e chegar a alguma conclusao".

Scope: every `to.tag(` in the 18 ports (`*.atm`, data and `build/` left
out): 51 calls, 22 `:name`, 17 `:hash`, the rest computed or `to.tag(s)`.

## Side T: texts that became tags

| # | Why | Sites |
|---|---|---|
| T1 | A key of a dictionary by text: forced, a string key is matched by identity (atmos#88), so `to.tag(s, :hash)` | sdl-pingus engine:65,259, gfx:58,67, common:85,126,137,148, worldmap:190,285, levels:112; sdl-snkrx shared:224; ray-lessmilk engine:362,428,450; sdl-flare parse:39, engine:219; pico-slides slides:468; sdl-tux data:18 |
| T2 | A word of a fixed set, converted once where it enters, then matched (`tag-not-string`, `category-not-text`) | pico-frescogo tst/jogo:27,43,68; pico-endless text/main:330 (commands); pico-slides main:25 (fit); sdl-tux view:182,209 (alignment, direction), session:910 (object kind), tst/play:22 (controls), data:13, script:42,78; sdl-pingus game:31 (demo actions), options:30, engine:345 (languages); pico-1oom tst/state:330; sdl-flare ini:221, parse:55,62 |
| T3 | A name built at run time to reach a field (a field is a tag) | sdl-pingus extra:33 (`k ++ "_stars"`); sdl-snkrx level:457 (achievements), eng/text:48 (markup); env-ray koala title:337 (atlas); env-iup cells:24,121; env-web exs/threads:15,16, ide:21; pico-endless rt:26 |

Guards written by hand because `to.tag` raises on an empty or odd word:
sdl-flare ini:221 and parse:62 (`ini.is_name(s)`), parse:39 and
engine:219 (`#s == 0 => :empty`), env-iup cells:121 (`#name == 0 => nil`),
sdl-tux data:13 (`if s`).

## Side S: texts that stayed texts (from 261220-deep)

| # | Why | Sites |
|---|---|---|
| S1 | Content: bytes, paths, titles, protocol, messages | G6, most of the 101 + 64 |
| S2 | Compared once where it enters, giving a boolean or a number | env-web ide:17; env-pico check-root:36; sdl-flare parse:94 (`is.in`) |
| S3 | Not a possible tag: symbols, hyphens, prefixes | pico-1oom uicmds `"!"`, uiplanet `"*"`, state:248 and hwtest:93 prefixes; sdl-tux play `"-"`, session `"#f"`, sprite actions `"left-up"`; sdl-pingus engine `".."`, `"."` |
| S4 | A name searched in a table of names written in data | pico-1oom uiinput:280, options:190, cfg:60,69, game_nump:1218, game_strp:519, hwtest:98; sdl-tux sprites:78-158 |
| S5 | A word of a fixed set written in the code, kept as text with an opt-out | doom door:45,63; pico-1oom game_main:614,619, tst/state:645,669, tst/hwtest (12) |

## Findings

1. The same kind of thing is done both ways. Command words: pico-endless
   and pico-frescogo convert them (`match to.tag(w, :name)`), while doom,
   pico-1oom and its tests keep text with an opt-out (S5). Sprite actions:
   sdl-pingus converts its demo actions (game:31); sdl-tux keeps them as
   text, because its names have hyphens (`"left-up"`). Lookups by name:
   sdl-pingus and ray-lessmilk key a dictionary by `:hash`; pico-1oom
   walks a vector comparing with `??` (S4).
2. T1 is forced by the language; T2 and T3 are choices.
3. Six hand guards exist only because `to.tag` raises on an empty or
   odd word.
4. A tag is never collected, and each `:hash` tag is a top-level tag
   (65535 at most): to be checked for a port that hashes every path.

## Proposed criterion

- A tag where the set of words is written in the code (cases, literals)
  or where the text is a key: convert once where it enters.
- A text where the set is in the data (names in a file, searched by
  name), where the word cannot be a tag (symbols, hyphens, prefixes), or
  where it is compared once where it enters to give a boolean or a number
  (S2).
- S5 then becomes T2; S4 stays text (or a `:hash` dictionary for speed);
  the sprite actions of sdl-tux are written in the code too, but a
  tag cannot hold their hyphen.

## Why T1-T3 are not tags from the start (the author: "1,2,3 pq não são tags já de início?")

- T1 (dictionary keys, `:hash`): the text is a path or a file name, used
  as text too (to open the file); the tag is only its key. A tag from
  the start would need the language to key tables by the content of a
  string (interned strings), which atmos#88 chose not to do.
- T2 (words of a fixed set): they come from outside: argv, stdin of
  tests, env, or data. Where the data is converted ahead into `*.atm`,
  the converter writes text where it could write a tag: sdl-tux
  data/levels has `alignment = "bottom"` (51 times) and sprite actions
  `name = "left"`, `"default"`; `"left-up"` would be `:left.up`, and the
  hierarchy even helps (`act ?? :left`). Only argv, stdin, env and data
  read at run time in the original format (sdl-flare INI, pingus demo
  files) must enter as text.
- T3 (names built at run time): mostly a shape of the code, not of the
  input: sdl-pingus extra:33 loops over `["small", ...]` to build
  `:small_stars` (it could loop over the tags); sdl-snkrx level:457
  builds `:level_2_win` (it could be `achieve(:level_win, lv)` or a
  table); env-iup cells builds `:A1` (it could index by column and row).
  The name is imposed from outside only in env-web (DOM ids), env-ray
  koala (atlas names of a file) and sdl-snkrx markup (`[yellow]` in a
  text).

## Decided (the author, 2026-12-21)

- The tag is born where the word enters: the converters of the data
  write tags for categories (sdl-tux first: `alignment`, the action
  names of sprites, `"left-up"` as `:left.up`), and the T3 names built
  by code are rebuilt without text (sdl-pingus extra:33, sdl-snkrx
  level:457, env-iup cells:24,121, pico-endless rt:26 to be checked).
  The names imposed from outside stay (env-web DOM ids, env-ray koala
  atlas, sdl-snkrx markup).

## T1 is a cache, mostly (the author: "O T1 é uma espécie de cache?")

- Caches of a resource by its path or text (12): sdl-pingus
  engine:65 (DESCS), 259 (FONTS_CACHE), gfx:58,67; ray-lessmilk
  engine:362,428,450; sdl-snkrx shared:224 (SHOP_TEXTS); pico-slides
  slides:468; sdl-tux data:18 (view.imgs, view.sprs); sdl-flare
  engine:219.
- Records by path, saved to disk (4): sdl-pingus common:126,137,148,
  worldmap:190,285, levels:112 (SAVE.levels, LEVELS_OK); common:85
  converts the keys when the save is read, so the file keeps texts.
- A generic dictionary of texts (1): sdl-flare parse:39.
- T1 (caches by text): keep `to.tag(path, :hash)` by hand; no library.
- G3 (words of the command line and of test scripts): stay texts.
  IDIOMS `tag-not-string` gains the exception "a word from outside
  (argv, stdin, env) dispatched once where it enters". The checker
  (tst/idioms.sh) cannot see where a word comes from, so the
  `idiom-ok tag-not-string` comments of these sites stay, now citing
  this exception.
- sdl-tux sprite action names built from parts (`prefix ++ "-" ++ name
  ++ "-" ++ dir`, `"squished-" ++ face`), the author in `atmos`
  (2026-12-21): "Não tem cara de tag, sim de tabelas aninhadas. São
  combinações de configurações não? Se for planificar, pode usar concat,
  certo?" Rule: combinations of settings are nested tables indexed by
  parts (parts may be tags); a flat key built with `++` stays text; no
  tag composition in the language. This refines the converter decision
  above: `"left-up"` is not `:left.up` but a nested table (or a text).
- Refined by the author (2026-12-21, relayed by `atmos`): for
  combinations of settings, either nested tables by parts, or a flat key
  built with `++` and turned into a tag once (`to.tag(x ++ "_" ++ y,
  :name)`, made where the parts first meet, stored, never per frame);
  the port chooses per site. An exception to "names built as text then
  `to.tag` are rebuilt without text" (T3).
