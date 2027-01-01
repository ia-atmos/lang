# TODO of the session `atmos-mcu`

Atmos on microcontrollers, long term the classic Arduino. Opened 2026-12-31
at the author's request. Material: `261231-mcu.md`; measurements on the
branch `mcu`.

## Moved (2027-01-01)

The author, in `atmos-mcu`: "estou trabalhando em um novo projeto ai-ceu.
essa parte vai pra la. peca pra arquivar aqui". The topic goes to the
project `ai-ceu`; this session is to be archived. `#1` was not decided
here. The study (`261231-mcu.md`) and the branch `mcu` stay as material.

## Index

| # | Title | State |
|---|---|---|
| #1 | The route to the Uno: `#1a` a strict subset with static layout, in the same compiler; `#1b` a smaller runtime (gives up the Uno); `#1c` emit Céu | asked to the author (2026-12-31); recommended #1a |
| #2 | The first targets: `blink-02`, `blink-04`, a button, a pool with a limit | recommended; waits for #1 |
| #3 | The library linked only if used (175 to 73 KB in the blink on a Cortex-M0), for every board; code of `atmos-lang` | open |
| #4 | What the layout needs from types (section 8 of the study) | to send to `atmos-types` |
| #5 | How a program asks for the strict build, and what it refuses | open; with `atmos-types#8` |
| #6 | Records with no counting: a value, or a reference bound to a scope | open; with `atmos-types` |
| #7 | A real board to confirm the numbers | open |
