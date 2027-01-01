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

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
from comdat_order import comdat_order  # noqa: E402
import coff  # noqa: E402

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


def run_blocks():
    """Write the inferred original units (provider-coherent blocks) with their function lists."""
    map_path = Path(sys.argv[1])
    lo = int(arg("--from", "401000"), 16)
    hi = int(arg("--to", "456000"), 16)
    window = int(arg("--blocks", "12"))
    syms, _ = read_map(map_path)

    def sole(name):
        values = syms.get(name)
        return values[0][1] if values and len({o for _, o in values}) == 1 else None

    # How many candidate objects define each name in a .text COMDAT: header inline
    # functions and template helpers are defined in several, out-of-line code in one.
    multiplicity = defaultdict(set)
    for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
        if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"}:
            continue
        obj = coff.Object.parse(path.read_bytes())
        for sym in obj.symbols.values():
            if sym.section and sym.external and not sym.label and obj.sections[sym.section].name == ".text":
                multiplicity[sym.name].add(path.parent.name + "/" + path.name)
    rows = [r for r in address_book() if lo <= r[0] < hi]
    by_addr = defaultdict(list)
    for address, name, kind, source in rows:
        by_addr[address].append((name, kind, source))
    blocks = segments(by_addr, sole, lo, hi, window, 1)
    out = []
    for start, end, provs, count in blocks:
        names = []
        for address in sorted(by_addr):
            if start <= address <= end:
                for name, kind, source in sorted(set(by_addr[address])):
                    providers = sorted({o for _, o in syms.get(name, [])})
                    names.append({"address": f"{address:08x}", "name": name, "kind": kind,
                                  "providers": providers, "defined_in": len(multiplicity[name])})
        out.append({"start": f"{start:08x}", "end": f"{end:08x}", "providers": provs, "names": names})
    target = Path(arg("--json", str(ROOT / "build/evidence/round6/blocks.json")))
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(out, indent=1, ensure_ascii=False), encoding="utf-8")
    print(f"wrote {len(out)} blocks to {target}")


def run_boundaries():
    """Flag original translation-unit boundaries from the emission model.

    VC8 emits a unit as [header inline functions][immediate out-of-line definitions]
    [template instantiations interleaved with the definitions that needed them].  A
    definition that references no template instantiation is immediate, so when such a
    definition follows a template instantiation (or a definition that needed one) a new
    unit starts there.  Relocation targets come from the candidate object the MAP names.
    """
    map_path = Path(sys.argv[1])
    lo = int(arg("--from", "401000"), 16)
    hi = int(arg("--to", "456000"), 16)
    syms, _ = read_map(map_path)
    relocs = {}
    for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
        if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"}:
            continue
        obj = coff.Object.parse(path.read_bytes())
        for sym in obj.symbols.values():
            if not sym.section or not sym.external or sym.label:
                continue
            section = obj.sections[sym.section]
            if section.name == ".text" and section.flags & coff.COMDAT:
                relocs.setdefault(sym.name, {r.target.name for r in section.relocations})
    rows = [r for r in address_book() if lo <= r[0] < hi]
    by_addr = defaultdict(list)
    for address, name, kind, source in rows:
        by_addr[address].append((name, kind, source))
    template = lambda n: "?$" in n  # noqa: E731

    def classify(names):
        best = None
        for name in names:
            if name not in relocs:
                continue
            if template(name):
                return "template"
            if any(template(t) for t in relocs[name]):
                return "deferred"
            best = "immediate"
        return best

    previous = None
    boundaries = 0
    for address in sorted(by_addr):
        names = sorted({n for n, _, _ in by_addr[address]})
        kind = classify(names)
        if kind is None:
            continue
        if previous in ("template", "deferred") and kind == "immediate":
            boundaries += 1
            print(f"  boundary before {address:08x}  {names[0][:90]}")
        previous = kind
    print(f"{boundaries} boundaries in [{lo:#x}, {hi:#x})")


def merged_ranges(lo, hi, provider_blocks, cuts):
    """Partition the full requested interval, including its first provider block."""
    starts = {lo, *(start for start, _, _, _ in provider_blocks[1:]), *cuts}
    points = sorted(s for s in starts if lo <= s < hi)
    return list(zip(points, points[1:] + [hi]))


def run_boundaries2():
    """Flag unit boundaries from the round-7 emission model (run40).

    VC8 puts the out-of-line constructors, destructors, scalar deleting
    destructors and vtables of polymorphic classes after every source-order
    function of the unit, and a new unit starts again with header-inline
    functions.  So a header-inline function (defined by several candidate
    objects) that directly follows a constructor/destructor/_G of a polymorphic
    class (one with a _G anywhere in the address book) is a unit start.
    With --segments2 the provider cuts and these cuts are merged into blocks.
    """
    map_path = Path(sys.argv[1])
    lo = int(arg("--from", "401000"), 16)
    hi = int(arg("--to", "456000"), 16)
    syms, _ = read_map(map_path)
    rows = [r for r in address_book() if lo <= r[0] < hi]
    by_addr = defaultdict(list)
    for address, name, kind, source in rows:
        by_addr[address].append((name, kind, source))
    poly = set()
    for _, name, _, _ in rows:
        m = re.match(r"\?\?_G(.+?)@@UAEPAXI@Z", name)
        if m:
            poly.add(m.group(1).rstrip("@"))
    ctor = re.compile(r"^\?\?[01](.+?)@@")
    defining = defaultdict(int)
    for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
        if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"}:
            continue
        obj = coff.Object.parse(path.read_bytes())
        for sym in obj.symbols.values():
            if sym.section and sym.external and not sym.label and obj.sections[sym.section].name == ".text":
                defining[sym.name] += 1

    def classes_at(address):
        return {m.group(1) for n, _, _ in by_addr[address] for m in [ctor.match(n)] if m}

    def is_poly_ctor(address):
        # Out-of-line constructors/destructors (one candidate object) and the
        # compiler-generated _G; header-inline destructors stay out of the group.
        names = {n for n, _, _ in by_addr[address]}
        return any(n.startswith("??_G") or (ctor.match(n) and defining[n] == 1 and m_in_poly(n))
                   for n in names)

    def is_header_inline(address):
        names = {n for n, _, _ in by_addr[address]}
        # Ordinary header-inline code only: no template member, no _G.
        return names and all(defining[n] >= 2 and "?$" not in n and not n.startswith("??_G") for n in names)

    def m_in_poly(name):
        m = ctor.match(name)
        return bool(m) and m.group(1).rstrip("@") in poly

    def owner(name):
        m = ctor.match(name)
        return m.group(1).rstrip("@") if m else None

    cuts = []
    addresses = sorted(by_addr)
    for previous, address in zip(addresses, addresses[1:]):
        if is_poly_ctor(previous) and is_header_inline(address) and not is_poly_ctor(address):
            before = {owner(n) for n, _, _ in by_addr[previous]} - {None}
            after = {owner(n) for n, _, _ in by_addr[address]} - {None}
            if before & after:
                continue  # a header-inline destructor inside the same class's end group
            names = sorted({n for n, _, _ in by_addr[address]})
            cuts.append(address)
            print(f"  boundary before {address:08x}  after {','.join(sorted({n[:40] for n, _, _ in by_addr[previous]}))}  -> {names[0][:70]}")
    print(f"{len(cuts)} polymorphic-group boundaries in [{lo:#x}, {hi:#x})")
    if "--segments2" not in sys.argv[2:]:
        return

    def sole(name):
        values = syms.get(name)
        return values[0][1] if values and len({o for _, o in values}) == 1 else None

    window = int(arg("--segments2", "12"))
    provider_blocks = segments(by_addr, sole, lo, hi, window, 1)
    total = len({n for a in addresses if lo <= a < hi for n, _, _ in by_addr[a]})
    blocks = []
    for start, end in merged_ranges(lo, hi, provider_blocks, cuts):
        names = {n for a in addresses if start <= a < end for n, _, _ in by_addr[a]}
        provs = sorted({p for n in names for p in {sole(n)} - {None}})
        blocks.append((start, end, provs, len(names)))
    print(f"{len(provider_blocks)} provider blocks, {len(blocks)} merged blocks, {total} names")
    sizes = sorted((count for _, _, _, count in blocks), reverse=True)
    print("largest merged blocks:", sizes[:20])
    print("blocks with <= 2 names:", sum(1 for c in sizes if c <= 2))
    if arg("--json2"):
        Path(arg("--json2")).write_text(json.dumps(
            [{"start": f"{s:08x}", "end": f"{e:08x}", "providers": p, "names": c} for s, e, p, c in blocks],
            indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
    if flag("--segments"):
        run_segments()
    if flag("--blocks"):
        run_blocks()
    if flag("--boundaries"):
        run_boundaries()
    if flag("--boundaries2") or flag("--segments2"):
        run_boundaries2()
