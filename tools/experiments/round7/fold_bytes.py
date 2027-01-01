"""Compare original copies merged in a candidate MAP, and count the reverse splits.

IDENTICAL means raw bytes and resolved destinations match. RELATIVE means only relative operands differ
and they resolve to the same destinations. TARGET denotes different destinations
with otherwise matching encodings. CHAIN additionally requires known, complete,
byte-identical target bodies. These are diagnostic categories, not match results.
"""
import argparse
import csv
import sys
from collections import Counter, defaultdict
from pathlib import Path

import capstone
import pefile

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
from layout_drift import read_map  # noqa: E402
from project import read_original  # noqa: E402


class Image:
    def __init__(self, data, lengths):
        self.data = data
        self.pe = pefile.PE(data=data, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.limit = self.base + self.pe.OPTIONAL_HEADER.SizeOfImage
        self.lengths = lengths
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True

    def read(self, va, size):
        start = self.pe.get_offset_from_rva(va - self.base)
        data = self.data[start:start + size]
        if len(data) != size:
            raise ValueError(f"truncated body at {va:#x}")
        return data


def fields(image, va, data):
    """Return only encoded operand spans. Offsets are relative to the body."""
    found = {}
    end = 0
    for ins in image.md.disasm(data, va):
        pos = ins.address - va
        end = pos + ins.size
        if ins.group(capstone.CS_GRP_BRANCH_RELATIVE) and ins.imm_size:
            target = ins.operands[-1].imm & 0xffffffff
            found[pos + ins.imm_offset, ins.imm_size, "rel"] = target
        elif ins.imm_size == 4:
            # A pointer-sized immediate can also be a constant. Treat a change
            # as a potential different target, never a matching relative call.
            value = int.from_bytes(ins.bytes[ins.imm_offset:ins.imm_offset + 4], "little")
            if image.base <= value < image.limit:
                found[pos + ins.imm_offset, 4, "imm"] = value
        if ins.disp_size == 4:
            value = ins.disp & 0xffffffff
            if image.base <= value < image.limit:
                found[pos + ins.disp_offset, 4, "disp"] = value
    return found if end == len(data) else None


def classify(image, a, b, size):
    da, db = image.read(a, size), image.read(b, size)
    # Equal displacements at different VAs can point to unrelated functions.
    left, right = fields(image, a, da), fields(image, b, db)
    if left is None or right is None:
        return "UNDECODED"
    if left.keys() != right.keys():
        return "CODE"
    different = []
    end = 0
    for key in sorted(left):
        pos, width, kind = key
        if pos < end or pos + width > size or da[end:pos] != db[end:pos]:
            return "CODE"
        end = pos + width
        x, y = left[key], right[key]
        # Branches within the two copies may refer to the same local offset.
        if x != y and not (kind == "rel" and 0 <= x - a == y - b < size):
            different.append((x, y))
    if da[end:] != db[end:]:
        return "CODE"
    if not different:
        return "IDENTICAL" if da == db else "RELATIVE"
    for x, y in different:
        length = image.lengths.get(x)
        if not length or length != image.lengths.get(y) or image.read(x, length) != image.read(y, length):
            return "TARGET"
    return "CHAIN"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", nargs="?", type=Path, default=ROOT / "build/sp1/candidate/th123.map")
    parser.add_argument("--all", action="store_true")
    args = parser.parse_args()
    syms = read_map(args.map)
    book = defaultdict(set)
    sizes = defaultdict(set)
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
                        sizes[address].add(int(row["size"]))
    lengths = {a: next(iter(s)) for a, s in sizes.items() if len(s) == 1}
    groups = defaultdict(list)
    linked = defaultdict(set)
    for name, values in syms.items():
        if len(values) == 1 and len(book.get(name, ())) == 1:
            address, = book[name]
            groups[values[0][0]].append(name)
            linked[address].add(values[0][0])
    image = Image(read_original(), lengths)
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
                sa, sb = lengths.get(a), lengths.get(b)
                if not sa or not sb:
                    verdicts["NOSIZE"] += 1
                    continue
                if sa != sb:
                    verdicts["SIZE"] += 1
                    continue
                verdicts[classify(image, a, b, sa)] += 1
                size[sa] += 1
        kind = "+".join(sorted(verdicts))
        kinds[kind] += 1
        rows.append((va, kind, size.most_common(1)[0][0] if size else 0, copies))
    print(f"{len(rows)} candidate fold groups with several original copies: {dict(kinds)}")
    splits = {a: locs for a, locs in linked.items() if len(locs) > 1}
    print(f"{len(splits)} original addresses split across candidate locations")
    if args.all:
        for a, locs in sorted(splits.items()):
            print(f"  split {a:08x} -> " + " ".join(f"{v:08x}" for v in sorted(locs)))
    for va, kind, size, copies in rows:
        if kind not in ("CODE", "SIZE") or args.all:
            print(f"  cand {va:08x} {kind:12s} {size:4d} B: " + " ; ".join(f"{a:08x} {n[0][:60]}" + (f" (+{len(n) - 1})" if len(n) > 1 else "") for a, n in sorted(copies.items())))


if __name__ == "__main__":
    main()
