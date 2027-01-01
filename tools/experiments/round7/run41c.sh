#!/usr/bin/env bash
# Round 7 (continued): get a /LTCGOUT native whose _Xran bytes equal the plain object's
# (keep assign@basic_string public with /INCLUDE), then test ICF native-vs-plain,
# native-vs-native from different groups, and plain object inside a .lib.
set -u
W=/workspace/th123/build/exp_r7/icf_eh; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
LIB=$T/tools/msvc8-rtm/bin/lib.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for n in 1 2 3 4; do [[ -f s$n.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy s$n.cpp /Fos$n.obj > /dev/null 2>&1; }; [[ -f s${n}gl.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL s$n.cpp /Fos${n}gl.obj > /dev/null 2>&1; }; done
ASSIGN='?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z'
for n in 1 2; do
  [[ -f s${n}full.obj ]] || { timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:REF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 "/INCLUDE:?use$n@@YAHABV?\$vector@US$n@@V?\$allocator@US$n@@@std@@@std@@H@Z" "/INCLUDE:$ASSIGN" /OUT:gf$n.dll /LTCGOUT:s${n}full.obj s${n}gl.obj > ltcgfull$n.log 2>&1 < /dev/null; echo "ltcg full $n exit $?"; }
done
[[ -f s3.lib ]] || { timeout -k 5 120 $RUN wine $LIB /NOLOGO /OUT:s3.lib s3.obj > lib.log 2>&1 < /dev/null; echo "lib exit $?"; }
python3 - <<'P'
import sys; sys.path.insert(0, "/workspace/th123/tools"); import coff
ref = None
for f in ("s1.obj", "s1full.obj", "s2full.obj", "s3.lib"):
    raw = open(f, "rb").read()
    o = coff.Object.parse(raw)
    for n, s in o.sections.items():
        if s.name == ".text" and s.flags & coff.COMDAT:
            names = [x.name for x in o.symbols.values() if x.section == n and x.external and not x.label]
            if names and "_Xran@" in names[0]:
                rel = sorted((r.offset, r.kind) for r in s.relocations)
                print(f"{f:12s} {names[0][:30]:30s} {len(s.data):4d} B rel {rel}")
                if f == "s1.obj": ref = s.data
                else: print("   identical to plain:", s.data == ref)
P
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp 2>&1 < /dev/null | head -c 200000 > $name.log; echo "$name [$*] exit ${PIPESTATUS[0]}"
  grep -E '_Xran@\?\$vector@US[0-9]@@|__ehhandler\$_\?_Xran@\?\$vector@US[0-9]@@|__ehfuncinfo\$_\?_Xran@\?\$vector@US[0-9]@@|\?use[0-9]@@YAHABV' $name.map | sed -E 's/^ +0001:[0-9a-f]+ +/  /' | awk '{print $2, $1, $NF}' | sort | uniq -c | sort -k3 | head -40
}
echo "== e1: full-native(s1) + plain s2 s3 s4"; go e1 s1full.obj s2.obj s3.obj s4.obj
echo "== e2: two full-natives + plain"; go e2 s1full.obj s2full.obj s3.obj s4.obj
echo "== e3: s3 inside s3.lib"; go e3 s1.obj s2.obj s4.obj s3.lib
echo "== e4: s3.lib first"; go e4 s3.lib s1.obj s2.obj s4.obj
