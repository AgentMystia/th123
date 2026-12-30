"""Check VC8 import libraries against the retail PE32, optionally comparing another PE."""

import argparse
import hashlib
import json
import os
import sys
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path
from struct import Struct

import pefile

from check_exe import first_difference
from project import DEV, ORIGINAL, ROOT, TARGET, read_original
from runtime import members


DESCRIPTOR = Struct("<IIIII")
SHORT_IMPORT = Struct("<HHHHIIHH")
WORD = Struct("<H")
THUNK = Struct("<I")
ORDINAL = 0x80000000


@dataclass(frozen=True)
class Import:
    name: str | None
    value: int  # Ordinal when the name is absent, hint otherwise.


@dataclass(frozen=True)
class Tables:
    base: int
    iat_rva: int
    file_offset: int
    directory_rva: int
    iat: bytes
    descriptors: bytes
    lookup: bytes
    names: bytes
    imports: dict[str, tuple[Import, ...]]


def check_spans(spans: list[tuple[int, int]], start: int, end: int) -> None:
    cursor = start
    for left, right in sorted(spans):
        if left != cursor or right <= left:
            raise ValueError(f"overlap or gap in imports at RVA {cursor:#x}")
        cursor = right
    if cursor != end:
        raise ValueError(f"incomplete imports at RVA {cursor:#x}")


def read_tables(raw: bytes) -> Tables:
    """Read the unbound x86 layout directly. A named ordinal in pefile is still an ordinal."""
    with pefile.PE(data=raw, fast_load=True) as pe:
        header = pe.OPTIONAL_HEADER
        if pe.FILE_HEADER.Machine != 0x14C or header.Magic != 0x10B:
            raise ValueError("expected an i386 PE32 image")
        if len(header.DATA_DIRECTORY) < 14:
            raise ValueError("missing PE data directories")
        if any(header.DATA_DIRECTORY[i].Size or header.DATA_DIRECTORY[i].VirtualAddress
               for i in (11, 13)):
            raise ValueError("bound and delay imports are not part of this layout")
        sections = [s for s in pe.sections if s.Name.rstrip(b"\0") == b".rdata"]
        if len(sections) != 1:
            raise ValueError("expected one .rdata section")
        section = sections[0]
        start, size, pos = section.VirtualAddress, section.Misc_VirtualSize, section.PointerToRawData
        if (size > section.SizeOfRawData or pos + size > len(raw)
                or section.Characteristics != 0x40000040):
            raise ValueError("expected file-backed read-only .rdata")
        data = raw[pos:pos + size]
        directory, iat = header.DATA_DIRECTORY[1], header.DATA_DIRECTORY[12]
        records, first = directory.VirtualAddress, iat.VirtualAddress
        if (first != start or first % 4 or not iat.Size or iat.Size % 4
                or records % 4 or records < first + iat.Size
                or directory.Size < 2 * DESCRIPTOR.size or directory.Size % DESCRIPTOR.size):
            raise ValueError("unexpected import directory or IAT extent")
        lookup = records + directory.Size
        names = lookup + iat.Size
        if names >= start + size:
            raise ValueError("import directory extends outside .rdata")
        image_base = header.ImageBase

    def read(rva: int, length: int) -> bytes:
        if rva < start or rva + length > start + size:
            raise ValueError(f"import at RVA {rva:#x} outside .rdata")
        return data[rva - start:rva - start + length]

    strings, slots = [], []

    def string(rva: int, prefix: int = 0) -> str:
        if not names <= rva < start + size or rva % 2:
            raise ValueError(f"invalid import name RVA {rva:#x}")
        end = data.find(b"\0", rva + prefix - start) + start
        if end <= rva + prefix:
            raise ValueError(f"empty or unterminated import name at RVA {rva:#x}")
        after = (end + 2) & ~1
        if any(read(end, after - end)):
            raise ValueError(f"nonzero import name padding at RVA {end:#x}")
        strings.append((rva, after))
        return read(rva + prefix, end - rva - prefix).decode("ascii")

    terminator = lookup - DESCRIPTOR.size
    if any(read(terminator, DESCRIPTOR.size)):
        raise ValueError("missing import descriptor terminator")
    imports = {}
    dlls = set()
    for rva in range(records, terminator, DESCRIPTOR.size):
        original, stamp, forwarder, name, table = DESCRIPTOR.unpack(read(rva, DESCRIPTOR.size))
        dll = string(name)
        if (dll.lower() in dlls or stamp or forwarder or original != lookup + table - first
                or not first <= table < first + iat.Size or table % 4):
            raise ValueError(f"invalid import descriptor for {dll}")
        dlls.add(dll.lower())
        values = []
        location = table
        while True:
            if location >= first + iat.Size:
                raise ValueError(f"unterminated IAT for {dll}")
            word, = THUNK.unpack(read(location, THUNK.size))
            location += THUNK.size
            if not word:
                break
            if word & ORDINAL:
                if word & 0x7FFF0000 or not word & 0xFFFF:
                    raise ValueError(f"invalid ordinal for {dll}")
                item = Import(None, word & 0xFFFF)
            else:
                hint, = WORD.unpack(read(word, WORD.size))
                item = Import(string(word, WORD.size), hint)
            values.append(item)
        if not values or len({v.name or v.value for v in values}) != len(values):
            raise ValueError(f"empty or repeated import in {dll}")
        imports[dll] = tuple(values)
        slots.append((table, location))
    check_spans(slots, first, first + iat.Size)
    check_spans(strings, names, start + size)
    addresses, copies = read(first, iat.Size), read(lookup, iat.Size)
    if addresses != copies:
        raise ValueError("the import address table and lookup table disagree")
    return Tables(image_base, first, pos, records, addresses, read(records, directory.Size), copies,
                  read(names, start + size - names), imports)


def short_import(raw: bytes) -> tuple[str, Import]:
    """Decode x86 code records used by the pinned Platform and DirectX SDKs."""
    if len(raw) < SHORT_IMPORT.size:
        raise ValueError("truncated short import record")
    a, b, version, machine, _, length, value, kind = SHORT_IMPORT.unpack_from(raw)
    if ((a, b, version, machine) != (0, 0xFFFF, 0, 0x14C)
            or length != len(raw) - SHORT_IMPORT.size or kind not in (0, 4, 8, 12)):
        raise ValueError("invalid x86 code import header")
    parts = raw[SHORT_IMPORT.size:].split(b"\0")
    if len(parts) != 3 or not parts[0] or not parts[1] or parts[2]:
        raise ValueError("malformed import symbol or DLL name")
    symbol, dll = (p.decode("ascii") for p in parts[:2])
    if kind == 0:
        if not value:
            raise ValueError("invalid ordinal in import library")
        return dll, Import(None, value)
    if kind in (8, 12) and symbol.startswith(("_", "@", "?")):
        symbol = symbol[1:]
    if kind == 12:
        symbol = symbol.partition("@")[0]
    if not symbol:
        raise ValueError("empty import name")
    return dll, Import(symbol, value)


def verify_library(raw: bytes, dll: str, imports: tuple[Import, ...]) -> None:
    seen = set()
    targets = {i.name or i.value for i in imports}
    for member, body in members(raw):
        if body[:4] != b"\0\0\xff\xff":
            continue  # The archive also has regular COFF descriptor objects.
        name, item = short_import(body)
        if name != dll or member != dll:
            raise ValueError(f"unexpected import DLL in {dll}")
        if (item.name or item.value) in targets:
            if item not in imports:
                raise ValueError(f"wrong import hint in {dll}")
            if item in seen:
                raise ValueError(f"ambiguous import in {dll}")
            seen.add(item)
    if seen != set(imports):
        missing = next(item for item in imports if item not in seen)
        raise ValueError(f"missing {missing} in the library for {dll}")


def sdk_roots() -> dict[str, Path]:
    return {
        "platform": Path(os.environ.get("TH123_PLATFORM_LIB", DEV / "tools/msvc8-rtm/PlatformSDK/Lib")),
        "directx": Path(os.environ.get("TH123_DXSDK_LIB", DEV / "tools/dxsdk-apr2007/lib")),
    }


def libraries(config: dict, roots: dict[str, Path]) -> Iterator[tuple[str, Path, str, bytes]]:
    """Yield SDK archives in the reviewed descriptor order, after checking their hashes."""
    for dll, source in config.items():
        directory = roots[source["sdk"]]
        filenames = [p for p in directory.iterdir() if p.name.lower() == source["file"].lower()]
        if len(filenames) != 1:
            raise ValueError(f"missing or ambiguous library for {dll} in {directory}")
        path = filenames[0]
        raw = path.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        version = source["sha256"].get(digest)
        if not version:
            raise ValueError(f"unrecognized library {path}, SHA-256 {digest}")
        yield dll, path, version, raw


def verify_sources(tables: Tables, config: dict, roots: dict[str, Path]) -> None:
    if list(tables.imports) != list(config):
        raise ValueError("the import descriptor list differs from the reviewed library order")
    for dll, path, version, raw in libraries(config, roots):
        items = tables.imports[dll]
        verify_library(raw, dll, items)
        print(f"OK {dll}: {len(items)} imports from {path.name} ({version})")


def compare_tables(expected: Tables, actual: Tables) -> bool:
    passed = True
    for key in ("base", "iat_rva", "file_offset", "directory_rva"):
        a, b = getattr(expected, key), getattr(actual, key)
        if a != b:
            print(f"FAIL {key}: expected {a:#x}, got {b:#x}")
            passed = False
    for key in ("iat", "descriptors", "lookup", "names"):
        a, b = getattr(expected, key), getattr(actual, key)
        offset = first_difference(a, b)
        if offset is not None:
            print(f"FAIL {key}: first difference at +{offset:#x}, lengths {len(a)} and {len(b)}")
            passed = False
    return passed


def check(candidate: Path | None) -> int:
    retail = read_tables(read_original())
    config = json.loads((ROOT / "config/imports.json").read_text(encoding="utf-8"))
    verify_sources(retail, config, sdk_roots())
    count = sum(len(t) for t in retail.imports.values())
    ordinals = sum(i.name is None for t in retail.imports.values() for i in t)
    print(f"Retail SDK imports verified: {count - ordinals} by name, {ordinals} by ordinal")
    if candidate is None:
        return 0
    if candidate.samefile(ORIGINAL / TARGET["file"]):
        raise ValueError("the candidate must be a separate build output")
    actual = read_tables(candidate.read_bytes())
    if not compare_tables(retail, actual):
        return 1
    print("OK candidate import directories, tables and names match the retail image")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", nargs="?", type=Path, help="also check a linked th123.exe")
    try:
        return check(parser.parse_args().candidate)
    except (OSError, ValueError, pefile.PEFormatError) as error:
        print(f"check-imports: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
