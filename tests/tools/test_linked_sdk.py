"""Check SDK link diagnostics without linking or loading an executable."""

from dataclasses import replace
from struct import pack
from types import SimpleNamespace

import pytest

import check_directx as dx
from check_imports import Import, Tables
from linked_sdk import check_cpp_boundary, check_groups, check_region, cpp_boundary, dx_positions, unresolved
from sdk_order import check_linked_bytes


FIRST = (Import("A", 1), Import("B", 2))
SECOND = (Import(None, 9),)


def tables(iat, directory):
    names = b"\x01\0A\0\x02\0B\0a.dll\0b.dll\0"
    lookup = directory + 60
    strings = lookup + 20
    addresses = pack("<5I", strings, strings + 4, 0, 0x80000009, 0)
    first = pack("<5I", lookup, 0, 0, strings + 8, iat)
    second = pack("<5I", lookup + 12, 0, 0, strings + 14, iat + 12)
    return Tables(0x400000, iat, 0x400, directory, addresses, first + second + bytes(20),
                  addresses, names, {"a.dll": FIRST, "b.dll": SECOND})


TABLES = tables(0x2000, 0x3000)


@pytest.mark.parametrize("change", [
    None, "null marker", "null target", "body", "truncated", "directory", "short IAT", "empty IAT",
])
def test_cpp_boundary_is_independent_of_iat_rva(change):
    table = TABLES
    raw = bytes(table.file_offset) + table.iat + pack("<II", 0, 0x401000)
    if change == "null marker":
        raw = raw[:-8] + pack("<II", 1, 0x401000)
    if change == "null target":
        raw = raw[:-4] + bytes(4)
    if change == "body":
        raw = raw[:-9] + b"x" + raw[-8:]
    if change == "truncated":
        raw = raw[:-1]
    if change == "directory":
        table = replace(table, directory_rva=table.iat_rva + len(table.iat) + 4)
    if change == "short IAT":
        table = replace(table, iat=table.iat[:-1])
    if change == "empty IAT":
        table = replace(table, iat=b"")
    if change is None:
        assert cpp_boundary(table, raw) == cpp_boundary(table, None) == 0x402014
        assert cpp_boundary(tables(0x5000, 0x8000), None) == 0x405014
    else:
        with pytest.raises(ValueError):
            cpp_boundary(table, raw)


@pytest.mark.parametrize("change", [
    None, "extended", "wrong order", "missing", "duplicate", "public", "static symbol", "rva",
    "provider", "gap", "overlap", "wrong section", "size", "late", "misaligned", "zero", "too long",
    "missing name", "extra name", "incorrect target", "missing first",
])
def test_actual_iat_and_first_cpp_sentinel(tmp_path, change):
    table = tables(0x4000, 0x5000)
    raw = bytes(table.file_offset) + table.iat + pack("<II", 0, 0x401000)
    lines = [
        "0002:00000000 00000014H .idata$5 DATA",
        "0002:00000014 00000004H .CRT$XCA DATA",
        "0002:00000018 00000008H .CRT$XCU DATA",
        "Address Publics by Value Rva+Base Lib:Object",
        "0002:00000014 ___xc_a 00404014 libcmt:crt0init.obj",
        "Static symbols",
    ]
    if change == "extended":
        lines[2] = lines[2].replace("08H", "0cH")
    if change == "wrong order":
        lines[:2] = lines[1::-1]
    if change == "missing":
        del lines[0]
    if change == "duplicate":
        lines.insert(1, lines[0])
    if change == "public":
        lines[3] = ""
    if change == "static symbol":
        lines[4:] = lines[4:][::-1]
    if change == "rva":
        lines[4] = lines[4].replace("00404014", "00402014")
    if change == "provider":
        lines[4] = lines[4].replace("libcmt:", "")
    if change == "gap":
        lines[1] = lines[1].replace("14 ", "18 ")
    if change == "overlap":
        lines[2] = lines[2].replace("18 ", "14 ")
    if change == "wrong section":
        lines[0] = lines[0].replace("0002:", "0003:")
    if change == "size":
        lines[0] = lines[0].replace("14H", "10H")
    if change == "late":
        lines.append(lines.pop(2))
    if change == "misaligned":
        lines[2] = lines[2].replace("08H", "07H")
    if change == "zero":
        lines[2] = lines[2].replace("08H", "00H")
    if change == "too long":
        lines[2] = lines[2].replace("00000008H", "00001000H")
    if change == "missing name":
        del lines[4]
    if change == "extra name":
        lines.insert(4, lines[4])
    if change == "incorrect target":
        lines[4] = lines[4].replace(":00000014", ":00000018")
    if change == "missing first":
        del lines[2]
    path = tmp_path / "application.map"
    path.write_text("\n".join(lines))
    if change in (None, "extended"):
        check_cpp_boundary(path, table, raw)
    else:
        with pytest.raises(ValueError):
            check_cpp_boundary(path, table, raw)


def test_sdk_slot_order_and_offsets_are_independent_of_section_rvas():
    check_groups(TABLES, tables(0x4000, 0x5000))
    order = {"a.dll": FIRST[::-1], "b.dll": SECOND}
    with pytest.raises(ValueError, match="import order"):
        check_groups(TABLES, replace(TABLES, imports=order))


@pytest.mark.parametrize("changes", [
    {"base": 0x500000},
    {"iat_rva": 0x2010},
    {"directory_rva": 0x3020},
    {"lookup": TABLES.lookup[::-1]},
    {"descriptors": TABLES.descriptors[20:40] + TABLES.descriptors[:20] + bytes(20)},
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


def test_linked_name_order_can_differ_from_thunk_order():
    providers = {
        "a.dll": SimpleNamespace(symbols={FIRST[0]: "_A@0", FIRST[1]: "_B@0"}),
        "b.dll": SimpleNamespace(symbols={SECOND[0]: "_Ordinal@4"}),
    }
    order = {"a.dll": [1, 0], "b.dll": [0]}
    linked = tables(0x4000, 0x5000)
    names = linked.names[4:8] + linked.names[:4] + linked.names[8:]
    thunks = linked.iat[4:8] + linked.iat[:4] + linked.iat[8:]
    actual = replace(linked, names=names, iat=thunks, lookup=thunks)
    check_groups(TABLES, actual)
    check_linked_bytes(TABLES, actual, providers, order)
    with pytest.raises(ValueError, match="linked SDK bytes"):
        check_linked_bytes(TABLES, linked, providers, order)
    for key in ("iat", "lookup", "descriptors", "names"):
        data = getattr(actual, key)
        bad = replace(actual, **{key: data[:-1] + b"x"})
        with pytest.raises(ValueError, match=key):
            check_linked_bytes(TABLES, bad, providers, order)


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
