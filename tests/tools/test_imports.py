"""Exercise the import proof with small, synthetic PE32 and COFF inputs."""

import hashlib
import json
from dataclasses import replace
from struct import pack, pack_into

import pytest

import check_imports
from check_imports import Import, compare_tables, read_tables, short_import, verify_library


RVA = 0x1000
RAW = 0x200
DIRECTORY = 0x30
LOOKUP = DIRECTORY + 40
NAMES = LOOKUP + 12
DLL = "sample.dll"
ITEMS = (Import("Print", 7), Import(None, 23))


def image():
    data = bytearray(1024)
    data[:2] = b"MZ"
    pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    pack_into("<HHIIIHH", data, 0x84, 0x14C, 1, 0, 0, 0, 224, 0x102)
    optional = 0x98
    pack_into("<H", data, optional, 0x10B)
    pack_into("<III", data, optional + 28, 0x400000, 4096, RAW)
    pack_into("<II", data, optional + 56, 8192, RAW)
    pack_into("<I", data, optional + 92, 16)
    pack_into("<II", data, optional + 104, RVA + DIRECTORY, 40)
    pack_into("<II", data, optional + 192, RVA, 12)
    names = b"\x07\0Print\0sample.dll\0\0"
    pack_into("<8sIIIIIIHHI", data, optional + 224, b".rdata", NAMES + len(names),
              RVA, RAW, RAW, 0, 0, 0, 0, 0x40000040)
    for start in RAW, RAW + LOOKUP:
        pack_into("<III", data, start, RVA + NAMES, 0x80000017, 0)
    pack_into("<IIIII", data, RAW + DIRECTORY, RVA + LOOKUP, 0, 0, RVA + NAMES + 8, RVA)
    data[RAW + NAMES:RAW + NAMES + len(names)] = names
    return bytes(data)


def changed(offset, value):
    data = bytearray(image())
    pack_into("<I", data, offset, value)
    return bytes(data)


def record(kind=12, value=7, symbol="_Print@4", dll=DLL):
    payload = (symbol + "\0" + dll + "\0").encode("ascii")
    return pack("<HHHHIIHH", 0, 0xFFFF, 0, 0x14C, 0, len(payload), value, kind) + payload


def archive(*objects):
    data = b"!<arch>\n"
    for body in objects:
        name = DLL + "/"
        data += f"{name:<16}{0:<12}{0:<6}{0:<6}{0:<8}{len(body):<10}\x60\n".encode()
        data += body + (b"\n" if len(body) % 2 else b"")
    return data


def test_import_regions_are_complete_and_ordinals_are_not_names():
    tables = read_tables(image())
    assert tables.imports == {DLL: ITEMS}
    assert tables.iat == tables.lookup == image()[RAW:RAW + 12]
    assert tables.descriptors == image()[RAW + DIRECTORY:RAW + LOOKUP]
    assert tables.names == image()[RAW + NAMES:RAW + NAMES + 20]
    assert compare_tables(tables, tables)
    for key in ("iat", "descriptors", "lookup", "names"):
        assert not compare_tables(tables, replace(tables, **{key: getattr(tables, key)[:-1]}))
    for key in ("base", "file_offset", "iat_rva", "directory_rva"):
        assert not compare_tables(tables, replace(tables, **{key: getattr(tables, key) + 4}))


@pytest.mark.parametrize("offset,value", [
    (0x84, 0x18664), (0x98 + 96 + 11 * 8, 4), (0x98 + 108, 20),
    (0x98 + 192, RVA + 4), (0x98 + 196, 16), (0x98 + 196, 10),
    (RAW, RVA + NAMES + 1), (RAW, RVA - 4), (RAW + 4, 0x80010001),
    (RAW + 4, 0x80000000), (RAW + 4, 0), (RAW + 8, 0x80000018),
    (RAW + DIRECTORY, RVA + LOOKUP - 4), (RAW + DIRECTORY + 4, 1),
    (RAW + DIRECTORY + 8, 1), (RAW + DIRECTORY + 12, RVA + NAMES + 2),
    (RAW + DIRECTORY + 16, RVA + 4), (RAW + DIRECTORY + 20, 1),
    (RAW + LOOKUP + 4, 0x80000018), (RAW + LOOKUP + 8, 1),
    (RAW + NAMES + 16, 0x01006C6C), (RAW + NAMES + 16, 0x61616161),
])
def test_reject_invalid_import_layout(offset, value):
    with pytest.raises(ValueError):
        read_tables(changed(offset, value))


def test_import_types_preserve_stdcall_and_ordinal_rules():
    assert short_import(record()) == (DLL, ITEMS[0])
    assert short_import(record(kind=8)) == (DLL, Import("Print@4", 7))
    assert short_import(record(kind=4)) == (DLL, Import("_Print@4", 7))
    assert short_import(record(kind=0, value=23)) == (DLL, ITEMS[1])
    verify_library(archive(record(), record(kind=0, value=23)), DLL, ITEMS)


@pytest.mark.parametrize("body", [
    record()[:10], record()[:-1], record()[:-1] + b"!", record(kind=16),
    record(kind=13), record(kind=0, value=0), record(symbol="_"),
    record()[:6] + pack("<H", 0x8664) + record()[8:],
])
def test_invalid_short_import(body):
    with pytest.raises(ValueError):
        short_import(body)


@pytest.mark.parametrize("body", [
    archive(record(kind=8), record(kind=0, value=23)),
    archive(record(value=8), record(kind=0, value=23)),
    archive(record(), record(kind=0, value=22)),
    archive(record(), record(), record(kind=0, value=23)),
    archive(record(dll="different.dll"), record(kind=0, value=23)),
    archive(record(), record(kind=4, symbol="Other", value=23)),
])
def test_library_requires_the_exact_name_hint_or_ordinal(body):
    with pytest.raises(ValueError):
        verify_library(body, DLL, ITEMS)


def test_candidate_check_is_separate_and_uses_pinned_sdk_sources(tmp_path, monkeypatch):
    monkeypatch.setattr(check_imports, "ROOT", tmp_path)
    monkeypatch.setattr(check_imports, "ORIGINAL", tmp_path)
    monkeypatch.setattr(check_imports, "TARGET", {"file": "source.exe"})
    monkeypatch.setattr(check_imports, "read_original", image)
    monkeypatch.setenv("TH123_PLATFORM_LIB", str(tmp_path))
    original = tmp_path / "source.exe"
    original.write_bytes(image())
    raw = archive(record(), record(kind=0, value=23))
    digest = hashlib.sha256(raw).hexdigest()
    lib = tmp_path / "Sample.Lib"
    lib.write_bytes(raw)
    config = {DLL: {"file": "sample.lib", "sdk": "platform", "sha256": {digest: "fixture"}}}
    (tmp_path / "config").mkdir()
    (tmp_path / "config/imports.json").write_text(json.dumps(config))
    assert check_imports.check(None) == 0
    with pytest.raises(ValueError, match="descriptor list"):
        check_imports.verify_sources(read_tables(image()), {}, {})
    changed_config = {DLL: {**config[DLL], "sdk": "directx"}}
    check_imports.verify_sources(read_tables(image()), changed_config, {"directx": tmp_path})
    candidate = tmp_path / "linked.exe"
    candidate.write_bytes(changed(RAW + 16, 1))  # Outside both import regions.
    assert check_imports.check(candidate) == 0
    candidate.write_bytes(changed(RAW + NAMES, 0x72500008))  # Different hint.
    assert check_imports.check(candidate) == 1
    with pytest.raises(ValueError, match="separate"):
        check_imports.check(original)
    lib.write_bytes(raw + b"\0")
    with pytest.raises(ValueError, match="unrecognized"):
        check_imports.check(None)
    lib.unlink()
    with pytest.raises(ValueError, match="missing"):
        check_imports.check(None)
