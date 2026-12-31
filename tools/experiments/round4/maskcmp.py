"""Compare two PE files while masking the time-dependent header fields.

Masked: PE TimeDateStamp (e_lfanew+8), CheckSum (optional header + 64) and the
TimeDateStamp of every IMAGE_DEBUG_DIRECTORY entry (+4, 28 bytes each).
Everything else must be identical for a deterministic build.
"""
import hashlib
import struct
import sys
from pathlib import Path


def mask(data: bytearray) -> dict:
    e = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[e:e + 4] == b"PE\0\0"
    nsec = struct.unpack_from("<H", data, e + 6)[0]
    optsz = struct.unpack_from("<H", data, e + 20)[0]
    opt = e + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    assert magic == 0x10B
    nrva = struct.unpack_from("<I", data, opt + 92)[0]
    dbg_rva = dbg_size = None
    if nrva > 6:
        dbg_rva, dbg_size = struct.unpack_from("<II", data, opt + 96 + 6 * 8)
    sections = []
    sec = opt + optsz
    for i in range(nsec):
        name, vsize, va, rawsize, raw = struct.unpack_from("<8sIIII", data, sec + i * 40)
        sections.append((va, max(vsize, rawsize), raw))
    spots = {"TimeDateStamp": e + 8, "CheckSum": opt + 64}
    masked = dict(spots)
    for label, off in spots.items():
        struct.pack_into("<I", data, off, 0)
    if dbg_rva:
        for va, size, raw in sections:
            if va <= dbg_rva < va + size:
                off = raw + dbg_rva - va
                for i in range(dbg_size // 28):
                    ts = struct.unpack_from("<I", data, off + i * 28 + 4)[0]
                    masked[f"debug[{i}].TimeDateStamp"] = (off + i * 28 + 4, ts)
                    struct.pack_into("<I", data, off + i * 28 + 4, 0)
                break
    return masked


def main() -> int:
    a = bytearray(Path(sys.argv[1]).read_bytes())
    b = bytearray(Path(sys.argv[2]).read_bytes())
    ma = mask(a)
    mb = mask(b)
    print("A", sys.argv[1], len(a), "masked", {k: (hex(v) if isinstance(v, int) else (hex(v[0]), hex(v[1]))) for k, v in ma.items()})
    print("B", sys.argv[2], len(b), "masked", {k: (hex(v) if isinstance(v, int) else (hex(v[0]), hex(v[1]))) for k, v in mb.items()})
    assert ma.keys() == mb.keys(), "different masked field sets"
    for k in ma:
        oa = ma[k] if isinstance(ma[k], int) else ma[k][0]
        ob = mb[k] if isinstance(mb[k], int) else mb[k][0]
        assert oa == ob, f"field {k} at different offsets: {ma[k]} vs {mb[k]}"
    assert len(a) == len(b), f"length differs: {len(a)} vs {len(b)}"
    diff = [i for i in range(len(a)) if a[i] != b[i]]
    print("differing bytes after masking:", len(diff), "first:", [hex(i) for i in diff[:16]])
    print("masked SHA-256 A:", hashlib.sha256(a).hexdigest())
    print("masked SHA-256 B:", hashlib.sha256(b).hexdigest())
    return 1 if diff else 0


if __name__ == "__main__":
    sys.exit(main())
