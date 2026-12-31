#!/usr/bin/env bash
# Round 3: ICF with EH funclets, /DEBUG and /LTCG: when do identical bodies stay unfolded?
set -u
W=/workspace/th123/build/exp_r3/icf5; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for n in x y; do
cat > $n.cpp <<C
#include <stdexcept>
void t$n(int v) { if (v) throw std::out_of_range("invalid vector<T> subscript"); }
int h$n(int v);
int f$n(int v) { return h$n(v) + 1; }
int h$n(int v) { return v * 3; }
const char* l$n() { return "shared literal text"; }
C
done
cat > main.cpp <<'C'
#include <stdio.h>
void tx(int), ty(int);
int fx(int), fy(int), hx(int), hy(int);
const char *lx(), *ly();
int main() { tx(0); ty(0); printf("%d %d %s %s\n", fx(1), fy(1), lx(), ly()); return 0; }
C
for n in x y; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /GL $n.cpp /Fo${n}g.obj > cl.log 2>&1 < /dev/null; echo "cl ${n}g exit $?"
done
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
  grep -E "t[xy]@@YAXH@Z|[fh][xy]@@YAHH@Z|l[xy]@@YAPBDXZ|__ehhandler" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | cut -c1-90 | sed "s/^/    /"
}
echo "== 1. non-GL, no /DEBUG"; go r1 x.obj y.obj main.obj
echo "== 2. non-GL, /DEBUG"; go r2 /DEBUG x.obj y.obj main.obj
echo "== 3. GL x,y (/LTCG), no /DEBUG"; go r3 /LTCG xg.obj yg.obj main.obj
echo "== 4. GL x,y (/LTCG), /DEBUG"; go r4 /LTCG /DEBUG xg.obj yg.obj main.obj
echo "== 5. GL x, non-GL y, /DEBUG"; go r5 /LTCG /DEBUG xg.obj y.obj main.obj
