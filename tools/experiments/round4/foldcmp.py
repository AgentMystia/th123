"""For every ICF fold group in the candidate, count identical copies in the original."""
import re
import sys
from collections import defaultdict
from pathlib import Path

import capstone
import pefile

sys.path.insert(0, "/workspace/th123/tools")
from layout_drift import read_map  # noqa: E402

cand_path = Path(sys.argv[1])
orig_path = Path("/workspace/th123-original/th123.exe")
syms = read_map(Path(sys.argv[2]))
by_addr = defaultdict(list)
for name, vals in syms.items():
    for va, prov in vals:
        by_addr[va].append((name, prov))
addrs = sorted(by_addr)
raw = cand_path.read_bytes()
with pefile.PE(data=raw, fast_load=True) as pe:
    cbase = pe.OPTIONAL_HEADER.ImageBase
    sec = pe.sections[0]
    cdata = raw[sec.PointerToRawData:sec.PointerToRawData + sec.SizeOfRawData]
    cva0 = cbase + sec.VirtualAddress
oraw = orig_path.read_bytes()
with pefile.PE(data=oraw, fast_load=True) as pe:
    osec = pe.sections[0]
    odata = oraw[osec.PointerToRawData:osec.PointerToRawData + osec.SizeOfRawData]
    ova0 = pe.OPTIONAL_HEADER.ImageBase + osec.VirtualAddress
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True


def body(va: int) -> bytes:
    off = va - cva0
    i = addrs.index(va)
    end = addrs[i + 1] - cva0 if i + 1 < len(addrs) else off + 0x100
    b = cdata[off:end]
    # cut trailing int3 padding
    return b.rstrip(b"\xcc")


def mask_pattern(code: bytes):
    parts, pos = [], 0
    for ins in md.disasm(code, 0):
        if pos + ins.size > len(code):
            break
        rel = None
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_IMM and ins.mnemonic in ("call", "jmp") \
                    and ins.bytes[0] in (0xE8, 0xE9):
                rel = pos + 1
            if op.type == capstone.x86.X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0 \
                    and ins.mnemonic in ("call", "jmp"):
                rel = pos + ins.size - 4  # ff 15 disp32
        if rel is not None and rel + 4 <= len(code):
            parts.append(re.escape(code[pos:rel]))
            parts.append(b"....")
            pos = rel + 4
        else:
            parts.append(re.escape(code[pos:pos + ins.size]))
            pos += ins.size
    parts.append(re.escape(code[pos:]))
    return b"".join(parts)


groups = [(va, names) for va, names in by_addr.items() if len(names) > 1 and va >= cva0 and va < cva0 + len(cdata)]
extra_total = 0
rows = []
show_addresses = "--addresses" in sys.argv
for va, names in groups:
    code = body(va)
    if len(code) < 8:
        continue
    pat = mask_pattern(code)
    oc = len(re.findall(pat, odata, re.DOTALL))
    cc = len(re.findall(pat, cdata, re.DOTALL))
    providers = sorted({prov for _, prov in names})
    # true fold: names from different objects (or different names in one object)
    if oc > cc:
        extra_total += (oc - cc) * len(code)
        rows.append((va, len(code), len(names), oc, cc, names[0][0][:60], providers[:3]))
        if show_addresses:
            hits = [ova0 + m.start() for m in re.finditer(pat, odata, re.DOTALL)]
            print(f"  {va:#08x} {len(code):4d}B  original copies at: {' '.join(hex(h) for h in hits)}")
print(f"{len(groups)} fold addresses; {len(rows)} groups with more copies in the original; ~{extra_total:#x} bytes")
for va, size, n, oc, cc, name, provs in rows:
    print(f"  {va:#08x} {size:4d}B names {n:2d}  orig copies {oc:2d} cand {cc}  {name}  [{', '.join(provs)}]")
