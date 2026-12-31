#!/usr/bin/env bash
# Round 4: do RTM-compiled (14.00.50727.42) objects fold with SP1-compiled ones?
set -u
W=/workspace/th123/build/exp_r3/icf8; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > x.cpp <<'C'
#include <list>
#include <deque>
#include <string>
struct S { int a; int b; };
int fx(int v) { return v * 7 + 1; }
int sx(const S& s) { return s.a * 3 + s.b; }
void tx(std::list<unsigned>& l) { l.clear(); }
void ux(std::deque<S>& d) { d.clear(); }
std::string wx() { return "abc"; }
C
sed 's/fx/fy/; s/sx/sy/; s/tx/ty/; s/ux/uy/; s/wx/wy/' x.cpp > y.cpp
sed 's/fx/fz/; s/sx/sz/; s/tx/tz/; s/ux/uz/; s/wx/wz/' x.cpp > z.cpp
cat > main.cpp <<'C'
#include <cstdio>
#include <list>
#include <deque>
#include <string>
struct S { int a; int b; };
int fx(int), fy(int), fz(int), sx(const S&), sy(const S&), sz(const S&);
void tx(std::list<unsigned>&), ty(std::list<unsigned>&), tz(std::list<unsigned>&);
void ux(std::deque<S>&), uy(std::deque<S>&), uz(std::deque<S>&);
std::string wx(), wy(), wz();
int main() { S s = {1, 2}; std::list<unsigned> l; std::deque<S> d; tx(l); ty(l); tz(l); ux(d); uy(d); uz(d);
  printf("%d %d %d %d %d %d %s %s %s\n", fx(1), fy(1), fz(1), sx(s), sy(s), sz(s), wx().c_str(), wy().c_str(), wz().c_str()); return 0; }
C
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc x.cpp /Fox.obj > cl.log 2>&1 < /dev/null; echo "cl sp1 x exit $? $(grep -v '^x.cpp' cl.log | head -2)"
timeout -k 5 300 $RUN $MSC rtm /nologo /c /O2 /EHsc y.cpp /Foy.obj > cl.log 2>&1 < /dev/null; echo "cl rtm y exit $? $(grep -v '^y.cpp' cl.log | head -2)"
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc z.cpp /Foz.obj > cl.log 2>&1 < /dev/null; echo "cl sp1 z exit $?"
timeout -k 5 300 $RUN $MSC sp1 /nologo /c /O2 /EHsc main.cpp /Fomain.obj > cl.log 2>&1 < /dev/null; echo "cl sp1 main exit $?"
LIBS=('Z:\workspace\th123-dev\tools\msvc8-sp1-libs\libcpmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-sp1-kb971090\libcmt.lib' 'Z:\workspace\th123-dev\tools\msvc8-rtm\PlatformSDK\Lib\Kernel32.Lib')
COMMON=(/NOLOGO /SUBSYSTEM:CONSOLE /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /OPT:ICF /NODEFAULTLIB)
go() { # name, objects...
  local name=$1; shift
  printf '%s\n' "${COMMON[@]}" "/MAP:$name.map" "/OUT:$name.exe" "$@" "${LIBS[@]}" > "$name.rsp"
  timeout -k 5 300 $RUN wine $LINK "@$name.rsp" > "$name.log" 2>&1 < /dev/null; echo "$name [${*}] exit $? $(grep -v 'LNK4099\|ld.so' $name.log | tr -d '\r' | tr '\n' ' ' | head -c 200)"
  grep -E "\?[fstuw][xyz]@@|\?_Tidy@\?\$list@I|\?_Tidy@\?\$deque@US@@|\?clear@\?\$list@I|\?clear@\?\$deque@US@@|\?_Max@|\?size@\?\$deque@US" "$name.map" | sed -E 's/^[0-9a-f]+:[0-9a-f]+\s+//; s/ +f +/ /' | cut -c1-100 | sed "s/^/    /"
}
echo "== 1. SP1 x, RTM y, SP1 z"; go m1 x.obj y.obj z.obj main.obj
echo "== 2. RTM y first, SP1 x, z"; go m2 y.obj x.obj z.obj main.obj
