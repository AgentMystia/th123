"""Locate where a linked MAP drifts away from the recorded original addresses.

The report reads the candidate's own MAP, joins every name with the address
book and lists the points where the difference between the original VA and the
linked VA changes.  Aliases that share a linked address (ICF folds) and names
that never reach the image are reported separately, because both distort a
naive per-symbol difference.
"""

import argparse
import csv
import json
import re
import sys
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path

MAP_ADDRESS = re.compile(r"([0-9A-Fa-f]{4}):([0-9A-Fa-f]{8})$")


@dataclass(frozen=True)
class Placement:
    name: str
    target: int
    linked: int
    provider: str

    @property
    def delta(self) -> int:
        return self.linked - self.target


def read_map(path: Path) -> dict[str, list[tuple[int, str]]]:
    """Return every public and static MAP name with its linked VAs and providers."""
    symbols: dict[str, list[tuple[int, str]]] = defaultdict(list)
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if len(fields) < 4 or fields[0] == "Address":
            continue
        match = MAP_ADDRESS.fullmatch(fields[0])
        if not match or not re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2]):
            continue
        symbols[fields[1]].append((int(fields[2], 16), fields[-1]))
    return dict(symbols)


def read_addresses(paths: list[Path]) -> tuple[dict[str, int], dict[str, list[int]]]:
    """Return unique original addresses and the names that have several of them."""
    seen: dict[str, set[int]] = defaultdict(set)
    for path in paths:
        with path.open(encoding="utf-8", newline="") as stream:
            for row in csv.DictReader(stream):
                raw = row.get("address")
                if not raw:
                    continue
                try:
                    address = int(raw, 16)
                except ValueError:
                    continue
                name = row.get("symbol") or ""
                if name.startswith("local:"):
                    name = name.split("!", 1)[1]
                if name:
                    seen[name].add(address)
    unique = {name: min(values) for name, values in seen.items() if len(values) == 1}
    return unique, {name: sorted(values) for name, values in seen.items() if len(values) > 1}


def collect(map_symbols: dict[str, list[tuple[int, str]]], addresses: dict[str, int],
            low: int, high: int) -> tuple[list[Placement], dict[int, list[str]], list[str]]:
    """Join both sides, keeping only names that are unique on each side."""
    linked_addresses: dict[int, list[str]] = defaultdict(list)
    for name, values in map_symbols.items():
        if len(values) == 1:
            linked_addresses[values[0][0]].append(name)
    folded = {address: sorted(names) for address, names in linked_addresses.items()
              if len(names) > 1}
    placements = []
    for name, linked in map_symbols.items():
        if len(linked) != 1 or name not in addresses:
            continue
        if len(linked_addresses[linked[0][0]]) != 1:
            continue  # an ICF fold: the surviving copy belongs to one name only
        target = addresses[name]
        if not low <= target < high:
            continue
        placements.append(Placement(name, target, linked[0][0], linked[0][1]))
    placements.sort(key=lambda p: (p.target, p.name))
    missing = sorted(name for name, target in addresses.items()
                     if low <= target < high and name not in map_symbols)
    return placements, folded, missing


def changes(placements: list[Placement]) -> list[dict]:
    """Every point where the difference between linked and original VA changes."""
    rows = []
    previous = None
    for placement in placements:
        if previous is not None and placement.delta != previous:
            rows.append({
                "target": placement.target,
                "linked": placement.linked,
                "previous_delta": previous,
                "delta": placement.delta,
                "step": placement.delta - previous,
                "symbol": placement.name,
                "provider": placement.provider,
            })
        previous = placement.delta
    return rows


def report(placements: list[Placement], folded: dict[int, list[str]], missing: list[str],
           *, low: int, high: int) -> dict:
    exact = sum(1 for p in placements if p.delta == 0)
    near = sum(1 for p in placements if 0 < abs(p.delta) <= 0x100)
    deltas = [p.delta for p in placements]
    return {
        "range": [low, high],
        "matched": len(placements),
        "exact": exact,
        "within_0x100": near,
        "folded_addresses": len(folded),
        "folded_names": sum(len(names) for names in folded.values()),
        "missing": len(missing),
        "first_delta": deltas[0] if deltas else None,
        "last_delta": deltas[-1] if deltas else None,
        "min_delta": min(deltas) if deltas else None,
        "max_delta": max(deltas) if deltas else None,
        "changes": changes(placements),
        "change_count": len(changes(placements)),
        "largest_steps": sorted(changes(placements), key=lambda c: abs(c["step"]),
                                reverse=True)[:20],
        "missing_names": missing[:200],
        "folded": {hex(address): names[:20] for address, names in list(folded.items())[:50]},
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", type=Path, help="candidate MAP file")
    parser.add_argument("--metadata", type=Path, nargs="*", default=None,
                        help="address book CSV files (default: config and config/metadata)")
    parser.add_argument("--low", type=lambda s: int(s, 0), default=0x401000,
                        help="first VA of the reported range")
    parser.add_argument("--high", type=lambda s: int(s, 0), default=0x857000,
                        help="exclusive end of the reported range")
    parser.add_argument("--json", type=Path, help="write the complete report here")
    parser.add_argument("--changes", type=int, default=40, help="rows of drift changes to print")
    args = parser.parse_args()

    paths = args.metadata
    if paths is None:
        root = Path(__file__).resolve().parents[1]
        paths = sorted((root / "config").glob("*.csv"))
        paths += sorted((root / "config/metadata").glob("*.csv"))
    addresses, ambiguous = read_addresses(paths)
    placements, folded, missing = collect(read_map(args.map), addresses, args.low, args.high)
    result = report(placements, folded, missing, low=args.low, high=args.high)
    result["ambiguous_names"] = len(ambiguous)
    if args.json:
        args.json.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n",
                             encoding="utf-8")
    print(f"{args.map}: {result['matched']} names, {result['exact']} at their original VA, "
          f"{result['within_0x100']} within 0x100, {result['missing']} missing, "
          f"{result['folded_names']} folded names")
    if placements:
        print(f"delta {result['first_delta']:+#x} .. {result['last_delta']:+#x} "
              f"(min {result['min_delta']:+#x}, max {result['max_delta']:+#x}), "
              f"{result['change_count']} changes")
    for row in result["changes"][:args.changes]:
        print(f"  {row['target']:08x} {row['previous_delta']:+#x} -> {row['delta']:+#x} "
              f"({row['step']:+#x}) {row['symbol'][:64]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
