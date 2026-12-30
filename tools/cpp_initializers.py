"""Check VC8 C++ dynamic initializers, including their order in each LINK image."""

from collections import Counter
from collections.abc import Callable
from dataclasses import dataclass, replace
from pathlib import Path
from struct import pack, unpack_from

from coff import DIR32, SELECT_ANY, Object, Symbol
from compare import Definition, Entry
from retail import Retail
from runtime_initializers import READONLY_DWORD

PREFIX = ".CRT$XC"
DEFAULT_GROUP = PREFIX + "U"
GROUPS = (DEFAULT_GROUP, PREFIX + "V", PREFIX + "W", PREFIX + "X")
DYNAMIC_CODE = 0x60501020  # read, execute, align 16, COMDAT, code


@dataclass(frozen=True)
class Initializer:
    owner: Path
    label: str
    target: str
    original: int | None
    group: str = DEFAULT_GROUP


def contribution(path: Path, obj: Object, entries: dict[str, Entry]) -> list[Initializer]:
    """Accept whole compiler-emitted contributions, including unplaced ones."""
    seen = set()
    result = []
    for number, section in obj.sections.items():
        if not section.name.startswith(PREFIX):
            continue
        if section.name not in GROUPS or section.name in seen:
            raise ValueError(f"{path}: unexpected or repeated {section.name} contribution")
        seen.add(section.name)
        result.extend(checked_section(path, obj, number, entries))
    return result


def checked_section(path: Path, obj: Object, number: int, entries: dict[str, Entry]) -> list[Initializer]:
    section = obj.sections[number]
    group = section.name
    marker = Symbol(group, 0, number, False, external=False, static=True)
    labels = [s for s in obj.symbols.values() if s.section == number]
    count = len(section.relocations)
    if (not count or section.flags != READONLY_DWORD or section.selection or section.associated
            or section.data != bytes(count * 4) or labels.count(marker) != 1 or len(labels) != count + 1):
        raise ValueError(f"{path}: invalid {group} contribution")
    labels.remove(marker)
    labels.sort(key=lambda s: s.offset)
    names = Counter(s.name for s in obj.symbols.values())
    symbols = {s.name: s for s in obj.symbols.values()}
    first = entries.get(labels[0].name)
    if group != DEFAULT_GROUP and not first:
        raise ValueError(f"{path}: missing placement for {group}")
    result = []
    for i, (label, rel) in enumerate(zip(labels, section.relocations)):
        pos = 4 * i
        target = rel.target
        code = obj.sections.get(target.section)
        variable = label.name.removeprefix("_").removesuffix("$initializer$")
        if (not variable or label.name != f"_{variable}$initializer$" or names[label.name] != 1
                or label != Symbol(label.name, pos, number, False, external=False, static=True)
                or rel.offset != pos or rel.kind != DIR32 or names[target.name] != 1
                or symbols.get(target.name) != target or not target.name.startswith(f"??__E{variable}@")
                or not target.name.endswith("@@YAXXZ")
                or target != Symbol(target.name, 0, target.section, True, external=False, static=True)
                or not code or code.name != ".text$yc" or code.flags != DYNAMIC_CODE
                or not code.data or code.selection != SELECT_ANY or code.associated):
            raise ValueError(f"{path}: invalid dynamic initializer {label.name}")
        # A placement is evidence for the entire section. Never credit just the
        # pointers which happen to be in the desired order in a /GL group.
        address = first.address + pos if first else None
        expected = Entry(address, count * 4, "literal", label.name, "initializers", pos) if first else None
        function = entries.get(target.name)
        if (entries.get(label.name) != expected
                or first and (not function or function.kind != "compiler" or function.prefix
                              or function.symbol != target.name or function.size != len(code.data))):
            raise ValueError(f"{path}: incomplete {group} record for {label.name}")
        result.append(Initializer(path, label.name, target.name, address, group))
    return result


@dataclass(frozen=True)
class Initializers:
    items: tuple[Initializer, ...]
    first: int | None = None

    @classmethod
    def collect(cls, objects: list[Path], entries: dict[str, Entry],
                original: Retail | None = None) -> "Initializers":
        """Use actual link input order, independently of the catalog order."""
        names = Counter(p.name for p in objects)
        result = []
        for path in objects:
            data = path.read_bytes()
            if PREFIX.encode() not in data:
                continue
            items = contribution(path, Object.parse(data), entries)
            if items and names[path.name] != 1:
                raise ValueError(f"ambiguous initializer owner {path.name}")
            result.extend(items)
        start = entries["___xc_a"].address + 4
        end = entries["___xc_z"].address
        slots = range(start, end, 4)
        recorded = {s.label: s.original for s in result if s.original is not None}
        catalog = {k: e.address for k, e in entries.items() if start <= e.address < end}
        if (not result or len(result) > len(slots)
                or len({s.label for s in result}) != len(result)
                or len({s.target for s in result}) != len(result)
                or recorded != catalog or len(set(recorded.values())) != len(recorded)
                or any(addr not in slots for addr in recorded.values())):
            raise ValueError("inconsistent C++ initializer table")
        # Snapshot builds instead validate every placed relocation in check_records.
        if original is not None:
            for item in result:
                if (item.original is not None
                        and original.read(item.original, 4) != pack("<I", entries[item.target].address)):
                    raise ValueError(f"incorrect original initializer for {item.label}")
        # LINK sorts subsection suffixes first, preserving input order within each.
        result.sort(key=lambda item: item.group)
        return cls(tuple(result), start)

    def arrange(self, objects: list[Path], index: dict[str, list[Definition]],
                owners: dict[str, str]) -> tuple[list[Path], "Initializers"]:
        """LINK concatenates non-COMDAT contributions in object order."""
        placed = {}
        for item in self.items:
            if item.original is not None:
                placed.setdefault(item.owner, item.original)
        if not placed:
            return objects, self
        order = sorted(placed, key=placed.get)
        # Put these inputs where the first constructor's object normally goes.
        # A selected COMDAT in the group must still precede every competing copy.
        ranks = {path: i for i, path in enumerate(objects)}
        at = ranks[order[0]]
        for item in self.items:
            if item.original is None:
                at = min(at, ranks[item.owner])
        for name in owners:
            copies = index.get(name, [])
            if copies and copies[0].path in placed:
                for copy in copies[1:]:
                    if copy.path not in placed:
                        at = min(at, ranks[copy.path])
        result = [*(p for p in objects[:at] if p not in placed), *order,
                  *(p for p in objects[at:] if p not in placed)]
        ranks = {path: i for i, path in enumerate(result)}
        for name in owners:
            copies = index.get(name, [])
            if copies and min(copies, key=lambda d: ranks[d.path]) != copies[0]:
                raise ValueError(f"initializer order would change the selected provider of {name}")
        items = sorted(self.items, key=lambda item: (item.group, ranks[item.owner]))
        positions = [item.original for item in items if item.original is not None]
        if positions != sorted(positions):
            raise ValueError("inconsistent C++ initializer order across sections")
        return result, Initializers(tuple(items), self.first)

    def subset(self, copies: dict[Path, Path]) -> "Initializers":
        return Initializers(tuple(replace(s, owner=copies[s.owner]) for s in self.items if s.owner in copies))

    def check_link(self, path: Path, data: bytes, boundaries: dict[str, int],
                   locate: Callable[[str, bytes, int], tuple[int, int]]) -> None:
        """Read the table and require the exact local symbol and provider at each position."""
        owners = {s.target: s.owner.name for s in self.items}
        groups = Counter(s.group for s in self.items)
        expected = sorted(groups)
        table = boundaries["___xc_a"] + 4
        position = 0
        start = None
        addresses = {}
        static = public = False
        for line in path.read_text(encoding="cp932", errors="replace").splitlines():
            fields = line.split()
            if fields[:4] == ["Address", "Publics", "by", "Value"]:
                public = True
            elif fields == ["Static", "symbols"]:
                static = True
            elif (len(fields) >= 3 and fields[2].startswith(PREFIX)
                  and fields[2] not in (".CRT$XCA", ".CRT$XCZ")):
                group = fields[2]
                size = 4 * groups[group]
                if (not expected or group != expected[0] or public or static
                        or fields[1:] != [f"{size:08x}H", group, "DATA"]):
                    raise ValueError(f"invalid {group} subsection in {path}")
                expected.pop(0)
                address, offset = locate(fields[0], b".rdata", size)
                if start is None:
                    start = offset
                if address != table + position or offset != start + position:
                    raise ValueError(f"incorrect {group} boundaries in {path}")
                position += size
            elif len(fields) >= 2 and fields[1] in owners:
                name = fields[1]
                address, _ = locate(fields[0], b".text", 1)
                if (not public or not static or name in addresses
                        or fields[2:] != [f"{address:08x}", "f", owners[name]]):
                    raise ValueError(f"invalid local initializer {name} in {path}")
                addresses[name] = address
        if (start is None or expected or table + position != boundaries["___xc_z"]
                or addresses.keys() != owners.keys() or len(set(addresses.values())) != len(owners)):
            raise ValueError(f"missing C++ initializer in {path}")
        for i, item in enumerate(self.items):
            pointer, = unpack_from("<I", data, start + i * 4)
            if pointer != addresses[item.target]:
                raise ValueError(f"wrong {item.group} pointer {i} for {item.target} in {path}")
        if self.first is not None:
            length = 0
            for item in self.items:
                if item.original != self.first + 4 * length:
                    break
                length += 1
            if any(s.original == self.first + 4 * length for s in self.items):
                raise ValueError(f"interrupted C++ initializer prefix in {path}")
            print(f"{length} C++ initializer pointers verified at original relative offsets from slot zero")
        count = sum(s.original is not None for s in self.items)
        print(f"{len(self.items)} C++ initializer pointers verified in {path.name}, "
              f"{count} with original positions in complete COFF contributions")
