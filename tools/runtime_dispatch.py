"""Validate x87 dispatch entries in the pinned CRT and in both LINK images."""

from collections.abc import Mapping
from dataclasses import dataclass
from pathlib import Path
from struct import unpack_from
from types import MappingProxyType

from coff import CODE, DIR32, Object
from runtime_image import LinkedImage

# The VC8 arithmetic routines put an operation descriptor before the pointers.
HEADER_SIZE = 16


@dataclass(frozen=True)
class DispatchTable:
    symbol: str
    slots: int

    def targets(self, obj: Object) -> tuple[tuple[str, int], ...]:
        """Resolve private branch labels relative to the first public code label."""
        tables = [s for s in obj.symbols.values() if s.name == self.symbol]
        code = [i for i, section in obj.sections.items() if section.flags & CODE]
        if len(code) != 1 or len(tables) != 1:
            raise ValueError(f"expected one code section and one dispatch table {self.symbol}")
        number = code[0]
        labels = [s for s in obj.symbols.values() if s.section == number and s.external]
        if (not labels or any(s.is_function or s.fallback for s in labels)
                or any(s.is_function and s.section == number for s in obj.symbols.values())):
            raise ValueError("expected an x87 block with code labels only")
        first = min(labels, key=lambda s: s.offset)
        table = tables[0]
        if (not first.offset or table.section <= 0 or not table.external or table.is_function
                or table.fallback or obj.sections[table.section].name != ".data"):
            raise ValueError(f"expected a prefixed block and a public data table {self.symbol}")
        data = obj.sections[table.section]
        start = table.offset + HEADER_SIZE
        offsets = range(start, len(data.data), 4)
        if (start + 4 * self.slots != len(data.data)
                or [r.offset for r in data.relocations] != list(offsets)):
            raise ValueError(f"incomplete x87 dispatch table {self.symbol}")

        result = []
        for r in data.relocations:
            dest = r.target
            if (r.kind != DIR32 or dest.fallback or dest.is_function
                    or data.data[r.offset:r.offset + 4] != bytes(4)):
                raise ValueError(f"invalid x87 dispatch pointer in {self.symbol}")
            if (dest.section == number and dest.label
                    and first.offset <= dest.offset < len(obj.sections[number].data)):
                result.append((first.name, dest.offset - first.offset))
            elif not dest.section and dest.external and not dest.offset:
                result.append((dest.name, 0))
            else:
                raise ValueError(f"invalid x87 dispatch target {dest.name}")
        if result[0] != (first.name, 0) or data.relocations[0].target.section != number:
            raise ValueError(f"first dispatch pointer must identify {first.name}")
        return tuple(result)


def dispatch_tables(options: dict, blocks: Mapping) -> Mapping[str, DispatchTable]:
    if not isinstance(options, dict) or options.keys() - blocks.keys():
        raise ValueError("dispatch tables require selected runtime blocks")
    tables = {}
    seen = set()
    for name, item in options.items():
        if (not isinstance(item, dict) or set(item) != {"symbol", "slots"}
                or not isinstance(item["symbol"], str) or not item["symbol"] or item["symbol"] in seen
                or type(item["slots"]) is not int or item["slots"] not in (4, 16)):
            raise ValueError("invalid x87 dispatch table selection")
        seen.add(item["symbol"])
        tables[name] = DispatchTable(**item)
    return MappingProxyType(tables)


def check_link(path: Path, image: Path | None, providers: dict[str, str],
               tables: dict[str, tuple[tuple[str, int], ...]]) -> None:
    if image is None:
        raise ValueError("x87 dispatch checks require a linked image")
    linked = LinkedImage(image)
    targets = {key for group in tables.values() for key, _ in group}
    names = tables.keys() | targets
    positions = {}
    public = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Address", "Publics", "by", "Value"]:
            public = True
        elif fields == ["Static", "symbols"]:
            public = False
        elif len(fields) >= 2 and fields[1] in names:
            key = fields[1]
            if not public or fields[3:] != [providers.get(key)] or key in positions:
                raise ValueError(f"invalid x87 dispatch label {key}")
            size = HEADER_SIZE + 4 * len(tables[key]) if key in tables else 1
            va, pos = linked.locate(fields[0], b".data" if key in tables else b".text", size)
            if fields[2].lower() != f"{va:08x}":
                raise ValueError(f"incorrect x87 dispatch address for {key}")
            positions[key] = va, pos
    if names != positions.keys():
        raise ValueError("missing x87 dispatch labels")
    for name, group in tables.items():
        expected = tuple(positions[key][0] + delta for key, delta in group)
        actual = unpack_from(f"<{len(group)}I", linked.data, positions[name][1] + HEADER_SIZE)
        if actual != expected:
            raise ValueError(f"incorrect linked x87 dispatch pointers in {name}")
    print(f"Verified {sum(map(len, tables.values()))} x87 dispatch pointers in {path.name}")
