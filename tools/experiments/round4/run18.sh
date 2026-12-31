#!/usr/bin/env bash
# Round 3 (networked container): which identical COMDATs does VC8 ICF fold, and
# does /ORDER place a fold group through a folded-away alias?
set -u
W=/workspace/th123/build/exp_r3/icf2; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > a.cpp <<'C'
int shared_a(int x) { return x + 1; }
int only_a(int x) { return x * 3; }
C
cat > b.cpp <<'C'
int shared_b(int x) { return x + 1; }
int only_b(int x) { return x * 3; }
C
cat > main.cpp <<'C'
#include <stdio.h>
int shared_a(int), only_a(int), shared_b(int), only_b(int);
int main() {
  int (*pa)(int) = shared_a, (*pb)(int) = shared_b;
  printf("%d %d %d %d %p %p\n", shared_a(1), only_a(1), shared_b(1), only_b(1), pa, pb);
  return 0;
}
C
cat > main_glb.cpp <<'C'
#include <stdio.h>
int shared_a(int), only_a(int), shared_b(int), only_b(int);
int main() {
  int (*pa)(int) = shared_a, (*pb)(int) = shared_b;
  printf("%d %d %d %d %p %p\n", shared_a(1), only_a(1), shared_b(1), only_b(1), pa, pb);
  return 0;
}
C
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /GL a.cpp /Foag.obj > cl.log 2>&1 < /dev/null; echo "cl ag exit $?"
cp a.cpp a2.cpp; timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 a2.cpp /Foan.obj > cl.log 2>&1 < /dev/null; echo "cl an exit $?"
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 b.cpp /Fob.obj > cl.log 2>&1 < /dev/null; echo "cl b exit $?"
cp b.cpp b2.cpp; timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /GL b2.cpp /Fobg.obj > cl.log 2>&1 < /dev/null; echo "cl bg exit $?"
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 main.cpp /Fomain.obj > cl.log 2>&1 < /dev/null; echo "cl main exit $?"
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /GL main_glb.cpp /Fomaing.obj > cl.log 2>&1 < /dev/null; echo "cl maing exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, order-file-or-empty, ltcg(0/1), objects...
  local name=$1 order=$2 ltcg=$3; shift 3
  local orderflags=(); [ -n "$order" ] && orderflags=("/ORDER:@$order")
  local ltcgflags=(); [ "$ltcg" = 1 ] && ltcgflags=("/LTCG")
  printf '%s\n' "${COMMON[@]}" "${ltcgflags[@]}" "${orderflags[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name exit $? $(grep -v 'ld.so' "$name.log" | tr -d '\r' | tr '\n' ' ' | head -c 300)"
  grep -E "\?(shared_a|shared_b|only_a|only_b|main)@@" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//' | sed "s/^/    /"
}
echo "== 1. GL a + non-GL b, LTCG, no /ORDER"; go t1 "" 1 ag.obj b.obj main.obj
echo "== 2. non-GL a + GL b, LTCG, no /ORDER"; go t2 "" 1 an.obj bg.obj main.obj
echo "== 3. both non-GL, no /ORDER"; go t3 "" 0 an.obj b.obj main.obj
echo "== 4. both GL, LTCG, no /ORDER"; go t4 "" 1 ag.obj bg.obj maing.obj
echo "== 5. both non-GL, b first; /ORDER lists only the folded-away alias shared_a, then only_a"
printf '?shared_a@@YAHH@Z\n?only_a@@YAHH@Z\n' > o5.txt; go t5 o5.txt 0 b.obj an.obj main.obj
echo "== 6. both non-GL, b first; /ORDER lists shared_b then only_a (the kept copy by name)"
printf '?shared_b@@YAHH@Z\n?only_a@@YAHH@Z\n' > o6.txt; go t6 o6.txt 0 b.obj an.obj main.obj
echo "== 7. GL a + non-GL b, LTCG; /ORDER lists shared_a (folded away) then only_a"
printf '?shared_a@@YAHH@Z\n?only_a@@YAHH@Z\n' > o7.txt; go t7 o7.txt 1 b.obj ag.obj main.obj
echo "== 8. GL a + non-GL b, LTCG; /ORDER lists shared_b then only_a"
printf '?shared_b@@YAHH@Z\n?only_a@@YAHH@Z\n' > o8.txt; go t8 o8.txt 1 b.obj ag.obj main.obj
echo "== 9. both GL, LTCG; /ORDER lists shared_b then only_a"
printf '?shared_b@@YAHH@Z\n?only_a@@YAHH@Z\n' > o9.txt; go t9 o9.txt 1 bg.obj ag.obj main.obj
