#!/usr/bin/env bash
# Round 3: single-pass ICF? Callers that call identical helpers defined after them.
set -u
W=/workspace/th123/build/exp_r3/icf4; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > x.cpp <<'C'
int hx(int v);
int fx(int v) { return hx(v) + 1; }
int hx(int v) { return v * 3; }
C
cat > y.cpp <<'C'
int hy(int v);
int fy(int v) { return hy(v) + 1; }
int hy(int v) { return v * 3; }
C
cat > z.cpp <<'C'
int hz(int v) { return v * 3; }
int fz(int v) { return hz(v) + 1; }
C
cat > p.cpp <<'C'
int hp(int v);
int fp(int v) { return hp(v) + 1; }
int hp(int v) { return v * 3; }
C
cat > main.cpp <<'C'
#include <stdio.h>
int fx(int), fy(int), fz(int), fp(int), hx(int), hy(int), hz(int), hp(int);
int main() { printf("%d %d %d %d %d %d %d %d %d %d\n", fx(1), fy(1), fz(1), fp(1), hx(1), hy(1), hz(1), hp(1), fx == fy, hx == hy); return 0; }
C
for n in x y z p; do timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"; done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 main.cpp /Fomain.obj > cl.log 2>&1 < /dev/null; echo "cl main exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, objects...
  local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [$*] exit $?"
  grep -E "\?[fh][xyzp]@@YAHH@Z" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | sed "s/^/    /"
}
echo "== 1. x y z (z has helper first)"; go q1 x.obj y.obj z.obj p.obj main.obj
echo "== 2. x y p (all helpers after callers)"; go q2 x.obj y.obj p.obj main.obj
echo "== 3. z x y"; go q3 z.obj x.obj y.obj p.obj main.obj
echo "== 4. x y z with /ORDER listing fy, hy, hx (explicit)"; printf '?fy@@YAHH@Z\n?hy@@YAHH@Z\n?hx@@YAHH@Z\n' > q4.txt
printf '%s\n' "${COMMON[@]}" /ORDER:@q4.txt /MAP:q4.map /OUT:q4.exe x.obj y.obj z.obj p.obj main.obj "${LIBS[@]}" > q4.rsp
timeout -k 5 300 $RUN wine $LINK @q4.rsp > q4.log 2>&1 < /dev/null; echo "q4 exit $?"; grep -E "\?[fh][xyzp]@@YAHH@Z" q4.map | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | sed "s/^/    /"
