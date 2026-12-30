"""Check VC8's static C initializer and pre-termination pointers."""

import hashlib
import re
from collections.abc import Iterator, Mapping
from dataclasses import dataclass
from pathlib import Path
from struct import unpack_from
from types import MappingProxyType

import pefile

from coff import CODE, COMDAT, DIR32, SELECT_NODUPLICATES, Object, Section, Symbol
from compare import LOCAL_PREFIX, Definition, Entry
from cpp_initializers import Initializers
from runtime_initializers import READONLY_DWORD

# Both startup variants contribute an XIY pointer. Only wincrt0 belongs
# to the application. Neither variant contributes a counted XIY literal.
CONSOLE = "build/intel/mt_obj/crt0.obj"
WINDOWS = "build/intel/mt_obj/wincrt0.obj"
RANGES = {"i": ("XIC", "XIY"), "p": ("XPX", "XPXA")}


def pointer(obj: Object, group: str, target: str) -> tuple[Symbol, Section, Symbol]:
    name = ".CRT$" + group
    parts = [(n, s) for n, s in obj.sections.items() if s.name == name]
    if len(parts) != 1:
        raise ValueError(f"expected a single {name} pointer for {target}")
    (number, section), = parts
    label = "_pinit" if group.startswith("XI") else "_pterm"
    local = Symbol(label, 0, number, False, external=False, static=True)
    marker = Symbol(name, 0, number, False, external=False, static=True)
    labels = [s for s in obj.symbols.values() if s.section == number or s.name == label]
    if (section.flags != READONLY_DWORD or section.selection or section.data != bytes(4)
            or len(labels) != 2 or set(labels) != {local, marker} or len(section.relocations) != 1):
        raise ValueError(f"invalid {name} callback section for {target}")
    rel, = section.relocations
    callee = rel.target
    if (rel.offset or rel.kind != DIR32 or callee != Symbol(target, 0, callee.section, True)
            or [s for s in obj.symbols.values() if s.name == target] != [callee]):
        raise ValueError(f"expected an unambiguous {name} callback to {target}")
    return local, section, callee


def check_startup(obj: Object, target: str) -> None:
    _, _, callee = pointer(obj, "XIY", target)
    markers = [s for s in obj.symbols.values() if s.name == "___app_type"]
    if (callee.section != 0 or len(markers) != 1 or markers[0].section <= 0
            or markers[0] != Symbol("___app_type", 0, markers[0].section, False)):
        raise ValueError("unexpected VC8 startup callback or application type")


@dataclass(frozen=True, init=False)
class Callbacks:
    groups: Mapping[str, tuple[str, ...]]
    console_digest: str

    def __init__(self, groups: dict, members: Iterator[tuple[str, bytes]]):
        if (not isinstance(groups, dict) or groups.keys() != {"XIC", "XIY", "XPX", "XPXA"}
                or not all(isinstance(v, list) and len(v) == (5 if k == "XIC" else 1)
                           and all(isinstance(s, str) and s for s in v) for k, v in groups.items())
                or len({s for v in groups.values() for s in v}) != 8):
            raise ValueError("invalid VC8 runtime callback groups")
        # The subset link searches crt0.obj for startup data. Verify the
        # corresponding pointer without selecting any of its code.
        sources = [(k, data) for k, data in members if Path(k).name.lower() == "crt0.obj"]
        if len(sources) != 1 or sources[0][0] != CONSOLE:
            raise ValueError("missing or ambiguous VC8 console startup member")
        data = sources[0][1]
        check_startup(Object.parse(data), groups["XIY"][0])
        object.__setattr__(self, "console_digest", hashlib.sha256(data).hexdigest())
        object.__setattr__(self, "groups", MappingProxyType({k: tuple(v) for k, v in groups.items()}))

    def record(self) -> dict:
        return {"console": {CONSOLE: self.console_digest},
                "groups": {k: list(v) for k, v in self.groups.items()}}

    def definitions(self, objects: Mapping[str, bytes], selected: dict[str, list[Definition]],
                    records: dict[str, Entry]) -> dict[str, Definition]:
        """Bind each member-local _pinit or _pterm to its verified public function."""
        names = {Path(k).name: k for k in objects}
        result = {}
        for key, groups in RANGES.items():
            cursor = records[f"___x{key}_a"].address + 4
            for group in groups:
                for target in self.groups[group]:
                    functions = selected.get(target, [])
                    if len(functions) != 1:
                        raise ValueError(f"missing unique runtime callback {target}")
                    function, = functions
                    entry = records[target]
                    section = function.section
                    if (entry.kind != "library" or entry.module != "runtime" or entry.prefix
                            or entry.symbol != target or not entry.size or len(section.data) != entry.size
                            or section.name != ".text" or not section.flags & CODE
                            or not section.flags & COMDAT or section.selection != SELECT_NODUPLICATES
                            or function.symbol != Symbol(target, 0, function.symbol.section, True)):
                        raise ValueError(f"incomplete runtime callback {target}")
                    address, cursor = cursor, cursor + 4
                    if group == "XIY":
                        check_startup(Object.parse(objects[WINDOWS]), target)
                        continue
                    member = names[function.path.name]
                    obj = Object.parse(objects[member])
                    label, data, callee = pointer(obj, group, target)
                    local = f"{LOCAL_PREFIX}libcmt:{member}!{label.name}"
                    if (local in result or records.get(local) != Entry(address, 4, "literal", local, "runtime")
                            or callee != function.symbol or obj.sections.get(callee.section) != section):
                        raise ValueError(f"invalid static runtime callback {local}")
                    result[local] = Definition(function.path, label, data)
            if cursor != records[f"___x{key}_z"].address:
                raise ValueError(f"incomplete runtime callback range {key}")
        return result

    def check_link(self, path: Path, image: Path | None, providers: dict[str, str],
                   boundaries: dict[str, int], initializers: Initializers | None = None) -> None:
        """Check the actual pointers before LINK's temporary PE is removed."""
        if image is None:
            raise ValueError("runtime callback validation requires the diagnostic image")
        data = image.read_bytes()
        try:
            pe = pefile.PE(data=data, fast_load=True)
        except pefile.PEFormatError as error:
            raise ValueError(f"{image}: invalid diagnostic PE") from error
        if pe.FILE_HEADER.Machine != 0x14C or pe.OPTIONAL_HEADER.Magic != 0x10B:
            raise ValueError("expected a VC8 x86 callback image")
        base = pe.OPTIONAL_HEADER.ImageBase
        dll = bool(pe.FILE_HEADER.IMAGE_FILE_DLL)
        if dll == ("_WinMainCRTStartup" in providers):
            raise ValueError("wrong startup variant for the callback image")
        startup = "libcmt:crt0.obj" if dll else "libcmt:wincrt0.obj"

        def locate(position: str, name: bytes, size: int) -> tuple[int, int]:
            if not re.fullmatch("[0-9a-fA-F]{4}:[0-9a-fA-F]{8}", position):
                raise ValueError("malformed runtime callback location")
            number, offset = (int(v, 16) for v in position.split(":"))
            if not 1 <= number <= len(pe.sections):
                raise ValueError("unexpected runtime callback segment")
            section = pe.sections[number - 1]
            start = section.PointerToRawData
            if (section.Name.rstrip(b"\0") != name
                    or bool(section.IMAGE_SCN_CNT_CODE) != (name == b".text")
                    or bool(section.IMAGE_SCN_MEM_EXECUTE) != (name == b".text")
                    or bool(section.IMAGE_SCN_MEM_WRITE) != (name == b".data")
                    or start < pe.OPTIONAL_HEADER.SizeOfHeaders or start + section.SizeOfRawData > len(data)
                    or offset + size > min(section.SizeOfRawData, section.Misc_VirtualSize)):
                raise ValueError(f"invalid runtime callback location {position}")
            return base + section.VirtualAddress + offset, start + offset

        # VC8 can pull XIC members in different orders for the two links.
        # Each pointer still has to occur exactly once in its own subsection.
        names = {s for group in self.groups.values() for s in group}
        names.add("___app_type")
        offsets, values = {}, {}
        preferred = public = False
        for line in path.read_text(encoding="cp932", errors="replace").splitlines():
            fields = line.split()
            if fields[:4] == ["Preferred", "load", "address", "is"]:
                if preferred or fields[4:] != [f"{base:08x}"]:
                    raise ValueError("incorrect preferred base for runtime callbacks")
                preferred = True
            elif fields[:4] == ["Address", "Publics", "by", "Value"]:
                public = True
            elif fields == ["Static", "symbols"]:
                public = False
            elif len(fields) >= 3 and fields[2].startswith(".CRT$") and fields[2][5:] in self.groups:
                group = fields[2][5:]
                length = 4 * len(self.groups[group])
                if (public or group in offsets or len(fields) != 4 or fields[-1] != "DATA"
                        or fields[1] != f"{length:08x}H"):
                    raise ValueError(f"invalid runtime callback subsection {group}")
                offsets[group] = locate(fields[0], b".rdata", length)
            elif len(fields) >= 2 and fields[1] in names:
                label = fields[1]
                marker = label == "___app_type"
                expected = [startup] if marker else ["f", providers.get(label)]
                address, _ = locate(fields[0], b".data" if marker else b".text", 4 if marker else 1)
                if (not public or label in values or fields[3:] != expected
                        or fields[2].lower() != f"{address:08x}"):
                    raise ValueError(f"invalid linked runtime callback label {label}")
                values[label] = address
        if not preferred or offsets.keys() != self.groups.keys() or values.keys() != names:
            raise ValueError("missing runtime callbacks in LINK map")
        for key, groups in RANGES.items():
            cursor = boundaries[f"___x{key}_a"] + 4
            for group in groups:
                address, start = offsets[group]
                targets = [values[s] for s in self.groups[group]]
                pointers = unpack_from(f"<{len(targets)}I", data, start)
                if address != cursor or sorted(pointers) != sorted(targets):
                    raise ValueError(f"incorrect linked runtime callbacks in {group}")
                cursor += 4 * len(targets)
            if cursor != boundaries[f"___x{key}_z"]:
                raise ValueError(f"incomplete linked runtime callback range {key}")
        if initializers is not None:
            initializers.check_link(path, data, boundaries, locate)
