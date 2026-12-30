"""Validate complete, explicitly listed multi-entry sections of pinned CRT members."""

from collections.abc import Mapping
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType
from typing import TYPE_CHECKING

import runtime_ctype
import runtime_dispatch
import runtime_initializers
import runtime_labels
import runtime_messages
from coff import (
    CODE, COMDAT, DIR32, INITIALIZED, REL32, SELECT_NODUPLICATES, UNINITIALIZED, Object, Symbol,
)
from compare import LOCAL_PREFIX, Definition, Entry
from cpp_initializers import Initializers

if TYPE_CHECKING:
    from runtime import Library


def block_members(groups: dict, prefixes: dict | None = None, *,
                  allow_single: bool = False) -> Mapping[str, Mapping[str, int]]:
    """Every listed label has a reviewed section-relative offset."""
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
                or len(labels) < (1 if allow_single else 2)
                or not all(isinstance(k, str) and k for k in labels)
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


def _table_symbols(obj: Object, number: int, labels: Mapping[str, int],
                   entries: dict[str, Entry]) -> dict[str, Symbol]:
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
    return symbols


def check_table(obj: Object, labels: Mapping[str, int],
                entries: dict[str, Entry], array: tuple[str, ...] = ()) -> frozenset[Symbol]:
    """Check one complete initialized table with public interior addresses."""
    matches = [i for i, group in label_groups(obj).items() if group == labels]
    if len(matches) != 1:
        raise ValueError("expected one runtime table with the declared public offsets")
    number, = matches
    section = obj.sections[number]
    symbols = _table_symbols(obj, number, labels, entries)
    offsets = {s.offset for s in symbols.values()}
    # In timeset.obj the last public label names an array of pointers to
    # internal buffers. Check the count, order and exact end of that array.
    tail = {}
    if array:
        start = max(labels.values())
        if start != max(offsets) or start + len(array) * 4 != len(section.data):
            raise ValueError("incomplete pointer array in runtime table")
        tail = {start + i * 4: name for i, name in enumerate(array)}
    pointers = {r.offset: r.target.name for r in section.relocations}
    if len(pointers) != len(section.relocations) or not tail.items() <= pointers.items():
        raise ValueError("missing or repeated pointer in runtime table")
    for rel in section.relocations:
        if (rel.kind != DIR32 or (rel.offset not in offsets and rel.offset not in tail)
                or section.data[rel.offset:rel.offset + 4] != bytes(4)
                or symbols.get(rel.target.name) != rel.target
                or (rel.offset in tail and not rel.target.static)):
            raise ValueError("expected a direct internal pointer in runtime table")
    return frozenset(symbols[name] for name in labels)


def function_tables(groups: dict) -> Mapping[str, tuple[tuple[str, str], ...]]:
    """List each public pointer and its target in section order."""
    if not isinstance(groups, dict):
        raise ValueError("invalid runtime function tables")
    selected, seen = {}, set()
    for member, pairs in groups.items():
        if (not isinstance(member, str) or not member or not isinstance(pairs, list)
                or len(pairs) < 2 or not all(isinstance(pair, list) and len(pair) == 2
                    and all(isinstance(k, str) and k and not k.startswith(LOCAL_PREFIX)
                            for k in pair) for pair in pairs)):
            raise ValueError(f"invalid runtime function table in {member}")
        for label, target in pairs:
            if label in seen or label == target:
                raise ValueError(f"invalid runtime function pointer {label}")
            seen.add(label)
        selected[member] = tuple((k, v) for k, v in pairs)
    return MappingProxyType(selected)


def function_offsets(pairs: tuple[tuple[str, str], ...]) -> dict[str, int]:
    return {name: i * 4 for i, (name, _) in enumerate(pairs)}


def check_function_table(obj: Object, pairs: tuple[tuple[str, str], ...],
                         entries: dict[str, Entry]) -> frozenset[Symbol]:
    """Each DWORD must directly name a complete public function in the same object."""
    labels = function_offsets(pairs)
    groups = label_groups(obj)
    matches = [i for i, group in groups.items() if group == labels]
    if len(matches) != 1:
        raise ValueError("expected one runtime function table with the declared labels")
    number, = matches
    section = obj.sections[number]
    symbols = _table_symbols(obj, number, labels, entries)
    if (section.name != ".rdata" or section.flags != runtime_initializers.READONLY_DWORD
            or section.selection or section.data != bytes(len(labels) * 4)
            or symbols != {k: Symbol(k, n, number, False) for k, n in labels.items()}
            or len(section.relocations) != len(labels)):
        raise ValueError("expected a complete read-only runtime function table")
    targets = {labels[key]: function for key, function in pairs}
    for rel in section.relocations:
        target = rel.target
        code = obj.sections.get(target.section)
        if (rel.kind != DIR32 or targets.pop(rel.offset, None) != target.name
                or target != Symbol(target.name, 0, target.section, True)
                or [s for s in obj.symbols.values() if s.name == target.name] != [target]
                or groups.get(target.section) != {target.name: 0}
                or not code or code.name != ".text" or not code.data
                or not code.flags & CODE or not code.flags & COMDAT
                or code.selection != SELECT_NODUPLICATES):
            raise ValueError(f"invalid runtime function pointer to {target.name}")
        check_span(entries.get(target.name), target.name, "library", len(code.data))
    return frozenset(symbols.values())


def check_private_table(obj: Object, labels: Mapping[str, int],
                        entries: dict[str, Entry], *,
                        member: tuple[str, str] | None = None) -> frozenset[Symbol]:
    """Internal data has no MAP row. Require a complete same-member user per label."""
    first = next(name for name, offset in labels.items() if not offset)
    roots = [s for s in obj.symbols.values() if s.name == first and s.section > 0]
    if len(roots) != 1:
        raise ValueError(f"expected one private runtime table {first}")
    number = roots[0].section
    symbols = _table_symbols(obj, number, labels, entries)
    section = obj.sections[number]
    messages = member == ("libcmt", runtime_messages.MEMBER)
    if (section.name != ".data" or (section.relocations and not messages)
            or {k: s.offset for k, s in symbols.items()} != labels
            or any(not s.static or s.external for s in symbols.values())):
        raise ValueError(f"unexpected labels or pointers in private runtime table {first}")
    if messages:
        if labels != {runtime_messages.TABLE: 0}:
            raise ValueError("expected only the runtime message table")
        runtime_messages.Messages.collect(obj).check_entries(entries)
    # One-past-the-end is used by the lock table iteration. A reference to
    # a different interior label must use that label, not an offset from another.
    starts = sorted(labels.values())
    limit = dict(zip(starts, starts[1:] + [len(section.data) + 1]))
    reached = set()
    for caller, code in obj.definitions():
        entry = entries.get(caller.name)
        if not entry or entry.module != "runtime" or entry.kind != "library":
            continue
        if (not caller.is_function or caller.offset or caller.fallback or entry.prefix
                or not (caller.external or caller.static) or entry.symbol != caller.name
                or code.name != ".text" or not code.flags & CODE or not code.flags & COMDAT
                or code.selection != SELECT_NODUPLICATES or len(code.data) != entry.size):
            continue
        for rel in code.relocations:
            target = rel.target
            if target.name not in labels:
                continue
            raw = code.data[rel.offset:rel.offset + 4]
            if (rel.kind != DIR32 or len(raw) != 4 or symbols[target.name] != target
                    or target.offset + int.from_bytes(raw, "little") >= limit[target.offset]):
                raise ValueError(f"invalid reference to private runtime table {first}")
            if raw == bytes(4):
                reached.add(target.name)
    if reached != labels.keys():
        raise ValueError(f"missing direct reference to private runtime table {first}")
    return frozenset(symbols.values())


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
        aliases = library.block_aliases.keys() & labels[number].keys()
        if any(s.name in aliases and (s.is_function or not s.external) for s in symbols):
            raise ValueError(f"{name} needs untyped public aliases")
        first = min((s for s in symbols if s.external and s.name not in aliases),
                    key=lambda s: s.offset)
        handler = library.block_handlers.get(name)
        if handler:
            handler.check(obj, number)
        dispatch = library.dispatch_tables.get(name)
        if dispatch:
            # The x87 dispatch members mark their public .text entries as labels,
            # with the first address independently supplied by the data table.
            if aliases:
                raise ValueError(f"unexpected x87 aliases in {name}")
            dispatch.targets(obj)
        elif not first.is_function or (not handler and any(not s.external for s in symbols)):
            raise ValueError(f"{name} needs an initial public function and no private functions")
        path = Path(library.path.name) / Path(name).name
        super().__init__(path, first, section)
        self.check_code(entries.get(first.name))

        roots = {number: first.name}
        data = {}
        for i, z in obj.sections.items():
            if i == number or z.name.startswith(".debug$") or not z.data:
                continue
            if handler and z.name == ".sxdata":
                # The handler check already accounted for every COFF symbol index.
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
                if handler and t.section == i == number:
                    # Private pointers have been checked against the local label set.
                    continue
                if (t.section not in roots or t.section == i or rel.kind != DIR32
                        or (not t.external and t.name in entries)
                        or t.offset >= len(obj.sections[t.section].data)
                        or not 0 <= t.offset + word < len(obj.sections[t.section].data)):
                    raise ValueError(f"invalid cross-section target in {name}")
                if i == number:
                    used_data = True
        if data and not used_data and not dispatch:
            raise ValueError(f"unused data section in {name}")
        object.__setattr__(self, "labels", frozenset(public))
        object.__setattr__(self, "data", MappingProxyType(data))

    def check_code(self, entry: Entry | None) -> None:
        check_span(entry, self.symbol.name, "library_block", len(self.section.data), self.symbol.offset)

    def target_name(self, target: Symbol) -> str:
        name = super().target_name(target)
        if target.section <= 0 or target.section == self.symbol.section:
            return name
        return next(iter(self.data))

    def target_offset(self, target: Symbol) -> int:
        return target.offset if target.section else 0


def check_block_map(path: Path, libraries: list["Library"], providers: dict[str, str],
                    image: Path | None = None, initializers: Initializers | None = None) -> None:
    """Check both section offsets and preferred addresses relative to the first public label."""
    selected = {}
    dispatch = {}
    checked_blocks = []
    for lib in libraries:
        if lib.path.stem == "libcmt" and runtime_ctype.MEMBER in lib.tables:
            obj = Object.parse(lib.objects[runtime_ctype.MEMBER])
            runtime_ctype.check_link(path, image, providers, obj)
        if lib.path.stem == "libcmt" and runtime_messages.MEMBER in lib.private_tables:
            obj = Object.parse(lib.objects[runtime_messages.MEMBER])
            runtime_messages.Messages.collect(obj).check_link(path, image, providers)
        if lib.initializers:
            owner = f"{lib.path.stem}:{Path(lib.initializers['member']).name}"
            addresses = runtime_initializers.check_map(path, owner, providers)
            if lib.callbacks:
                lib.callbacks.check_link(path, image, providers, addresses, initializers)
        for member in dict.fromkeys((*lib.blocks, *lib.tables, *lib.function_tables)):
            owner = f"{lib.path.stem}:{Path(member).name}"
            if member in lib.blocks:
                obj = Object.parse(lib.objects[member])
                groups = list(label_groups(obj).values())
            else:
                groups = [lib.tables[member]] if member in lib.tables else []
            pairs = lib.function_tables.get(member, ())
            if pairs:
                groups.append(function_offsets(pairs))
            labels = {key for group in groups for key in group}
            labels.update(target for _, target in pairs)
            if not labels.intersection(providers):
                continue
            if any(providers.get(key) != owner for key in labels):
                raise ValueError(f"partial or conflicting provider selection for {owner}")
            if table := lib.dispatch_tables.get(member):
                dispatch[table.symbol] = table.targets(obj)
            if member in lib.block_handlers or labels.intersection(lib.block_aliases):
                checked_blocks.append(runtime_labels.LinkedBlock.collect(owner, obj))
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
    if checked_blocks:
        runtime_labels.check_link(path, image, checked_blocks)
    if dispatch:
        runtime_dispatch.check_link(path, image, providers, dispatch)
