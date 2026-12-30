"""Retained character tables, discarded accessors and both real link modes."""

import hashlib
from dataclasses import replace
from struct import pack

import pytest

import runtime
import runtime_ctype as ctype
from coff import (
    CODE, COMDAT, DIR32, INITIALIZED, REL32, SELECT_NODUPLICATES,
    Object, Relocation, Section, Symbol,
)
from compare import Entry
from runtime_blocks import check_block_map
from runtime_image_fixture import empty_image


@pytest.fixture
def source(tmp_path, monkeypatch):
    symbols, entries = {}, {}
    data = bytes(range(256)) * 8 + b"terminal"
    for section, group, start, size in ((1, ctype.TABLES, 0x402000, len(data)),
                                        (2, ctype.POINTERS, 0x403000, 8)):
        for key, offset in group.items():
            symbols[len(symbols)] = Symbol(key, offset, section, False)
            kind = "reference" if offset else "literal"
            entries[key] = Entry(start + offset, 0 if offset else size, kind, key, "runtime")
    refs = (Relocation(0, symbols[0], DIR32), Relocation(4, symbols[1], DIR32))
    sections = {1: Section(".rdata", INITIALIZED, data, ()),
                2: Section(".data", INITIALIZED, pack("<II", 256, 2), refs)}
    for number, name in enumerate(sorted(ctype.GETTERS), 3):
        symbols[len(symbols)] = Symbol(name, 0, number, True)
        sections[number] = Section(".text", CODE | COMDAT, b"unused", (), SELECT_NODUPLICATES)
    obj = Object(symbols, sections)
    path = tmp_path / "libcmt.lib"
    path.write_bytes(b"pinned character tables")
    options = {"members": [ctype.MEMBER], "tables": {ctype.MEMBER: dict(ctype.TABLES)},
               "sp1": hashlib.sha256(path.read_bytes()).hexdigest()}
    monkeypatch.setattr(runtime, "archive_path", lambda _: path)
    monkeypatch.setattr(runtime, "CONFIG", {"link": {"runtime": {"libcmt": options}}})
    monkeypatch.setattr(runtime, "members", lambda _: iter([(ctype.MEMBER, b"ctype")]))
    monkeypatch.setattr(Object, "parse", staticmethod(lambda _: obj))
    return runtime.Library("libcmt", "sp1"), obj, entries


def test_only_the_two_complete_data_sections_enter_the_comparison(source):
    lib, _, entries = source
    index = {}
    owners = runtime.add_runtime([lib], entries, index)
    assert owners == dict.fromkeys(entries, ctype.OWNER)
    assert index.keys() == {"___newctype", "__pctype"}


@pytest.mark.parametrize("change", [
    "label", "getter", "extra", "size", "tail", "kind", "target", "addend", "position",
    "address", "partial", "foreign", "code", "duplicate", "pointer offset", "index",
])
def test_linker_discard_does_not_allow_unreviewed_data_or_code(source, change):
    lib, obj, entries = source
    ptr = obj.sections[2]
    a, b = ptr.relocations
    index = {}
    if change == "label":
        obj.symbols[2] = replace(obj.symbols[2], offset=1284)
    if change == "getter":
        obj.sections[3] = replace(obj.sections[3], flags=CODE)
    if change == "extra":
        obj.sections[5] = Section(".text", CODE, b"unexpected", ())
    if change == "size":
        obj.sections[1] = replace(obj.sections[1], data=obj.sections[1].data[:-1])
    if change == "tail":
        ptr = replace(ptr, data=ptr.data + bytes(4))
    if change == "kind":
        b = replace(b, kind=REL32)
    if change == "target":
        b = replace(b, target=a.target)
    if change == "addend":
        ptr = replace(ptr, data=pack("<II", 256, 0))
    if change == "position":
        a = replace(a, offset=1)
    if change == "address":
        entries["__pwctype"] = replace(entries["__pwctype"], address=0x403005)
    if change == "partial":
        del entries["__pctype"]
    if change == "foreign":
        entries["__pctype"] = replace(entries["__pctype"], module="image")
    if change == "code":
        name = sorted(ctype.GETTERS)[0]
        entries[name] = Entry(0x401000, 6, "library", name, "runtime")
    if change == "duplicate":
        obj.symbols[9] = obj.symbols[0]
    if change == "pointer offset":
        obj.symbols[5] = replace(obj.symbols[5], offset=3)
    if change == "index":
        index["__pwctype"] = []
    obj.sections[2] = replace(ptr, relocations=(a, b))
    with pytest.raises(ValueError):
        runtime.add_runtime([lib], entries, index)


def linked_fixture(tmp_path, source, dll):
    lib, obj, entries = source
    owners = runtime.add_runtime([lib], entries, {})
    path = tmp_path / "unit.map"
    image = path.with_suffix(".dll" if dll else ".exe")
    base = 0x10000000 if dll else 0x400000
    raw = empty_image(base, dll, 0xa00)
    raw[0x400:0xc08] = obj.sections[1].data
    raw[0xe00:0xe08] = pack("<II", base + 0x2100, base + 0x2302)
    rows = ["Address Publics by Value Rva+Base Lib:Object"]
    for i, labels in enumerate((ctype.TABLES, ctype.POINTERS), 2):
        for name, offset in labels.items():
            va = base + i * 4096 + offset
            rows.append(f"{i:04x}:{offset:08x} {name} {va:08x} {ctype.OWNER}")
    image.write_bytes(raw)
    path.write_text("\n".join(rows) + "\n")
    return path, [lib], owners, image


@pytest.mark.parametrize("dll", [True, False])
def test_character_maps_and_pointer_values(tmp_path, source, dll):
    check_block_map(*linked_fixture(tmp_path, source, dll))


@pytest.mark.parametrize("change", ["owner", "label", "missing", "getter", "provider", "image",
                                    0x400, 0xc07, 0xe00, 0xe07])
def test_both_linked_sections_and_all_labels_are_checked(tmp_path, source, change):
    path, libraries, owners, image = linked_fixture(tmp_path, source, False)
    text = path.read_text()
    if change == "owner":
        path.write_text(text.replace(ctype.OWNER, "other.obj"))
    if change == "label":
        path.write_text(text.replace("00403004", "00403005"))
    if change == "missing":
        path.write_text(text.rsplit("\n", 2)[0])
    if change == "getter":
        path.write_text(text + "0001:00000000 ___pctype_func 00401000 f libcmt:ctype.obj\n")
    if change == "provider":
        del owners["__pctype"]
    if change == "image":
        image = None
    if isinstance(change, int):
        raw = bytearray(image.read_bytes())
        raw[change] ^= 1
        image.write_bytes(raw)
    with pytest.raises(ValueError):
        check_block_map(path, libraries, owners, image)
