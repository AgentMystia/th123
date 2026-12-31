#!/usr/bin/env bash
# Round 5: which object-level attribute stops SP1 LINK /OPT:ICF from folding two
# byte-identical COMDATs with identical relocation targets?  Crafted objects (mkcoff.py).
# main.obj calls fa/fb/extra(); extra() lives in extra_none.obj or extra_gw.obj
# (the latter calls ga/gw so that wrapper functions of static variants stay referenced).
set -u
W=/workspace/th123/build/exp_r3/icf10; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
MK=/workspace/th123/tools/experiments/round5/mkcoff.py
cat > main.cpp <<'C'
#include <cstdio>
int fa(int), fb(int);
int extra();
int main() { int (*p)(int) = fa, (*q)(int) = fb; printf("%d %d %d %p %p\n", p(1), q(2), extra(), p, q); return 0; }
C
cat > extra_none.cpp <<'C'
int extra() { return 0; }
C
cat > extra_gw.cpp <<'C'
int ga(int), gw(int);
int extra() { return ga(1) + gw(2); }
C
for n in main extra_none extra_gw; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"
done
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
EXTRA=extra_none.obj
go() { # name, mkcoff options for b.obj
  local name=$1; shift
  python3 $MK b.obj '?fb@@YAHH@Z' '??3@YAXPAX@Z' "$@" > /dev/null
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" a.obj b.obj main.obj "$EXTRA" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 120 $RUN wine $LINK "@$name.rsp" 2>&1 < /dev/null | head -c 200000 > "$name.log"
  local status=$(grep -v 'ld.so\|LNK4099' "$name.log" | tr -d '\r' | tr '\n' ' ' | head -c 160)
  local a=$(grep -E "^ +0001:[0-9a-f]+ +\?fa@@YAHH@Z" "$name.map" 2>/dev/null | awk '{print $3}')
  local b=$(grep -E "^ +0001:[0-9a-f]+ +\?fb@@YAHH@Z" "$name.map" 2>/dev/null | awk '{print $3}')
  [ -n "$a" ] && [ "$a" = "$b" ] && echo "$name [${*:-baseline}] FOLDED at $a  $status" || echo "$name [${*:-baseline}] kept: fa=$a fb=$b  $status"
}
python3 $MK a.obj '?fa@@YAHH@Z' '??3@YAXPAX@Z'
go v01
go v02 --align 1
go v03 --sel 1
go v08 --notype
go v10 --no-debugf
go v19 --align 8
go v20 --align 32
go v18 --section .text\$mn
go v17 --extra-label '?lb@@YAXXZ'
echo "== static fb referenced through gw (extra_gw.obj)"
EXTRA=extra_gw.obj
go v15 --static --wrapper '?gw@@YAHH@Z'
echo "== both static through wrappers"
python3 $MK a.obj '?fa@@YAHH@Z' '??3@YAXPAX@Z' --static --wrapper '?ga@@YAHH@Z' > /dev/null
go v16 --static --wrapper '?gw@@YAHH@Z'
python3 $MK a.obj '?fa@@YAHH@Z' '??3@YAXPAX@Z' > /dev/null
