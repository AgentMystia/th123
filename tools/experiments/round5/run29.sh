#!/usr/bin/env bash
# Round 5: do LTCG-generated native COMDATs include trailing int3 padding in SizeOfRawData?
set -u
W=/workspace/th123/build/exp_r3/ltcgorder; cd $W
T=/workspace/th123-dev
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
printf '%s\n' /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /OPT:NOREF /OPT:NOICF /NODEFAULTLIB /DLL /NOENTRY /FORCE:UNRESOLVED /LTCG \
  /LTCGOUT:string_ops_native.obj /MAP:string_ops_ltcgout.map /OUT:string_ops_ltcgout.dll string_ops_g.obj > ltcgout.rsp
timeout -k 5 600 $RUN wine $LINK @ltcgout.rsp > ltcgout.log 2>&1 < /dev/null; echo "link exit $? $(tr -d '\r' < ltcgout.log | head -3)"
python3 - <<'PY'
from pathlib import Path
import struct
raw = Path('/workspace/th123/build/exp_r3/ltcgorder/string_ops_native.obj').read_bytes()
machine, count, _, symptr, nsyms, optsize, _ = struct.unpack_from('<HHIIIHH', raw, 0)
opt = 40 + optsize
print('sections', count, 'symbols', nsyms)
padded = exact = other = 0
for i in range(count):
    name, vsize, va, size, ptr, relptr, _, _, nrel, flags = struct.unpack_from('<8sIIIIIIHHI', raw, 20 + i * opt)
    name = name.rstrip(b'\0').decode()
    if name != '.text' or not (flags & 0x1000):
        continue
    data = raw[ptr:ptr + size]
    tail = len(data) - len(data.rstrip(b'\xcc'))
    if tail == 0:
        exact += 1
    elif tail < 16 and data[-tail:] == b'\xcc' * tail:
        padded += 1
        print(f'  padded COMDAT size {size:#x} trailing int3 {tail}')
    else:
        other += 1
print('text COMDATs: exact', exact, 'padded', padded, 'other', other)
PY
