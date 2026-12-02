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
    # the option, with no flags and with them
    $A -e env.atm prog.atm 2>&1 | grep -c "flags of the environment are missing"
    ATMOS_CFLAGS='-O1 -DENVT_BASE=10' $A -e env.atm prog.atm
    # with the address sanitizer
    ATMOS_ASAN=1 $T prog.atm
    # an environment refuses with #error a numeric option it does not
    # support, and takes the others
    ATMOS_CLOCK=ms $T prog.atm 2>&1 | grep -c "error: #error \"envt: ATMOS_CLOCK=ms is not supported"
    ATMOS_INTEGER=32 ATMOS_FLOAT=32 $T prog.atm
    # a former name is refused
    ATMOS_REAL=float $A prog.atm ; echo "exit $?"
    # an environment as a directory: env.atm, and env.cfg for the build
    # (a header, a C source, a flag, the option of the clock)
    $A --env=dir/ progd.atm
    # repeatable, in the order given; one with no env.cfg
    $A --env dir --env=dir2/ progd2.atm
    ATMOS_ASAN=1 $A --env=dir/ progd.atm
    # a module sees the names of the environment
    ATMOS_ASAN=1 $A --env=dir/ progm.atm
    # under -t, the test block of the environment counts, not the one of
    # a module; without it, it does not
    $A -t --env=dir/ progt.atm
    $A --env=dir/ progt.atm
    # an option that an environment requires is set, and another value
    # given by the user is an error
    $A --env=dir3/ progms.atm
    ATMOS_CLOCK=ms $A --env=dir/ progd.atm ; echo "exit $?"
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
    # a variable of the user overrides an option of x.cfg for one run
    ATMOS_FLOAT=64 $A cfg/app
    # the environments of --env come after those of x.cfg
    $A --env=dir2/ cfg/app
    # an option of x.cfg against one an environment requires; a field
    # that is not of a .cfg
    $A cfg/clash ; echo "exit $?"
    $A cfg/bad ; echo "exit $?"
    # pin off in x.cfg, with ATMOS_PIN too: the same value keeps it off;
    # another value is the user's choice for the run (sdl-flare)
    $A cfg/pin
    ATMOS_PIN=off $A cfg/pin
    ATMOS_PIN=on $A cfg/pin 2>&1 | tail -1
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
) > "$out" 2>&1
if diff "$out" expected.out; then
    echo "pass=1 fail=0"
else
    echo "pass=0 fail=1"
    exit 1
fi
