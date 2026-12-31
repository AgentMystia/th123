#!/usr/bin/env bash
# Round 5: does ICF converge along a chain?  x1->x2->...->x9 in x.cpp, y1->...->y9 in y.cpp,
# plus thunks tx->x1 and ty->y1 in two further objects.  Every level is byte-identical.
set -u
W=/workspace/th123/build/exp_r3/icf11; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for p in x y; do
  {
    for i in 1 2 3 4 5 6 7 8 9; do echo "int ${p}$i(int v);"; done
    for i in 1 2 3 4 5 6 7 8; do j=$((i+1)); echo "int ${p}$i(int v) { return ${p}$j(v); }"; done
    echo "int ${p}9(int v) { return v * 7 + 1; }"
  } > $p.cpp
  echo "int ${p}1(int v); int t${p}(int v) { return ${p}1(v); }" > t$p.cpp
done
cat > main.cpp <<'C'
#include <cstdio>
int x1(int), x9(int), y1(int), y9(int), tx(int), ty(int);
int main() { printf("%d %d %d %d %p %p %p %p\n", x1(1), x9(1), y1(1), y9(1), x1, y1, tx, ty); return 0; }
C
for n in x y tx ty main; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"
done
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp 2>&1 < /dev/null | head -c 200000 > $name.log; echo "$name [$*] exit ${PIPESTATUS[0]}"
  for i in 1 2 3 4 5 6 7 8 9; do
    printf '  x%s=%s y%s=%s\n' $i "$(grep -E "^ +0001:[0-9a-f]+ +\?x$i@@YAHH@Z" $name.map | awk '{print $3}')" $i "$(grep -E "^ +0001:[0-9a-f]+ +\?y$i@@YAHH@Z" $name.map | awk '{print $3}')"
  done | paste -sd' ' | fold -w 200
  printf '  tx=%s ty=%s\n' "$(grep -E "^ +0001:[0-9a-f]+ +\?tx@@YAHH@Z" $name.map | awk '{print $3}')" "$(grep -E "^ +0001:[0-9a-f]+ +\?ty@@YAHH@Z" $name.map | awk '{print $3}')"
}
go c1 x.obj y.obj tx.obj ty.obj
go c2 ty.obj y.obj tx.obj x.obj
go c3 x.obj tx.obj y.obj ty.obj
