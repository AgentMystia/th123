#!/usr/bin/env bash
# Round 7 (continued): which option makes GL-derived sections an ICF island?  run42 g5 showed
# that /DEBUG + /Z7 objects under /LTCG keep stub/leaf/call/_Xran apart while funclets still fold.
# Isolate /DEBUG from /Z7, and /Zi from /Z7, for GL-vs-plain and plain-vs-plain links.
set -euo pipefail
trap 'pkill -9 -x mspdbsrv.exe || true' EXIT
W=/workspace/th123/build/exp_r7/icf_gl
[[ -f "$W/aglz7.obj" ]] || bash "$(dirname "$0")/run42.sh"
cd "$W"
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for f in az7.obj bz7.obj aglz7.obj; do [[ -f $f ]] || { echo "missing $f"; exit 2; }; done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL /Zi /Fdaglzi.pdb a.cpp /Foaglzi.obj > claglzi.log 2>&1 < /dev/null
[[ -f bzi.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /Zi /Fdbzi.pdb b.cpp /Fobzi.obj > clbzi.log 2>&1 < /dev/null; echo "cl b /Zi exit $?"; }
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "$@" "/MAP:$name.map" "/OUT:$name.exe" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp < /dev/null > $name.log 2>&1; echo "$name [$*] exit $?"
  grep -E ' \?(stub|v2|leaf|call|eh)[AB]@@|\?_Xran@\?\$vector@US[AB]|__ehhandler\$\?_Xran' $name.map | awk '{print $3, $2}' | sort | uniq -c | sort -k3 | awk '{printf "  %s %s %s\n", $1, $2, $3}'
}
echo "== g6: /DEBUG plain a(Z7) + b(Z7)"; go g6 /DEBUG az7.obj bz7.obj
echo "== g7: /LTCG a(gl,Z7) + b(Z7), no /DEBUG"; go g7 /LTCG aglz7.obj bz7.obj
echo "== g8: /DEBUG /LTCG a(gl,Z7) + b(Z7)"; go g8 /DEBUG /LTCG aglz7.obj bz7.obj
echo "== g9: /DEBUG /LTCG a(gl,no Z) + b(plain,no Z)"; go g9 /DEBUG /LTCG agl.obj b.obj
echo "== g10: /DEBUG plain a + b (no Z)"; go g10 /DEBUG a.obj b.obj
echo "== g11: /DEBUG /LTCG a(gl,Zi) + b(Zi)"; go g11 /DEBUG /LTCG aglzi.obj bzi.obj
echo "== g12: /LTCG a(gl,Zi) + b(Zi), no /DEBUG"; go g12 /LTCG aglzi.obj bzi.obj
