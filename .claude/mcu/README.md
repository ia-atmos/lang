# Measurements of `261231-mcu.md`

The programs behind the numbers of the plan, as they ran on 2026-12-31.
Not a tool: the scripts were run in a scratch directory and have relative
paths to adapt.

- `blinkhw.atm`, `.cfg`: the blink of three trails in Atmos of today.
- `avr/`: Céu on the ATmega328P. `build.sh` compiles a `.ceu` (needs
  clones of `ceu-lang/ceu`, `ceu-lang/ceu-arduino` and four libraries of
  `ceu-arduino`), `cc.sh` builds with the flags of the Arduino IDE (package
  `arduino-core-avr`), `sim.c` runs an ELF on `libsimavr` and prints the
  pins, the time awake and the deepest stack. `static.cpp` is the C, by
  hand, that a static layout could emit; `hand.cpp` is a sketch with
  `millis`.
- `m0/`: Atmos of today on a Cortex-M0 of 256 KB and 16 KB (QEMU,
  `-M microbit`, semihosting).
- `size/`: sizes per file and per structure, the heap on a 32-bit host, and
  `wrap.c`, which links with no standard library.
