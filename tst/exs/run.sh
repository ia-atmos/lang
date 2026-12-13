#!/bin/sh
# The examples of exs/: each runs as exs/README.md shows and prints the
# output in tst/exs/NAME.out; README.md shows exs/hello.atm as it is.
cd "$(dirname "$0")/../.."
fail=0
check () {
    if [ "$2" = "$(cat tst/exs/$1.out)" ]; then
        echo "ok: exs/$1.atm"
    else
        echo "FAIL: exs/$1.atm"; echo "$2"; fail=1
    fi
}
check hello "$(./atmos --env=clock exs/hello.atm 2>&1)"
check stdin "$(printf 'one\ntwo\nquit\nthree\n' | ./atmos exs/stdin.atm 2>&1)"
# README.md shows exs/hello.atm with no comment line
readme=$(awk '/^# Hello World/{h=1} h&&/^```/{if(f)exit; f=1; next} f' README.md)
if [ "$readme" = "$(grep -v '^;;' exs/hello.atm | sed '/./,$!d')" ]; then
    echo "ok: README.md shows exs/hello.atm"
else
    echo "FAIL: README.md differs from exs/hello.atm"; fail=1
fi
exit $fail
