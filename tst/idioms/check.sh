#!/bin/bash
# tst/idioms.sh: one hit per rule over sample.atm, none over exs/.
cd "$(dirname "$0")/../.."
fail=0
rules=$(tst/idioms.sh --list | cut -f1 | sort -u)
hits=$(tst/idioms.sh tst/idioms/sample.atm 2>/dev/null | cut -d: -f3 | tr -d ' ' | sort -u)
if [ "$rules" = "$hits" ]; then
    echo "ok: one hit per rule ($(echo "$rules" | wc -l) rules)"
else
    echo "FAIL: rules and hits of tst/idioms/sample.atm differ"
    diff -u <(echo "$rules") <(echo "$hits") 2>/dev/null || { echo "rules:"; echo "$rules"; echo "hits:"; echo "$hits"; }
    fail=1
fi
# no hit after the line ";; not hits" of the sample
from=$(grep -n '^;; not hits' tst/idioms/sample.atm | cut -d: -f1)
late=$(tst/idioms.sh tst/idioms/sample.atm 2>/dev/null | awk -F: -v n="$from" '$2 > n')
if [ -z "$late" ]; then
    echo "ok: no hit among the lines that must not hit"
else
    echo "FAIL: hits among the lines that must not hit:"; echo "$late"
    fail=1
fi
if tst/idioms.sh exs; then
    echo "ok: exs/ has no hits"
else
    fail=1
fi
exit $fail
