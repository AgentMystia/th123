#!/usr/bin/env bash
# Round 6: compare the LTCG-generated native COMDAT of _Tidy@list<int> with the
# ordinary /O2 one: flags, selection, size, relocations and associated sections.
set -u
W=/workspace/th123/build/exp_r3/icf13; mkdir -p $W; cd $W
T=/workspace/th123-dev
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
printf '%s\n' /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /OPT:NOREF /OPT:NOICF /NODEFAULTLIB /DLL /NOENTRY /FORCE:UNRESOLVED /LTCG \
  /LTCGOUT:x_native.obj /OUT:x_ltcgout.dll xg.obj > ltcgout.rsp
timeout -k 5 300 $T/run-wine-qemu.sh wine $LINK @ltcgout.rsp > ltcgout.log 2>&1 < /dev/null; echo "link exit $? $(tr -d '\r' < ltcgout.log | head -3)"
python3 - <<'PY'
import sys
sys.path.insert(0, "/workspace/th123/tools")
import coff
for path in ("x.obj", "x_native.obj"):
    o = coff.Object.parse(open(path, "rb").read())
    print("==", path)
    for i, s in sorted(o.sections.items()):
        names = [x.name for x in o.symbols.values() if x.section == i and not x.static and not x.label]
        if any(n.startswith(("?_Tidy@?$list@HV", "??1?$list@HV", "?sort@?$list@HV")) for n in names) or s.name == ".debug$F" and s.associated:
            parent = o.sections.get(s.associated)
            if s.name == ".debug$F" and not (parent and any(x.name.startswith("?_Tidy@?$list@HV") for x in o.symbols.values() if x.section == s.associated and not x.static)):
                continue
            print(f"  {i:3d} {s.name:9s} size {len(s.data):4d} flags {s.flags:#010x} sel {s.selection} assoc {s.associated} "
                  f"data {s.data[:24].hex()}")
            for r in s.relocations:
                print(f"        +{r.offset:#x} {r.target.name} kind {r.kind:#x} section {r.target.section}")
            for x in o.symbols.values():
                if x.section == i:
                    print(f"        sym {x.name} off {x.offset:#x} func {x.is_function} ext {x.external} static {x.static} label {x.label}")
PY
