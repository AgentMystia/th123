"""Count copies of a code pattern in an image, ignoring rel32 displacements."""
import re
import sys
from pathlib import Path

import capstone
import pefile


def pattern_from(path: Path, va: int, size: int):
    raw = Path(path).read_bytes()
    with pefile.PE(data=raw, fast_load=True) as pe:
        off = pe.get_offset_from_rva(va - pe.OPTIONAL_HEADER.ImageBase)
    code = raw[off:off + size]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    parts = []
    pos = 0
    for ins in md.disasm(code, va):
        rel = None
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_IMM and ins.mnemonic in ("call", "jmp") and \
                    ins.bytes[0] in (0xE8, 0xE9):
                rel = pos + 1
        if rel is not None and rel + 4 <= size:
            parts.append(re.escape(code[pos:rel]))
            parts.append(b"....")
            pos = rel + 4
        else:
            parts.append(re.escape(code[pos:pos + ins.size]))
            pos += ins.size
    parts.append(re.escape(code[pos:]))
    return b"".join(parts)


def find(path: Path, regex: bytes, base: int, section: str):
    raw = Path(path).read_bytes()
    with pefile.PE(data=raw, fast_load=True) as pe:
        for s in pe.sections:
            if s.Name.rstrip(b"\0").decode() == section:
                start, size = s.PointerToRawData, s.SizeOfRawData
                va0 = base + s.VirtualAddress
    data = raw[start:start + size]
    return [va0 + m.start() for m in re.finditer(regex, data, re.DOTALL)]


orig = Path("/workspace/th123-original/th123.exe")
cand = Path(sys.argv[1])
for va, size, label in [(0x402420, 72, "list::_Tidy"), (0x404850, 40, "_Xran head"), (0x4021C0, 5, "deque dtor jmp"),
                        (0x402470, 102, "deque::_Tidy"), (0x4021D0, 38, "vector dtor")]:
    regex = pattern_from(orig, va, size)
    o = find(orig, regex, 0x400000, ".text")
    c = find(cand, regex, 0x400000, ".text")
    print(f"{label:16s} original {len(o):3d} copies: {' '.join(hex(a) for a in o[:40])}")
    print(f"{'':16s} candidate {len(c):3d} copies: {' '.join(hex(a) for a in c[:40])}")
