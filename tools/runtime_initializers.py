"""Verify the VC8 data-only member delimiting the four CRT initializer ranges."""

import re
from collections.abc import Mapping
from pathlib import Path

from coff import CODE, DIR32, Object, Symbol
from compare import Definition, Entry

# C++ constructors, C initializers, pre-terminators and terminators, in LINK order.
SECTIONS = {f".CRT$X{group}{side}": f"___x{group.lower()}_{side.lower()}"
            for group in "CIPT" for side in "AZ"}
READONLY_DWORD = 0x40300040  # read, align 4, initialized data


def check_ranges(addresses: dict[str, int]) -> None:
    end = None
    for group in "cipt":
        first, last = addresses[f"___x{group}_a"], addresses[f"___x{group}_z"]
        if (first <= 0 or first % 4 or last % 4 or last <= first
                or (end is not None and first != end + 4)):
            raise ValueError("invalid CRT initializer range")
        end = last


def check_sections(obj: Object, entries: dict[str, Entry]) -> None:
    """Only eight complete four-byte null sentinels may contribute to the image."""
    if any((s.external or s.is_function) and s.section <= 0 for s in obj.symbols.values()):
        raise ValueError("unexpected external symbol in CRT initializer member")
    locations = {}
    for number, section in obj.sections.items():
        symbols = [s for s in obj.symbols.values() if s.section == number]
        if section.name in (".drectve", ".debug$S", ".debug$T"):
            # LINK removes directives and discards debug information.
            required = 0x200 if section.name == ".drectve" else 0x02000000
            if (section.flags & CODE or not section.flags & required
                    or any(s.external or s.is_function for s in symbols)):
                raise ValueError("unexpected code or symbol in CRT initializer metadata")
            continue
        label = SECTIONS.get(section.name)
        if (not label or label in locations or section.flags != READONLY_DWORD
                or section.data != bytes(4) or section.relocations
                or len(symbols) != 2
                or Symbol(section.name, 0, number, False, external=False, static=True) not in symbols
                or Symbol(label, 0, number, False) not in symbols):
            raise ValueError(f"unexpected CRT initializer section {section.name}")
        entry = entries.get(label)
        if not entry or entry != Entry(entry.address, 4, "literal", label, "runtime"):
            raise ValueError(f"missing complete CRT initializer record for {label}")
        locations[label] = entry.address
    if len(locations) != len(SECTIONS):
        raise ValueError("missing CRT initializer section")
    check_ranges(locations)


def check_users(config: Mapping[str, str], definitions: dict[str, list[Definition]],
                entries: dict[str, Entry]) -> None:
    """Each public boundary must be used once by the designated full CRT function."""
    for action, groups in (("initialize", "ci"), ("terminate", "pt")):
        key = config[action]
        entry = entries.get(key)
        users = definitions.get(key, [])
        if not entry or entry.kind != "library" or entry.module != "runtime" or len(users) != 1:
            raise ValueError(f"missing unique CRT initializer user {key}")
        user = users[0]
        user.check_code(entry)
        expected = {f"___x{g}_{s}" for g in groups for s in "az"}
        if (user.symbol.offset or entry.size != len(user.section.data) or entry.prefix
                or user.section.name != ".text" or not user.section.flags & CODE):
            raise ValueError(f"incomplete CRT initializer user {key}")
        for rel in user.section.relocations:
            name = rel.target.name
            if name not in SECTIONS.values():
                continue
            if (name not in expected or rel.target != Symbol(name, 0, 0, False)
                    or rel.kind != DIR32 or user.section.data[rel.offset:rel.offset + 4] != bytes(4)):
                raise ValueError(f"invalid CRT initializer reference to {name}")
            expected.remove(name)
        if expected:
            raise ValueError(f"missing CRT initializer reference to {min(expected)}")


def check_map(path: Path, owner: str, providers: dict[str, str]) -> dict[str, int]:
    """The arrays may grow, but the named endpoints remain separate DATA rows."""
    segments, addresses = {}, {}
    public = False
    base = None
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Address", "Publics", "by", "Value"]:
            public = True
        if fields == ["Static", "symbols"]:
            public = False
        if len(fields) < 3:
            continue
        if fields[2] in SECTIONS:
            label = SECTIONS[fields[2]]
            if (public or label in segments or len(fields) != 4 or fields[1] != "00000004H"
                    or fields[-1] != "DATA"):
                raise ValueError(f"invalid CRT initializer subsection {label}")
            segments[label] = fields[0]
        elif fields[1] in SECTIONS.values():
            label = fields[1]
            loc = re.fullmatch(r"([0-9a-fA-F]{4}):([0-9a-fA-F]{8})", fields[0])
            if (not public or label in addresses or fields[0] != segments.get(label)
                    or len(fields) != 4 or not loc or not re.fullmatch(r"[0-9a-fA-F]{8}", fields[2])
                    or fields[-1] != owner or providers.get(label) != owner):
                raise ValueError(f"invalid CRT initializer label {label}")
            addresses[label] = address = int(fields[2], 16)
            position = int(loc[1], 16), address - int(loc[2], 16)
            if base is None:
                base = position
            if position != base or min(position) <= 0:
                raise ValueError(f"inconsistent CRT initializer location for {label}")
    if len(addresses) != len(SECTIONS):
        raise ValueError("missing CRT initializer labels")
    check_ranges(addresses)
    return addresses
