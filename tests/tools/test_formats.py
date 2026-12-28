"""Regression checks for COFF parsing, build inputs and complete file comparison."""

from pathlib import Path
from struct import pack

import pytest

import check_exe
import project
from build import cached, compiler_source, dependencies
from check_link import read_map
from coff import CODE, COMDAT, DIR32, FILE, RELOCATION, SECTION, SELECT_ANY, SYMBOL, Object
from test_cpp import select_objects


def make_object():
    data_at = FILE.size + SECTION.size
    fixups_at = data_at + 4
    symbols_at = fixups_at + RELOCATION.size
    strings = b"?long_function_name@@YAXXZ\0"
    return b"".join([
        FILE.pack(0x14C, 1, 0, symbols_at, 6, 0, 0),
        SECTION.pack(b".text", 0, 0, 4, data_at, fixups_at, 0, 1, 0, CODE | COMDAT),
        bytes(4),
        RELOCATION.pack(0, 3, DIR32),
        SYMBOL.pack(b".text", 0, 1, 0, 3, 1),
        pack("<IHHIhBBh", 4, 1, 0, 0, 0, SELECT_ANY, 0, 0),
        SYMBOL.pack(pack("<II", 0, 4), 0, 1, 0x20, 2, 0),
        SYMBOL.pack(b"alias", 0, 0, 0x20, 105, 1),
        pack("<II10x", 5, 2),
        SYMBOL.pack(b"target", 0, 0, 0x20, 2, 0),
        pack("<I", len(strings) + 4),
        strings,
    ])


def test_coff_names_sections_and_aux_records():
    obj = Object.parse(make_object())
    definition, = obj.definitions()
    symbol, section = definition
    assert symbol.name == "?long_function_name@@YAXXZ" and symbol.is_function
    assert symbol.external and not obj.symbols[0].external
    assert section.name == ".text" and section.selection == SELECT_ANY
    relocation, = section.relocations
    assert relocation.kind == DIR32 and relocation.offset == 0
    assert relocation.target.name == "alias" and relocation.target.fallback == "target"


def test_no_truncated_prefix_is_valid():
    data = make_object()
    for size in range(len(data)):
        with pytest.raises(ValueError):
            Object.parse(data[:size])


@pytest.mark.parametrize("position,corrupt", [
    (0, b"ZZ"),  # machine
    (8, pack("<I", 0)),  # symbol table pointer
    (16, pack("<H", 4)),  # optional header
    (FILE.size + 16, pack("<I", 5000)),  # raw length
    (FILE.size + 24, pack("<I", 5000)),  # relocation pointer
    (FILE.size + 36, pack("<I", CODE | 0x01000000)),  # extended relocation count
    (FILE.size + SECTION.size + 8, pack("<I", 1)),  # relocation to an auxiliary entry
    (74 + 2 * SYMBOL.size + 4, pack("<I", 2)),  # offset into string table length
    (74 + 2 * SYMBOL.size + 12, pack("<h", 2)),  # nonexistent section
    (74 + 3 * SYMBOL.size + 17, b"\x00"),  # missing weak record
    (74 + 4 * SYMBOL.size, pack("<I", 3)),  # self-referencing weak alias
    (74 + 5 * SYMBOL.size + 17, b"\x01"),  # auxiliary past the end of the table
    (74 + 6 * SYMBOL.size, pack("<I", 1)),  # invalid string table
])
def test_invalid_coff(position, corrupt):
    data = bytearray(make_object())
    data[position:position + len(corrupt)] = corrupt
    with pytest.raises(ValueError):
        Object.parse(bytes(data))


@pytest.mark.parametrize("before,after,difference", [
    (b"", b"", None),
    (b"header", b"header", None),
    (b"header", b"Header", 0),
    (b"header", b"headEr", 4),
    (b"code", b"cod", 3),
    (b"code", b"code\x00", 4),
    (b"file\x00", b"file\x01", 4),
])
def test_all_bytes_are_significant(before, after, difference):
    assert check_exe.first_difference(before, after) == difference


def test_file_comparison_rejects_alias(tmp_path, monkeypatch):
    original = tmp_path / project.TARGET["file"]
    original.write_bytes(b"reference")
    monkeypatch.setattr(check_exe, "read_original", original.read_bytes)
    monkeypatch.setattr(check_exe, "ORIGINAL", tmp_path)
    candidate = tmp_path / "other.exe"
    alias = tmp_path / "alias.exe"
    alias.symlink_to(original)
    with pytest.raises(ValueError, match="separate"):
        check_exe.check(alias)
    for data in (b"referenc", b"referencE", b"reference\0"):
        candidate.write_bytes(data)
        assert check_exe.check(candidate) == 1
    candidate.write_bytes(b"reference")
    assert check_exe.check(candidate) == 0


def test_wrong_reference_image(tmp_path, monkeypatch):
    monkeypatch.setattr(project, "ORIGINAL", tmp_path)
    (tmp_path / project.TARGET["file"]).write_bytes(bytes(project.TARGET["size"]))
    with pytest.raises(ValueError, match="pinned"):
        project.read_original()


def test_an_object_alone_is_not_a_cache_hit(tmp_path):
    path = tmp_path / "menu.obj"
    path.write_bytes(b"object")
    assert not cached(path, "inputs")
    path.with_suffix(".sha256").write_text(f"inputs {project.digest(path)}\n")
    assert cached(path, "inputs") and not cached(path, "different inputs")
    path.write_bytes(b"changed")
    assert not cached(path, "inputs")


def test_transitive_headers_and_encoding(tmp_path):
    source = tmp_path / "item.cpp"
    source.write_text('#include "a.h"\nconst char* s = "東方";\n', encoding="utf-8")
    header = tmp_path / "a.h"
    nested = tmp_path / "b.h"
    header.write_text(' # include "b.h"\n')
    nested.write_text('#include "a.h"\n#include <windows.h>\n')
    assert set(dependencies(source)) == {source, header, nested}
    assert compiler_source(header, tmp_path) == header
    staged = compiler_source(source, tmp_path)
    assert staged != source and staged.read_bytes().decode("cp932") == source.read_text()


def test_link_map_requires_unique_providers(tmp_path):
    path = tmp_path / "providers.map"
    line = " 0001:00000020   ?run@@YAXXZ    10001020 f i input004.obj\n"
    path.write_text("Publics by Value\n" + line)
    assert read_map(path, {"?run@@YAXXZ"}) == {"?run@@YAXXZ": "input004.obj"}
    path.write_text(line * 2)
    with pytest.raises(ValueError, match="ambiguous"):
        read_map(path, {"?run@@YAXXZ"})


def test_test_link_filters_do_not_reorder_objects():
    paths = [Path("a/item.obj"), Path("b/item.obj"), Path("b/draw.obj")]
    assert select_objects(paths, {}) == paths
    assert select_objects(paths, {"include": ["draw.obj", "a/item.obj"]}) == [paths[0], paths[2]]
    assert select_objects(paths, {"exclude": ["b/item.obj"]}) == [paths[0], paths[2]]
    for bad in ({"exclude": ["item.obj"]}, {"include": ["gone.obj"]},
                {"include": [], "exclude": []}):
        with pytest.raises(ValueError):
            select_objects(paths, bad)


def test_test_executable_must_bind_to_the_reviewed_provider(tmp_path):
    from test_cpp import verify_test_providers

    objects = [tmp_path / "audio.obj", tmp_path / "other.obj"]
    link_map = tmp_path / "test.map"
    link_map.write_text(" 0001:000005c0  ?allocate  004015c0 f i audio.obj\n")
    verify_test_providers(link_map, {"audio.obj": ["?allocate"]}, objects)
    for providers in ({"audio.obj": ["?missing"]}, {"other.obj": ["?allocate"]},
                      {"absent.obj": ["?allocate"]}, {"audio.obj": ["?allocate", "?allocate"]}):
        with pytest.raises(ValueError):
            verify_test_providers(link_map, providers, objects)
