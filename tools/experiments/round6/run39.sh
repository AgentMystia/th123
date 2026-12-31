#!/usr/bin/env bash
# Round 6: does /ORDER keep two byte-identical COMDATs apart when both names are listed?
# Round 4 found the group follows the first alias's entry; this checks the fold itself.
set -u
W=/workspace/th123/build/exp_r3/icf16; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
MK=/workspace/th123/tools/experiments/round5/mkcoff.py
cat > main.cpp <<'C'
#include <cstdio>
int fa(int), fb(int);
int main() { int (*p)(int) = fa, (*q)(int) = fb; printf("%d %d %p %p\n", p(1), q(2), p, q); return 0; }
C
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc main.cpp /Fomain.obj > cl.log 2>&1 < /dev/null; echo "cl main exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
python3 $MK a.obj '?fa@@YAHH@Z' '??3@YAXPAX@Z' > /dev/null
python3 $MK b.obj '?fb@@YAHH@Z' '??3@YAXPAX@Z' > /dev/null
go() { local name=$1; shift
  printf '%s\n' /NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB "$@" "/MAP:$name.map" "/OUT:$name.exe" > $name.rsp
  printf '%s\n' a.obj b.obj main.obj "${LIBS[@]}" >> $name.rsp
  timeout -k 5 120 $RUN wine $LINK "@$name.rsp" 2>&1 < /dev/null | head -c 200000 > "$name.log"
  local a=$(grep -E "^ +0001:[0-9a-f]+ +\?fa@@YAHH@Z" "$name.map" 2>/dev/null | awk '{print $3}')
  local b=$(grep -E "^ +0001:[0-9a-f]+ +\?fb@@YAHH@Z" "$name.map" 2>/dev/null | awk '{print $3}')
  [ -n "$a" ] && [ "$a" = "$b" ] && echo "$name [$*] FOLDED at $a" || echo "$name [$*] kept: fa=$a fb=$b $(grep -v 'ld.so\|LNK4099' $name.log | tr -d '\r' | tr '\n' ' ' | head -c 160)"
}
printf '?fa@@YAHH@Z\n?fb@@YAHH@Z\n' > both.order
printf '?fb@@YAHH@Z\n?fa@@YAHH@Z\n' > both_rev.order
printf '?fa@@YAHH@Z\n' > fa.order
go r1
go r2 /ORDER:@both.order
go r3 /ORDER:@both_rev.order
go r4 /ORDER:@fa.order
go r5 /OPT:NOREF
go r6 /OPT:NOREF /ORDER:@both.order
