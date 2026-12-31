"""ESI-this scan at the addresses of a MAP's own function symbols: esi_scan_map.py <exe> <map>"""
import re
import sys
from collections import defaultdict
from pathlib import Path

import capstone
import pefile

exe, map_path = Path(sys.argv[1]), Path(sys.argv[2])
syms = {}
for line in map_path.read_text(encoding="cp932", errors="replace").splitlines():
    fields = line.split()
    if len(fields) >= 4 and re.fullmatch(r"[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}", fields[0]) \
            and re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2]) and fields[1].startswith("?"):
        syms.setdefault(int(fields[2], 16), fields[-1])
raw = exe.read_bytes()
with pefile.PE(data=raw, fast_load=True) as pe:
    base = pe.OPTIONAL_HEADER.ImageBase
    sec = pe.sections[0]
    lo, hi = base + sec.VirtualAddress, base + sec.VirtualAddress + sec.Misc_VirtualSize
    data = raw[sec.PointerToRawData:sec.PointerToRawData + sec.SizeOfRawData]
    off0 = sec.VirtualAddress
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
windows = defaultdict(lambda: [0, 0])
providers = defaultdict(lambda: [0, 0])
for va in sorted(syms):
    if not lo <= va < hi or va & 0xF:
        continue
    start = va - base - off0
    esi_this = False
    for ins in md.disasm(data[start:start + 64], va):
        ops = ins.operands
        reads_esi = any(o.type == capstone.x86.X86_OP_REG and o.reg == capstone.x86.X86_REG_ESI
                        for o in ops[1:]) or any(
            o.type == capstone.x86.X86_OP_MEM and o.mem.base == capstone.x86.X86_REG_ESI for o in ops)
        writes_esi = bool(ops) and ops[0].type == capstone.x86.X86_OP_REG \
            and ops[0].reg == capstone.x86.X86_REG_ESI
        if reads_esi:
            esi_this = True
            break
        if writes_esi or ins.mnemonic in ("ret", "jmp", "int3"):
            break
    windows[va >> 16][0 if esi_this else 1] += 1
    providers[syms[va]][0 if esi_this else 1] += 1
for window in sorted(windows):
    yes, no = windows[window]
    print(f"  {window << 16:08x}: {yes:4d} ESI-this / {no + yes:4d} functions  {'#' * min(80, yes)}")
print("providers with the most ESI-this functions:")
for provider, (yes, no) in sorted(providers.items(), key=lambda kv: -kv[1][0])[:12]:
    print(f"  {provider}: {yes} / {yes + no}")
