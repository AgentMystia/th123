"""Show the original address book and the candidate MAP side by side for a VA range."""
import csv
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, "/workspace/th123/tools")
from layout_drift import read_map  # noqa: E402

root = Path("/workspace/th123")
low, high = int(sys.argv[1], 16), int(sys.argv[2], 16)
map_symbols = read_map(Path(sys.argv[3]))
rows = []
for path in sorted((root / "config").glob("*.csv")) + sorted((root / "config/metadata").glob("*.csv")):
    with path.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            try:
                address = int(row["address"], 16)
            except (KeyError, TypeError, ValueError):
                continue
            if low <= address < high and row.get("size"):
                rows.append((address, int(row["size"]), row["kind"], row["symbol"]))
rows.sort()
print(f"== original address book [{low:#x}, {high:#x})")
for address, size, kind, symbol in rows:
    linked = map_symbols.get(symbol, [])
    where = " ".join(f"{va:#x}:{prov}" for va, prov in linked) or "-"
    print(f"  {address:#08x} {size:4d} {kind:15s} {symbol[:70]:70s} | {where}")
print(f"== candidate MAP [{low:#x}, {high:#x})")
by_address = defaultdict(list)
for name, values in map_symbols.items():
    for va, provider in values:
        by_address[va].append((name, provider))
for va in sorted(by_address):
    if low <= va < high:
        for name, provider in by_address[va]:
            print(f"  {va:#08x} {name[:70]:70s} {provider}")
