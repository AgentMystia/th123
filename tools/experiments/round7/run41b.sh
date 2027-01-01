#!/usr/bin/env bash
# Round 7 (continued): ICF across object kinds when the bytes are identical.
#  (1) a one-file /LTCGOUT native whose _Xran keeps the public convention (/INCLUDE),
#  (2) a plain object inside a .lib,
#  (3) two natives with identical bytes.
set -u
W=/workspace/th123/build/exp_r7/icf_eh; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for n in 1 2 3 4; do [[ -f s$n.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy s$n.cpp /Fos$n.obj > cl$n.log 2>&1 < /dev/null; echo "cl s$n exit $?"; }; done
[[ -f s1gl.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL s1.cpp /Fos1gl.obj > /dev/null 2>&1; }
[[ -f s2gl.obj ]] || { timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL s2.cpp /Fos2gl.obj > /dev/null 2>&1; }
# natives with _Xran kept public
for n in 1 2; do
  timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:REF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 "/INCLUDE:?use$n@@YAHABV?\$vector@US$n@@V?\$allocator@US$n@@@std@@@std@@H@Z" "/INCLUDE:?_Xran@?\$vector@US$n@@V?\$allocator@US$n@@@std@@@std@@KAXXZ" /OUT:gp$n.dll /LTCGOUT:s${n}pub.obj s${n}gl.obj > ltcgpub$n.log 2>&1 < /dev/null; echo "ltcg pub $n exit $?"
done
python3 - <<'P'
import sys; sys.path.insert(0, "/workspace/th123/tools"); import coff
for f in ("s1.obj", "s1pub.obj", "s2pub.obj"):
    o = coff.Object.parse(open(f, "rb").read())
    for n, s in o.sections.items():
        if s.name == ".text" and s.flags & coff.COMDAT:
            names = [x.name for x in o.symbols.values() if x.section == n and x.external and not x.label]
            if names and "_Xran@" in names[0]:
                print(f, names[0][:40], len(s.data), "bytes", len(s.relocations), "relocs", s.data[:8].hex())
P
# s3 as a library member
[[ -f s3.lib ]] || { printf 's3.obj\n' > s3.rim; timeout -k 5 120 $RUN wine $T/tools/msvc8-sp1/bin/lib.exe /NOLOGO /OUT:s3.lib s3.obj > lib.log 2>&1 < /dev/null; echo "lib exit $?"; }
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp 2>&1 < /dev/null | head -c 200000 > $name.log; echo "$name [$*] exit ${PIPESTATUS[0]}"
  grep -E '_Xran@\?\$vector@US[0-9]@@|__ehhandler\$_\?_Xran@\?\$vector@US[0-9]@@|\?use[0-9]@@YAHABV' $name.map | sed -E 's/^ +0001:[0-9a-f]+ +/  /' | awk '{print $2, $1, $NF}' | sort | uniq -c | sort -k3 | head -40
}
echo "== d1: pub-native(s1) + plain s2 s3 s4"; go d1 s1pub.obj s2.obj s3.obj s4.obj
echo "== d2: plain s2 s3 s4 + pub-native(s1)"; go d2 s2.obj s3.obj s4.obj s1pub.obj
echo "== d3: two pub-natives + plain"; go d3 s1pub.obj s2pub.obj s3.obj s4.obj
echo "== d4: s3 inside s3.lib"; go d4 s1.obj s2.obj s4.obj s3.lib
echo "== d5: s3.lib first"; go d5 s3.lib s1.obj s2.obj s4.obj
