#!/bin/bash

# Tests of the command line (atmos-cli#20..#37): each option, its errors,
# and the fields of x.cfg that the options left. Each check runs the
# compiler in a temporary directory and compares the output (stdout and
# stderr) and the status.

cd "$(dirname "$0")"
ATMOS=$(cd ../.. && pwd)/atmos
CASES=$(cd ../cases && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
cd "$TMP"

cat > p.atm <<'ATM'
print("args", ...)
test { print("test") }
ATM

pass=0
fail=0

# check <expected status> <expected output> <args...>
check () {
    local st=$1 exp=$2
    shift 2
    local out
    out=$("$ATMOS" "$@" 2>&1)
    local got=$?
    if [ "$got" == "$st" ] && [ "$out" == "$exp" ]; then
        pass=$((pass+1))
    else
        fail=$((fail+1))
        echo "FAIL: atmos $*"
        echo "  status $got (expected $st)"
        diff <(echo "$out") <(echo "$exp") | head -6
    fi
}

# the first line of the output
check1 () {
    local st=$1 exp=$2
    shift 2
    "$ATMOS" "$@" > out 2>&1
    local got=$?
    local out
    out=$(head -1 out)
    if [ "$got" == "$st" ] && [ "$out" == "$exp" ]; then
        pass=$((pass+1))
    else
        fail=$((fail+1))
        echo "FAIL: atmos $* (status $got, first line '$out')"
    fi
}

TAB=$'\t'

# running, with the arguments of the program, after an optional --
check 0 "args${TAB}a${TAB}b" p a b
check 0 "args${TAB}a${TAB}b" p.atm a b
check 0 "args${TAB}a" p -- a
check 0 "args${TAB}--x" p -- --x
check 0 "args" -- p

# --test
check 0 "args
test" --test p

# --help, --version, the usage
check1 0 "Usage: atmos [<options>] <program> [--] [<args>] ..." --help
check1 1 "Usage: atmos [<options>] <program> [--] [<args>] ..."
"$ATMOS" --version > out 2>&1 && grep -q '^atmos [0-9a-z-]*$' out && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --version"; cat out; }

# the short options and the variables are gone (atmos-cli#20, #30a)
check 1 "atmos : invalid option : -t : unknown (see atmos --help)" -t p
check 1 "atmos : invalid option : -c : unknown (see atmos --help)" -c p
check 1 "atmos : invalid option : -o : unknown (see atmos --help)" -o x p
check 1 "atmos : invalid option : -e : unknown (see atmos --help)" -e x p
check 1 "atmos : invalid option : --build=x : unknown (see atmos --help)" --build=x p
check 1 "atmos : invalid option : --lex : unknown (see atmos --help)" --lex p
check 0 "args" p
ATMOS_FLOAT=32 ATMOS_CFLAGS=-DNONE check 0 "args" p

# --emit (atmos-cli#34)
check1 0 "1 1 id print" --emit=lex p
check1 0 '#include "atmos.h"' --emit=c p
check 0 "c/main.c" --emit=c:c p
[ "$(head -1 c/main.c)" == '#include "atmos.h"' ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --emit=c:c"; }
check 0 "" --emit=lex:p.lex p
[ "$(head -1 p.lex)" == "1 1 id print" ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --emit=lex:p.lex"; }
check 0 "" --emit=exe p
[ "$(./p z)" == "args${TAB}z" ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --emit=exe: ./p"; }
check 0 "" --emit=exe:bin/q p
[ "$(./bin/q z 2>/dev/null)" == "args${TAB}z" ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --emit=exe:bin/q"; }
check 1 "atmos : invalid option : --emit=x : expected lex, ast, c, or exe" --emit=x p
check 1 "atmos : invalid option : --emit : expected lex, ast, c, or exe" --emit p
check 1 "atmos : invalid option : --emit=exe: : expected a path after ':'" --emit=exe: p

# x.atm before x, the executable of an earlier build (atmos-cli#37)
check 0 "args" p

# --debug (atmos-cli#35)
check 0 "args" --debug=syms,asan p
check 0 "args" --debug=pin p
check 1 "atmos : invalid option : --debug : expected on, syms, asan, or pin" --debug p
check 1 "atmos : invalid option : --debug= : expected on, syms, asan, or pin" --debug= p
check 1 "atmos : invalid option : --debug=gdb : unknown 'gdb' : expected on, syms, asan, or pin" --debug=gdb p

# --debug=on: _G.DEBUG is true before the first module executes, and
# nil otherwise, also with the other values
cat > dm.atm <<'ATM'
print("dm", _G.DEBUG)
[]
ATM
cat > d.atm <<'ATM'
val dm = import "dm.atm"
print("d", _G.DEBUG)
ATM
check 0 "dm${TAB}nil
d${TAB}nil" d
check 0 "dm${TAB}nil
d${TAB}nil" --debug=asan,pin d
check 0 "dm${TAB}true
d${TAB}true" --debug=on d
check 0 "dm${TAB}true
d${TAB}true" --debug=asan,on d

# --verbose (atmos-cli#36): the phases, in columns
"$ATMOS" --verbose p > out 2>&1
[ "$(grep '^atmos : ' out | awk -F' : ' '{print $2}' | tr -d ' ' | uniq | tr '\n' ' ')" == "read resolve c cc link run " ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --verbose"; cat out; }

# x.cfg: the build directory, and the C compiler (atmos-cli#25a, #27a)
cat > b.atm <<'ATM'
print("b")
ATM
echo '[ build="bld/", cc=[bin="cc"] ]' > b.cfg
check 0 "b" b
[ -d bld ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: build of x.cfg"; }
echo '[ cc=[bin="nocc"] ]' > b.cfg
"$ATMOS" b > out 2>&1 ; st=$?
[ $st == 1 ] && grep -q "nocc: not found" out && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: cc.bin nocc"; cat out; }

# cc.bin compiles the runtime too, as objects of the build (atmos-cli#40)
cat > g.atm <<'ATM'
print("g")
ATM
echo '[ build="gb/", cc=[bin="gcc"] ]' > g.cfg
check 0 "g" g
ls gb/*/rt/val.o > /dev/null 2>&1 && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: runtime objects of cc.bin"; }

# with cc.bin, a C main of the program takes the place of the runtime's
# (weak), as with the archive (atmos-cli#40)
cp "$CASES/native-10.atm" n10.atm
echo '[ cc=[bin="cc"] ]' > n10.cfg
check 0 "$(cat "$CASES/native-10.out")" n10

# escapes in the strings of a .cfg (\" \\); a flag goes to the shell
# as it is, so it carries its own shell quotes
cat > q.atm <<'ATM'
print(`:bytes S`)
ATM
cat > q.cfg <<'CFG'
[ cc=[flags=["'-DS=\"q\\\\z\"'"]] ]
CFG
check 0 'q\z' q
echo '[ cc=[flags=["\q"]] ]' > q.cfg
check 1 "atmos : invalid configuration : q.cfg : invalid escape in a string : \q" q

# --emit=c compiles nothing: no pkg-config (atmos-cli#40)
mkdir -p ep && echo 'pin ep = []' > ep/env.atm && echo '[ pkg=["no-such-pkg"] ]' > ep/env.cfg
check1 0 '#include "atmos.h"' --env=ep/ --emit=c p
check 1 "atmos : invalid environment : ep/env.cfg : pkg : package not found : no-such-pkg" --env=ep/ p

# --emit=exe links in place: no temporary name (atmos-cli#40)
check 0 "" --emit=exe:bin2/r p
[ "$(ls bin2)" == "r" ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: --emit=exe in place: $(ls bin2)"; }

# --env replaces the env of x.cfg (atmos-cli#43a): ep/ (no package) is not read
mkdir -p ok && echo 'pin ok = []' > ok/env.atm
cp p.atm pe.atm && echo '[ env=["ep/"] ]' > pe.cfg
check 1 "atmos : invalid environment : ep/env.cfg : pkg : package not found : no-such-pkg" pe
check 0 "args" --env=ok/ pe

# --cfg=<file> in place of x.cfg (atmos-cli#42b): pe.cfg (env ep/) is not read
mkdir -p sub && echo '[ env=["../ok/"] ]' > sub/sh.cfg
check 0 "args" --cfg=sub/sh.cfg pe
check 1 "atmos : invalid option : --cfg=none.cfg : file not found" --cfg=none.cfg pe
check 1 "atmos : invalid option : --cfg=b.cfg : given twice" --cfg=sub/sh.cfg --cfg=b.cfg pe
check 1 "atmos : invalid option : --cfg : expected a file" --cfg pe

# atm.thread (atmos-threads#7): a runtime built for threads, -thr; the
# errors of the field; only in the .cfg of a program
cat > th.atm <<'ATM'
print("th")
ATM
echo '[ atm=[thread=true] ]' > th.cfg
check 0 "th" th
grep -q -- '-DATM_THREAD -pthread' build/*/cmd && [ -f "$(dirname "$ATMOS")/build/libatmos-thr.a" ] && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: thread=true builds with -thr"; cat build/*/cmd; }
echo '[ atm=[thread=[kill=1000]] ]' > th.cfg
check 0 "th" th
echo '[ atm=[thread=[]] ]' > th.cfg
check 0 "th" th
echo '[ atm=[thread=1] ]' > th.cfg
check 1 "atmos : invalid configuration : th.cfg : atm.thread : expected true or a table" th
echo '[ atm=[thread=[kill=0]] ]' > th.cfg
check 1 "atmos : invalid configuration : th.cfg : atm.thread.kill : expected milliseconds, from 1 to 3600000" th
echo '[ atm=[thread=[kill=1s]] ]' > th.cfg
check 1 "atmos : invalid configuration : th.cfg : atm.thread.kill : expected milliseconds, from 1 to 3600000" th
echo '[ atm=[thread=[kill=3600001]] ]' > th.cfg
check 1 "atmos : invalid configuration : th.cfg : atm.thread.kill : expected milliseconds, from 1 to 3600000" th
echo '[ atm=[thread=[lock=:native]] ]' > th.cfg
check 1 "atmos : invalid configuration : th.cfg : unknown field of atm.thread : lock" th
echo '[ atm=[thread=[x=1]] ]' > th.cfg
check 1 "atmos : invalid configuration : th.cfg : unknown field of atm.thread : x" th
mkdir -p et && echo 'pin et = []' > et/env.atm && echo '[ atm=[thread=true] ]' > et/env.cfg
check 1 "atmos : invalid environment : et/env.cfg : atm.thread : only in the configuration of a program" --env=et/ p

# atm.thread.kill (atmos-threads#6.6.1): a thread stuck in C is cut after
# the time, and the program ends as usual (no address sanitizer: what the
# cut thread held is left to the system, by design)
cat > tk.atm <<'ATM'
watching 20ms {
    print(thread () { `volatile int x = 1; while (x) { }` })
}
print("aborted")
await 300ms
print("end")
ATM
echo '[ atm=[thread=[kill=100]] ]' > tk.cfg
check 0 "aborted
end" tk
grep -q 'atm_thr_kill_ms = 100' build/*/tk_atm.c && pass=$((pass+1)) || { fail=$((fail+1)); echo "FAIL: kill in the program"; }

# the C of a prelude or of a native: three classes of diagnostics are
# errors, at the line of the .atm (from doom); the names of the messages
# are of the C compiler, so only the place and the class are checked
cdiag () {      # <status> <pattern of the output, or -, for none> <args...>
    local st=$1 exp=$2
    shift 2
    "$ATMOS" "$@" > out 2>&1
    local got=$?
    if [ "$got" == "$st" ] && { [ "$exp" == "-" ] && ! grep -q 'cd.*: \(error\|warning\):' out || grep -q "$exp" out; }; then
        pass=$((pass+1))
    else
        fail=$((fail+1))
        echo "FAIL: atmos $* (status $got, expected $st, '$exp')"
        head -4 out
    fi
}
cat > cd1.atm <<'ATM'
```:prelude.c
typedef struct { short a; short b; } S;
static S s = { 1, 7 };
static int get (void) { int* p = &s.a; return *p; }
```
print(`:number.integer get()`)
ATM
cat > cd2.atm <<'ATM'
val k = 3
print(`:number.integer nope_fn($k:int)`)
ATM
cat > cd3.atm <<'ATM'
print("x")

print(`:number.integer ({ int* p = 7; p != 0; })`)
ATM
cdiag 1 '^cd1.atm:4:[0-9]*: error: .*incompatible-pointer-types' cd1
cdiag 1 '^cd2.atm:2:[0-9]*: error: .*implicit-function-declaration' cd2
cdiag 1 '^cd3.atm:3:[0-9]*: error: .*int-conversion' cd3
cdiag 1 '^atmos : C compilation failed$' cd1
# the way out: a class off, by the flags of the .cfg
echo '[ cc=[flags=["-Wno-int-conversion"]] ]' > cd3.cfg
cdiag 0 - cd3
# another warning shows, and does not stop the build
cat > cd4.atm <<'ATM'
```:prelude.c
static int cd4 (void) { signed char c = 300; return c; }
```
print(`:number.integer cd4()`)
ATM
cdiag 0 '^cd4.atm:2:[0-9]*: warning: ' cd4
check 0 44 cd4
# the C files of `cc.src` have no diagnostics (a warning of every gcc: from
# 14 on, an incompatible pointer is an error by default)
echo 'int cd5 (void) { signed char c = 300; return c; }' > cd5.c
printf '```:prelude.c\nint cd5 (void);\n```\nprint(`:number.integer cd5()`)\n' > cd5.atm
echo '[ cc=[src=["cd5.c"]] ]' > cd5.cfg
cdiag 0 - cd5

# `m.x` and the fields of a constant, read at compile time: the C has no
# search for them, unless the module is written
cemit () {      # <how many reads by search> <by entry> <file>
    rm -rf ce
    "$ATMOS" --emit=c:ce "$3" > /dev/null 2>&1
    local a b
    a=$(grep -c 'a_index(\|a_index_site(' ce/main.c)
    b=$(grep -c 'a_index_at(' ce/main.c)
    if [ "$a $b" == "$1 $2" ]; then
        pass=$((pass+1))
    else
        fail=$((fail+1))
        echo "FAIL: --emit=c $3 : $a reads by search and $b by entry (expected $1 and $2)"
    fi
}
cat > fm.atm <<'ATM'
val T = []
func f () { 1 }
val K = &[a = 1, s = "x"]
[T = T, f = f, K = K, unit = 10, g = func () { 2 }]
ATM
cp fm.atm fw.atm
cat > fd1.atm <<'ATM'
val m = import "fm.atm"
print(m.T, m.f(), m.K, m.unit, m.K.a)
ATM
cemit 0 0 fd1
cat > fd2.atm <<'ATM'
val m = import "fm.atm"
print(m.g(), m.K.s)
ATM
cemit 0 2 fd2
cat > fd3.atm <<'ATM'
val m = import "fw.atm"
set m.T = 1
print(m.T, m.other)
ATM
cemit 1 1 fd3

echo "pass=$pass fail=$fail"
[ $fail -eq 0 ]
