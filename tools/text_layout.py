"""Order public function COMDATs by their reviewed VAs and check VC8's actual MAP."""

import re
from collections import Counter
from dataclasses import dataclass
from pathlib import Path

from coff import CODE, SELECT_ANY, SELECT_NODUPLICATES, Object
from compare import Definition, Entry, providers
from project import TARGET

# The first PE section has the default x86 LINK section alignment of 4 KiB.
START = TARGET["image_base"] + 0x1000
ALIGN_MASK = 0x00F00000
ALIGN_16_BYTES = 0x00500000


@dataclass(frozen=True)
class Placement:
    address: int
    source: str


@dataclass(frozen=True)
class TextPrefix:
    end: int
    symbols: dict[str, Placement]
    aliases: dict[str, Placement]

    def write_order(self, path: Path) -> None:
        # /ORDER accepts decorated names, never addresses or object offsets.
        path.write_text("".join(name + "\n" for name in self.symbols), encoding="ascii")

    def check_map(self, path: Path) -> None:
        sections = []
        seen = set()
        for line in path.read_text(encoding="cp932", errors="replace").splitlines():
            fields = line.split()
            if len(fields) < 2:
                continue
            if fields[2:3] == [".text"]:
                sections.append(fields)
                continue
            name = fields[1]
            offset = re.fullmatch(r"([0-9a-fA-F]{4}):([0-9a-fA-F]{8})", fields[0])
            va = (int(fields[2], 16) if len(fields) >= 3
                  and re.fullmatch(r"[0-9a-fA-F]{8}", fields[2]) else 0)
            expected = self.symbols.get(name) or self.aliases.get(name)
            # Also inspect unexpected folds into this range. A legitimate weak
            # alias must come from the same COFF input as its fallback.
            inside = offset and int(offset[1], 16) == 1 and int(offset[2], 16) < self.end - START
            if expected is None and not inside and not START <= va < self.end:
                continue
            if (not expected or name in seen or not offset or int(offset[1], 16) != 1
                    or int(offset[2], 16) != expected.address - START or va != expected.address
                    or fields[3:-1] not in (["f"], ["f", "i"]) or fields[-1] != expected.source):
                raise ValueError(f"{path}: unexpected .text position, alias or provider for {name}")
            seen.add(name)
        if (len(sections) != 1 or len(sections[0]) != 4 or sections[0][0] != "0001:00000000"
                or not re.fullmatch("[0-9a-fA-F]{8}H", sections[0][1])
                or int(sections[0][1][:-1], 16) < self.end - START or sections[0][-1] != "CODE"):
            raise ValueError(f"{path}: missing or invalid initial .text section")
        missing = self.symbols.keys() - seen
        if missing:
            raise ValueError(f"{path}: missing ordered .text symbol {min(missing)}")


def text_prefix(end: int, objects: list[Path], entries: dict[str, Entry],
                index: dict[str, list[Definition]], owners: dict[str, str]) -> TextPrefix:
    """Require the complete contiguous sequence, including every registered alias."""
    if not isinstance(end, int) or end <= START or end % 16:
        raise ValueError("expected an aligned end for the reviewed .text prefix")
    names = Counter(p.name for p in objects)
    rows = sorted((e for e in entries.values() if e.is_code and e.start < end),
                  key=lambda e: (e.start, e.symbol))
    symbols, aliases = {}, {}
    following = START
    last = None
    for entry in rows:
        name = entry.symbol
        if (entry.kind not in ("function", "library", "compiler") or entry.start != entry.address
                or entry.size <= 0 or not re.fullmatch(r"[?@_][?@_$a-zA-Z0-9]+", name)):
            raise ValueError(f"{name}: invalid public .text symbol for /ORDER")
        if (entry.address, entry.size) != last:
            if entry.address != following:
                raise ValueError(f"{name}: gap or overlap in the reviewed .text prefix")
            last = (entry.address, entry.size)
            following = (entry.address + entry.size + 15) & ~15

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
        symbols[name] = Placement(entry.address, chosen.path.name)
        if name.startswith("??_G"):
            # VC8 also lists the vector deleting destructor when the object
            # declares it as a weak alias for the scalar deleting destructor.
            alias = "??_E" + name[4:]
            if alias not in entries and alias not in index:
                obj = Object.parse(chosen.path.read_bytes())
                weak = [s for s in obj.symbols.values() if s.name == alias]
                if (len(weak) == 1 and weak[0].fallback == name and weak[0].is_function
                        and not weak[0].section and not weak[0].offset):
                    aliases[alias] = symbols[name]
    if following != end:
        raise ValueError("incomplete .text prefix")
    return TextPrefix(end, symbols, aliases)
