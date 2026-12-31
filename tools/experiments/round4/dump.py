"""Disassemble original and candidate ranges side by side (capstone, via ./ci)."""
import sys
from pathlib import Path

import capstone
import pefile


def disasm(path: Path, va: int, size: int) -> list[str]:
    raw = Path(path).read_bytes()
    with pefile.PE(data=raw, fast_load=True) as pe:
        off = pe.get_offset_from_rva(va - pe.OPTIONAL_HEADER.ImageBase)
    code = raw[off:off + size]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    return [f"{i.address:08x}  {i.bytes.hex():20s} {i.mnemonic} {i.op_str}" for i in md.disasm(code, va)]


orig = "/workspace/th123-original/th123.exe"
cand = sys.argv[1]
for va, size in [(0x402420, 72), (0x72DB10, 72), (0x404850, 40), (0x6335C0, 40), (0x40C660, 40), (0x4021B0, 16)]:
    print(f"== original {va:#x} ({size})")
    for line in disasm(orig, va, size):
        print("  " + line)
if len(sys.argv) > 2:
    for va, size in [(int(sys.argv[2], 16), int(sys.argv[3], 16))]:
        print(f"== candidate {va:#x} ({size})")
        for line in disasm(cand, va, size):
            print("  " + line)
