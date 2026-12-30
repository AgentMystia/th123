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


def check_groups(expected: imports.Tables, actual: imports.Tables) -> list[str]:
    """Compare identities and extents. Slot order is reported separately."""
    if (actual.base != expected.base or list(actual.imports) != list(expected.imports)
            or any(len(getattr(actual, name)) != len(getattr(expected, name))
                   for name in ("iat", "descriptors", "lookup", "names"))):
        raise ValueError("SDK image has unexpected DLL order, image base or table lengths")
    different = []
    for dll, group in expected.imports.items():
        linked = actual.imports[dll]
        if len(linked) != len(group) or set(linked) != set(group):
            raise ValueError(f"unexpected import, hint or ordinal for {dll}")
        if linked != group:
            different.append(dll)
    return different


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

    def verify(self, image: Path, path: Path, log: Path, ordered_end: int) -> None:
        pending = unresolved(log, self.allowed)
        raw = image.read_bytes()
        linked = imports.read_tables(raw)
        different = check_groups(self.tables, linked)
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
        print(f"Different import slot order: {', '.join(different) or 'none'}")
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
    libs, providers = [], {}
    for dll, path, _, archive in imports.libraries(records, roots):
        libs.append(path)
        providers[dll] = import_library(path, archive, dll, baseline.imports[dll])
    thunks = reviewed_thunks(providers, baseline, entries, layout["thunks_sha256"], original)
    sdk = roots["directx"]
    dx_config = json.loads((config / "directx.json").read_text(encoding="utf-8"))
    order = [key for key, _ in dx.FORMATS]
    bodies = dx.raw_members(sdk / "dinput8.lib", dx_config["dinput8.lib"], set(order))
    bodies.update(dx.raw_members(sdk / "dxguid.lib", dx_config["dxguid.lib"], {dx.GUID_MEMBER}))
    paths = []
    parsed = {}
    for key in [*order, dx.GUID_MEMBER]:
        obj = work / Path(key).name
        parsed[key] = Object.parse(bodies[key])
        obj.write_bytes(bodies[key])
        paths.append(obj)
    allowed = {name for name in UNFINISHED if name in entries and entries[name].kind == "reference"}
    return LinkSDK(paths, libs, parsed, baseline, allowed, thunks)
