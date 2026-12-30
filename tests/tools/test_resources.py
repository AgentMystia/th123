"""Resource assembly is independent of the reference PE and of source order."""

from struct import pack, unpack_from
from types import SimpleNamespace

import pytest

import resources as rc


def record(key, data):
    kind, name, language = key
    return (pack("<IIHHHHIHHII", len(data), 32, 0xffff, kind, 0xffff, name, 0, 0, language, 0, 0)
            + data + bytes(-len(data) % 4))


NULL = record((0, 0, 0), b"")
ITEMS = {rc.ICON: b"dib", rc.GROUP: b"group", rc.MANIFEST: b"xml"}
COMPILED = NULL + b"".join(record(k, v) for k, v in reversed(list(ITEMS.items())))


def test_resource_directory_contains_sorted_numeric_ids_and_real_rvas():
    entries = rc.records(COMPILED)
    assert entries == ITEMS
    data = rc.section(entries, 0x7000)
    assert data == rc.section(ITEMS, 0x7000)
    assert unpack_from("<IIHHHH", data) == (0, 0, 4, 0, 0, 3)
    assert [unpack_from("<II", data, 16 + i * 8) for i in range(3)] == [
        (3, 0x80000028), (14, 0x80000040), (24, 0x80000058)]
    assert unpack_from("<II", data, 80) == (112, 0x80000088)
    assert unpack_from("<II", data, 176) == (1033, 216)
    assert unpack_from("<IIII", data, 184) == (0x70e8, 3, 1252, 0)
    assert unpack_from("<IIII", data, 200) == (0x70ec, 5, 1252, 0)
    assert unpack_from("<IIII", data, 216) == (0x70f4, 3, 1252, 0)
    assert data[232:] == b"dibPgroupPADxmlP"


def test_sibling_names_and_languages_share_parents():
    data = rc.section({(14, 2, 1033): b"a", (14, 1, 1041): b"b", (14, 1, 1033): b"c"}, 0x3000)
    assert unpack_from("<II", data, 16) == (14, 0x80000018)
    assert unpack_from("<IIII", data, 40) == (1, 0x80000038, 2, 0x80000058)
    assert unpack_from("<IIII", data, 72) == (1033, 112, 1041, 128)
    assert data[160:] == b"cPADbPADaPAD"


@pytest.mark.parametrize("invalid", [
    b"", COMPILED[32:], COMPILED[:-1], COMPILED + b"x",
    COMPILED[:-1] + b"X", COMPILED + record(rc.ICON, b"extra"),
    COMPILED + record((3, 1, 0), b"wrong language"), COMPILED + record((1, 1, 1), b""),
    COMPILED[:8] + b"\0\0" + COMPILED[10:],
])
def test_invalid_win32_records(invalid):
    with pytest.raises(ValueError):
        rc.records(invalid)


@pytest.mark.parametrize("key, rva", [
    ((3, 1), 0), ((-1, 1, 0), 0), ((1, 65536, 0), 0),
    (rc.ICON, -1), (rc.ICON, 0xffffffc0),
])
def test_invalid_extent(key, rva):
    with pytest.raises(ValueError):
        rc.section({key: b"icon"}, rva)


def test_check_rejects_changes_in_directory_payload_and_file_padding(monkeypatch):
    data = rc.section(ITEMS, rc.RESOURCE_RVA)
    raw = data + rc.padding(-len(data) % rc.FILE_ALIGNMENT)
    directory = SimpleNamespace(VirtualAddress=rc.RESOURCE_RVA, Size=len(data))
    header = SimpleNamespace(DATA_DIRECTORY={2: directory}, FileAlignment=rc.FILE_ALIGNMENT)
    target = SimpleNamespace(Name=b".rsrc\0\0\0", VirtualAddress=rc.RESOURCE_RVA,
                             Misc_VirtualSize=len(data), SizeOfRawData=len(raw))
    pe = SimpleNamespace(OPTIONAL_HEADER=header, sections=[target])
    monkeypatch.setattr(rc.pefile, "PE", lambda *args, **kw: pe)
    target.get_data = lambda: raw
    rc.check(b"", data)
    for offset in [0, 184, 232, len(data) - 1, len(raw) - 1]:
        changed = bytearray(raw)
        changed[offset] ^= 1
        target.get_data = lambda: changed
        with pytest.raises(ValueError, match=f"[+]{offset:#x}"):
            rc.check(b"", data)
    target.Misc_VirtualSize -= 1
    with pytest.raises(ValueError, match="layout"):
        rc.check(b"", data)
