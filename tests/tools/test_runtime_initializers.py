"""CRT table boundaries, code references and LINK ranges using synthetic inputs."""

from dataclasses import replace
import hashlib
from pathlib import Path

import pytest

import runtime
import runtime_initializers as init
from coff import CODE, COMDAT, DIR32, REL32, Object, Relocation, Section, Symbol
from compare import Entry, relocate
from runtime_blocks import check_block_map

MEMBER = "crt0init.obj"
OPTIONS = {"member": MEMBER, "initialize": "_start", "terminate": "_finish"}
OWNER = "libcmt:" + MEMBER
LABELS = ["___xc_a", "___xc_z", "___xi_a", "___xi_z",
          "___xp_a", "___xp_z", "___xt_a", "___xt_z"]
OFFSETS = [0, 12, 16, 24, 28, 40, 44, 48]


def endpoints():
    symbols, sections = {}, {}
    for number, label in enumerate(LABELS, 1):
        name = ".CRT$" + label.strip("_").replace("_", "").upper()
        sections[number] = Section(name, 0x40300040, bytes(4), ())
        symbols[number * 2] = Symbol(name, 0, number, False, external=False, static=True)
        symbols[number * 2 + 1] = Symbol(label, 0, number, False)
    return Object(symbols, sections)


def caller(symbol, labels):
    symbols = {0: Symbol(symbol, 0, 1, True)}
    refs = []
    for i, label in enumerate(labels):
        symbols[i + 1] = Symbol(label, 0, 0, False)
        refs.append(Relocation(i * 4, symbols[i + 1], DIR32))
    section = Section(".text", CODE | COMDAT, bytes(16), tuple(refs), 1)
    return Object(symbols, {1: section})


def records():
    entries = {k: Entry(0x408000 + offset, 4, "literal", k, "runtime")
               for k, offset in zip(LABELS, OFFSETS)}
    for key, address in [("_start", 0x401000), ("_finish", 0x401010)]:
        entries[key] = Entry(address, 16, "library", key, "runtime")
    return entries


def map_rows():
    positions = [f"0002:{value:08x}" for value in OFFSETS]
    sections = [f"{p} 00000004H {section.name} DATA\n"
                for p, section in zip(positions, endpoints().sections.values())]
    labels = [f"{p} {k} {0x502000 + n:08x} {OWNER}\n"
              for p, k, n in zip(positions, LABELS, OFFSETS)]
    return "".join(sections + ["Address Publics by Value Rva+Base Lib:Object\n"] + labels)


@pytest.fixture
def library(tmp_path, monkeypatch):
    contents = {
        MEMBER: endpoints(),
        "start.obj": caller("_start", LABELS[:4]),
        "finish.obj": caller("_finish", LABELS[4:]),
    }
    # Keep archive pinning and the member-selection path, substituting only
    # the decoded COFF inputs so each malformed symbol can be tested alone.
    path = tmp_path / "libcmt.lib"
    path.write_bytes(b"synthetic CRT")
    options = {"members": ["start.obj", "finish.obj"], "initializers": OPTIONS,
               "sp1": hashlib.sha256(path.read_bytes()).hexdigest()}
    monkeypatch.setattr(runtime, "archive_path", lambda _: path)
    monkeypatch.setattr(runtime, "CONFIG", {"link": {"runtime": {"libcmt": options}}})
    monkeypatch.setattr(runtime, "members", lambda _: iter((k, k.encode()) for k in contents))
    monkeypatch.setattr(Object, "parse", staticmethod(lambda raw: contents[raw.decode()]))
    return contents, options


def test_initializer_member_and_its_users(library, tmp_path):
    lib = runtime.Library("libcmt", "sp1")
    assert lib.record()["initializers"] == OPTIONS
    entries, index = records(), {}
    providers = runtime.add_runtime([lib], entries, index)
    for label in LABELS:
        assert providers[label] == OWNER
        d, = index[label]
        assert relocate(d, entries[label], entries, None) == (bytes(4), [])
    path = tmp_path / "test.map"
    path.write_text(map_rows())
    check_block_map(path, [lib], providers)
    with pytest.raises(ValueError, match="initializer label"):
        check_block_map(path, [lib], {**providers, LABELS[0]: "other.obj"})


@pytest.mark.parametrize("choice", [None, {}, {"member": MEMBER}, {**OPTIONS, "terminate": "_start"},
                                     {**OPTIONS, "member": "finish.obj"}])
def test_malformed_member_or_missing_configuration(library, choice):
    _, options = library
    options["initializers"] = choice
    with pytest.raises(ValueError, match="initializer member|repeated member"):
        runtime.Library("libcmt", "sp1")


def test_ordinary_data_only_member_is_not_accepted(library):
    _, options = library
    del options["initializers"]
    options["members"].append(MEMBER)
    with pytest.raises(ValueError, match="no registered runtime function"):
        runtime.add_runtime([runtime.Library("libcmt", "sp1")], records(), {})


@pytest.mark.parametrize("change", [
    "extra", "missing", "wrong", "code", "truncated", "value", "relocation",
    "alias", "offset", "local", "wrong_kind", "wrong_range", "misaligned",
])
def test_each_boundary_requires_a_complete_initialized_null_section(change):
    obj, entries = endpoints(), records()
    section, symbol = obj.sections[1], obj.symbols[3]
    if change == "extra":
        obj.sections[9] = replace(section, name=".text", flags=CODE)
    elif change == "missing":
        del obj.sections[1]
    elif change == "wrong":
        obj.sections[1] = replace(section, name=".CRT$XCU")
    elif change == "code":
        obj.sections[1] = replace(section, flags=CODE)
    elif change == "truncated":
        obj.sections[1] = replace(section, data=bytes(3))
    elif change == "value":
        obj.sections[1] = replace(section, data=b"test")
    elif change == "relocation":
        obj.sections[1] = replace(section, relocations=(Relocation(0, symbol, DIR32),))
    elif change == "alias":
        obj.symbols[20] = replace(symbol, name="alias")
    elif change == "offset":
        obj.symbols[3] = replace(symbol, offset=1)
    elif change == "local":
        obj.symbols[3] = replace(symbol, external=False, static=True)
    elif change == "wrong_kind":
        entries[LABELS[0]] = replace(entries[LABELS[0]], kind="reference")
    elif change == "wrong_range":
        entries[LABELS[2]] = replace(entries[LABELS[2]], address=0x408014)
    else:
        entries[LABELS[0]] = replace(entries[LABELS[0]], address=0x408001)
    with pytest.raises(ValueError, match="CRT initializer"):
        init.check_sections(obj, entries)


@pytest.mark.parametrize("change", ["missing", "repeat", "addend", "indirect", "wrong", "size"])
def test_both_callers_must_directly_use_all_four_labels(library, change):
    contents, _ = library
    obj = contents["start.obj"]
    code = obj.sections[1]
    rows = list(code.relocations)
    if change == "missing":
        rows.pop()
    elif change == "repeat":
        rows[-1] = replace(rows[-1], target=rows[0].target)
    elif change == "addend":
        code = replace(code, data=b"nonzero" + bytes(9))
    elif change == "indirect":
        rows[0] = replace(rows[0], kind=REL32)
    elif change == "wrong":
        rows[0] = replace(rows[0], target=Symbol("___xp_a", 0, 0, False))
    else:
        code = replace(code, data=code.data + b"x")
    obj.sections[1] = replace(code, relocations=tuple(rows))
    with pytest.raises(ValueError, match="CRT initializer"):
        runtime.add_runtime([runtime.Library("libcmt", "sp1")], records(), {})


@pytest.mark.parametrize("old,new", [
    ("00000004H", "00000008H"), (".CRT$XCA", ".CRT$XCU"), ("DATA", "CODE"),
    ("0002:00000000 ___xc_a", "0003:00000000 ___xc_a"), ("00502000", "00502004"),
    ("___xc_a", "___xc_z"), ("___xi_z", "_other"), (OWNER, "libcmt:other.obj"),
    ("Rva+Base Lib:Object", "Rva+Base Lib:Object\nStatic symbols"),
])
def test_both_maps_need_the_exact_data_labels(tmp_path, old, new):
    path = tmp_path / "broken.map"
    path.write_text(map_rows().replace(old, new, 1))
    with pytest.raises(ValueError, match="CRT initializer"):
        init.check_map(path, OWNER, dict.fromkeys(LABELS, OWNER))
