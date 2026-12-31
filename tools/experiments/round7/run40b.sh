#!/usr/bin/env bash
# Round 7 (continued): why is a polymorphic constructor emitted late?  Define every
# virtual, add a second derived class, and compare.
set -u
W=/workspace/th123/build/exp_r7/order; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > w1.cpp <<'C'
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
void D::g() {}
void usesTemplate() { std::vector<int> v; v.push_back(1); }
void D::later() {}
void callsLater(D& d) { d.later(); }
void plainLast() {}
C
# w2: D has no virtual functions of its own except the inherited destructor.
sed -e '/virtual void f();/d' -e '/virtual void g();/d' -e '/^void D::f() {}$/d' -e '/^void D::g() {}$/d' w1.cpp > w2.cpp
# w3: plain non-virtual class with a constructor that initialises a member.
cat > w3.cpp <<'C'
#include <vector>
struct P { P(); int value; int other; };
void plainFirst() {}
P::P() : value(1), other(2) {}
void usesTemplate() { std::vector<int> v; v.push_back(1); }
void plainLast() {}
C
# w4: two polymorphic classes, ctor of the first, then a template user, then ctor of the second.
cat > w4.cpp <<'C'
#include <vector>
struct B1 { virtual ~B1() {} };
struct B2 { virtual ~B2() {} };
struct E1 : B1 { E1(); virtual void f1(); };
struct E2 : B2 { E2(); virtual void f2(); };
void plainFirst() {}
void E1::f1() {}
E1::E1() {}
void usesTemplate() { std::vector<int> v; v.push_back(1); }
void E2::f2() {}
E2::E2() {}
void plainLast() {}
C
for v in w1 w2 w3 w4; do
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc /Gy $v.cpp /Fo$v.obj > cl.log 2>&1 < /dev/null; echo "cl $v exit $? $(tr -d '\r' < cl.log | head -2)"
  python3 /workspace/th123/tools/experiments/round6/comdat_order.py $v.obj | sed -E 's/^\s+[0-9]+\s+([0-9]+)\s+[0-9]+ /\1 /' | cut -c1-100 | grep -v "std@@\|bad_alloc\|??2@\|unwindfunclet\|ehhandler" | sed "s/^/    /"
done
