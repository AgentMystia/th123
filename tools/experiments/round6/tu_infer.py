"""Infer the original translation units from the order of the original .text.

tu_infer.py <map> [--from va] [--to va] [--runs] [--clusters [window]] [--objects] [--object NAME] [--json out]

The address book (config/*.csv, config/metadata/*.csv) names functions at
original addresses.  The candidate MAP says which candidate object provides
each name.  Walking the addresses in order gives a sequence of provider runs;
when two candidate objects alternate, their functions were emitted by one
original translation unit.  --objects measures, for every candidate object,
how well its own COMDAT order agrees with the original address order.
"""
import csv
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
from comdat_order import comdat_order  # noqa: E402

MAP_ADDRESS = re.compile(r"[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}")


def arg(name, default=None):
    args = sys.argv[2:]
    return args[args.index(name) + 1] if name in args else default


def flag(name):
    return name in sys.argv[2:]


def read_map(path):
    """name -> [(va, object)] in file order, plus va -> first (name, object)."""
    symbols, first = defaultdict(list), {}
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if len(fields) < 4 or fields[0] == "Address" or not MAP_ADDRESS.fullmatch(fields[0]):
            continue
        if not re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2]):
            continue
        va = int(fields[2], 16)
        symbols[fields[1]].append((va, fields[-1]))
        first.setdefault(va, (fields[1], fields[-1]))
    return dict(symbols), first


def address_book():
    rows = []
    for path in sorted((ROOT / "config").glob("*.csv")) + sorted((ROOT / "config/metadata").glob("*.csv")):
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
                if name:
                    rows.append((address, name, row.get("kind") or "", path.stem))
    return rows


def main():
    map_path = Path(sys.argv[1])
    lo = int(arg("--from", "401000"), 16)
    hi = int(arg("--to", "456000"), 16)
    syms, first = read_map(map_path)

    def provider(name):
        values = syms.get(name)
        return values[0][1] if values else None

    def sole(name):
        values = syms.get(name)
        return values[0][1] if values and len({o for _, o in values}) == 1 else None

    rows = [r for r in address_book() if lo <= r[0] < hi]
    by_addr = defaultdict(list)
    for address, name, kind, source in rows:
        by_addr[address].append((name, kind, source))
    unique = defaultdict(set)
    for address, name, _, _ in rows:
        unique[name].add(address)
    unique = {n: next(iter(a)) for n, a in unique.items() if len(a) == 1}

    runs = []
    for address in sorted(by_addr):
        names = sorted(set(n for n, _, _ in by_addr[address]))
        provs = tuple(sorted({p for p in (provider(n) for n in names) if p}))
        if runs and runs[-1]["key"] == provs:
            runs[-1]["end"] = address
            runs[-1]["names"].extend(names)
        else:
            runs.append({"key": provs, "start": address, "end": address, "names": list(names), "address": address})

    if flag("--runs"):
        print(f"{len(by_addr)} addresses, {len(runs)} provider runs in [{lo:#x}, {hi:#x})")
        for run in runs:
            print(f"  {run['start']:08x}-{run['end']:08x} {len(run['names']):4d}  {', '.join(run['key'])[:100]}")

    if flag("--clusters"):
        window = int(arg("--clusters", "8"))
        # Walk the addresses; an address contributes one provider when all its
        # names with a MAP entry agree, nothing when they disagree (a fold group).
        seq = []
        for address in sorted(by_addr):
            votes = {sole(n) for n, _, _ in by_addr[address]} - {None}
            seq.append((address, votes.pop() if len(votes) == 1 else None))
        # Compress consecutive identical providers.
        items = [(a, p) for a, p in seq if p]
        compressed = []
        for address, p in items:
            if compressed and compressed[-1][2] == p:
                compressed[-1][1] = address
            else:
                compressed.append([address, address, p])
        graph = defaultdict(set)
        for i, (_, _, a) in enumerate(compressed):
            for j in range(i + 1, min(i + 1 + window, len(compressed))):
                b = compressed[j][2]
                if b == a:
                    break
                for k in range(j + 1, min(j + 1 + window, len(compressed))):
                    if compressed[k][2] == a:
                        graph[a].add(b)
                        graph[b].add(a)
                        break
        seen, clusters = set(), []
        for start in sorted(graph):
            if start in seen:
                continue
            stack, members = [start], set()
            while stack:
                node = stack.pop()
                if node in members:
                    continue
                members.add(node)
                stack.extend(graph[node] - members)
            seen |= members
            clusters.append(members)
        clusters.sort(key=lambda m: min(next((a for a, _, p in compressed if p in m), 0) for _ in [0]))
        print(f"{len(compressed)} provider runs, {len(clusters)} clusters (window {window})")
        for members in clusters:
            span = [a for a, _, p in compressed if p in members]
            print(f"  [{min(span):08x}-{max(span):08x}] " + ", ".join(sorted(members)))

    if flag("--objects"):
        report = []
        for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
            if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"}:
                continue
            names = []
            for _, _, _, _, syms_ in comdat_order(path):
                for name, _ in syms_:
                    names.append(name)
                    break
            seq_ = [unique[n] for n in names if n in unique]
            inversions = sum(1 for i in range(len(seq_)) for j in range(i + 1, len(seq_)) if seq_[i] > seq_[j])
            pairs = len(seq_) * (len(seq_) - 1) // 2
            report.append((inversions / max(1, pairs), len(seq_), inversions, path.parent.name + "/" + path.name))
        report.sort()
        print(f"{len(report)} objects; out-of-order pairs against the original address order")
        for ratio, count, inv, name in report:
            if count:
                print(f"  {ratio:6.1%} {count:5d} {inv:7d}  {name}")
        if arg("--json"):
            Path(arg("--json")).write_text(json.dumps(
                [{"object": n, "names": c, "inversions": i} for _, c, i, n in report], indent=1))

    if flag("--object"):
        wanted = arg("--object")
        for path in sorted((ROOT / "build/sp1").glob(f"*/{wanted}.obj")):
            print(f"== {path.parent.name}/{path.name}")
            for _, size, _, _, syms_ in comdat_order(path):
                name = syms_[0][0] if syms_ else "?"
                address = unique.get(name)
                print(f"  {address:08x}  {size:5d}  {name}" if address else f"  --------  {size:5d}  {name}")


if __name__ == "__main__":
    main()


def segments(by_addr, sole, lo, hi, window, min_names):
    """Cut the address sequence where the provider sets on both sides are disjoint.

    Within one original translation unit the functions of several candidate
    objects interleave; at a unit boundary the provider set changes completely.
    Returns a list of (start, end, providers, names) blocks.
    """
    items = []
    for address in sorted(by_addr):
        if not lo <= address < hi:
            continue
        votes = {sole(n) for n, _, _ in by_addr[address]} - {None}
        names = sorted({n for n, _, _ in by_addr[address]})
        items.append((address, votes.pop() if len(votes) == 1 else None, names))
    cuts = []
    for k in range(1, len(items)):
        before = {p for _, p, _ in items[max(0, k - window):k] if p}
        after = {p for _, p, _ in items[k:k + window] if p}
        cuts.append(not (before & after))
    blocks, current = [], []
    for index, (address, provider, names) in enumerate(items):
        current.append((address, provider, names))
        if index == len(items) - 1 or cuts[index]:
            provs = sorted({p for _, p, _ in current if p})
            count = sum(len(n) for _, _, n in current)
            if provs and count >= min_names:
                blocks.append((current[0][0], current[-1][0], provs, count))
            current = []
    return blocks


def run_segments():
    map_path = Path(sys.argv[1])
    lo = int(arg("--from", "401000"), 16)
    hi = int(arg("--to", "456000"), 16)
    window = int(arg("--segments", "12"))
    min_names = int(arg("--min-names", "1"))
    syms, _ = read_map(map_path)

    def sole(name):
        values = syms.get(name)
        return values[0][1] if values and len({o for _, o in values}) == 1 else None

    rows = [r for r in address_book() if lo <= r[0] < hi]
    by_addr = defaultdict(list)
    for address, name, kind, source in rows:
        by_addr[address].append((name, kind, source))
    blocks = segments(by_addr, sole, lo, hi, window, min_names)
    print(f"{len(blocks)} provider-coherent blocks in [{lo:#x}, {hi:#x}), window {window}")
    for start, end, provs, count in blocks:
        print(f"  {start:08x}-{end:08x} {count:4d} names  {', '.join(provs)}")


if "--segments" in sys.argv[2:]:
    run_segments()
