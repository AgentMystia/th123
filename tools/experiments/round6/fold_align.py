"""Where does the original keep several copies of a function the candidate folds?

fold_align.py <candidate map> : for every candidate fold group, list the original
addresses of its names and the alignment of each copy.  Invisible /OPT:ICF fields
would show as a consistent alignment or spacing pattern among the unfolded copies.
"""
import csv
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
from layout_drift import read_map  # noqa: E402


def main():
    syms = read_map(Path(sys.argv[1]))
    book = defaultdict(set)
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
                        book["size:" + name].add(int(row["size"], 16))
    groups = defaultdict(list)
    for name, values in syms.items():
        if len(values) == 1:
            groups[values[0][0]].append(name)
    multi = {va: names for va, names in groups.items() if len(names) > 1}
    print(f"{len(multi)} candidate fold groups")
    histogram = Counter()
    rows = []
    for va, names in multi.items():
        copies = defaultdict(list)
        for name in names:
            for address in book.get(name, ()):
                copies[address].append(name)
        if len(copies) <= 1:
            continue
        histogram[len(copies)] += 1
        rows.append((va, copies))
    print("original copies per group:", dict(sorted(histogram.items())))
    align32 = align16 = 0
    for va, copies in rows:
        for address in copies:
            if address % 32 == 0:
                align32 += 1
            elif address % 16 == 0:
                align16 += 1
    print(f"unfolded copy addresses: {align32} at 32-byte boundaries, {align16} at 16 only")
    for va, copies in sorted(rows)[:40]:
        print(f"  cand {va:08x}: " + " ; ".join(f"{a:08x}({a % 32:02d}) {n[0][:50]}" for a, n in sorted(copies.items())))


if __name__ == "__main__":
    main()
