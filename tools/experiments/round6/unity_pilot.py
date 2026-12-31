"""Merge candidate translation units into one object and compare the emission order.

unity_pilot.py [--out DIR] [--print] [--variant NAME=src/a.cpp,src/b.cpp ...]

Every variant is a unity source that includes the listed candidate files in the
given order.  It is compiled with the module flags of the first file's module,
the COMDAT order of the resulting object is written next to the original address
of every registered name, and every function's bytes are compared with the
candidate object that the MAP links.  Nothing in build/sp1 is touched.  Unity
builds of independently written files collide on anonymous-namespace names;
rename those in the copy before relying on a variant.
"""
import csv
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
import coff  # noqa: E402
from build import DEV, flags_for, run, windows  # noqa: E402
from comdat_order import comdat_order  # noqa: E402

DEFAULT = {}  # variants are given with --variant; see the module docstring

def arg(name, default=None):
    args = sys.argv[1:]
    return args[args.index(name) + 1] if name in args else default


def address_book():
    unique = defaultdict(set)
    for path in sorted((ROOT / "config").glob("*.csv")) + sorted((ROOT / "config/metadata").glob("*.csv")):
        with path.open(encoding="utf-8", newline="") as stream:
            for row in csv.DictReader(stream):
                try:
                    address = int(row.get("address") or "", 16)
                except ValueError:
                    continue
                if row.get("symbol"):
                    unique[row["symbol"]].add(address)
    return {n: next(iter(a)) for n, a in unique.items() if len(a) == 1}


def candidate_sections():
    """name -> bytes of the first .text COMDAT defining it in build/sp1."""
    result = {}
    for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
        if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"}:
            continue
        obj = coff.Object.parse(path.read_bytes())
        for number, section in obj.sections.items():
            if section.name != ".text" or not section.flags & coff.COMDAT:
                continue
            for sym in obj.symbols.values():
                if sym.section == number and sym.external and not sym.label:
                    result.setdefault(sym.name, section.data)
    return result


def main():
    out = Path(arg("--out", str(ROOT / "build/exp_r6/unity")))
    out.mkdir(parents=True, exist_ok=True)
    variants = dict(DEFAULT)
    for value in [a for a in sys.argv[1:] if a.startswith("--variant=")]:
        name, _, files = value[len("--variant="):].partition("=")
        variants[name] = files.split(",")
    book = address_book()
    baseline = candidate_sections()
    for name, files in variants.items():
        source = out / f"{name}.cpp"
        source.write_text("".join(f'#include "{f}"\n' for f in files), encoding="utf-8")
        flags = flags_for(files[0].split("/")[0])
        try:
            run(str(DEV / "msvc-in-container.sh"), "sp1", *flags, "/c", "/I" + windows(ROOT / "src"),
                "/Fo" + windows(out) + "\\", windows(source), log=out / f"{name}.log")
        except subprocess.CalledProcessError:
            print(f"== {name}: compile failed, see {out / f'{name}.log'}")
            print((out / f"{name}.log").read_text(errors="replace")[-600:])
            continue
        obj = out / f"{name}.obj"
        rows = comdat_order(obj)
        print(f"== {name}: {' '.join(files)}")
        print(f"   flags: {' '.join(flags)}; {len(rows)} .text COMDATs")
        merged = coff.Object.parse(obj.read_bytes())
        changed = same = unregistered = 0
        ordered = []
        for number, size, _, nrel, syms in rows:
            sym = syms[0][0] if syms else "?"
            ordered.append((book.get(sym), sym))
            base = baseline.get(sym)
            if base is None:
                unregistered += 1
            elif base == merged.sections[number].data:
                same += 1
            else:
                changed += 1
                print(f"   CHANGED {sym} ({size} vs {len(base)} bytes)")
        print(f"   bytes: {same} same as candidate, {changed} changed, {unregistered} not in candidate objects")
        known = [(a, s) for a, s in ordered if a]
        inversions = sum(1 for i in range(len(known)) for j in range(i + 1, len(known)) if known[i][0] > known[j][0])
        pairs = len(known) * (len(known) - 1) // 2
        print(f"   order: {len(known)} registered names, {inversions} inversions of {pairs} pairs")
        if "--print" in sys.argv:
            for address, sym in ordered:
                print(f"   {address:08x}  {sym}" if address else f"   --------  {sym}")
        (out / f"{name}.order.txt").write_text(
            "".join(f"{a:08x}  {s}\n" if a else f"--------  {s}\n" for a, s in ordered), encoding="utf-8")


if __name__ == "__main__":
    main()
