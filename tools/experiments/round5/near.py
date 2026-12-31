"""List address-book (config CSV) entries and candidate MAP symbols near an original VA: near.py <map> <va> [radius]"""
import csv
import sys
from pathlib import Path

sys.path.insert(0, "/workspace/th123/tools")
from layout_drift import read_addresses, read_map  # noqa: E402

map_path = Path(sys.argv[1])
va = int(sys.argv[2], 16)
radius = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x200
addresses, multi = read_addresses(sorted(Path("/workspace/th123/config").glob("*.csv")))
near = sorted((a, n) for n, a in addresses.items() if va - radius <= a < va + radius)
print("address book near %#x:" % va)
for a, n in near:
    print("  %08x  %s" % (a, n[:110]))
syms = read_map(map_path)
print("candidate MAP: providers of the same names")
prov = {}
for a, n in near:
    for lva, p in syms.get(n, []):
        prov.setdefault(p, []).append((lva, n))
for p, items in sorted(prov.items()):
    print("  %s: %d names, e.g. %s" % (p, len(items), ", ".join("%#x %s" % (lva, n[:50]) for lva, n in items[:3])))
