#!/usr/bin/env bash
# Round 7 (continued): under /DEBUG + /LTCG with debug-info objects, do GL-derived sections
# fold with each other (g19, g21) and without /DEBUG (g22)?
set -euo pipefail
trap 'pkill -9 -x mspdbsrv.exe || true' EXIT
W=/workspace/th123/build/exp_r7/icf_gl
[[ -f "$W/aglzi.obj" ]] || bash "$(dirname "$0")/run42c.sh"
cd "$W"
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
[[ -f bglz7.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /Z7 /GL b.cpp /Fobglz7.obj > clbglz7.log 2>&1 < /dev/null; echo "cl b /Z7 /GL exit $?"; }
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "$@" "/MAP:$name.map" "/OUT:$name.exe" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp < /dev/null > $name.log 2>&1; echo "$name [$*] exit $?"
  grep -E ' \?(stub|v2)@V[AB]@@| \?leaf[AB]@@| \?call[AB]@@| \?eh[AB]@@|\?_Xran@\?\$vector@US[AB]|__ehhandler\$\?_Xran@\?\$vector@US' $name.map | awk '{print $3, $2}' | sort | uniq -c | sort -k3 | awk '{printf "  %s %s %s\n", $1, $2, $3}'
}
echo "== g19: /DEBUG /LTCG a(gl,Z7) + b(gl,Z7)"; go g19 /DEBUG /LTCG aglz7.obj bglz7.obj
echo "== g20: /DEBUG /LTCG a(gl,Z7) + b(gl,Z7) + plain main only"; echo "(same as g19; main.obj is plain and defines none of the pairs)"
echo "== g21: /DEBUG /LTCG a(gl,Zi) + b(gl,Zi)"; [[ -f bglzi.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /Zi /GL /Fdbglzi.pdb b.cpp /Fobglzi.obj > /dev/null 2>&1; }; go g21 /DEBUG /LTCG aglzi.obj bglzi.obj
echo "== g22: no /DEBUG, /LTCG a(gl,Z7) + b(gl,Z7)"; go g22 /LTCG aglz7.obj bglz7.obj
