"""Static runtime checks use synthetic archives and code sections."""

import hashlib
from dataclasses import replace
from pathlib import Path
from struct import pack
from types import SimpleNamespace

import pytest

import check_link
import runtime
from coff import (
    CODE, COMDAT, DIR32, EXTERNAL, FILE, RELOCATION, SECTION, SELECT_ANY, SELECT_NODUPLICATES,
    STATIC, SYMBOL,
)
from compare import Definition, Entry, relocate
from evidence import manifest

MAGIC = b"!<arch>\n"
MEMBER = "build/intel/mt_obj/tiny.obj"
CATALOG = Path("config/metadata/runtime.csv")
SYMBOL_NAME = "_tiny"


def record(name, data):
    header = f"{name:<16}{0:<12}{0:<6}{0:<6}{0:<8}{len(data):<10}`\n".encode()
    return header + data + (b"\n" if len(data) % 2 else b"")


def archive(body):
    return (MAGIC + record("/", b"ignored") + record("/", b"") +
            record("//", MEMBER.replace("/", "\\").encode() + b"\0") + record("/0", body))


def test_short_and_long_names_and_member_padding():
    raw = archive(b"abc") + record("short.obj/", b"defg")
    assert list(runtime.members(raw)) == [(MEMBER, b"abc"), ("short.obj", b"defg")]


@pytest.mark.parametrize("data", [
    b"", MAGIC + b"/", archive(b"a")[:-1], archive(b"ab")[:-1],
    MAGIC + record("/0", b"a"),
    MAGIC + record("//", b"a\0") + record("/1", b"a"),
    MAGIC + record("//", b"a\0") + record("/2", b"a"),
    MAGIC + record("//", b"a") + record("/0", b"a"),
    MAGIC + record("//", b"a\0") + record("//", b"a\0"),
    MAGIC + record("//", b"\0") + record("/0", b"a"),
])
def test_malformed_or_truncated_archive(data):
    with pytest.raises(ValueError):
        list(runtime.members(data))


def object_bytes(name=SYMBOL_NAME, selection=SELECT_NODUPLICATES):
    data_at = FILE.size + SECTION.size
    return b"".join([
        FILE.pack(0x14C, 1, 0, data_at + 3, 3, 0, 0),
        SECTION.pack(b".text", 0, 0, 3, data_at, 0, 0, 0, 0, CODE | COMDAT),
        b"xyz",
        SYMBOL.pack(b".text", 0, 1, 0, 3, 1),
        pack("<IHHIhBBh", 3, 0, 0, 0, 0, selection, 0, 0),
        SYMBOL.pack(name.encode(), 0, 1, 0x20, 2, 0),
        pack("<I", 4),
    ])


@pytest.fixture
def library(tmp_path, monkeypatch):
    path = tmp_path / "tools/msvc8-sp1-libs/libcpmt.lib"
    path.parent.mkdir(parents=True)
    path.write_bytes(archive(object_bytes()))
    options = {"sp1": hashlib.sha256(path.read_bytes()).hexdigest(), "members": [MEMBER]}
    monkeypatch.setattr(runtime, "DEV", tmp_path)
    monkeypatch.setattr(runtime, "CONFIG", {"link": {"runtime": {"libcpmt": options}}})
    return path, options


def test_libraries_are_pinned_and_used_only_for_full_builds(library):
    path, options = library
    lib, = runtime.load_libraries([CATALOG], "sp1")
    assert lib.record() == {
        "archive": path.name, "sha256": options["sp1"],
        "members": {MEMBER: hashlib.sha256(object_bytes()).hexdigest()},
    }
    assert manifest([], [], "sp1", [lib])["runtime"] == [lib.record()]
    path.write_bytes(archive(b"changed"))
    assert runtime.load_libraries([Path("config/io.csv")], "sp1") == []
    with pytest.raises(ValueError, match="pinned runtime"):
        runtime.load_libraries([CATALOG], "sp1")
    with pytest.raises(ValueError, match="used together"):
        runtime.load_libraries([Path("config/metadata/slots.csv")], "sp1")


def test_missing_or_ambiguous_provider(library):
    path, options = library
    options["members"] = ["elsewhere/tiny.obj"]
    with pytest.raises(ValueError, match="missing archive member"):
        runtime.load_libraries([CATALOG], "sp1")
    path.write_bytes(path.read_bytes() + record("tiny.obj/", b"duplicate"))
    options["sp1"] = hashlib.sha256(path.read_bytes()).hexdigest()
    with pytest.raises(ValueError, match="ambiguous archive member"):
        runtime.load_libraries([CATALOG], "sp1")


def test_runtime_never_supplies_game_code_or_overrides_the_build(library):
    libs = runtime.load_libraries([CATALOG], "sp1")
    records = {SYMBOL_NAME: Entry(0x402000, 3, "library", SYMBOL_NAME, "runtime")}
    index = {}
    assert runtime.add_runtime(libs, records, index) == {SYMBOL_NAME: "libcpmt:tiny.obj"}
    assert index[SYMBOL_NAME][0].source == "libcpmt.lib/tiny.obj"
    assert index[SYMBOL_NAME][0].section.data == b"xyz"
    with pytest.raises(ValueError, match="multiple providers"):
        runtime.add_runtime(libs, records, index)
    with pytest.raises(ValueError, match="no registered runtime function"):
        runtime.add_runtime(libs, {}, {})
    with pytest.raises(ValueError, match="missing runtime symbol"):
        runtime.add_runtime([], records, {})
    records[SYMBOL_NAME] = Entry(0x402000, 3, "function", SYMBOL_NAME, "runtime")
    with pytest.raises(ValueError, match="game code"):
        runtime.add_runtime(libs, records, {})


def test_diagnostic_link_searches_archive_without_forcing_members(library, monkeypatch, tmp_path):
    archive_path, _ = library
    root = tmp_path / "build/sp1/game/scene.obj"
    root.parent.mkdir(parents=True)
    root.write_bytes(object_bytes("_scene", SELECT_ANY))
    entries = {
        "_scene": Entry(0x401000, 3, "library", "_scene", "game"),
        SYMBOL_NAME: Entry(0x402000, 3, "library", SYMBOL_NAME, "runtime"),
    }
    monkeypatch.setattr(check_link, "ROOT", tmp_path)
    monkeypatch.setattr(check_link, "catalogs", lambda: (["game"], [CATALOG]))
    monkeypatch.setattr(check_link, "read_original", lambda: b"")
    monkeypatch.setattr(check_link, "Retail", lambda raw: None)
    monkeypatch.setattr(check_link, "read_entries", lambda *args: entries)
    monkeypatch.setattr(check_link, "compile_objects", lambda *args: [root])
    monkeypatch.setattr(check_link, "library_owners", lambda: {"_scene": "game/scene.obj"})
    provider = "libcpmt:tiny.obj"

    def link(*args, log):
        assert check_link.windows(archive_path) in args
        assert [arg for arg in args if arg.startswith("/INCLUDE:")] == ["/INCLUDE:_scene"]
        log.with_suffix(".map").write_text(
            "0001:0000 _scene 401000 f input000.obj\n"
            f"0001:0010 _tiny 402000 f {provider}\n")

    monkeypatch.setattr(check_link, "run", link)
    check_link.verify("sp1")
    provider = "other:tiny.obj"
    with pytest.raises(ValueError, match="expected _tiny from libcpmt"):
        check_link.verify("sp1")


def test_local_helpers_are_verified_with_their_archive_member(library, monkeypatch):
    libs = runtime.load_libraries([CATALOG], "sp1")
    obj = runtime.Object.parse(object_bytes())
    public, section = next(obj.definitions())
    obj.symbols[3] = replace(public, name="_helper", section=2, external=False)
    obj.sections[2] = replace(section, data=b"abc")
    monkeypatch.setattr(runtime.Object, "parse", lambda raw: obj)
    private = Entry(0x403000, 3, "library", "_helper", "runtime")
    records = {"_helper": private}
    with pytest.raises(ValueError, match="no registered runtime function"):
        runtime.add_runtime(libs, records, {})
    records[SYMBOL_NAME] = replace(private, symbol=SYMBOL_NAME, address=0x402000)
    assert runtime.add_runtime(libs, records, {}) == {
        SYMBOL_NAME: "libcpmt:tiny.obj", "_helper": "libcpmt:tiny.obj"
    }


PUBLIC = (b"_tiny", 0, 0x20, EXTERNAL)
PLAIN_ENTRY = Entry(0x402000, 8, "library", SYMBOL_NAME, "runtime")


def plain_object(symbols=(PUBLIC,), relocation=None, sections=1):
    data = b"demo" + bytes(4)
    data_at = FILE.size + SECTION.size * sections
    rel_at = data_at + len(data)
    fixup = b"" if relocation is None else RELOCATION.pack(*relocation, DIR32)
    return b"".join([
        FILE.pack(0x14C, sections, 0, rel_at + len(fixup), len(symbols), 0, 0),
        SECTION.pack(b".text", 0, 0, len(data), data_at, rel_at, 0, bool(fixup), 0, CODE)
        * sections,
        data, fixup,
        *(SYMBOL.pack(name, offset, 1, kind, storage, 0) for name, offset, kind, storage in symbols),
        pack("<I", 4),
    ])


def pin(library, body):
    path, options = library
    path.write_bytes(archive(body))
    options["sp1"] = hashlib.sha256(path.read_bytes()).hexdigest()
    return runtime.load_libraries([CATALOG], "sp1")[0]


def test_complete_text_and_local_label_are_relocated(library):
    lib = pin(library, plain_object([PUBLIC, (b"$local", 2, 0, STATIC)], (4, 1)))
    index = {}
    owners = runtime.add_runtime([lib], {SYMBOL_NAME: PLAIN_ENTRY}, index)
    assert owners == {SYMBOL_NAME: "libcpmt:tiny.obj"}
    definition, = index[SYMBOL_NAME]
    assert not definition.section.flags & COMDAT
    assert relocate(definition, PLAIN_ENTRY, {}, None) == (b"demo" + pack("<I", 0x402002), [])


@pytest.mark.parametrize("symbols", [
    [],
    [(b"_tiny", 1, 0x20, EXTERNAL)],
    [(b"_tiny", 0, 0x20, STATIC)],
    [(b"_tiny", 0, 0, EXTERNAL)],
    [PUBLIC, (b"_other", 4, 0x20, EXTERNAL)],
    [PUBLIC, (b"$local", 4, 0x20, STATIC)],
    [PUBLIC, (b"_alias", 0, 0, EXTERNAL)],
])
def test_single_function_rejects_ambiguous_or_missing_entry(library, symbols):
    lib = pin(library, plain_object(symbols))
    with pytest.raises(ValueError, match="entry offset|external function"):
        runtime.SingleFunction(lib, MEMBER)
    with pytest.raises(ValueError):
        runtime.add_runtime([lib], {SYMBOL_NAME: PLAIN_ENTRY}, {})


def test_single_function_requires_one_whole_section(library):
    lib = pin(library, plain_object(sections=2))
    with pytest.raises(ValueError, match="one code section"):
        runtime.add_runtime([lib], {SYMBOL_NAME: PLAIN_ENTRY}, {})
    definition = runtime.SingleFunction(pin(library, plain_object()), MEMBER)
    for change in (dict(size=7), dict(size=9), dict(symbol="_other"),
                   dict(kind="compiler"), dict(kind="function"), dict(module="game")):
        with pytest.raises(ValueError, match="complete runtime library entry"):
            relocate(definition, replace(PLAIN_ENTRY, **change), {}, None)


def test_single_function_rejects_bad_relocations(library):
    lib = pin(library, plain_object([PUBLIC, (b"$local", 8, 0, STATIC)], (4, 1)))
    with pytest.raises(ValueError, match="out-of-range local relocation target"):
        runtime.SingleFunction(lib, MEMBER)
    lib = pin(library, plain_object(relocation=(5, 0)))
    with pytest.raises(ValueError, match="out-of-range relocation"):
        relocate(runtime.SingleFunction(lib, MEMBER), PLAIN_ENTRY, {}, None)


def test_single_function_requires_pinned_origin_even_with_matching_path(library):
    body = plain_object()
    forged = SimpleNamespace(path=library[0], objects={MEMBER: body})
    with pytest.raises(ValueError, match="pinned runtime"):
        runtime.add_runtime([forged], {SYMBOL_NAME: PLAIN_ENTRY}, {})
    symbol, section = next(runtime.Object.parse(body).definitions())
    ordinary = Definition(Path("libcpmt.lib/tiny.obj"), symbol, section)
    with pytest.raises(ValueError, match="own function COMDAT"):
        relocate(ordinary, PLAIN_ENTRY, {}, None)
    lib = pin(library, body)
    with pytest.raises(TypeError):
        lib.objects[MEMBER] = object_bytes()
    library[0].write_bytes(archive(body + b"changed"))
    with pytest.raises(ValueError, match="pinned runtime"):
        runtime.load_libraries([CATALOG], "sp1")
