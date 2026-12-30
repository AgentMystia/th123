"""Validate complete, explicitly listed multi-entry sections of pinned CRT members."""

from collections.abc import Mapping
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType
from typing import TYPE_CHECKING

from coff import CODE, COMDAT, DIR32, INITIALIZED, REL32, UNINITIALIZED, Object, Symbol
from compare import LOCAL_PREFIX, Definition, Entry

if TYPE_CHECKING:
    from runtime import Library


def block_members(groups: dict, prefixes: dict | None = None) -> Mapping[str, Mapping[str, int]]:
    """Every public label has a reviewed section-relative offset."""
    if not isinstance(groups, dict):
        raise ValueError("invalid runtime block selection")
    if prefixes is None:
        prefixes = {}
    if (not isinstance(prefixes, dict) or prefixes.keys() - groups.keys()
            or not all(type(n) is int and n > 0 for n in prefixes.values())):
        raise ValueError("invalid runtime block prefix selection")
    selected, seen = {}, set()
    for name, labels in groups.items():
        if (not isinstance(name, str) or not name or not isinstance(labels, dict)
                or len(labels) < 2 or not all(isinstance(k, str) and k for k in labels)
                or not all(type(n) is int and n >= 0 for n in labels.values())
                or min(labels.values()) != prefixes.get(name, 0)
                or len(set(labels.values())) != len(labels)
                or seen.intersection(labels)):
            raise ValueError(f"invalid or repeated runtime block entry for {name}")
        seen.update(labels)
        selected[name] = MappingProxyType(dict(labels))
    return MappingProxyType(selected)


def check_span(entry: Entry | None, name: str, kind: str, size: int, prefix: int = 0) -> None:
    if (not entry or entry.module != "runtime" or entry.symbol != name or entry.prefix != prefix
            or entry.kind != kind or entry.size != size):
        raise ValueError(f"{name} requires one complete runtime {kind} record")


def label_groups(obj: Object) -> dict[int, dict[str, int]]:
    groups = {}
    for symbol in obj.symbols.values():
        if symbol.section <= 0 or not symbol.external:
            continue
        group = groups.setdefault(symbol.section, {})
        if symbol.name in group or symbol.name.startswith(LOCAL_PREFIX):
            raise ValueError(f"invalid or repeated public label {symbol.name}")
        group[symbol.name] = symbol.offset
    return groups


def check_table(obj: Object, labels: Mapping[str, int],
                entries: dict[str, Entry]) -> frozenset[Symbol]:
    """Check one complete initialized table with public interior addresses."""
    matches = [i for i, group in label_groups(obj).items() if group == labels]
    if len(matches) != 1:
        raise ValueError("expected one runtime table with the declared public offsets")
    number, = matches
    section = obj.sections[number]
    if (section.name not in (".data", ".rdata") or not section.data
            or not section.flags & INITIALIZED or section.flags & (CODE | COMDAT | UNINITIALIZED)):
        raise ValueError("expected a complete initialized runtime table")
    first = next(name for name, offset in labels.items() if not offset)
    root = entries.get(first)
    check_span(root, first, "literal", len(section.data))
    symbols, offsets = {}, set()
    for symbol in obj.symbols.values():
        if symbol.section != number:
            if symbol.section > 0 and symbol.name in labels:
                raise ValueError(f"repeated runtime table label {symbol.name}")
            continue
        if symbol.name == section.name and symbol.static and not symbol.is_function and not symbol.offset:
            continue
        name = symbol.name
        if (not (symbol.static or symbol.external) or symbol.is_function or symbol.fallback
                or name in symbols or symbol.offset in offsets or symbol.offset >= root.size):
            raise ValueError(f"invalid or repeated runtime table label {name}")
        symbols[name] = symbol
        offsets.add(symbol.offset)
        if name != first:
            check_span(entries.get(name), name, "reference", 0)
            if entries[name].address != root.address + symbol.offset:
                raise ValueError(f"wrong address for runtime table label {name}")
    for rel in section.relocations:
        if (rel.kind != DIR32 or rel.offset not in offsets
                or section.data[rel.offset:rel.offset + 4] != bytes(4)
                or symbols.get(rel.target.name) != rel.target):
            raise ValueError(f"expected a direct internal pointer in runtime table {first}")
    return frozenset(symbols[name] for name in labels)


@dataclass(frozen=True)
class _BlockData(Definition):
    """The accompanying data section may hold pointers back into the same .text."""

    code: str
    code_offset: int

    def target_name(self, target: Symbol) -> str:
        name = super().target_name(target)
        return self.code if target.section > 0 else name

    def target_offset(self, target: Symbol) -> int:
        # Entries store the VA of the public function. COFF uses the section base.
        return target.offset - self.code_offset if target.section else 0


@dataclass(frozen=True, init=False)
class CodeBlock(Definition):
    """One whole .text and, when present, its whole initialized data section."""

    labels: frozenset[str]
    data: Mapping[str, Definition]

    def __init__(self, library: "Library", name: str, entries: dict[str, Entry]):
        from runtime import Library, local_key

        if type(library) is not Library or name not in library.blocks:
            raise ValueError("expected an explicitly listed pinned runtime block")
        obj = Object.parse(library.objects[name])
        code = [i for i, z in obj.sections.items() if z.flags & CODE]
        if len(code) != 1:
            raise ValueError(f"{name} needs exactly one code section")
        number = code[0]
        section = obj.sections[number]
        labels = label_groups(obj)
        if (section.name != ".text" or section.flags & (COMDAT | UNINITIALIZED) or not section.data
                or labels.get(number) != library.blocks[name]):
            raise ValueError(f"{name} does not match the declared .text block")
        symbols = [s for s in obj.symbols.values() if s.section == number
                   and (s.is_function or s.external)]
        first = min((s for s in symbols if s.external), key=lambda s: s.offset)
        if not first.is_function or any(not s.external for s in symbols):
            raise ValueError(f"{name} needs an initial public function and no private functions")
        path = Path(library.path.name) / Path(name).name
        super().__init__(path, first, section)
        self.check_code(entries.get(first.name))

        roots = {number: first.name}
        data = {}
        for i, z in obj.sections.items():
            if i == number or z.name.startswith(".debug$") or not z.data:
                continue
            if (data or z.name not in (".data", ".rdata") or not z.flags & INITIALIZED
                    or z.flags & (CODE | COMDAT | UNINITIALIZED)):
                raise ValueError(f"{name} needs one complete initialized data section")
            anchors = [s for s in obj.symbols.values() if s.section == i and not s.offset
                       and s.name != z.name]
            if len(anchors) != 1 or any(s.is_function for s in obj.symbols.values() if s.section == i):
                raise ValueError(f"{name} needs a unique data symbol at offset zero")
            anchor = anchors[0]
            if not anchor.external and anchor.name in entries:
                raise ValueError(f"ambiguous local data symbol in {name}")
            key = anchor.name if anchor.external else local_key(library, name, anchor)
            check_span(entries.get(key), key, "literal", len(z.data))
            roots[i] = key
            data[key] = _BlockData(path, anchor, z, first.name, first.offset)

        public = set()
        for i, group in labels.items():
            if i not in roots:
                raise ValueError(f"unregistered section in {name}")
            root = entries[roots[i]]
            for key, offset in group.items():
                if key in public or offset >= root.size:
                    raise ValueError(f"duplicate or out-of-range label {key} in {name}")
                public.add(key)
                if key != root.symbol:
                    check_span(entries.get(key), key, "reference", 0)
                    if entries[key].address != root.start + offset:
                        raise ValueError(f"wrong address for label {key} in {name}")

        used_data = False
        for i in roots:
            z = obj.sections[i]
            for rel in z.relocations:
                t = rel.target
                if (rel.offset + 4 > len(z.data) or t.fallback or t.section < 0
                        or rel.kind not in (DIR32, REL32)):
                    raise ValueError(f"invalid block relocation in {name}")
                word = int.from_bytes(z.data[rel.offset:rel.offset + 4], "little", signed=True)
                if not t.section:
                    # A nonzero undefined symbol value is the size of a common,
                    # never an address offset added to the external label.
                    if not t.external or (t.offset and (t.is_function or rel.kind != DIR32)) or word:
                        raise ValueError(f"invalid external target in {name}")
                    continue
                if (t.section not in roots or t.section == i or rel.kind != DIR32
                        or (not t.external and t.name in entries)
                        or t.offset >= len(obj.sections[t.section].data)
                        or not 0 <= t.offset + word < len(obj.sections[t.section].data)):
                    raise ValueError(f"invalid cross-section target in {name}")
                if i == number:
                    used_data = True
        if data and not used_data:
            raise ValueError(f"unused data section in {name}")
        object.__setattr__(self, "labels", frozenset(public))
        object.__setattr__(self, "data", MappingProxyType(data))

    def check_code(self, entry: Entry | None) -> None:
        check_span(entry, self.symbol.name, "library_block", len(self.section.data), self.symbol.offset)

    def target_name(self, target: Symbol) -> str:
        name = super().target_name(target)
        return next(iter(self.data)) if target.section > 0 else name

    def target_offset(self, target: Symbol) -> int:
        return target.offset if target.section else 0


def check_block_map(path: Path, libraries: list["Library"], providers: dict[str, str]) -> None:
    """Check both section offsets and preferred addresses relative to the first public label."""
    selected = {}
    for lib in libraries:
        for member in (*lib.blocks, *lib.tables):
            owner = f"{lib.path.stem}:{Path(member).name}"
            if member in lib.tables:
                groups = [lib.tables[member]]
            else:
                groups = label_groups(Object.parse(lib.objects[member])).values()
            labels = {key for group in groups for key in group}
            if not labels.intersection(providers):
                continue
            if any(providers.get(key) != owner for key in labels):
                raise ValueError(f"partial or conflicting provider selection for {owner}")
            for number, group in enumerate(groups):
                for key, offset in group.items():
                    selected[key] = (owner, number, offset)
    if not selected:
        return
    bases, seen = {}, set()
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if len(fields) < 4 or fields[1] not in selected or ":" not in fields[0]:
            continue
        key = fields[1]
        owner, group, offset = selected[key]
        section, position = fields[0].split(":", 1)
        base = (int(section, 16), int(position, 16) - offset, int(fields[2], 16) - offset)
        if (key in seen or fields[-1] != owner or min(base) < 0
                or bases.setdefault((owner, group), base) != base):
            raise ValueError(f"invalid runtime block label {key} in {path}")
        seen.add(key)
    if seen != selected.keys():
        raise ValueError(f"missing runtime block label in {path}")
