"""Print the emission order of .text COMDATs in COFF objects.

comdat_order.py [--all] <obj>...

Each line: section index, section size, relocation count and the external
symbols defined in the section (lowest offset first).  Without --all only the
first defining symbol of every .text COMDAT is shown, one per line, which is
the order in which LINK reads the functions of a translation unit.
"""
import sys
from pathlib import Path

sys.path.insert(0, "/workspace/th123/tools")
import coff  # noqa: E402


def comdat_order(path: Path):
    obj = coff.Object.parse(path.read_bytes())
    defining = {}
    for sym in obj.symbols.values():
        if sym.section > 0 and not sym.label and not (sym.static and sym.name.startswith(".")):
            defining.setdefault(sym.section, []).append(sym)
    result = []
    for i, section in sorted(obj.sections.items()):
        if not section.name.startswith(".text") or not section.flags & coff.COMDAT:
            continue
        syms = sorted(defining.get(i, []), key=lambda s: (s.offset, s.name))
        result.append((i, len(section.data), section.name, len(section.relocations),
                       [(s.name, s.offset) for s in syms]))
    return result


def main():
    show_all = "--all" in sys.argv[1:]
    for arg in [a for a in sys.argv[1:] if a != "--all"]:
        rows = comdat_order(Path(arg))
        print(f"== {arg}: {len(rows)} .text COMDATs")
        for i, size, name, nrel, syms in rows:
            if not syms:
                label = f"<anonymous {name}>"
            else:
                label = " ; ".join(f"{s}@{v:#x}" if show_all else s for s, v in syms)
            print(f"  {i:4d} {size:6d} {nrel:3d} {label}")


if __name__ == "__main__":
    main()
