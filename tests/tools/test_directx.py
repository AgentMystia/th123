"""Use synthetic SDK sections. No proprietary SDK or game files are required."""

import hashlib
from dataclasses import replace
from struct import pack

import pytest

import check_directx as dx
from coff import CODE, COMDAT, DIR32, INITIALIZED, REL32, SELECT_ANY, Object, Relocation, Section, Symbol
from compare import Entry


def joystick():
    symbol = Symbol("_c_dfDIJoystick", 4, 1, False)
    table = Symbol("_c_rgodfDIJoy", 0, 2, False, external=False)
    axis = Symbol("_GUID_XAxis", 0, 0, False)
    header = Section(".rdata", INITIALIZED, b"head" + pack("<6I", 24, 16, 1, 80, 2, 0),
                     (Relocation(24, table, DIR32),))
    objects = Section(".text", CODE, bytes(32), (Relocation(0, axis, DIR32),))
    return Object({1: symbol, 2: table, 3: axis}, {1: header, 2: objects})


def guids():
    symbols = {1: Symbol("_GUID_XAxis", 0, 5, False), 2: Symbol("_GUID_YAxis", 0, 1, False)}
    sections = {i: Section(".rdata", COMDAT | INITIALIZED, bytes([i]) * 16, (), SELECT_ANY)
                for i in (1, 5)}
    return Object(symbols, sections)


def test_complete_tables_preserve_prefix_alignment_null_buttons_and_guid_order(monkeypatch):
    name = "_c_dfDIJoystick"
    monkeypatch.setattr(dx, "FORMATS", (("one", name), ("two", "_pad")))
    monkeypatch.setattr(dx, "GUIDS", {"_GUID_XAxis", "_GUID_YAxis"})
    pad = joystick()
    pad.symbols[1] = replace(pad.symbols[1], name="_pad")
    formats = {"one": joystick(), "two": pad}
    entries = {name: Entry(0x2004, 0, "reference", name, "framework")}
    text, data = dx.rebuild(formats, guids(), entries, 0x1000, 0x2000)
    # Two 28-byte sections with four bytes of alignment between them.
    assert data == (b"head" + pack("<6I", 24, 16, 1, 80, 2, 0x1000) + bytes(4)
                    + b"head" + pack("<6I", 24, 16, 1, 80, 2, 0x1020)
                    + bytes([1]) * 16 + bytes([5]) * 16)
    assert text == (pack("<I", 0x204C) + bytes(28)) * 2
    entries[name] = replace(entries[name], address=0x2008)
    with pytest.raises(ValueError, match="catalog address"):
        dx.rebuild(formats, guids(), entries, 0x1000, 0x2000)


@pytest.mark.parametrize("bad", ["addend", "relative", "wrong-field", "duplicate", "missing-guid",
                                 "truncated", "past-end", "local"])
def test_reject_invalid_object_relocations(bad):
    section = joystick().sections[2]
    rel, = section.relocations
    if bad == "addend":
        section = replace(section, data=b"x" + bytes(31))
    elif bad == "relative":
        section = replace(section, relocations=(replace(rel, kind=REL32),))
    elif bad == "wrong-field":
        section = replace(section, relocations=(replace(rel, offset=4),))
    elif bad == "duplicate":
        section = replace(section, relocations=(rel, rel))
    elif bad == "truncated":
        section = replace(section, data=bytes(31))
    elif bad == "past-end":
        section = replace(section, relocations=(replace(rel, offset=32),))
    elif bad == "local":
        section = replace(section, relocations=(replace(rel, target=replace(rel.target, section=1)),))
    with pytest.raises(ValueError):
        dx.place_objects(section, {} if bad == "missing-guid" else {"_GUID_XAxis": 0x82000})


@pytest.mark.parametrize("bad", ["count", "offset", "addend", "stride", "size", "section"])
def test_reject_inconsistent_format_header(bad):
    obj = joystick()
    header = obj.sections[1]
    rel, = header.relocations
    if bad == "offset":
        obj.sections[1] = replace(header, relocations=(replace(rel, offset=4),))
    elif bad == "section":
        obj.sections[2] = replace(obj.sections[2], name=".data")
    else:
        words = [24, 16, 1, 80, 2, 0]
        words[{"size": 0, "stride": 1, "count": 4, "addend": 5}[bad]] += 1
        obj.sections[1] = replace(header, data=b"head" + pack("<6I", *words))
    with pytest.raises(ValueError, match="object table"):
        dx.format_sections(obj, "_c_dfDIJoystick", 0x1000)


def test_guid_set_must_be_complete_and_unambiguous(monkeypatch):
    obj = guids()
    monkeypatch.setattr(dx, "GUIDS", {"_GUID_XAxis", "_GUID_Key"})
    with pytest.raises(ValueError, match="incomplete"):
        dx.guid_table(obj, 0x100)
    obj.symbols[3] = obj.symbols[1]
    with pytest.raises(ValueError, match="invalid GUID"):
        dx.guid_table(obj, 0x100)


def test_snapshot_and_retail_are_independent_checks():
    class Image:
        def read(self, start, size, code):
            assert (start, size, code) == (0x4000, 4, True)
            return b"mock"

    span = {"address": "4000", "size": 4, "sha256": hashlib.sha256(b"more").hexdigest()}
    dx.verify_span(".text", b"more", span, None)
    with pytest.raises(ValueError, match="00004002"):
        dx.verify_span(".text", b"more", span, Image())
    with pytest.raises(ValueError, match="snapshot"):
        dx.verify_span(".text", b"mock", span, Image())
    with pytest.raises(ValueError, match="length"):
        dx.verify_span(".text", b"moc", span, None)


def test_unpinned_archive_rejected_before_coff_parsing(tmp_path):
    path = tmp_path / "dxguid.lib"
    path.write_bytes(b"sample")
    with pytest.raises(ValueError, match="April 2007"):
        dx.load_members(path, "0" * 64, {dx.GUID_MEMBER})
