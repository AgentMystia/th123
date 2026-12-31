"""Link the SP1 candidate inputs with another linker build and compare the ICF fold groups.

rtmlink.py <outdir> [--linker rtm|sp1] [--baseline MAP]

Uses the same inputs, /ORDER and flags as the strict candidate channel but no
/DEBUG, so only the linker build differs.  The fold groups of the resulting MAP
are compared with the original: a group whose names sit at several original
addresses is one where the original kept unfolded copies.
Runs inside the CI image: ./ci python3 tools/experiments/round6/rtmlink.py OUT --linker rtm
"""
import csv
import hashlib
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
import candidate  # noqa: E402
from application_inputs import prepare  # noqa: E402
from build import run, windows  # noqa: E402
from layout_drift import read_map  # noqa: E402
from project import DEV  # noqa: E402

out = Path(sys.argv[1])
linker_version = sys.argv[sys.argv.index("--linker") + 1] if "--linker" in sys.argv else "rtm"
out.mkdir(parents=True, exist_ok=True)
import time
work = out / f"work-{linker_version}-{int(time.time())}"
work.mkdir(exist_ok=True)
version = "sp1"
linker = DEV / "tools" / f"msvc8-{linker_version}" / "bin" / "link.exe"
cvtres = DEV / "tools/msvc8-rtm/bin/cvtres.exe"
icon_data = (ROOT / "build/resources/th123.ico").read_bytes()
inputs = prepare(version, ROOT / "config/verified.json", work)
candidate.build(icon_data, work)
resource = work / "resources.obj"
run(str(DEV / "wine-qemu-loader.sh"), str(cvtres), *candidate.CVTRES_FLAGS,
    "/OUT:" + windows(resource), windows(work / "th123.res"))
objects = inputs.link_objects()
archive = inputs.matcher.build(work, linker)
files = [*inputs.sdk.objects, *objects, resource,
         *(lib.path for lib in inputs.libraries), archive, *inputs.sdk.libraries]
order = work / "text.order"
inputs.layout.ordered.write_order(order)
exe, map_path = work / "th123.exe", work / "th123.map"
args = candidate.link_arguments(order, exe, map_path, None, files)
candidate.link(linker, args, work / "th123.rsp", work / "link.log", timestamp=None)
print(f"linked with {linker_version}: {exe.stat().st_size} bytes, "
      f"sha256 {hashlib.sha256(exe.read_bytes()).hexdigest()[:16]}")

symbols = read_map(map_path)
groups = defaultdict(list)
for name, values in symbols.items():
    groups[values[0][0]].append(name)
groups = {va: names for va, names in groups.items() if len(names) > 1}
book = defaultdict(set)
for path in sorted((ROOT / "config").glob("*.csv")) + sorted((ROOT / "config/metadata").glob("*.csv")):
    with path.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            try:
                book[row.get("symbol") or ""].add(int(row.get("address") or "x", 16))
            except ValueError:
                pass
unfolded = {}
for va, names in groups.items():
    copies = {next(iter(book[n])) for n in names if book.get(n)}
    if len(copies) > 1:
        unfolded[va] = (len(copies), sorted(copies))
print(f"{len(groups)} fold groups in the {linker_version} MAP; "
      f"{len(unfolded)} of them have names at several original addresses (the original kept copies)")
baseline = sys.argv[sys.argv.index("--baseline") + 1] if "--baseline" in sys.argv else None
if baseline:
    other = defaultdict(list)
    for name, values in read_map(Path(baseline)).items():
        other[values[0][0]].append(name)
    other_names = {n for names in other.values() for n in names}
    mine_names = {n for names in groups.values() for n in names}
    print(f"  names folded: {linker_version} {len(mine_names)}, baseline {len(other_names)}, "
          f"only here {len(mine_names - other_names)}, only baseline {len(other_names - mine_names)}")
    same_group = sum(1 for va, names in groups.items()
                     if len(names) > 1 and va in other and set(other[va]) == set(names))
    print(f"  identical groups at the same address: {same_group}")
for probe in ("?_Tidy@?$list@HV?$allocator@H@std@@@std@@IAEXXZ", "?_Tidy@?$list@IV?$allocator@I@std@@@std@@IAEXXZ",
              "?_Xran@?$vector@HV?$allocator@H@std@@@std@@KAXXZ", "??1?$list@HV?$allocator@H@std@@@std@@QAE@XZ",
              "??1?$list@IV?$allocator@I@std@@@std@@QAE@XZ", "??$_Allocate@I@std@@YAPAIIPAI@Z",
              "??$_Allocate@W4CharacterId@@@std@@YAPAW4CharacterId@@IPAW1@@Z"):
    print(f"  {probe[:62]:62s} -> {[hex(va) for va, _ in symbols.get(probe, [])]}")
