#!/usr/bin/env bash
# Round 7: is a GL-derived section an ICF island in a true /LTCG link?  Byte-identical
# pairs where one copy comes from a /GL object and the other from a plain object:
# a 1-byte `ret` virtual (a1/b1), a leaf size() (a2/b2), a function calling a library
# function (a3/b3 -> fabs), and a template with EH (a4/b4 -> vector<T>::at -> _Xran).
set -euo pipefail
trap 'pkill -9 -x mspdbsrv.exe || true' EXIT
W=/workspace/th123/build/exp_r7/icf_gl; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
for p in a b; do
  U=$(echo $p | tr a-z A-Z)
  cat > $p.cpp <<C
#include <vector>
#include <cmath>
#include <cstdio>
struct S$U { int m; };
struct V$U { virtual void stub(); virtual int v2(int); };
void V$U::stub() {}
int V$U::v2(int x) { return x + 2; }
int leaf$U(std::vector<S$U> const& v) { return (int)v.size(); }
double call$U(double x) { return fabs(x) + 1.0; }
int eh$U(std::vector<S$U> const& v, int i) { return v.at(i).m; }
C
done
cat > main.cpp <<'C'
#include <vector>
#include <cstdio>
struct SA { int m; }; struct SB { int m; };
struct VA { virtual void stub(); virtual int v2(int); };
struct VB { virtual void stub(); virtual int v2(int); };
int leafA(std::vector<SA> const&); int leafB(std::vector<SB> const&);
double callA(double); double callB(double);
int ehA(std::vector<SA> const&, int); int ehB(std::vector<SB> const&, int);
int main() { std::vector<SA> a; std::vector<SB> b; VA va; VB vb;
  va.stub(); vb.stub();
  printf("%d %d %d %d %d %d %d %d\n", va.v2(1), vb.v2(1), leafA(a), leafB(b), (int)callA(1), (int)callB(1), ehA(a, 0), ehB(b, 0));
  printf("%p %p %p %p %p %p\n", &VA::stub, &VB::stub, &leafA, &leafB, &callA, &callB); return 0; }
C
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy main.cpp /Fomain.obj > clmain.log 2>&1 < /dev/null; echo "cl main exit $?"
for p in a b; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $p.cpp /Fo$p.obj > cl$p.log 2>&1 < /dev/null; echo "cl $p exit $?"
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL $p.cpp /Fo${p}gl.obj > cl${p}gl.log 2>&1 < /dev/null; echo "cl $p /GL exit $?"
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /Z7 $p.cpp /Fo${p}z7.obj > cl${p}z7.log 2>&1 < /dev/null
done
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy /GL /Z7 a.cpp /Foaglz7.obj > claglz7.log 2>&1 < /dev/null
timeout -k 5 300 $RUN wine $LINK /NOLOGO /LTCG /DLL /INCREMENTAL:NO /OPT:NOREF /NOENTRY /NODEFAULTLIB /FORCE:UNRESOLVED /MACHINE:X86 /OUT:ga.dll /LTCGOUT:anative.obj agl.obj > ltcga.log 2>&1 < /dev/null; echo "ltcg a exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "$@" "/MAP:$name.map" "/OUT:$name.exe" main.obj "${LIBS[@]}" > $name.rsp
  timeout -k 5 120 $RUN wine $LINK @$name.rsp < /dev/null > $name.log 2>&1; echo "$name [$*] exit $?"
  grep -E ' \?(stub|v2)@V[AB]@@| \?leaf[AB]@@| \?call[AB]@@| \?eh[AB]@@|\?_Xran@?\$vector@US[AB]' $name.map | awk '{print $3, $2}' | sort | uniq -c | sort -k3 | awk '{printf "  %s %s %s\n", $1, $2, $3}'
}
echo "== g1: plain a b"; go g1 a.obj b.obj
echo "== g2: true /LTCG a(gl) + b(plain)"; go g2 /LTCG agl.obj b.obj
echo "== g3: true /LTCG a(gl) + b(gl)"; go g3 /LTCG agl.obj bgl.obj
echo "== g4: native(a) + b(plain)"; go g4 anative.obj b.obj
echo "== g5: /DEBUG /LTCG a(gl,Z7) + b(Z7)"; go g5 /DEBUG /LTCG aglz7.obj bz7.obj
