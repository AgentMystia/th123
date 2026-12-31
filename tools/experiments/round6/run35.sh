#!/usr/bin/env bash
# Round 6: which byte-identical pairs does /OPT:ICF fold?  Vary the size of the pair,
# the number of relocations and whether the callee is itself a fold candidate.
# The original leaves _Tidy@list<int> (0x48 bytes, two calls to operator delete) and
# ~list<T> thunks (5 bytes) unfolded while folding 7- and 13-byte CRT helpers.
set -u
W=/workspace/th123/build/exp_r3/icf14; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
# f<p><n>: n calls to a common external function plus filler arithmetic; g<p>: callee pairs.
for p in x y; do
  {
    echo 'int sink(int);'
    for n in 1 2 3 4 6 8 12 16 24 32; do
      printf 'int f%s%d(int v) { int s = v; ' $p $n
      for i in $(seq 1 $n); do printf 's += sink(s * %d + %d) ; ' $i $i; done
      echo 'return s; }'
    done
    echo "int g${p}(int v) { return v * 3 + 1; }"
    echo "int h${p}(int v); int k${p}(int v) { return h${p}(v) + 7; }"
    echo "int h${p}(int v) { return v * 5 + 2; }"
    echo "void t${p}(int* q) { delete q; }"
  } > $p.cpp
done
cat > main.cpp <<'C'
#include <cstdio>
int sink(int v) { return v + 1; }
#define D(n) int fx##n(int), fy##n(int);
D(1) D(2) D(3) D(4) D(6) D(8) D(12) D(16) D(24) D(32)
int gx(int), gy(int), kx(int), ky(int), hx(int), hy(int);
void tx(int*), ty(int*);
int main() { int r = 0;
#define S(n) r += fx##n(1) + fy##n(1);
S(1) S(2) S(3) S(4) S(6) S(8) S(12) S(16) S(24) S(32)
r += gx(1) + gy(1) + kx(1) + ky(1) + hx(1) + hy(1); int a = 0; tx(&a); ty(&a);
printf("%d\n", r); return 0; }
C
for n in x y main; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $n.cpp /Fo$n.obj > cl.log 2>&1 < /dev/null; echo "cl $n exit $?"
done
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
printf '%s\n' /NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB /MAP:r.map /OUT:r.exe x.obj y.obj main.obj "${LIBS[@]}" > r.rsp
timeout -k 5 300 $RUN wine $LINK @r.rsp 2>&1 < /dev/null | head -c 200000 > r.log; echo "link exit ${PIPESTATUS[0]}"
python3 - <<'PY'
import re
m = {}
for line in open("r.map", encoding="cp932", errors="replace"):
    f = line.split()
    if len(f) >= 4 and re.fullmatch(r"[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}", f[0]):
        m.setdefault(f[1], f[2])
for n in (1, 2, 3, 4, 6, 8, 12, 16, 24, 32):
    fx, fy = m.get(f"?fx{n}@@YAHH@Z"), m.get(f"?fy{n}@@YAHH@Z")
    print(f"  f{n:<2d} {fx} {fy} {'FOLDED' if fx == fy else 'separate'}")
for a, b in (("gx", "gy"), ("hx", "hy"), ("kx", "ky"), ("tx", "ty")):
    va, vb = m.get(f"?{a}@@YAHH@Z") or m.get(f"?{a}@@YAXPAH@Z"), m.get(f"?{b}@@YAHH@Z") or m.get(f"?{b}@@YAXPAH@Z")
    print(f"  {a}/{b} {va} {vb} {'FOLDED' if va == vb else 'separate'}")
PY
python3 - <<'PY'
import sys
sys.path.insert(0, "/workspace/th123/tools")
import coff
o = coff.Object.parse(open("/workspace/th123/build/exp_r3/icf14/x.obj", "rb").read())
for i, s in sorted(o.sections.items()):
    if s.name == ".text":
        names = [x.name for x in o.symbols.values() if x.section == i and x.external and not x.label]
        print(f"  x.obj {i:3d} size {len(s.data):4d} nrel {len(s.relocations)} {names[:1]}")
PY
