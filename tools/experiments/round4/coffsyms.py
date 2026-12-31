"""List COFF symbols (name, section, value, storage class) of an archive member."""
import struct
import sys


def members(data: bytes):
    assert data[:8] == b"!<arch>\n"
    pos = 8
    while pos + 60 <= len(data):
        header = data[pos:pos + 60]
        size = int(header[48:58])
        name = header[:16].decode("latin-1").strip()
        body = data[pos + 60:pos + 60 + size]
        if name in ("//", "/"):
            # extended names or symbol index: yield with body for name resolution
            yield name, body, None
        else:
            if name.startswith("/") and name[1:].isdigit():
                pass
            yield name, body, data
        pos += 60 + size + (size & 1)


def long_names(data: bytes):
    for name, body, _ in members(data):
        if name == "//":
            return body
    return b""


def main():
    path, wanted = sys.argv[1], set(sys.argv[2:])
    data = open(path, "rb").read()
    names = long_names(data)
    pos = 8
    while pos + 60 <= len(data):
        header = data[pos:pos + 60]
        size = int(header[48:58])
        raw = header[:16].decode("latin-1").rstrip()
        body = data[pos + 60:pos + 60 + size]
        if raw.startswith("/") and raw[1:].isdigit():
            off = int(raw[1:])
            member = names[off:names.index(b"\0", off)].decode("latin-1")
        else:
            member = raw.rstrip("/")
        if member.endswith(".obj") and (not wanted or any(member.endswith(w) for w in wanted)):
            parse(body, member)
        pos += 60 + size + (size & 1)


def parse(obj: bytes, member: str):
    machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", obj, 0)
    sections = []
    for i in range(nsec):
        name, vsize, va, rawsize, rawptr, relptr, nrel, _ = struct.unpack_from("<8sIIIIIIH", obj, 20 + optsz + i * 40)
        sections.append((name.rstrip(b"\0").decode(), va, vsize, rawsize, nrel))
    strings = obj[symptr + nsym * 18:]
    for i in range(nsym):
        off = symptr + i * 18
        raw, value, secnum, typ, storage, naux = struct.unpack_from("<8sIHHBB", obj, off)
        zeroes = int.from_bytes(raw[:4], "little")
        if zeroes == 0:
            o = int.from_bytes(raw[:4], "little")
            name = strings[o:strings.index(b"\0", o)].decode("latin-1")
        else:
            name = raw.rstrip(b"\0").decode("latin-1")
        if secnum > 0 and typ == 0x20:
            sname, va, vsize, rawsize, nrel = sections[secnum - 1]
            print(f"{member:22s} {name[:60]:60s} sec {secnum:2d} ({sname:10s}) value {value:#06x} storage {storage:3d} aux {naux}  [{rawsize} bytes, {nrel} relocs]")
        i += naux


if __name__ == "__main__":
    main()
