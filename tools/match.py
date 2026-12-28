"""Compile and verify every registered function, including relocation bytes."""

import argparse
import difflib
import json
import subprocess
import sys
from pathlib import Path

import capstone

from build import compile_objects
from compare import Result, index_objects
from evidence import measure, summary, write_atomic
from project import CONFIG, catalogs, link_order, read_original
from retail import Retail


def disassemble(data: bytes, address: int) -> list[str]:
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.skipdata = True
    return [f"{insn.address:08x}  {insn.bytes.hex(' '):27s} {insn.mnemonic} {insn.op_str}".rstrip()
            for insn in decoder.disasm(data, address)]


def display(result: Result, diff: str | None, verbose: bool) -> None:
    entry = result.entry
    if not verbose and result.matches:
        return
    status = "OK  " if result.matches else "FAIL"
    print(f"{status} {entry.address:08x} {entry.size:5d}/{len(result.compiled):<5d} {entry.symbol}")
    for error in result.errors:
        print(f"     {error}")
    offset = result.first_difference()
    if offset is None:
        return
    print(f"     first difference +{offset:#x} at {entry.start + offset:#010x}")
    if diff in ("all", f"{entry.address:x}", f"{entry.address:08x}", hex(entry.address), entry.symbol):
        if entry.is_code:
            before = disassemble(result.original, entry.address)
            after = disassemble(result.compiled, entry.address)
            print("\n".join(difflib.unified_diff(before, after, "original", "compiled", lineterm="")))
        else:
            print(f"     original {result.original.hex()} compiled {result.compiled.hex()}")


def run(args: argparse.Namespace) -> int:
    image = Retail(read_original())
    modules, _ = catalogs(args.module)
    objects = compile_objects(modules, args.compiler, args.rebuild)
    if args.list:
        index = index_objects(link_order(objects))
        for name, definitions in sorted(index.items()):
            for definition in definitions:
                section = definition.section
                if definition.symbol.is_function:
                    print(f"{definition.path.name} {len(section.data):5d} {name}")
                    for rel in section.relocations:
                        print(f"    +{rel.offset:#x} {rel.target.name}")
        return 0
    results, report = measure(image, args.module, args.compiler, objects)
    for result in results:
        display(result, args.diff, args.verbose)
    totals = report["summary"]
    print(("{matched_functions}/{registered_functions} registered functions, "
           "{matched_bytes}/{registered_bytes} bytes, "
           "{matched_libraries}/{registered_libraries} library functions, "
           "{matched_compiler_helpers}/{registered_compiler_helpers} compiler helpers, "
           "{matched_exception_handlers}/{registered_exception_handlers} exception handlers, "
           "{matched_exception_tables}/{registered_exception_tables} unwind tables, "
           "{matched_vtables}/{registered_vtables} vtables, "
           "{matched_rtti_records}/{registered_rtti_records} RTTI records, "
           "{matched_literals}/{registered_literals} literals, "
           "{relocations} relocations, no masks").format(**totals))
    if args.json:
        write_atomic(args.json, json.dumps(report, indent=2) + "\n")
    return 0 if totals["passed"] else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--module", action="append", help="only build this module (repeatable)")
    parser.add_argument("--compiler", choices=CONFIG["compiler"], default=CONFIG["build"]["compiler"])
    parser.add_argument("--rebuild", action="store_true", help="ignore the object cache")
    parser.add_argument("--list", action="store_true", help="list compiled functions and fixups only")
    parser.add_argument("--diff", metavar="VA", help="disassemble mismatches at this VA or 'all'")
    parser.add_argument("--verbose", "-v", action="store_true", help="include successful matches")
    parser.add_argument("--json", type=Path, help="write a machine-readable report")
    try:
        return run(parser.parse_args())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"match: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
