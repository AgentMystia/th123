"""Synthetic COFF and linked images for the VC8 error message table."""

from dataclasses import replace
from struct import pack, pack_into

import pytest

import runtime_messages as messages
from coff import (
    CODE, COMDAT, DIR32, INITIALIZED, REL32, SELECT_ANY, SELECT_NODUPLICATES,
    Object, Relocation, Section, Symbol,
)
from compare import Entry
from runtime_blocks import check_private_table


@pytest.fixture
def source():
    table = Symbol(messages.TABLE, 0, 1, False, external=False, static=True)
    writer = Symbol(messages.WRITER, 0, 2, True)
    symbols = {1: table, 2: writer}
    refs = tuple(Relocation(i, table, DIR32) for i in (0, 4, 8))
    code = Section(".text", CODE | COMDAT, pack("<III", 0, 4, 4), refs, SELECT_NODUPLICATES)
    sections = {2: code}
    entries = {writer.name: Entry(0x401000, 12, "library", writer.name, "runtime"),
               table.name: Entry(0x403000, 184, "literal", table.name, "runtime")}
    rows = bytearray()
    pointers = []
    for i, number in enumerate(messages.CODES):
        name = messages.NEWLINE if number == 252 else f"??_C@_0{number}"
        text = b"\r\n\0" if number == 252 else f"M{number}\0".encode()
        entries[name] = Entry(0x402000 + 8 * i, len(text), "literal", name,
                              "input" if number == 252 else "runtime")
        symbols[i + 3] = Symbol(name, 0, i + 3, False)
        sections[i + 3] = Section(".rdata", COMDAT | INITIALIZED, text, (), SELECT_ANY)
        rows.extend(pack("<II", number, 0))
        pointers.append(Relocation(8 * i + 4, symbols[i + 3], DIR32))
    sections[1] = Section(".data", INITIALIZED, bytes(rows), tuple(pointers))
    return Object(symbols, sections), entries


def check(obj, entries, member=("libcmt", messages.MEMBER)):
    return check_private_table(obj, {messages.TABLE: 0}, entries, member=member)


def test_message_table_is_specific_to_the_pinned_member(source):
    obj, entries = source
    assert check(obj, entries) == {obj.symbols[1]}
    for member in (None, ("libcpmt", messages.MEMBER), ("libcmt", "crt0msg.obj")):
        with pytest.raises(ValueError):
            check(obj, entries, member)


@pytest.mark.parametrize("change", [
    "duplicate", "kind", "count", "id", "addend", "target", "text", "entry",
    "caller", "reference", "user", "unregistered", "length",
])
def test_incomplete_message_tables_are_rejected(source, change):
    obj, entries = source
    table, code = obj.sections[1], obj.sections[2]
    refs = list(table.relocations)
    if change == "duplicate":
        refs[1] = refs[0]
    if change == "kind":
        refs[0] = replace(refs[0], kind=REL32)
    if change == "count":
        refs.pop()
    if change == "id":
        table = replace(table, data=bytes(4) + table.data[4:])
    if change == "addend":
        table = replace(table, data=table.data[:4] + pack("<I", 4) + table.data[8:])
    if change == "target":
        refs[0] = replace(refs[0], target=refs[1].target)
    if change == "text":
        obj.sections[3] = replace(obj.sections[3], data=b"abc")
    if change == "entry":
        key = refs[0].target.name
        entries[key] = replace(entries[key], module="other")
    if change == "caller":
        code = replace(code, relocations=code.relocations[:2])
    if change == "reference":
        code = replace(code, data=pack("<III", 0, 8, 4))
    if change == "user":
        code = replace(code, selection=SELECT_ANY)
    if change == "unregistered":
        del entries[messages.WRITER]
    if change == "length":
        entries[messages.TABLE] = replace(entries[messages.TABLE], size=180)
    obj.sections[1] = replace(table, relocations=tuple(refs))
    obj.sections[2] = code
    with pytest.raises(ValueError):
        check(obj, entries)


def message_image(tmp_path, source, dll=False):
    obj, entries = source
    plan = messages.Messages.collect(obj)
    owners = {k: messages.OWNER for k in entries if k not in (messages.TABLE, messages.NEWLINE)}
    owners[messages.NEWLINE] = "fixture.obj"
    base = 0x10000000 if dll else 0x400000
    image = tmp_path / ("test.dll" if dll else "test.exe")
    path = image.with_suffix(".map")
    raw = bytearray(2048)
    raw[:2] = b"MZ"
    pack_into("<I", raw, 0x3c, 0x80)
    raw[0x80:0x84] = b"PE\0\0"
    pack_into("<HHIIIHH", raw, 0x84, 0x14c, 3, 0, 0, 0, 224, 0x2102 if dll else 0x102)
    pack_into("<H", raw, 0x98, 0x10b)
    pack_into("<III", raw, 0x98 + 28, base, 4096, 512)
    pack_into("<II", raw, 0x98 + 56, 16384, 512)
    for i, (name, flags) in enumerate([(b".text", 0x60000020), (b".rdata", 0x40000040),
                                       (b".data", 0xc0000040)]):
        pack_into("<8sIIIIIIHHI", raw, 0x178 + 40 * i, name, 512, 4096 * (i + 1),
                  512, (i + 1) * 512, 0, 0, 0, 0, flags)
    lines = ["Address Publics by Value Rva+Base Lib:Object",
             f"0001:00000000 {messages.WRITER} {base + 4096:08x} f {messages.OWNER}"]
    for i, (key, text) in enumerate(plan.strings):
        va = base + 0x2000 + i * 8
        lines.append(f"0002:{i * 8:08x} {key} {va:08x} {owners[key]}")
        start = 0x400 + i * 8
        raw[start:start + len(text)] = text
        pack_into("<II", raw, 0x600 + i * 8, messages.CODES[i], va)
    for offset, addend in plan.references:
        pack_into("<I", raw, 0x200 + offset, base + 0x3000 + addend)
    path.write_text("\n".join(lines) + "\n")
    image.write_bytes(raw)
    del owners[messages.NEWLINE]
    return plan, path, image, owners


@pytest.mark.parametrize("dll", [False, True])
def test_private_table_is_anchored_by_the_writer_in_both_links(tmp_path, source, dll):
    plan, path, image, owners = message_image(tmp_path, source, dll)
    plan.check_link(path, image, owners)


@pytest.mark.parametrize("change", [
    "owner", "address", "missing", "duplicate", "provider", "image", "public",
    0x200, 0x204, 0x208, 0x400, 0x600, 0x604, 0x6b7,
])
def test_map_and_image_must_agree_on_every_message(tmp_path, source, change):
    plan, path, image, owners = message_image(tmp_path, source)
    text = path.read_text()
    if change == "owner":
        path.write_text(text.replace(messages.OWNER, "foreign.obj", 1))
    if change == "address":
        path.write_text(text.replace("00402000", "00402001"))
    if change == "missing":
        path.write_text(text.rsplit("\n", 2)[0])
    if change == "duplicate":
        path.write_text(text + text.splitlines()[-1])
    if change == "public":
        path.write_text(text + "0003:00000000 _rterrs 00403000 libcmt:crt0msg.obj\n")
    if change == "provider":
        del owners[messages.WRITER]
    if change == "image":
        image = None
    if isinstance(change, int):
        raw = bytearray(image.read_bytes())
        raw[change] ^= 1
        image.write_bytes(raw)
    with pytest.raises(ValueError):
        plan.check_link(path, image, owners)
