"""Mark original functions that receive `this` in ESI (LTCG private convention).

esi_scan.py <exe> [--runs] : walks the address book in address order, disassembles the first
instructions of every registered function and reports those that read ESI before writing it.
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import capstone
import pefile

exe = Path(sys.argv[1])
runs_only = "--runs" in sys.argv
by_addr = defaultdict(list)
for path in sorted(Path("/workspace/th123/config").glob("*.csv")) + \
        sorted(Path("/workspace/th123/config/metadata").glob("*.csv")):
    with path.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            try:
                address = int(row.get("address") or "", 16)
            except ValueError:
                continue
            name = row.get("symbol") or ""
            if name:
                by_addr[address].append(name)
raw = exe.read_bytes()
with pefile.PE(data=raw, fast_load=True) as pe:
    base = pe.OPTIONAL_HEADER.ImageBase
    sec = pe.sections[0]
    lo, hi = base + sec.VirtualAddress, base + sec.VirtualAddress + sec.Misc_VirtualSize
    data = raw[sec.PointerToRawData:sec.PointerToRawData + sec.SizeOfRawData]
    off0 = sec.VirtualAddress
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
flags = []
for va in sorted(by_addr):
    if not lo <= va < hi:
        continue
    start = va - base - off0
    code = data[start:start + 64]
    esi_this = False
    for ins in md.disasm(code, va):
        ops = ins.operands
        reads_esi = any(o.type == capstone.x86.X86_OP_REG and o.reg == capstone.x86.X86_REG_ESI
                        for o in ops[1:]) or any(
            o.type == capstone.x86.X86_OP_MEM and o.mem.base == capstone.x86.X86_REG_ESI for o in ops)
        writes_esi = bool(ops) and ops[0].type == capstone.x86.X86_OP_REG \
            and ops[0].reg == capstone.x86.X86_REG_ESI
        if reads_esi:
            esi_this = True
            break
        if writes_esi:
            break
        if ins.mnemonic in ("ret", "jmp", "int3"):
            break
    flags.append((va, esi_this, by_addr[va][0]))
flagged = [f for f in flags if f[1]]
print(f"{len(flags)} registered functions in .text, {len(flagged)} read ESI first "
      f"({100 * len(flagged) / max(1, len(flags)):.1f}%)")
if runs_only:
    windows = defaultdict(lambda: [0, 0])
    for va, flag, _ in flags:
        windows[va >> 16][0 if flag else 1] += 1
    for window in sorted(windows):
        yes, no = windows[window]
        print(f"  {window << 16:08x}: {yes:4d} ESI-this / {no + yes:4d} functions  {'#' * yes}")
else:
    for va, flag, name in flagged:
        print(f"  {va:08x} {name[:100]}")
