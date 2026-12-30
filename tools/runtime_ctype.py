"""Verify the retained VC8 character tables without counting the discarded getters."""

from collections.abc import Mapping
from pathlib import Path
from struct import pack, unpack_from

from coff import (
    CODE, COMDAT, DIR32, INITIALIZED, SELECT_NODUPLICATES, UNINITIALIZED, Object, Symbol,
)
from compare import Entry
from runtime_image import LinkedImage

MEMBER = "build/intel/mt_obj/ctype.obj"
OWNER = "libcmt:ctype.obj"
TABLES = {"___newctype": 0, "__wctype": 768, "___newclmap": 1288, "___newcumap": 1672}
POINTERS = {"__pctype": 0, "__pwctype": 4}
GETTERS = {"___pctype_func", "___pwctype_func"}
TARGETS = (("___newctype", 256), ("__wctype", 2))


def check_pointers(obj: Object, labels: Mapping[str, int],
                   entries: dict[str, Entry]) -> frozenset[Symbol]:
    """The ordinary public-table checks already cover the read-only section."""
    names = TABLES.keys() | POINTERS.keys() | GETTERS
    symbols = [s for s, _ in obj.definitions()]
    defined = {s.name: s for s in symbols}
    if (labels != TABLES or defined.keys() != names or len(symbols) != len(names)
            or any(not s.external or s.static or s.fallback for s in defined.values())):
        raise ValueError("unexpected character table labels")
    readonly = defined["___newctype"].section
    writable = defined["__pctype"].section
    code = {defined[key].section for key in GETTERS}
    live = {i for i, section in obj.sections.items()
            if not section.name.startswith(".debug$") and section.name != ".drectve"}
    if (len(code) != 2 or len(live) != 4 or live != code | {readonly, writable}
            or obj.sections[readonly].name != ".rdata" or len(obj.sections[readonly].data) != 2056
            or obj.sections[readonly].relocations):
        raise ValueError("unexpected character table sections")
    for key in GETTERS:
        symbol = defined[key]
        section = obj.sections[symbol.section]
        if (key in entries or symbol.offset or not symbol.is_function
                or section.name != ".text" or not section.data
                or section.flags & (COMDAT | CODE) != COMDAT | CODE
                or section.selection != SELECT_NODUPLICATES):
            raise ValueError(f"expected a discardable character table getter {key}")
    section = obj.sections[writable]
    if (section.name != ".data" or not section.flags & INITIALIZED
            or section.flags & (COMDAT | CODE | UNINITIALIZED)
            or len(section.data) != 8 or len(section.relocations) != 2):
        raise ValueError("invalid character pointer table")
    base = entries.get("__pctype")
    for key, offset in POINTERS.items():
        symbol, entry = defined[key], entries.get(key)
        kind, size = ("literal", 8) if not offset else ("reference", 0)
        if (symbol.section != writable or symbol.offset != offset or symbol.is_function
                or not entry or entry.prefix or entry.kind != kind or entry.size != size
                or entry.module != "runtime" or entry.symbol != key
                or not base or entry.address != base.address + offset):
            raise ValueError(f"invalid character pointer label {key}")
    for i, rel in enumerate(sorted(section.relocations, key=lambda r: r.offset)):
        name, addend = TARGETS[i]
        if (rel.kind != DIR32 or rel.offset != 4 * i or rel.target != defined[name]
                or unpack_from("<I", section.data, rel.offset)[0] != addend):
            raise ValueError(f"incorrect character pointer to {name}")
    return frozenset(defined[name] for name in POINTERS)


def check_link(path: Path, image: Path | None, providers: dict[str, str], obj: Object) -> None:
    if image is None:
        raise ValueError("character tables require a linked image")
    linked = LinkedImage(image)
    labels = TABLES.keys() | POINTERS.keys()
    public = False
    locations = {}
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Address", "Publics", "by", "Value"]:
            public = True
        elif fields == ["Static", "symbols"]:
            public = False
        elif len(fields) >= 2 and fields[1] in GETTERS:
            raise ValueError(f"unexpected linked character table getter {fields[1]}")
        elif len(fields) >= 2 and fields[1] in labels:
            key = fields[1]
            if not public or key in locations or fields[3:] != [OWNER] or providers.get(key) != OWNER:
                raise ValueError(f"invalid character table owner for {key}")
            name, size, offset = ((b".rdata", 2056, TABLES[key]) if key in TABLES
                                  else (b".data", 8, POINTERS[key]))
            va, pos = linked.locate(fields[0], name, size - offset)
            if fields[2].lower() != f"{va:08x}":
                raise ValueError(f"incorrect linked character table address for {key}")
            locations[key] = va, pos
    if locations.keys() != labels:
        raise ValueError("missing character table labels")
    for group in (TABLES, POINTERS):
        if len({(locations[key][0] - delta, locations[key][1] - delta)
                for key, delta in group.items()}) != 1:
            raise ValueError("inconsistent character table offsets")
    data, = [s.data for s in obj.sections.values() if s.name == ".rdata"]
    pos = locations["___newctype"][1]
    if linked.data[pos:pos + len(data)] != data:
        raise ValueError("incorrect linked character tables")
    pointers = pack("<II", *(locations[key][0] + addend for key, addend in TARGETS))
    pos = locations["__pctype"][1]
    if linked.data[pos:pos + 8] != pointers:
        raise ValueError("incorrect linked character pointers")
    print(f"Verified character tables and both pointers in {path.name}")
