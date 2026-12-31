"""List COFF sections with COMDAT selection, alignment and the associated section: coffsec.py <obj>..."""
import sys
from pathlib import Path
from struct import unpack_from

sys.path.insert(0, "/workspace/th123/tools")
import coff  # noqa: E402

SEL = {1: "NODUP", 2: "ANY", 3: "SAME", 4: "BYNAME", 5: "ASSOC", 6: "LARGEST", 7: "NEWEST"}
ALIGN = {0x00100000: 1, 0x00200000: 2, 0x00300000: 4, 0x00400000: 8, 0x00500000: 16, 0x00600000: 32,
         0x00700000: 64, 0x00800000: 128, 0x00900000: 256, 0x00A00000: 512, 0x00B00000: 1024,
         0x00C00000: 2048, 0x00D00000: 4096, 0x00E00000: 8192}

show_symbols = "--symbols" in sys.argv[1:]
for arg in [a for a in sys.argv[1:] if a != "--symbols"]:
    raw = Path(arg).read_bytes()
    machine, count, _, _, _, opt_size, _ = coff.FILE.unpack_from(raw, 0)
    opt = coff.SECTION.size + opt_size
    sections = []
    for i in range(count):
        sections.append(coff.SECTION.unpack_from(raw, coff.FILE.size + i * opt))
    symtab, nsyms = unpack_from("<II", raw, coff.FILE.size + count * opt)
    obj = coff.Object.parse(raw)
    defining = {}
    for sym in obj.symbols.values():
        if sym.section > 0 and not sym.label:
            defining.setdefault(sym.section, []).append(sym.name)
    print(f"== {arg}: {count} sections, {nsyms} symbols")
    for i, (name, vsize, va, size, ptr, relptr, _, _, nrel, sflags) in enumerate(sections, 1):
        name = name.rstrip(b"\0").decode("latin1")
        if name.startswith("/"):
            strtab = symtab + nsyms * 18
            off = strtab + int(name[1:])
            name = raw[off:raw.index(b"\0", off)].decode("latin1")
        sel = sflags >> 4 & 0xF
        assoc = ""
        if sflags & coff.COMDAT and sel == 5 and nrel:
            relsym = unpack_from("<I", raw, relptr)[0]
            assoc = f" assoc->{unpack_from('<I', raw, symtab + relsym * 18 + 4)[0]}"
        syms = ("  " + " ; ".join(n[:90] for n in defining.get(i, []))) if show_symbols else ""
        if show_symbols and not name.startswith(".text"):
            continue
        print(f"  {i:2d} {name:12s} size {size:5d} align {ALIGN.get(sflags & 0x00F00000, '?'):>4} "
              f"flags {sflags:#06x} {'COMDAT ' + SEL.get(sel, str(sel)) + assoc if sflags & coff.COMDAT else ''} "
              f"nrel {nrel}{syms}")
