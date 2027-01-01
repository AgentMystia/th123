#!/usr/bin/env bash
# Round 7 (continued): /DEBUG + /LTCG over /Z7 objects makes GL-derived sections an ICF island
# (run42b g8).  Which sides need /Z7, does /Zi behave like /Z7, and does the island survive the
# candidate's two-step pipeline (/LTCGOUT native read by a /DEBUG link without /LTCG)?
set -euo pipefail
trap 'pkill -9 -x mspdbsrv.exe || true' EXIT
W=/workspace/th123/build/exp_r7/icf_gl
[[ -f "$W/bzi.obj" ]] || bash "$(dirname "$0")/run42b.sh"
cd "$W"
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
[[ -f aglzi.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /Zi /GL /Fdaglzi.pdb a.cpp /Foaglzi.obj > claglzi.log 2>&1 < /dev/null; echo "cl a /Zi /GL exit $?"; }
[[ -f anat7.obj ]] || { timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:NOREF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 /OUT:ga7.dll /LTCGOUT:anat7.obj aglz7.obj > ltcga7.log 2>&1 < /dev/null; echo "ltcg a(z7) exit $?"; }
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "$@" "/MAP:$name.map" "/OUT:$name.exe" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp < /dev/null > $name.log 2>&1; echo "$name [$*] exit $?"
  grep -E ' \?(stub|v2)@V[AB]@@| \?leaf[AB]@@| \?call[AB]@@| \?eh[AB]@@|\?_Xran@\?\$vector@US[AB]|__ehhandler\$\?_Xran@\?\$vector@US' $name.map | awk '{print $3, $2}' | sort | uniq -c | sort -k3 | awk '{printf "  %s %s %s\n", $1, $2, $3}'
}
echo "== g13: /DEBUG /LTCG a(gl,Z7) + b(plain, no Z)"; go g13 /DEBUG /LTCG aglz7.obj b.obj
echo "== g14: /DEBUG /LTCG a(gl,no Z) + b(plain,Z7)"; go g14 /DEBUG /LTCG agl.obj bz7.obj
echo "== g15: /DEBUG /LTCG a(gl,Zi) + b(plain,Zi)"; go g15 /DEBUG /LTCG aglzi.obj bzi.obj
echo "== g16: /DEBUG native(a gl,Z7) + b(plain,Z7), no /LTCG"; go g16 /DEBUG anat7.obj bz7.obj
echo "== g17: /DEBUG native(a gl,Z7) + b(plain, no Z), no /LTCG"; go g17 /DEBUG anat7.obj b.obj
echo "== g18: /Z7 plain a + b, no /DEBUG (same as g6 without /DEBUG)"; go g18 az7.obj bz7.obj
