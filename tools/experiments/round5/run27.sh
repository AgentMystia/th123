#!/usr/bin/env bash
# Round 5: does /Gy- at /O2 still produce function COMDATs?  What do the objects look like?
set -u
W=/workspace/th123/build/exp_r3/icf9; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
export WINEPREFIX=$T/wineprefix WINEARCH=win32
cat > x.cpp <<'C'
#include <list>
#include <string>
int f1(int v) { return v * 7 + 1; }
int f2(int v) { return v * 5 + 2; }
void g(std::list<int>& l) { l.clear(); }
std::string h() { return "abc"; }
C
for flags in "/O2 /Gy-" "/O2 /Gy" "/O2 /GL" "/O1 /Gy-" "/O2 /Gy- /Z7"; do
  name=$(echo "$flags" | tr -d '/ ' )
  timeout -k 5 300 $RUN $MSC sp1 /nologo /c /EHsc $flags x.cpp /Fox$name.obj > cl.log 2>&1 < /dev/null; echo "cl [$flags] exit $?"
  python3 /workspace/th123/tools/experiments/round5/coffsec.py x$name.obj
done
echo "== candidate objects"
python3 /workspace/th123/tools/experiments/round5/coffsec.py /workspace/th123/build/sp1/io/string_ops.obj /workspace/th123/build/sp1/graphics/renderer.obj
