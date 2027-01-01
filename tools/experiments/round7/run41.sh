#!/usr/bin/env bash
# Round 7: why does the original keep three copies of _Xran@vector<T> (engine types at
# 0x404850, game types at 0x6335c0, pair<II> at 0x83b740) although the bytes are identical,
# while folding every copy inside each group?  Four TUs each instantiate vector<Sn>::_Xran
# through at(); variants mix a /LTCGOUT native object in, change object order, and add
# /ORDER entries.
set -u
W=/workspace/th123/build/exp_r7/icf_eh; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for n in 1 2 3 4; do
  cat > s$n.cpp <<C
#include <vector>
struct S$n { int m; };
int use$n(std::vector<S$n> const& v, int i) { return v.at(i).m; }
C
done
cat > main.cpp <<'C'
#include <cstdio>
struct S1 { int m; }; struct S2 { int m; }; struct S3 { int m; }; struct S4 { int m; };
#include <vector>
int use1(std::vector<S1> const&, int); int use2(std::vector<S2> const&, int);
int use3(std::vector<S3> const&, int); int use4(std::vector<S4> const&, int);
int main() { std::vector<S1> a; std::vector<S2> b; std::vector<S3> c; std::vector<S4> d;
  printf("%p %p %p %p\n", use1, use2, use3, use4); return use1(a, 0) + use2(b, 0) + use3(c, 0) + use4(d, 0); }
C
for n in 1 2 3 4; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy s$n.cpp /Fos$n.obj > cl$n.log 2>&1 < /dev/null; echo "cl s$n exit $?"
done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy main.cpp /Fomain.obj > clmain.log 2>&1 < /dev/null; echo "cl main exit $?"
# s1 as a one-file /GL group whose public entry is use1, like the candidate's ltcg groups.
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL s1.cpp /Fos1gl.obj > cl1gl.log 2>&1 < /dev/null; echo "cl s1 /GL exit $?"
timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:REF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 '/INCLUDE:?use1@@YAHABV?$vector@US1@@V?$allocator@US1@@@std@@@std@@H@Z' /OUT:g1.dll /LTCGOUT:s1native.obj s1gl.obj > ltcg1.log 2>&1 < /dev/null; echo "ltcg s1 exit $? ($(stat -c %s s1native.obj 2>/dev/null) B)"
timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:NOREF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 /OUT:g1n.dll /LTCGOUT:s1nativenoref.obj s1gl.obj > ltcg1n.log 2>&1 < /dev/null; echo "ltcg s1 noref exit $? ($(stat -c %s s1nativenoref.obj 2>/dev/null) B)"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp 2>&1 < /dev/null | head -c 200000 > $name.log; echo "$name [$*] exit ${PIPESTATUS[0]}"
  grep -E '_Xran@\?\$vector@US[0-9]@@|__ehhandler\$_\?_Xran@\?\$vector@US[0-9]@@|__ehfuncinfo\$_\?_Xran@\?\$vector@US[0-9]@@|__unwindfunc\$_\?_Xran@\?\$vector@US[0-9]@@|\?use[0-9]@@YAHABV' $name.map | sed -E 's/^ +0001:[0-9a-f]+ +/  /; s/ +[0-9a-f]+ [a-z0-9_]+\.(obj|dll) +/ /' | sort -k2 | head -40
}
echo "== c1: four plain objects"; go c1 s1.obj s2.obj s3.obj s4.obj
echo "== c2: native(s1) then plain"; go c2 s1native.obj s2.obj s3.obj s4.obj
echo "== c3: plain then native(s1)"; go c3 s2.obj s3.obj s4.obj s1native.obj
echo "== c4: native(s1,noref)"; go c4 s1nativenoref.obj s2.obj s3.obj s4.obj
echo "== c5: all four as natives"; for n in 2 3 4; do timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL s$n.cpp /Fos${n}gl.obj > /dev/null 2>&1; timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:REF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 /OUT:g$n.dll /LTCGOUT:s${n}native.obj s${n}gl.obj > /dev/null 2>&1; done; go c5 s1native.obj s2native.obj s3native.obj s4native.obj
echo "== c6: true /LTCG of the four GL objects"; printf '%s\n' /NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB /LTCG /MAP:c6.map /OUT:c6.exe main.obj s1gl.obj s2gl.obj s3gl.obj s4gl.obj "${LIBS[@]}" > c6.rsp; timeout -k 5 120 $RUN wine $LINK @c6.rsp 2>&1 < /dev/null | head -c 100000 > c6.log; echo "c6 exit ${PIPESTATUS[0]}"; grep -E '_Xran@\?\$vector@US[0-9]@@|__ehhandler\$_\?_Xran@\?\$vector@US[0-9]@@|__ehfuncinfo\$_\?_Xran@\?\$vector@US[0-9]@@|\?use[0-9]@@YAHABV' c6.map | sed -E 's/^ +0001:[0-9a-f]+ +/  /' | sort -k2 | head -40
