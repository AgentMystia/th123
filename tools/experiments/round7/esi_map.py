"""Compare the ESI-entry convention of registered functions between two linked images.

esi_map.py OTHER_EXE OTHER_MAP [--from va] [--to va]

The original is read at the address-book addresses; the other image at the address
its MAP gives for the same (mangled) name.  A function counts as ESI-entry when its
first instructions read ESI before writing it (the LTCG private calling convention).
Prints the names whose convention differs and the totals.
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, "/workspace/th123/tools")
import capstone  # noqa: E402
import pefile  # noqa: E402
sys.path.insert(0, "/workspace/th123/tools/experiments/round6")
from tu_infer import read_map  # noqa: E402

ROOT = Path("/workspace/th123")


def arg(name, default=None):
    args = sys.argv[1:]
    return args[args.index(name) + 1] if name in args else default


def esi_entry(raw, va, text):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    base, off0, data = text
    start = va - base - off0
    code = data[start:start + 96]
    for ins in md.disasm(code, va):
        ops = ins.operands
        reads_esi = any(o.type == capstone.x86.X86_OP_REG and o.reg == capstone.x86.X86_REG_ESI for o in ops[1:]) or \
            any(o.type == capstone.x86.X86_OP_MEM and o.mem.base == capstone.x86.X86_REG_ESI for o in ops)
        writes_esi = bool(ops) and ops[0].type == capstone.x86.X86_OP_REG and ops[0].reg == capstone.x86.X86_REG_ESI
        if reads_esi:
            return True
        if writes_esi or ins.mnemonic in ("ret", "jmp", "int3"):
            return False
    return False


def text_section(raw):
    with pefile.PE(data=raw, fast_load=True) as pe:
        base = pe.OPTIONAL_HEADER.ImageBase
        sec = pe.sections[0]
        return (base, sec.VirtualAddress, raw[sec.PointerToRawData:sec.PointerToRawData + sec.SizeOfRawData])


def main():
    other_exe = Path(sys.argv[1])
    other_map = Path(sys.argv[2])
    lo, hi = int(arg("--from", "401000"), 16), int(arg("--to", "420000"), 16)
    book = {}
    for path in sorted((ROOT / "config").glob("*.csv")) + sorted((ROOT / "config/metadata").glob("*.csv")):
        with path.open(encoding="utf-8", newline="") as stream:
            for row in csv.DictReader(stream):
                try:
                    address = int(row.get("address") or "", 16)
                except ValueError:
                    continue
                name = row.get("symbol") or ""
                if name and lo <= address < hi:
                    book.setdefault(name, address)
    orig_raw = (ROOT / "orig/th123.exe").read_bytes()
    other_raw = other_exe.read_bytes()
    orig_text, other_text = text_section(orig_raw), text_section(other_raw)
    syms, _ = read_map(other_map)
    agree = disagree = missing = 0
    rows = []
    for name, address in book.items():
        linked = syms.get(name)
        if not linked:
            missing += 1
            continue
        a = esi_entry(orig_raw, address, orig_text)
        b = esi_entry(other_raw, linked[0][0], other_text)
        if a == b:
            agree += 1
        else:
            disagree += 1
            rows.append((address, linked[0][0], a, b, name))
    print(f"{len(book)} registered names in [{lo:#x}, {hi:#x}): {agree} same convention, {disagree} differ, {missing} not in the other MAP")
    for address, va, a, b, name in sorted(rows):
        print(f"  {address:08x} -> {va:08x}  original {'ESI' if a else 'ECX'}  other {'ESI' if b else 'ECX'}  {name[:90]}")


if __name__ == "__main__":
    main()
