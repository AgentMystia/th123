"""Walk the original .text in address order and show which candidate object provides each
registered name.  origwalk.py <map> [--runs] [--from va] [--to va]"""
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, "/workspace/th123/tools")
from layout_drift import read_map  # noqa: E402

map_path = Path(sys.argv[1])
args = sys.argv[2:]
runs_only = "--runs" in args
lo = int(args[args.index("--from") + 1], 16) if "--from" in args else 0x401000
hi = int(args[args.index("--to") + 1], 16) if "--to" in args else 0x857000

by_addr = defaultdict(list)
for path in sorted(Path("/workspace/th123/config").glob("*.csv")) + \
        sorted(Path("/workspace/th123/config/metadata").glob("*.csv")):
    with path.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            raw = row.get("address") or ""
            try:
                address = int(raw, 16)
            except ValueError:
                continue
            name = row.get("symbol") or ""
            if name.startswith("local:"):
                name = name.split("!", 1)[1]
            if name and lo <= address < hi:
                by_addr[address].append(name)

syms = read_map(map_path)


def provider(name):
    values = syms.get(name)
    if not values:
        return "-"
    # the first MAP line of a folded group is the surviving copy
    return values[0][1]


rows = []
for va in sorted(by_addr):
    names = sorted(set(by_addr[va]))
    provs = sorted({provider(n) for n in names})
    rows.append((va, names, provs))

if runs_only:
    runs = []
    for va, names, provs in rows:
        key = tuple(provs)
        if runs and runs[-1][0] == key:
            runs[-1][2] = va
            runs[-1][3] += len(names)
        else:
            runs.append([key, va, va, len(names)])
    print(f"{len(rows)} addresses, {len(runs)} provider runs in [{lo:#x}, {hi:#x})")
    for key, start, end, count in runs:
        print(f"  {start:08x}-{end:08x}  {count:4d} names  {', '.join(key)[:120]}")
else:
    last = None
    for va, names, provs in rows:
        mark = "" if provs == last else "----"
        print(f"{mark:4s} {va:08x}  [{', '.join(provs)[:40]:40s}] {' ; '.join(n[:70] for n in names[:3])}")
        last = provs
