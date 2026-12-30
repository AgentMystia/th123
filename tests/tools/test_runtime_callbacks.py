"""Prove the source members and the contents of both linked CRT arrays."""

from dataclasses import replace
import hashlib
from pathlib import Path
from struct import pack, pack_into

import pytest

from coff import CODE, COMDAT, DIR32, REL32, Object, Relocation, Section, Symbol
from compare import Definition, Entry, relocate
from cpp_initializers import Initializer, InitializerCode, Initializers
from runtime_callbacks import CONSOLE, WINDOWS, Callbacks, pointer
from runtime_dispatch import check_link as check_dispatch
from runtime_labels import LinkedBlock, check_link as check_labels
from runtime_image_fixture import empty_image

GROUPS = {
    "XIC": ["_start", "_open", "_math", "_locale", "_cpu"],
    "XIY": ["_install"], "XPX": ["_finish"], "XPXA": ["_close"],
}
TARGETS = [s for group in GROUPS.values() for s in group]
MEMBERS = {s: s[1:] + ".obj" for s in TARGETS}
MEMBERS["_open"] = MEMBERS["_close"] = "stream.obj"
OWNER = {s: "libcmt:" + obj for s, obj in MEMBERS.items()}
POINTS = {"___xi_a": 0x40, "___xi_z": 0x5c, "___xp_a": 0x60, "___xp_z": 0x6c}


def add_pointer(obj, group, function):
    number = len(obj.sections) + 1
    name = ".CRT$" + group
    label = "_pinit" if group.startswith("XI") else "_pterm"
    obj.symbols[number * 3] = Symbol(name, 0, number, False, external=False, static=True)
    obj.symbols[number * 3 + 1] = Symbol(label, 0, number, False, external=False, static=True)
    obj.sections[number] = Section(name, 0x40300040, bytes(4), (Relocation(0, function, DIR32),))


def startup():
    obj = Object({0: Symbol("___app_type", 0, 1, False), 1: Symbol("_install", 0, 0, True)},
                 {1: Section(".data", 0xc0300040, bytes(4), ())})
    add_pointer(obj, "XIY", obj.symbols[1])
    return obj


@pytest.fixture
def callbacks(monkeypatch):
    objects = {CONSOLE: startup(), WINDOWS: startup()}
    selected = {}
    records = {s: Entry(0x402000 + n, 4, "literal", s, "runtime") for s, n in POINTS.items()}
    offsets = [0x44, 0x48, 0x4c, 0x50, 0x54, 0x58, 0x64, 0x68]
    for i, target in enumerate(TARGETS):
        name = MEMBERS[target]
        obj = objects.setdefault(name, Object({}, {}))
        number = len(obj.sections) + 1
        function = Symbol(target, 0, number, True)
        obj.symbols[number * 3] = function
        code = Section(".text", CODE | COMDAT, b"abc", (), 1)
        obj.sections[number] = code
        selected[target] = [Definition(Path("libcmt.lib") / name, function, code)]
        records[target] = Entry(0x401000 + i * 16, 3, "library", target, "runtime")
        group = next(g for g, keys in GROUPS.items() if target in keys)
        if group != "XIY":
            add_pointer(obj, group, function)
            label = "_pinit" if group.startswith("XI") else "_pterm"
            key = f"local:libcmt:{name}!{label}"
            records[key] = Entry(0x402000 + offsets[i], 4, "literal", key, "runtime")
    monkeypatch.setattr(Object, "parse", staticmethod(lambda data: objects[data.decode()]))
    plan = Callbacks(GROUPS, iter([(CONSOLE, CONSOLE.encode())]))
    return plan, objects, selected, records


def test_private_callbacks_cover_seven_complete_contributions(callbacks):
    plan, objects, selected, records = callbacks
    raw = {k: k.encode() for k in objects if k != CONSOLE}
    assert plan.record() == {"console": {CONSOLE: hashlib.sha256(CONSOLE.encode()).hexdigest()},
                              "groups": GROUPS}
    definitions = plan.definitions(raw, selected, records)
    assert len(definitions) == 7
    for key, definition in definitions.items():
        target = definition.section.relocations[0].target.name
        assert definition.path.name == MEMBERS[target]
        assert relocate(definition, records[key], records, None) == (pack("<I", records[target].address), [])


@pytest.mark.parametrize("group", [None, {}, {**GROUPS, "XPXA": []}, {**GROUPS, "XIY": ["_open"]}])
def test_invalid_selection(group):
    with pytest.raises(ValueError, match="groups"):
        Callbacks(group, iter(()))


@pytest.mark.parametrize("members", [[], ["crt0.obj"], [CONSOLE, CONSOLE]])
def test_console_contribution_must_come_from_the_pinned_member(members):
    with pytest.raises(ValueError, match="console startup"):
        Callbacks(GROUPS, ((name, b"data") for name in members))


@pytest.mark.parametrize("change", [
    "marker", "extra", "public", "pointer", "count", "rel32", "offset", "addend", "wrong label",
])
def test_invalid_callback_contribution(change):
    obj = startup()
    data = obj.sections[2]
    rel, = data.relocations
    if change == "marker":
        del obj.symbols[6]
    if change == "extra":
        obj.symbols[11] = replace(obj.symbols[7], name="_other")
    if change == "public":
        obj.symbols[7] = replace(obj.symbols[7], external=True, static=False)
    if change == "pointer":
        rel = replace(rel, target=replace(rel.target, fallback="_other"))
    if change == "rel32":
        rel = replace(rel, kind=REL32)
    if change == "offset":
        rel = replace(rel, offset=1)
    if change == "addend":
        data = replace(data, data=pack("<I", 1))
    if change == "wrong label":
        obj.symbols[7] = replace(obj.symbols[7], name="_pterm")
    obj.sections[2] = replace(data, relocations=(rel, rel) if change == "count" else (rel,))
    with pytest.raises(ValueError):
        pointer(obj, "XIY", "_install")


@pytest.mark.parametrize("change", [
    "duplicate", "prefix", "foreign code", "startup", "wrong address", "missing", "range",
])
def test_invalid_callback_provider_or_range(callbacks, change):
    plan, objects, selected, records = callbacks
    key = "local:libcmt:stream.obj!_pinit"
    if change == "duplicate":
        selected["_open"] *= 2
    if change == "prefix":
        records["_open"] = replace(records["_open"], prefix=1)
    if change == "foreign code":
        obj = objects["stream.obj"]
        obj.sections[1] = replace(obj.sections[1], data=b"xyz")
    if change == "startup":
        del objects[WINDOWS].symbols[0]
    if change == "wrong address":
        records[key] = replace(records[key], address=0x40204c)
    if change == "missing":
        del records[key]
    if change == "range":
        records["___xp_z"] = replace(records["___xp_z"], address=0x402070)
    with pytest.raises(ValueError):
        plan.definitions({k: k.encode() for k in objects}, selected, records)


def link_fixture(tmp_path, dll=False):
    base = 0x10000000 if dll else 0x400000
    owner = "libcmt:crt0.obj" if dll else "libcmt:wincrt0.obj"
    providers = OWNER.copy()
    if not dll:
        providers["_WinMainCRTStartup"] = owner
    image = tmp_path / ("unit.dll" if dll else "unit.exe")
    path = image.with_suffix(".map")
    data = empty_image(base, dll)
    addresses = {s: base + 0x1000 + i * 16 for i, s in enumerate(TARGETS)}
    lines = [f" Preferred load address is {base:08x}"]
    for group, start in zip(GROUPS, [0x44, 0x58, 0x64, 0x68]):
        pointers = [addresses[k] for k in GROUPS[group]]
        if dll:
            pointers.reverse()
        pack_into(f"<{len(pointers)}I", data, 0x400 + start, *pointers)
        lines.append(f"0002:{start:08x} {len(pointers) * 4:08x}H .CRT${group} DATA")
    lines.append("Address Publics by Value Rva+Base Lib:Object")
    for key, address in addresses.items():
        lines.append(f"0001:{address-base-4096:08x} {key} {address:08x} f {OWNER[key]}")
    lines.append(f"0003:00000010 ___app_type {base+0x3010:08x} {owner}")
    path.write_text("\n".join(lines) + "\n")
    image.write_bytes(data)
    return path, image, providers, {k: base + 0x2000 + n for k, n in POINTS.items()}


@pytest.mark.parametrize("dll", [True, False])
def test_linked_callbacks_use_the_correct_startup_variant(callbacks, tmp_path, dll):
    plan = callbacks[0]
    plan.check_link(*link_fixture(tmp_path, dll))


@pytest.mark.parametrize("change", [
    ("wincrt0.obj", "crt0.obj"), ("00000014H", "00000010H"), ("0002:00000058", "0002:0000005c"),
    ("00401020", "00401021"), ("libcmt:cpu.obj", "other.obj"), ("_install", "_other"),
    ("Preferred load address is 00400000", "Preferred load address is 00500000"),
])
def test_map_requires_all_correct_owners_and_addresses(callbacks, tmp_path, change):
    path, image, providers, ranges = link_fixture(tmp_path)
    path.write_text(path.read_text().replace(*change))
    with pytest.raises(ValueError):
        callbacks[0].check_link(path, image, providers, ranges)


@pytest.mark.parametrize("position", [0, 0x444, 0x458, 0x464, 0x468, 0x178 + 40 + 39])
def test_pe_has_to_contain_every_pointer_in_read_only_data(callbacks, tmp_path, position):
    path, image, providers, ranges = link_fixture(tmp_path)
    data = bytearray(image.read_bytes())
    data[position] ^= 0x80
    image.write_bytes(data)
    with pytest.raises(ValueError):
        callbacks[0].check_link(path, image, providers, ranges)


def linked_cpp_initializers(tmp_path, dll):
    path, image, providers, ranges = link_fixture(tmp_path, dll)
    base = ranges["___xi_a"] - 0x2040
    ranges.update({"___xc_a": base + 0x2030, "___xc_z": base + 0x203c})
    text = path.read_text().replace("Address Publics", "0002:00000034 00000008H .CRT$XCU DATA\nAddress Publics")
    text = "0001:00000100 00000013H .text$yc CODE\n" + text
    targets = ["??__EOne@@YAXXZ", "??__ETwo@@YAXXZ"]
    owner = "input002.obj" if dll else "table.obj"
    text += "Static symbols\n"
    data = bytearray(image.read_bytes())
    data[0x303:0x310] = b"\xcc" * 13
    items = []
    for i, name in enumerate(targets):
        offset = 0x100 + 16 * i
        address = base + 0x1000 + offset
        text += f"0001:{offset:08x} {name} {address:08x} f {owner}\n"
        pack_into("<I", data, 0x434 + 4 * i, address)
        code = InitializerCode(i + 2, 3, 0x401100 + 16 * i)
        items.append(Initializer(Path(owner), f"_item{i}$initializer$", name, None, code))
    image.write_bytes(data)
    path.write_text(text)
    return path, image, providers, ranges, Initializers(tuple(items))


@pytest.mark.parametrize("dll", [True, False])
def test_local_cpp_initializer_order(callbacks, tmp_path, dll):
    callbacks[0].check_link(*linked_cpp_initializers(tmp_path, dll))


@pytest.mark.parametrize("dll", [True, False])
@pytest.mark.parametrize("error", [None, "order", "reverse", "gap", "overlap", "size", "duplicate", "unknown", "missing"])
def test_staged_cpp_table(callbacks, tmp_path, dll, error):
    path, image, providers, ranges, plan = linked_cpp_initializers(tmp_path, dll)
    first, second = plan.items
    plan = Initializers((first, replace(second, group=".CRT$XCX")))
    rows = ["0002:00000034 00000004H .CRT$XCU DATA", "0002:00000038 00000004H .CRT$XCX DATA"]
    if error == "order":
        rows.reverse()
    if error == "reverse":
        rows[0] = rows[0].replace("34 ", "38 ")
        rows[1] = rows[1].replace("38 ", "34 ")
    if error in ("gap", "overlap"):
        rows[1] = rows[1].replace("38 ", "3c " if error == "gap" else "34 ")
    if error == "size":
        rows[1] = rows[1].replace("04H", "08H")
    if error == "duplicate":
        rows.append(rows[-1])
    if error == "unknown":
        rows.append("0002:0000003c 00000004H .CRT$XCY DATA")
    if error == "missing":
        rows.pop()
    path.write_text(path.read_text().replace("0002:00000034 00000008H .CRT$XCU DATA", "\n".join(rows)))
    if error is None:
        callbacks[0].check_link(path, image, providers, ranges, plan)
    else:
        with pytest.raises(ValueError):
            callbacks[0].check_link(path, image, providers, ranges, plan)


def test_contiguous_cpp_table_prefix(callbacks, tmp_path, capsys):
    path, image, providers, ranges, plan = linked_cpp_initializers(tmp_path, False)
    first = ranges["___xc_a"] + 4
    items = tuple(replace(s, original=first + 4 * i) for i, s in enumerate(plan.items))
    callbacks[0].check_link(path, image, providers, ranges, Initializers(items, first))
    assert "2 C++ initializer pointers verified at original relative offsets" in capsys.readouterr().out
    with pytest.raises(ValueError, match="interrupted"):
        wrong = tuple(replace(s, original=v.original) for s, v in zip(items, items[::-1]))
        callbacks[0].check_link(path, image, providers, ranges, Initializers(wrong, first))


@pytest.mark.parametrize("error", [
    "order", "other", "end", "start", "length", "offset", "duplicate", "public", "name", "owner",
    "code", "missing", "extra", "segment", "address",
])
def test_wrong_cpp_pointer_or_map_location(callbacks, tmp_path, error):
    path, image, providers, ranges, plan = linked_cpp_initializers(tmp_path, False)
    text = path.read_text()
    if error == "order":
        data = bytearray(image.read_bytes())
        data[0x434:0x43c] = data[0x438:0x43c] + data[0x434:0x438]
        image.write_bytes(data)
    if error == "other":
        data = bytearray(image.read_bytes())
        data[0x438] ^= 0x01
        image.write_bytes(data)
    if error == "end":
        ranges["___xc_z"] += 4
    if error == "start":
        ranges["___xc_a"] -= 4
    if error == "length":
        text = text.replace("00000008H .CRT$XCU", "00000004H .CRT$XCU")
    if error == "offset":
        text = text.replace("0002:00000034", "0002:00000030")
    if error == "duplicate":
        text += text.splitlines()[-1] + "\n"
    if error == "public":
        text = text.replace("Static symbols", "")
    if error == "name":
        text = text.replace("??__EOne", "??__EOther")
    if error == "owner":
        text = text.replace("table.obj", "other.obj")
    if error == "code":
        text = text.replace(" f table.obj", " table.obj")
    if error == "missing":
        text = text.replace(".CRT$XCU", ".rdata")
    if error == "extra":
        text = text.replace("Address Publics", "0002:00000034 00000008H .CRT$XCU DATA\nAddress Publics")
    if error == "segment":
        text = text.replace("0001:00000110", "0002:00000110")
    if error == "address":
        text = text.replace("00401110", "00401100")
    path.write_text(text)
    with pytest.raises(ValueError):
        callbacks[0].check_link(path, image, providers, ranges, plan)


def dispatch_fixture(tmp_path, dll=False):
    path, image, _, _ = link_fixture(tmp_path, dll)
    base = 0x10000000 if dll else 0x400000
    owners = {"_first": "crt:math.obj", "_other": "crt:other.obj", "_table": "crt:math.obj"}
    with path.open("a") as output:
        for name, section, offset in [("_table", 3, 48), ("_first", 1, 130), ("_other", 1, 160)]:
            address = base + section * 4096 + offset
            output.write(f"000{section}:{offset:08x} {name} {address:08x} {owners[name]}\n")
    data = bytearray(image.read_bytes())
    pack_into("<4I", data, 0x640, base + 0x1082, base + 0x1086, base + 0x10a0, base + 0x1086)
    image.write_bytes(data)
    return path, image, owners, {"_table": (("_first", 0), ("_first", 4), ("_other", 0), ("_first", 4))}


@pytest.mark.parametrize("dll", [True, False])
def test_linked_dispatch_slots_use_the_preferred_addresses(tmp_path, dll):
    args = dispatch_fixture(tmp_path, dll)
    check_dispatch(*args)
    image = args[1]
    data = bytearray(image.read_bytes())
    data[0x64c] ^= 1
    image.write_bytes(data)
    with pytest.raises(ValueError, match="dispatch pointers"):
        check_dispatch(*args)


@pytest.mark.parametrize("before, after", [
    ("0003:00000030", "0002:00000030"), ("00000082", "00000083"), ("_table", "_missing"),
    ("004010a0", "004010a1"), ("crt:other.obj", "crt:math.obj"),
    ("_first 00401082", "_first 00401082 f"), ("0001:00000082", "Static symbols\n0001:00000082"),
])
def test_linked_dispatch_requires_public_labels_and_providers(tmp_path, before, after):
    args = dispatch_fixture(tmp_path)
    path = args[0]
    path.write_text(path.read_text().replace(before, after))
    with pytest.raises(ValueError):
        check_dispatch(*args)


def code_labels(tmp_path, dll, fixed=False):
    path, image, _, _ = link_fixture(tmp_path, dll)
    base = (0x10000000 if dll else 0x400000) + 0x1080
    entry = Symbol("_entry", 0, 1, True)
    alias = Symbol("_alias", 0, 1, False)
    local = Symbol("_local", 6, 1, True, static=True, external=False)
    code = Section(".text", CODE, bytes(4) + b"body", () if fixed else (Relocation(0, local, DIR32),))
    symbols = {0: alias, 1: entry}
    if not fixed:
        symbols[2] = local
    block = LinkedBlock.collect("lib:unit.obj", Object(symbols, {1: code}))
    with path.open("a") as output:
        output.write(f"0001:00000080 _entry {base:08x} f lib:unit.obj\n")
        output.write(f"0001:00000080 _alias {base:08x} lib:unit.obj\n")
        if not fixed:
            output.write(f"Static symbols\n0001:00000086 _local {base+6:08x} f lib:unit.obj\n")
    data = bytearray(image.read_bytes())
    data[0x280:0x288] = code.data
    if not fixed:
        pack_into("<I", data, 0x280, base + 6)
    image.write_bytes(data)
    return path, image, [block]


@pytest.mark.parametrize("dll", [True, False])
@pytest.mark.parametrize("fixed", [True, False])
def test_image_confirms_local_pointers_and_alias_bodies(tmp_path, dll, fixed):
    path, image, blocks = code_labels(tmp_path, dll, fixed)
    check_labels(path, image, blocks)
    data = bytearray(image.read_bytes())
    data[0x280] ^= 1
    image.write_bytes(data)
    with pytest.raises(ValueError, match="linked"):
        check_labels(path, image, blocks)
    with pytest.raises(ValueError, match="linked image"):
        check_labels(path, None, blocks)


@pytest.mark.parametrize("before, after", [
    ("_alias", "_missing"), ("_entry 00401080 f", "_entry 00401080"),
    ("_local 00401086 f", "_local 00401086"), ("Static symbols", ""),
    ("0001:00000086 _local 00401086", "0001:00000087 _local 00401087"),
    ("00401080 lib:unit", "00401080 lib:other"), ("00401086", "00401085"),
])
def test_code_alias_and_handler_map_rows_are_exact(tmp_path, before, after):
    path, image, blocks = code_labels(tmp_path, False)
    path.write_text(path.read_text().replace(before, after))
    with pytest.raises(ValueError):
        check_labels(path, image, blocks)

@pytest.mark.parametrize("dll", [True, False])
@pytest.mark.parametrize("change", [
    None, "padding", "header", "missing", "duplicate", "length", "type", "late", "range",
    "section", "extra", "swap section", "swap object", "shift map and pointers",
])
def test_cpp_code_placement(callbacks, tmp_path, dll, change, capsys):
    path, image, providers, ranges, plan = linked_cpp_initializers(tmp_path, dll)
    text = path.read_text()
    header = "0001:00000100 00000013H .text$yc CODE"
    data = bytearray(image.read_bytes())
    if change == "padding":
        data[0x30f] = 0x90
    if change == "extra":
        text += "0001:00000112 ??__EExtra@@YAXXZ 00401112 f table.obj\n"
    if change == "header":
        text = text.replace(header, header.replace("100 ", "0ff "))
    if change == "missing":
        text = text.replace(header, "")
    if change == "duplicate":
        text = header + "\n" + text
    if change == "length":
        text = text.replace("00000013H", "00000014H")
    if change == "type":
        text = text.replace("yc CODE", "yc DATA")
    if change == "late":
        text = text.replace(header, "") + header + "\n"
    if change == "range":
        text = text.replace(header, header.replace("100 ", "1f0 "))
    if change == "section":
        text = text.replace(header, header.replace("0001:", "0002:"))
    if change in ("swap section", "swap object"):
        one, two = plan.items
        if change == "swap section":
            one = replace(one, code=replace(one.code, section=4))
        else:
            one = replace(one, input_index=1)
        plan = Initializers((one, two))
    if change == "shift map and pointers":
        address = ranges["___xc_a"] - 0x2030 + 0x1110
        text = text.replace("0001:00000110", "0001:00000120").replace(f"{address:08x}", f"{address+16:08x}")
        pack_into("<I", data, 0x438, address + 16)
    image.write_bytes(data)
    path.write_text(text)
    if change is not None:
        with pytest.raises(ValueError):
            callbacks[0].check_link(path, image, providers, ranges, plan)
    else:
        callbacks[0].check_link(path, image, providers, ranges, plan)
        output = capsys.readouterr().out
        assert "6 B code, 13 B alignment, original runs 1, shared alignment 13 B" in output


def test_cpp_code_is_independent_of_constructor_stage_order(callbacks, tmp_path, capsys):
    path, image, providers, ranges, plan = linked_cpp_initializers(tmp_path, False)
    one, two = plan.items
    late = replace(one, owner=Path("late.obj"), input_index=1, code=replace(one.code, original=0x401200))
    # Stage order chooses the first pointer. The other object emits its code first.
    table = Initializers((late, two))
    text = path.read_text().replace(one.target, "temporary").replace(two.target, one.target)
    text = text.replace("00401110 f table.obj", "00401110 f late.obj")
    path.write_text(text.replace("temporary", two.target))
    data = bytearray(image.read_bytes())
    data[0x434:0x43c] = data[0x438:0x43c] + data[0x434:0x438]
    image.write_bytes(data)
    callbacks[0].check_link(path, image, providers, ranges, table)
    assert "original runs 2, shared alignment 0 B" in capsys.readouterr().out
