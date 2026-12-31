"""How much identical code does an image carry at 16-aligned starts? (ICF on/off probe)"""
import hashlib
import re
import sys
from collections import defaultdict
from pathlib import Path

import pefile


def functions(path: Path):
    raw = path.read_bytes()
    with pefile.PE(data=raw, fast_load=True) as pe:
        s = pe.sections[0]
        start, size = s.PointerToRawData, min(s.SizeOfRawData, s.Misc_VirtualSize)
        va0 = pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress
    data = raw[start:start + size]
    out = []
    # A function start is a 16-aligned position whose 16 preceding bytes are
    # all int3 padding or that begin the section; stop a body at the next start.
    starts = [i for i in range(0, len(data) - 16, 16)
              if i == 0 or data[i - 16:i] == b"\xcc" * 16 or data[i - 1] == 0xCC]
    for a, b in zip(starts, starts[1:] + [len(data)]):
        body = data[a:b]
        out.append((va0 + a, body))
    return out


def masked(body: bytes) -> bytes:
    # blank every 4 bytes following E8/E9 (rel32) at any position
    b = bytearray(body)
    for m in re.finditer(rb"[\xe8\xe9]", bytes(b[:-4])):
        i = m.start()
        b[i + 1:i + 5] = b"\0" * 4
    return bytes(b)


for path in sys.argv[1:]:
    funcs = functions(Path(path))
    groups = defaultdict(list)
    for va, body in funcs:
        body = body.rstrip(b"\xcc")
        if len(body) >= 16:
            groups[hashlib.sha256(masked(body)).digest()].append((va, len(body)))
    dups = {k: v for k, v in groups.items() if len(v) > 1}
    extra = sum(len(body) * (len(v) - 1) for k, v in dups.items() for body in [bytes(16)] if False)
    total_extra = 0
    for v in dups.values():
        total_extra += v[0][1] * (len(v) - 1)
    print(f"{path}: {len(funcs)} 16-aligned blocks, {sum(len(v) for v in groups.values())} >=16B, "
          f"{len(dups)} duplicate groups with {sum(len(v) for v in dups.values())} copies, ~{total_extra:#x} duplicate bytes")
    big = sorted(dups.items(), key=lambda kv: -len(kv[1]))[:12]
    for k, v in big:
        print(f"   x{len(v)} size {v[0][1]:4d}: {' '.join(hex(a) for a, _ in v[:10])}{' ...' if len(v) > 10 else ''}")
