#!/usr/bin/env bash
# Round 3: does /DEBUG + /OPT:ICF fold identical functions from different lines/files?
set -u
W=/workspace/th123/build/exp_r3/icf6; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > x.cpp <<'C'
int fx(int v) { return v * 7 + 1; }
const char* lx() { return "shared literal text"; }
struct S { int a; int b; };
int sx(const S& s) { return s.a * 3 + s.b; }
C
{ printf '// comment\n\n\n\n\n\n\n\n\n\n'; sed 's/fx/fy/; s/lx/ly/; s/sx/sy/' x.cpp; } > y.cpp
{ printf '// another file\n\n\n'; sed 's/fx/fw/; s/lx/lw/; s/sx/sw/' x.cpp; } > w.cpp
sed 's/fx/fz/; s/lx/lz/; s/sx/sz/' x.cpp > z.cpp
{ printf '// comment\n\n\n\n\n\n\n\n\n\n'; sed 's/fx/fv/; s/lx/lv/; s/sx/sv/' x.cpp; } > v.cpp
cat > main.cpp <<'C'
#include <stdio.h>
struct S { int a; int b; };
int fx(int), fy(int), fz(int), fw(int), sx(const S&), sy(const S&), sz(const S&), sw(const S&);
const char *lx(), *ly(), *lz(), *lw();
int main() { S s = {1, 2}; printf("%d %d %d %d %s %s %d %d\n", fx(1), fy(1), fz(1), fw(1), lx(), ly(), sx(s), sy(s)); return 0; }
C
for n in x y w z v; do timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $? $(head -c 100 cl.log | tr -d '\r')"; done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc main.cpp /Fomain.obj > cl.log 2>&1 < /dev/null; echo "cl main exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, flags..., objects...
  local name=$1; shift
  local flags=() objs=()
  while [ $# -gt 0 ]; do case "$1" in *.obj) break;; *) flags+=("$1"); shift;; esac; done
  objs=("$@")
  printf '%s\n' "${COMMON[@]}" "${flags[@]}" "/MAP:$name.map" "/OUT:$name.exe" "${objs[@]}" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [${flags[*]}] ${objs[*]} exit $? $(grep -v LNK4099 $name.log | tr -d '\r' | tr '\n' ' ' | head -c 120)"
  grep -E "\?[fls][xyzw]@@|\?sy@@" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | cut -c1-80 | sed "s/^/    /"
}
echo "== 1. x y z (same lines in x,z; y shifted by 11 lines), no /DEBUG"; go s1 x.obj y.obj z.obj w.obj v.obj main.obj
echo "== 2. same, /DEBUG"; go s2 /DEBUG x.obj y.obj z.obj w.obj v.obj main.obj
echo "== 3. same, /DEBUG /Z7 objects? (objects were compiled without /Z7; /DEBUG only)"; go s3 /DEBUG x.obj z.obj y.obj w.obj v.obj main.obj
echo "== 4. x w (shifted 4 lines) v, /DEBUG"; go s4 /DEBUG x.obj w.obj v.obj y.obj z.obj main.obj
