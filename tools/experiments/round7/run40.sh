#!/usr/bin/env bash
# Round 7: what defers a function in VC8's emission order?  Virtual functions and
# their vtables, member functions defined later in the file, template closures.
set -u
W=/workspace/th123/build/exp_r7/order; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > v1.cpp <<'C'
#include <vector>
struct Base { virtual ~Base() {} };
struct D : Base {
    D();
    virtual void f();
    void later();
    virtual void g();
};
void plainFirst() {}
void D::f() {}
D::D() {}
void usesTemplate() { std::vector<int> v; v.push_back(1); }
void D::later() {}
void callsLater(D& d) { d.later(); }
D g_d;
void plainLast() {}
C
# v2: `later` defined before its caller.
sed -e '/^void callsLater/a void D::later() {}' -e '0,/^void D::later() {}/s///' v1.cpp | sed '/^$/N;/^\n$/D' > v2.cpp
# v3: no global object of D.
sed -e '/^D g_d;$/d' v1.cpp > v3.cpp
# v4: no template user.
sed -e '/^void usesTemplate() { std::vector<int> v; v.push_back(1); }$/d' v1.cpp > v4.cpp
# v5: `plainFirst` after the ctor; ctor first of all.
sed -e '/^void plainFirst() {}$/d' -e '/^D::D() {}$/a void plainFirst() {}' v1.cpp > v5.cpp
for v in v1 v2 v3 v4 v5; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $v.cpp /Fo$v.obj > cl.log 2>&1 < /dev/null; echo "cl $v exit $? $(tr -d '\r' < cl.log | head -2)"
  python3 /workspace/th123/tools/experiments/round6/comdat_order.py $v.obj | sed -E 's/^\s+[0-9]+\s+([0-9]+)\s+[0-9]+ /\1 /' | cut -c1-100 | sed "s/^/    /"
done
