"""No executable is needed to exercise the VC8 order file and MAP checks."""

from dataclasses import replace
from pathlib import Path
from struct import pack, pack_into
from types import SimpleNamespace

import pytest

from coff import (
    CODE, COMDAT, FILE, REL32, SECTION, SELECT_ANY, SELECT_NODUPLICATES, SYMBOL,
    Object, Relocation, Section, Symbol,
)
from compare import Definition, Entry, index_objects
from text_duplicates import check_references, check_unused_aliases
from text_layout import ALIGN_16_BYTES, START, Padding, check_text_folds, text_layout, text_prefix

LEFT = Path("graphics/renderer.obj")
RIGHT = Path("game/other.obj")
SECTION_FLAGS = CODE | COMDAT | ALIGN_16_BYTES
MAP = """ 0001:00000000 00000200H .text CODE
 0001:00000000 _first            00401000 f renderer.obj
 0001:00000020 ?other@@YAXXZ     00401020 f i other.obj
 0001:00000020 ?alias@@YAXXZ     00401020 f i other.obj
 0001:00000030 _remaining        00401030 f other.obj
"""


def function(va, size, name):
    return Entry(va, size, "function", name, "graphics")


def definition(entry, path):
    symbol = Symbol(entry.symbol, 0, 1, True)
    return Definition(path, symbol, Section(".text", SECTION_FLAGS, bytes(entry.size), (), SELECT_ANY))


def inputs():
    first = function(START, 19, "_first")
    last = function(START + 32, 15, "?other@@YAXXZ")
    alias = replace(last, symbol="?alias@@YAXXZ")
    entries = {e.symbol: e for e in (last, first, alias)}
    index = {name: [definition(e, LEFT if e == first else RIGHT)] for name, e in entries.items()}
    return entries, index


def prefix():
    return text_prefix(START + 48, [LEFT, RIGHT], *inputs(), {})


def test_order_has_names_only_and_map_checks_all_aliases(tmp_path):
    layout = prefix()
    order = tmp_path / "layout.order"
    layout.write_order(order)
    assert order.read_text() == "first\n?alias@@YAXXZ\n?other@@YAXXZ\n"
    path = tmp_path / "names.map"
    path.write_text(MAP)
    layout.check_map(path)


@pytest.mark.parametrize("change", [
    ("00000200H", "0000002fH"),
    ("00000200H", "00000200"),
    ("0001:00000000 00000200H", "0001:00000010 00000200H"),
    (".text CODE", ".text DATA"),
    (".text CODE", ".other CODE"),
    (".text CODE", ".text CODE\n0001:00000000 00000200H .text CODE"),
    ("0001:00000000 _first", "0002:00000000 _first"),
    ("0001:00000000 _first", "Static symbols\n0001:00000000 _first"),
    ("0001:00000000 _first", "0001:00000004 _first"),
    ("00401000 f renderer.obj", "00401004 f renderer.obj"),
    ("00401000 f renderer.obj", "00401000 f other.obj"),
    ("00401000 f renderer.obj", "00401000 renderer.obj"),
    ("?alias@@YAXXZ", "?unknown@@YAXXZ"),
    ("00401020 f i other.obj", "00401020 f i other.obj\n0001:00000020 ?alias@@YAXXZ 00401020 f other.obj"),
    ("_remaining", "_first"),
    ("00401030 f other.obj", "00401000 f other.obj"),
    ("0001:00000030 _remaining", "0001:00000000 _remaining"),
    (" 0001:00000020 ?alias@@YAXXZ     00401020 f i other.obj", ""),
])
def test_map_rejects_wrong_segment_location_owner_or_folding(tmp_path, change):
    path = tmp_path / "incorrect.map"
    path.write_text(MAP.replace(*change))
    with pytest.raises(ValueError):
        prefix().check_map(path)


@pytest.mark.parametrize("end", [None, "00401030", START, START + 16, START + 47, START + 64])
def test_prefix_must_end_immediately_after_the_last_aligned_comdat(end):
    with pytest.raises(ValueError):
        text_prefix(end, [LEFT, RIGHT], *inputs(), {})


@pytest.mark.parametrize("changes", [
    {"address": START + 16}, {"size": 0}, {"size": 16},
    {"kind": "eh_code"}, {"kind": "reference"}, {"kind": "library_block"},
    {"symbol": "/include:bad"}, {"symbol": "?first\n_second"}, {"symbol": "private"},
])
def test_prefix_refuses_gaps_overlaps_and_non_public_names(changes):
    entries, index = inputs()
    entries["_first"] = replace(entries["_first"], **changes)
    with pytest.raises(ValueError):
        text_prefix(START + 48, [LEFT, RIGHT], entries, index, {})


@pytest.mark.parametrize("kind", [
    "missing", "internal", "offset", "size", "alignment", "data", "selection", "section",
    "noncomdat", "basename", "absent",
])
def test_prefix_demands_an_unambiguous_complete_aligned_function(kind):
    entries, index = inputs()
    objects = [LEFT, RIGHT]
    d, = index["_first"]
    if kind in ("internal", "offset"):
        d = replace(d, symbol=replace(d.symbol, external=kind != "internal", offset=int(kind == "offset")))
    elif kind == "basename":
        objects.append(Path("another") / LEFT.name)
    elif kind == "absent":
        objects.remove(LEFT)
    elif kind != "missing":
        changes = {
            "size": {"data": bytes(18)},
            "alignment": {"flags": CODE | COMDAT},
            "data": {"flags": COMDAT | ALIGN_16_BYTES},
            "selection": {"selection": 0},
            "section": {"name": ".text$x"},
            "noncomdat": {"flags": CODE | ALIGN_16_BYTES},
        }
        d = replace(d, section=replace(d.section, **changes[kind]))
    index["_first"] = [] if kind == "missing" else [d]
    with pytest.raises(ValueError):
        text_prefix(START + 48, objects, entries, index, {})


def test_only_real_weak_deleting_destructor_aliases_are_permitted(tmp_path):
    obj, path = tmp_path / "dtor.obj", tmp_path / "dtor.map"
    offset = FILE.size + SECTION.size
    obj.write_bytes(b"".join([
        FILE.pack(0x14C, 1, 0, offset + 4, 5, 0, 0),
        SECTION.pack(b".text", 0, 0, 4, offset, 0, 0, 0, 0, SECTION_FLAGS),
        bytes(4),
        SYMBOL.pack(b".text", 0, 1, 0, 3, 1),
        pack("<IHHIhBBh", 4, 0, 0, 0, 0, SELECT_ANY, 0, 0),
        SYMBOL.pack(b"??_Gx", 0, 1, 0x20, 2, 0),
        SYMBOL.pack(b"??_Ex", 0, 0, 0x20, 105, 1),
        pack("<II10x", 2, 3),
        pack("<I", 4),
    ]))
    entries = {"??_Gx": Entry(START, 4, "compiler", "??_Gx", "sample")}
    index = index_objects([obj])
    path.write_text("0001:00000000 00000010H .text CODE\n"
                    "0001:00000000 ??_Gx 00401000 f i dtor.obj\n"
                    "0001:00000000 ??_Ex 00401000 f i dtor.obj\n")
    layout = text_prefix(START + 16, [obj], entries, index, {})
    layout.check_map(path)
    assert list(layout.symbols) == ["??_Gx"]
    assert layout.aliases == {"??_Ex": layout.symbols["??_Gx"]}
    entries["??_Ex"] = Entry(START + 64, 0, "reference", "??_Ex", "sample")
    with pytest.raises(ValueError):
        text_prefix(START + 16, [obj], entries, index, {}).check_map(path)
    del entries["??_Ex"]
    obj.write_bytes(obj.read_bytes().replace(b"??_Ex", b"??_Ey"))
    with pytest.raises(ValueError):
        text_prefix(START + 16, [obj], entries, index_objects([obj]), {}).check_map(path)


RANGES = [[0x401100, 0x40112f], [0x401230, 0x40123a]]
ORDERED = MAP.partition(" 0001:00000030")[0] + """ 0001:00000030 _step@4           00401030 f renderer.obj
 0001:00000040 __library         00401040 f other.obj
 0001:00000040 ?alias2@@YAXXZ    00401040 f i other.obj
 0001:00000060 @end@0            00401060 f other.obj
"""


def range_inputs():
    entries, index = inputs()
    for e in (function(0x401230, 10, "@end@0"), function(0x401110, 31, "__library"),
              function(0x401110, 31, "?alias2@@YAXXZ"), function(0x401100, 7, "_step@4")):
        entries[e.symbol] = e
        index[e.symbol] = [definition(e, LEFT if e.symbol == "_step@4" else RIGHT)]
    return entries, index


def test_relative_intervals_follow_the_absolute_prefix_with_complete_aliases(tmp_path):
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], *range_inputs(), {})
    assert layout.original == prefix()
    assert layout.ordered.end == 0x40106a
    assert layout.ordered.symbols["__library"] == layout.ordered.symbols["?alias2@@YAXXZ"]
    path = tmp_path / "order"
    layout.ordered.write_order(path)
    assert path.read_text() == "first\n?alias@@YAXXZ\n?other@@YAXXZ\nstep@4\n?alias2@@YAXXZ\n_library\n@end@0\n"
    path.write_text(ORDERED)
    layout.original.check_map(path)
    layout.ordered.check_map(path)


@pytest.mark.parametrize("ranges", [
    None, [], [None], ["first"], [[]], [[0x401100]], [[0x401100, 0x40112f, 0]],
    [["0x401100", 0x40112f]], [[0x401100, False]], [[0x401020, 0x40102f]],
    [[0x401101, 0x40112f]], [[0x401100, 0x401100]], [[0x401100, 0x4010ff]],
    [[0x4010f0, 0x40112f]], [[0x401100, 0x40112e]], [[0x401100, 0x401130]],
    [[0x401100, 0x40123a]], [[0x401120, 0x40112f]], [[0x401130, 0x40113f]],
    [RANGES[1], RANGES[0]], [RANGES[0], RANGES[0]], [RANGES[0], [0x401110, 0x40112f]],
])
def test_ranges_must_be_well_formed_ordered_and_cover_only_whole_bodies(ranges):
    with pytest.raises(ValueError):
        text_layout(START + 48, ranges, [LEFT, RIGHT], *range_inputs(), {})


def test_start_of_interval_rejects_a_body_overlapping_from_before():
    entries, index = range_inputs()
    extra = function(0x4010f0, 18, "_overlaps")
    entries[extra.symbol] = extra
    index[extra.symbol] = [definition(extra, RIGHT)]
    with pytest.raises(ValueError, match="overlap"):
        text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, {})


def test_relative_intervals_keep_the_same_provider_requirements():
    entries, index = range_inputs()
    del index["?alias2@@YAXXZ"]
    with pytest.raises(ValueError, match="no object"):
        text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, {})


@pytest.mark.parametrize("change", [
    ("00000200H", "00000069H"),
    ("0001:00000060", "0001:00000070"),
    ("00401040 f other.obj", "00401050 f other.obj"),
    ("00401040 f i other.obj", "00401040 f i renderer.obj"),
    ("0001:00000040 ?alias2@@YAXXZ    00401040", "0001:00000030 ?alias2@@YAXXZ    00401030"),
    ("0001:00000060 @end@0            00401060", "0001:00000230 @end@0            00401230"),
    (" 0001:00000040 ?alias2@@YAXXZ    00401040 f i other.obj", ""),
    ("__library", "_library"),
    ("00401030 f renderer.obj", "00401030 f renderer.obj\n0001:00000030 _new 00401030 f other.obj"),
])
def test_only_the_packed_check_sees_bad_offsets_and_folds_after_the_prefix(tmp_path, change):
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], *range_inputs(), {})
    path = tmp_path / "bad.map"
    path.write_text(ORDERED.replace(*change))
    layout.original.check_map(path)
    with pytest.raises(ValueError):
        layout.ordered.check_map(path)


CATCH = "__catch$_step@4$2"
CATCH_MAP = ORDERED + f" Static symbols\n 0001:00000032 {CATCH} 00401032 f i renderer.obj\n"


def catch_inputs(**changes):
    entries, index = range_inputs()
    body = index["_step@4"][0]
    symbol = Symbol(CATCH, 2, body.symbol.section, True, external=False, static=True)
    index[CATCH] = [Definition(LEFT, replace(symbol, **changes), body.section)]
    return entries, index


def test_static_catch_follows_its_parent_but_is_not_an_order_input(tmp_path):
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], *catch_inputs(), {})
    path = tmp_path / "application.map"
    path.write_text(CATCH_MAP)
    layout.original.check_map(path)
    layout.ordered.check_map(path)
    assert layout.ordered.catches[CATCH].address == START + 50
    order = tmp_path / "text.order"
    layout.ordered.write_order(order)
    assert CATCH not in order.read_text()


def test_archive_member_owns_both_public_and_static_map_entries(tmp_path):
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], *catch_inputs(), {},
                         matcher_members=(LEFT,))
    path = tmp_path / "application.map"
    rows = CATCH_MAP.replace(" renderer.obj", " matcher:renderer.obj")
    path.write_text(rows)
    layout.original.check_map(path)
    layout.ordered.check_map(path)
    assert layout.ordered.symbols["_step@4"].source == "matcher:renderer.obj"
    assert layout.ordered.catches[CATCH].source == "matcher:renderer.obj"
    assert layout.ordered.symbols["__library"].source == "other.obj"
    for bad in (CATCH_MAP,
                rows.replace("matcher:renderer.obj", "other:renderer.obj", 1),
                rows.replace("00401032 f i matcher:", "00401032 f i "),
                rows.replace(" other.obj", " matcher:other.obj")):
        path.write_text(bad)
        with pytest.raises(ValueError, match="provider"):
            layout.ordered.check_map(path)


@pytest.mark.parametrize("members", [(LEFT, LEFT), (Path("elsewhere/renderer.obj"),)])
def test_archive_member_must_be_a_unique_input_path(members):
    with pytest.raises(ValueError, match="matcher object"):
        text_layout(START + 48, RANGES, [LEFT, RIGHT], *range_inputs(), {},
                    matcher_members=members)


@pytest.mark.parametrize("change", [
    {"offset": 0}, {"offset": 7}, {"offset": -1}, {"name": "__catch$_step@4$0"},
    {"static": False}, {"external": True}, {"is_function": False}, {"fallback": "_step@4"},
])
def test_static_catch_needs_a_real_interior_label(change):
    with pytest.raises(ValueError, match="invalid local"):
        text_layout(START + 48, RANGES, [LEFT, RIGHT], *catch_inputs(**change), {})


@pytest.mark.parametrize("change", ["duplicate", "section", "registration", "suffix"])
def test_catch_requires_unambiguous_identity_inside_one_section(change):
    entries, index = catch_inputs()
    local = index[CATCH][0]
    if change == "duplicate":
        index[CATCH].append(local)
    elif change == "section":
        index[CATCH] = [replace(local, section=replace(local.section))]
    elif change == "registration":
        entries[CATCH] = Entry(0x401102, 0, "reference", CATCH, "graphics")
    else:
        del index[CATCH]
        label = "__catch$_step@4$bad"
        index[label] = [replace(local, symbol=replace(local.symbol, name=label))]
    with pytest.raises(ValueError, match="invalid local"):
        text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, {})


@pytest.mark.parametrize("change", ["path", "number", "owner", "offset", "va", "missing", "extra", "public"])
def test_map_must_report_the_catch_once_from_the_selected_comdat(tmp_path, change):
    entries, index = catch_inputs()
    local = index[CATCH][0]
    if change == "path":
        index[CATCH] = [replace(local, path=RIGHT)]
    elif change == "number":
        index[CATCH] = [replace(local, symbol=replace(local.symbol, section=2))]
    records = {
        "owner": CATCH_MAP.replace("00401032 f i renderer.obj", "00401032 f i other.obj"),
        "offset": CATCH_MAP.replace("0001:00000032", "0001:00000033"),
        "va": CATCH_MAP.replace("00401032", "00401033"),
        "missing": ORDERED,
        "public": CATCH_MAP.replace("Static symbols", "Publics by Value"),
        "extra": CATCH_MAP + CATCH_MAP[len(ORDERED):],
    }
    path = tmp_path / "application.map"
    path.write_text(records.get(change, CATCH_MAP))
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, {})
    with pytest.raises(ValueError):
        layout.ordered.check_map(path)


def alignment_image():
    # Tiny file-backed PE fixture. Bodies, including all cross-range gaps,
    # are deliberately left at zero to distinguish them from the padding.
    data = bytearray(1024)
    data[:2] = b"MZ"
    pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    pack_into("<HHIIIHH", data, 0x84, 0x14C, 1, 0, 0, 0, 224, 0x102)
    pack_into("<H", data, 0x98, 0x10B)
    pack_into("<III", data, 0x98 + 28, 0x400000, 4096, 512)
    pack_into("<II", data, 0x98 + 56, 8192, 512)
    pack_into("<8sIIIIIIHHI", data, 0x178, b".text", 0x100, 0x1000, 512, 512, 0, 0, 0, 0, 0x60000020)
    data[0x213:0x220] = b"\xcc" * 13
    data[0x22f] = 0xcc
    data[0x237:0x240] = b"\xcc" * 9
    return data


def alignment_layout():
    return text_layout(START + 48, RANGES, [LEFT, RIGHT], *range_inputs(), {})


def test_padding_proof_counts_only_original_intervals_and_checks_both_images(tmp_path):
    layout = alignment_layout()
    assert layout.original.padding == (Padding(0x401013, 0x401013, 13), Padding(0x40102f, 0x40102f, 1))
    assert layout.ordered.padding == layout.original.padding + (Padding(0x401107, 0x401037, 9),)
    path = tmp_path / "temporary.exe"
    path.write_bytes(alignment_image())
    reads = []

    def read(address, size, *, code):
        assert code
        reads.append((address, size))
        return b"\xcc" * size

    layout.ordered.check_image(path, SimpleNamespace(read=read))
    assert reads == [(0x401013, 13), (0x40102f, 1), (0x401107, 9)]
    layout.ordered.check_image(path, None)
    with pytest.raises(ValueError, match="original .text padding"):
        layout.ordered.check_image(path, SimpleNamespace(read=lambda va, n, code: b"\x90" * n))


@pytest.mark.parametrize("position", [0x213, 0x21f, 0x22f, 0x237, 0x23b, 0x23f])
def test_alignment_rejects_other_bytes_without_needing_the_original(tmp_path, position):
    raw = alignment_image()
    raw[position] = 0x90
    path = tmp_path / "temporary.exe"
    path.write_bytes(raw)
    with pytest.raises(ValueError, match="linked .text padding"):
        alignment_layout().ordered.check_image(path, None)


@pytest.mark.parametrize("offset, value", [
    (0, b"bad"), (0x84, b"\x64\x86"), (0x98 + 28, pack("<I", 0x500000)),
    (0x178, b".data"), (0x178 + 8, pack("<I", 0x69)), (0x178 + 12, pack("<I", 0x2000)),
    (0x178 + 16, pack("<I", 0x69)), (0x178 + 20, pack("<I", 0x100)),
    (0x178 + 20, pack("<I", 0x210)), (0x178 + 36, pack("<I", 0x40000020)),
    (0x178 + 36, pack("<I", 0x60000040)),
])
def test_alignment_requires_file_backed_code_at_the_expected_base(tmp_path, offset, value):
    raw = alignment_image()
    raw[offset:offset + len(value)] = value
    path = tmp_path / "temporary.exe"
    path.write_bytes(raw)
    with pytest.raises(ValueError):
        alignment_layout().ordered.check_image(path, None)


def test_many_ranges_ignore_complete_gap_functions_and_keep_final_alias():
    entries, index = inputs()
    ranges = []
    for i in range(256):
        start = 0x401100 + 0x40 * i
        step = function(start, 7, f"_step{i}")
        omitted = function(start - 16, 16, f"_gap{i}")
        entries[step.symbol] = step
        entries[omitted.symbol] = omitted
        index[step.symbol] = [definition(step, RIGHT)]
        ranges.append([start, start + step.size])
    alias = replace(step, symbol="_last_alias")
    entries[alias.symbol] = alias
    index[alias.symbol] = [definition(alias, LEFT)]
    layout = text_layout(START + 48, ranges, [LEFT, RIGHT], entries, index, {})
    assert layout.original == prefix()
    assert len(layout.ordered.symbols) == 260
    assert layout.ordered.symbols["_last_alias"].address == START + 48 + 255 * 16
    assert layout.ordered.symbols["_step255"].address == layout.ordered.symbols["_last_alias"].address
    entries[omitted.symbol] = replace(omitted, size=17)
    with pytest.raises(ValueError, match="overlap"):
        text_layout(START + 48, ranges, [LEFT, RIGHT], entries, index, {})


FOLD = """ 0001:00000100 00000026H .text$s CODE
 0001:00000100 ?left@@YAXXZ 00401100 f renderer.obj
 0001:00000100 ?right@@YAXXZ 00401100 f i other.obj
"""


def verify_fold(tmp_path, content=FOLD, change=None, section=".text$s", address=0x406000):
    path = tmp_path / "application.map"
    path.write_text(content)
    entries, index = {}, {}
    for name, owner in (("?left@@YAXXZ", LEFT), ("?right@@YAXXZ", RIGHT)):
        entry = function(0x406000, 38, name)
        body = definition(entry, owner)
        entries[name] = entry
        index[name] = [replace(body, section=replace(body.section, name=".text$s"))]
    if change:
        change(entries, index)
    check_text_folds(path, {section: address}, START + 64, [LEFT, RIGHT], entries, index, {})


def test_subsection_has_exactly_the_two_expected_names(tmp_path):
    verify_fold(tmp_path)


@pytest.mark.parametrize("change", [
    (".text$s", ".text"), ("00000026H", "00000027H"), (" CODE", " DATA"),
    ("0001:00000100", "0002:00000100"), ("00000100", "00000101"),
    ("00401100", "00401200"), ("renderer.obj", "other.obj"),
    (" f i ", " i "), ("?right", "?left"), ("?left", "?other"),
])
def test_fold_requires_one_aligned_shared_address_and_the_reviewed_owners(tmp_path, change):
    with pytest.raises(ValueError):
        verify_fold(tmp_path, FOLD.replace(*change))


@pytest.mark.parametrize("extra", [
    " 0001:00000100 00000026H .text$s CODE\n",
    " 0001:00000100 ?extra@@YAXXZ 00401100 f other.obj\n",
    " 0001:00000110 ?extra@@YAXXZ 00401110 f other.obj\n",
])
def test_no_additional_section_or_folded_body(tmp_path, extra):
    with pytest.raises(ValueError):
        verify_fold(tmp_path, FOLD + extra)


@pytest.mark.parametrize("args", [
    {"section": ".text"}, {"address": 0x406001}, {"address": 0x406010},
    {"content": FOLD.partition(" 0001:00000100 ?right")[0]},
    {"content": FOLD.replace("00000100", "00000020").replace("00401100", "00401020")},
    {"change": lambda es, ix: es.pop("?left@@YAXXZ")},
    {"change": lambda es, ix: ix.pop("?right@@YAXXZ")},
    {"change": lambda es, ix: ix.update({"?left@@YAXXZ": [definition(es["?left@@YAXXZ"], LEFT)]})},
])
def test_subsection_requires_complete_definitions_outside_the_ordered_range(tmp_path, args):
    with pytest.raises(ValueError):
        verify_fold(tmp_path, **args)


def folded_catches():
    entries, index = catch_inputs()
    other = function(0x401100, 7, "_other_step@4")
    entries[other.symbol] = other
    index[other.symbol] = [definition(other, RIGHT)]
    for parent in ("_step@4", other.symbol):
        body = index[parent][0]
        for number in (2, 4):
            name = f"__catch${parent}${number}"
            symbol = Symbol(name, number, 1, True, external=False, static=True)
            index[name] = [Definition(body.path, symbol, body.section)]
    return entries, index


def folded_map(source):
    public = ORDERED + " 0001:00000030 _other_step@4 00401030 f i other.obj\n"
    labels = [f" 0001:0000003{n} __catch${name}${n} 0040103{n} f i {source}\n"
              for n in (2, 4) for name in ("_step@4", "_other_step@4")]
    return public + " Static symbols\n" + "".join(labels)


@pytest.mark.parametrize("source", ["renderer.obj", "other.obj"])
def test_icf_selects_one_catch_owner_for_both_complete_parents(tmp_path, source):
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], *folded_catches(), {})
    path = tmp_path / "application.map"
    path.write_text(folded_map(source))
    layout.ordered.check_map(path)


@pytest.mark.parametrize("change", ["foreign", "per_name", "per_offset", "public", "offset", "incomplete"])
def test_fold_rejects_mixed_owners_or_different_catch_sets(tmp_path, change):
    entries, index = folded_catches()
    rows = folded_map("renderer.obj")
    if change == "foreign":
        rows = folded_map("unrelated.obj")
    if change == "per_name":
        rows = rows.replace("_other_step@4$2 00401032 f i renderer.obj", "_other_step@4$2 00401032 f i other.obj")
    if change == "per_offset":
        rows = rows.replace("00401034 f i renderer.obj", "00401034 f i other.obj")
    if change == "public":
        rows = rows.replace("_other_step@4 00401030 f i other.obj", "_other_step@4 00401030 f i renderer.obj")
    if change == "offset":
        rows = rows.replace("0001:00000034", "0001:00000033")
    if change == "incomplete":
        del index["__catch$_other_step@4$4"]
        rows = "".join(line for line in rows.splitlines(True) if "__catch$_other_step@4$4" not in line)
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, {})
    path = tmp_path / "application.map"
    path.write_text(rows)
    with pytest.raises(ValueError):
        layout.ordered.check_map(path)


UNUSED = "?alias@@YAXXZ"
RETAINED = "?other@@YAXXZ"
PROVIDERS = """ 0001:00000020 ?alias@@YAXXZ 00401020 f i input001.obj
 0001:00000040 ?other@@YAXXZ 00401040 f i input001.obj
"""


def discarded_layout(tmp_path, change="", records=PROVIDERS):
    entries, index = range_inputs()
    for name in (UNUSED, RETAINED):
        entries[name] = replace(entries[name], kind="library")
    aliases = {UNUSED: RETAINED}
    owners = {name: RIGHT.as_posix() for name in (UNUSED, RETAINED)}
    image = tmp_path / "providers.dll"
    path = tmp_path / "providers.map"
    data = alignment_image()
    body, = index[UNUSED]
    if change == "role":
        entries[UNUSED] = replace(entries[UNUSED], kind="function")
    if change == "unselected":
        del owners[UNUSED]
    if change == "different-address":
        aliases[UNUSED] = "_first"
    if change == "self":
        aliases[UNUSED] = UNUSED
    if change == "cycle":
        aliases[RETAINED] = UNUSED
    if change == "relocation":
        ref = Relocation(0, Symbol("_ext", 0, 0, True), 0x14)
        index[UNUSED] = [replace(body, section=replace(body.section, relocations=(ref,)))]
    if change == "different-bytes":
        index[UNUSED] = [replace(body, section=replace(body.section, data=b"z" * 15))]
    if change == "provider-bytes":
        data[0x22e] ^= 1
    if change == "provider-section":
        data[0x178] = ord("x")
    if change == "malformed":
        data = b""
    image.write_bytes(data)
    path.write_text(records)
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, owners)
    return check_unused_aliases(layout, aliases, entries, index, owners, [],
                                {RIGHT: tmp_path / "input001.obj"}, path, image)


def test_only_the_proven_unused_alias_is_absent_from_the_application(tmp_path):
    layout = discarded_layout(tmp_path)
    path = tmp_path / "application.map"
    rows = "".join(row for row in ORDERED.splitlines(True) if UNUSED not in row)
    path.write_text(rows)
    for prefix in (layout.original, layout.ordered):
        assert UNUSED not in prefix.symbols and RETAINED in prefix.symbols
        prefix.check_map(path)
    path.write_text(ORDERED)
    with pytest.raises(ValueError, match="unexpected reference"):
        layout.ordered.check_map(path)
    path.write_text(rows + "0001:00000480 ?alias@@YAXXZ 00401480 f i other.obj\n")
    with pytest.raises(ValueError, match="unexpected reference"):
        layout.original.check_map(path)
    path.write_text("".join(row for row in rows.splitlines(True) if RETAINED not in row))
    with pytest.raises(ValueError, match="missing ordered"):
        layout.original.check_map(path)

    image = tmp_path / "diagnostic.exe"
    data = alignment_image()
    image.write_bytes(data)
    layout.ordered.check_image(image, None)
    with pytest.raises(ValueError, match="inconsistent retained"):
        layout.ordered.check_image(image, SimpleNamespace(read=lambda va, n, code: b"z" * n))
    data[0x220] ^= 1
    image.write_bytes(data)
    with pytest.raises(ValueError, match="inconsistent retained"):
        layout.ordered.check_image(image, None)


def relative_aliases(tmp_path, change=""):
    entries, index = range_inputs()
    names = ("__library", "?alias2@@YAXXZ", "?alias3@@YAXXZ")
    aliases = {name: names[0] for name in names[1:]}
    owners = {name: RIGHT.as_posix() for name in names}
    path = tmp_path / "providers.map"
    image = tmp_path / "providers.dll"
    data = alignment_image()
    rows = []
    for offset, name in zip((64, 96, 128), names):
        entry = replace(entries["__library"], kind="library", symbol=name)
        entries[name] = entry
        index[name] = [definition(entry, RIGHT)]
        rows.append(f"0001:{offset:08x} {name} {START + offset:08x} f i input001.obj\n")
    if change == "missing":
        rows.pop()
    if change == "wrong-bytes":
        data[0x29e] ^= 1
    if change == "wrong-provider":
        rows[-1] = rows[-1].replace("input001", "input002")
    if change == "overlap":
        rows[-1] = rows[-1].replace("00000080", "00000070").replace("00401080", "00401070")
    path.write_text("".join(rows))
    image.write_bytes(data)
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, owners)
    return check_unused_aliases(layout, aliases, entries, index, owners, [],
                                {RIGHT: tmp_path / "input001.obj"}, path, image)


def test_relative_aliases_use_the_original_and_packed_addresses(tmp_path):
    layout = relative_aliases(tmp_path)
    assert not layout.original.unreferenced
    assert set(layout.ordered.unreferenced) == {"?alias2@@YAXXZ", "?alias3@@YAXXZ"}
    path = tmp_path / "application.map"
    rows = "".join(row for row in ORDERED.splitlines(True) if "?alias2@@" not in row)
    path.write_text(rows)
    layout.ordered.check_map(path)
    path.write_text(ORDERED)
    with pytest.raises(ValueError, match="unexpected reference"):
        layout.ordered.check_map(path)
    path.write_text("".join(row for row in rows.splitlines(True) if "__library" not in row))
    with pytest.raises(ValueError, match="missing ordered"):
        layout.ordered.check_map(path)

    def read(va, size, code):
        assert code
        if size == 31:
            assert va == 0x401110
            return bytes(size)
        return b"\xcc" * size

    image = tmp_path / "diagnostic.exe"
    data = alignment_image()
    image.write_bytes(data)
    layout.ordered.check_image(image, SimpleNamespace(read=read))
    data[0x25e] ^= 1
    image.write_bytes(data)
    with pytest.raises(ValueError, match="inconsistent retained"):
        layout.ordered.check_image(image, None)


@pytest.mark.parametrize("change", ["missing", "wrong-bytes", "wrong-provider", "overlap"])
def test_relative_aliases_require_all_separate_copies(tmp_path, change):
    with pytest.raises(ValueError):
        relative_aliases(tmp_path, change)


RUNTIME_ROW = "0001:000000c0 _runtime 004010c0 f libcmt:member.obj\n"


def called_bytes(pos, target):
    # Two adjacent calls in a synthetic 31-byte body.
    return (b"\xe8" + pack("<i", target - pos - 5)
            + b"\xe8" + pack("<i", target - pos - 10) + bytes(21))


def called_alias(tmp_path, change="", row=RUNTIME_ROW):
    entries, index = range_inputs()
    unused, kept = "?alias2@@YAXXZ", "__library"
    owners = {name: RIGHT.as_posix() for name in (unused, kept)}
    entry = Entry(START + 0x500, 8, "library", "_runtime", "runtime")
    library = definition(entry, Path("libcmt.lib/member.obj"))
    library = replace(library, section=replace(library.section, selection=SELECT_NODUPLICATES))
    entries[entry.symbol] = entry
    index[entry.symbol] = [library]
    if change == "missing":
        del entries[entry.symbol]
    if change == "ambiguous":
        index[entry.symbol].append(library)
    if change == "private-target":
        symbol = replace(library.symbol, external=False, static=True)
        index[entry.symbol] = [replace(library, symbol=symbol)]
    if change == "data":
        entries[entry.symbol] = replace(entry, kind="literal")
    if change == "module":
        entries[entry.symbol] = replace(entry, module="game")
    if change == "length":
        entries[entry.symbol] = replace(entry, size=entry.size + 1)
    if change == "comdat":
        index[entry.symbol] = [replace(library, section=replace(library.section, selection=SELECT_ANY))]
    if change == "object":
        index[entry.symbol] = [replace(library, path=LEFT)]
    target = Symbol(entry.symbol, 0, 0, True)
    if change == "weak":
        target = replace(target, fallback="_fallback")
    if change == "local":
        target = replace(target, section=2)
    if change == "private":
        target = replace(target, external=False, static=True)
    for name in (unused, kept):
        entries[name] = replace(entries[name], kind="library")
        body, = index[name]
        calls = [Relocation(pos, target, REL32) for pos in (1, 6)]
        raw = bytearray(31)
        raw[0] = raw[5] = 0xe8
        if change == "jmp":
            raw[0] = 0xe9
        if change == "addend":
            raw[3] = 1
        if change == "kind":
            calls[0] = replace(calls[0], kind=6)
        if change == "overlap":
            calls.append(calls[0])
        if change == "different" and name == unused:
            calls.pop()
        section = replace(body.section, data=bytes(raw), relocations=tuple(calls))
        index[name] = [replace(body, section=section)]
    path = tmp_path / "providers.map"
    image = tmp_path / "providers.dll"
    data = alignment_image()
    rows = []
    for offset, name in ((32, unused), (96, kept)):
        rows.append(f"0001:{offset:08x} {name} {START + offset:08x} f i input001.obj\n")
        data[0x200 + offset:0x200 + offset + 31] = called_bytes(offset, 0xc0)
    if change == "copied":
        data[0x260:0x27f] = data[0x220:0x23f]
    if change == "nonoperand":
        data[0x23d] ^= 1
    if change == "inside":
        row = row.replace("c0", "22")
        for offset in (32, 96):
            data[0x200 + offset:0x200 + offset + 31] = called_bytes(offset, 0x22)
    path.write_text("".join(rows) + row)
    image.write_bytes(data)
    layout = text_layout(START + 48, RANGES, [LEFT, RIGHT], entries, index, owners)
    return check_unused_aliases(layout, {unused: kept}, entries, index, owners, [],
                                {RIGHT: tmp_path / "input001.obj"}, path, image).ordered


def test_direct_calls_relocate_in_the_original_and_both_links(tmp_path):
    prefix = called_alias(tmp_path)
    path = tmp_path / "application.map"
    image = tmp_path / "diagnostic.exe"
    data = alignment_image()
    data[0x240:0x25f] = called_bytes(0x40, 0xd0)
    image.write_bytes(data)
    rows = "".join(row for row in ORDERED.splitlines(True) if "?alias2@@" not in row)
    path.write_text(rows + RUNTIME_ROW.replace("c0", "d0"))
    prefix.check_map(path)

    def read(va, size, code):
        assert code
        if size == 31:
            assert va == START + 0x110
            return called_bytes(0x110, 0x500)
        return b"\xcc" * size

    original = SimpleNamespace(read=read)
    prefix.check_image(image, original, path)
    with pytest.raises(ValueError, match="missing MAP"):
        prefix.check_image(image, original)
    bad = SimpleNamespace(read=lambda va, n, code: called_bytes(0x40, 0xd0) if n == 31 else b"\xcc" * n)
    with pytest.raises(ValueError, match="inconsistent retained"):
        prefix.check_image(image, bad, path)
    data[0x246] ^= 1
    image.write_bytes(data)
    with pytest.raises(ValueError, match="inconsistent retained"):
        prefix.check_image(image, original, path)


@pytest.mark.parametrize("change", [
    "missing", "ambiguous", "module", "data", "length", "comdat", "object", "weak", "local",
    "private", "private-target", "jmp", "addend", "kind", "overlap", "different", "copied",
    "nonoperand", "inside",
])
def test_direct_calls_require_matching_code_and_external_crt_targets(tmp_path, change):
    with pytest.raises(ValueError):
        called_alias(tmp_path, change)


@pytest.mark.parametrize("row", [
    "", RUNTIME_ROW * 2, "Static symbols\n" + RUNTIME_ROW,
    RUNTIME_ROW.replace("libcmt", "other"), RUNTIME_ROW.replace(" f ", " f i "),
    RUNTIME_ROW.replace("0001:", "0002:"), RUNTIME_ROW.replace("004010c0", "004010c1"),
    RUNTIME_ROW.replace("c0", "ff"),
])
def test_direct_call_targets_are_unique_public_functions_in_each_map(tmp_path, row):
    with pytest.raises(ValueError, match="direct call target"):
        called_alias(tmp_path, row=row)
    prefix = called_alias(tmp_path)
    path = tmp_path / "application.map"
    path.write_text(row)
    image = tmp_path / "diagnostic.exe"
    image.write_bytes(alignment_image())
    with pytest.raises(ValueError, match="direct call target"):
        prefix.check_image(image, None, path)


@pytest.mark.parametrize("change", [
    "role", "unselected", "different-address", "self", "cycle", "relocation", "different-bytes",
    "provider-bytes", "provider-section", "malformed",
])
def test_unused_alias_needs_identical_complete_library_bodies(tmp_path, change):
    with pytest.raises(ValueError):
        discarded_layout(tmp_path, change)


@pytest.mark.parametrize("records", [
    "", PROVIDERS.splitlines()[0], PROVIDERS * 2, "Static symbols\n" + PROVIDERS,
    PROVIDERS.replace(" input001.obj", " input002.obj"), PROVIDERS.replace("00401020", "0040102a"),
    PROVIDERS.replace("00000040", "00000020").replace("00401040", "00401020"),
    PROVIDERS.replace("00000040", "00000041").replace("00401040", "00401041"),
    PROVIDERS.replace("0001:", "0002:"), PROVIDERS.replace(" f i ", " f "),
])
def test_unused_alias_requires_two_distinct_noicf_map_entries(tmp_path, records):
    with pytest.raises(ValueError):
        discarded_layout(tmp_path, records=records)


@pytest.mark.parametrize("kind", ["code", "data", "offset", "flags", "relocation", "weak"])
def test_only_discardable_debug_metadata_may_reference_unused_alias(tmp_path, monkeypatch, kind):
    path = tmp_path / "user.obj"
    path.write_bytes(UNUSED.encode("ascii"))
    target = Symbol(UNUSED, 0, 0, True)
    record = Relocation(0, target, 7)
    section = Section(".debug$F", 0x42101040, bytes(16), (record,))
    obj = Object({0: target}, {1: section})
    monkeypatch.setattr(Object, "parse", lambda data: obj)
    check_references([path], {UNUSED})
    if kind in ("code", "data"):
        section = replace(section, name=".text" if kind == "code" else ".rdata")
    if kind == "offset":
        section = replace(section, relocations=(replace(record, offset=4),))
    if kind == "relocation":
        section = replace(section, relocations=(replace(record, kind=6),))
    if kind == "flags":
        section = replace(section, flags=0x40101040)
    if kind == "weak":
        obj.symbols[1] = Symbol("?weak", 0, 0, True, fallback=UNUSED)
    obj.sections[1] = section
    with pytest.raises(ValueError, match="reference"):
        check_references([path], {UNUSED})


def test_only_complete_codeview_reference_pairs_are_discardable(tmp_path, monkeypatch):
    path = tmp_path / "debug.obj"
    path.write_bytes(UNUSED.encode("ascii"))
    target = Symbol(UNUSED, 0, 0, True)
    offset = Relocation(0x2c, target, 11)
    index = Relocation(0x30, target, 10)
    section = Section(".debug$S", 0x42101040, bytes(0x40), (
        offset, index, replace(offset, offset=0x34), replace(index, offset=0x38)))
    obj = Object({0: target}, {1: section})
    monkeypatch.setattr(Object, "parse", lambda data: obj)
    names = {UNUSED, RETAINED}
    check_references([path], names)
    for bad in (
            replace(section, name=".debug$T"),
            replace(section, flags=0x40101040),
            replace(section, flags=section.flags | 0x20),
            replace(section, data=bytes(0x39)),
            replace(section, relocations=(offset,)),
            replace(section, relocations=(index, offset)),
            replace(section, relocations=(offset, replace(index, offset=0x31))),
            replace(section, relocations=(offset, replace(index, kind=6))),
            replace(section, relocations=(offset, replace(index, target=replace(target, name=RETAINED)))),
            replace(section, relocations=(offset, index, offset, index))):
        obj.sections[1] = bad
        with pytest.raises(ValueError, match="reference"):
            check_references([path], names)
