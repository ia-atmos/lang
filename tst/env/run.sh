#!/bin/sh
# Environments given with --env or in a .cfg: compares what the programs
# of this directory do with `expected.out`.
set -e
cd "$(dirname "$0")"
ROOT=$(cd ../.. && pwd)
A="$ROOT/atmos"
out=$(mktemp)
(
    set +e      # some of the runs are meant to fail
    # the environment of a directory, with the flag of its env.cfg
    $A --env=envt/ prog.atm
    # an error names the file of the user
    $A --env=envt/ err.atm ; echo "exit $?"
    # without --env, the program does not have it
    $A prog.atm ; echo "exit $?"
    # -e is gone (atmos-cli#30a): --env takes its place
    $A -e envt/env.atm prog.atm ; echo "exit $?"
    # with the address sanitizer
    $A --debug=asan --env=envt/ prog.atm
    # an environment refuses with #error a numeric option it does not
    # support (here in the program's .cfg), and takes the others
    $A num/ms 2>&1 | grep -c "error: #error \"envt: clock=ms is not supported"
    $A num/i32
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
    # --env replaces the env of x.cfg (atmos-cli#43a): to add one, repeat it
    $A --env=dir/ --env=dir2/ cfg/app
    # an option of x.cfg against one an environment requires; a field
    # that is not of a .cfg
    $A cfg/clash ; echo "exit $?"
    $A cfg/bad ; echo "exit $?"
    # a thread reaches no name of an environment (atmos#223)
    $A cfg/thr ; echo "exit $?"
    # pin off in x.cfg; --debug=pin (unchecked) is the user's choice for
    # the run (atmos-cli#35a)
    $A cfg/pin
    $A --debug=pin cfg/pin 2>&1 | tail -1
    # `clock`, the clock that comes with Atmos (atmos-envs#17d): alone,
    # as with no environment; primary only, so an error after another,
    # also with --env in place of the env of x.cfg
    $A --env=clock clock.atm
    $A --env=dir/ --env=clock progd.atm ; echo "exit $?"
    $A --env=dir2/ --env=clock cfg/clock ; echo "exit $?"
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
    # a step in two phases (#22): step.pre(dt), the time, step.pos(); a
    # true from pos ends after the round; a step with only pre, and a
    # true from it ends at once, with no time and no pos; a step that is
    # a function is an error; under -t, atm_env_round runs one round with
    # a given time
    timeout 20 $A --env=pr/ progpr.atm ; echo "exit $?"
    timeout 20 $A --env=prq/ progpr.atm ; echo "exit $?"
    timeout 20 $A --env=stepf/ progpr.atm ; echo "exit $?"
    timeout 20 $A --test --env=pr/ progpt.atm ; echo "exit $?"
    # an environment emits at a native value from C, with atm_emit_to:
    # only who awaits at it sees the event (events A8)
    timeout 20 $A --debug=asan --env=na/ progna.atm ; echo "exit $?"
) > "$out" 2>&1
if diff "$out" expected.out; then
    echo "pass=1 fail=0"
else
    echo "pass=0 fail=1"
    exit 1
fi
