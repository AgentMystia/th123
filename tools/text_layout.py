"""Order public function COMDATs by their reviewed VAs and check VC8's actual MAP."""

import re
from collections import Counter, defaultdict, deque
from collections.abc import Iterable, Iterator
from dataclasses import dataclass, field
from pathlib import Path

import pefile

from coff import CODE, SELECT_ANY, SELECT_NODUPLICATES, Object, Symbol
from compare import Definition, Entry, providers
from project import TARGET
from retail import Retail

# The first PE section has the default x86 LINK section alignment of 4 KiB.
START = TARGET["image_base"] + 0x1000
ALIGN_MASK = 0x00F00000
ALIGN_16_BYTES = 0x00500000


@dataclass(frozen=True)
class Placement:
    address: int
    source: str


@dataclass(frozen=True)
class Padding:
    original: int
    linked: int
    size: int


@dataclass(frozen=True)
class DirectCall:
    offset: int
    target: Entry
    owner: str


@dataclass(frozen=True)
class RetainedBody:
    """Complete library code kept once when LINK removes a duplicate name."""

    original: int
    linked: int
    data: bytes
    calls: tuple[DirectCall, ...] = ()

    def at(self, address: int, targets: dict[str, int] | None = None) -> bytes:
        """Resolve each checked zero-addend call from the actual caller's VA."""
        data = bytearray(self.data)
        for call in self.calls:
            target = call.target.address if targets is None else targets[call.target.symbol]
            end = call.offset + 4
            delta = target - (address + end)
            if not -(1 << 31) <= delta < 1 << 31:
                raise ValueError(f"out-of-range direct call to {call.target.symbol}")
            data[call.offset:end] = delta.to_bytes(4, "little", signed=True)
        return bytes(data)


def call_targets(path: Path | None, bodies: Iterable[RetainedBody], base: int,
                 size: int) -> tuple[dict[str, int], list[tuple[int, int]]]:
    """Read the public CRT entry points and their occupied .text ranges in each link."""
    expected = {call.target.symbol: call for body in bodies for call in body.calls}
    if not expected:
        return {}, []
    if path is None:
        raise ValueError("missing MAP for retained direct calls")
    targets = {}
    spans = []
    static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields == ["Static", "symbols"]:
            static = True
        if len(fields) < 2 or fields[1] not in expected:
            continue
        name = fields[1]
        call = expected[name]
        if (static or name in targets or len(fields) != 5 or fields[3:] != ["f", call.owner]
                or not re.fullmatch(r"0001:[0-9A-Fa-f]{8}", fields[0])
                or not re.fullmatch(r"[0-9A-Fa-f]{8}", fields[2])):
            raise ValueError(f"{path}: invalid direct call target {name}")
        pos = int(fields[0][5:], 16)
        stop = pos + call.target.size
        if (stop > size or base + pos != int(fields[2], 16)
                or any(pos < right and left < stop for left, right in spans)):
            raise ValueError(f"{path}: inconsistent direct call target {name}")
        spans.append((pos, stop))
        targets[name] = base + pos
    if targets.keys() != expected.keys():
        raise ValueError(f"{path}: missing direct call target")
    return targets, spans


@dataclass(frozen=True)
class TextPrefix:
    end: int
    symbols: dict[str, Placement]
    aliases: dict[str, Placement]
    catches: dict[str, Placement] = field(default_factory=dict)
    padding: tuple[Padding, ...] = ()
    unreferenced: dict[str, RetainedBody] = field(default_factory=dict)

    def write_order(self, path: Path) -> None:
        # VC8 x86 LINK adds the C linkage underscore itself, including for
        # stdcall names. Keep the full COFF spelling for verification.
        path.write_text("".join(name.removeprefix("_") + "\n" for name in self.symbols),
                        encoding="ascii")

    def check_image(self, path: Path, original: Retail | None, map_path: Path | None = None) -> None:
        """Verify alignment and retained copies of identical library code in the linked image."""
        if not self.padding and not self.unreferenced:
            return
        raw = path.read_bytes()
        try:
            pe = pefile.PE(data=raw, fast_load=True)
        except pefile.PEFormatError as error:
            raise ValueError(f"{path}: invalid diagnostic PE") from error
        if (pe.FILE_HEADER.Machine != 0x14C or pe.OPTIONAL_HEADER.Magic != 0x10B
                or pe.OPTIONAL_HEADER.ImageBase != TARGET["image_base"] or not pe.sections):
            raise ValueError(f"{path}: expected a VC8 x86 image at the target base")
        section = pe.sections[0]
        start = section.PointerToRawData
        if (section.Name != b".text\0\0\0" or not section.IMAGE_SCN_CNT_CODE
                or not section.IMAGE_SCN_MEM_EXECUTE
                or pe.OPTIONAL_HEADER.ImageBase + section.VirtualAddress != START
                or self.end - START > min(section.Misc_VirtualSize, section.SizeOfRawData)
                or start < pe.OPTIONAL_HEADER.SizeOfHeaders or start + section.SizeOfRawData > len(raw)):
            raise ValueError(f"{path}: missing or truncated initial .text section")
        size = min(section.Misc_VirtualSize, section.SizeOfRawData)
        targets, _ = call_targets(map_path, self.unreferenced.values(), START, size)
        if any(va < self.end for va in targets.values()):
            raise ValueError(f"{path}: direct call target overlaps ordered code")
        for name, body in self.unreferenced.items():
            pos = start + body.linked - START
            size = len(body.data)
            if (raw[pos:pos + size] != body.at(body.linked, targets)
                    or original is not None
                    and original.read(body.original, size, code=True) != body.at(body.original)):
                raise ValueError(f"{path}: inconsistent retained .text bytes for {name}")
        for gap in self.padding:
            expected = b"\xcc" * gap.size
            if original is not None and original.read(gap.original, gap.size, code=True) != expected:
                raise ValueError(f"unexpected original .text padding at {gap.original:#x}")
            pos = start + gap.linked - START
            if raw[pos:pos + gap.size] != expected:
                raise ValueError(f"{path}: unexpected linked .text padding at {gap.linked:#x}")

    def _catch_groups(self) -> dict[str, tuple[int, frozenset[str]]]:
        """ICF keeps all public names but attaches static labels to one copy."""
        parents = defaultdict(set)
        shapes = defaultdict(set)
        for name, place in self.symbols.items():
            parents[place.address].add(name)
        for label, place in self.catches.items():
            name, _, number = label.removeprefix("__catch$").rpartition("$")
            shapes[name].add((number, place.address))
        groups = {}
        for name, shape in shapes.items():
            start = self.symbols[name].address
            peers = parents[start]
            if len(peers) > 1 and all(shapes.get(peer) == shape for peer in peers):
                owners = frozenset(self.symbols[peer].source for peer in peers)
                for number, _ in shape:
                    groups[f"__catch${name}${number}"] = start, owners
        return groups

    def check_map(self, path: Path) -> None:
        groups = self._catch_groups()
        representatives = {}
        sections = []
        seen = set()
        static = False
        for line in path.read_text(encoding="cp932", errors="replace").splitlines():
            fields = line.split()
            if fields == ["Static", "symbols"]:
                static = True
                continue
            if len(fields) < 2:
                continue
            if fields[2:3] == [".text"]:
                sections.append(fields)
                continue
            name = fields[1]
            if name in self.unreferenced:
                raise ValueError(f"{path}: unexpected reference to {name}")
            offset = re.fullmatch(r"([0-9a-fA-F]{4}):([0-9a-fA-F]{8})", fields[0])
            va = (int(fields[2], 16) if len(fields) >= 3
                  and re.fullmatch(r"[0-9a-fA-F]{8}", fields[2]) else 0)
            expected = (self.symbols.get(name) or self.aliases.get(name)
                        or self.catches.get(name))
            # Also inspect unexpected folds into this range. A legitimate weak
            # alias must come from the same COFF input as its fallback.
            inside = offset and int(offset[1], 16) == 1 and int(offset[2], 16) < self.end - START
            if expected is None and not inside and not START <= va < self.end:
                continue
            owner = fields[-1]
            if name in groups:
                start, sources = groups[name]
                if owner not in sources or representatives.setdefault(start, owner) != owner:
                    raise ValueError(f"{path}: inconsistent folded catch provider for {name}")
            elif expected and owner != expected.source:
                raise ValueError(f"{path}: unexpected .text provider for {name}")
            if (not expected or name in seen or not offset or int(offset[1], 16) != 1
                    or (name in self.catches) != static
                    or int(offset[2], 16) != expected.address - START or va != expected.address
                    or fields[3:-1] not in (["f"], ["f", "i"])):
                raise ValueError(f"{path}: unexpected .text position, alias or provider for {name}")
            seen.add(name)
        if (len(sections) != 1 or len(sections[0]) != 4 or sections[0][0] != "0001:00000000"
                or not re.fullmatch("[0-9a-fA-F]{8}H", sections[0][1])
                or int(sections[0][1][:-1], 16) < self.end - START or sections[0][-1] != "CODE"):
            raise ValueError(f"{path}: missing or invalid initial .text section")
        missing = (self.symbols.keys() | self.catches.keys()) - seen
        if missing:
            raise ValueError(f"{path}: missing ordered .text symbol {min(missing)}")


def check_text_folds(path: Path, folds: dict[str, int], ordered_end: int,
                     objects: list[Path], entries: dict[str, Entry],
                     index: dict[str, list[Definition]], owners: dict[str, str]) -> None:
    """Each listed VC8 subsection must contain one complete, shared function body."""
    if not isinstance(folds, dict):
        raise ValueError("expected a table of folded .text subsections")
    if not folds:
        return
    rows = [line.split() for line in path.read_text(encoding="cp932", errors="replace").splitlines()]
    names = Counter(obj.name for obj in objects)
    for section, address in folds.items():
        if (not isinstance(section, str) or not re.fullmatch(r"\.text\$[a-zA-Z0-9]+", section)
                or type(address) is not int or address < START or address % 16):
            raise ValueError("invalid folded .text subsection")
        bodies = [e for e in entries.values() if e.is_code and e.start == address]
        if len(bodies) < 2 or len({e.size for e in bodies}) != 1 or bodies[0].size <= 0:
            raise ValueError(f"expected one shared body for {section}")
        size = bodies[0].size
        expected = {}
        for entry in bodies:
            defs = providers(entry, entries, index, owners)
            if not defs:
                raise ValueError(f"missing folded definition of {entry.symbol}")
            body = defs[0]
            body.check_code(entry)
            if (entry.start != entry.address or not body.symbol.external or body.symbol.offset
                    or body.section.name != section or body.section.selection != SELECT_ANY
                    or not body.section.flags & CODE or len(body.section.data) != size
                    or body.section.flags & ALIGN_MASK != ALIGN_16_BYTES
                    or body.path not in objects or names[body.path.name] != 1):
                raise ValueError(f"expected a complete, unambiguous COMDAT for {entry.symbol}")
            expected[entry.symbol] = body.path.name
        headers = [row for row in rows if row[2:3] == [section]]
        if (len(headers) != 1 or headers[0][1:] != [f"{size:08x}H", section, "CODE"]
                or not re.fullmatch(r"0001:[0-9a-fA-F]{8}", headers[0][0])):
            raise ValueError(f"missing or malformed MAP section {section}")
        location = headers[0][0]
        first = START + int(location[5:], 16)
        if first < ordered_end or first % 16:
            raise ValueError(f"invalid position of {section}")
        seen = set()
        for row in rows:
            if len(row) < 3 or row in headers:
                continue
            name = row[1]
            va = int(row[2], 16) if re.fullmatch("[0-9a-fA-F]{8}", row[2]) else 0
            if name not in expected and not first <= va < first + size and row[0] != location:
                continue
            if (name in seen or expected.get(name) != row[-1] or row[0] != location or va != first
                    or row[3:-1] not in (["f"], ["f", "i"])):
                raise ValueError(f"unexpected position or provider for {name} in {section}")
            seen.add(name)
        if seen != expected.keys():
            raise ValueError(f"missing folded MAP symbol in {section}")


@dataclass(frozen=True)
class TextLayout:
    original: TextPrefix
    ordered: TextPrefix


class _LayoutInputs:
    """Consume nonoverlapping ranges in VA order, including aliases at each VA."""

    def __init__(self, objects: list[Path], entries: dict[str, Entry],
                 index: dict[str, list[Definition]], owners: dict[str, str],
                 matcher_members: tuple[Path, ...] = ()):
        self.entries = entries
        self.index = index
        self.owners = owners
        self.names = Counter(p.name for p in objects)
        self.objects = set(objects)
        self.matcher_members = set(matcher_members)
        if (len(self.matcher_members) != len(matcher_members)
                or not self.matcher_members <= self.objects):
            raise ValueError("missing or repeated matcher object for .text ordering")
        self.pending = deque(sorted((e for e in entries.values() if e.is_code),
                                    key=lambda e: (e.start, e.symbol)))
        self.labels = [name for name in index if name.startswith("__catch$")]
        self.destructors: dict[Path, list[Symbol]] = {}

    def prefix(self, end: int) -> TextPrefix:
        if type(end) is not int or end <= START or end % 16:
            raise ValueError("expected an aligned end for the reviewed .text prefix")
        return _append(TextPrefix(START, {}, {}), START, end, self)

    def interval(self, start: int, end: int) -> Iterator[Entry]:
        # A partial body coming from the preceding gap must still be rejected.
        while self.pending and self.pending[0].start < end:
            entry = self.pending.popleft()
            if start == START or entry.start >= start or entry.start + entry.size > start:
                yield entry


def text_layout(end: int, ranges: list[list[int]], objects: list[Path], entries: dict[str, Entry],
                index: dict[str, list[Definition]], owners: dict[str, str], *,
                matcher_members: tuple[Path, ...] = ()) -> TextLayout:
    """Place each complete interval after the preceding ones, preserving its internal distances."""
    inputs = _LayoutInputs(objects, entries, index, owners, matcher_members)
    original = inputs.prefix(end)
    if not isinstance(ranges, list) or not ranges:
        raise ValueError("missing reviewed .text ranges")
    ordered = original
    for bounds in ranges:
        if (not isinstance(bounds, list) or len(bounds) != 2
                or not all(type(i) is int for i in bounds)):
            raise ValueError("expected a pair of .text addresses")
        start, stop = bounds
        if start < end or start % 16 or stop <= start:
            raise ValueError("invalid, overlapping or out-of-order .text ranges")
        ordered = _append(ordered, start, stop, inputs)
        end = stop
    return TextLayout(original, ordered)


def text_prefix(end: int, objects: list[Path], entries: dict[str, Entry],
                index: dict[str, list[Definition]], owners: dict[str, str]) -> TextPrefix:
    """Require the complete contiguous sequence, including every registered alias."""
    return _LayoutInputs(objects, entries, index, owners).prefix(end)


def _append(previous: TextPrefix, start: int, end: int, inputs: _LayoutInputs) -> TextPrefix:
    entries, index = inputs.entries, inputs.index
    symbols, aliases = previous.symbols.copy(), previous.aliases.copy()
    catches = previous.catches.copy()
    padding = list(previous.padding)
    chosen_bodies = {}
    destructors = inputs.destructors
    base = (previous.end + 15) & ~15
    following = start
    last = None
    for entry in inputs.interval(start, end):
        name = entry.symbol
        if (entry.kind not in ("function", "library", "compiler") or entry.start != entry.address
                or entry.size <= 0 or not re.fullmatch(r"[?@_][?@_$a-zA-Z0-9]+", name)):
            raise ValueError(f"{name}: invalid public .text symbol for /ORDER")
        if (entry.address, entry.size) != last:
            if entry.address != following:
                raise ValueError(f"{name}: gap or overlap in the reviewed .text interval")
            last = (entry.address, entry.size)
            body_end = entry.address + entry.size
            following = (body_end + 15) & ~15
            # The last body of a packed range ends before its next alignment.
            # Its distance to an unrelated range has no counterpart in the original.
            gap = min(end, following) - body_end
            if gap > 0:
                padding.append(Padding(body_end, base + body_end - start, gap))

        definitions = providers(entry, entries, index, inputs.owners)
        if not definitions:
            raise ValueError(f"{name}: no object for the ordered .text symbol")
        chosen = definitions[0]
        chosen.check_code(entry)
        section = chosen.section
        if (not chosen.symbol.external or chosen.symbol.offset or section.name != ".text"
                or section.selection not in (SELECT_ANY, SELECT_NODUPLICATES)
                or not section.flags & CODE or section.flags & ALIGN_MASK != ALIGN_16_BYTES
                or len(section.data) != entry.size or chosen.path not in inputs.objects
                or inputs.names[chosen.path.name] != 1):
            raise ValueError(f"{name}: expected a complete 16-byte aligned COMDAT and unique MAP owner")
        # The diagnostic application links these exact inputs through matcher.lib.
        source = chosen.path.name
        if chosen.path in inputs.matcher_members:
            source = "matcher:" + source
        symbols[name] = Placement(base + entry.address - start, source)
        chosen_bodies[name] = chosen
        if name.startswith("??_G"):
            # VC8 also lists the vector deleting destructor when the object
            # declares it as a weak alias for the scalar deleting destructor.
            alias = "??_E" + name[4:]
            if alias not in entries and alias not in index:
                if chosen.path not in destructors:
                    obj = Object.parse(chosen.path.read_bytes())
                    destructors[chosen.path] = [s for s in obj.symbols.values()
                                                if s.name.startswith("??_E")]
                weak = [s for s in destructors[chosen.path] if s.name == alias]
                if (len(weak) == 1 and weak[0].fallback == name and weak[0].is_function
                        and not weak[0].section and not weak[0].offset):
                    aliases[alias] = symbols[name]
    # The prefix ends at the next aligned VA. Later ranges end just past
    # their last body, potentially adjacent to non-aligned runtime code.
    if last is None:
        raise ValueError("empty .text interval")
    expected_end = following if start == START else last[0] + last[1]
    if expected_end != end:
        raise ValueError("incomplete .text interval")
    # VC8 lists in-function catch blocks as static functions in the MAP.
    # A label follows its COMDAT. It is never a separate /ORDER input.
    for label in inputs.labels:
        parent, _, number = label.removeprefix("__catch$").rpartition("$")
        body = chosen_bodies.get(parent)
        if body is None:
            continue
        for local in index[label]:
            symbol = local.symbol
            if local.path != body.path or symbol.section != body.symbol.section:
                continue
            if (not re.fullmatch("[0-9]+", number) or local.section is not body.section
                    or symbol.name != label or not symbol.static or symbol.external
                    or not symbol.is_function or symbol.fallback is not None
                    or not 0 < symbol.offset < len(body.section.data)
                    or label in entries or label in catches):
                raise ValueError(f"{label}: invalid local .text catch block")
            catches[label] = Placement(symbols[parent].address + symbol.offset, symbols[parent].source)
    return TextPrefix(base + end - start, symbols, aliases, catches, tuple(padding))
