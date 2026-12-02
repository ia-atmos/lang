#!/bin/sh
# A compiler dedicated to an environment (`make env`): builds one for
# the environment of this directory and compares what it does with
# `expected.out`.
set -e
cd "$(dirname "$0")"
ROOT=$(cd ../.. && pwd)
make -s -C "$ROOT" env OUT="$ROOT/build/atmos-envt" ENV="$PWD/env.atm" ENV_CFLAGS=-DENVT_BASE=40
T="$ROOT/build/atmos-envt"
A="$ROOT/atmos"
out=$(mktemp)
(
    set +e      # some of the runs are meant to fail
    # the environment comes with the compiler
    $T prog.atm
    # a program that includes it works as well
    $T incl.atm
    # an error names the file of the user
    $T err.atm ; echo "exit $?"
    # the plain compiler does not have it
    $A prog.atm ; echo "exit $?"
    # -e is gone (atmos-cli#30a): --env takes its place
    $A -e env.atm prog.atm ; echo "exit $?"
    # with the address sanitizer
    $T --debug=asan prog.atm
    # an environment refuses with #error a numeric option it does not
    # support (here in the program's .cfg), and takes the others
    $T num/ms 2>&1 | grep -c "error: #error \"envt: clock=ms is not supported"
    $T num/i32
    # an environment as a directory: env.atm, and env.cfg for the build
    # (a header, a C source, a flag, the option of the clock)
    $A --env=dir/ progd.atm
    # repeatable, in the order given; one with no env.cfg
    $A --env=dir/ --env=dir2/ progd2.atm
    $A --debug=asan --env=dir/ progd.atm
    # a module sees the names of the environment
    $A --debug=asan --env=dir/ progm.atm
    # under --test, the test block of the environment counts, not the one of
    # a module; without it, it does not
    $A --test --env=dir/ progt.atm
    $A --env=dir/ progt.atm
    # an option that an environment requires is set
    $A --env=dir3/ progms.atm
    # a path that starts with / is taken as it is (env-uv#16)
    ABS="$ROOT/build/env-abs"
    rm -rf "$ABS" && mkdir -p "$ABS" && cp dir/env.atm "$ABS/"
    printf '[ cc = [inc=["%s/dir/c"], src=["%s/dir/c/*.c"], flags=["-DENVD_BASE=100"]], ld = [dir=["/usr/lib"], flags=["-lm"]], atm = [clock=:us] ]\n' "$PWD" "$PWD" > "$ABS/env.cfg"
    $A --env="$ABS/" progd.atm
    # errors: an unknown field, no directory, the environment missing
    $A --env=bad/ progd.atm ; echo "exit $?"
    $A --env=nodir/ progd.atm ; echo "exit $?"
    $A --env=dir2/ progd.atm ; echo "exit $?"
    # a program with its own .cfg (atmos-cli#15a): `atmos x` reads x.atm
    # and x.cfg; its environments, its flags, its options
    $A cfg/app
    $A cfg/app.atm
    # the environments of --env come after those of x.cfg
    $A --env=dir2/ cfg/app
    # an option of x.cfg against one an environment requires; a field
    # that is not of a .cfg
    $A cfg/clash ; echo "exit $?"
    $A cfg/bad ; echo "exit $?"
    # pin off in x.cfg; --debug=pin (unchecked) is the user's choice for
    # the run (atmos-cli#35a)
    $A cfg/pin
    $A --debug=pin cfg/pin 2>&1 | tail -1
    # `clock`, the clock that comes with Atmos (atmos-envs#17d): alone,
    # as with no environment; primary only, so an error after another,
    # also after one of x.cfg
    $A --env=clock clock.atm
    $A --env=dir/ --env=clock progd.atm ; echo "exit $?"
    $A --env=clock cfg/clock ; echo "exit $?"
    # with a secondary after it, the clock is the primary; a secondary
    # alone has no primary
    $A --env=clock --env=sec/ clocksec.atm ; echo "exit $?"
    $A --env=sec/ clocksec.atm ; echo "exit $?"
    # the last value of an environment file is the environment (a table,
    # as sec/), which the compiler registers; nil registers nothing (an
    # environment with a C main of its own); any other value is an error
    # (atmos-envs#18)
    $A --env=envnil/ prognil.atm
    $A --env=envbad/ progbad.atm ; echo "exit $?"
    # a secondary with fd (a pipe a thread writes after 30 ms): the clock
    # waits on it; a primary with sleep and wake is woken by the thread
    # of the runtime that polls it; finalize runs at the end
    # (atmos-envs#10)
    timeout 20 $A --env=clock --env=pp/ progp.atm ; echo "exit $?"
    timeout 20 $A --env=wk/ --env=pp/ progw.atm ; echo "exit $?"
    # a primary that tells the time that elapsed: a fixed step, no wait
    # (atmos-envs#19); anything but a number or nil is an error
    timeout 20 $A --env=fx/ progfx.atm ; echo "exit $?"
    $A --env=fxbad/ progfxbad.atm ; echo "exit $?"
) > "$out" 2>&1
if diff "$out" expected.out; then
    echo "pass=1 fail=0"
else
    echo "pass=0 fail=1"
    exit 1
fi
