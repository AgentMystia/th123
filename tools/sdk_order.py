"""Offer intact VC8 import members to LINK in a reviewed order."""

import re
from pathlib import Path
from struct import pack, unpack_from

from check_imports import SHORT_IMPORT, Import, Tables, short_import
from import_layout import assemble
from import_thunks import ImportLibrary, slot_addresses
from runtime import members


def check_index(archive: bytes, dll: str, library: ImportLibrary) -> None:
    """Both public names must already select the same record in the SDK archive."""
    if (archive[:8] != b"!<arch>\n" or archive[8:24].rstrip() != b"/"
            or not archive[56:66].strip().isdigit()):
        raise ValueError(f"invalid SDK archive index for {dll}")
    table = archive[68:68 + int(archive[56:66])]
    count = int.from_bytes(table[:4], "big")
    names = table[4 + 4 * count:].split(b"\0")
    if not count or len(names) != count + 1 or names[-1] or len(set(names)) != count + 1:
        raise ValueError(f"invalid SDK symbol index for {dll}")
    indices = dict(zip(names[:-1], unpack_from(f">{count}I", table, 4)))
    for item, symbol in library.symbols.items():
        key = symbol.encode("ascii")
        offset = indices.get(key)
        body = library.records[item]
        if (not offset or offset != indices.get(b"__imp_" + key)
                or archive[offset:offset + 16].rstrip() != dll.encode("ascii") + b"/"
                or archive[offset + 48:offset + 58].strip() != str(len(body)).encode("ascii")
                or archive[offset + 60:offset + 60 + len(body)] != body):
            raise ValueError(f"incorrect SDK index for {symbol} in {dll}")


def member(label: bytes, body: bytes) -> bytes:
    """One COFF library header with no timestamp, file metadata or long name."""
    fields = b"0".ljust(12) + b" " * 12 + b"0".ljust(8)
    size = str(len(body)).encode("ascii").ljust(10)
    return label.ljust(16) + fields + size + b"`\n" + body + (b"\n" if len(body) % 2 else b"")


def import_archive(dll: str, library: ImportLibrary, item: Import) -> bytes:
    """Index both spellings of one short import without creating a reference to either."""
    if not re.fullmatch(r"[a-zA-Z0-9_]{1,11}\.dll", dll):
        raise ValueError(f"expected short SDK member name: {dll}")
    raw = library.records[item]
    name = library.symbols[item].encode("ascii")
    if short_import(raw) != (dll, item) or raw[SHORT_IMPORT.size:].split(b"\0", 1)[0] != name:
        raise ValueError(f"changed SDK member for {dll}: {item}")
    # Both linker members point at the same untouched record. The first has a
    # big-endian offset per symbol, the second has a sorted list of 1-based
    # member indices into a little-endian array of offsets.
    names = b"".join(key + b"\0" for key in sorted((name, b"__imp_" + name)))

    def header(offset: int) -> bytes:
        first = pack(">III", 2, offset, offset) + names
        second = pack("<IIIHH", 1, offset, 2, 1, 1) + names
        return b"!<arch>\n" + member(b"/", first) + member(b"/", second)

    return header(len(header(0))) + member(dll.encode("ascii") + b"/", raw)


def ordered_libraries(work: Path, sources: dict[str, Path], providers: dict[str, ImportLibrary],
                      groups: dict[str, tuple[Import, ...]], order: dict) -> list[Path]:
    """Keep the full libraries last for their descriptors and normal archive search."""
    if (not groups or not isinstance(order, dict) or list(order) != list(groups)
            or list(sources) != list(groups) or providers.keys() != groups.keys()):
        raise ValueError("unexpected SDK library order")
    paths = []
    for dll, slots in groups.items():
        library, source = providers[dll], sources[dll]
        if (not slots or len(slots) != len(set(slots))
                or library.owner != f"{source.stem}:{dll}"
                or library.records.keys() != set(slots) or library.symbols.keys() != set(slots)):
            raise ValueError(f"incomplete SDK records for {dll}")
        indices = order[dll]
        if (not isinstance(indices, list) or not all(type(i) is int for i in indices)
                or sorted(indices) != list(range(len(slots)))):
            raise ValueError(f"expected a permutation of the import slots in {dll}")
        for index in indices:
            item = slots[index]
            # A unique directory keeps the library and member names in the MAP.
            path = work / f"import{len(paths):03}" / source.name
            path.parent.mkdir()
            data = import_archive(dll, library, item)
            path.write_bytes(data)
            saved = path.read_bytes()
            if saved != data or list(members(saved)) != [(dll, library.records[item])]:
                raise ValueError(f"incorrect SDK archive for {dll} slot {index}")
            paths.append(path)
    return [*paths, *sources.values()]


def check_linked_bytes(expected: Tables, actual: Tables, providers: dict[str, ImportLibrary],
                       order: dict[str, list[int]]) -> None:
    """Rebuild all four ranges at the linker's two RVAs without touching the PE."""
    groups, names = {}, {}
    for dll, items in expected.imports.items():
        labels = providers[dll].symbols
        groups[dll] = {labels[item]: item for item in items}
        names[dll] = {"initial": [labels[items[i]] for i in order[dll] if items[i].name is not None]}
    shift = actual.iat_rva - expected.iat_rva
    slots = {key: addr + shift for key, addr in slot_addresses(expected, providers).items()}
    rebuilt = assemble(expected.base, actual.iat_rva, actual.directory_rva, slots, groups, names,
                       dll_names_last=True)
    for field in ("iat", "descriptors", "lookup", "names"):
        if getattr(rebuilt, field) != getattr(actual, field):
            raise ValueError(f"incorrect linked SDK bytes in {field}")
