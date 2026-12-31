"""Decode the DOS stub's Rich header and compare the object counts of two files.

LINK records every object and library member it reads as one ``DanS`` entry
pair: a product identifier with its build number, and the number of objects of
that kind.  The entries are XOR encrypted with the key stored behind the
``Rich`` signature.  The counts are a fingerprint of the inputs that reached
the link, so two byte-identical executables must carry identical entries.
"""

import argparse
import json
import sys
from collections import OrderedDict
from dataclasses import dataclass
from pathlib import Path
from struct import pack, unpack_from

DANS = 0x536E6144
RICH = 0x68636952


@dataclass(frozen=True)
class Entry:
    prodid: int
    build: int
    count: int


def _find(raw: bytes) -> tuple[int, int, int]:
    """Return the key, the offset of ``DanS`` and the offset of ``Rich``."""
    if len(raw) < 0x40:
        raise ValueError("file is shorter than a DOS header")
    e_lfanew = unpack_from("<I", raw, 0x3C)[0]
    if not 0x40 <= e_lfanew <= len(raw) - 4:
        raise ValueError(f"e_lfanew {e_lfanew:#x} is outside the file")
    for rich in range(0x40, e_lfanew - 4, 4):
        if unpack_from("<I", raw, rich)[0] != RICH:
            continue
        key = unpack_from("<I", raw, rich + 4)[0]
        if key == 0:
            continue
        for start in range(0x40, rich, 4):
            if unpack_from("<I", raw, start)[0] ^ key == DANS:
                return key, start, rich
    raise ValueError("no Rich header between the DOS stub and the PE signature")


def decode(raw: bytes) -> dict:
    """Decode every entry in file order and aggregate the counts per kind."""
    key, start, rich = _find(raw)
    words = [unpack_from("<I", raw, offset)[0] ^ key for offset in range(start + 4, rich, 4)]
    if words[:3] != [0, 0, 0]:
        raise ValueError("the three reserved words after DanS are not zero")
    entries: list[Entry] = []
    index = 3
    while index + 1 < len(words):
        kind, count = words[index], words[index + 1]
        if kind == 0:
            break
        entries.append(Entry(kind >> 16, kind & 0xFFFF, count))
        index += 2
    padding = len(words) - index
    if any(words[index:]):
        raise ValueError("Rich header entries follow the padding")
    totals: "OrderedDict[tuple[int, int], int]" = OrderedDict()
    for entry in entries:
        totals[(entry.prodid, entry.build)] = totals.get((entry.prodid, entry.build), 0) + entry.count
    return {
        "e_lfanew": unpack_from("<I", raw, 0x3C)[0],
        "key": key,
        "dans_offset": start,
        "rich_offset": rich,
        "entry_count": len(entries),
        "padding_words": padding,
        "entries": [entry.__dict__ for entry in entries],
        "totals": [{"prodid": prodid, "build": build, "count": count}
                   for (prodid, build), count in sorted(totals.items())],
        "objects": sum(entry.count for entry in entries),
    }


def compare(expected: dict, actual: dict) -> dict:
    """List every object kind whose count differs between two decoded headers."""
    rows = []
    kinds = sorted({(row["prodid"], row["build"])
                    for side in (expected, actual) for row in side["totals"]})
    left = {(row["prodid"], row["build"]): row["count"] for row in expected["totals"]}
    right = {(row["prodid"], row["build"]): row["count"] for row in actual["totals"]}
    for prodid, build in kinds:
        rows.append({"prodid": prodid, "build": build,
                     "expected": left.get((prodid, build), 0),
                     "actual": right.get((prodid, build), 0),
                     "difference": right.get((prodid, build), 0) - left.get((prodid, build), 0)})
    return {
        "identical": expected["entries"] == actual["entries"],
        "totals_identical": not any(row["difference"] for row in rows),
        "expected_objects": expected["objects"],
        "actual_objects": actual["objects"],
        "e_lfanew": [expected["e_lfanew"], actual["e_lfanew"]],
        "entry_count": [expected["entry_count"], actual["entry_count"]],
        "differences": [row for row in rows if row["difference"]],
        "kinds": rows,
    }


def describe(header: dict | None) -> None:
    if header is None:
        print("  no Rich header")
        return
    print(f"  DanS@{header['dans_offset']:#x} Rich@{header['rich_offset']:#x} "
          f"key {header['key']:#010x} e_lfanew {header['e_lfanew']:#x} "
          f"entries {header['entry_count']} objects {header['objects']}")
    for row in header["totals"]:
        print(f"    prodid {row['prodid']:#06x} build {row['build']:5d} count {row['count']}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("expected", type=Path)
    parser.add_argument("actual", type=Path, nargs="?")
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    try:
        headers = []
        for path in (path for path in (args.expected, args.actual) if path is not None):
            try:
                headers.append(decode(path.read_bytes()))
            except ValueError as error:
                if path is args.expected:
                    raise
                print(f"rich-header: {path}: {error}", file=sys.stderr)
                headers.append(None)
        result = {"expected": headers[0], "actual": headers[1] if len(headers) > 1 else None}
        print(f"expected {args.expected}:")
        describe(headers[0])
        code = 0
        if len(headers) > 1:
            print(f"actual   {args.actual}:")
            describe(headers[1])
            if headers[1] is None:
                code = 2
            else:
                result["comparison"] = compare(headers[0], headers[1])
                if result["comparison"]["differences"]:
                    code = 1
                print(f"  {'OK identical entries' if result['comparison']['identical'] else 'FAIL'}: "
                      f"{result['comparison']['expected_objects']} expected objects, "
                      f"{result['comparison']['actual_objects']} actual objects, "
                      f"{len(result['comparison']['differences'])} kinds differ")
                for row in result["comparison"]["differences"]:
                    print(f"    prodid {row['prodid']:#06x} build {row['build']:5d} "
                          f"expected {row['expected']} actual {row['actual']} "
                          f"({row['difference']:+d})")
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        return code
    except (OSError, ValueError) as error:
        print(f"rich-header: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
