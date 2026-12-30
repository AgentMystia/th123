"""No executable is needed to exercise the VC8 order file and MAP checks."""

from dataclasses import replace
from pathlib import Path
from struct import pack, pack_into
from types import SimpleNamespace

import pytest

from coff import CODE, COMDAT, FILE, SECTION, SELECT_ANY, SYMBOL, Section, Symbol
from compare import Definition, Entry, index_objects
from text_layout import ALIGN_16_BYTES, START, Padding, text_layout, text_prefix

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

    layout.ordered.check_padding(path, SimpleNamespace(read=read))
    assert reads == [(0x401013, 13), (0x40102f, 1), (0x401107, 9)]
    layout.ordered.check_padding(path, None)
    with pytest.raises(ValueError, match="original .text padding"):
        layout.ordered.check_padding(path, SimpleNamespace(read=lambda va, n, code: b"\x90" * n))


@pytest.mark.parametrize("position", [0x213, 0x21f, 0x22f, 0x237, 0x23b, 0x23f])
def test_alignment_rejects_other_bytes_without_needing_the_original(tmp_path, position):
    raw = alignment_image()
    raw[position] = 0x90
    path = tmp_path / "temporary.exe"
    path.write_bytes(raw)
    with pytest.raises(ValueError, match="linked .text padding"):
        alignment_layout().ordered.check_padding(path, None)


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
        alignment_layout().ordered.check_padding(path, None)
