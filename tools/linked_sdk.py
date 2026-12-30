"""Verify the actual SDK contributions in VC8's temporary application image."""

import json
import re
from dataclasses import dataclass
from pathlib import Path

import pefile

import check_directx as dx
import check_imports as imports
import import_layout
from coff import Object
from compare import Entry
from import_thunks import ImportThunks, import_library, reviewed_thunks
from project import ROOT
from retail import Retail
from sdk_order import check_index, check_linked_bytes, ordered_libraries

# Each is still a reference in the address book. No substitute is linked for it.
UNFINISHED = {
    "?RegisterArchive@@YI_NPBD@Z",
    "?OpenPackageFile@@YGPAXPBDPAK1@Z",
    "?Read@CPackageFileReader@@UAE_NPAXK@Z",
    "?ReadConverted@TextResource@@AAE_NPBD@Z",
    "?Update@AliceObject@@UAEXXZ",
}


def unresolved(log: Path, allowed: set[str]) -> set[str]:
    """Allow only known undecorated diagnostics followed by the exact C++ symbol."""
    found = set()
    forced = 0
    for line in log.read_text(encoding="cp932", errors="replace").splitlines():
        if "LNK4088:" in line:
            forced += 1
        if not re.search(r"\berror LNK\d+:", line):
            continue
        match = re.search(r'error LNK(?:2001|2019): unresolved external symbol "[^"]+" '
                          r'\((\?[^()\s]+)\)(?: referenced in function .+)?$', line)
        if not match or match[1] not in allowed:
            raise ValueError(f"unexpected SDK link error: {line}")
        found.add(match[1])
    if forced != int(bool(found)):
        raise ValueError("missing or unexplained forced-link warning")
    return found


def check_groups(expected: imports.Tables, actual: imports.Tables) -> None:
    """Require each import in its retail slot even when the two regions move."""
    if (actual.base != expected.base or list(actual.imports) != list(expected.imports)
            or any(len(getattr(actual, name)) != len(getattr(expected, name))
                   for name in ("iat", "descriptors", "lookup", "names"))
            or actual.iat != actual.lookup):
        raise ValueError("SDK image has unexpected DLL order, image base or table lengths")
    for i, (dll, group) in enumerate(expected.imports.items()):
        if actual.imports[dll] != group:
            raise ValueError(f"unexpected SDK import order, hint or ordinal for {dll}")
        offset = i * imports.DESCRIPTOR.size
        # read_tables has checked the name pointer, null slots and all raw
        # words. Verify where each DLL starts within both arrays as well.
        lookup, _, _, _, iat = imports.DESCRIPTOR.unpack_from(actual.descriptors, offset)
        old_lookup, _, _, _, old_iat = imports.DESCRIPTOR.unpack_from(expected.descriptors, offset)
        if (iat - actual.iat_rva != old_iat - expected.iat_rva
                or lookup - actual.directory_rva != old_lookup - expected.directory_rva):
            raise ValueError(f"unexpected SDK table offset for {dll}")


def cpp_boundary(table: imports.Tables, raw: bytes | None) -> int:
    """The IAT is followed by the null C++ sentinel and the first real pointer."""
    length = len(table.iat)
    if not length or length % 4 or table.iat_rva + length + 8 > table.directory_rva:
        raise ValueError("invalid IAT extent before C++ initializers")
    if raw is not None:
        start = table.file_offset
        data = raw[start:start + length + 8]
        if (len(data) != length + 8 or data[:-4] != table.iat + bytes(4)
                or data[-4:] == bytes(4)):
            raise ValueError("invalid C++ sentinel or first pointer after the IAT")
    return table.base + table.iat_rva + length


def check_cpp_boundary(path: Path, table: imports.Tables, raw: bytes) -> None:
    """Check the three consecutive MAP ranges at the start of .rdata."""
    address = cpp_boundary(table, raw)
    size = len(table.iat)
    expected = [
        ["0002:00000000", f"{size:08x}H", ".idata$5", "DATA"],
        [f"0002:{size:08x}", "00000004H", ".CRT$XCA", "DATA"],
    ]
    public = static = seen = False
    first = None
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Address", "Publics", "by", "Value"]:
            public = True
        elif fields == ["Static", "symbols"]:
            static = True
        elif len(fields) >= 3 and fields[2] in (".idata$5", ".CRT$XCA"):
            if public or static or not expected or expected.pop(0) != fields:
                raise ValueError("incorrect IAT or C++ sentinel MAP range")
        elif len(fields) >= 3 and fields[2] == ".CRT$XCU":
            if (public or static or expected or first is not None
                    or fields[0] != f"0002:{size + 4:08x}" or fields[3:] != ["DATA"]
                    or not re.fullmatch(r"[0-9a-f]{8}H", fields[1])):
                raise ValueError("incorrect first C++ initializer MAP range")
            first = int(fields[1][:-1], 16)
            if not first or first % 4 or table.iat_rva + size + 4 + first > table.directory_rva:
                raise ValueError("invalid first C++ initializer extent")
        elif len(fields) >= 2 and fields[1] == "___xc_a":
            if (not public or static or seen or fields !=
                    [f"0002:{size:08x}", "___xc_a", f"{address:08x}", "libcmt:crt0init.obj"]):
                raise ValueError("incorrect ___xc_a symbol after the IAT")
            seen = True
    if expected or first is None or not seen:
        raise ValueError("missing IAT or C++ initializer MAP range")
    print(f"Verified {size} B IAT followed by ___xc_a and the first C++ pointer at .rdata+{size + 4:#x}")


def dx_positions(path: Path, base: int, rdata_rva: int) -> dict[str, Entry]:
    """Tie each GUID and format to its SDK object and .rdata offset."""
    owners = dict.fromkeys(dx.GUIDS, Path(dx.GUID_MEMBER).name)
    owners.update({symbol: Path(member).name for member, symbol in dx.FORMATS})
    found = {}
    static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields == ["Static", "symbols"]:
            static = True
        if len(fields) < 2 or fields[1] not in owners:
            continue
        name = fields[1]
        if (static or name in found or len(fields) != 4 or fields[-1] != owners[name]
                or not re.fullmatch("0002:[0-9a-fA-F]{8}", fields[0])
                or not re.fullmatch("[0-9a-fA-F]{8}", fields[2])
                or int(fields[2], 16) != base + rdata_rva + int(fields[0][5:], 16)):
            raise ValueError(f"unexpected SDK provider or address for {name}")
        found[name] = Entry(int(fields[2], 16), 0, "reference", name, "sdk")
    if found.keys() != owners.keys():
        raise ValueError("missing DirectX format or GUID in the application MAP")
    return found


def check_region(raw: bytes, section, base: int, address: int, expected: bytes) -> None:
    offset = address - base - section.VirtualAddress
    pos = section.PointerToRawData + offset
    if (offset < 0 or offset + len(expected) > min(section.Misc_VirtualSize, section.SizeOfRawData)
            or raw[pos:pos + len(expected)] != expected):
        raise ValueError(f"incorrect or missing DirectX bytes at {address:#x}")


@dataclass(frozen=True)
class LinkSDK:
    objects: list[Path]
    libraries: list[Path]
    inputs: dict[str, Object]
    tables: imports.Tables
    allowed: set[str]
    thunks: ImportThunks
    order: dict[str, list[int]]

    def verify(self, image: Path, path: Path, log: Path, ordered_end: int) -> None:
        pending = unresolved(log, self.allowed)
        raw = image.read_bytes()
        linked = imports.read_tables(raw)
        check_groups(self.tables, linked)
        check_cpp_boundary(path, linked, raw)
        check_linked_bytes(self.tables, linked, self.thunks.libraries, self.order)
        entries = dx_positions(path, linked.base, linked.iat_rva)
        # The SDK's .text data follows the last /ORDER input. The first
        # DIDATAFORMAT has a private device order table before its public name.
        start = (ordered_end + 15) & ~15
        member, name = dx.FORMATS[0]
        offset, _, _ = dx.format_sections(self.inputs[member], name, start)
        data = entries[name].address - offset
        text, rdata = dx.rebuild(self.inputs, self.inputs[dx.GUID_MEMBER], entries, start, data)
        if (data % 8 or data < linked.base + linked.iat_rva + len(linked.iat)
                or data + len(rdata) > linked.base + linked.directory_rva):
            raise ValueError("DirectX data overlaps the import regions or has incorrect alignment")
        with pefile.PE(data=raw, fast_load=True) as pe:
            if (len(pe.sections) < 2 or pe.sections[0].Name.rstrip(b"\0") != b".text"
                    or not pe.sections[0].IMAGE_SCN_CNT_CODE
                    or pe.sections[1].Name.rstrip(b"\0") != b".rdata"):
                raise ValueError("expected .text and .rdata first in the SDK application")
            self.thunks.verify(Retail(raw), path, linked, pe.sections[0].VirtualAddress)
            check_region(raw, pe.sections[0], linked.base, start, text)
            check_region(raw, pe.sections[1], linked.base, data, rdata)
        count = sum(len(group) for group in linked.imports.values())
        print(f"Linked SDK: {len(linked.imports)} DLLs, {count} imports, "
              f"{len(text) + len(rdata)} DirectX bytes at linked addresses")
        differences = sum(a != b for a, b in zip(self.tables.names, linked.names))
        print(f"Verified descriptor order and {count} SDK import slots in retail order")
        print(f"Linked IAT RVA {linked.iat_rva:#x}, import directory RVA {linked.directory_rva:#x}")
        print(f"{differences} of {len(linked.names)} bytes differ in the linked hint/name area")
        print(f"Unresolved application symbols ({len(pending)}): {', '.join(sorted(pending)) or 'none'}")


def link_sdk(work: Path, entries: dict[str, Entry], snapshot: Path | None,
             original: Retail | None) -> LinkSDK:
    """Select original SDK members in their reviewed order, with no forced imports."""
    config = ROOT / "config"
    roots = imports.sdk_roots()
    records = json.loads((config / "imports.json").read_text(encoding="utf-8"))
    layout = json.loads((config / "import_layout.json").read_text(encoding="utf-8"))
    if snapshot is not None:
        baseline = import_layout.rebuild(records, layout,
                                         json.loads(snapshot.read_text(encoding="utf-8")), roots)
    elif original is not None:
        baseline = imports.read_tables(original.data)
    else:
        raise ValueError("SDK check requires the original image or a snapshot")
    boundary = cpp_boundary(baseline, original.data if original is not None else None)
    if entries.get("___xc_a") != Entry(boundary, 4, "literal", "___xc_a", "runtime"):
        raise ValueError("original ___xc_a does not immediately follow the IAT")
    sources, providers = {}, {}
    for dll, path, _, archive in imports.libraries(records, roots):
        sources[dll] = path
        providers[dll] = import_library(path, archive, dll, baseline.imports[dll])
        check_index(archive, dll, providers[dll])
    order = json.loads((config / "sdk_order.json").read_text(encoding="utf-8"))
    libs = ordered_libraries(work, sources, providers, baseline.imports, order)
    thunks = reviewed_thunks(providers, baseline, entries, layout["thunks_sha256"], original)
    sdk = roots["directx"]
    dx_config = json.loads((config / "directx.json").read_text(encoding="utf-8"))
    formats = [key for key, _ in dx.FORMATS]
    bodies = dx.raw_members(sdk / "dinput8.lib", dx_config["dinput8.lib"], set(formats))
    bodies.update(dx.raw_members(sdk / "dxguid.lib", dx_config["dxguid.lib"], {dx.GUID_MEMBER}))
    paths = []
    parsed = {}
    for key in [*formats, dx.GUID_MEMBER]:
        obj = work / Path(key).name
        parsed[key] = Object.parse(bodies[key])
        obj.write_bytes(bodies[key])
        paths.append(obj)
    allowed = {name for name in UNFINISHED if name in entries and entries[name].kind == "reference"}
    return LinkSDK(paths, libs, parsed, baseline, allowed, thunks, order)
