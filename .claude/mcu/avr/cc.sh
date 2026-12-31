#!/bin/bash
# usage: cc.sh in.cpp out.elf ["-flto"]   (in the flags of the Arduino IDE)
C=/usr/share/arduino/hardware/arduino/avr; O=${2%.elf}.d; mkdir -p $O
F="-mmcu=atmega328p -DF_CPU=16000000L -DARDUINO=10819 -DARDUINO_AVR_UNO -DARDUINO_ARCH_AVR -DCEU_PM -Os -w -g -ffunction-sections -fdata-sections $3 -I$C/cores/arduino -I$C/variants/standard -Ienv -Ilibraries/driver-pm"
for f in $C/cores/arduino/*.c $C/cores/arduino/*.S; do avr-gcc $F -c $f -o $O/$(basename $f).o & done
for f in $C/cores/arduino/*.cpp; do avr-g++ $F -std=gnu++11 -fpermissive -fno-exceptions -fno-threadsafe-statics -c $f -o $O/$(basename $f).o & done
wait
rm -f $O/core.a; avr-gcc-ar rcs $O/core.a $O/*.o
avr-g++ $F -std=gnu++11 -fpermissive -fno-exceptions -fno-threadsafe-statics -include Arduino.h -x c++ -c $1 -o $O.o && avr-gcc $F -fuse-linker-plugin -Wl,--gc-sections $O.o $O/core.a -lm -o $2 && avr-size $2
