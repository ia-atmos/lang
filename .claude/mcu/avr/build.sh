#!/bin/bash
# usage: build.sh prog.ceu out [defs]
INC="-I./libraries/arch-avr/avr -I./libraries/arch-avr/ -I./libraries/driver-gpio/avr -I./libraries/driver-gpio/ -I./libraries/driver-wclock/avr -I./libraries/driver-wclock/ -I./libraries/driver-pm/avr -I./libraries/driver-pm/ -I./include -I$CEU_DIR/include"
DEFS="-DCEUMAKER_ARDUINO -DARDUINO_ARCH_AVR -DARDUINO_MCU_ -DARDUINO_BOARD_UNO -DCEU_PM $3"
lua5.3 $CEU_DIR/src/lua/ceu --pre --pre-args="-include ./include/arduino/arduino.ceu -include ./libraries/arch-avr/avr.ceu $INC -include pm.ceu $DEFS" --pre-input=$1 --ceu --ceu-err-unused=pass --ceu-err-uninitialized=pass --ceu-line-directives=true --ceu-features-lua=false --ceu-features-thread=false --ceu-features-isr=static --env --env-types=env/types.h --env-output=env/_ceu_app.c.h || exit 1
