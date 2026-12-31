"""Give an MSF 7.0 PDB the declared GUID and Age so that LINK reuses them.

LINK keeps the GUID of an existing PDB and increments its Age on every
`/DEBUG` link.  The CodeView record in the image therefore carries the GUID
and Age of the PDB that was present before the final link.  This module
reads the stream directory of the PDB LINK wrote, rewrites the GUID and Age
of its first stream and leaves every other byte untouched.
"""

from struct import pack, unpack_from

MAGIC = b"Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0"
PDB_STREAM = 1


def streams(raw: bytes) -> list[tuple[bytes, list[int]]]:
    """Return (data, block numbers) of every stream of an MSF 7.0 file."""
    if len(raw) < 0x38 or raw[:len(MAGIC)] != MAGIC:
        raise ValueError("not an MSF 7.0 program database")
    block, _free, _count, directory_size, _reserved, directory_map = unpack_from("<6I", raw, 0x20)
    if block < 0x20 or block & (block - 1) or not 0 < directory_size <= len(raw):
        raise ValueError("invalid MSF block size or directory length")
    count = (directory_size + block - 1) // block
    if directory_map * block + 4 * count > len(raw):
        raise ValueError("MSF directory block map is outside the file")
    blocks = unpack_from(f"<{count}I", raw, directory_map * block)
    directory = b"".join(raw[b * block:(b + 1) * block] for b in blocks)[:directory_size]
    (total,) = unpack_from("<I", directory, 0)
    if 4 + 4 * total > len(directory):
        raise ValueError("MSF stream count exceeds the directory")
    sizes = unpack_from(f"<{total}I", directory, 4)
    result, offset = [], 4 + 4 * total
    for size in sizes:
        if size == 0xFFFFFFFF:
            result.append((b"", []))
            continue
        numbers = (size + block - 1) // block
        if offset + 4 * numbers > len(directory):
            raise ValueError("MSF stream blocks exceed the directory")
        nums = list(unpack_from(f"<{numbers}I", directory, offset))
        offset += 4 * numbers
        for num in nums:
            if (num + 1) * block > len(raw):
                raise ValueError("MSF stream block is outside the file")
        result.append((b"".join(raw[n * block:(n + 1) * block] for n in nums)[:size], nums))
    return result


def guid_age(raw: bytes) -> tuple[bytes, int]:
    """Return the GUID bytes and Age stored in the PDB stream."""
    data, _ = streams(raw)[PDB_STREAM]
    if len(data) < 28:
        raise ValueError("PDB stream is too short for a GUID")
    (age,) = unpack_from("<I", data, 8)
    return data[12:28], age


def with_guid_age(raw: bytes, guid: bytes, age: int) -> bytes:
    """Return the file with the PDB stream's GUID and Age replaced."""
    if len(guid) != 16:
        raise ValueError("a GUID is 16 bytes")
    if not 1 <= age < 0xFFFFFFFF:
        raise ValueError("the Age must be a positive DWORD")
    block = unpack_from("<I", raw, 0x20)[0]
    _, numbers = streams(raw)[PDB_STREAM]
    data = bytearray(raw)
    first = numbers[0] * block
    data[first + 8:first + 12] = pack("<I", age)
    data[first + 12:first + 28] = guid
    return bytes(data)
