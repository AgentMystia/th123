"""Minimal MSF 7.0 reader/writer for the PDB stream's GUID and Age.

usage: pdbtool.py show <pdb> | patch <pdb> <guid-hex> <age> | rsds <exe>
"""
import struct, sys
from pathlib import Path


def read(path):
    raw = bytearray(Path(path).read_bytes())
    assert raw[:0x1e].startswith(b"Microsoft C/C++ MSF 7.00"), raw[:0x20]
    block, free, count, dirbytes, _res, dirmap = struct.unpack_from("<6I", raw, 0x20)
    nblocks = (dirbytes + block - 1) // block
    blocks = struct.unpack_from(f"<{nblocks}I", raw, dirmap * block)
    directory = b"".join(bytes(raw[b * block:(b + 1) * block]) for b in blocks)[:dirbytes]
    streams, offset = [], 4
    (total,) = struct.unpack_from("<I", directory, 0)
    sizes = struct.unpack_from(f"<{total}I", directory, 4)
    offset = 4 + 4 * total
    for size in sizes:
        if size == 0xFFFFFFFF:
            streams.append((b"", []))
            continue
        n = (size + block - 1) // block
        nums = struct.unpack_from(f"<{n}I", directory, offset)
        offset += 4 * n
        data = b"".join(bytes(raw[b * block:(b + 1) * block]) for b in nums)[:size]
        streams.append((data, list(nums)))
    return raw, block, streams


def show(path):
    raw, block, streams = read(path)
    data, nums = streams[1]
    version, signature, age = struct.unpack_from("<3I", data, 0)
    guid = data[12:28]
    print(f"{path}: block {block:#x} streams {len(streams)} PDB stream blocks {nums} "
          f"version {version:#x} signature {signature:#x} age {age} guid {guid.hex()}")
    return raw, block, streams


def patch(path, guid_hex, age):
    raw, block, streams = read(path)
    data, nums = streams[1]
    assert len(guid_hex) == 32
    raw[0:0] = b""
    base = nums[0] * block
    raw[base + 8:base + 12] = struct.pack("<I", age)
    raw[base + 12:base + 28] = bytes.fromhex(guid_hex)
    Path(path).write_bytes(bytes(raw))
    print(f"patched {path}: age {age} guid {guid_hex}")


def rsds(path):
    raw = Path(path).read_bytes()
    e_lfanew = struct.unpack_from("<I", raw, 0x3C)[0]
    opt = e_lfanew + 4 + 20
    debug_rva, debug_size = struct.unpack_from("<II", raw, opt + 96 + 6 * 8)
    nsec = struct.unpack_from("<H", raw, e_lfanew + 6)[0]
    table = opt + struct.unpack_from("<H", raw, e_lfanew + 20)[0]
    off = None
    for i in range(nsec):
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", raw, table + 40 * i + 8)
        if vaddr <= debug_rva < vaddr + max(vsize, rawsize):
            off = rawptr + debug_rva - vaddr
            break
    assert off is not None, "debug directory is outside every section"
    for i in range(debug_size // 28):
        _, _, _, _, typ, size, rva, ptr = struct.unpack_from("<IIHHIIII", raw, off + 28 * i)
        data = raw[ptr:ptr + size]
        if typ == 2 and data[:4] == b"RSDS":
            guid = data[4:20]
            (age,) = struct.unpack_from("<I", data, 20)
            print(f"{path}: debug dir rva {debug_rva:#x} size {debug_size:#x}; RSDS at {rva:#x}/{ptr:#x} size {size:#x} "
                  f"guid {guid.hex()} age {age} path bytes {data[24:].hex()} "
                  f"path {data[24:].split(b'\0')[0].decode('utf-8', 'replace')!r}")
        else:
            print(f"{path}: debug entry type {typ} size {size:#x}")


if __name__ == "__main__":
    if sys.argv[1] == "show":
        show(sys.argv[2])
    elif sys.argv[1] == "patch":
        patch(sys.argv[2], sys.argv[3], int(sys.argv[4]))
    elif sys.argv[1] == "rsds":
        rsds(sys.argv[2])
