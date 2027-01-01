"""Prove when VC8 discards an unused library name at a shared entry point."""

import re
from dataclasses import replace
from pathlib import Path

import pefile

from coff import CODE, REL32, SELECT_NODUPLICATES, Object, Section, Symbol
from compare import Definition, Entry, providers
from text_layout import DirectCall, RetainedBody, TextLayout, TextPrefix, call_targets


def debug_references(section: Section, names: set[str]) -> bool:
    """Recognize VC8 FPO and CodeView records for an otherwise unused alias."""
    refs = [r for r in section.relocations if r.target.name in names]
    if not refs:
        return True
    # Read-only, discardable, byte-aligned initialized COMDAT data.
    if section.flags != 0x42101040:
        return False
    if section.name == ".debug$F":
        return (len(section.data) == 16 and len(refs) == 1
                and refs[0].offset == 0 and refs[0].kind == 7)  # DIR32NB
    if section.name != ".debug$S" or len(refs) % 2:
        return False
    # /Z7 writes a four-byte SECREL followed by a two-byte SECTION.
    end = 0
    for offset, index in zip(refs[::2], refs[1::2]):
        if (offset.kind != 11 or index.kind != 10 or offset.target != index.target
                or offset.offset < end or index.offset != offset.offset + 4
                or index.offset + 2 > len(section.data)):
            return False
        end = index.offset + 2
    return True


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
            if not debug_references(section, names):
                ref = next(r for r in section.relocations if r.target.name in names)
                raise ValueError(f"{path}: live reference to {ref.target.name}")


def direct_calls(body: Definition, entries: dict[str, Entry],
                 index: dict[str, list[Definition]]) -> tuple[DirectCall, ...]:
    """Only accept direct calls to unique, complete public CRT functions."""
    calls = []
    end = 0
    for ref in sorted(body.section.relocations, key=lambda item: item.offset):
        name = ref.target.name
        pos = ref.offset
        if (ref.kind != REL32 or pos - 1 < end or ref.target != Symbol(name, 0, 0, True)
                or body.section.data[pos - 1:pos + 4] != b"\xe8\0\0\0\0"):
            raise ValueError(f"{body.source}: expected a zero-addend direct call to {name}")
        end = pos + 4
        entry = entries.get(name)
        if (entry is None or entry.symbol != name or entry.module != "runtime" or entry.kind != "library"
                or entry.prefix or entry.size <= 0 or len(index.get(name, ())) != 1):
            raise ValueError(f"{body.source}: expected a unique runtime function for {name}")
        target, = index[name]
        target.check_code(entry)
        section = target.section
        if (target.symbol.section <= 0 or target.symbol != Symbol(name, 0, target.symbol.section, True)
                or target.path.parent.suffix != ".lib" or target.path.suffix != ".obj"
                or section.name != ".text" or not section.flags & CODE
                or section.selection != SELECT_NODUPLICATES or len(section.data) != entry.size):
            raise ValueError(f"{body.source}: invalid runtime definition of {name}")
        owner = f"{target.path.parent.stem}:{target.path.name}"
        calls.append(DirectCall(pos, entry, owner))
    return tuple(calls)


def check_subset(path: Path, image: Path, expected: dict[str, tuple[str, RetainedBody]]) -> None:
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
    targets, spans = call_targets(path, (body for _, body in expected.values()), base, size)
    seen = set()
    static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields == ["Static", "symbols"]:
            static = True
        if len(fields) < 2 or fields[1] not in expected:
            continue
        name = fields[1]
        owner, body = expected[name]
        if (static or name in seen or len(fields) != 6 or fields[3:] != ["f", "i", owner]
                or not re.fullmatch(r"0001:[0-9A-Fa-f]{8}", fields[0])
                or not re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2])):
            raise ValueError(f"{path}: invalid provider record for {name}")
        pos = int(fields[0][5:], 16)
        stop = pos + len(body.data)
        if (pos % 16 or stop > size or base + pos != int(fields[2], 16)
                or raw[begin + pos:begin + stop] != body.at(base + pos, targets)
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
            if body.path not in copies:
                raise ValueError(f"missing provider object for {key}")
            expected[key] = copies[body.path].name, RetainedBody(
                entry.address, symbols[key].address, body.section.data, direct_calls(body, entries, index))
        if expected[name] != expected[kept]:
            raise ValueError(f"unused .text alias differs from {kept}")
        unused[name] = expected[name][1]
    check_references(objects, set(unused))
    check_subset(path, image, expected)

    def linked(prefix: TextPrefix) -> TextPrefix:
        active = {key: value for key, value in prefix.symbols.items() if key not in unused}
        removed = {key: value for key, value in unused.items() if key in prefix.symbols}
        return replace(prefix, symbols=active, unreferenced=removed)

    return TextLayout(linked(layout.original), linked(layout.ordered))
