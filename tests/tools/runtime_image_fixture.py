"""Create a minimal three-section PE32 image for the CRT data checks."""

from struct import pack_into


def empty_image(base, dll=False, readonly_size=512):
    data = bytearray(1536 + readonly_size)
    data[:2] = b"MZ"
    pack_into("<I", data, 0x3c, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    pack_into("<HHIIIHH", data, 0x84, 0x14c, 3, 0, 0, 0, 224, 0x2102 if dll else 0x102)
    pack_into("<H", data, 0x98, 0x10b)
    pack_into("<III", data, 0x98 + 28, base, 4096, 512)
    pack_into("<II", data, 0x98 + 56, 16384, 512)
    offset = 512
    for i, (name, flags, size) in enumerate([
        (b".text", 0x60000020, 512),
        (b".rdata", 0x40000040, readonly_size),
        (b".data", 0xc0000040, 512),
    ]):
        pack_into("<8sIIIIIIHHI", data, 0x178 + 40 * i, name, size,
                  4096 * (i + 1), size, offset, 0, 0, 0, 0, flags)
        offset += size
    return data
