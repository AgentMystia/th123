"""Relocate the candidate's object code for one original address and show the first difference.

trial.py VA SIZE [--object PATH] [--context N]

Reads the current build/sp1 objects (after `make match`), so source variants can be
compiled first and compared here without touching any registration.
"""
import csv
import sys
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
import capstone  # noqa: E402
import pefile  # noqa: E402
from build_plan import plan  # noqa: E402
from compare import Entry, Result, index_objects, placed_code, read_entries, relocate  # noqa: E402
from project import catalogs, link_order, read_original  # noqa: E402
from retail import Retail  # noqa: E402


def main():
    args = sys.argv[1:]
    va, size = int(args[0], 16), int(args[1], 16)
    object_arg = args[args.index("--object") + 1] if "--object" in args else None
    context = int(args[args.index("--context") + 1]) if "--context" in args else 48
    image = Retail(read_original())
    modules, paths = catalogs()
    entries = read_entries(paths, image)
    ref, = [e for e in entries.values() if e.address == va and e.kind == "reference"]
    entry = Entry(va, size, "function", ref.symbol, ref.module)
    trial = {**entries, ref.symbol: entry}
    objects = [Path(object_arg)] if object_arg else [p for group in plan(modules, "sp1") for p in group.objects()]
    index = index_objects(link_order(objects))
    obj, = index[ref.symbol]
    data, errors = relocate(obj, entry, trial, image, placed_code(trial, index))
    result = Result(entry, image.read(va, size, code=True), data, errors)
    first = result.first_difference()
    print(f"{va:#x} {ref.symbol} from {obj.path.name}: {size} vs {len(data)} bytes, "
          f"first difference {first and hex(first)}, {len(errors)} errors")
    for error in errors[:10]:
        print("  ", error)
    if first is None:
        return
    lo = max(0, first - 8)
    raw = open(ROOT / "orig/th123.exe", "rb").read()
    with pefile.PE(data=raw, fast_load=True) as pe:
        base = pe.OPTIONAL_HEADER.ImageBase
        off = pe.get_offset_from_rva(va - base)
    orig = raw[off:off + size]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    left = list(md.disasm(orig[lo:lo + context], va + lo))
    right = list(md.disasm(bytes(data[lo:lo + context]), va + lo))
    for a, b in zip(left, right):
        mark = "  " if a.bytes == b.bytes else "!!"
        print(f"  {mark} {a.address:08x} {a.bytes.hex():20s} {a.mnemonic:6s} {a.op_str:28s} | "
              f"{b.bytes.hex():20s} {b.mnemonic:6s} {b.op_str}")


if __name__ == "__main__":
    main()
