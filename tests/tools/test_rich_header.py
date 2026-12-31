"""Synthetic coverage for the Rich header decoder."""

from struct import pack

import pytest

import rich_header


KEY = 0x1F9B7E35


def make_rich(entries, *, key=KEY, pad=0, tail=None, e_lfanew=0x80, align=True):
    """Build a DOS header carrying the given (prodid, build, count) entries."""
    words = [rich_header.DANS, 0, 0, 0]
    for prodid, build, count in entries:
        words += [(prodid << 16) | build, count]
    words += [0] * pad
    if tail is not None:
        words += list(tail)
    body = bytearray(b"".join(pack("<I", word ^ key) for word in words))
    body += b"Rich" + pack("<I", key)
    rich_at = 0x40 + len(body) - 8
    if not align:
        body.insert(0, 0)
    data = bytearray(b"MZ" + bytes(0x3A) + pack("<I", e_lfanew))
    data += bytes(0x40 - len(data))
    data += body
    data += bytes(max(0, e_lfanew - len(data)))
    data += b"PE\0\0" + bytes(0x40)
    return bytes(data), rich_at


def test_decode_lists_entries_and_totals_in_file_order():
    raw, rich_at = make_rich([(0x6D, 50727, 3), (0x6E, 50727, 2), (0x6D, 50727, 5)], pad=2)
    header = rich_header.decode(raw)
    assert header["key"] == KEY
    assert header["dans_offset"] == 0x40
    assert header["rich_offset"] == rich_at == 0x70
    assert header["e_lfanew"] == 0x80
    assert header["padding_words"] == 2
    assert [(e["prodid"], e["build"], e["count"]) for e in header["entries"]] == [
        (0x6D, 50727, 3), (0x6E, 50727, 2), (0x6D, 50727, 5)]
    assert header["totals"] == [
        {"prodid": 0x6D, "build": 50727, "count": 8},
        {"prodid": 0x6E, "build": 50727, "count": 2}]
    assert header["objects"] == 10


def test_decode_accepts_a_dos_header_without_padding():
    raw, _ = make_rich([(1, 0, 180), (0x6D, 50727, 178), (0x6E, 50727, 651), (0x72, 50727, 9)],
                       pad=1)
    header = rich_header.decode(raw)
    assert header["entry_count"] == 4
    assert header["padding_words"] == 1
    assert header["totals"][0] == {"prodid": 1, "build": 0, "count": 180}


def test_decode_rejects_nonzero_reserved_words():
    raw, _ = make_rich([(1, 0, 1)])
    raw = bytearray(raw)
    raw[0x44:0x48] = pack("<I", 1 ^ KEY)
    with pytest.raises(ValueError, match="reserved words"):
        rich_header.decode(bytes(raw))


def test_compare_reports_only_kinds_whose_count_differs():
    expected, _ = make_rich([(1, 0, 201), (0x6D, 50727, 178), (0x6E, 50727, 328), (0x72, 50727, 42)])
    actual, _ = make_rich([(0x6D, 50727, 178), (0x6E, 50727, 651), (0x72, 50727, 9), (1, 0, 180)])
    result = rich_header.compare(rich_header.decode(expected), rich_header.decode(actual))
    assert result["identical"] is False
    assert result["totals_identical"] is False
    assert result["expected_objects"] == 749 and result["actual_objects"] == 1018
    assert result["differences"] == [
        {"prodid": 1, "build": 0, "expected": 201, "actual": 180, "difference": -21},
        {"prodid": 0x6E, "build": 50727, "expected": 328, "actual": 651, "difference": 323},
        {"prodid": 0x72, "build": 50727, "expected": 42, "actual": 9, "difference": -33},
    ]
    assert [row["count"] for row in rich_header.decode(expected)["totals"]] == [201, 178, 328, 42]
    assert result["kinds"][1] == {"prodid": 0x6D, "build": 50727,
                                  "expected": 178, "actual": 178, "difference": 0}


def test_compare_keeps_entry_order_distinct_from_totals():
    expected, _ = make_rich([(1, 0, 1), (2, 0, 1)])
    actual, _ = make_rich([(2, 0, 1), (1, 0, 1)])
    result = rich_header.compare(rich_header.decode(expected), rich_header.decode(actual))
    assert result["totals_identical"] and not result["identical"]
    assert result["differences"] == []


@pytest.mark.parametrize("raw", [
    b"MZ" + bytes(0x3A) + pack("<I", 0x40) + bytes(0x10),
    b"MZ" + bytes(0x3A) + pack("<I", 0x1000),
    b"",
    make_rich([(1, 0, 1)], tail=[0x1234])[0],
    make_rich([(1, 0, 1)], key=0)[0],
    make_rich([(1, 0, 1)], align=False)[0],
])
def test_decode_rejects_missing_or_malformed_headers(raw):
    with pytest.raises(ValueError):
        rich_header.decode(raw)
