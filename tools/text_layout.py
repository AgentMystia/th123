"""Order public function COMDATs by their reviewed VAs and check VC8's actual MAP."""

import re
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path

import pefile

from coff import CODE, SELECT_ANY, SELECT_NODUPLICATES, Object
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
class TextPrefix:
    end: int
    symbols: dict[str, Placement]
    aliases: dict[str, Placement]
    catches: dict[str, Placement] = field(default_factory=dict)
    padding: tuple[Padding, ...] = ()

    def write_order(self, path: Path) -> None:
        # VC8 x86 LINK adds the C linkage underscore itself, including for
        # stdcall names. Keep the full COFF spelling for verification.
        path.write_text("".join(name.removeprefix("_") + "\n" for name in self.symbols),
                        encoding="ascii")

    def check_padding(self, path: Path, original: Retail | None) -> None:
        """Verify file-backed alignment in VC8's temporary image before it is removed."""
        if not self.padding:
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
        for gap in self.padding:
            expected = b"\xcc" * gap.size
            if original is not None and original.read(gap.original, gap.size, code=True) != expected:
                raise ValueError(f"unexpected original .text padding at {gap.original:#x}")
            pos = start + gap.linked - START
            if raw[pos:pos + gap.size] != expected:
                raise ValueError(f"{path}: unexpected linked .text padding at {gap.linked:#x}")

    def check_map(self, path: Path) -> None:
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
            if (not expected or name in seen or not offset or int(offset[1], 16) != 1
                    or (name in self.catches) != static
                    or int(offset[2], 16) != expected.address - START or va != expected.address
                    or fields[3:-1] not in (["f"], ["f", "i"]) or fields[-1] != expected.source):
                raise ValueError(f"{path}: unexpected .text position, alias or provider for {name}")
            seen.add(name)
        if (len(sections) != 1 or len(sections[0]) != 4 or sections[0][0] != "0001:00000000"
                or not re.fullmatch("[0-9a-fA-F]{8}H", sections[0][1])
                or int(sections[0][1][:-1], 16) < self.end - START or sections[0][-1] != "CODE"):
            raise ValueError(f"{path}: missing or invalid initial .text section")
        missing = (self.symbols.keys() | self.catches.keys()) - seen
        if missing:
            raise ValueError(f"{path}: missing ordered .text symbol {min(missing)}")


@dataclass(frozen=True)
class TextLayout:
    original: TextPrefix
    ordered: TextPrefix


def text_layout(end: int, ranges: list[list[int]], objects: list[Path], entries: dict[str, Entry],
                index: dict[str, list[Definition]], owners: dict[str, str]) -> TextLayout:
    """Place each complete interval after the preceding ones, preserving its internal distances."""
    original = text_prefix(end, objects, entries, index, owners)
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
        ordered = _append(ordered, start, stop, objects, entries, index, owners)
        end = stop
    return TextLayout(original, ordered)


def text_prefix(end: int, objects: list[Path], entries: dict[str, Entry],
                index: dict[str, list[Definition]], owners: dict[str, str]) -> TextPrefix:
    """Require the complete contiguous sequence, including every registered alias."""
    if type(end) is not int or end <= START or end % 16:
        raise ValueError("expected an aligned end for the reviewed .text prefix")
    return _append(TextPrefix(START, {}, {}), START, end, objects, entries, index, owners)


def _append(previous: TextPrefix, start: int, end: int, objects: list[Path],
            entries: dict[str, Entry], index: dict[str, list[Definition]],
            owners: dict[str, str]) -> TextPrefix:
    names = Counter(p.name for p in objects)
    rows = sorted((e for e in entries.values() if e.is_code and e.start < end
                   and (start == START or e.start >= start or e.start + e.size > start)),
                  key=lambda e: (e.start, e.symbol))
    symbols, aliases = previous.symbols.copy(), previous.aliases.copy()
    catches = previous.catches.copy()
    padding = list(previous.padding)
    chosen_bodies = {}
    destructors = {}
    base = (previous.end + 15) & ~15
    following = start
    last = None
    for entry in rows:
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

        definitions = providers(entry, entries, index, owners)
        if not definitions:
            raise ValueError(f"{name}: no object for the ordered .text symbol")
        chosen = definitions[0]
        chosen.check_code(entry)
        section = chosen.section
        if (not chosen.symbol.external or chosen.symbol.offset or section.name != ".text"
                or section.selection not in (SELECT_ANY, SELECT_NODUPLICATES)
                or not section.flags & CODE or section.flags & ALIGN_MASK != ALIGN_16_BYTES
                or len(section.data) != entry.size or chosen.path not in objects
                or names[chosen.path.name] != 1):
            raise ValueError(f"{name}: expected a complete 16-byte aligned COMDAT and unique MAP owner")
        symbols[name] = Placement(base + entry.address - start, chosen.path.name)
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
    for label, definitions in index.items():
        if not label.startswith("__catch$"):
            continue
        parent, _, number = label.removeprefix("__catch$").rpartition("$")
        body = chosen_bodies.get(parent)
        if body is None:
            continue
        for local in definitions:
            symbol = local.symbol
            if local.path != body.path or symbol.section != body.symbol.section:
                continue
            if (not re.fullmatch("[0-9]+", number) or local.section is not body.section
                    or symbol.name != label or not symbol.static or symbol.external
                    or not symbol.is_function or symbol.fallback is not None
                    or not 0 < symbol.offset < len(body.section.data)
                    or label in entries or label in catches):
                raise ValueError(f"{label}: invalid local .text catch block")
            catches[label] = Placement(symbols[parent].address + symbol.offset, body.path.name)
    return TextPrefix(base + end - start, symbols, aliases, catches, tuple(padding))
