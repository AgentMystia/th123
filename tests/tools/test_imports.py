"""Exercise the import proof with small, synthetic PE32 and COFF inputs."""

import hashlib
import json
from dataclasses import replace
from pathlib import Path
from struct import pack, pack_into

import pytest

import check_imports
import import_layout as layout
import import_thunks as thunks
import sdk_order
from check_imports import Import, compare_tables, read_tables, short_import, verify_library
from compare import Entry
from runtime import members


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


def import_layout_fixture():
    data = archive(record(), record(kind=0, value=23, symbol="_ByNumber@8"))
    wanted = {"Print", "ByNumber"}
    symbols = layout.select_imports(DLL, data, wanted)
    slots = {"Print": 0x401000, "ByNumber": 0x401004}
    return slots, {DLL: symbols}, {DLL: {"initial": ["Print"]}}


def test_rebuild_from_short_coff_members():
    slots, groups, names = import_layout_fixture()
    got = layout.assemble(0x400000, RVA, RVA + DIRECTORY, slots, groups, names)
    # Only this small fixture has .rdata at a file offset different from its RVA.
    assert replace(got, file_offset=RAW) == read_tables(image())


def test_rebuild_dll_order_and_second_pass_are_independent():
    # Descriptor order, alphabetic IAT order, and the order of hint/name
    # records are intentionally different. The ordinal contributes no name.
    slots = {"More": 0x401000, "First": 0x401008, "Later": 0x40100C, "Number": 0x401010}
    groups = {
        "z.dll": {"Later": Import("Later", 91), "First": Import("First", 42), "Number": Import(None, 2)},
        "a.dll": {"More": Import("More", 32)},
    }
    order = {"z.dll": {"initial": ["First"], "remaining": ["Later"]}, "a.dll": {"initial": ["More"]}}
    data = layout.assemble(0x400000, RVA, 0x1100, slots, groups, order)
    assert list(data.imports) == ["z.dll", "a.dll"]
    assert data.imports["z.dll"] == (Import("First", 42), Import("Later", 91), Import(None, 2))
    assert data.lookup == data.iat == pack("<6I", 0x1162, 0, 0x1154, 0x1170, 0x80000002, 0)
    assert data.descriptors == (pack("<5I", 0x1144, 0, 0, 0x115C, 0x1008)
                                + pack("<5I", 0x113C, 0, 0, 0x116A, 0x1000) + bytes(20))
    assert data.names == b"*\0First\0z.dll\0 \0More\0\0a.dll\0[\0Later\0"


@pytest.mark.parametrize("order", [
    {}, {DLL: {}}, {DLL: {"initial": []}}, {DLL: {"initial": "Print"}},
    {DLL: {"initial": ["ByNumber"]}}, {DLL: {"initial": ["Print", "Other"]}},
    {DLL: {"initial": ["Print"], "remaining": ["Print"]}},
    {DLL: {"initial": ["Print"], "remain": []}},
])
def test_rebuild_rejects_wrong_name_membership(order):
    slots, groups, _ = import_layout_fixture()
    with pytest.raises(ValueError):
        layout.assemble(0x400000, RVA, RVA + DIRECTORY, slots, groups, order)


@pytest.mark.parametrize("slots", [
    {}, {"Print": 0x401000}, {"Print": 0x401000, "ByNumber": 0x401000},
    {"Print": 0x401004, "ByNumber": 0x401008}, {"Print": 0x401000, "ByNumber": 0x401008},
])
def test_rebuild_requires_each_slot_once_with_no_gaps(slots):
    _, groups, order = import_layout_fixture()
    with pytest.raises(ValueError):
        layout.assemble(0x400000, RVA, RVA + DIRECTORY, slots, groups, order)


@pytest.mark.parametrize("first,directory", [(0, 0x1030), (0x1001, 0x1030), (0x1000, 0x1031),
                                             (0x1000, 0x1008), (0x1000, 0xFFFFFFFC)])
def test_rebuild_rejects_overlapping_or_invalid_rvas(first, directory):
    slots, groups, order = import_layout_fixture()
    with pytest.raises(ValueError):
        layout.assemble(0x400000, first, directory, slots, groups, order)


@pytest.mark.parametrize("raw", [
    archive(record(), record()), archive(record(dll="other.dll")),
    archive(record(kind=0, value=7, symbol="_ByNumber")),
    archive(record(kind=0, value=8, symbol="_ByNumber@4"), record(kind=0, value=8, symbol="_Other@4")),
])
def test_rebuild_rejects_ambiguous_or_malformed_members(raw):
    with pytest.raises(ValueError):
        layout.select_imports(DLL, raw, {"Print", "ByNumber", "Other"})


def test_import_snapshot_uses_no_original_and_checks_all_parts(tmp_path, monkeypatch, capsys):
    slots, _, order = import_layout_fixture()
    tables = read_tables(image())
    sig = layout.TARGET["sha256"]
    archive_data = archive(record(), record(kind=0, value=23, symbol="_ByNumber@8"))
    (tmp_path / "sample.lib").write_bytes(archive_data)
    config = {DLL: {"sdk": "platform", "file": "sample.lib",
                    "sha256": {hashlib.sha256(archive_data).hexdigest(): "fixture"}}}
    snapshot = {"target_sha256": sig, "imports": {n: f"{a:08x}" for n, a in slots.items()}}
    digests = {k: hashlib.sha256(getattr(tables, k)).hexdigest()
               for k in ("iat", "lookup", "descriptors", "names")}
    recipe = {"target_sha256": sig, "iat_rva": "00001000", "directory_rva": "00001030",
              "sha256": digests, "name_order": order}
    roots = {"platform": tmp_path}
    monkeypatch.setattr(layout, "ROOT", tmp_path)
    monkeypatch.setattr(layout, "sdk_roots", lambda: roots)
    monkeypatch.setattr(layout, "read_original", lambda: pytest.fail("unexpected PE access"))
    (tmp_path / "config").mkdir()
    for name, data in [("imports", config), ("verified", snapshot), ("import_layout", recipe)]:
        (tmp_path / "config" / (name + ".json")).write_text(json.dumps(data))
    layout.check(True)
    assert "2 imports, 84 bytes" in capsys.readouterr().out
    for key in digests:
        corrupt = {**recipe, "sha256": {**digests, key: "00" * 32}}
        with pytest.raises(ValueError, match=key):
            layout.rebuild(config, corrupt, snapshot, roots)
    with pytest.raises(ValueError, match="target"):
        layout.rebuild(config, recipe, {**snapshot, "target_sha256": "00" * 32}, roots)


IMPORT_MAP = r""" 0001:00000070 _ByNumber@8 00402070 f sample:sample.dll
 0002:00000000 __imp__Print@4 00401000 sample:sample.dll
 0002:00000004 __imp__ByNumber@8 00401004 sample:sample.dll
 0002:00000008 \177sample_NULL_THUNK_DATA 00401008 sample:sample.dll
 0002:00000030 __IMPORT_DESCRIPTOR_sample 00401030 sample:sample.dll
 0002:00000044 __NULL_IMPORT_DESCRIPTOR 00401044 sample:sample.dll
"""


def thunk_fixture():
    data = archive(record(), record(kind=0, value=23, symbol="_ByNumber@8"))
    lib = thunks.import_library(Path("sample.lib"), data, DLL, ITEMS)
    return read_tables(image()), {DLL: lib}, {"_ByNumber@8": 0x403000}


def test_link_inputs_use_the_original_members_and_keep_the_full_archive(tmp_path):
    tables, sources, _ = thunk_fixture()
    original = tmp_path / "sample.lib"
    data = archive(*sources[DLL].records.values())
    original.write_bytes(data)
    paths = sdk_order.ordered_libraries(tmp_path, {DLL: original}, sources, tables.imports, {DLL: [1, 0]})
    assert len(paths) == 3 and paths[-1] == original and original.read_bytes() == data
    assert paths[0].parent != paths[1].parent
    for path, item in zip(paths[:-1], ITEMS[::-1]):
        assert path.name == original.name
        raw = path.read_bytes()
        assert list(members(raw)) == [(DLL, sources[DLL].records[item])]
        # Check both linker indices independently of the archive writer.
        name = sources[DLL].symbols[item].encode("ascii")
        names = b"".join(k + b"\0" for k in sorted((name, b"__imp_" + name)))
        first = raw[68:68 + int(raw[56:66])]
        second_start = 68 + len(first) + len(first) % 2
        start = second_start + 60
        second = raw[start:start + int(raw[second_start + 48:second_start + 58])]
        offset = start + len(second) + len(second) % 2
        assert first == pack(">III", 2, offset, offset) + names
        assert second == pack("<IIIHH", 1, offset, 2, 1, 1) + names
        assert raw[offset:offset + 16].rstrip() == b"sample.dll/"
        sdk_order.check_index(raw, DLL, thunks.import_library(original, raw, DLL, (item,)))


@pytest.mark.parametrize("order", [
    {}, [], {DLL: [1]}, {DLL: [0, 0]}, {DLL: [0, True]}, {DLL: [-1, 0]},
    {DLL: [1, 2]}, {DLL: [0, 1], "other.dll": []}, {DLL: "01"},
])
def test_reject_partial_or_invalid_import_permutations(tmp_path, order):
    tables, sources, _ = thunk_fixture()
    with pytest.raises(ValueError, match="order|permutation"):
        sdk_order.ordered_libraries(tmp_path, {DLL: Path("sample.lib")}, sources, tables.imports, order)


@pytest.mark.parametrize("error", ["owner", "record", "symbol", "extra", "truncated", "readback"])
def test_reject_unverified_sdk_members(tmp_path, monkeypatch, error):
    tables, sources, _ = thunk_fixture()
    lib = sources[DLL]
    if error == "owner":
        sources[DLL] = replace(lib, owner="other:sample.dll")
    if error == "record":
        lib.records[ITEMS[0]] = record(value=8)
    if error == "symbol":
        lib.symbols[ITEMS[0]] = "_Other@4"
    if error == "extra":
        lib.records[Import(None, 42)] = record(kind=0, value=42)
    if error == "truncated":
        del lib.symbols[ITEMS[1]]
    if error == "readback":
        read = Path.read_bytes
        monkeypatch.setattr(Path, "read_bytes", lambda p: read(p)[:-2])
    with pytest.raises(ValueError, match="SDK"):
        sdk_order.ordered_libraries(tmp_path, {DLL: Path("sample.lib")}, sources, tables.imports, {DLL: [0, 1]})


@pytest.mark.parametrize("error", ["missing", "offset", "index", "alias", "length", "owner", "body"])
def test_both_linker_names_must_select_the_intact_sdk_record(error):
    _, sources, _ = thunk_fixture()
    data = sdk_order.import_archive(DLL, sources[DLL], ITEMS[0])
    lib = thunks.import_library(Path("sample.lib"), data, DLL, (ITEMS[0],))
    if error == "missing":
        data = archive(record())
    if error == "offset":
        data = data[:76] + pack(">I", 0) + data[80:]
    if error == "index":
        data = data[:68] + pack(">I", 3) + data[72:]
    if error == "alias":
        data = data.replace(b"__imp__Print", b"__imp__Other", 1)
    if error == "length":
        header = data.index(b"sample.dll/")
        data = data[:header + 48] + b"1".ljust(10) + data[header + 58:]
    if error == "owner":
        data = data.replace(b"sample.dll/", b"other1.dll/", 1)
    if error == "body":
        data = data.replace(record(), record(value=8))
    with pytest.raises(ValueError, match="SDK"):
        sdk_order.check_index(data, DLL, lib)


def test_import_map_links_ordinal_to_decorated_symbol_and_provider(tmp_path):
    tables, libraries, addresses = thunk_fixture()
    slots = thunks.slot_addresses(tables, libraries)
    assert slots == {"_Print@4": 0x401000, "_ByNumber@8": 0x401004}
    path = tmp_path / "linked.map"
    path.write_text(IMPORT_MAP)
    assert thunks.check_map(path, tables, libraries, addresses, slots, 0x2000) == {
        "_ByNumber@8": 0x402070,
    }


@pytest.mark.parametrize("change", [
    ("0001:00000070", "0001:00000071"),
    ("00402070 f", "00402070"),
    ("__imp__Print@4", "__imp__Print@8"),
    ("00401004", "00401000"),
    ("sample:sample.dll", "other:sample.dll"),
    ("0002:00000008", "0002:0000000c"),
    ("__IMPORT_DESCRIPTOR_sample", "__IMPORT_DESCRIPTOR_missing"),
    ("00401044", "00401040"),
    (" 0001:", "Static symbols\n 0001:"),
    (" 0001:", " 0001:00000030 _Extra 00402030 f sample:sample.dll\n 0001:"),
    (IMPORT_MAP, IMPORT_MAP + IMPORT_MAP),
    (IMPORT_MAP, IMPORT_MAP.split("\n", 1)[1]),
])
def test_import_map_rejects_unchecked_wrong_or_missing_symbols(tmp_path, change):
    tables, libraries, addresses = thunk_fixture()
    path = tmp_path / "linked.map"
    path.write_text(IMPORT_MAP.replace(*change))
    with pytest.raises(ValueError, match="import|SDK"):
        thunks.check_map(path, tables, libraries, addresses, thunks.slot_addresses(tables, libraries), 0x2000)


@pytest.mark.parametrize("data", [
    archive(record()),
    archive(record(), record()),
    archive(record(), record(kind=0, value=23)),
    archive(record(dll="other.dll")),
])
def test_import_member_requires_unique_spelling_and_owner(data):
    with pytest.raises(ValueError, match="SDK"):
        thunks.import_library(Path("sample.lib"), data, DLL, ITEMS)


class CodeSample:
    def __init__(self, address, data):
        self.address = address
        self.data = data

    def read(self, address, size, *, code):
        assert address == self.address and size == 6 and code
        return self.data


def test_thunk_digest_checks_the_actual_iat_operand_before_relocation(tmp_path):
    tables, libraries, original = thunk_fixture()
    slots = thunks.slot_addresses(tables, libraries)
    sample = CodeSample(0x403000, bytes.fromhex("ff 25 04 10 40 00"))
    digest = thunks.jump_digest(sample, original, slots, original, slots)
    entries = {"_ByNumber@8": Entry(0x403000, 0, "reference", "_ByNumber@8", "example")}
    records = thunks.reviewed_thunks(libraries, tables, entries, digest, sample)
    assert thunks.reviewed_thunks(libraries, tables, entries, digest, None) == records
    shifted = replace(tables, imports={DLL: ITEMS[::-1]})
    path = tmp_path / "application.map"
    path.write_text(IMPORT_MAP.replace("__imp__Print@4", "temp")
                    .replace("__imp__ByNumber@8", "__imp__Print@4").replace("temp", "__imp__ByNumber@8"))
    linked = CodeSample(0x402070, bytes.fromhex("ff 25 00 10 40 00"))
    records.verify(linked, path, shifted, 0x2000)
    with pytest.raises(ValueError, match="wrong IAT target"):
        records.verify(CodeSample(0x402070, sample.data), path, shifted, 0x2000)
    with pytest.raises(ValueError, match="disagree"):
        thunks.reviewed_thunks(libraries, tables, entries, "0" * 64, sample)
    with pytest.raises(ValueError, match="disagree"):
        replace(records, digest="0" * 64).verify(linked, path, shifted, 0x2000)


@pytest.mark.parametrize("data", [
    "90 90 90 90 90 90", "ff 15 04 10 40 00", "ff a0 04 10 40 00", "ff 25 04 10",
])
def test_thunk_needs_a_complete_absolute_indirect_jump(data):
    tables, libraries, original = thunk_fixture()
    slots = thunks.slot_addresses(tables, libraries)
    with pytest.raises(ValueError, match="indirect jump|wrong IAT"):
        thunks.jump_digest(CodeSample(0x403000, bytes.fromhex(data)), original, slots, original, slots)
