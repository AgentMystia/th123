"""Are the original's unfolded copies of a candidate fold group really identical?

fold_bytes.py <candidate map> [--all]: for every candidate fold group whose names sit at
several original addresses, compare the original copies byte for byte and, for relative
calls and absolute references that differ, compare the referenced targets one level deep.
Groups come out as IDENTICAL (bytes and every target equal), CHAIN (bytes equal, targets
differ but those targets are themselves byte-identical) or CODE (different bytes).
"""
import csv
import sys
from collections import Counter, defaultdict
from pathlib import Path
from struct import unpack_from

import capstone
import pefile

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
from layout_drift import read_map  # noqa: E402
from project import read_original  # noqa: E402


class Image:
    def __init__(self, data: bytes):
        self.data = data
        self.pe = pefile.PE(data=data, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def offset(self, va):
        return self.pe.get_offset_from_rva(va - self.base)

    def read(self, va, size):
        o = self.offset(va)
        return self.data[o:o + size]

    def targets(self, va, size):
        """Absolute references and relative call/jump targets inside [va, va+size)."""
        found = []
        for ins in self.md.disasm(self.read(va, size), va):
            for pos in range(ins.size - 3):
                v, = unpack_from("<I", ins.bytes, pos)
                if 0x400000 <= v < 0x8b0000 and pos + 4 <= ins.size:
                    found.append((ins.address, v, "abs"))
            if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
                found.append((ins.address, int(ins.op_str, 16), "rel"))
        return found


def classify(image, a, b, size, depth=0):
    da, db = image.read(a, size), image.read(b, size)
    if da == db:
        return "IDENTICAL"
    ta, tb = image.targets(a, size), image.targets(b, size)
    sa = {x[0] for x in ta}
    if {x[0] for x in tb} != sa or len(ta) != len(tb):
        return "CODE"
    # zero the target fields and compare the remaining bytes
    ba, bb = bytearray(da), bytearray(db)
    for (ia, va, kind), (ib, vb, _) in zip(ta, tb):
        pos = ia - a
        sizef = 4 if kind == "abs" else (4 if "e8" in da[pos:pos + 1] or "e9" in da[pos:pos + 1] else 1)
        if kind == "rel" and da[pos] not in (0xE8, 0xE9):
            sizef = 0  # short jump: compare the opcode target below
            if va != vb:
                return "CODE"
            continue
        ba[pos + 1 if kind == "rel" else pos:pos + 1 + sizef] = b"\0" * sizef if kind == "rel" else b"\0" * sizef
        bb[pos + 1 if kind == "rel" else pos:pos + 1 + sizef] = b"\0" * sizef
    if ba != bb:
        return "CODE"
    if all(va == vb for (_, va, _), (_, vb, _) in zip(ta, tb)):
        return "IDENTICAL"
    if depth >= 2:
        return "CHAIN?"
    for (_, va, _), (_, vb, _) in zip(ta, tb):
        if va == vb:
            continue
        # the targets may be folded aliases of the same code: compare 64 bytes around
        if image.read(va, 32) != image.read(vb, 32):
            return "CODE"
    return "CHAIN"


def main():
    show_all = "--all" in sys.argv
    syms = read_map(Path(sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith("--") else ROOT / "build/sp1/candidate/th123.map"))
    book = defaultdict(set)
    sizes = {}
    for path in sorted((ROOT / "config").glob("*.csv")) + sorted((ROOT / "config/metadata").glob("*.csv")):
        with path.open(encoding="utf-8", newline="") as stream:
            for row in csv.DictReader(stream):
                try:
                    address = int(row.get("address") or "", 16)
                except ValueError:
                    continue
                name = row.get("symbol") or ""
                if name and 0x401000 <= address < 0x857000:
                    book[name].add(address)
                    if row.get("size"):
                        sizes[name] = int(row["size"])
    groups = defaultdict(list)
    for name, values in syms.items():
        if len(values) == 1:
            groups[values[0][0]].append(name)
    image = Image(read_original())
    kinds = Counter()
    rows = []
    for va, names in sorted(groups.items()):
        if len(names) < 2:
            continue
        copies = defaultdict(list)
        for name in names:
            for address in book.get(name, ()):
                copies[address].append(name)
        if len(copies) <= 1:
            continue
        addresses = sorted(copies)
        verdicts = Counter()
        size = Counter()
        for i, a in enumerate(addresses):
            for b in addresses[i + 1:]:
                sa, sb = max(sizes.get(n, 0) for n in copies[a]), max(sizes.get(n, 0) for n in copies[b])
                if not sa or not sb:
                    verdicts["NOSIZE"] += 1
                    continue
                if sa != sb:
                    verdicts["SIZE"] += 1
                    continue
                verdicts[classify(image, a, b, sa)] += 1
                size[sa] += 1
        kind = "IDENTICAL" if set(verdicts) <= {"IDENTICAL"} else ("CODE" if set(verdicts) <= {"CODE", "SIZE"} else "+".join(sorted(verdicts)))
        kinds[kind] += 1
        rows.append((va, kind, size.most_common(1)[0][0] if size else 0, copies))
    print(f"{len(rows)} candidate fold groups with several original copies: {dict(kinds)}")
    for va, kind, size, copies in rows:
        if kind != "CODE" or show_all:
            print(f"  cand {va:08x} {kind:12s} {size:4d} B: " + " ; ".join(f"{a:08x} {n[0][:60]}" + (f" (+{len(n) - 1})" if len(n) > 1 else "") for a, n in sorted(copies.items())))


if __name__ == "__main__":
    main()
