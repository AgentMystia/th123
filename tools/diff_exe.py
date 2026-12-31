"""Explain every differing byte between a candidate and the pinned executable."""

import argparse
import hashlib
import json
import re
import sys
from dataclasses import dataclass
from pathlib import Path

import pefile

from project import ORIGINAL, TARGET, read_original
from rich_header import compare as compare_rich, decode as decode_rich


@dataclass(frozen=True)
class Section:
    name: str
    rva: int
    virtual_size: int
    file_offset: int
    file_size: int
    characteristics: int


def difference_ranges(expected: bytes, actual: bytes) -> list[tuple[int, int]]:
    """Half-open ranges of unequal bytes, including a missing or added tail."""
    common = min(len(expected), len(actual))
    ranges = []
    start = None
    for index in range(common):
        if expected[index] != actual[index]:
            if start is None:
                start = index
        elif start is not None:
            ranges.append((start, index))
            start = None
    longest = max(len(expected), len(actual))
    if start is not None:
        ranges.append((start, longest))
    elif longest != common:
        ranges.append((common, longest))
    return ranges


def byte_report(expected: bytes, actual: bytes) -> dict:
    ranges = difference_ranges(expected, actual)
    differing = sum(end - start for start, end in ranges)
    first = ranges[0][0] if ranges else None
    return {
        "expected_bytes": len(expected),
        "actual_bytes": len(actual),
        "expected_sha256": hashlib.sha256(expected).hexdigest(),
        "actual_sha256": hashlib.sha256(actual).hexdigest(),
        "identical": not ranges,
        "common_prefix": first if first is not None else min(len(expected), len(actual)),
        "first_difference": first,
        "differing_bytes": differing,
        "range_count": len(ranges),
        "ranges": [{"start": start, "end": end, "bytes": end - start}
                   for start, end in ranges],
    }


def read_sections(raw: bytes) -> tuple[int, int, list[Section], list[dict]]:
    """Return the image base, header size, sections and data directories."""
    with pefile.PE(data=raw, fast_load=True) as pe:
        header = pe.OPTIONAL_HEADER
        sections = [
            Section(section.Name.rstrip(b"\0").decode("ascii", "replace"),
                    section.VirtualAddress, section.Misc_VirtualSize,
                    section.PointerToRawData, section.SizeOfRawData, section.Characteristics)
            for section in pe.sections
        ]
        directories = [{"rva": d.VirtualAddress, "size": d.Size}
                       for d in header.DATA_DIRECTORY]
        return header.ImageBase, header.SizeOfHeaders, sections, directories


def section_bytes(sections: list[Section], ranges: list[tuple[int, int]], length: int) -> dict:
    """Count differing bytes per section, header and unexplained file gap."""
    spans = [(0, min([s.file_offset for s in sections] or [length]))]
    for section in sections:
        spans.append((section.file_offset, section.file_offset + section.file_size))
    end = max([s.file_offset + s.file_size for s in sections] or [0])
    if end < length:
        spans.append((end, length))
    rows = []
    owners = [None, *sections]
    if len(spans) > len(owners):
        owners.append(None)
    for (start, stop), section in zip(spans, owners):
        count = 0
        covered = []
        for left, right in ranges:
            lo, hi = max(left, start), min(right, stop)
            if lo < hi:
                count += hi - lo
                covered.append({"start": lo, "end": hi})
        name = section.name if section else ("header" if start == 0 else "tail")
        rows.append({
            "name": name,
            "file_start": start,
            "file_end": stop,
            "differing_bytes": count,
            "ranges": covered,
            "rva": section.rva if section else None,
            "virtual_size": section.virtual_size if section else None,
        })
    return {"sections": rows, "total": sum(row["differing_bytes"] for row in rows)}


def structure_report(expected: bytes, actual: bytes) -> dict:
    base_a, headers_a, sections_a, directories_a = read_sections(expected)
    base_b, headers_b, sections_b, directories_b = read_sections(actual)
    rows = []
    for a, b in zip(sections_a, sections_b):
        rows.append({"name": a.name, "expected": a.__dict__, "actual": b.__dict__})
    for a in sections_a[len(sections_b):]:
        rows.append({"name": a.name, "expected": a.__dict__, "actual": None})
    for b in sections_b[len(sections_a):]:
        rows.append({"name": b.name, "expected": None, "actual": b.__dict__})
    return {
        "image_base": [base_a, base_b],
        "size_of_headers": [headers_a, headers_b],
        "section_tables": rows,
        "data_directories": [
            {"index": i, "expected": a, "actual": b}
            for i, (a, b) in enumerate(zip(directories_a, directories_b)) if a != b
        ],
    }


def rich_report(expected: bytes, actual: bytes) -> dict:
    """Decode both Rich headers without copying the long per-object entry lists."""
    decoded = []
    headers = []
    for raw in (expected, actual):
        try:
            header = decode_rich(raw)
        except ValueError as error:
            headers.append({"error": str(error)})
            decoded.append(None)
            continue
        decoded.append(header)
        headers.append({key: value for key, value in header.items() if key != "entries"})
    comparison = None
    if all(header is not None for header in decoded):
        comparison = {key: value for key, value in compare_rich(*decoded).items()
                      if key != "kinds"}
    return {"expected": headers[0], "actual": headers[1], "comparison": comparison}


def read_map(path: Path | None) -> list[tuple[int, str]]:
    if path is None:
        return []
    symbols = []
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if len(fields) >= 4 and re.fullmatch(r"[0-9a-fA-F]{4}:[0-9a-fA-F]{8}", fields[0]):
            try:
                address = int(fields[2], 16)
            except ValueError:
                continue
            symbols.append((address, fields[1]))
    symbols.sort()
    return symbols


def nearest(symbols: list[tuple[int, str]], address: int) -> str | None:
    low, high = 0, len(symbols)
    while low < high:
        middle = (low + high) // 2
        if symbols[middle][0] <= address:
            low = middle + 1
        else:
            high = middle
    return symbols[low - 1][1] if low else None


def attribute(sections: list[Section], base: int, symbols: list[tuple[int, str]],
              start: int, end: int) -> dict:
    """Describe one file range by its own section, RVA, VA and nearest MAP symbol."""
    for section in sections:
        if section.file_offset <= start < section.file_offset + section.file_size:
            rva = section.rva + start - section.file_offset
            return {"start": start, "end": end, "bytes": end - start,
                    "section": section.name, "rva": rva, "va": base + rva,
                    "symbol": nearest(symbols, base + rva)}
    return {"start": start, "end": end, "bytes": end - start,
            "section": "header" if start < min([s.file_offset for s in sections] or [0])
            else "tail", "rva": None, "va": None, "symbol": None}


def report(expected: bytes, actual: bytes, expected_path: Path, actual_path: Path,
           map_path: Path | None) -> tuple[dict, int]:
    result = byte_report(expected, actual)
    result["expected_path"] = str(expected_path)
    result["actual_path"] = str(actual_path)
    try:
        base, _, sections, _ = read_sections(actual)
    except pefile.PEFormatError as error:
        result["structure_error"] = str(error)
        return result, 2
    ranges = difference_ranges(expected, actual)
    result["structure"] = structure_report(expected, actual)
    result["rich"] = rich_report(expected, actual)
    result["sections"] = section_bytes(sections, ranges, len(actual))
    symbols = read_map(map_path)
    result["attributed_ranges"] = [
        attribute(sections, base, symbols, start, end) for start, end in ranges[:200]
    ]
    end = max([s.file_offset + s.file_size for s in sections] or [0])
    result["extra_tail"] = {
        "expected": max(0, len(expected) - end),
        "actual": max(0, len(actual) - end),
    }
    return result, (0 if result["identical"] else 1)


def display(result: dict) -> None:
    print(f"expected {result['expected_path']}: {result['expected_bytes']} bytes, "
          f"SHA-256 {result['expected_sha256']}")
    print(f"actual   {result['actual_path']}: {result['actual_bytes']} bytes, "
          f"SHA-256 {result['actual_sha256']}")
    if result["identical"]:
        print("OK all bytes identical")
        return
    print(f"FAIL {result['differing_bytes']} differing bytes in {result['range_count']} ranges; "
          f"common prefix {result['common_prefix']:#x}, "
          f"first difference {result['first_difference']:#x}")
    for row in result.get("sections", {}).get("sections", []):
        if row["differing_bytes"]:
            print(f"  {row['name']:<8} {row['differing_bytes']:>8} bytes differ "
                  f"in [{row['file_start']:#x}, {row['file_end']:#x})")
    rich = result.get("rich", {})
    comparison = rich.get("comparison")
    if comparison is not None:
        state = "OK identical entries" if comparison["identical"] else "FAIL"
        print(f"  Rich header {state}: {comparison['expected_objects']} expected objects, "
              f"{comparison['actual_objects']} actual objects, "
              f"{len(comparison['differences'])} kinds differ")
        for row in comparison["differences"]:
            print(f"    prodid {row['prodid']:#06x} build {row['build']:5d} "
                  f"expected {row['expected']} actual {row['actual']} ({row['difference']:+d})")
    else:
        for side in ("expected", "actual"):
            header = rich.get(side, {})
            if "error" in header:
                print(f"  {side} Rich header: {header['error']}")
    for row in result.get("attributed_ranges", [])[:20]:
        where = f"VA {row['va']:#x}" if row["va"] is not None else row["section"]
        symbol = f" near {row['symbol']}" if row.get("symbol") else ""
        print(f"  [{row['start']:#x}, {row['end']:#x}) {row['bytes']} bytes {where}{symbol}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", type=Path, help="path to the rebuilt executable")
    parser.add_argument("--original", type=Path, default=None,
                        help="read this reference instead of the pinned original")
    parser.add_argument("--map", type=Path, help="candidate MAP for nearest-symbol attribution")
    parser.add_argument("--json", type=Path, help="write the complete report to this file")
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()
    try:
        original = args.original or ORIGINAL / TARGET["file"]
        if original.samefile(args.candidate):
            raise ValueError("the candidate must be a separate build output")
        expected = read_original() if args.original is None else original.read_bytes()
        actual = args.candidate.read_bytes()
        result, code = report(expected, actual, original, args.candidate, args.map)
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        if not args.quiet:
            display(result)
        return code
    except (OSError, ValueError, pefile.PEFormatError) as error:
        print(f"diff-exe: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
