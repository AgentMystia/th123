"""Check declared aliases and private exception labels of pinned VC8 code blocks."""

from collections.abc import Mapping
from dataclasses import dataclass
from pathlib import Path
from struct import unpack_from
from types import MappingProxyType

from coff import CODE, DIR32, Object, Section, Symbol
from runtime_image import LinkedImage


def with_aliases(blocks: Mapping, aliases: dict) -> Mapping:
    """Expand only explicitly listed secondary spellings of a public label."""
    if not isinstance(aliases, dict) or not all(
            isinstance(k, str) and k and isinstance(v, str) and v
            for k, v in aliases.items()):
        raise ValueError("invalid runtime block aliases")
    names = {name for labels in blocks.values() for name in labels}
    if names.intersection(aliases) or not names.issuperset(aliases.values()):
        raise ValueError("runtime block aliases require distinct names and canonical targets")
    result = {}
    for member, labels in blocks.items():
        group = dict(labels)
        group.update({k: labels[v] for k, v in aliases.items() if v in labels})
        if len(group) < 2:
            raise ValueError(f"invalid runtime block entry for {member}")
        result[member] = MappingProxyType(group)
    return MappingProxyType(result)


@dataclass(frozen=True)
class Handler:
    symbol: str
    offset: int
    records: int

    def check(self, obj: Object, number: int) -> None:
        """The .sxdata contributions name COFF symbol indices, not addresses."""
        code = obj.sections[number]
        private = [(i, s) for i, s in obj.symbols.items()
                   if s.section == number and s.is_function and not s.external]
        if len(private) != 1:
            raise ValueError("expected one private runtime handler")
        index, target = private[0]
        if (not target.static or target.fallback or target.name != self.symbol
                or not self.offset == target.offset < len(code.data)
                or not any(r.target == target for r in code.relocations)):
            raise ValueError(f"invalid private runtime handler {self.symbol}")
        sections = [s for s in obj.sections.values() if s.name == ".sxdata"]
        if ([s.flags for s in sections] != [0x200, 0x300200][:self.records]
                or any(s.relocations or s.data != index.to_bytes(4, "little") for s in sections)):
            raise ValueError(f"invalid .sxdata records for {self.symbol}")
        for rel in code.relocations:
            dest = rel.target
            if dest.section == number and (
                    rel.kind != DIR32 or dest.fallback or (dest != target and not dest.label)
                    or dest.offset >= len(code.data) or code.data[rel.offset:rel.offset + 4] != bytes(4)):
                raise ValueError(f"invalid local code pointer in {self.symbol}")


def handlers(options: dict, blocks: Mapping, dispatch: Mapping) -> Mapping[str, Handler]:
    if (not isinstance(options, dict) or options.keys() - blocks.keys()
            or options.keys() & dispatch.keys()):
        raise ValueError("handlers require ordinary selected runtime blocks")
    result = {}
    seen = {name for labels in blocks.values() for name in labels}
    for member, values in options.items():
        if (not isinstance(values, dict) or set(values) != {"symbol", "offset", "records"}
                or not isinstance(values["symbol"], str) or not values["symbol"]
                or values["symbol"] in seen
                or type(values["offset"]) is not int or values["offset"] <= 0
                or values["offset"] in blocks[member].values()
                or type(values["records"]) is not int or values["records"] not in (1, 2)):
            raise ValueError("invalid runtime block handler selection")
        seen.add(values["symbol"])
        result[member] = Handler(**values)
    return MappingProxyType(result)


@dataclass(frozen=True)
class LinkedBlock:
    owner: str
    code: Section
    symbols: tuple[Symbol, ...]

    @classmethod
    def collect(cls, owner: str, obj: Object) -> "LinkedBlock":
        number, = [i for i, section in obj.sections.items() if section.flags & CODE]
        symbols = tuple(s for s in obj.symbols.values()
                        if s.section == number and (s.external or s.is_function))
        return cls(owner, obj.sections[number], symbols)


def check_link(path: Path, image: Path | None, blocks: list[LinkedBlock]) -> None:
    if image is None:
        raise ValueError("runtime label checks require a linked image")
    linked = LinkedImage(image)
    labels = {(s.name, b.owner): s for b in blocks for s in b.symbols}
    lengths = {(s.name, b.owner): len(b.code.data) - s.offset
               for b in blocks for s in b.symbols}
    found = {}
    public = static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Address", "Publics", "by", "Value"]:
            public, static = True, False
        elif fields == ["Static", "symbols"]:
            public, static = False, True
        elif len(fields) >= 3 and (key := (fields[1], fields[-1])) in labels:
            symbol = labels[key]
            marker = ["f"] if symbol.is_function else []
            if (len(fields) != 4 + len(marker) or key in found or not (public if symbol.external else static)
                    or fields[3:-1] != marker):
                raise ValueError(f"invalid runtime label {symbol.name}")
            address, position = linked.locate(fields[0], b".text", lengths[key])
            if fields[2].lower() != f"{address:08x}":
                raise ValueError(f"invalid runtime label address for {symbol.name}")
            found[key] = address, position
    if found.keys() != labels.keys():
        raise ValueError("missing runtime code labels")
    for block in blocks:
        start, = [s for s in block.symbols if s.is_function and not s.offset]
        address, position = found[start.name, block.owner]
        for s in block.symbols:
            if found[s.name, block.owner] != (address + s.offset, position + s.offset):
                raise ValueError(f"incorrect linked label offset for {s.name}")
        for rel in block.code.relocations:
            if rel.target.section == start.section:
                pointer, = unpack_from("<I", linked.data, position + rel.offset)
                if pointer != address + rel.target.offset:
                    raise ValueError(f"incorrect linked code pointer in {block.owner}")
        if not block.code.relocations and linked.data[position:position + len(block.code.data)] != block.code.data:
            raise ValueError(f"incorrect linked body for {block.owner}")
