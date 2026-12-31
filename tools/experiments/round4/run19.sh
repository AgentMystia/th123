#!/usr/bin/env bash
# Round 3: how /ORDER interacts with ICF fold groups (kept copy, alias names).
set -u
W=/workspace/th123/build/exp_r3/icf2; cd $W
T=/workspace/th123-dev
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, order-file (required), objects...
  local name=$1 order=$2; shift 2
  printf '%s\n' "${COMMON[@]}" "/ORDER:@$order" "/MAP:$name.map" "/OUT:$name.exe" "$@" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [$order: $(tr '\n' ' ' < $order)] exit $? $(grep -o "LNK[0-9]*[^,]*" "$name.log" | tr -d '\r' | tr '\n' ' ')"
  grep -E "\?(shared_a|shared_b|only_a|only_b|main)@@| 0001:00000000 .text" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | sed "s/^/    /"
}
A='?only_a@@YAHH@Z'; B='?only_b@@YAHH@Z'; SA='?shared_a@@YAHH@Z'; SB='?shared_b@@YAHH@Z'
echo "== A. order: only_a"; printf '%s\n' "$A" > oA.txt; go uA oA.txt b.obj an.obj main.obj
echo "== B. order: only_a, shared_b"; printf '%s\n' "$A" "$SB" > oB.txt; go uB oB.txt b.obj an.obj main.obj
echo "== C. order: only_a, shared_a"; printf '%s\n' "$A" "$SA" > oC.txt; go uC oC.txt b.obj an.obj main.obj
echo "== D. order: shared_b"; printf '%s\n' "$SB" > oD.txt; go uD oD.txt b.obj an.obj main.obj
echo "== E. order: shared_a"; printf '%s\n' "$SA" > oE.txt; go uE oE.txt b.obj an.obj main.obj
echo "== F. order: only_b, shared_b"; printf '%s\n' "$B" "$SB" > oF.txt; go uF oF.txt b.obj an.obj main.obj
echo "== G. order: shared_b, only_a  (objects an.obj first)"; printf '%s\n' "$SB" "$A" > oG.txt; go uG oG.txt an.obj b.obj main.obj
echo "== H. order: shared_a, only_a  (objects an.obj first)"; printf '%s\n' "$SA" "$A" > oH.txt; go uH oH.txt an.obj b.obj main.obj
echo "== I. no fold: /OPT:NOICF, order: shared_b, only_a"; printf '%s\n' "$SB" "$A" > oI.txt
printf '%s\n' /NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:NOICF /NODEFAULTLIB /ORDER:@oI.txt /MAP:uI.map /OUT:uI.exe b.obj an.obj main.obj "${LIBS[@]}" > uI.rsp
timeout -k 5 300 $RUN wine $LINK @uI.rsp > uI.log 2>&1 < /dev/null; echo "uI exit $?"
grep -E "\?(shared_a|shared_b|only_a|only_b|main)@@| 0001:00000000 .text" uI.map | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | sed "s/^/    /"
