#!/bin/sh
# The examples of exs/: each runs as exs/README.md shows and prints the
# output in tst/exs/NAME.out.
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
exit $fail
