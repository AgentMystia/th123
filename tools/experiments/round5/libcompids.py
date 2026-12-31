"""List the @comp.id (prodid<<16 | build) of every member of COFF archives: libcompids.py <lib>..."""
import struct
import sys
from collections import Counter


def members(data: bytes):
    names = b""
    pos = 8
    while pos + 60 <= len(data):
        header = data[pos:pos + 60]
        size = int(header[48:58])
        raw = header[:16].decode("latin-1").rstrip()
        body = data[pos + 60:pos + 60 + size]
        if raw == "//":
            names = body
        elif raw != "/" and body[:4] != b"\0\0\0\0" and body[:2] == b"\x4c\x01":
            if raw.startswith("/") and raw[1:].isdigit():
                off = int(raw[1:])
                name = names[off:names.index(b"\0", off)].decode("latin-1")
            else:
                name = raw.rstrip("/")
            yield name, body
        pos += 60 + size + (size & 1)


def comp_id(obj: bytes) -> int | None:
    machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", obj, 0)
    if optsz or symptr == 0:
        return None
    strings = obj[symptr + nsym * 18:]
    for i in range(nsym):
        off = symptr + i * 18
        raw, value, secnum, typ, storage, naux = struct.unpack_from("<8sIHHBB", obj, off)
        zeroes = int.from_bytes(raw[:4], "little")
        if zeroes == 0:
            o = int.from_bytes(raw[:4], "little")
            if o >= 4 and o < len(strings):
                name = strings[o:strings.index(b"\0", o)].decode("latin-1")
            else:
                name = ""
        else:
            name = raw.rstrip(b"\0").decode("latin-1")
        if name == "@comp.id":
            return value
        i += naux
    return None


total = Counter()
for path in sys.argv[1:]:
    data = open(path, "rb").read()
    counts = Counter()
    rows = []
    for name, body in members(data):
        cid = comp_id(body)
        key = f"{cid >> 16:#06x}/{cid & 0xFFFF}" if cid else "none"
        counts[key] += 1
        rows.append((name, key))
    print(f"== {path}: {sum(counts.values())} members, {dict(counts)}")
    for name, key in rows:
        if key.startswith("0x005") or key.startswith("0x000") or key == "none" or "-v" in sys.argv:
            print(f"   {key:14s} {name}")
    total.update(counts)
print("TOTAL", dict(total))
