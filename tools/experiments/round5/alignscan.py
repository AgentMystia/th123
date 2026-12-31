"""Histogram of .text COMDAT section alignment over all objects: alignscan.py <dir-or-obj>..."""
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, "/workspace/th123/tools")
import coff  # noqa: E402

paths = []
for arg in sys.argv[1:]:
    p = Path(arg)
    paths += sorted(p.rglob("*.obj")) if p.is_dir() else [p]
total = Counter()
per_object = {}
examples = defaultdict(list)
for path in paths:
    try:
        obj = coff.Object.parse(path.read_bytes())
    except Exception as error:  # noqa: BLE001 - MASM, GL and import objects are not plain COFF from cl
        total[f"error: {type(error).__name__}"] += 1
        continue
    counts = Counter()
    for number, sec in obj.sections.items():
        if sec.name.startswith(".text") and (sec.flags & coff.COMDAT):
            align = (sec.flags >> 20) & 0xF
            counts[align] += 1
            if align != 5:
                names = [s.name for s in obj.symbols.values() if s.section == number and not s.static]
                examples[align].append((path.name, names[0] if names else "?"))
    per_object[path] = counts
    total.update(counts)
print("alignment code (1=1B,2=2B,3=4B,4=8B,5=16B,6=32B) -> .text COMDATs:", dict(sorted(total.items(), key=lambda kv: str(kv[0]))))
odd = {p: c for p, c in per_object.items() if any(k != 5 for k in c)}
print(f"{len(odd)} objects with non-16-byte-aligned .text COMDATs out of {len(per_object)}")
for path, counts in list(odd.items())[:40]:
    print(f"  {path.parent.name}/{path.name}: {dict(counts)}")
for align, items in examples.items():
    print(f"align {align}: {len(items)} examples, e.g. {items[:6]}")
