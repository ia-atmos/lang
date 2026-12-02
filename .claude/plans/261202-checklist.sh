#!/bin/bash
# usage: scan.sh <dir-with-clones>
cd "$1" || exit 1
printf "%-14s %-9s %-5s %-24s %-4s %-6s %-6s %-5s %s\n" repo env.* make dedicated cfg flags incl impEnv scripts
for r in */; do r=${r%/}
  g() { grep -rIl --exclude-dir=.git "$@" . 2>/dev/null | wc -l; }
  gc(){ grep -rIho --exclude-dir=.git "$@" . 2>/dev/null | wc -l; }
  e="-"; case $r in env-*) e="$( [ -f $r/env.atm ] && echo atm || echo no)/$( [ -f $r/env.cfg ] && echo cfg || echo no)";; esac
  mk=$(find $r -name .git -prune -o \( -name Makefile -o -name 'makefile' -o -name '*.mk' -o -name CMakeLists.txt \) -print | wc -l)
  ded=$(cd $r; grep -rIhoE --exclude-dir=.git "make (-C [^ ]+ )?env\b|atmos-(pico|sdl|ray|uv|iup|web)\b" . 2>/dev/null | sed -E 's/^make.*/make-env/' | sort | uniq -c | awk '{printf "%s:%s ",$2,$1}')
  cfg=$(find $r -name .git -prune -o -name '*.cfg' -print | wc -l)
  fl=$(cd $r; gc -E "ATMOS_(CFLAGS|LDFLAGS)|atmos[^ ]* +-e +|atmos[^ ]* .*--(cflags|ldflags|lib)" )
  inc=$(cd $r; gc -E '^[[:space:]]*include[[:space:]]+"' --include='*.atm')
  imp=$(cd $r; gc -E '^[[:space:]]*import[[:space:]]+"[^"]*(env-|/env\.atm|pico\.atm|sdl\.atm|raylib\.atm|uv\.atm|iup\.atm|web\.atm)' --include='*.atm')
  sc=$(find $r -name .git -prune -o \( -name '*.sh' -o -name Makefile -o -name CMakeLists.txt -o -name 'build*' \) -type f -print | wc -l)
  printf "%-14s %-9s %-5s %-24s %-4s %-6s %-6s %-5s %s\n" $r "$e" $mk "${ded:--}" $cfg $fl $inc $imp $sc
done
