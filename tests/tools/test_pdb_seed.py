"""Synthetic coverage for the MSF 7.0 GUID and Age rewrite."""

from struct import pack

import pytest

import pdb_seed


def make_msf(block, stream_data, directory_blocks=1):
    """Header in block 0, block map in block 1, directory, then stream blocks."""
    table = bytearray(pack("<I", len(stream_data)))
    cursor = 2 + directory_blocks
    layout = []
    for data in stream_data:
        if data is None:
            layout.append([])
            continue
        count = (len(data) + block - 1) // block
        numbers = list(range(cursor, cursor + count))
        cursor += count
        layout.append(numbers)
    # Every stream size precedes the block lists of every stream.
    table += b"".join(pack("<I", 0xFFFFFFFF if data is None else len(data)) for data in stream_data)
    table += b"".join(b"".join(pack("<I", n) for n in numbers) for numbers in layout)
    used = (len(table) + block - 1) // block
    assert used <= directory_blocks
    header = pdb_seed.MAGIC.ljust(0x20, b"\0") + pack("<6I", block, 0xFFFF, cursor, len(table), 0, 1)
    file = bytearray(header.ljust(block, b"\0"))
    file += pack(f"<{used}I", *range(2, 2 + used))
    file = file.ljust(2 * block, b"\0")
    file += table
    file = file.ljust((2 + directory_blocks) * block, b"\0")
    for data in stream_data:
        if data is not None:
            file += data.ljust(((len(data) + block - 1) // block) * block, b"\0")
    return bytes(file)


def pdb_stream(version, signature, age, guid):
    return pack("<III", version, signature, age) + guid + b"trailing stream bytes"


def test_streams_follow_the_block_map_and_directory():
    guid = bytes(range(16))
    raw = make_msf(0x40, [b"toc", pdb_stream(0x1312E94, 0x6B364F3A, 3, guid), None, b"x" * 0x80])
    parsed = pdb_seed.streams(raw)
    assert [data for data, _ in parsed] == [b"toc", pdb_stream(0x1312E94, 0x6B364F3A, 3, guid), b"", b"x" * 0x80]
    assert parsed[0][1] == [3] and parsed[1][1] == [4] and parsed[3][1] == [5, 6]
    assert pdb_seed.guid_age(raw) == (guid, 3)


def test_guid_age_rewrite_touches_only_twenty_bytes():
    guid = bytes(range(16))
    raw = make_msf(0x80, [b"", pdb_stream(1, 2, 1, guid)])
    target = bytes.fromhex("e33e5e8a21607e4fa43534ac42a230b7")
    patched = pdb_seed.with_guid_age(raw, target, 5)
    assert pdb_seed.guid_age(patched) == (target, 5)
    assert len(patched) == len(raw)
    first = pdb_seed.streams(raw)[1][1][0] * 0x80
    changed = [i for i, (a, b) in enumerate(zip(raw, patched)) if a != b]
    assert len(patched) == len(raw)
    assert changed == [first + 8, *range(first + 12, first + 28)]


@pytest.mark.parametrize("raw", [b"", b"MZ" + bytes(100), pdb_seed.MAGIC + bytes(0x18)])
def test_invalid_files_are_rejected(raw):
    with pytest.raises(ValueError):
        pdb_seed.streams(raw)


def test_block_map_and_stream_blocks_must_be_inside_the_file():
    raw = bytearray(make_msf(0x40, [b"toc", pdb_stream(1, 2, 1, bytes(16))]))
    broken = bytearray(raw)
    broken[0x34:0x38] = pack("<I", 0x10000)  # block map far outside
    with pytest.raises(ValueError, match="outside"):
        pdb_seed.streams(bytes(broken))
    with pytest.raises(ValueError, match="16 bytes"):
        pdb_seed.with_guid_age(raw, bytes(8), 1)
    with pytest.raises(ValueError, match="Age"):
        pdb_seed.with_guid_age(raw, bytes(16), 0)
