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
    CODE, COMDAT, DIR32, EXTERNAL, FILE, RELOCATION, REL32, SECTION, SELECT_ANY, SELECT_NODUPLICATES,
    INITIALIZED, LABEL, STATIC, SYMBOL, Relocation, Section,
)
from compare import Definition, Entry, compare, read_catalogs, relocate
from evidence import manifest, row, summary
from project import TARGET, catalogs
from retail import ImportTable
from runtime_blocks import CodeBlock, check_block_map
from verified import check_records, export_records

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


@pytest.mark.parametrize("shared", [False, True])
def test_link_searches_archive_without_forcing_members(library, monkeypatch, tmp_path, shared):
    archive_path, _ = library
    root = tmp_path / "build/sp1/game/scene.obj"
    root.parent.mkdir(parents=True)
    root.write_bytes(object_bytes("_scene", SELECT_ANY))
    if shared:
        entries = shared_archive(library)
        symbol, provider = "_shared", "libcpmt:second.obj"
        roots = ("0001:0010 _left 401000 f libcpmt:tiny.obj\n"
                 "0001:0020 _right 402000 f libcpmt:second.obj\n")
    else:
        entries = {SYMBOL_NAME: Entry(0x403000, 3, "library", SYMBOL_NAME, "runtime")}
        symbol, provider, roots = SYMBOL_NAME, "libcpmt:tiny.obj", ""
    entries["_scene"] = Entry(0x400100, 3, "library", "_scene", "game")
    monkeypatch.setattr(check_link, "ROOT", tmp_path)
    monkeypatch.setattr(check_link, "CONFIG", runtime.CONFIG)
    monkeypatch.setattr(check_link, "catalogs", lambda: (["game"], [CATALOG]))
    monkeypatch.setattr(check_link, "read_original", lambda: b"")
    monkeypatch.setattr(check_link, "Retail", lambda raw: None)
    monkeypatch.setattr(check_link, "read_entries", lambda *args: entries)
    monkeypatch.setattr(check_link, "compile_objects", lambda *args: [root])
    monkeypatch.setattr(check_link, "library_owners", lambda: {"_scene": "game/scene.obj"})

    def link(*args, log):
        assert args[2].startswith("@") and args[3] == "/link"
        cl_rsp = Path(args[2][1:].removeprefix("Z:").replace("\\", "/"))
        cl_lines = cl_rsp.read_text(encoding="ascii").splitlines()
        assert check_link.windows(archive_path) in cl_lines
        assert [arg for arg in args[4:] if arg.startswith("/INCLUDE:")] == ["/INCLUDE:_scene"]
        log.with_suffix(".map").write_text(
            f"0001:0000 _scene 400100 f input000.obj\n{roots}"
            f"0001:0030 {symbol} 403000 f {provider}\n")

    monkeypatch.setattr(check_link, "run", link)
    check_link.verify("sp1")
    provider = "libcpmt:tiny.obj" if shared else "other:tiny.obj"
    with pytest.raises(ValueError, match=f"expected {symbol} from libcpmt"):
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


# C jump routines import an absolute constant. Selecting the defining code
# block independently requires an explicit handler declaration.
JUMP_ONE = "build/intel/mt_obj/longjmp.obj"
JUMP_TWO = "build/intel/mt_obj/setjmp3.obj"
JUMP_SOURCE = "build/intel/mt_obj/exsup.obj"
ABSOLUTE = ("__except_list", 0, -1, 0, EXTERNAL)
IMPORTED = ("__except_list", 0, 0, 0, EXTERNAL)
JUMP_PUBLICS = "  Address  Publics by Value  Rva+Base  Lib:Object\n"
JUMP_ROW = " 0000:00000000  __except_list  00000000  <absolute>\n"


def jump_object(entry=None, symbol=ABSOLUTE, kind=DIR32, addend=0, count=1):
    data = b"demo" + pack("<I", addend)
    table = []
    names = bytearray()
    symbols = [symbol]
    if entry is not None:
        symbols.append((entry, 0, 1, 0x20, EXTERNAL))
    for name, value, section, type_id, storage in symbols:
        key = pack("<II", 0, 4 + len(names))
        names.extend(name.encode() + b"\0")
        table.append(SYMBOL.pack(key, value, section, type_id, storage, 0))
    data_at = FILE.size + SECTION.size
    rel_at = data_at + len(data)
    rel = RELOCATION.pack(4, 0, kind) * count if entry else b""
    return b"".join([
        FILE.pack(0x14C, 1, 0, rel_at + len(rel), len(symbols), 0, 0),
        SECTION.pack(b".text", 0, 0, len(data), data_at, rel_at, 0, count if entry else 0, 0, CODE),
        data, rel, *table, pack("<I", 4 + len(names)), names,
    ])


@pytest.fixture
def jump_library(tmp_path, monkeypatch):
    path = tmp_path / "libcmt.lib"
    monkeypatch.setattr(runtime, "archive_path", lambda _: path)
    options = {"members": [JUMP_ONE, JUMP_TWO]}
    monkeypatch.setattr(runtime, "CONFIG", {"link": {"runtime": {"libcmt": options}}})

    def make(providers=None, **changes):
        changes.setdefault("symbol", IMPORTED)
        parts = [(JUMP_ONE, jump_object("_longjmp", **changes)),
                 (JUMP_TWO, jump_object("__setjmp3", IMPORTED))]
        parts += providers if providers is not None else [(JUMP_SOURCE, jump_object())]
        names = bytearray()
        data = []
        for name, body in parts:
            data.append(record(f"/{len(names)}", body))
            names.extend(name.encode() + b"\0")
        raw = MAGIC + record("//", bytes(names)) + b"".join(data)
        path.write_bytes(raw)
        options["sp1"] = hashlib.sha256(raw).hexdigest()
        return runtime.load_libraries([CATALOG], "sp1")[0]

    return make


def test_jump_members_cannot_rely_on_an_unverified_partner(jump_library):
    with pytest.raises(ValueError, match="missing C jump record"):
        runtime.add_runtime([jump_library()], {}, {})
    for archive, names in [("libcpmt", [JUMP_ONE, JUMP_TWO]), ("libcmt", [JUMP_ONE]),
                           ("libcmt", [JUMP_ONE, JUMP_TWO, JUMP_SOURCE])]:
        with pytest.raises(ValueError, match="two VC8"):
            runtime.absolute_source(archive, names, iter(()))


def test_absolute_symbol_can_also_belong_to_a_selected_handler_block():
    def source(names, body):
        return runtime.absolute_source("libcmt", names, iter([(JUMP_SOURCE, body)]), handler_block=True)

    names = [JUMP_ONE, JUMP_TWO, JUMP_SOURCE]
    assert source(names, jump_object()) == hashlib.sha256(jump_object()).hexdigest()
    for missing in names:
        with pytest.raises(ValueError, match="two VC8"):
            source([name for name in names if name != missing], jump_object())
    with pytest.raises(ValueError, match="unique absolute"):
        source(names, jump_object(symbol=IMPORTED))


def test_jump_members_have_one_verified_absolute_import(jump_library, tmp_path):
    lib = jump_library()
    assert set(lib.objects) == {JUMP_ONE, JUMP_TWO}
    assert lib.record()["absolute"] == {"__except_list": {
        "member": JUMP_SOURCE, "value": 0, "sha256": hashlib.sha256(jump_object()).hexdigest(),
    }}
    entries = {key: Entry(address, 8, "library", key, "runtime")
               for key, address in [("_longjmp", 0x402000), ("__setjmp3", 0x403000)]}
    index = {}
    assert runtime.add_runtime([lib], entries, index) == {
        "_longjmp": "libcmt:longjmp.obj", "__setjmp3": "libcmt:setjmp3.obj",
    }
    for key, entry in entries.items():
        d, = index[key]
        assert relocate(d, entry, entries, None) == (b"demo" + bytes(4), [])
        with pytest.raises(ValueError, match="unverified"):
            forged = replace(d.section, flags=CODE | COMDAT)
            relocate(Definition(d.path, d.symbol, forged), entry, entries, None)
    path = tmp_path / "test.map"
    path.write_text(JUMP_PUBLICS + JUMP_ROW)
    check_link.check_jump_map(path, [lib])
    path.write_bytes(jump_object())
    with pytest.raises(ValueError, match="pinned CRT"):
        check_link.index_objects([path])
    path.write_text("address,size,kind,symbol\n00401000,,reference,__except_list\n")
    with pytest.raises(ValueError, match="absolute CRT symbol"):
        read_catalogs([path])


@pytest.mark.parametrize("providers", [
    [],
    [(JUMP_SOURCE, jump_object())] * 2,
    [(JUMP_SOURCE, jump_object()), ("other.obj", jump_object())],
    [("other/exsup.obj", jump_object())],
    [(JUMP_SOURCE, jump_object(symbol=("__except_list", 1, -1, 0, EXTERNAL)))],
    [(JUMP_SOURCE, jump_object(symbol=("__except_list", 0, -1, 0x20, EXTERNAL)))],
    [(JUMP_SOURCE, jump_object(symbol=("__except_list", 0, -1, 0, STATIC)))],
    [(JUMP_SOURCE, jump_object(symbol=IMPORTED))],
])
def test_jump_constant_requires_unique_source(jump_library, providers):
    with pytest.raises(ValueError, match="__except_list"):
        jump_library(providers)


@pytest.mark.parametrize("changes", [
    {"kind": REL32}, {"addend": 4}, {"count": 0}, {"count": 2},
    {"symbol": ABSOLUTE}, {"symbol": ("__except_list", 0, 0, 0, STATIC)},
])
def test_jump_constant_requires_one_plain_dir32(jump_library, changes):
    with pytest.raises(ValueError, match="__except_list"):
        runtime.SingleFunction(jump_library(**changes), JUMP_ONE)


@pytest.mark.parametrize("body", [
    JUMP_PUBLICS, JUMP_ROW, JUMP_PUBLICS + "Static symbols\n" + JUMP_ROW,
    JUMP_PUBLICS + JUMP_ROW * 2,
    JUMP_PUBLICS + JUMP_ROW.replace("0000:", "0001:"),
    JUMP_PUBLICS + JUMP_ROW.replace("  00000000 ", "  00000004 "),
    JUMP_PUBLICS + JUMP_ROW.replace("<absolute>", "libcmt:exsup.obj"),
])
def test_jump_constant_requires_public_absolute_map_row(jump_library, tmp_path, body):
    path = tmp_path / "test.map"
    path.write_text(body)
    with pytest.raises(ValueError, match="__except_list"):
        check_link.check_jump_map(path, [jump_library()])


def shared_object(root, name=b"_shared", data=bytes(4) + b"!", code=True, flags=0, kind=DIR32,
                  offset=0, target=b"_target", value=0, target_section=0,
                  selection=SELECT_ANY, storage=EXTERNAL):
    # Each member supplies one unique public function alongside its shared copy.
    start = FILE.size + 2 * SECTION.size
    fixup = start + 3 + len(data)
    label = b".text" if code else b".rdata"
    return b"".join([
        FILE.pack(0x14C, 2, 0, fixup + RELOCATION.size, 7, 0, 0),
        SECTION.pack(b".text", 0, 0, 3, start, 0, 0, 0, 0, CODE | COMDAT),
        SECTION.pack(label, 0, 0, len(data), start + 3, fixup, 0, 1, 0,
                     flags | COMDAT | (CODE if code else 0)),
        b"xyz", data, RELOCATION.pack(offset, 6, kind),
        SYMBOL.pack(b".text", 0, 1, 0, STATIC, 1),
        pack("<IHHIhBBh", 3, 0, 0, 0, 0, SELECT_NODUPLICATES, 0, 0),
        SYMBOL.pack(root, 0, 1, 0x20, EXTERNAL, 0),
        SYMBOL.pack(label, 0, 2, 0, STATIC, 1),
        pack("<IHHIhBBh", len(data), 1, 0, 0, 0, selection, 0, 0),
        SYMBOL.pack(name, 0, 2, 0x20 if code else 0, storage, 0),
        SYMBOL.pack(target, value, target_section, 0, EXTERNAL, 0),
        pack("<I", 4),
    ])


def shared_archive(library, code=True, **changes):
    path, options = library
    second = shared_object(b"_right", code=code, **changes)
    path.write_bytes(archive(shared_object(b"_left", code=code)) + record("second.obj/", second))
    group = {"members": ["second.obj", MEMBER], "symbols": ["_shared"]}
    options.update(sp1=hashlib.sha256(path.read_bytes()).hexdigest(),
                   members=[MEMBER, "second.obj"], shared=[group])
    return {
        "_left": Entry(0x401000, 3, "library", "_left", "runtime"),
        "_right": Entry(0x402000, 3, "library", "_right", "runtime"),
        "_shared": Entry(0x403000, 5, "library" if code else "literal", "_shared", "runtime"),
        "_target": Entry(0x405000, 0, "reference", "_target", "runtime"),
        "_alias": Entry(0x405000, 0, "reference", "_alias", "runtime"),
    }


@pytest.mark.parametrize("code", [True, False])
def test_shared_runtime_compares_every_copy_and_checks_the_named_owner(library, code):
    entries = shared_archive(library, code)
    lib, = runtime.load_libraries([CATALOG], "sp1")
    assert lib.record()["shared"] == {"_shared": ["second.obj", MEMBER]}
    index = {}
    owners = runtime.add_runtime([lib], entries, index)
    assert owners["_shared"] == "libcpmt:second.obj"
    expected = pack("<I", 0x405000) + b"!"
    image = SimpleNamespace(read=lambda address, size, **kwargs: expected if size == 5 else b"xyz")
    result = compare(entries, index, image)[-1]
    assert result.matches and result.compiled == expected
    assert result.sources == ("libcpmt.lib/tiny.obj", "libcpmt.lib/second.obj")
    assert not result.discarded
    with pytest.raises(ValueError, match="multiple providers"):
        runtime.add_runtime([lib], entries, {"_shared": index["_shared"]})


@pytest.mark.parametrize("change", [
    dict(data=bytes(4) + b"?"), dict(flags=0x100000), dict(selection=SELECT_NODUPLICATES),
    dict(storage=STATIC), dict(offset=1), dict(kind=REL32), dict(value=1),
    dict(target_section=2), dict(target=b"_alias"),  # Same VA as _target, but another symbol.
])
def test_shared_sections_require_identical_metadata_and_fixups(library, change):
    entries = shared_archive(library, **change)
    with pytest.raises(ValueError, match="SELECT_ANY|conflicting shared|non-external shared"):
        runtime.add_runtime(runtime.load_libraries([CATALOG], "sp1"), entries, {})


def test_sharing_cannot_ignore_missing_or_unlisted_copies(library):
    entries = shared_archive(library, name=b"_other")
    with pytest.raises(ValueError, match="missing shared"):
        runtime.add_runtime(runtime.load_libraries([CATALOG], "sp1"), entries, {})
    entries = shared_archive(library)
    del library[1]["shared"]
    with pytest.raises(ValueError, match="multiple providers"):
        runtime.add_runtime(runtime.load_libraries([CATALOG], "sp1"), entries, {})
    shared_archive(library)
    runtime.CONFIG["link"]["select_any"] = {"libcpmt.lib/tiny.obj": ["_shared"]}
    with pytest.raises(ValueError, match="single runtime copy"):
        runtime.load_libraries([CATALOG], "sp1")


@pytest.mark.parametrize("group", [
    {}, {"members": [MEMBER], "symbols": ["_shared"]},
    {"members": [MEMBER, MEMBER], "symbols": ["_shared"]},
    {"members": [MEMBER, "other.obj"], "symbols": ["_shared"]},
    {"members": [MEMBER, "second.obj"], "symbols": ["_shared", "_shared"]},
    {"members": [MEMBER, "second.obj"], "symbols": []},
])
def test_invalid_shared_runtime_rules(library, group):
    shared_archive(library)
    library[1]["shared"] = [group]
    with pytest.raises(ValueError, match="shared runtime"):
        runtime.load_libraries([CATALOG], "sp1")


def test_extra_shared_runtime_copy_needs_review(library):
    entries = shared_archive(library)
    path, options = library
    path.write_bytes(path.read_bytes() + record("third.obj/", shared_object(b"_third")))
    options["sp1"] = hashlib.sha256(path.read_bytes()).hexdigest()
    options["members"].append("third.obj")
    with pytest.raises(ValueError, match="unexpected provider"):
        runtime.add_runtime(runtime.load_libraries([CATALOG], "sp1"), entries, {})


def test_shared_only_member_must_supply_the_other_map(library):
    entries = shared_archive(library)
    del entries["_left"]
    libs = runtime.load_libraries([CATALOG], "sp1")
    with pytest.raises(ValueError, match="no registered runtime function"):
        runtime.add_runtime(libs, entries, {})
    runtime.CONFIG["link"]["application"] = {"shared": {"_shared": "libcpmt:tiny.obj"}}
    index = {}
    owners = runtime.add_runtime(libs, entries, index)
    assert owners["_shared"] == "libcpmt:second.obj" and len(index["_shared"]) == 2


@pytest.fixture
def table(library, monkeypatch):
    # Both copies load an interior data pointer and call _right. Only the
    # second object defines them. Keep the original COFF identities distinct.
    entries = shared_archive(library)
    library[1]["tables"] = {"second.obj": {"_table": 0, "_target": 4}}
    entries["_shared"] = replace(entries["_shared"], size=9)
    entries["_table"] = Entry(0x404ffc, 12, "literal", "_table", "runtime")
    entries["_inside"] = Entry(0x405004, 0, "reference", "_inside", "runtime")
    lib, = runtime.load_libraries([CATALOG], "sp1")
    objects = {data: runtime.Object.parse(data) for data in lib.objects.values()}
    for name, data in lib.objects.items():
        obj = objects[data]
        resident = name == "second.obj"
        if resident:
            second = obj
            obj.symbols[6] = replace(obj.symbols[6], section=3, offset=4)
            obj.symbols[7] = replace(obj.symbols[6], name="_table", offset=0)
            obj.symbols[8] = replace(obj.symbols[6], name="_inside", offset=8,
                                     external=False, static=True)
            pointer = Relocation(4, obj.symbols[7], DIR32)
            obj.sections[3] = Section(".data", INITIALIZED, b"head" + bytes(4) + b"tail", (pointer,))
        else:
            obj.symbols[7] = replace(obj.symbols[2], name="_right", section=0)
        target = obj.symbols[2 if resident else 7]
        calls = (Relocation(0, obj.symbols[6], DIR32), Relocation(5, target, REL32))
        obj.sections[2] = replace(obj.sections[2], data=bytes(4) + b"\xe8" + bytes(4), relocations=calls)
    monkeypatch.setattr(runtime.Object, "parse", objects.__getitem__)
    return lib, entries, second


def test_shared_targets_use_their_own_verified_sections(table):
    lib, entries, _ = table
    index = {}
    owners = runtime.add_runtime([lib], entries, index)
    assert lib.record()["tables"] == {"second.obj": {"_table": 0, "_target": 4}}
    assert owners["_table"] == owners["_target"] == "libcpmt:second.obj"
    assert "_inside" not in owners and "_target" not in index
    assert [d.section.relocations[0].target.offset for d in index["_shared"]] == [0, 4]
    expected = {0x401000: b"xyz", 0x402000: b"xyz",
                0x403000: pack("<I", 0x405000) + b"\xe8" + pack("<i", -0x1009),
                0x404ffc: b"head" + pack("<I", 0x404ffc) + b"tail"}
    image = SimpleNamespace(read=lambda address, size, **kwargs: expected[address])
    assert all(r.matches for r in compare(entries, index, image))
    expected[0x404ffc] = b"head" + pack("<I", 0x405000) + b"tail"
    assert not next(r for r in compare(entries, index, image) if r.entry.symbol == "_table").matches


@pytest.mark.parametrize("change", [
    "offset", "private", "size", "flags", "pointer", "addend", "call", "function", "alias", "duplicate",
])
def test_shared_targets_reject_partial_definitions_and_wrong_offsets(table, change):
    lib, entries, obj = table
    data, shared = obj.sections[3], obj.sections[2]
    if change == "offset":
        obj.symbols[6] = replace(obj.symbols[6], offset=5)
    elif change == "private":
        entries["_inside"] = replace(entries["_inside"], address=0x405003)
    elif change == "size":
        entries["_table"] = replace(entries["_table"], size=11)
    elif change == "flags":
        obj.sections[3] = replace(data, flags=INITIALIZED | COMDAT)
    elif change == "pointer":
        obj.sections[3] = replace(data, relocations=(Relocation(4, obj.symbols[2], DIR32),))
    elif change == "addend":
        obj.sections[3] = replace(data, data=b"head" + pack("<I", 1) + b"tail")
    elif change == "call":
        obj.sections[2] = replace(shared, data=bytes(9))
    elif change == "function":
        entries["_right"] = replace(entries["_right"], size=2)
    elif change == "duplicate":
        obj.symbols[9] = replace(obj.symbols[6], section=1)
    else:
        obj.symbols[9] = replace(obj.symbols[2], name="_alias")
    with pytest.raises(ValueError, match="runtime table|complete runtime|shared relocation"):
        runtime.add_runtime([lib], entries, {})


def test_table_map_requires_every_public_address_relative_to_the_base(table, tmp_path):
    lib, entries, _ = table
    owners = runtime.add_runtime([lib], entries, {})
    path = tmp_path / "providers.map"
    root = " 0003:00000010 _table 10002010 libcpmt:second.obj\n"
    interior = " 0003:00000014 _target 10002014 libcpmt:second.obj\n"
    path.write_text(root + interior)
    check_block_map(path, [lib], owners)
    for row in ("", interior.replace("10002014", "10002015"), interior.replace("00000014", "00000018"),
                interior.replace("second.obj", "tiny.obj"), interior.replace("0003:", "0002:")):
        path.write_text(root + row)
        with pytest.raises(ValueError, match="runtime block label"):
            check_block_map(path, [lib], owners)


PRIVATE = f"local:libcpmt:{MEMBER}!_emit"


@pytest.fixture
def function_table(library, monkeypatch):
    """One member exports both an ordinary table and three read-only function pointers."""
    pairs = [["_first", "_tiny"], ["_next", "_cleanup"], ["_last", "_cleanup"]]
    library[1].update(tables={MEMBER: {"_low": 0, "_high": 4}}, function_tables={MEMBER: pairs})
    obj = runtime.Object.parse(object_bytes())
    root, = [s for s in obj.symbols.values() if s.external]
    obj.symbols[4] = replace(root, name="_cleanup", section=2)
    obj.sections[2] = replace(obj.sections[1], data=b"z")
    entries = {"_tiny": Entry(0x401000, 3, "library", "_tiny", "runtime"),
               "_cleanup": Entry(0x401010, 1, "library", "_cleanup", "runtime")}
    refs = []
    for i, (label, _) in enumerate(pairs):
        obj.symbols[5 + i] = replace(root, name=label, offset=i * 4, section=3, is_function=False)
        entries[label] = Entry(0x402000 + i * 4, 0 if i else 12,
                               "reference" if i else "literal", label, "runtime")
        refs.append(Relocation(i * 4, obj.symbols[4] if i else root, DIR32))
    obj.sections[3] = Section(".rdata", 0x40300040, bytes(12), tuple(refs))
    for i, label in enumerate(("_low", "_high")):
        obj.symbols[8 + i] = replace(root, name=label, offset=i * 4, section=4, is_function=False)
        entries[label] = Entry(0x403000 + i * 4, 0 if i else 8,
                               "reference" if i else "literal", label, "runtime")
    obj.sections[4] = Section(".data", INITIALIZED, b"low high", ())
    monkeypatch.setattr(runtime.Object, "parse", lambda raw: obj)
    return obj, entries


def test_function_table_tracks_all_labels_and_targets(function_table, library, tmp_path):
    _, entries = function_table
    lib, = runtime.load_libraries([CATALOG], "sp1")
    assert lib.record()["function_tables"] == library[1]["function_tables"]
    index = {}
    providers = runtime.add_runtime([lib], entries, index)
    assert providers == dict.fromkeys(entries, "libcpmt:tiny.obj")
    d, = index["_first"]
    assert relocate(d, entries["_first"], entries, None) == (pack("<III", 0x401000, 0x401010, 0x401010), [])
    path = tmp_path / "test.map"
    lines = "".join(f"0002:{e.address:08x} {k} {e.address:08x} libcpmt:tiny.obj\n"
                    for k, e in entries.items())
    path.write_text(lines)
    check_block_map(path, [lib], providers)
    with pytest.raises(ValueError, match="conflicting provider"):
        check_block_map(path, [lib], {**providers, "_cleanup": "other.obj"})
    for bad in (lines.replace("_last 00402008", "_last 00402004"),
                lines.replace("00402004 _next", "0040200c _next"),
                lines.replace("_next 00402004 libcpmt:tiny.obj", "_next 00402004 other.obj")):
        path.write_text(bad)
        with pytest.raises(ValueError, match="block label"):
            check_block_map(path, [lib], providers)


@pytest.mark.parametrize("pairs", [[], [["_a", "_b"]], [{"_a": "_b"}, ["_c", "_b"]],
                                    [["_a", "_b"], ["_a", "_c"]], [["_a", "_b"], ["_c", ""]]])
def test_function_table_rejects_malformed_list(library, pairs):
    library[1]["function_tables"] = {MEMBER: pairs}
    with pytest.raises(ValueError, match="function (table|pointer)"):
        runtime.load_libraries([CATALOG], "sp1")


@pytest.mark.parametrize("change", [
    "weak target", "other object", "alias", "selection", "prefix", "uncounted", "wrong target",
    "addend", "missing", "duplicate", "rel32", "skew", "hidden", "writable", "extra bytes",
])
def test_function_table_requires_matching_local_functions(function_table, change):
    obj, entries = function_table
    lib, = runtime.load_libraries([CATALOG], "sp1")
    section = obj.sections[3]
    first, second, last = section.relocations
    if change == "weak target":
        first = replace(first, target=replace(first.target, fallback="_cleanup"))
    if change == "other object":
        first = replace(first, target=replace(first.target, section=0))
    if change == "alias":
        obj.symbols[11] = replace(first.target, name="_other")
    if change == "selection":
        obj.sections[1] = replace(obj.sections[1], selection=SELECT_ANY)
    if change == "prefix":
        entries["_tiny"] = replace(entries["_tiny"], prefix=1)
    if change == "uncounted":
        entries["_tiny"] = replace(entries["_tiny"], kind="reference", size=0)
    if change == "wrong target":
        first = replace(first, target=second.target)
    if change == "addend":
        section = replace(section, data=bytes(11) + b"x")
    if change == "rel32":
        first = replace(first, kind=REL32)
    if change == "duplicate":
        last = second
    if change == "skew":
        second = replace(second, offset=5)
    if change == "hidden":
        obj.symbols[6] = replace(obj.symbols[6], external=False, static=True)
    if change == "writable":
        section = replace(section, flags=section.flags | 0x80000000)
    if change == "extra bytes":
        section = replace(section, data=bytes(16))
        entries["_first"] = replace(entries["_first"], size=16)
    refs = (first, second) if change == "missing" else (first, second, last)
    obj.sections[3] = replace(section, relocations=refs)
    with pytest.raises(ValueError):
        runtime.add_runtime([lib], entries, {})


def private_object(root=b"_tiny", body=b"abc", storage=STATIC, selection=SELECT_NODUPLICATES,
                   kind=0x20, offset=0, opcode=b"\xe8", addend=0, fixup=REL32, alias=False):
    start = FILE.size + 2 * SECTION.size
    rel = start + 5 + len(body)
    return b"".join([
        FILE.pack(0x14C, 2, 0, rel + RELOCATION.size, 6 + alias, 0, 0),
        SECTION.pack(b".text", 0, 0, 5, start, rel, 0, 1, 0, CODE | COMDAT),
        SECTION.pack(b".text", 0, 0, len(body), start + 5, 0, 0, 0, 0, CODE | COMDAT),
        opcode + pack("<I", addend), body, RELOCATION.pack(1, 5, fixup),
        SYMBOL.pack(b".text", 0, 1, 0, STATIC, 1),
        pack("<IHHIhBBh", 5, 1, 0, 0, 0, SELECT_NODUPLICATES, 0, 0),
        SYMBOL.pack(root, 0, 1, 0x20, EXTERNAL, 0),
        SYMBOL.pack(b".text", 0, 2, 0, STATIC, 1),
        pack("<IHHIhBBh", len(body), 0, 0, 0, 0, selection, 0, 0),
        SYMBOL.pack(b"_emit", offset, 2, kind, storage, 0),
        SYMBOL.pack(b"_alias", 0, 2, 0x20, STATIC, 0) if alias else b"",
        pack("<I", 4),
    ])


def private_entries():
    return {
        "_tiny": Entry(0x401000, 5, "library", "_tiny", "runtime"),
        PRIVATE: Entry(0x401123, 3, "library", PRIVATE, "runtime"),
    }


def test_private_calls_keep_their_member_and_full_relocation(library):
    path, options = library
    path.write_bytes(archive(private_object()) + record("other.obj/", private_object(b"_other", b"def")))
    options.update(sp1=hashlib.sha256(path.read_bytes()).hexdigest(), members=[MEMBER, "other.obj"])
    other = "local:libcpmt:other.obj!_emit"
    entries = private_entries()
    entries["_other"] = Entry(0x402000, 5, "library", "_other", "runtime")
    entries[other] = Entry(0x402321, 3, "library", other, "runtime")
    index = {}
    assert runtime.add_runtime(runtime.load_libraries([CATALOG], "sp1"), entries, index) == {
        "_tiny": "libcpmt:tiny.obj", PRIVATE: "libcpmt:tiny.obj",
        "_other": "libcpmt:other.obj", other: "libcpmt:other.obj"}
    assert "_emit" not in index
    expected = {0x401000: b"\xe8" + pack("<I", 0x11e), 0x401123: b"abc",
                0x402000: b"\xe8" + pack("<I", 0x31c), 0x402321: b"def"}
    image = SimpleNamespace(read=lambda address, size, **kw: expected[address])
    assert all(result.matches for result in compare(entries, index, image))
    expected[0x401000] = expected[0x402000]
    expected[0x402321] = b"deg"
    failures = {r.entry.symbol for r in compare(entries, index, image) if not r.matches}
    assert failures == {"_tiny", other}


@pytest.mark.parametrize("change", [
    dict(storage=EXTERNAL), dict(storage=6), dict(kind=0), dict(selection=SELECT_ANY), dict(offset=1),
    dict(alias=True), dict(body=b"abcd"), dict(fixup=DIR32), dict(addend=1), dict(opcode=b"!"),
])
def test_private_helper_requires_a_complete_section_and_direct_call(library, change):
    lib = pin(library, private_object(**change))
    with pytest.raises(ValueError, match="private function COMDAT|direct local call"):
        runtime.add_runtime([lib], private_entries(), {})


def test_private_function_needs_one_name_address_and_public_caller(library):
    lib = pin(library, private_object())
    entries = private_entries()
    with pytest.raises(ValueError, match="public caller"):
        runtime.add_runtime([lib], {PRIVATE: entries[PRIVATE]}, {})
    with pytest.raises(ValueError, match="private function COMDAT"):
        runtime.add_runtime([lib], {**entries, "_emit": replace(entries[PRIVATE], symbol="_emit")}, {})
    with pytest.raises(ValueError, match="duplicate runtime function address"):
        runtime.add_runtime([lib], {**entries, "_alias": replace(entries[PRIVATE], symbol="_alias")}, {})


# A separately declared public entry can end by transferring control to a
# member-local helper. That helper in turn calls another local COMDAT.
LOCAL_BODY = f"local:libcpmt:{MEMBER}!_body"
TAIL = {MEMBER: [SYMBOL_NAME, "_body"]}


def private_chain(opcode=b"\xe9", tail=REL32, addend=0, padding=b"", dest=8, child=b"\xe8",
                  root_storage=EXTERNAL, root_selection=SELECT_NODUPLICATES):
    codes = [opcode + pack("<I", addend) + padding, child + bytes(4), b"abc"]
    labels = [(b"_tiny", root_storage), (b"_body", STATIC), (b"_emit", STATIC)]
    begin = FILE.size + 3 * SECTION.size
    fixups = [RELOCATION.pack(1, 5, tail), RELOCATION.pack(1, dest, REL32)]
    rel = begin + sum(map(len, codes))
    sections, symbols = [], []
    for i, code in enumerate(codes):
        target, storage = labels[i]
        count = int(i < len(fixups))
        sections.append(SECTION.pack(b".text", 0, 0, len(code), begin,
                                     rel + i * RELOCATION.size if count else 0, 0, count, 0,
                                     CODE | COMDAT))
        selection = root_selection if not i else SELECT_NODUPLICATES
        symbols += [SYMBOL.pack(b".text", 0, i + 1, 0, STATIC, 1),
                    pack("<IHHIhBBh", len(code), count, 0, 0, 0, selection, 0, 0),
                    SYMBOL.pack(target, 0, i + 1, 0x20, storage, 0)]
        begin += len(code)
    header = FILE.pack(0x14C, 3, 0, rel + len(fixups) * RELOCATION.size, len(symbols), 0, 0)
    return b"".join([header, *sections, *codes, *fixups, *symbols, pack("<I", 4)])


def chain_entries():
    return {**private_entries(), LOCAL_BODY: Entry(0x401100, 5, "library", LOCAL_BODY, "runtime")}


def test_explicit_tail_transfer_binds_both_private_helpers(library):
    library[1]["private_tails"] = TAIL
    lib = pin(library, private_chain())
    assert lib.record()["private_tails"] == TAIL
    entries = chain_entries()
    index = {}
    owners = runtime.add_runtime([lib], entries, index)
    assert owners == dict.fromkeys(entries, "libcpmt:tiny.obj")
    expected = {0x401000: b"\xe9" + pack("<I", 0xfb), 0x401100: b"\xe8" + pack("<I", 0x1e),
                0x401123: b"abc"}
    image = SimpleNamespace(read=lambda address, size, **kw: expected[address])
    assert all(r.matches for r in compare(entries, index, image))
    with pytest.raises(ValueError, match="undeclared private target"):
        runtime.add_runtime([lib], {k: v for k, v in entries.items() if k != PRIVATE}, {})


@pytest.mark.parametrize("choice", [
    None, {"other.obj": ["_tiny", "_body"]}, {MEMBER: "_tiny"}, {MEMBER: ["_tiny", "_tiny"]},
    {MEMBER: ["_tiny", LOCAL_BODY]}, {MEMBER: ["_tiny"]}, {MEMBER: ["", "_body"]},
])
def test_private_tail_requires_explicit_member_and_pair(library, choice):
    library[1]["private_tails"] = choice
    with pytest.raises(ValueError, match="private tail call selection"):
        pin(library, private_chain())


@pytest.mark.parametrize("change", [
    dict(opcode=b"\xe8"), dict(addend=1), dict(tail=DIR32), dict(padding=b"x"),
    dict(child=b"\xe9"), dict(dest=5), dict(root_storage=STATIC), dict(root_selection=SELECT_ANY),
])
def test_private_tail_rejects_wrong_transfers_and_unreachable_helpers(library, change):
    library[1]["private_tails"] = TAIL
    entries = chain_entries()
    if "padding" in change:
        entries[SYMBOL_NAME] = replace(entries[SYMBOL_NAME], size=6)
    with pytest.raises(ValueError, match="direct local call|private tail call|public caller"):
        runtime.add_runtime([pin(library, private_chain(**change))], entries, {})


def test_other_members_still_require_direct_public_calls(library):
    with pytest.raises(ValueError, match="direct local call"):
        runtime.add_runtime([pin(library, private_chain())], chain_entries(), {})
    with pytest.raises(ValueError, match="public caller"):
        runtime.add_runtime([pin(library, private_chain(opcode=b"\xe8"))], chain_entries(), {})


def test_private_map_uses_only_static_functions_with_the_exact_provider(tmp_path):
    path = tmp_path / "providers.map"
    other = "local:libcpmt:other.obj!_emit"
    header = " Static symbols\n"
    row = " 0001:00000200 _emit 00401200 f libcpmt:tiny.obj\n"
    second = " 0001:00000203 _emit 00401203 f libcpmt:other.obj\n"
    path.write_text(header + second + row)
    assert check_link.read_map(path, {PRIVATE}) == {PRIVATE: "libcpmt:tiny.obj"}
    assert check_link.read_map(path, {PRIVATE, other})[other] == "libcpmt:other.obj"
    path.write_text(header + second)
    assert not check_link.read_map(path, {PRIVATE})
    for text in (row, header + row + row, header + row.replace(" f ", " "),
                 header + row + second.replace("00401203", "00401200")):
        path.write_text(text)
        with pytest.raises(ValueError, match="private function"):
            check_link.read_map(path, {PRIVATE, other})
    for label in ("_emit", "local:libcpmt:extra/tiny.obj!_emit"):
        with pytest.raises(ValueError, match="ambiguous private function"):
            check_link.read_map(path, {PRIVATE, label})


@pytest.fixture
def private_table(library, monkeypatch):
    library[1]["private_tables"] = {MEMBER: {"_states": 0, "_flag": 8}}
    lib = pin(library, private_object())
    obj = runtime.Object.parse(lib.objects[MEMBER])
    obj.symbols[3] = replace(obj.symbols[3], name=".data")
    obj.symbols[5] = replace(obj.symbols[5], name="_states", is_function=False)
    obj.symbols[6] = replace(obj.symbols[5], name="_flag", offset=8)
    refs = (Relocation(0, obj.symbols[5], DIR32), Relocation(4, obj.symbols[6], DIR32))
    obj.sections[1] = replace(obj.sections[1], data=bytes(8), relocations=refs)
    obj.sections[2] = Section(".data", INITIALIZED, b"abcdefghflag", ())
    monkeypatch.setattr(runtime.Object, "parse", lambda data: obj)
    entries = {"_tiny": Entry(0x401000, 8, "library", "_tiny", "runtime"),
               "_states": Entry(0x405000, 12, "literal", "_states", "runtime"),
               "_flag": Entry(0x405008, 0, "reference", "_flag", "runtime")}
    return lib, entries, obj


def test_private_tables_require_verified_direct_users_in_the_same_member(private_table):
    lib, entries, _ = private_table
    index = {}
    assert runtime.add_runtime([lib], entries, index) == {"_tiny": "libcpmt:tiny.obj"}
    assert lib.record()["private_tables"] == {MEMBER: {"_states": 0, "_flag": 8}}
    assert set(index) == {"_tiny", "_states"}
    expected = {0x401000: pack("<II", 0x405000, 0x405008), 0x405000: b"abcdefghflag"}
    image = SimpleNamespace(read=lambda address, size, **kwargs: expected[address])
    assert all(result.matches for result in compare(entries, index, image))
    expected[0x405000] = b"abcdefghfla!"
    assert not compare(entries, index, image)[1].matches


@pytest.mark.parametrize("change", [
    "unlisted", "public", "missing", "interior", "tail", "alias", "size", "user", "fixup",
    "cross_label", "cross_end", "weak", "foreign",
])
def test_private_tables_fail_closed(private_table, library, change):
    lib, entries, obj = private_table
    code, data = obj.sections[1], obj.sections[2]
    refs = code.relocations
    if change == "unlisted":
        del library[1]["private_tables"]
        lib, = runtime.load_libraries([CATALOG], "sp1")
    elif change == "public":
        obj.symbols[6] = replace(obj.symbols[6], external=True, static=False)
    elif change == "missing":
        obj.sections[1] = replace(code, relocations=refs[:1])
    elif change == "interior":
        entries["_flag"] = replace(entries["_flag"], address=0x405009)
    elif change == "tail":
        obj.symbols[6] = replace(obj.symbols[6], offset=12)
    elif change == "alias":
        obj.symbols[7] = replace(obj.symbols[6], name="_alias")
    elif change == "size":
        entries["_states"] = replace(entries["_states"], size=8)
    elif change == "user":
        entries["_tiny"] = replace(entries["_tiny"], size=7)
    elif change == "fixup":
        obj.sections[2] = replace(data, relocations=refs[:1])
    elif change in ("cross_label", "cross_end"):
        n = 8 if change == "cross_label" else 5
        target = obj.symbols[5 if change == "cross_label" else 6]
        obj.sections[1] = replace(code, data=bytes(8) + pack("<I", n),
                                  relocations=refs + (Relocation(8, target, DIR32),))
        entries["_tiny"] = replace(entries["_tiny"], size=12)
    elif change == "weak":
        obj.symbols[6] = replace(obj.symbols[6], fallback="_fallback")
    else:
        target = replace(obj.symbols[6], section=0, offset=0, external=True, static=False)
        obj.sections[1] = replace(code, relocations=(refs[0], Relocation(4, target, DIR32)))
    with pytest.raises(ValueError, match="runtime table|complete runtime"):
        runtime.add_runtime([lib], entries, {})


def test_table_pointer_array_has_exact_coverage_and_order(table, library):
    lib, entries, obj = table
    # Last public label at offset 8. Its two pointers refer to private labels
    # in the same member, each with a separate address record.
    obj.symbols[6] = replace(obj.symbols[6], offset=8)
    obj.symbols[8] = replace(obj.symbols[8], offset=4)
    obj.symbols[9] = replace(obj.symbols[8], name="_next", offset=6)
    pointers = (Relocation(8, obj.symbols[8], DIR32), Relocation(12, obj.symbols[9], DIR32))
    obj.sections[3] = replace(obj.sections[3], data=b"headAABB" + bytes(8), relocations=pointers)
    entries["_table"] = replace(entries["_table"], size=16)
    entries["_target"] = replace(entries["_target"], address=0x405004)
    entries["_inside"] = replace(entries["_inside"], address=0x405000)
    entries["_next"] = replace(entries["_inside"], symbol="_next", address=0x405002)
    labels = {"_table": 0, "_target": 8}
    library[1].update(tables={"second.obj": labels}, table_arrays={"second.obj": ["_inside", "_next"]})
    lib, = runtime.load_libraries([CATALOG], "sp1")
    assert lib.record()["table_arrays"] == {"second.obj": ["_inside", "_next"]}
    targets = lib.table_arrays["second.obj"]
    assert runtime.check_table(obj, labels, entries, targets) == {obj.symbols[6], obj.symbols[7]}
    for array in ((), targets[::-1], targets + ("_table",)):
        with pytest.raises(ValueError, match="runtime table"):
            runtime.check_table(obj, labels, entries, array)
    for bad in (pointers[:1], pointers * 2, (pointers[0], replace(pointers[1], kind=REL32))):
        obj.sections[3] = replace(obj.sections[3], relocations=bad)
        with pytest.raises(ValueError, match="runtime table"):
            runtime.check_table(obj, labels, entries, targets)


def folded_archive(library, first=None, second=None):
    path, options = library
    path.write_bytes(archive(first or private_object()) +
                     record("other.obj/", second or private_object(b"_other")))
    members = [MEMBER, "other.obj"]
    options.update(sp1=hashlib.sha256(path.read_bytes()).hexdigest(), members=members,
                   shared=[{"members": members, "symbols": [PRIVATE]}])
    entries = private_entries()
    entries["_other"] = Entry(0x402000, 5, "library", "_other", "runtime")
    return entries


def test_folded_private_functions_verify_both_sections_but_count_once(library):
    entries = folded_archive(library)
    libs = runtime.load_libraries([CATALOG], "sp1")
    index = {}
    owners = runtime.add_runtime(libs, entries, index)
    assert owners[PRIVATE] == "libcpmt:tiny.obj"
    assert check_link.private_providers(libs) == {PRIVATE: ("libcpmt:tiny.obj", "libcpmt:other.obj")}
    expected = {0x401000: b"\xe8" + pack("<i", 0x11e), 0x401123: b"abc",
                0x402000: b"\xe8" + pack("<i", -0xee2)}
    image = SimpleNamespace(read=lambda address, size, **kw: expected[address])
    results = compare(entries, index, image)
    assert len(results) == 3 and all(result.matches for result in results)
    assert results[1].sources == ("libcpmt.lib/tiny.obj", "libcpmt.lib/other.obj")
    assert not results[1].discarded
    other = "local:libcpmt:other.obj!_emit"
    entries[other] = replace(entries[PRIVATE], symbol=other, address=0x402123)
    with pytest.raises(ValueError, match="duplicate private"):
        runtime.add_runtime(libs, entries, {})


@pytest.mark.parametrize("change", [
    dict(body=b"def"), dict(addend=1), dict(opcode=b"!"), dict(selection=SELECT_ANY), dict(alias=True),
])
def test_folded_private_functions_reject_a_bad_second_copy(library, change):
    entries = folded_archive(library, second=private_object(b"_other", **change))
    with pytest.raises(ValueError, match="conflicting shared|direct local call|private function COMDAT"):
        runtime.add_runtime(runtime.load_libraries([CATALOG], "sp1"), entries, {})


def test_folded_private_groups_need_a_single_canonical_member(library):
    _, options = library
    folded_archive(library)
    for key in ("local:libcpmt:other.obj!_emit", PRIVATE + "!alias", PRIVATE[:-5]):
        options["shared"][0]["symbols"] = [key]
        with pytest.raises(ValueError, match="invalid shared private"):
            runtime.load_libraries([CATALOG], "sp1")


def test_folded_private_calls_check_target_identity_and_addends(library, monkeypatch):
    body = b"\xe8" + bytes(4)
    entries = folded_archive(library, private_object(body=body), private_object(b"_other", body))
    entries[PRIVATE] = replace(entries[PRIVATE], size=5)
    libs = runtime.load_libraries([CATALOG], "sp1")
    objects = {raw: runtime.Object.parse(raw) for raw in libs[0].objects.values()}
    monkeypatch.setattr(runtime.Object, "parse", objects.__getitem__)
    for obj in objects.values():
        target = replace(obj.symbols[2], name="_tiny", section=0)
        obj.sections[2] = replace(obj.sections[2], relocations=(Relocation(1, target, REL32),))
    runtime.add_runtime(libs, entries, {})
    section = obj.sections[2]
    obj.sections[2] = replace(section, data=b"\xe8" + pack("<i", 1))
    with pytest.raises(ValueError, match="no addend"):
        runtime.add_runtime(libs, entries, {})
    obj.sections[2] = replace(section, relocations=(Relocation(1, replace(target, name="_other"), REL32),))
    with pytest.raises(ValueError, match="conflicting shared"):
        runtime.add_runtime(libs, entries, {})
    obj.sections[2] = replace(section, relocations=(Relocation(1, obj.symbols[2], REL32),))
    with pytest.raises(ValueError, match="unverified external"):
        runtime.add_runtime(libs, entries, {})


def test_folded_maps_require_the_exact_number_of_identical_static_rows(tmp_path):
    path = tmp_path / "folded.map"
    header = " Static symbols\n"
    primary = " 0001:00000200 _emit 00401200 f libcpmt:tiny.obj\n"
    other = primary.replace("tiny.obj", "other.obj")
    group = {PRIVATE: ("libcpmt:tiny.obj", "libcpmt:other.obj")}
    path.write_text(header + primary)
    assert check_link.read_map(path, {PRIVATE}, folded=group) == {PRIVATE: "libcpmt:tiny.obj"}
    path.write_text(header + other + other)
    assert check_link.read_map(path, {PRIVATE}, folded=group, icf=True) == {PRIVATE: "libcpmt:other.obj"}
    with pytest.raises(ValueError, match="folded private"):
        check_link.read_map(path, {PRIVATE}, folded=group)
    for text in ("", primary, primary + primary * 2, primary + other,
                 primary + primary.replace("00401200", "00401201"),
                 other + other.replace("00000200", "00000201"), other.replace(" f ", " ")):
        path.write_text(header + text)
        with pytest.raises(ValueError, match="private function"):
            check_link.read_map(path, {PRIVATE}, folded=group, icf=True)


LOCAL = f"local:libcpmt:{MEMBER}!_word"


def local_object(root=b"_tiny", word=b"abcd", storage=STATIC, kind=0, section=2, offset=0,
                 flags=INITIALIZED, fixup=DIR32, addend=0, alias=False, extra_fixup=False):
    start = FILE.size + 2 * SECTION.size
    rel = start + 5 + len(word)
    fixups = RELOCATION.pack(1, 4, fixup)
    if extra_fixup:
        fixups += RELOCATION.pack(0, 2, DIR32)
    return b"".join([
        FILE.pack(0x14C, 2, 0, rel + len(fixups), 5 + alias, 0, 0),
        SECTION.pack(b".text", 0, 0, 5, start, rel, 0, 1, 0, CODE | COMDAT),
        SECTION.pack(b".data", 0, 0, len(word), start + 5, rel + RELOCATION.size,
                     0, int(extra_fixup), 0, flags),
        b"!" + pack("<I", addend), word, fixups,
        SYMBOL.pack(b".text", 0, 1, 0, STATIC, 1),
        pack("<IHHIhBBh", 5, 1, 0, 0, 0, SELECT_NODUPLICATES, 0, 0),
        SYMBOL.pack(root, 0, 1, 0x20, EXTERNAL, 0),
        SYMBOL.pack(b".data", 0, 2, 0, STATIC, 0),
        SYMBOL.pack(b"_word", offset, section, kind, storage, 0),
        SYMBOL.pack(b"_alias", 0, 2, 0, STATIC, 0) if alias else b"",
        pack("<I", 4),
    ])


def local_entries():
    return {
        "_tiny": Entry(0x401000, 5, "library", "_tiny", "runtime"),
        LOCAL: Entry(0x408000, 4, "literal", LOCAL, "runtime"),
    }


def test_same_local_name_resolves_only_in_its_own_member(library):
    path, options = library
    second = "local:libcpmt:other.obj!_word"
    path.write_bytes(archive(local_object()) + record("other.obj/", local_object(b"_other", b"efgh")))
    options.update(sp1=hashlib.sha256(path.read_bytes()).hexdigest(), members=[MEMBER, "other.obj"])
    entries = local_entries()
    entries["_other"] = Entry(0x402000, 5, "library", "_other", "runtime")
    entries[second] = Entry(0x409000, 4, "literal", second, "runtime")
    index = {}
    libs = runtime.load_libraries([CATALOG], "sp1")
    assert runtime.add_runtime(libs, entries, index) == {
        "_tiny": "libcpmt:tiny.obj", "_other": "libcpmt:other.obj"}
    assert index[LOCAL][0].symbol.name == index[second][0].symbol.name == "_word"
    assert "_word" not in index
    data = {0x401000: b"!" + pack("<I", 0x408000), 0x408000: b"abcd",
            0x402000: b"!" + pack("<I", 0x409000), 0x409000: b"efgh"}
    image = SimpleNamespace(read=lambda address, size, **kw: data[address])
    assert all(row.matches for row in compare(entries, index, image))
    data[0x409000] = b"efgi"
    results = {row.entry.symbol: row for row in compare(entries, index, image)}
    assert results[LOCAL].matches and results["_tiny"].matches
    assert not results[second].matches and not results["_other"].matches


@pytest.mark.parametrize("change", [
    dict(storage=EXTERNAL), dict(section=0), dict(kind=0x20), dict(offset=1), dict(alias=True),
    dict(flags=CODE), dict(flags=COMDAT | INITIALIZED), dict(word=b"abc"), dict(extra_fixup=True),
    dict(fixup=REL32), dict(addend=1),
])
def test_local_literal_needs_one_complete_definition_and_direct_reference(library, change):
    lib = pin(library, local_object(**change))
    with pytest.raises(ValueError, match="local data reference|initialized data section"):
        runtime.add_runtime([lib], local_entries(), {})


def test_local_literal_needs_the_selected_member_and_a_distinct_catalog_key(library):
    lib = pin(library, local_object())
    entries = local_entries()
    for name in ("local:libcpmt:tiny.obj!_word", f"local:libcmt:{MEMBER}!_word", LOCAL + "2"):
        bad = {"_tiny": entries["_tiny"], name: replace(entries[LOCAL], symbol=name)}
        with pytest.raises(ValueError, match="missing runtime symbol"):
            runtime.add_runtime([lib], bad, {})
    for change in (dict(module="core"), dict(kind="reference")):
        with pytest.raises(ValueError, match="reserved for runtime literals"):
            runtime.add_runtime([lib], {**entries, LOCAL: replace(entries[LOCAL], **change)}, {})
    entries["_word"] = Entry(0x408000, 0, "reference", "_word", "runtime")
    with pytest.raises(ValueError, match="local data reference"):
        runtime.add_runtime([lib], entries, {})


def test_an_ordinary_object_cannot_use_an_archive_local_address():
    entries = local_entries()
    symbol, section = next(runtime.Object.parse(local_object()).definitions())
    original, = section.relocations
    image = SimpleNamespace(import_address=lambda name: None)
    ordinary = Definition(Path("libcpmt.lib/tiny.obj"), symbol, section)
    _, errors = relocate(ordinary, entries["_tiny"], entries, image)
    assert errors == ["+0x1 unresolved _word"]
    for change in (dict(name=LOCAL), dict(fallback=LOCAL)):
        fixup = replace(original, target=replace(original.target, **change))
        forged = replace(ordinary, section=replace(section, relocations=(fixup,)))
        with pytest.raises(ValueError, match="archive-local address"):
            relocate(forged, entries["_tiny"], entries, image)


def test_local_data_and_its_caller_survive_snapshot_verification(library, tmp_path):
    entries, index = local_entries(), {}
    runtime.add_runtime([pin(library, local_object())], entries, index)
    data = {0x401000: b"!" + pack("<I", 0x408000), 0x408000: b"abcd"}
    image = SimpleNamespace(read=lambda address, size, **kw: data[address])
    results = compare(entries, index, image)
    report = {
        "target": TARGET, "flags": dict.fromkeys(catalogs()[0]),
        "summary": {"passed": True}, "results": [row(result) for result in results],
    }
    path = tmp_path / "snapshot.json"
    path.write_text(export_records(report, ImportTable({}), "progress"))
    check_records(path, entries, index, {}, "progress")
    changed = {}
    runtime.add_runtime([pin(library, local_object(word=b"abce"))], entries, changed)
    with pytest.raises(ValueError, match="changed in runtime"):
        check_records(path, entries, changed, {}, "progress")


BLOCK = replace(PLAIN_ENTRY, kind="library_block")
ALIAS = Entry(0x402004, 0, "reference", "_second", "runtime")
BLOCK_PUBLIC = [PUBLIC, (b"_second", 4, 0, EXTERNAL)]
LABELS = {SYMBOL_NAME: 0, ALIAS.symbol: 4}


def pin_block(library, body, labels=LABELS):
    library[1].update(members=[], blocks={MEMBER: labels})
    return pin(library, body)


def block_entries():
    return {BLOCK.symbol: BLOCK, ALIAS.symbol: ALIAS}


def test_block_counts_a_whole_text_only_once(library):
    lib = pin_block(library, plain_object(BLOCK_PUBLIC))
    entries, index = block_entries(), {}
    assert lib.record()["blocks"] == {MEMBER: LABELS}
    assert runtime.add_runtime([lib], entries, index) == dict.fromkeys(LABELS, "libcpmt:tiny.obj")
    assert list(index) == [BLOCK.symbol]
    image = SimpleNamespace(read=lambda address, size, **kw: b"demo" + bytes(4))
    totals = summary(compare(entries, index, image))
    assert totals["matched_library_blocks"] == 1 and totals["library_block_bytes"] == 8
    assert totals["matched_libraries"] == totals["matched_functions"] == 0
    with pytest.raises(ValueError, match="one external function"):
        runtime.SingleFunction(lib, MEMBER)
    with pytest.raises(ValueError, match="unlisted runtime block"):
        library[1].update(members=[MEMBER], blocks={})
        runtime.add_runtime([pin(library, plain_object(BLOCK_PUBLIC))], entries, {})
    with pytest.raises(ValueError, match="pinned runtime block"):
        CodeBlock(SimpleNamespace(objects=lib.objects), MEMBER, entries)
    with pytest.raises(ValueError, match="pinned runtime block"):
        symbol, section = next(runtime.Object.parse(object_bytes()).definitions())
        relocate(Definition(Path(MEMBER), symbol, section), BLOCK, entries, None)


@pytest.mark.parametrize("labels", [
    {}, {"only": 0}, {"a": 0, "b": 0}, {"a": 1, "b": 4},
    {"a": 0, "b": True}, {"a": 0, "b": -1}, {"a": 0, "": 4},
])
def test_invalid_block_configuration(library, labels):
    with pytest.raises(ValueError, match="runtime block entry"):
        pin_block(library, plain_object(BLOCK_PUBLIC), labels)


@pytest.mark.parametrize("symbols", [
    [PUBLIC], BLOCK_PUBLIC + [(b"_third", 7, 0, EXTERNAL)],
    BLOCK_PUBLIC + [(b"$local", 6, 0x20, STATIC)],
    [PUBLIC, (b"_second", 3, 0, EXTERNAL)],
    [(b"_tiny", 0, 0, EXTERNAL), BLOCK_PUBLIC[1]],
])
def test_unreviewed_member_labels_are_rejected(library, symbols):
    lib = pin_block(library, plain_object(symbols))
    with pytest.raises(ValueError, match="declared .text block|private functions"):
        runtime.add_runtime([lib], block_entries(), {})


def test_block_owners_and_entry_offsets_are_required(library):
    lib = pin_block(library, plain_object(BLOCK_PUBLIC))
    entries = block_entries()
    for changed in (replace(BLOCK, size=7), replace(BLOCK, kind="library"),
                    replace(ALIAS, address=0x402005), replace(ALIAS, module="other"),
                    replace(ALIAS, kind="library", size=4)):
        with pytest.raises(ValueError, match="complete runtime|wrong address"):
            runtime.add_runtime([lib], {**entries, changed.symbol: changed}, {})
    with pytest.raises(ValueError, match="complete runtime"):
        runtime.add_runtime([lib], {BLOCK.symbol: BLOCK}, {})
    with pytest.raises(ValueError, match="multiple providers"):
        runtime.add_runtime([lib], entries, {ALIAS.symbol: []})
    with pytest.raises(ValueError, match="one code section"):
        runtime.add_runtime([pin_block(library, plain_object(BLOCK_PUBLIC, sections=2))], entries, {})


def block_table(word=1, back=2, flags=INITIALIZED, fixup=DIR32, index=3, offset=2, prefix=0):
    """The code reads table[2 + word]. The table also points back into the code."""
    start = FILE.size + 2 * SECTION.size
    rel = start + 16
    return b"".join([
        FILE.pack(0x14C, 2, 0, rel + 2 * RELOCATION.size, 4, 0, 0),
        SECTION.pack(b".text", 0, 0, 8, start, rel, 0, 1, 0, CODE),
        SECTION.pack(b".rdata", 0, 0, 8, start + 8, rel + RELOCATION.size, 0, 1, 0, flags),
        b"demo", pack("<i", word), b"data", pack("<i", back),
        RELOCATION.pack(4, index, fixup), RELOCATION.pack(4, 0, DIR32),
        SYMBOL.pack(b"_tiny", prefix, 1, 0x20, EXTERNAL, 0),
        SYMBOL.pack(b"_second", 4, 1, 0, EXTERNAL, 0),
        SYMBOL.pack(b"_word", 0, 2, 0, STATIC, 0),
        SYMBOL.pack(b"part", offset, 2, 0, STATIC, 0),
        pack("<I", 4),
    ])


def table_entries():
    return {**block_entries(), LOCAL: Entry(0x408000, 8, "literal", LOCAL, "runtime")}


def test_block_prefix_preserves_the_section_and_public_entry(library, tmp_path):
    catalog = tmp_path / "runtime.csv"
    catalog.write_text("address,size,kind,symbol\n"
                       "00402002,8,library_block+2,_tiny\n00402004,,reference,_second\n")
    entries = read_catalogs([catalog])
    entry = entries["_tiny"]
    assert (entry.start, entry.address, entry.size) == (0x402000, 0x402002, 8)
    labels = {"_tiny": 2, "_second": 4}
    library[1]["block_prefixes"] = {MEMBER: 2}
    symbols = [(b"_tiny", 2, 0x20, EXTERNAL), BLOCK_PUBLIC[1]]
    lib = pin_block(library, plain_object(symbols), labels)
    index = {}
    owners = runtime.add_runtime([lib], entries, index)
    data = {0x402000: b"demo" + bytes(4)}
    image = SimpleNamespace(read=lambda address, size, **kwargs: data[address])
    results = compare(entries, index, image)
    assert len(results) == 1 and results[0].matches
    assert summary(results)["library_block_bytes"] == 8
    assert summary(results)["function_bytes"] == 0
    data[0x402000] = b"Xemo" + bytes(4)
    assert compare(entries, index, image)[0].first_difference() == 0
    path = tmp_path / "application.map"
    path.write_text("0001:00000012 _tiny 00401012 f libcpmt:tiny.obj\n"
                    "0001:00000014 _second 00401014 libcpmt:tiny.obj\n")
    check_block_map(path, [lib], owners)
    with pytest.raises(ValueError, match="complete runtime"):
        runtime.add_runtime([lib], block_entries(), {})
    with pytest.raises(ValueError, match="declared .text block"):
        runtime.add_runtime([pin_block(library, plain_object(BLOCK_PUBLIC), labels)], entries, {})
    catalog.write_text(catalog.read_text() + "00401fff,2,library,_overlap\n")
    with pytest.raises(ValueError, match="overlap"):
        read_catalogs([catalog])


@pytest.mark.parametrize("prefix", ["", "0", "02", "-1", "8", "10"])
def test_block_prefix_syntax_and_size(tmp_path, prefix):
    path = tmp_path / "runtime.csv"
    path.write_text(f"address,size,kind,symbol\n00402002,8,library_block+{prefix},_tiny\n")
    with pytest.raises(ValueError, match="runtime block prefix"):
        read_catalogs([path])


@pytest.mark.parametrize("setting", [{MEMBER: 0}, {MEMBER: 1}, {MEMBER: True},
                                     {"other.obj": 2}, [MEMBER]])
def test_block_prefix_needs_explicit_matching_offsets(library, setting):
    library[1]["block_prefixes"] = setting
    with pytest.raises(ValueError, match="runtime block"):
        pin_block(library, plain_object(BLOCK_PUBLIC), {"_tiny": 2, "_second": 4})


def test_block_data_references_the_code_section_base_with_a_prefix(library):
    library[1]["block_prefixes"] = {MEMBER: 2}
    lib = pin_block(library, block_table(prefix=2), {"_tiny": 2, "_second": 4})
    entries, index = table_entries(), {}
    entries["_tiny"] = replace(BLOCK, address=0x402002, prefix=2)
    runtime.add_runtime([lib], entries, index)
    data = {0x402000: b"demo" + pack("<I", 0x408003), 0x408000: b"data" + pack("<I", 0x402004)}
    image = SimpleNamespace(read=lambda address, size, **kw: data[address])
    assert all(r.matches for r in compare(entries, index, image))


def test_block_relocates_both_sections_and_checks_their_digests(library, tmp_path):
    lib = pin_block(library, block_table())
    entries, index = table_entries(), {}
    runtime.add_runtime([lib], entries, index)
    data = {0x402000: b"demo" + pack("<I", 0x408003), 0x408000: b"data" + pack("<I", 0x402002)}
    image = SimpleNamespace(read=lambda address, size, **kw: data[address])
    results = compare(entries, index, image)
    assert len(results) == 2 and all(result.matches and result.relocations == 1 for result in results)
    report = {
        "target": TARGET, "flags": dict.fromkeys(catalogs()[0]),
        "summary": summary(results), "results": [row(result) for result in results],
    }
    path = tmp_path / "snapshot.json"
    path.write_text(export_records(report, ImportTable({}), "progress"))
    check_records(path, entries, index, {}, "progress")
    changed = {}
    runtime.add_runtime([pin_block(library, block_table(back=3))], entries, changed)
    with pytest.raises(ValueError, match="changed in runtime"):
        check_records(path, entries, changed, {}, "progress")
    data[0x408000] = b"Data" + data[0x408000][4:]
    assert not any(r.matches for r in compare(entries, index, image))


@pytest.mark.parametrize("change", [
    dict(word=-3), dict(word=6), dict(back=8), dict(offset=8), dict(offset=0),
    dict(flags=CODE), dict(flags=COMDAT | INITIALIZED), dict(flags=0),
    dict(fixup=REL32), dict(index=0),
])
def test_invalid_block_sections_or_targets_are_rejected(library, change):
    lib = pin_block(library, block_table(**change))
    with pytest.raises(ValueError, match="section|unique data"):
        runtime.add_runtime([lib], table_entries(), {})


def test_block_data_cannot_use_foreign_or_partial_records(library):
    lib = pin_block(library, block_table())
    with pytest.raises(ValueError, match="complete runtime literal"):
        runtime.add_runtime([lib], block_entries(), {})
    data = table_entries()
    with pytest.raises(ValueError, match="complete runtime literal"):
        runtime.add_runtime([lib], {**data, LOCAL: replace(data[LOCAL], size=7)}, {})
    with pytest.raises(ValueError, match="cross-section target"):
        runtime.add_runtime([lib], {**data, "part": replace(ALIAS, symbol="part")}, {})


def test_map_needs_every_block_entry_at_its_relative_offset(library, tmp_path):
    lib = pin_block(library, plain_object(BLOCK_PUBLIC))
    owners = runtime.add_runtime([lib], block_entries(), {})
    path = tmp_path / "application.map"
    first = " 0001:00000020 _tiny   00401020 f libcpmt:tiny.obj\n"
    second = " 0001:00000024 _second 00401024   libcpmt:tiny.obj\n"
    path.write_text(first + second)
    check_block_map(path, [lib], owners)
    with pytest.raises(ValueError, match="partial"):
        check_block_map(path, [lib], {BLOCK.symbol: owners[BLOCK.symbol]})
    for invalid in ("", second + second, second.replace("0001:", "0002:"),
                    second.replace("00000024", "00000023"), second.replace("00401024", "00401025"),
                    second.replace("tiny.obj", "other.obj")):
        path.write_text(first + invalid)
        with pytest.raises(ValueError, match="runtime block label"):
            check_block_map(path, [lib], owners)


def test_block_label_is_unique_in_either_archive_order(library):
    path, options = library
    tiny = archive(plain_object(BLOCK_PUBLIC))
    other = record("other.obj/", shared_object(b"_other", ALIAS.symbol.encode()))
    extra = Entry(0x403000, 3, "library", "_other", "runtime")
    options.update(members=["other.obj"], blocks={MEMBER: LABELS})
    for raw in (tiny + other, MAGIC + other + tiny[len(MAGIC):]):
        path.write_bytes(raw)
        options["sp1"] = hashlib.sha256(raw).hexdigest()
        lib, = runtime.load_libraries([CATALOG], "sp1")
        with pytest.raises(ValueError, match="multiple providers"):
            runtime.add_runtime([lib], {**block_entries(), "_other": extra}, {})


DISPATCH = {"symbol": "_table", "slots": 4}


def x87_object(storage=LABEL, offset=6, kind=DIR32, first=2, word=0, at=16, function=0):
    start = FILE.size + 2 * SECTION.size
    rel = start + 40
    return b"".join([
        FILE.pack(0x14C, 2, 0, rel + 4 * RELOCATION.size, 6, 0, 0),
        SECTION.pack(b".text", 0, 0, 8, start, 0, 0, 0, 0, CODE),
        SECTION.pack(b".data", 0, 0, 32, start + 8, rel, 0, 4, 0, INITIALIZED),
        b"abcdefgh", bytes(16), pack("<I", word), bytes(12),
        RELOCATION.pack(at, first, kind), RELOCATION.pack(20, 3, DIR32),
        RELOCATION.pack(24, 4, DIR32), RELOCATION.pack(28, 3, DIR32),
        SYMBOL.pack(b"_tiny", 2, 1, function, EXTERNAL, 0),
        SYMBOL.pack(b"_second", 4, 1, 0, EXTERNAL, 0),
        SYMBOL.pack(b"tiny", 2, 1, 0, LABEL, 0),
        SYMBOL.pack(b"later", offset, 1, 0, storage, 0),
        SYMBOL.pack(b"_away", 0, 0, 0, EXTERNAL, 0),
        SYMBOL.pack(b"_table", 0, 2, 0, EXTERNAL, 0),
        pack("<I", 4),
    ])


def pin_dispatch(library, config, **options):
    library[1].update(block_prefixes={MEMBER: 2}, dispatch_tables=config)
    return pin_block(library, x87_object(**options), {"_tiny": 2, "_second": 4})


def dispatch_entries():
    return {
        "_tiny": replace(BLOCK, address=BLOCK.address + 2, prefix=2),
        "_second": ALIAS,
        "_table": Entry(0x403000, 32, "literal", "_table", "runtime"),
        "_away": Entry(0x401000, 0, "reference", "_away", "runtime"),
    }


def test_x87_labels_and_complete_dispatch_data(library, tmp_path):
    config = {MEMBER: DISPATCH}
    lib = pin_dispatch(library, config)
    assert lib.record()["dispatch_tables"] == config
    entries, index = dispatch_entries(), {}
    owners = runtime.add_runtime([lib], entries, index)
    assert owners == dict.fromkeys(("_tiny", "_second", "_table"), "libcpmt:tiny.obj")
    data, = index["_table"]
    expected = bytes(16) + pack("<4I", 0x402002, 0x402006, 0x401000, 0x402006)
    assert relocate(data, entries["_table"], entries, None) == (expected, [])
    path = tmp_path / "check.map"
    path.write_text("0001:00000002 _tiny 00402002 libcpmt:tiny.obj\n"
                    "0001:00000004 _second 00402004 libcpmt:tiny.obj\n"
                    "0003:00000000 _table 00403000 libcpmt:tiny.obj\n")
    with pytest.raises(ValueError, match="linked image"):
        check_block_map(path, [lib], owners)
    with pytest.raises(ValueError, match="initial public function"):
        runtime.add_runtime([pin_dispatch(library, {})], entries, {})


@pytest.mark.parametrize("config", [
    [], {"unknown": DISPATCH}, {MEMBER: None}, {MEMBER: {"slots": 4}},
    {MEMBER: {**DISPATCH, "slots": 8}}, {MEMBER: {**DISPATCH, "slots": 4.0}},
    {MEMBER: {**DISPATCH, "symbol": ""}}, {MEMBER: {**DISPATCH, "extra": 1}},
])
def test_invalid_x87_configuration(library, config):
    with pytest.raises(ValueError, match="dispatch"):
        pin_dispatch(library, config)


@pytest.mark.parametrize("options", [
    {"storage": STATIC}, {"offset": 0}, {"offset": 8}, {"kind": REL32},
    {"first": 0}, {"first": 3}, {"first": 4}, {"at": 12}, {"word": 1}, {"function": 0x20},
])
def test_x87_requires_label_addresses_and_exact_pointers(library, options):
    lib = pin_dispatch(library, {MEMBER: DISPATCH}, **options)
    with pytest.raises(ValueError, match="dispatch|labels only"):
        runtime.add_runtime([lib], dispatch_entries(), {})


def test_public_alias_may_precede_the_entry_in_coff(library):
    library[1]["block_aliases"] = {"_second": "_tiny"}
    lib = pin_block(library, plain_object([(b"_second", 0, 0, EXTERNAL), PUBLIC]), {"_tiny": 0})
    assert lib.record()["block_aliases"] == {"_second": "_tiny"}
    index = {}
    entries = {BLOCK.symbol: BLOCK, ALIAS.symbol: replace(ALIAS, address=BLOCK.address)}
    assert runtime.add_runtime([lib], entries, index) == dict.fromkeys(LABELS, "libcpmt:tiny.obj")
    assert list(index) == ["_tiny"]
    with pytest.raises(ValueError, match="wrong address"):
        runtime.add_runtime([lib], block_entries(), {})


@pytest.mark.parametrize("aliases", [
    [], {"": "_tiny"}, {"_second": "_missing"}, {"_tiny": "_tiny"},
    {"_second": "_tiny", "_third": "_second"}, {"_second": []},
])
def test_aliases_must_be_separate_names_of_declared_labels(library, aliases):
    library[1]["block_aliases"] = aliases
    with pytest.raises(ValueError, match="aliases"):
        pin_block(library, plain_object(BLOCK_PUBLIC))


@pytest.mark.parametrize("offset, kind", [(0, 0x20), (1, 0)])
def test_aliases_must_be_untyped_and_at_the_same_offset(library, offset, kind):
    library[1]["block_aliases"] = {"_second": "_tiny"}
    body = plain_object([PUBLIC, (b"_second", offset, kind, EXTERNAL)])
    lib = pin_block(library, body, {"_tiny": 0})
    with pytest.raises(ValueError, match="aliases|declared"):
        runtime.add_runtime([lib], block_entries(), {})


HANDLER = {"symbol": "_local", "offset": 6, "records": 1}


def handler_object(index=2, flags=0x200, storage=STATIC, kind=DIR32, word=0, dest=2, offset=6):
    start = FILE.size + 2 * SECTION.size
    return b"".join([
        FILE.pack(0x14C, 2, 0, start + 12 + RELOCATION.size, 3, 0, 0),
        SECTION.pack(b".text", 0, 0, 8, start, start + 12, 0, 1, 0, CODE),
        SECTION.pack(b".sxdata", 0, 0, 4, start + 8, 0, 0, 0, 0, flags),
        pack("<I", word), b"data", pack("<I", index), RELOCATION.pack(0, dest, kind),
        SYMBOL.pack(b"_tiny", 0, 1, 0x20, EXTERNAL, 0),
        SYMBOL.pack(b"_second", 4, 1, 0, EXTERNAL, 0),
        SYMBOL.pack(b"_local", offset, 1, 0x20, storage, 0),
        pack("<I", 4),
    ])


def test_private_handler_is_verified_inside_one_code_block(library):
    with pytest.raises(ValueError, match="no private functions"):
        runtime.add_runtime([pin_block(library, handler_object())], block_entries(), {})
    library[1]["block_handlers"] = {MEMBER: HANDLER}
    lib = pin_block(library, handler_object())
    assert lib.record()["block_handlers"] == {MEMBER: HANDLER}
    entries, index = block_entries(), {}
    runtime.add_runtime([lib], entries, index)
    assert list(index) == ["_tiny"]
    assert relocate(index["_tiny"][0], BLOCK, entries, None) == (pack("<I", 0x402006) + b"data", [])


@pytest.mark.parametrize("config", [
    [], {"unknown": HANDLER}, {MEMBER: {}}, {MEMBER: {**HANDLER, "offset": 4}},
    {MEMBER: {**HANDLER, "symbol": "_tiny"}}, {MEMBER: {**HANDLER, "records": True}},
    {MEMBER: {**HANDLER, "offset": -1}}, {MEMBER: {**HANDLER, "records": 3}},
])
def test_private_handler_must_be_declared_once_in_a_selected_block(library, config):
    library[1]["block_handlers"] = config
    with pytest.raises(ValueError, match="handler"):
        pin_block(library, handler_object())


@pytest.mark.parametrize("change", [
    {"index": 1}, {"index": 6}, {"flags": 0x300200}, {"storage": LABEL},
    {"dest": 0}, {"offset": 7}, {"word": 1}, {"kind": REL32},
])
def test_private_handler_needs_the_coff_index_and_a_direct_pointer(library, change):
    library[1]["block_handlers"] = {MEMBER: HANDLER}
    lib = pin_block(library, handler_object(**change))
    with pytest.raises(ValueError, match="sxdata|handler|local code"):
        runtime.add_runtime([lib], block_entries(), {})
