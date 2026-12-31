"""Synthetic coverage for the complete-file difference report."""

from pathlib import Path
from struct import pack

import pefile
import pytest

import diff_exe


def make_pe(sections=((".text", 0x1000, 0x200, b"\x90" * 0x200),
                      (".rdata", 0x2000, 0x400, b"\xcc" * 0x200)),
            *, entry=0x1000, image_size=0x3000, directories=None, extra=b"",
            timestamp=0) -> bytes:
    optional = pack(
        "<HBBIIIIII", 0x10B, 8, 0, 0x200, 0x200, 0, entry, 0x1000, 0x2000,
    ) + pack("<IIIHHHHHH", 0x400000, 0x1000, 0x200, 4, 0, 0, 0, 4, 0) + pack(
        "<IIII", 0, image_size, 0x200, 0
    ) + pack("<HH", 2, 0) + pack(
        "<IIIIII", 0x100000, 0x1000, 0x100000, 0x1000, 0, 16
    )
    assert len(optional) == 0xE0 - 16 * 8
    dirs = directories or [(0, 0)] * 16
    optional += b"".join(pack("<II", *d) for d in dirs)
    header = pack("<HHIIIHH", 0x14C, len(sections), timestamp, 0, 0, 0xE0, 0x102)
    table = b""
    for name, rva, offset, body in sections:
        table += pack("<8sIIIIIIHHI", name.encode(), len(body), rva, 0x200, offset,
                      0, 0, 0, 0, 0x60000020)
    stub = b"MZ" + bytes(0x3A) + pack("<I", 0x80)
    stub += bytes(0x80 - len(stub))
    data = bytearray(stub + b"PE\0\0" + header + optional + table)
    data += bytes(0x200 - len(data))
    for _, _, offset, body in sections:
        data += bytes(offset - len(data))
        data += body
    return bytes(data) + extra


def test_ranges_cover_the_whole_file():
    assert diff_exe.difference_ranges(b"", b"") == []
    assert diff_exe.difference_ranges(b"same", b"same") == []
    assert diff_exe.difference_ranges(b"abc", b"abC") == [(2, 3)]
    assert diff_exe.difference_ranges(b"abCdE", b"aBcde") == [(1, 3), (4, 5)]
    assert diff_exe.difference_ranges(b"ab", b"ab\x00\x00") == [(2, 4)]
    assert diff_exe.difference_ranges(b"ab\x00", b"ab") == [(2, 3)]
    assert diff_exe.difference_ranges(b"abX", b"abY\x00") == [(2, 4)]


def test_byte_report_counts_missing_and_added_bytes():
    report = diff_exe.byte_report(b"ab", b"aB\x00")
    assert report["identical"] is False
    assert report["common_prefix"] == 1
    assert report["first_difference"] == 1
    assert report["differing_bytes"] == 2
    assert report["ranges"] == [{"start": 1, "end": 3, "bytes": 2}]
    same = diff_exe.byte_report(b"abc", b"abc")
    assert same["identical"] and same["common_prefix"] == 3 and same["first_difference"] is None


def test_section_attribution_uses_each_side_section_table():
    expected = make_pe()
    actual = bytearray(expected)
    actual[0x200] = 0xCC  # first .text byte
    actual[0x400] = 0x90  # first .rdata byte
    actual[0x1F0] ^= 1    # header padding
    result, code = diff_exe.report(expected, bytes(actual), Path("expected"), Path("actual"), None)
    assert code == 1
    rows = {row["name"]: row["differing_bytes"] for row in result["sections"]["sections"]}
    assert rows == {"header": 1, ".text": 1, ".rdata": 1}
    ranges = result["attributed_ranges"]
    assert ranges[0]["section"] == "header" and ranges[1]["section"] == ".text"
    assert ranges[1]["va"] == 0x401000 and ranges[2]["va"] == 0x402000
    assert result["structure"]["image_base"] == [0x400000, 0x400000]


def test_section_and_directory_changes_are_reported():
    expected = make_pe()
    actual = make_pe(directories=[(0x1000, 0x10)] + [(0, 0)] * 15, extra=b"tail")
    result, code = diff_exe.report(expected, actual, Path("expected"), Path("actual"), None)
    assert code == 1
    assert result["structure"]["data_directories"] == [
        {"index": 0, "expected": {"rva": 0, "size": 0}, "actual": {"rva": 0x1000, "size": 0x10}}
    ]
    assert result["extra_tail"]["actual"] == len(b"tail")


def test_nearest_symbol_from_map(tmp_path):
    path = tmp_path / "candidate.map"
    path.write_text(" 0001:00001000 _first 00401000 f one.obj\n"
                    " 0001:00002000 _second 00402000 f two.obj\n", encoding="ascii")
    symbols = diff_exe.read_map(path)
    assert symbols == [(0x401000, "_first"), (0x402000, "_second")]
    assert diff_exe.nearest(symbols, 0x401500) == "_first"
    assert diff_exe.nearest(symbols, 0x403000) == "_second"
    assert diff_exe.nearest(symbols, 0x400000) is None


def test_short_file_and_invalid_section_table_fail(tmp_path):
    original = tmp_path / "expected"
    original.write_bytes(make_pe())
    candidate = tmp_path / "actual"
    candidate.write_bytes(b"MZ")
    with pytest.raises(pefile.PEFormatError):
        diff_exe.read_sections(b"MZ")
    report, code = diff_exe.report(original.read_bytes(), b"", original, candidate, None)
    assert report["identical"] is False and report["differing_bytes"] == len(original.read_bytes())


def with_rich(data, entries, key=0x2A9F13C7):
    """Fill the DOS stub of a synthetic image with a Rich header."""
    words = [0x536E6144, 0, 0, 0]
    for prodid, build, count in entries:
        words += [(prodid << 16) | build, count]
    body = b"".join(pack("<I", word ^ key) for word in words) + b"Rich" + pack("<I", key)
    assert len(body) <= 0x40
    return data[:0x40] + body + bytes(0x80 - 0x40 - len(body)) + data[0x80:]


def test_rich_header_counts_are_compared():
    expected = with_rich(make_pe(), [(1, 0, 201), (0x6D, 50727, 178), (0x6E, 50727, 328)])
    actual = with_rich(make_pe(), [(1, 0, 180), (0x6D, 50727, 178), (0x6E, 50727, 651)])
    result, code = diff_exe.report(expected, actual, Path("expected"), Path("actual"), None)
    assert code == 1  # the DanS key differs, so the headers differ byte-wise
    comparison = result["rich"]["comparison"]
    assert comparison["expected_objects"] == 707 and comparison["actual_objects"] == 1009
    assert comparison["differences"] == [
        {"prodid": 1, "build": 0, "expected": 201, "actual": 180, "difference": -21},
        {"prodid": 0x6E, "build": 50727, "expected": 328, "actual": 651, "difference": 323},
    ]
    assert result["rich"]["expected"]["e_lfanew"] == 0x80
    same, code = diff_exe.report(expected, expected, Path("expected"), Path("actual"), None)
    assert code == 0 and same["rich"]["comparison"]["identical"]


def test_rich_header_is_optional_on_both_sides():
    expected = make_pe()
    actual = with_rich(make_pe(), [(1, 0, 1)])
    result, code = diff_exe.report(expected, actual, Path("expected"), Path("actual"), None)
    assert code == 1
    assert "no Rich header" in result["rich"]["expected"]["error"]
    assert result["rich"]["actual"]["objects"] == 1
    assert result["rich"]["comparison"] is None


def test_cli_exit_codes(tmp_path, monkeypatch):
    original = tmp_path / "th123.exe"
    original.write_bytes(make_pe())
    monkeypatch.setattr(diff_exe, "ORIGINAL", tmp_path)
    monkeypatch.setattr(diff_exe, "TARGET", {"file": "th123.exe"})
    monkeypatch.setattr(diff_exe, "read_original", original.read_bytes)
    same = tmp_path / "same.exe"
    same.write_bytes(original.read_bytes())
    result, code = diff_exe.report(original.read_bytes(), same.read_bytes(),
                                   original, same, None)
    assert code == 0
    changed = tmp_path / "changed.exe"
    changed.write_bytes(original.read_bytes()[:-1] + b"\x00")
    result, code = diff_exe.report(original.read_bytes(), changed.read_bytes(),
                                   original, changed, None)
    assert code == 1 and result["first_difference"] == 0x5FF
    assert diff_exe.difference_ranges(b"abc", b"abc") == []
