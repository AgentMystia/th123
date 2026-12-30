"""Check SDK link diagnostics without linking or loading an executable."""

from dataclasses import replace
from types import SimpleNamespace

import pytest

import check_directx as dx
from check_imports import Import, Tables
from linked_sdk import check_groups, check_region, dx_positions, unresolved


FIRST = (Import("A", 1), Import("B", 2))
SECOND = (Import(None, 9),)
TABLES = Tables(0x400000, 0x2000, 0x400, 0x3000, bytes(20), bytes(60), bytes(20), bytes(12),
                {"a.dll": FIRST, "b.dll": SECOND})


def test_sdk_slot_order_is_reported_separately_from_the_import_set():
    assert check_groups(TABLES, replace(TABLES, iat_rva=0x4000, directory_rva=0x5000)) == []
    order = {"a.dll": FIRST[::-1], "b.dll": SECOND}
    assert check_groups(TABLES, replace(TABLES, imports=order)) == ["a.dll"]


@pytest.mark.parametrize("changes", [
    {"base": 0x500000},
    {"iat": b""},
    {"lookup": b""},
    {"descriptors": b""},
    {"names": b""},
    {"imports": {"b.dll": SECOND, "a.dll": FIRST}},
    {"imports": {"a.dll": FIRST}},
    {"imports": {"a.dll": FIRST, "b.dll": (Import(None, 7),)}},
    {"imports": {"a.dll": FIRST, "b.dll": (Import("X", 9),)}},
    {"imports": {"a.dll": (Import("A", 0), FIRST[1]), "b.dll": SECOND}},
    {"imports": {"a.dll": FIRST + FIRST, "b.dll": SECOND}},
])
def test_sdk_checks_every_hint_ordinal_and_group_extent(changes):
    with pytest.raises(ValueError, match="unexpected"):
        check_groups(TABLES, replace(TABLES, **changes))


WARNING = "diagnostic.exe : warning LNK4088: image being generated due to /FORCE option"
MISSING = 'a.obj : error LNK2001: unresolved external symbol "void __cdecl f(void)" (?f@@YAXXZ)'
CALL = MISSING.replace("LNK2001", "LNK2019") + ' referenced in function "g" (?g@@YAXXZ)'


def test_unresolved_references_are_checked_by_exact_mangled_name(tmp_path):
    path = tmp_path / "application.log"
    path.write_text("")
    assert unresolved(path, set()) == set()
    path.write_text("\n".join((CALL, MISSING, WARNING)))
    assert unresolved(path, {"?f@@YAXXZ"}) == {"?f@@YAXXZ"}
    with pytest.raises(ValueError, match="unexpected"):
        unresolved(path, {"?g@@YAXXZ"})


@pytest.mark.parametrize("log", [
    MISSING, WARNING, MISSING + "\n" + WARNING + "\n" + WARNING,
    MISSING.replace("LNK2001", "LNK2005") + "\n" + WARNING,
    MISSING.replace("(?f@@YAXXZ)", "(_unknown@4)") + "\n" + WARNING,
    MISSING + " trailing text\n" + WARNING, "error LNK2019: other message",
])
def test_unrelated_or_incomplete_link_errors_are_fatal(tmp_path, log):
    path = tmp_path / "application.log"
    path.write_text(log)
    with pytest.raises(ValueError):
        unresolved(path, {"?f@@YAXXZ"})


def map_lines():
    names = [(name, "dxguid.obj") for name in sorted(dx.GUIDS)]
    names.extend((name, member.split("/")[-1]) for member, name in dx.FORMATS)
    return [f" 0002:{i:08x} {name} {0x402000 + i:08x} {owner}\n"
            for i, (name, owner) in enumerate(names)]


def test_all_directx_names_must_be_public_and_owned_by_the_sdk(tmp_path):
    path = tmp_path / "application.map"
    lines = map_lines()
    path.write_text("".join(lines))
    entries = dx_positions(path, 0x400000, 0x2000)
    assert len(entries) == len(dx.GUIDS) + len(dx.FORMATS)
    assert entries[sorted(dx.GUIDS)[0]].address == 0x402000
    raw = "".join(lines)
    for change in (raw + lines[0], raw[len(lines[0]):], "Static symbols\n" + raw,
                   raw.replace("0002:", "0001:"), raw.replace("00402000", "00402001"),
                   raw.replace("dxguid.obj", "other.obj"), raw.replace("dilib5.obj", "dilib2.obj")):
        path.write_text(change)
        with pytest.raises(ValueError, match="SDK|missing DirectX"):
            dx_positions(path, 0x400000, 0x2000)


def test_directx_region_is_file_backed_and_inside_the_section():
    section = SimpleNamespace(VirtualAddress=0x1000, PointerToRawData=4,
                              Misc_VirtualSize=4, SizeOfRawData=5)
    raw = b"abcd12345"
    check_region(raw, section, 0x400000, 0x401000, b"1234")
    for addr, data in [(0x400fff, b"d"), (0x401000, b"12345"), (0x401002, b"43")]:
        with pytest.raises(ValueError, match="DirectX bytes"):
            check_region(raw, section, 0x400000, addr, data)
    section.SizeOfRawData = 3
    with pytest.raises(ValueError, match="DirectX bytes"):
        check_region(raw, section, 0x400000, 0x401000, b"1234")
