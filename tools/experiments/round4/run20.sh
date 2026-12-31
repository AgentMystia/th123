#!/usr/bin/env bash
# Round 3: fold group with both its kept copy and an alias listed in /ORDER.
set -u
W=/workspace/th123/build/exp_r3/icf2; cd $W
T=/workspace/th123-dev
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, names...
  local name=$1; shift
  printf '%s\n' "$@" > "$name.txt"
  printf '%s\n' "${COMMON[@]}" "/ORDER:@$name.txt" "/MAP:$name.map" "/OUT:$name.exe" b.obj an.obj main.obj "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [$(tr '\n' ' ' < $name.txt | sed 's/@@YAHH@Z//g')] exit $?"
  grep -E "\?(shared_a|shared_b|only_a|only_b|main)@@| 0001:00000000 .text" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | sed "s/^/    /"
}
A='?only_a@@YAHH@Z'; B='?only_b@@YAHH@Z'; SA='?shared_a@@YAHH@Z'; SB='?shared_b@@YAHH@Z'
echo "== 1. only_a, shared_a, only_b"; go v1 "$A" "$SA" "$B"
echo "== 2. only_a, only_b, shared_a"; go v2 "$A" "$B" "$SA"
echo "== 3. only_b, only_a"; go v3 "$B" "$A"
echo "== 4. shared_a, shared_b"; go v4 "$SA" "$SB"
echo "== 5. shared_a, only_a, shared_b"; go v5 "$SA" "$A" "$SB"
echo "== 6. only_a, shared_a (both aliases; control)"; go v6 "$A" "$SA"
