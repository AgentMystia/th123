"""Disassemble selected MAP symbols of an image (capstone), for small experiments."""
import re
import sys
from pathlib import Path

import capstone
import pefile

exe, map_path = Path(sys.argv[1]), Path(sys.argv[2])
pattern = re.compile(sys.argv[3])
symbols = {}
for line in map_path.read_text(encoding="cp932", errors="replace").splitlines():
    fields = line.split()
    if (len(fields) >= 4 and re.fullmatch(r"[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}", fields[0])
            and re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2])):
        symbols.setdefault(int(fields[2], 16), []).append((fields[1], fields[-1]))
raw = exe.read_bytes()
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
with pefile.PE(data=raw, fast_load=True) as pe:
    addrs = sorted(a for a in symbols if any(pattern.search(n) for n, _ in symbols[a]))
    for i, va in enumerate(addrs):
        off = pe.get_offset_from_rva(va - pe.OPTIONAL_HEADER.ImageBase)
        end = addrs[i + 1] if i + 1 < len(addrs) else va + 0x60
        print(f"== {va:#x} " + "; ".join(f"{n} [{p}]" for n, p in symbols[va]))
        code = raw[off:off + min(end - va, 0x120)]
        for ins in md.disasm(code, va):
            print(f"   {ins.address:08x}  {ins.bytes.hex():20s} {ins.mnemonic} {ins.op_str}")
