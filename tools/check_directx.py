"""Rebuild the DirectInput data formats and DirectX GUIDs from the x86 SDK."""

import argparse
import hashlib
import json
import os
import sys
from pathlib import Path
from struct import Struct

from coff import COMDAT, DIR32, SELECT_ANY, Object, Section
from compare import Entry, read_catalogs
from project import DEV, ROOT, catalogs, read_original
from retail import Retail
from runtime import members

# Archive extraction order. The joystick in this program uses DIJOYSTATE.
FORMATS = (
    ("obj/i386/dilib5.obj", "_c_dfDIMouse2"),
    ("obj/i386/dilib2.obj", "_c_dfDIKeyboard"),
    ("obj/i386/dilib3.obj", "_c_dfDIJoystick"),
)
GUID_MEMBER = "obj/i386/dxguid.obj"
GUIDS = {
    "_IID_IDirectSound3DBuffer", "_IID_IDirectSound3DListener", "_IID_IDirectSoundBuffer8",
    "_IID_IDirectSound8", "_CLSID_DirectSound8", "_GUID_SysKeyboard", "_GUID_SysMouse",
    "_GUID_POV", "_GUID_Key", "_GUID_Slider", "_GUID_RzAxis", "_GUID_RyAxis", "_GUID_RxAxis",
    "_GUID_ZAxis", "_GUID_YAxis", "_GUID_XAxis", "_IID_IDirectInput8A", "_CLSID_DirectInput8",
}
FORMAT = Struct("<6I")  # DIDATAFORMAT
POINTER = Struct("<I")
OBJECT_SIZE = 16  # DIOBJECTDATAFORMAT


def raw_members(path: Path, digest: str, names: set[str]) -> dict[str, bytes]:
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != digest:
        raise ValueError(f"{path} does not match the April 2007 x86 SDK")
    selected = {}
    for name, data in members(raw):
        if name in names:
            if name in selected:
                raise ValueError(f"duplicate SDK member {name}")
            selected[name] = data
    if selected.keys() != names:
        raise ValueError(f"missing SDK member in {path}")
    return selected


def load_members(path: Path, digest: str, names: set[str]) -> dict[str, Object]:
    return {key: Object.parse(raw) for key, raw in raw_members(path, digest, names).items()}


def guid_table(obj: Object, base: int) -> tuple[dict[str, int], bytes]:
    # COMDATs retained after /OPT:REF follow section order in dxguid.obj.
    data = bytearray()
    addresses = {}
    for symbol, section in sorted(obj.definitions(), key=lambda item: item[0].section):
        if symbol.name not in GUIDS:
            continue
        if (symbol.name in addresses or not symbol.external or symbol.offset
                or section.name != ".rdata" or len(section.data) != 16 or section.relocations
                or not section.flags & COMDAT or section.selection != SELECT_ANY):
            raise ValueError(f"invalid GUID definition for {symbol.name}")
        addresses[symbol.name] = base + len(data)
        data.extend(section.data)
    if addresses.keys() != GUIDS:
        raise ValueError("incomplete DirectX GUID table")
    return addresses, bytes(data)


def place_objects(section: Section, addresses: dict[str, int]) -> bytes:
    """Only the leading pguid of each object can have an absolute fixup."""
    data = bytearray(section.data)
    pending = {rel.offset: rel for rel in section.relocations}
    if len(pending) != len(section.relocations) or len(data) % OBJECT_SIZE:
        raise ValueError("duplicate relocation or partial DirectInput object")
    for offset in range(0, len(data), OBJECT_SIZE):
        if POINTER.unpack_from(data, offset)[0]:
            raise ValueError("nonzero DirectInput GUID addend")
        rel = pending.pop(offset, None)
        if rel is None:  # Buttons can have a null pguid.
            continue
        target = rel.target
        if (rel.kind != DIR32 or target.section or target.offset or not target.external
                or target.name not in addresses):
            raise ValueError(f"invalid DirectInput GUID relocation for {target.name}")
        POINTER.pack_into(data, offset, addresses[target.name])
    if pending:
        raise ValueError("misplaced DirectInput GUID relocation")
    return bytes(data)


def format_sections(obj: Object, name: str, objects_va: int) -> tuple[int, bytes, Section]:
    definitions = [(s, t) for s, t in obj.definitions() if s.name == name]
    if len(definitions) != 1:
        raise ValueError(f"expected one definition of {name}")
    symbol, header = definitions[0]
    if (not symbol.external or header.name != ".rdata" or len(header.relocations) != 1
            or symbol.offset + FORMAT.size != len(header.data)):
        raise ValueError(f"invalid DIDATAFORMAT section for {name}")
    size, stride, _, _, count, addend = FORMAT.unpack_from(header.data, symbol.offset)
    rel, = header.relocations
    target = rel.target
    table = obj.sections.get(target.section)
    if (size != FORMAT.size or stride != OBJECT_SIZE or not count or addend
            or rel.kind != DIR32 or rel.offset != len(header.data) - POINTER.size
            or target.offset or target.external or table is None or table.name != ".text"
            or len(table.data) != count * stride):
        raise ValueError(f"invalid DirectInput object table for {name}")
    # Keep the local DiGenreDeviceOrder array preceding each DIDATAFORMAT.
    data = bytearray(header.data)
    POINTER.pack_into(data, rel.offset, objects_va)
    return symbol.offset, bytes(data), table


def rebuild(formats: dict[str, Object], guids: Object, entries: dict[str, Entry],
            text_va: int, rdata_va: int) -> tuple[bytes, bytes]:
    tables = []
    headers = bytearray()
    addresses = {}
    cursor = text_va
    for member, name in FORMATS:
        # The x86 SDK aligns its .text contributions to 16 and .rdata to 8.
        if cursor % 16:
            raise ValueError("misaligned DirectInput object table")
        headers.extend(bytes(-(rdata_va + len(headers)) % 8))
        offset, data, table = format_sections(formats[member], name, cursor)
        addresses[name] = rdata_va + len(headers) + offset
        headers.extend(data)
        tables.append(table)
        cursor += len(table.data)
    guid_addresses, guid_data = guid_table(guids, rdata_va + len(headers))
    addresses.update(guid_addresses)
    for name, address in addresses.items():
        if name in entries and entries[name].address != address:
            raise ValueError(f"{name} disagrees with the catalog address")
    objects = b"".join(place_objects(table, guid_addresses) for table in tables)
    return objects, bytes(headers) + guid_data


def verify_span(name: str, data: bytes, span: dict, image: Retail | None) -> None:
    start = int(span["address"], 16)
    if len(data) != span["size"]:
        raise ValueError(f"wrong DirectX {name} length")
    if image is not None:
        expected = image.read(start, len(data), code=name == ".text")
        if data != expected:
            offset = next(i for i, pair in enumerate(zip(data, expected)) if pair[0] != pair[1])
            raise ValueError(f"DirectX {name} differs from the original at {start + offset:08x}")
    if hashlib.sha256(data).hexdigest() != span["sha256"]:
        raise ValueError(f"DirectX {name} does not match the verified snapshot")


def check(snapshot: bool) -> None:
    config = json.loads((ROOT / "config/directx.json").read_text(encoding="utf-8"))
    sdk = Path(os.environ.get("TH123_DXSDK_LIB", DEV / "tools/dxsdk-apr2007/lib"))
    formats = load_members(sdk / "dinput8.lib", config["dinput8.lib"], {member for member, _ in FORMATS})
    guids = load_members(sdk / "dxguid.lib", config["dxguid.lib"], {GUID_MEMBER})
    text, rdata = rebuild(formats, guids[GUID_MEMBER], read_catalogs(catalogs()[1]),
                          int(config[".text"]["address"], 16), int(config[".rdata"]["address"], 16))
    image = None if snapshot else Retail(read_original())
    verify_span(".text", text, config[".text"], image)
    verify_span(".rdata", rdata, config[".rdata"], image)
    source = "snapshot" if snapshot else "original and snapshot"
    print(f"DirectX data verified against {source}: {len(text) // OBJECT_SIZE} objects, "
          f"{len(FORMATS)} formats, {len(GUIDS)} GUIDs, {len(text) + len(rdata)} bytes")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--snapshot", action="store_true", help="verify without reading the original EXE")
    try:
        check(parser.parse_args().snapshot)
    except (OSError, KeyError, ValueError) as error:
        print(f"check-directx: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
