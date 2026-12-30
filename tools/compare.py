"""Resolve i386 relocations against a reviewed address book, without wildcards."""

import csv
import re
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path

from coff import (
    CODE, COMDAT, DIR32, IMAGE_BASE_SYMBOL, INITIALIZED, REL32, SELECT_ANY, SELECT_ASSOCIATIVE,
    SELECT_NODUPLICATES, UNINITIALIZED,
    Object, Section, Symbol,
)
from project import TARGET
from retail import ImportTable, Retail
from runtime_jumps import EXCEPT_LIST, absolute_value

LOCAL_PREFIX = "local:"
CODE_KINDS = {"function", "library", "library_block", "compiler", "eh_code"}
DATA_KINDS = {"literal", "rtti", "vtable", "eh_data"}
EH_SECTIONS = {"eh_code": (".text$x", "__ehhandler$"), "eh_data": (".xdata$x", "__ehfuncinfo$")}


@dataclass(frozen=True)
class Entry:
    address: int
    size: int
    kind: str
    symbol: str
    module: str
    prefix: int = 0

    @property
    def start(self) -> int:
        # MSVC places the complete-object locator pointer before the first slot.
        # Data symbols, exception labels and CRT entries can also follow
        # other initializers, tables or functions in their COFF section.
        return self.address - (4 if self.kind == "vtable" else self.prefix)

    @property
    def is_code(self) -> bool:
        return self.kind in CODE_KINDS

    @property
    def selectable(self) -> bool:
        # In different translation units VC8 may emit either a call to the
        # destructor or its inline body in a scalar deleting destructor.
        return self.kind == "library" or (
            self.kind == "compiler" and self.symbol.startswith("??_G")
        )


def read_entries(paths: list[Path], image: Retail) -> dict[str, Entry]:
    entries = read_catalogs(paths)
    for entry in entries.values():
        if entry.symbol == IMAGE_BASE_SYMBOL:
            if entry.address != image.base:
                raise ValueError("___ImageBase disagrees with the PE image base")
        elif entry.kind == "reference":
            image.section(entry.address)
        else:
            image.read(entry.start, entry.size, code=entry.is_code)
            if entry.symbol == "_WinMainCRTStartup" and entry.address != image.entry:
                raise ValueError("_WinMainCRTStartup disagrees with the PE entry point")
    return entries


def read_catalogs(paths: list[Path]) -> dict[str, Entry]:
    """Check the address book structure without claiming to have read the PE."""
    entries = {}
    spans = set()
    kinds = {}
    for path in paths:
        seen = set()
        with path.open(encoding="utf-8", newline="") as stream:
            reader = csv.DictReader(stream)
            if reader.fieldnames != ["address", "size", "kind", "symbol"]:
                raise ValueError(f"{path}: expected address,size,kind,symbol")
            for row in reader:
                where = f"{path}:{reader.line_num}"
                name = row["symbol"]
                kind = row["kind"]
                if kind == "public":
                    kind = "function"
                elif kind in ("public_library", "public_reference", "public_compiler"):
                    kind = kind.removeprefix("public_")
                if None in row or None in row.values() or not name or name.strip() != name:
                    raise ValueError(f"{where}: expected exactly four fields and a symbol")
                if name in seen:
                    raise ValueError(f"{where}: duplicate entry for {name}")
                seen.add(name)
                address = int(row["address"], 16)
                size = int(row["size"] or 0)
                if name == EXCEPT_LIST:
                    raise ValueError(f"{where}: __except_list is an absolute CRT symbol")
                if name == IMAGE_BASE_SYMBOL and (
                        path.parent.name != "metadata" or path.name != "runtime.csv"
                        or row["kind"] != "reference" or address != TARGET["image_base"]):
                    raise ValueError(f"{where}: expected the runtime ___ImageBase reference")
                if name.startswith("__imp__"):
                    raise ValueError(f"{where}: use the import table for {name}")
                prefix = 0
                if kind.startswith("literal+"):
                    match = re.fullmatch(r"literal\+([1-9][0-9]*)", kind)
                    if not match or int(match[1]) >= size or path.stem == "runtime":
                        raise ValueError(f"{where}: invalid source data section prefix")
                    kind, prefix = "literal", int(match[1])
                if kind.startswith("library_block+"):
                    match = re.fullmatch(r"library_block\+([1-9][0-9]*)", kind)
                    if not match or int(match[1]) >= size:
                        raise ValueError(f"{where}: invalid runtime block prefix")
                    kind, prefix = "library_block", int(match[1])
                if kind == "library_block" and path.stem != "runtime":
                    raise ValueError(f"{where}: only a runtime archive can provide a library block")
                if kind in CODE_KINDS and name.startswith(("??_G", "??_E", "??__E", "??__F")):
                    kind = "compiler"
                if kind.startswith("eh_"):
                    location = re.fullmatch(r"(eh_code|eh_data)\+([0-9]+)", kind)
                    if not location:
                        raise ValueError(f"{where}: expected an exception section and prefix size")
                    kind = location[1]
                    prefix = int(location[2])
                    if prefix >= size or not name.startswith(EH_SECTIONS[kind][1]):
                        raise ValueError(f"{where}: invalid exception section label or prefix")
                entry = Entry(address, size, kind, name, path.stem, prefix)
                if kind in CODE_KINDS | DATA_KINDS and size > 0:
                    if kind == "vtable" and (size < 8 or size % 4 or not name.startswith("??_7")):
                        raise ValueError(f"{where}: expected a full vtable with RTTI pointer")
                    if kinds.setdefault(entry.start, kind) != kind:
                        raise ValueError(f"{where}: conflicting kinds at {entry.start:#x}")
                    spans.add((entry.start, entry.start + size))
                elif kind != "reference" or row["size"]:
                    raise ValueError(f"{where}: invalid kind or size for {name}")
                existing = entries.get(name)
                if existing:
                    if existing.address != address:
                        raise ValueError(f"{where}: conflicting addresses for {name}")
                    if existing.kind != "reference":
                        if kind != "reference" and (
                            existing.kind, existing.size, existing.start
                        ) != (kind, size, entry.start):
                            raise ValueError(f"{where}: conflicting definitions for {name}")
                        continue
                entries[name] = entry

    for name, entry in entries.items():
        if entry.kind in EH_SECTIONS:
            parent = name.partition("$")[2]
            if parent not in entries or entries[parent].kind not in ("function", "library", "compiler"):
                raise ValueError(f"exception section without a registered owner: {name}")
            for kind, (_, label) in EH_SECTIONS.items():
                peer = entries.get(label + parent)
                if not peer or peer.kind != kind:
                    raise ValueError(f"incomplete exception section pair for {parent}")
        if name.startswith(("__real@", "??_C@")) and entry.kind != "literal":
            raise ValueError(f"string or floating constant needs a literal definition: {name}")

    startup = entries.get("_WinMainCRTStartup")
    if startup and startup.kind != "reference" and (
            startup.module != "runtime" or startup.kind != "library" or IMAGE_BASE_SYMBOL not in entries
            or startup.address != TARGET["image_base"] + TARGET["entry_rva"]):
        raise ValueError("expected the pinned runtime entry point")
    end = 0
    for address, next_end in sorted(spans):
        if address < end:
            raise ValueError(f"overlap at {address:#x}")
        end = next_end
    return entries


@dataclass(frozen=True)
class Definition:
    path: Path
    symbol: Symbol
    section: Section

    def check_code(self, entry: Entry) -> None:
        if entry.kind == "library_block":
            raise ValueError(f"{self.symbol.name} is not a pinned runtime block")
        if not self.section.flags & COMDAT or not self.symbol.is_function:
            raise ValueError(f"{self.symbol.name} must start its own function COMDAT (use /Gy)")

    def target_name(self, target: Symbol) -> str:
        if target.name.startswith(LOCAL_PREFIX) or (target.fallback or "").startswith(LOCAL_PREFIX):
            raise ValueError("a COFF symbol cannot name an archive-local address directly")
        return target.name

    def target_offset(self, target: Symbol) -> int:
        # Ordinary entries already give the address of the individual symbol.
        return 0

    @property
    def source(self) -> str:
        return f"{self.path.parent.name}/{self.path.name}"


@dataclass(frozen=True)
class MatcherProvider(Definition):
    """A runtime COMDAT linked before the reviewed members of matcher.lib."""

    alternatives: tuple[Definition, ...]


def check_unique_definitions(index: dict[str, list[Definition]]) -> None:
    """Reject conflicting linker inputs even if the bytes agree or have no VA yet."""
    for name, definitions in index.items():
        if len(definitions) < 2:
            continue
        public = [d for d in definitions if d.symbol.external]
        if len(public) > 1 and any(d.section.selection == SELECT_NODUPLICATES for d in public):
            sources = ", ".join(d.source for d in public)
            raise ValueError(f"{name}: multiple definitions of a NODUPLICATES symbol in {sources}")


def index_objects(paths: list[Path]) -> dict[str, list[Definition]]:
    index = defaultdict(list)
    for path in paths:
        obj = Object.parse(path.read_bytes())
        if any(s.name == EXCEPT_LIST or s.fallback == EXCEPT_LIST for s in obj.symbols.values()):
            raise ValueError(f"{path}: __except_list belongs to the pinned CRT")
        for symbol, section in obj.definitions():
            index[symbol.name].append(Definition(path, symbol, section))
    check_unique_definitions(index)
    return index


@dataclass
class Result:
    entry: Entry
    original: bytes
    compiled: bytes
    errors: list[str]
    relocations: int = 0
    sources: tuple[str, ...] = ()
    discarded: tuple[str, ...] = ()

    @property
    def matches(self) -> bool:
        return not self.errors and self.compiled == self.original

    def first_difference(self) -> int | None:
        for i, (a, b) in enumerate(zip(self.original, self.compiled)):
            if a != b:
                return i
        if len(self.original) != len(self.compiled):
            return min(len(self.original), len(self.compiled))
        return None


def placed_code(entries: dict[str, Entry], index: dict[str, list[Definition]]) -> dict:
    """Index complete code sections by object and local COFF section number."""
    bases = {}
    # The unwind table can refer to both local cleanups in .text$x and
    # catch blocks inside the parent function's own .text COMDAT.
    for name, entry in entries.items():
        if entry.kind != "eh_code" and "__ehhandler$" + name not in entries:
            continue
        if not entry.is_code:
            continue
        for definition in index.get(name, []):
            key = (definition.path, definition.symbol.section)
            if bases.setdefault(key, entry.start) != entry.start:
                raise ValueError(f"conflicting section locations for {name}")
    return bases


def relocate(definition: Definition, entry: Entry, entries: dict[str, Entry],
             image: ImportTable, bases: dict | None = None) -> tuple[bytes, list[str]]:
    """Apply every fixup in a complete section, including in-section switch tables."""
    symbol = definition.symbol
    section = definition.section
    if symbol.offset != entry.address - entry.start:
        raise ValueError(f"unexpected section offset for {symbol.name}")
    if entry.kind == "literal" and entry.prefix:
        if (symbol.is_function or symbol.offset >= len(section.data)
                or not section.flags & INITIALIZED or section.flags & UNINITIALIZED):
            raise ValueError(f"{symbol.name} must identify initialized data inside its section")
    if entry.kind in EH_SECTIONS:
        if (section.name != EH_SECTIONS[entry.kind][0] or not section.flags & COMDAT
                or section.selection != SELECT_ASSOCIATIVE):
            raise ValueError(f"{symbol.name} must identify an associative exception section")
    if entry.is_code:
        definition.check_code(entry)
    if entry.is_code != bool(section.flags & CODE):
        raise ValueError(f"{symbol.name} has the wrong COFF section type")

    output = bytearray(section.data)
    errors = []
    end = 0
    for rel in sorted(section.relocations, key=lambda item: item.offset):
        pos = rel.offset
        if pos < end or pos + 4 > len(output):
            raise ValueError(f"overlapping or out-of-range relocation at {pos:#x}")
        end = pos + 4
        if rel.kind not in (DIR32, REL32):
            raise ValueError(f"unsupported relocation type {rel.kind:#x} at {pos:#x}")
        name = definition.target_name(rel.target)
        if name == EXCEPT_LIST:
            base = absolute_value(definition, rel)
        elif rel.target.section == symbol.section:
            base = entry.start + rel.target.offset
        elif entry.kind == "eh_data" and name.startswith(("__unwindfunclet$", "__catch$")):
            # These labels are local to the owning object. Their offsets come
            # from the compiler, including multiple cleanups in the same section.
            section_base = (bases or {}).get((definition.path, rel.target.section))
            base = section_base + rel.target.offset if section_base is not None else None
            if name in entries and entries[name].address != base:
                raise ValueError(f"conflicting exception label location for {name}")
        elif name in entries:
            base = entries[name].address + definition.target_offset(rel.target)
        elif rel.target.fallback in entries:
            base = entries[rel.target.fallback].address
        else:
            base = image.import_address(name)
        if base is None:
            errors.append(f"+{pos:#x} unresolved {name}")
            continue
        addend = int.from_bytes(output[pos:end], "little")
        value = base + addend
        if rel.kind == REL32:
            value -= entry.start + end
        output[pos:end] = (value & 0xFFFFFFFF).to_bytes(4, "little")
    return bytes(output), errors


def select_definitions(entry: Entry, definitions: list[Definition],
                       owners: dict[str, str]) -> list[Definition]:
    """Model reviewed SELECT_ANY decisions, never search for a matching version."""
    if definitions and isinstance(definitions[0], MatcherProvider):
        selected = definitions[0]
        if (entry.module != "runtime" or not entry.selectable or entry.symbol in owners
                or entry.symbol != selected.symbol.name or not selected.alternatives
                or tuple(definitions[1:]) != selected.alternatives):
            raise ValueError(f"{entry.symbol}: conflicting matcher selection")
    elif not entry.selectable or entry.symbol not in owners or not definitions:
        return definitions
    elif definitions[0].source != owners[entry.symbol]:
        raise ValueError(f"{entry.symbol}: expected {owners[entry.symbol]} first in the link order")
    if any(d.section.selection != SELECT_ANY or not d.section.flags & COMDAT for d in definitions):
        raise ValueError(f"{entry.symbol}: not an IMAGE_COMDAT_SELECT_ANY definition")
    return definitions[:1]


def select_exception_sections(entry: Entry, entries: dict[str, Entry],
                              index: dict[str, list[Definition]],
                              owners: dict[str, str]) -> list[Definition]:
    """VC8 links exception sections with the function that owns them."""
    name = entry.symbol.partition("$")[2]
    parents = index.get(name, [])
    chosen = select_definitions(entries[name], parents, owners)
    keys = {(parent.path, parent.symbol.section) for parent in parents}
    sections = {}
    for definition in index.get(entry.symbol, []):
        key = definition.path, definition.section.associated
        if key not in keys or key in sections:
            raise ValueError(f"{entry.symbol} has an invalid or repeated COMDAT owner in {key[0]}")
        sections[key] = definition
    result = []
    for parent in chosen:
        key = parent.path, parent.symbol.section
        if key not in sections:
            raise ValueError(f"missing {entry.symbol} for {parent.source}")
        result.append(sections[key])
    return result


def providers(entry: Entry, entries: dict[str, Entry], index: dict[str, list[Definition]],
              owners: dict[str, str]) -> list[Definition]:
    if entry.kind in EH_SECTIONS:
        return select_exception_sections(entry, entries, index, owners)
    return select_definitions(entry, index.get(entry.symbol, []), owners)


def compare(entries: dict[str, Entry], index: dict[str, list[Definition]],
            image: Retail, owners: dict[str, str] | None = None) -> list[Result]:
    results = []
    bases = placed_code(entries, index)
    dependencies = defaultdict(set)
    for entry in sorted(entries.values(), key=lambda item: item.address):
        if entry.kind == "reference":
            continue
        original = image.read(entry.start, entry.size, code=entry.is_code)
        result = Result(entry, original, b"", [])
        candidates = index.get(entry.symbol, [])
        definitions = providers(entry, entries, index, owners or {})
        result.sources = tuple(d.source for d in definitions)
        kept = {id(d) for d in definitions}
        result.discarded = tuple(d.source for d in candidates if id(d) not in kept)
        if not definitions:
            result.errors.append("missing definition")
        for i, definition in enumerate(definitions):
            data, errors = relocate(definition, entry, entries, image, bases)
            for rel in definition.section.relocations:
                target = entries.get(definition.target_name(rel.target))
                if target and target.kind == "literal":
                    dependencies[entry.symbol].add(target.symbol)
            if i == 0:
                result.compiled = data
                result.relocations = len(definition.section.relocations)
            elif data != result.compiled:
                result.errors.append(f"conflicting definition in {definition.path}")
            result.errors.extend(errors)
        results.append(result)
    failed_literals = {r.entry.symbol for r in results if r.entry.kind == "literal" and not r.matches}
    for result in results:
        for name in sorted(dependencies[result.entry.symbol] & failed_literals):
            result.errors.append(f"referenced constant failed verification: {name}")
    # A vendored library can be verified alone. A data-only or reference-only
    # selection still supplies no executable code to check.
    if not any(result.entry.kind in ("function", "library", "library_block") for result in results):
        raise ValueError("no registered functions in selection")
    return results
