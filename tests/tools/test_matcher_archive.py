"""Exercise the matcher archive and competing C++ exception providers with synthetic inputs."""

import hashlib
from dataclasses import replace
from pathlib import Path
from struct import pack
from types import SimpleNamespace

import pytest

import matcher_archive
import runtime
from build import windows
from coff import CODE, COMDAT, FILE, SECTION, SELECT_ANY, SELECT_NODUPLICATES, SYMBOL, Section, Symbol
from compare import Definition, Entry, compare, select_definitions
from matcher_archive import matcher_archive as prepare


def record(name, data):
    header = f"{name:<16}{0:<12}{0:<6}{0:<6}{0:<8}{len(data):<10}`\n".encode()
    return header + data + (b"\n" if len(data) % 2 else b"")


def archive(rows):
    table = b""
    body = b""
    for name, data in rows:
        body += record(f"/{len(table)}", data)
        table += name.encode() + b"\0"
    return b"!<arch>\n" + record("//", table) + body


def crt_object():
    start = FILE.size + SECTION.size
    return b"".join([
        FILE.pack(0x14C, 1, 0, start + 3, 5, 0, 0),
        SECTION.pack(b".text", 0, 0, 3, start, 0, 0, 0, 0, CODE | COMDAT),
        b"abc",
        SYMBOL.pack(b".text", 0, 1, 0, 3, 1),
        pack("<IHHIhBBh", 3, 0, 0, 0, 0, SELECT_ANY, 0, 0),
        SYMBOL.pack(b"_body", 0, 1, 0x20, 2, 0),
        SYMBOL.pack(b"_weak", 0, 0, 0x20, 105, 1),
        pack("<II10x", 2, 3),
        pack("<I", 4),
    ])


def definition(path, name, selection=SELECT_NODUPLICATES):
    return Definition(path, Symbol(name, 0, 1, True),
                      Section(".text", CODE | COMDAT, b"abc", (), selection))


@pytest.fixture
def sample(tmp_path, monkeypatch):
    path = tmp_path / "tools/msvc8-sp1-libs/libcpmt.lib"
    path.parent.mkdir(parents=True)
    member = "build/tiny.obj"
    path.write_bytes(archive([(member, crt_object())]))
    settings = {"sp1": hashlib.sha256(path.read_bytes()).hexdigest(), "members": [member]}
    monkeypatch.setattr(runtime, "DEV", tmp_path)
    monkeypatch.setattr(runtime, "CONFIG", {"link": {"runtime": {"libcpmt": settings}}})
    library = runtime.Library("libcpmt", "sp1")
    objects = [tmp_path / "pattern/one.obj", tmp_path / "input/two.obj", tmp_path / "game/root.obj"]
    for p in objects:
        p.parent.mkdir()
        p.write_bytes(p.name.encode())
    entries = {"_one": Entry(0x401000, 3, "function", "_one", "pattern"),
               "_two": Entry(0x401010, 3, "function", "_two", "input"),
               "_weak": Entry(0x403000, 0, "reference", "_weak", "pattern")}
    index = {"_one": [definition(objects[0], "_one")],
             "_two": [definition(objects[1], "_two")],
             "_body": [definition(objects[0], "_body", SELECT_ANY)]}
    options = {"members": ["pattern/one.obj", "input/two.obj"],
               "references": {"libcpmt:tiny.obj": ["_weak"]}}
    return options, objects, entries, index, {}, [library]


MAP = """0001:00000000 _one   00401000 f matcher:one.obj
0001:00000010 _two   00401010 f matcher:two.obj
0001:00000030 _body  00401030 f i libcpmt:tiny.obj
0001:00000030 _weak  00401030 f i libcpmt:tiny.obj
"""


def test_matcher_checks_all_members_and_the_weak_runtime_target(tmp_path, monkeypatch, sample):
    plan = prepare(*sample)
    assert plan.inputs == tuple(sample[1][:2])
    assert plan.aliases == {"_weak": "_body"}
    output = tmp_path / "matcher.lib"

    def librarian(loader, linker, mode, *args, log):
        assert mode == "/LIB" and linker == "/link.exe"
        assert args[-3:] == ("/OUT:" + windows(output), *map(windows, plan.inputs))
        output.write_bytes(archive([(windows(p), p.read_bytes()) for p in reversed(plan.inputs)]))

    monkeypatch.setattr(matcher_archive, "run", librarian)
    assert plan.build(tmp_path, Path("/link.exe")) == output
    path = tmp_path / "application.map"
    path.write_text(MAP)
    plan.check_map(path)
    assert sample[2]["_weak"].kind == "reference"
    assert [d.path for d in sample[3]["_body"]] == [plan.inputs[0]]


def test_direct_runtime_reference_is_checked_without_adding_a_record(tmp_path, sample):
    options, _, entries, index, _, _ = sample
    options["references"]["libcpmt:tiny.obj"] = ["_body"]
    entries["_body"] = replace(entries.pop("_weak"), symbol="_body")
    original = index["_body"].copy()
    plan = prepare(*sample)
    path = tmp_path / "application.map"
    path.write_text("".join(line for line in MAP.splitlines(keepends=True) if "_weak" not in line))
    plan.check_map(path)
    assert plan.aliases == {}
    assert plan.providers["_body"] == "libcpmt:tiny.obj"
    assert entries["_body"].kind == "reference" and index["_body"] == original


@pytest.mark.parametrize("change", ["different", "duplicate", "missing", "unlisted"])
def test_must_read_back_the_complete_original_objects(tmp_path, monkeypatch, sample, change):
    plan = prepare(*sample)
    rows = [(windows(p), p.read_bytes()) for p in plan.inputs]
    if change == "different":
        rows[1] = (rows[1][0], rows[1][1] + b"x")
    if change == "duplicate":
        rows.append(rows[0])
    if change == "missing":
        rows.pop()
    if change == "unlisted":
        rows.append(("wrong.obj", b"X"))

    def build(*args, log):
        (tmp_path / "matcher.lib").write_bytes(archive(rows))

    monkeypatch.setattr(matcher_archive, "run", build)
    with pytest.raises(ValueError, match="member"):
        plan.build(tmp_path, Path("/link.exe"))


@pytest.mark.parametrize("change", [
    ("matcher:one.obj", "one.obj"),
    ("matcher:one.obj", "matcher:other.obj"),
    ("_one", "_more"),
    ("_two", "_one"),
    ("_weak", "_notweak"),
    ("_body", "_notbody"),
    ("_body  00401030 f i libcpmt:tiny.obj", "_body  00401030 f i matcher:one.obj"),
    ("0001:00000030 _weak  00401030", "0001:00000040 _weak  00401040"),
    ("0001:00000000", "0002:00000000"),
    ("00401030 f i", "00401031 f i"),
    ("00401030 f i", "00401030"),
    ("libcpmt:tiny.obj", "libcpmt:bad.obj"),
])
def test_real_map_must_show_the_expected_code_from_each_provider(tmp_path, sample, change):
    path = tmp_path / "application.map"
    path.write_text(MAP.replace(*change))
    with pytest.raises(ValueError):
        prepare(*sample).check_map(path)


@pytest.mark.parametrize("case", [
    "unknown", "unknown_member", "duplicate", "selected", "no_root", "root_size", "missing",
    "not_reference", "duplicate_reference", "unknown_reference", "unknown_owner", "unpinned",
    "no_overlap", "other_user", "no_comdat", "bad_selection", "alias_conflict",
])
def test_refuse_unreviewed_archive_inputs_or_a_competing_unverified_provider(sample, case):
    options, objects, entries, index, owners, libraries = sample
    if case == "unknown":
        options["extra"] = 1
    elif case == "unknown_member":
        options["members"].append("unknown.obj")
    elif case == "duplicate":
        options["members"].append("pattern/one.obj")
    elif case == "selected":
        owners["_other"] = "input/two.obj"
    elif case == "no_root":
        del index["_one"]
    elif case == "root_size":
        entries["_one"] = replace(entries["_one"], size=7)
    elif case == "missing":
        options["references"] = {}
    elif case == "not_reference":
        entries["_weak"] = replace(entries["_weak"], kind="library")
    elif case == "duplicate_reference":
        options["references"]["libcpmt:tiny.obj"].append("_weak")
    elif case == "unknown_reference":
        options["references"]["libcpmt:tiny.obj"] = ["_absent"]
    elif case == "unknown_owner":
        options["references"] = {"libcpmt:other.obj": ["_weak"]}
    elif case == "unpinned":
        libraries[0] = SimpleNamespace(path=libraries[0].path, objects=libraries[0].objects)
    elif case == "no_overlap":
        del index["_body"]
    elif case == "other_user":
        index["_body"].append(definition(objects[-1], "_body", SELECT_ANY))
    elif case == "no_comdat":
        d = index["_body"][0]
        index["_body"][0] = replace(d, section=replace(d.section, flags=CODE))
    elif case == "bad_selection":
        index["_body"] = [definition(objects[0], "_body")]
    elif case == "alias_conflict":
        index["_weak"] = [definition(objects[0], "_weak")]
    with pytest.raises(ValueError):
        prepare(*sample)


@pytest.fixture
def registered(sample):
    options, _, entries, index, _, _ = sample
    entries["_body"] = Entry(0x403000, 3, "library", "_body", "runtime")
    runtime.CONFIG["link"].update(matcher=options, application={"only": ["_body"]})
    # The compiler emitted a different inline body in the source archive.
    source, = index["_body"]
    index["_body"] = [replace(source, section=replace(source.section, data=b"xyz"))]
    return sample


@pytest.mark.parametrize("alias", [True, False])
def test_registered_runtime_body_keeps_the_competing_matcher_objects(registered, alias):
    options, objects, entries, index, _, libraries = registered
    if not alias:
        options["references"]["libcpmt:tiny.obj"] = ["_body"]
        del entries["_weak"]
    index["_body"].append(definition(objects[1], "_body", SELECT_ANY))
    sources = index["_body"].copy()
    assert runtime.add_runtime(libraries, entries, index) == {"_body": "libcpmt:tiny.obj"}
    assert index["_body"][1:] == sources
    plan = prepare(*registered)
    assert plan.aliases == ({"_weak": "_body"} if alias else {})
    image = SimpleNamespace(read=lambda address, size, code: b"abc")
    results = compare(entries, index, image)
    assert all(r.matches for r in results)
    body = next(r for r in results if r.entry.symbol == "_body")
    assert body.sources == ("libcpmt.lib/tiny.obj",)
    assert body.discarded == ("pattern/one.obj", "input/two.obj")
    # A second call must not turn the existing selection into a competing source.
    with pytest.raises(ValueError, match="multiple providers"):
        runtime.add_runtime(libraries, entries, index)


@pytest.mark.parametrize("change", [
    "address", "size", "kind", "module", "alias_body", "another_user",
    "duplicate_user", "no_matcher", "not_application_only", "unlisted",
])
def test_competing_matcher_records_require_complete_application_evidence(registered, change):
    options, objects, entries, index, _, libraries = registered
    if change == "address":
        entries["_weak"] = replace(entries["_weak"], address=0x404000)
    elif change == "size":
        entries["_body"] = replace(entries["_body"], size=2)
    elif change == "kind":
        entries["_body"] = replace(entries["_body"], kind="function")
    elif change == "module":
        entries["_body"] = replace(entries["_body"], module="pattern")
        with pytest.raises(ValueError):
            prepare(*registered)
        return
    elif change == "alias_body":
        index["_weak"] = index["_body"].copy()
    elif change == "another_user":
        index["_body"].append(definition(objects[2], "_body", SELECT_ANY))
    elif change == "duplicate_user":
        index["_body"].append(index["_body"][0])
    elif change == "no_matcher":
        del runtime.CONFIG["link"]["matcher"]
    elif change == "not_application_only":
        runtime.CONFIG["link"]["application"]["only"] = []
    elif change == "unlisted":
        options["references"]["libcpmt:tiny.obj"] = ["_other"]
    original = index.copy()
    with pytest.raises(ValueError):
        runtime.add_runtime(libraries, entries, index)
    assert index == original


def test_matcher_selection_cannot_change_after_indexing(registered):
    _, objects, entries, index, _, libraries = registered
    runtime.add_runtime(libraries, entries, index)
    body = entries["_body"]
    defs = index["_body"]
    with pytest.raises(ValueError, match="conflicting matcher"):
        select_definitions(body, defs, {"_body": "pattern/one.obj"})
    defs.append(definition(objects[1], "_body", SELECT_ANY))
    with pytest.raises(ValueError, match="conflicting matcher"):
        select_definitions(body, defs, {})
    defs.pop()
    defs[0] = replace(defs[0], path=objects[0])
    with pytest.raises(ValueError, match="changed matcher provider"):
        prepare(*registered)
