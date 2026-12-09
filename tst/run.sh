#!/bin/bash

# Runs the golden tests.
#
#   tst/run.sh            all suites
#   tst/run.sh lex        one suite (lex, ast, cases, golden, guide, marbles)
#
# The suite `marbles` is the directory exs/marbles.
#
# Each case is a `NAME.atm` with the expected output in `NAME.out`
# (stdout followed by stderr). An address, as in `function: 0x5040...`,
# is compared as `function: 0x?`.

cd "$(dirname "$0")"
TST=$(pwd)

ATMOS=../../atmos

suites=${@:-lex ast cases golden}

# programs are built with the address sanitizer (leaks included), and
# with no optimization, so that they build fast
DBG="--debug=syms,asan"

pass=0
fail=0

for suite in $suites; do
    dir=$suite
    case $suite in
        lex) flags="--emit=lex" ;;
        ast) flags="--emit=ast" ;;
        cases)  flags="" ;;
        golden) flags="" ;;
        guide)  flags="" ;;
        marbles) flags="" ; dir=../exs/marbles ;;
        *)   echo "unknown suite: $suite" ; exit 1 ;;
    esac
    cd $dir
    for atm in *.atm; do
        name=${atm%.atm}
        # extra flags of the case
        more=""
        if [ -f $name.flags ]; then
            more=$(cat $name.flags)
        fi
        # the options of Atmos of a case, as `float=32`, are in NAME.cfg
        # addresses change from one build to another
        out=$($ATMOS $DBG $flags $more $atm 2>&1 | sed -E 's/: 0x[0-9a-f]+/: 0x?/g')
        if [ "$out" == "$(cat $name.out)" ]; then
            pass=$((pass+1))
        else
            fail=$((fail+1))
            echo "FAIL: $suite/$name"
            diff <(echo "$out") $name.out | head -10
        fi
    done
    cd "$TST"
done

echo "pass=$pass fail=$fail"
[ $fail -eq 0 ]
