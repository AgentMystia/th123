"""Whole VC8 C++ initializer contributions and their original placements."""

from dataclasses import replace
from pathlib import Path
from struct import pack

import pytest

from coff import DIR32, REL32, Object, Relocation, Section, Symbol
from compare import Definition, Entry
from cpp_initializers import Initializers, contribution


def make_object(names, address, entries, group=".CRT$XCU", obj=None):
    if obj is None:
        obj = Object({}, {})
    symbols, sections, rels = obj.symbols, obj.sections, []
    number = len(sections) + 1
    symbols[len(symbols)] = Symbol(group, 0, number, False, external=False, static=True)
    for i, name in enumerate(names):
        label = f"_{name}$initializer$"
        target = f"??__E{name}@@YAXXZ"
        function = Symbol(target, 0, number + i + 1, True, external=False, static=True)
        symbols[len(symbols)] = Symbol(label, 4 * i, number, False, external=False, static=True)
        symbols[len(symbols)] = function
        sections[function.section] = Section(".text$yc", 0x60501020, b"abc", (), 2)
        rels.append(Relocation(i * 4, function, DIR32))
        entries[target] = Entry(0x401000 + 16 * len(entries), 3, "compiler", target, "game")
        if address:
            entries[label] = Entry(address + 4 * i, len(names) * 4, "literal", label, "initializers", 4 * i)
    sections[number] = Section(group, 0x40300040, bytes(len(names) * 4), tuple(rels))
    for rel in rels:
        symbols[len(symbols)] = Symbol(".text$yc", 0, rel.target.section, False, external=False, static=True)
    return obj


@pytest.fixture
def inputs(monkeypatch, tmp_path):
    entries = {s: Entry(addr, 4, "literal", s, "runtime") for s, addr in (
        ("___xc_a", 0x402000), ("___xc_z", 0x402014))}
    objects = {
        b"a.CRT$XCU": make_object(["One", "Two"], 0x402004, entries),
        b"b.CRT$XCU": make_object(["Three"], 0x402010, entries),
        b"c.CRT$XCU": make_object(["Pending"], None, entries),
    }
    monkeypatch.setattr(Object, "parse", staticmethod(objects.__getitem__))
    paths = [tmp_path / f"{name}.obj" for name in "abc"]
    for path, data in zip(paths, objects):
        path.write_bytes(data)
    return paths, entries


def test_input_order_and_renumbered_subset(inputs):
    (a, b, c), entries = inputs
    plan = Initializers.collect([b, c, a], entries)
    assert [s.original for s in plan.items] == [0x402010, None, 0x402004, 0x402008]
    copies = {a: Path("input002.obj"), c: Path("input001.obj")}
    items = plan.subset(copies).items
    assert [s.owner for s in items] == [copies[c], copies[a], copies[a]]
    assert [s.target for s in items] == [f"??__E{k}@@YAXXZ" for k in ("Pending", "One", "Two")]


def test_wrong_original_initializer(inputs):
    paths, entries = inputs
    original = {0x402004: "One", 0x402008: "Two", 0x402010: "Three"}

    class Image:
        def read(self, address, length):
            assert length == 4
            return pack("<I", entries[f"??__E{original[address]}@@YAXXZ"].address)

    assert len(Initializers.collect(paths, entries, Image()).items) == 4
    original[0x402008] = "One"
    with pytest.raises(ValueError, match="incorrect original"):
        Initializers.collect(paths, entries, Image())


@pytest.mark.parametrize("error", [
    "incomplete", "overlap", "outside", "misaligned", "duplicate", "ambiguous", "extra",
])
def test_invalid_source_placement(inputs, error):
    paths, entries = inputs
    if error == "incomplete":
        paths.pop(1)
    if error in ("overlap", "outside", "misaligned"):
        address = {"overlap": 0x402008, "outside": 0x402014, "misaligned": 0x40200d}[error]
        key = "_Three$initializer$"
        entries[key] = replace(entries[key], address=address)
    if error == "duplicate":
        paths.append(paths[0].with_name("other.obj"))
        paths[-1].write_bytes(paths[0].read_bytes())
    if error == "ambiguous":
        paths.append(paths[-1])
    if error == "extra":
        entries["_extra"] = Entry(0x40200c, 4, "literal", "_extra", "initializers")
    with pytest.raises(ValueError):
        Initializers.collect(paths, entries)


@pytest.mark.parametrize("error", [
    "section", "empty", "marker", "public", "offset", "storage", "alias", "addend", "flags",
    "select", "missing", "out of bounds", "relative", "foreign", "wrong target", "wrong code",
    "first", "second", "prefix", "size", "no function",
])
def test_reject_partial_or_ambiguous_contributions(error):
    entries = {}
    obj = make_object(["One", "Two"], 0x402004, entries)
    section = obj.sections[1]
    first, second = section.relocations
    if error == "section":
        obj.sections[4] = section
    if error == "empty":
        obj.sections[1] = replace(section, data=b"", relocations=())
    if error == "marker":
        del obj.symbols[0]
    if error == "public":
        obj.symbols[1] = replace(obj.symbols[1], external=True)
    if error == "offset":
        obj.symbols[3] = replace(obj.symbols[3], offset=3)
    if error == "storage":
        obj.symbols[3] = replace(obj.symbols[3], static=False)
    if error == "alias":
        obj.symbols[5] = first.target
    if error == "addend":
        obj.sections[1] = replace(section, data=bytes(7) + b"x")
    if error == "flags":
        obj.sections[1] = replace(section, flags=0xc0300040)
    if error == "select":
        obj.sections[1] = replace(section, selection=2)
    if error == "missing":
        obj.sections[1] = replace(section, relocations=(first,))
    if error == "out of bounds":
        obj.sections[1] = replace(section, relocations=(first, replace(second, offset=8)))
    if error == "relative":
        obj.sections[1] = replace(section, relocations=(replace(first, kind=REL32), second))
    if error == "foreign":
        obj.symbols[2] = replace(first.target, section=0)
        obj.sections[1] = replace(section, relocations=(replace(first, target=obj.symbols[2]), second))
    if error == "wrong target":
        obj.sections[1] = replace(section, relocations=(replace(first, target=second.target), second))
    if error == "wrong code":
        obj.sections[2] = replace(obj.sections[2], name=".text")
    if error == "first":
        del entries["_One$initializer$"]
    if error == "second":
        del entries["_Two$initializer$"]
    if error == "prefix":
        key = "_Two$initializer$"
        entries[key] = replace(entries[key], prefix=0)
    if error == "size":
        key = "_One$initializer$"
        entries[key] = replace(entries[key], size=4)
    if error == "no function":
        del entries[first.target.name]
    with pytest.raises(ValueError):
        contribution(Path("wrong.obj"), obj, entries)


def shared_copy(path):
    name = "_shared"
    return Definition(path, Symbol(name, 0, 1, True), Section(".text", 0x60501020, b"abc", (), 2))


def test_arrange_preserves_other_inputs_and_complete_sections(inputs):
    (a, b, pending), entries = inputs
    first = a.with_name("header.obj")
    other = a.with_name("other.obj")
    for path in (first, other):
        path.write_bytes(b"other")
    paths = [first, b, other, a, pending]
    plan = Initializers.collect(paths, entries)
    objects, ordered = plan.arrange(paths, {}, {})
    assert objects == [first, other, a, b, pending]
    assert [s.owner for s in ordered.items] == [a, a, b, pending]
    assert ordered.first == 0x402004
    assert ordered.subset({b: Path("input001.obj")}).first is None


def test_arrange_stops_before_a_competing_comdat(inputs):
    (a, b, pending), entries = inputs
    other = a.with_name("other.obj")
    other.write_bytes(b"other")
    paths = [b, other, a, pending]
    plan = Initializers.collect(paths, entries)
    selected = shared_copy(b)
    index = {"_shared": [selected, shared_copy(other)]}
    objects, _ = plan.arrange(paths, index, {"_shared": selected.source})
    assert objects == [a, b, other, pending]
    index["_shared"].append(shared_copy(a))
    with pytest.raises(ValueError, match="selected provider"):
        plan.arrange(paths, index, {"_shared": selected.source})


def test_arrange_leaves_unplaced_initializers_unchanged(inputs):
    (_, _, pending), entries = inputs
    unplaced = {k: e for k, e in entries.items() if not k.endswith("$initializer$")}
    plan = Initializers.collect([pending], unplaced)
    assert plan.arrange([pending], {}, {}) == ([pending], plan)


def test_staged_initializers_interleave_distinct_objects(monkeypatch, tmp_path):
    entries = {s: Entry(addr, 4, "literal", s, "runtime") for s, addr in (
        ("___xc_a", 0x402000), ("___xc_z", 0x40201c))}
    startup, sound, system = (tmp_path / f"{name}.obj" for name in ("startup", "sound", "system"))
    obj = make_object(["First"], 0x402004, entries)
    make_object(["Timer", "Lock"], 0x402014, entries, ".CRT$XCX", obj)
    make_object(["Device"], 0x40200c, entries, ".CRT$XCV", obj)
    objects = {
        b"a.CRT$XCU": obj,
        b"b.CRT$XCW": make_object(["Sound"], 0x402010, entries, ".CRT$XCW"),
        b"c.CRT$XCU": make_object(["System"], 0x402008, entries),
    }
    monkeypatch.setattr(Object, "parse", staticmethod(objects.__getitem__))
    for path, data in zip((startup, sound, system), objects):
        path.write_bytes(data)
    inputs = [sound, system, startup]
    plan = Initializers.collect(inputs, entries)
    ordered, linked = plan.arrange(inputs, {}, {})
    assert ordered == [startup, system, sound]
    assert [s.owner for s in linked.items] == [startup, system, startup, sound, startup, startup]
    assert [s.original for s in linked.items] == list(range(0x402004, 0x40201c, 4))
    subset = plan.subset({sound: Path("b.obj"), startup: Path("a.obj")})
    assert [s.owner.name for s in subset.items] == ["a.obj", "a.obj", "b.obj", "a.obj", "a.obj"]
    assert [s.original for s in plan.items] == [0x402008, 0x402004, 0x40200c, 0x402010, 0x402014, 0x402018]
    entries["_Sound$initializer$"] = replace(entries["_Sound$initializer$"], address=0x40200c)
    entries["_Device$initializer$"] = replace(entries["_Device$initializer$"], address=0x402010)
    with pytest.raises(ValueError, match="order across sections"):
        Initializers.collect(inputs, entries).arrange(inputs, {}, {})


@pytest.mark.parametrize("group", [".CRT$XCA", ".CRT$XCZ", ".CRT$XCY", ".CRT$XCU", ".CRT$XCV"])
def test_unknown_repeated_or_unplaced_initializer_stage(group):
    entries = {}
    obj = make_object(["First"], 0x402004, entries)
    make_object(["Other"], None if group == ".CRT$XCV" else 0x402008, entries, group, obj)
    with pytest.raises(ValueError):
        contribution(Path("wrong.obj"), obj, entries)

@pytest.mark.parametrize("change", ["orphan", "alias", "extra", "missing marker", "misplaced marker"])
def test_initializer_code_must_be_a_whole_private_section(change):
    entries = {}
    obj = make_object(["One"], 0x402004, entries)
    if change == "orphan":
        obj.sections[3] = obj.sections[2]
    if change == "alias":
        obj.symbols[4] = replace(obj.symbols[2], name="other")
    if change == "extra":
        obj.symbols[4] = replace(obj.symbols[2], name="other", offset=1)
    if change == "missing marker":
        del obj.symbols[3]
    if change == "misplaced marker":
        obj.symbols[3] = replace(obj.symbols[3], offset=1)
    with pytest.raises(ValueError, match="text"):
        contribution(Path("wrong.obj"), obj, entries)


@pytest.mark.parametrize("change", [None, "padding", "misaligned", "overlap", "gap"])
def test_original_initializer_alignment(inputs, change):
    paths, entries = inputs
    original = {0x402004: "One", 0x402008: "Two", 0x402010: "Three"}
    first = entries["??__EOne@@YAXXZ"]
    second = entries["??__ETwo@@YAXXZ"]
    delta = {"misaligned": 13, "overlap": 0, "gap": 32}.get(change, 16)
    entries[second.symbol] = replace(second, address=first.address + delta)
    gaps = []

    class Image:
        def read(self, address, length, *, code=False):
            if code:
                gaps.append((address, length))
                return (b"x" if change == "padding" else b"\xcc") * length
            return pack("<I", entries[f"??__E{original[address]}@@YAXXZ"].address)

    if change not in (None, "gap"):
        with pytest.raises(ValueError, match="constructor"):
            Initializers.collect(paths, entries, Image())
    else:
        Initializers.collect(paths, entries, Image())
        assert gaps == ([] if change == "gap" else [(first.address + 3, 13)])
