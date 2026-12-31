"""Disassemble a range of an image: dis.py <exe> <va> <size> [va size ...] (capstone, via ./ci)."""
import sys
from pathlib import Path

import capstone
import pefile

exe = Path(sys.argv[1])
raw = exe.read_bytes()
with pefile.PE(data=raw, fast_load=True) as pe:
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    args = sys.argv[2:]
    for va, size in zip(args[::2], args[1::2]):
        va, size = int(va, 16), int(size, 16)
        off = pe.get_offset_from_rva(va - base)
        print(f"== {exe.name} {va:#x} ({size:#x})")
        for ins in md.disasm(raw[off:off + size], va):
            print(f"   {ins.address:08x}  {ins.bytes.hex():24s} {ins.mnemonic} {ins.op_str}")
