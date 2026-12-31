#!/usr/bin/env bash
# Round 3: objects with /Z7 (embedded debug info) + /DEBUG: does ICF still fold
# identical functions from different files/lines?
set -u
W=/workspace/th123/build/exp_r3/icf7; mkdir -p $W; cd $W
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
sed 's/fx/fz/; s/lx/lz/; s/sx/sz/' x.cpp > z.cpp
cat > main.cpp <<'C'
#include <stdio.h>
struct S { int a; int b; };
int fx(int), fy(int), fz(int), sx(const S&), sy(const S&), sz(const S&);
const char *lx(), *ly(), *lz();
int main() { S s = {1, 2}; printf("%d %d %d %s %s %d %d %d\n", fx(1), fy(1), fz(1), lx(), ly(), sx(s), sy(s), sz(s)); return 0; }
C
for n in x y z; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Z7 $n.cpp /Fo${n}7.obj > cl.log 2>&1 < /dev/null; echo "cl $n /Z7 exit $?"
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Z7 /GL $n.cpp /Fo${n}g.obj > cl.log 2>&1 < /dev/null; echo "cl $n /Z7 /GL exit $?"
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Zi $n.cpp /Fo${n}i.obj > cl.log 2>&1 < /dev/null; echo "cl $n /Zi exit $?"
done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Z7 main.cpp /Fomain7.obj > cl.log 2>&1 < /dev/null; echo "cl main exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, flags..., objects...
  local name=$1; shift
  local flags=() objs=()
  while [ $# -gt 0 ]; do case "$1" in *.obj) break;; *) flags+=("$1"); shift;; esac; done
  objs=("$@")
  printf '%s\n' "${COMMON[@]}" "${flags[@]}" "/MAP:$name.map" "/OUT:$name.exe" "${objs[@]}" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [${flags[*]}] ${objs[*]} exit $? $(grep -v LNK4099 $name.log | tr -d '\r' | tr '\n' ' ' | head -c 160)"
  grep -E "\?[fls][xyz]@@" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | cut -c1-80 | sed "s/^/    /"
}
echo "== 1. /Z7 objects, no /DEBUG"; go t7a x7.obj y7.obj z7.obj main7.obj
echo "== 2. /Z7 objects, /DEBUG"; go t7b /DEBUG x7.obj y7.obj z7.obj main7.obj
echo "== 3. /Z7 /GL objects, /DEBUG /LTCG"; go t7c /DEBUG /LTCG xg.obj yg.obj zg.obj main7.obj
echo "== 4. /Zi objects, /DEBUG"; go t7d /DEBUG xi.obj yi.obj zi.obj main7.obj
echo "== 5. /Z7 objects, /DEBUG, /OPT:NOREF"; go t7e /DEBUG /OPT:NOREF x7.obj y7.obj z7.obj main7.obj
