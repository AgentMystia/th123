#!/usr/bin/env bash
# Round 3: does ICF fold functions that reference distinct-but-identical literals?
# Single pass over COMDATs (input order) vs. a fixpoint.
set -u
W=/workspace/th123/build/exp_r3/icf3; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for n in x y z; do
cat > $n.cpp <<C
const char* f$n() { return "invalid vector<T> subscript"; }
int g$n(int v) { return v * 7 + 1; }
int h$n(int v) { return v * 5 + 2; }
C
done
cat > main.cpp <<'C'
#include <stdio.h>
const char *fx(), *fy(), *fz();
int gx(int), gy(int), gz(int), hx(int), hy(int), hz(int);
int main() {
  printf("%s %s %s %d %d %d %d %d %d %d %d\n", fx(), fy(), fz(), gx(1), gy(1), gz(1), hx(1), hy(1), hz(1),
         fx() == fy(), gx == gy);
  return 0;
}
C
for n in x y z; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /GL $n.cpp /Fo${n}g.obj > cl.log 2>&1 < /dev/null; echo "cl ${n}g exit $?"
done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc main.cpp /Fomain.obj > cl.log 2>&1 < /dev/null; echo "cl main exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, extra flags..., then objects (stop flags at first *.obj)
  local name=$1; shift
  local flags=() objs=()
  while [ $# -gt 0 ]; do case "$1" in *.obj) break;; *) flags+=("$1"); shift;; esac; done
  objs=("$@")
  printf '%s\n' "${COMMON[@]}" "${flags[@]}" "/MAP:$name.map" "/OUT:$name.exe" "${objs[@]}" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [${flags[*]}] ${objs[*]} exit $?"
  grep -E "\?f[xyz]@@\?YA.PBDXZ|\?g[xyz]@@YAHH@Z|\?h[xyz]@@YAHH@Z|\?\?_C@" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | cut -c1-110 | sed "s/^/    /"
}
echo "== 1. non-GL: x y z"; go w1 x.obj y.obj z.obj main.obj
echo "== 2. non-GL: z y x"; go w2 z.obj y.obj x.obj main.obj
echo "== 3. GL x,y,z + non-GL main, /LTCG"; go w3 /LTCG xg.obj yg.obj zg.obj main.obj
echo "== 4. GL x, non-GL y z, /LTCG"; go w4 /LTCG xg.obj y.obj z.obj main.obj
echo "== 5. non-GL, /DEBUG + /OPT:ICF"; go w5 /DEBUG x.obj y.obj z.obj main.obj
