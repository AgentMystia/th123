"""Synthetic coverage for the MAP drift report."""

from pathlib import Path

import layout_drift


def write_map(path: Path, rows):
    path.write_text(" Address         Publics by Value              Rva+Base       Lib:Object\n"
                    + "".join(rows), encoding="cp932")


def test_read_map_accepts_public_and_static_symbols(tmp_path):
    write_map(tmp_path / "a.map", [
        " 0001:00000000       _first                     00401000 f   a.obj\n",
        " 0001:00000010       _second                    00401010 f   b.obj\n",
        "Static symbols\n",
        " 0001:00000020       _local                     00401020 f   b.obj\n",
        " 0002:00000000       _data                      00402000     c.obj\n",
    ])
    symbols = layout_drift.read_map(tmp_path / "a.map")
    assert symbols["_first"] == [(0x401000, "a.obj")]
    assert symbols["_second"] == [(0x401010, "b.obj")]
    assert symbols["_local"] == [(0x401020, "b.obj")]
    assert symbols["_data"] == [(0x402000, "c.obj")]


def test_read_addresses_keeps_only_unique_names(tmp_path):
    (tmp_path / "a.csv").write_text(
        "address,size,kind,symbol\n00401000,4,function,_one\n"
        "00401008,4,function,_two\n00401008,4,reference,_two\n"
        "00402000,4,library,local:libcmt:x.obj!_priv\n", encoding="utf-8")
    unique, ambiguous = layout_drift.read_addresses([tmp_path / "a.csv"])
    assert unique == {"_one": 0x401000, "_two": 0x401008, "_priv": 0x402000}
    assert ambiguous == {}


def test_collect_skips_folds_and_reports_missing():
    addresses = {"_a": 0x401000, "_b": 0x401010, "_c": 0x401020, "_d": 0x401030}
    symbols = {"_a": [(0x401000, "x.obj")], "_b": [(0x401008, "x.obj")],
               "_c": [(0x401008, "y.obj")], "_e": [(0x401100, "z.obj")]}
    placements, folded, missing = layout_drift.collect(symbols, addresses, 0x401000, 0x402000)
    assert [p.name for p in placements] == ["_a"]
    assert folded == {0x401008: ["_b", "_c"]}
    assert missing == ["_d"]


def test_changes_report_steps_between_consecutive_deltas():
    placements = [
        layout_drift.Placement("_a", 0x401000, 0x401000, "x.obj"),
        layout_drift.Placement("_b", 0x401010, 0x401008, "x.obj"),
        layout_drift.Placement("_c", 0x401020, 0x401018, "y.obj"),
    ]
    rows = layout_drift.changes(placements)
    assert len(rows) == 1
    assert rows[0]["symbol"] == "_b"
    assert rows[0]["previous_delta"] == 0
    assert rows[0]["delta"] == -8
    assert rows[0]["step"] == -8


def test_report_counts_exact_and_missing():
    placements = [
        layout_drift.Placement("_a", 0x401000, 0x401000, "x.obj"),
        layout_drift.Placement("_b", 0x401010, 0x401014, "x.obj"),
        layout_drift.Placement("_c", 0x401020, 0x401100, "y.obj"),
    ]
    result = layout_drift.report(placements, {0x401100: ["_c", "_d"]}, ["_e"],
                                 low=0x401000, high=0x402000)
    assert result["matched"] == 3
    assert result["exact"] == 1
    assert result["within_0x100"] == 2
    assert result["missing"] == 1
    assert result["folded_names"] == 2
    assert result["min_delta"] == 0
    assert result["max_delta"] == 0xE0
    assert result["largest_steps"][0]["step"] == 0xDC
