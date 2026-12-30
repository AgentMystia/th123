"""Comparator tests use synthetic bytes, including every relocation field."""

from copy import copy
from dataclasses import replace
from pathlib import Path
from types import SimpleNamespace

import pytest

from coff import (
    CODE, COMDAT, DIR32, INITIALIZED, REL32, SELECT_ANY, UNINITIALIZED, Relocation, Section, Symbol,
)
from compare import Definition, Entry, Result, compare, read_entries, relocate
from match import summary
from retail import Retail


def word(value: int) -> bytes:
    return (value & 0xFFFFFFFF).to_bytes(4, "little")


def section(address, start, code):
    return SimpleNamespace(VirtualAddress=address, PointerToRawData=start,
                           SizeOfRawData=128, Misc_VirtualSize=160, IMAGE_SCN_CNT_CODE=code)


@pytest.fixture
def image():
    # Two file-backed ranges with separate zero-fill tails.
    pe = Retail.__new__(Retail)
    pe.base = 0x400000
    pe.data = bytes(256)
    pe.sections = (section(0x1000, 0, True), section(0x2000, 128, False))
    pe.imports = {"ReadFile": 0x402060}
    return pe


def function(data=bytes(4), rels=(), source="test/first.obj"):
    return Definition(Path(source), Symbol("run", 0, 1, True),
                      Section(".text", CODE | COMDAT, data, tuple(rels), SELECT_ANY))


def symbol(name="outside", offset=0, section=0, fallback=None):
    return Symbol(name, offset, section, False, fallback)


def entry(name="run", size=4, address=0x401000, kind="function"):
    return Entry(address, size, kind, name, "test")


def test_standalone_library_does_not_count_as_game_code(image):
    lib = entry(kind="library")
    results = compare({"run": lib}, {"run": [function()]}, image)
    counts = summary(results)
    assert counts["passed"] and counts["matched_libraries"] == 1
    assert counts["matched_functions"] == counts["matched_bytes"] == 0
    assert not summary(compare({"run": lib}, {"run": [function(b"abcd")]}, image))["passed"]
    with pytest.raises(ValueError, match="no registered functions"):
        compare({"run": entry(kind="reference", size=0)}, {}, image)
    with pytest.raises(ValueError, match="no registered functions"):
        compare({"table": entry("table", address=0x402000, kind="literal")}, {}, image)


def csv_file(folder, rows, name="test.csv"):
    path = folder / name
    path.write_text("address,size,kind,symbol\n" + rows, encoding="utf-8")
    return path


def test_relocation_arithmetic(image):
    declared = entry(size=20, address=0x401030)
    target = entry("outside", 0, 0x401008, "reference")
    rels = [
        Relocation(0, symbol(), DIR32),
        Relocation(4, symbol(), REL32),
        Relocation(8, symbol("$jump", 0x10, 1), DIR32),
        Relocation(12, symbol("__imp__ReadFile@20"), DIR32),
        Relocation(16, symbol("alias", fallback="outside"), REL32),
    ]
    body = word(4) + word(-2) + bytes(12)
    data, errors = relocate(function(body, rels), declared, {"outside": target}, image)
    assert not errors
    assert data == word(0x40100C) + word(-0x32) + word(0x401040) + word(0x402060) + word(-0x3C)


def test_unknown_even_if_bytes_are_identical(image):
    item = function(rels=[Relocation(0, symbol("missing"), DIR32)])
    result, = compare({"run": entry()}, {"run": [item]}, image)
    assert result.original == result.compiled
    assert not result.matches
    assert result.errors == ["+0x0 unresolved missing"]


@pytest.mark.parametrize("value", [0, 1, 3, 5, 16])
def test_never_truncate_or_pad_a_function(image, value):
    result, = compare({"run": entry()}, {"run": [function(bytes(value))]}, image)
    assert not result.matches
    assert result.first_difference() == min(4, value)


def test_local_vtable_prefix_is_compared(image):
    vtable = entry("??_7Widget@@6B@", 8, 0x402004, "vtable")
    locator = entry("rtti", 0, 0x402050, "reference")
    section = Section(".rdata", COMDAT, bytes(8), (
        Relocation(0, symbol("rtti"), DIR32), Relocation(4, symbol("run"), DIR32)))
    table = Definition(Path("vtable.obj"), symbol(vtable.symbol, 4, 2), section)
    entries = {i.symbol: i for i in [vtable, locator, entry()]}
    index = {vtable.symbol: [table], "run": [function()]}
    image.data = bytes(128) + word(0x402050) + word(0x401000) + bytes(120)
    assert all(r.matches for r in compare(entries, index, image))
    image.data = image.data[:128] + bytes(4) + image.data[132:]
    result = compare(entries, index, image)[1]
    assert not result.matches and result.first_difference() == 0


def test_initialized_section_compares_the_prefix_and_every_alias(tmp_path, image):
    # Two one-byte values follow a pointer. The code references the second
    # value, but both data symbols describe the same six-byte section.
    path = csv_file(tmp_path, "00401000,4,function,run\n"
                              "00402004,6,literal+4,left\n"
                              "00402005,6,literal+5,right\n"
                              "00402028,,reference,message\n")
    entries = read_entries([path], image)
    assert entries["left"].start == entries["right"].start == 0x402000
    data = Section(".data", INITIALIZED, bytes(4) + b"ab",
                   (Relocation(0, symbol("message"), DIR32),))
    index = {
        "run": [function(rels=[Relocation(0, symbol("right"), DIR32)])],
        "left": [Definition(Path("state.obj"), symbol("left", 4, 2), data)],
        "right": [Definition(Path("state.obj"), symbol("right", 5, 2), data)],
    }
    image.data = word(0x402005) + bytes(124) + word(0x402028) + b"ab" + bytes(122)
    totals = summary(compare(entries, index, image))
    assert totals["passed"] and totals["registered_literals"] == 1
    assert totals["literal_bytes"] == 6 and totals["relocations"] == 2
    for offset in range(6):
        modified = bytearray(image.data)
        modified[128 + offset] ^= 1
        damaged = copy(image)
        damaged.data = bytes(modified)
        rows = compare(entries, index, damaged)
        assert not any(r.matches for r in rows)
        assert "right" in rows[0].errors[0]
        assert all(r.first_difference() == offset for r in rows[1:])


def test_initialized_section_requires_the_real_data_symbol(tmp_path, image):
    entries = read_entries([csv_file(tmp_path, "00402004,6,literal+4,left\n")], image)
    item = entries["left"]
    data = Section(".data", INITIALIZED, bytes(6), ())
    source = Definition(Path("state.obj"), symbol("left", 4, 2), data)
    with pytest.raises(ValueError, match="section offset"):
        relocate(replace(source, symbol=symbol("left", 5, 2)), item, entries, image)
    with pytest.raises(ValueError, match="initialized data"):
        relocate(replace(source, symbol=replace(source.symbol, is_function=True)), item, entries, image)
    for flags in (0, UNINITIALIZED, INITIALIZED | UNINITIALIZED, INITIALIZED | CODE):
        with pytest.raises(ValueError):
            relocate(replace(source, section=replace(data, flags=flags)), item, entries, image)
    with pytest.raises(ValueError, match="source data section prefix"):
        read_entries([csv_file(tmp_path, "00402004,6,literal+4,left\n", "runtime.csv")], image)


def test_corrupt_constant_invalidates_its_user(image):
    literal = entry("constant", 4, 0x402014, "literal")
    item = function(rels=[Relocation(0, symbol("constant"), DIR32)])
    image.data = word(literal.address) + bytes(252)
    data = Definition(Path("data.obj"), symbol("constant", 0, 2), Section(".rdata", 0, b"oops", ()))
    results = compare({"run": entry(), "constant": literal}, {"run": [item], "constant": [data]}, image)
    assert not any(result.matches for result in results)
    assert "constant" in results[0].errors[0]


@pytest.mark.parametrize("rels", [
    [Relocation(0, symbol(), 0xFE)],
    [Relocation(2, symbol(), DIR32)],
    [Relocation(0, symbol(), REL32), Relocation(0, symbol(), DIR32)],
])
def test_bad_relocation(image, rels):
    with pytest.raises(ValueError):
        relocate(function(rels=rels), entry(), {}, image)


@pytest.mark.parametrize("change", ["inner", "nonfunction", "unpacked", "data"])
def test_reject_noncanonical_code(image, change):
    item = function()
    if change == "inner":
        item = replace(item, symbol=replace(item.symbol, offset=1))
    elif change == "nonfunction":
        item = replace(item, symbol=replace(item.symbol, is_function=False))
    else:
        flags = CODE if change == "unpacked" else COMDAT
        item = replace(item, section=replace(item.section, flags=flags))
    with pytest.raises(ValueError):
        relocate(item, entry(), {}, image)


def test_order_restricted_to_reviewed_library_comdats(image):
    routine = entry("impl", 4, 0x401020, "library")
    first = function()
    second = function(b"diff", source="test/second.obj")
    index = {"run": [first], "impl": [first, second]}
    entries = {"run": entry(), "impl": routine}
    owners = {routine.symbol: "test/first.obj"}
    assert not compare(entries, index, image)[1].matches
    result = compare(entries, index, image, owners)[1]
    assert result.matches and result.discarded == ("test/second.obj",)
    with pytest.raises(ValueError, match="link order"):
        compare(entries, {**index, "impl": [second, first]}, image, owners)
    bad = replace(second, section=replace(second.section, selection=1))
    with pytest.raises(ValueError, match="SELECT_ANY"):
        compare(entries, {**index, "impl": [first, bad]}, image, owners)
    # An owner rule must never suppress a conflicting game function.
    result = compare({"run": entry()}, {"run": [first, second]}, image, {"run": first.source})
    assert not result[0].matches


def test_deleting_destructor_uses_the_first_linked_definition(image):
    name = "??_GInput@@UAEPAXI@Z"
    first = function()
    second = function(b"diff", source="test/second.obj")
    index = {name: [first, second]}
    entries = {name: entry(name, 4, 0x401020, "compiler"), "run": entry()}
    index["run"] = [first]
    owners = {name: first.source}
    result = next(row for row in compare(entries, index, image, owners) if row.entry.symbol == name)
    assert result.matches and result.discarded == (second.source,)
    assert not entry(name, kind="function").selectable
    assert not entry("??1Input@@UAE@XZ", kind="compiler").selectable
    # Selection must never look ahead for a better match.
    index[name].reverse()
    with pytest.raises(ValueError, match="link order"):
        compare(entries, index, image, owners)
    result = next(row for row in compare(entries, index, image, {name: second.source})
                  if row.entry.symbol == name)
    assert not result.matches


def test_identical_code_folding_does_not_share_provider_rules(image):
    first = function()
    second = function(b"diff", source="test/second.obj")
    alias = replace(first, path=Path("test/alias.obj"))
    entries = {"run": entry(), "impl": entry("impl", 4, 0x401020, "library"),
               "alias": entry("alias", 4, 0x401020, "library")}
    owners = {"impl": first.source}
    index = {"run": [first], "impl": [first, second], "alias": [alias]}
    rows = {row.entry.symbol: row for row in compare(entries, index, image, owners)}
    assert rows["impl"].matches and rows["impl"].discarded == (second.source,)
    assert rows["alias"].matches and rows["alias"].sources == (alias.source,)
    index["alias"].append(second)
    rows = {row.entry.symbol: row for row in compare(entries, index, image, owners)}
    assert not rows["alias"].matches and not rows["alias"].discarded


def test_missing_function_is_not_a_match(image):
    result, = compare({"run": entry()}, {}, image)
    assert not result.matches and result.errors == ["missing definition"]


def test_folded_methods_count_once_and_failure_dominates():
    left = Result(entry("one"), bytes(4), bytes(4), [], 1)
    right = Result(entry("two"), bytes(4), bytes(4), [], 1)
    totals = summary([left, right])
    assert totals["matched_functions"] == 1
    assert totals["matched_bytes"] == 4 and totals["relocations"] == 1
    right.errors.append("mismatch")
    for order in ([left, right], [right, left]):
        totals = summary(order)
        assert not totals["passed"]
        assert totals["matched_bytes"] == totals["matched_functions"] == 0


@pytest.mark.parametrize("rows", [
    "00401000,4,function,run,extra\n",
    "00401000,4,unknown,run\n",
    "00401000,0,function,run\n",
    "00401000,0,reference,run\n",
    "00401000,,reference,same\n00401000,,reference,same\n",
    "00401000,4,function,run\n00401002,6,function,overlap\n",
    "00401000,4,function,run\n00401000,4,library,alias\n",
    "00401000,4,literal,run\n",
    "00402004,6,literal+0,left\n",
    "00402004,6,literal+-1,left\n",
    "00402004,6,literal+04,left\n",
    "00402004,6,literal+6,left\n",
    "00402004,6,literal+7,left\n",
    "00402004,6,literal+5,left\n",
    "00402004,6,literal+4,left\n00402001,2,literal,partial\n",
    "00402000,4,function,data\n",
    "00401080,4,function,in_zero_tail\n",
    "0040107f,2,function,crossing\n",
    "00402000,4,vtable,wrong\n",
    "00402000,,reference,__real@3f800000\n",
    "00402000,,reference,??_C@unverified\n",
    "00402000,,reference,__imp__ReadFile@20\n",
    "00770000,,reference,outside\n",
])
def test_bad_address_book(tmp_path, image, rows):
    with pytest.raises(ValueError):
        read_entries([csv_file(tmp_path, rows)], image)


def test_cross_module_addresses_must_agree(tmp_path, image):
    a = csv_file(tmp_path, "00401000,,reference,run\n", "a.csv")
    b = csv_file(tmp_path, "00401000,4,public,run\n", "b.csv")
    for paths in ([a, b], [b, a]):
        assert read_entries(paths, image)["run"] == Entry(0x401000, 4, "function", "run", "b")
    c = csv_file(tmp_path, "00401004,,reference,run\n", "c.csv")
    with pytest.raises(ValueError, match="conflicting"):
        read_entries([a, c], image)


def exception_pair(tmp_path, image):
    # A minimal function, an interior handler label, and a table with a
    # relocation to a cleanup label in the same object's companion section.
    from coff import SELECT_ASSOCIATIVE

    path = csv_file(tmp_path, (
        "00401000,4,function,run\n"
        "00401024,8,eh_code+4,__ehhandler$run\n"
        "00402008,12,eh_data+8,__ehfuncinfo$run\n"
    ))
    entries = read_entries([path], image)
    handler = Symbol("__ehhandler$run", 4, 2, True)
    info = Symbol("__ehfuncinfo$run", 8, 3, False)
    cleanup = Symbol("__unwindfunclet$run$0", 1, 2, True)
    caller = function(rels=[Relocation(0, handler, DIR32)])
    code = Definition(caller.path, handler, Section(
        ".text$x", CODE | COMDAT, b"Epil" + bytes(4),
        (Relocation(4, info, DIR32),), SELECT_ASSOCIATIVE, 1))
    table = Definition(caller.path, info, Section(
        ".xdata$x", COMDAT, b"Tbl0" + bytes(8),
        (Relocation(4, cleanup, DIR32),), SELECT_ASSOCIATIVE, 1))
    image.data = (word(0x401024) + bytes(28) + b"Epil" + word(0x402008) +
                  bytes(88) + b"Tbl0" + word(0x401021) + bytes(120))
    return entries, {"run": [caller], handler.name: [code], info.name: [table]}


def test_complete_exception_sections(tmp_path, image):
    entries, index = exception_pair(tmp_path, image)
    totals = summary(compare(entries, index, image))
    assert totals["passed"] and totals["relocations"] == 3
    assert totals["matched_functions"] == 1 and totals["matched_bytes"] == 4
    assert totals["eh_code_bytes"] == 8 and totals["eh_data_bytes"] == 12
    assert totals["matched_exception_handlers"] == totals["matched_exception_tables"] == 1


@pytest.mark.parametrize("offset", [32, 35, 36, 128, 132, 139])
def test_never_mask_cleanup_or_table_bytes(tmp_path, image, offset):
    entries, index = exception_pair(tmp_path, image)
    changed = bytearray(image.data)
    changed[offset] ^= 1
    image.data = bytes(changed)
    assert not summary(compare(entries, index, image))["passed"]


def test_exception_label_requires_a_matching_section(tmp_path, image):
    entries, index = exception_pair(tmp_path, image)
    block = index["__ehhandler$run"][0]
    for bad in [replace(block, symbol=replace(block.symbol, offset=0)),
                replace(block, section=replace(block.section, selection=SELECT_ANY)),
                replace(block, section=replace(block.section, name=".text"))]:
        with pytest.raises(ValueError):
            compare(entries, dict(index, **{"__ehhandler$run": [bad]}), image)


def test_unwind_targets_are_local_to_the_object(tmp_path, image):
    entries, index = exception_pair(tmp_path, image)
    table = index["__ehfuncinfo$run"][0]
    index["__ehfuncinfo$run"] = [replace(table, path=Path("test/other.obj"))]
    with pytest.raises(ValueError, match="COMDAT owner"):
        compare(entries, index, image)


@pytest.mark.parametrize("record", [
    "00401024,8,eh_code+4,__ehhandler$run",
    "00401024,8,eh_code+8,__ehhandler$run",
    "00401024,8,eh_code,__ehhandler$run",
    "00401024,8,eh_code+4,__ehfuncinfo$run",
    "00402008,12,eh_data+8,__ehfuncinfo$unknown",
    "00401006,8,eh_code+4,__ehhandler$run\n00402008,12,eh_data+8,__ehfuncinfo$run",
])
def test_exception_ownership_and_prefix(tmp_path, image, record):
    path = csv_file(tmp_path, "00401000,4,function,run\n" + record + "\n")
    with pytest.raises(ValueError):
        read_entries([path], image)


def test_exception_provider_follows_library_selection(tmp_path, image):
    entries, index = exception_pair(tmp_path, image)
    entries["run"] = replace(entries["run"], kind="library")
    # Add a second implementation with a different prologue and unwind layout.
    for definitions in index.values():
        candidate = definitions[0]
        wrong = replace(candidate.section, data=b"oops" + candidate.section.data[4:])
        definitions.append(replace(candidate, path=Path("other/object.obj"), section=wrong))
    entries["main"] = Entry(0x401010, 4, "function", "main", "test")
    index["main"] = [replace(function(), symbol=Symbol("main", 0, 4, True))]
    assert not all(row.matches for row in compare(entries, index, image))
    selected = compare(entries, index, image, {"run": "test/first.obj"})
    for row in selected:
        assert row.matches
        assert row.sources == ("test/first.obj",)
        if row.entry.symbol != "main":
            assert row.discarded == ("other/object.obj",)
    # The chosen function cannot borrow an unwind table from another object.
    index["__ehfuncinfo$run"].pop(0)
    with pytest.raises(ValueError, match="missing __ehfuncinfo"):
        compare(entries, index, image, {"run": "test/first.obj"})


@pytest.mark.parametrize("label", ["__ehhandler$run", "__ehfuncinfo$run"])
def test_exception_sections_require_the_exact_owner(tmp_path, image, label):
    entries, index = exception_pair(tmp_path, image)
    original = index[label][0]
    index[label] = [original, original]
    with pytest.raises(ValueError, match="COMDAT owner"):
        compare(entries, index, image)
    index[label] = [replace(original, section=replace(original.section, associated=4))]
    with pytest.raises(ValueError, match="COMDAT owner"):
        compare(entries, index, image)


def test_duplicate_external_definitions_are_not_linkable_even_when_identical():
    from coff import SELECT_NODUPLICATES
    from compare import check_unique_definitions

    definition = function()
    strong = replace(definition, section=replace(definition.section, selection=SELECT_NODUPLICATES))
    other = replace(strong, path=Path("second/also.obj"))
    with pytest.raises(ValueError, match="NODUPLICATES.*first.obj.*also.obj"):
        check_unique_definitions({"run": [strong, other]})
    local = replace(other, symbol=replace(other.symbol, external=False))
    check_unique_definitions({"run": [strong, local]})
    check_unique_definitions({"run": [definition, replace(definition, path=other.path)]})


def test_linker_image_base_and_entry_are_bound_to_the_pinned_image(tmp_path, image):
    directory = tmp_path / "metadata"
    directory.mkdir()
    path = directory / "runtime.csv"
    headings = "address,size,kind,symbol\n"
    base = "00400000,,reference,___ImageBase\n"
    startup = "008218b2,10,library,_WinMainCRTStartup\n"
    image.entry = 0x8218B2
    image.sections += (section(0x4218B2, 16, True),)
    path.write_text(headings + base + startup)
    records = read_entries([path], image)
    assert records["___ImageBase"].address == image.base
    assert records["_WinMainCRTStartup"].address == image.entry
    image.entry += 1
    with pytest.raises(ValueError, match="PE entry point"):
        read_entries([path], image)
    image.entry -= 1
    image.base += 4
    with pytest.raises(ValueError, match="PE image base"):
        read_entries([path], image)
    image.base -= 4
    for wrong in (base.replace("400000", "401000"), base.replace("reference", "public_reference"),
                  base.replace(",reference", "1,literal"), base.replace("___ImageBase", "_header"),
                  startup, base + startup.replace("8218b2", "8218b3")):
        path.write_text(headings + wrong)
        with pytest.raises(ValueError):
            read_entries([path], image)
    for other in (tmp_path / "runtime.csv", directory / "other.csv"):
        other.write_text(headings + base)
        with pytest.raises(ValueError, match="runtime ___ImageBase"):
            read_entries([other], image)


def test_image_base_cannot_be_defined_or_aliased_in_coff():
    base = symbol("___ImageBase")
    for change in (dict(offset=4), dict(section=-1), dict(section=1), dict(external=False),
                   dict(is_function=True), dict(fallback="other")):
        with pytest.raises(ValueError, match="only LINK"):
            replace(base, **change)
    with pytest.raises(ValueError, match="weak alias"):
        symbol("other", fallback="___ImageBase")
