"""Prove when VC8 discards an unused library name at a shared entry point."""

import re
from dataclasses import replace
from pathlib import Path

import pefile

from coff import Object
from compare import Definition, Entry, providers
from text_layout import RetainedBody, TextLayout, TextPrefix


def check_references(objects: list[Path], names: set[str]) -> None:
    """A disappearing name must have no callers, data references or weak aliases."""
    spellings = [name.encode("ascii") for name in names]
    for path in objects:
        raw = path.read_bytes()
        if not any(name in raw for name in spellings):
            continue
        obj = Object.parse(raw)
        if any(symbol.fallback in names for symbol in obj.symbols.values()):
            raise ValueError(f"{path}: weak reference to an unused .text alias")
        for section in obj.sections.values():
            for ref in section.relocations:
                if ref.target.name not in names:
                    continue
                # VC8 emits a discardable FPO debug record for each function.
                if (section.name != ".debug$F" or not section.flags & 0x02000000
                        or ref.offset != 0 or ref.kind != 7):  # IMAGE_REL_I386_DIR32NB
                    raise ValueError(f"{path}: live reference to {ref.target.name}")


def check_subset(path: Path, image: Path, expected: dict[str, tuple[str, bytes]]) -> None:
    """The provider link disables ICF, so the two copies must exist separately."""
    raw = image.read_bytes()
    try:
        pe = pefile.PE(data=raw, fast_load=True)
    except pefile.PEFormatError as error:
        raise ValueError(f"{image}: invalid provider image") from error
    if (pe.FILE_HEADER.Machine != 0x14c or pe.OPTIONAL_HEADER.Magic != 0x10b or not pe.sections):
        raise ValueError(f"{image}: expected a provider x86 PE32 image")
    section = pe.sections[0]
    begin = section.PointerToRawData
    if (section.Name.rstrip(b"\0") != b".text" or not section.IMAGE_SCN_CNT_CODE
            or not section.IMAGE_SCN_MEM_EXECUTE or begin < pe.OPTIONAL_HEADER.SizeOfHeaders
            or begin + section.SizeOfRawData > len(raw)):
        raise ValueError(f"{image}: invalid provider .text")
    base = pe.OPTIONAL_HEADER.ImageBase + section.VirtualAddress
    size = min(section.SizeOfRawData, section.Misc_VirtualSize)
    seen = set()
    spans = []
    static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields == ["Static", "symbols"]:
            static = True
        if len(fields) < 2 or fields[1] not in expected:
            continue
        name = fields[1]
        owner, data = expected[name]
        if (static or name in seen or len(fields) != 6 or fields[3:] != ["f", "i", owner]
                or not re.fullmatch(r"0001:[0-9A-Fa-f]{8}", fields[0])
                or not re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2])):
            raise ValueError(f"{path}: invalid provider record for {name}")
        pos = int(fields[0][5:], 16)
        stop = pos + len(data)
        if (pos % 16 or stop > size or base + pos != int(fields[2], 16)
                or raw[begin + pos:begin + stop] != data
                or any(pos < right and left < stop for left, right in spans)):
            raise ValueError(f"{path}: inconsistent or overlapping provider code for {name}")
        spans.append((pos, stop))
        seen.add(name)
    if seen != expected.keys():
        raise ValueError(f"{path}: missing provider copy of an unused .text alias")


def check_unused_aliases(layout: TextLayout, aliases: dict[str, str],
                         entries: dict[str, Entry], index: dict[str, list[Definition]],
                         owners: dict[str, str], objects: list[Path], copies: dict[Path, Path],
                         path: Path, image: Path) -> TextLayout:
    """Keep the full COFF checks and require the precise set of names in each MAP."""
    if not isinstance(aliases, dict):
        raise ValueError("expected a table of unused .text aliases")
    if not aliases:
        return layout
    expected = {}
    unused = {}
    symbols = layout.ordered.symbols
    for name, kept in aliases.items():
        if (not isinstance(kept, str) or kept in aliases or name not in symbols
                or symbols[name] != symbols.get(kept)
                or entries[name].address != entries[kept].address):
            raise ValueError(f"expected distinct library names at the same original address for {name}")
        for key in (name, kept):
            entry = entries[key]
            if entry.kind != "library" or key not in owners:
                raise ValueError(f"expected a selected library COMDAT for {key}")
            body, = providers(entry, entries, index, owners)
            # text_layout has checked that each selected body is a full aligned
            # COMDAT at the reviewed location, with an unambiguous provider.
            if body.section.relocations or body.path not in copies:
                raise ValueError(f"expected self-contained library code for {key}")
            expected[key] = copies[body.path].name, body.section.data
        if expected[name] != expected[kept]:
            raise ValueError(f"unused .text alias differs from {kept}")
        unused[name] = RetainedBody(entries[name].address, symbols[name].address, expected[name][1])
    check_references(objects, set(unused))
    check_subset(path, image, expected)

    def linked(prefix: TextPrefix) -> TextPrefix:
        active = {key: value for key, value in prefix.symbols.items() if key not in unused}
        removed = {key: value for key, value in unused.items() if key in prefix.symbols}
        return replace(prefix, symbols=active, unreferenced=removed)

    return TextLayout(linked(layout.original), linked(layout.ordered))
