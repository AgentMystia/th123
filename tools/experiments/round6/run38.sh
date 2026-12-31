#!/usr/bin/env bash
# Round 6: does the content of the associated .debug$F record take part in /OPT:ICF?
# LTCG writes a different frame record (0x47 ... 0000) than cl for the same function.
set -u
W=/workspace/th123/build/exp_r3/icf15; mkdir -p $W; cd $W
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
printf '%s\n' /NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB > common.rsp
python3 $MK a.obj '?fa@@YAHH@Z' '??3@YAXPAX@Z' > /dev/null
go() { local name=$1; shift
  python3 $MK b.obj '?fb@@YAHH@Z' '??3@YAXPAX@Z' "$@" > /dev/null
  cat common.rsp > $name.rsp; printf '%s\n' "/MAP:$name.map" "/OUT:$name.exe" a.obj b.obj main.obj "${LIBS[@]}" >> $name.rsp
  timeout -k 5 120 $RUN wine $LINK "@$name.rsp" 2>&1 < /dev/null | head -c 200000 > "$name.log"
  local a=$(grep -E "^ +0001:[0-9a-f]+ +\?fa@@YAHH@Z" "$name.map" 2>/dev/null | awk '{print $3}')
  local b=$(grep -E "^ +0001:[0-9a-f]+ +\?fb@@YAHH@Z" "$name.map" 2>/dev/null | awk '{print $3}')
  [ -n "$a" ] && [ "$a" = "$b" ] && echo "$name [$*] FOLDED at $a" || echo "$name [$*] kept: fa=$a fb=$b $(grep -v 'ld.so\|LNK4099' $name.log | tr -d '\r' | tr '\n' ' ' | head -c 120)"
}
go v01
go v02 --debugf 000000000b0000000000000001000200
go v03 --debugf 00000000470000000000000000000000
go v04 --debugf 00000000480000000000000000000300
go v05 --debugf 0102030405060708090a0b0c0d0e0f10
go v06 --no-debugf
