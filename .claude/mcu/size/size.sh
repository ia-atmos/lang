#!/bin/bash
# usage: size.sh name "cc and flags": compiles the runtime per file and the blink, links the blink with gc-sections
RT=/home/user/lang/src/runtime; N=$1; shift; mkdir -p sz/$N; cd sz/$N; rm -f *.o
for f in $RT/*.c ../../gen/blink.c; do ( $* -Os -w -ffunction-sections -fdata-sections -I$RT -c $f -o $(basename $f .c).o 2> $(basename $f .c).err || echo "FAIL $(basename $f): $(grep -m1 error: $(basename $f .c).err)" ) & done; wait
