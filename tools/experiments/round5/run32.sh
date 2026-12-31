#!/usr/bin/env bash
# Round 5: callers whose relocation targets are same-named duplicate COMDATs (an inline
# helper defined in every include, a string literal in every object).  Does ICF fold the
# callers?  (run22 only covered differently named identical targets.)
set -u
W=/workspace/th123/build/exp_r3/icf12; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > h.h <<'C'
inline __declspec(noinline) int helper(int v) { return v * 3; }
C
for p in x y; do
cat > $p.cpp <<C
#include "h.h"
__declspec(noinline) int f${p}(int v) { return helper(v) + 1; }
__declspec(noinline) const char* l${p}() { return "invalid vector<T> subscript"; }
C
done
cat > main.cpp <<'C'
#include <cstdio>
int fx(int), fy(int);
const char *lx(), *ly();
int helper(int);
int main() { printf("%d %d %s %s %d %p %p %p %p\n", fx(1), fy(1), lx(), ly(), helper(2), fx, fy, lx, ly); return 0; }
C
for n in x y main; do timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"; done
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp 2>&1 < /dev/null | head -c 200000 > $name.log; echo "$name [$*] exit ${PIPESTATUS[0]}"
  grep -E "\?helper@@YAHH@Z|\?[fl][xy]@@YA|\?\?_C@" $name.map | grep -v "libcmt\|libcpmt" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | cut -c1-110 | sed "s/^/    /"
}
go d1 x.obj y.obj
go d2 y.obj x.obj
go d3 /DEBUG x.obj y.obj
