#!/usr/bin/env bash
# Round 6: MSVC emission order inside one translation unit.  Which functions come first,
# when are template instantiations emitted, and what defers a function that uses them?
set -u
W=/workspace/th123/build/exp_r3/order1; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > v1.cpp <<'C'
#include <list>
#include <vector>
struct A { ~A(); int plainA(int v) { return v + 10; } };
inline int h1() { return 1; }
struct B { virtual ~B() {} int plainB(int v) { return v + 20; } };
int plain1(int v) { return v + 1; }
void withList(std::list<int>& l) { l.clear(); l.push_back(1); }
int plain2(int v) { return v + 2; }
void withVector(std::vector<int>& v) { v.clear(); v.push_back(1); }
int useH1() { return h1(); }
A::~A() {}
int usePlainA(A& a) { return a.plainA(1); }
int usePlainB(B& b) { return b.plainB(1); }
int useListTwice(std::list<int>& l) { l.clear(); return l.size(); }
C
sed -e 's/^int plain1(int v) { return v + 1; }$//' -e '/^int plain2/a int plain1(int v) { return v + 1; }' v1.cpp > v2.cpp
sed -e 's/^int useH1() { return h1(); }$//' v1.cpp > v3.cpp
for v in v1 v2 v3; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $v.cpp /Fo$v.obj > cl.log 2>&1 < /dev/null; echo "cl $v exit $? $(tr -d '\r' < cl.log | head -2)"
  python3 /workspace/th123/tools/experiments/round6/comdat_order.py $v.obj | sed -E 's/^\s+[0-9]+\s+([0-9]+)\s+[0-9]+ /\1 /' | cut -c1-110 | sed "s/^/    /"
done
