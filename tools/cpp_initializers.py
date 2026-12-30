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
class InitializerCode:
    section: int
    size: int
    original: int | None


@dataclass(frozen=True)
class Initializer:
    owner: Path
    label: str
    target: str
    original: int | None
    code: InitializerCode
    group: str = DEFAULT_GROUP
    input_index: int = 0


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
    bodies = [n for n, section in obj.sections.items() if section.name == ".text$yc"]
    if Counter(bodies) != Counter(s.code.section for s in result):
        raise ValueError(f"{path}: incomplete or shared .text$yc contribution")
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
        marker = Symbol(".text$yc", 0, target.section, False, external=False, static=True)
        symbols_here = [s for s in obj.symbols.values() if s.section == target.section]
        if len(symbols_here) != 2 or marker not in symbols_here:
            raise ValueError(f"{path}: invalid .text$yc symbols for {target.name}")
        # A placement is evidence for the entire section. Never credit just the
        # pointers which happen to be in the desired order in a /GL group.
        address = first.address + pos if first else None
        expected = Entry(address, count * 4, "literal", label.name, "initializers", pos) if first else None
        function = entries.get(target.name)
        if (entries.get(label.name) != expected
                or first and (not function or function.kind != "compiler" or function.prefix
                              or function.symbol != target.name or function.size != len(code.data))):
            raise ValueError(f"{path}: incomplete {group} record for {label.name}")
        body = InitializerCode(target.section, len(code.data), function.address if first else None)
        result.append(Initializer(path, label.name, target.name, address, body, group))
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
        for index, path in enumerate(objects):
            data = path.read_bytes()
            if PREFIX.encode() not in data and b".text$yc" not in data:
                continue
            items = contribution(path, Object.parse(data), entries)
            if items and names[path.name] != 1:
                raise ValueError(f"ambiguous initializer owner {path.name}")
            result.extend(replace(item, input_index=index) for item in items)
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
        # Only the short gap up to the next 16-byte boundary can be fill.
        # A gap spanning another aligned address may contain unregistered code.
        previous = None
        bodies = [(s.code.original, s.code.size) for s in result if s.code.original is not None]
        for address, size in sorted(bodies):
            if address % 16 or (previous is not None and address < previous):
                raise ValueError(f"unaligned or overlapping constructor at {address:08x}")
            if original is not None and previous is not None and 0 < address - previous < 16:
                gap = address - previous
                if original.read(previous, gap, code=True) != b"\xcc" * gap:
                    raise ValueError(f"unexpected constructor padding before {address:08x}")
            previous = address + size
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
        items = sorted((replace(s, input_index=ranks[s.owner]) for s in self.items),
                       key=lambda item: (item.group, item.input_index))
        positions = [item.original for item in items if item.original is not None]
        if positions != sorted(positions):
            raise ValueError("inconsistent C++ initializer order across sections")
        return result, Initializers(tuple(items), self.first)

    def subset(self, copies: dict[Path, Path]) -> "Initializers":
        return Initializers(tuple(replace(s, owner=copies[s.owner]) for s in self.items if s.owner in copies))

    def check_link(self, path: Path, data: bytes, boundaries: dict[str, int],
                   locate: Callable[[str, bytes, int], tuple[int, int]]) -> None:
        """Read the table and require the exact local symbol and provider at each position."""
        targets = {s.target: s for s in self.items}
        # Code has no stage suffix. LINK concatenates whole .text$yc sections
        # in input order and then by COFF section number, independently of XC*.
        bodies = sorted(self.items, key=lambda s: (s.input_index, s.code.section))
        code_size = 0
        for item in bodies:
            code_size = ((code_size + 15) & ~15) + item.code.size
        code = None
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
            elif len(fields) >= 3 and fields[2] == ".text$yc":
                if (code is not None or public or static
                        or fields[1:] != [f"{code_size:08x}H", ".text$yc", "CODE"]):
                    raise ValueError(f"invalid .text$yc subsection in {path}")
                code = locate(fields[0], b".text", code_size)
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
            elif len(fields) >= 2 and fields[1].startswith("??__E"):
                name = fields[1]
                if name not in targets:
                    raise ValueError(f"unexpected local initializer {name} in {path}")
                item = targets[name]
                address, offset = locate(fields[0], b".text", item.code.size)
                if (not public or not static or name in addresses
                        or fields[2:] != [f"{address:08x}", "f", item.owner.name]):
                    raise ValueError(f"invalid local initializer {name} in {path}")
                addresses[name] = (address, offset)
        if (start is None or expected or table + position != boundaries["___xc_z"]
                or addresses.keys() != targets.keys() or len({a for a, _ in addresses.values()}) != len(targets)):
            raise ValueError(f"missing C++ initializer in {path}")
        if code is None or code[0] % 16:
            raise ValueError(f"missing or misaligned .text$yc in {path}")
        check_code(path, data, bodies, addresses, *code)
        for i, item in enumerate(self.items):
            pointer, = unpack_from("<I", data, start + i * 4)
            if pointer != addresses[item.target][0]:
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


def check_code(path: Path, data: bytes, bodies: list[Initializer], addresses: dict[str, tuple[int, int]],
               base: int, start: int) -> None:
    """Check each real body offset and the fill bytes strictly between adjacent bodies."""
    cursor = padding = runs = shared = 0
    previous = shift = None
    for item in bodies:
        offset = (cursor + 15) & ~15
        address, pos = addresses[item.target]
        if (address, pos) != (base + offset, start + offset):
            raise ValueError(f"incorrect .text$yc position for {item.target} in {path}")
        gap = offset - cursor
        if data[start + cursor:pos] != b"\xcc" * gap:
            raise ValueError(f"incorrect .text$yc padding before {item.target} in {path}")
        padding += gap
        original = item.code.original
        if original is not None:
            if previous is None or original != ((previous + 15) & ~15):
                shift = address - original
                runs += 1
            else:
                if address - original != shift:
                    raise ValueError(f"different relative distance to {item.target} in {path}")
                shared += gap
        previous = original + item.code.size if original is not None else None
        cursor = offset + item.code.size
    print(f"{len(bodies)} .text$yc entries verified in {path.name}, "
          f"{cursor - padding} B code, {padding} B alignment, "
          f"original runs {runs}, shared alignment {shared} B")
