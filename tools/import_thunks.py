"""Check import symbols and the indirect jumps emitted by the VC8 linker."""

import hashlib
import re
from dataclasses import dataclass
from pathlib import Path

import capstone
from capstone import x86

from check_imports import DESCRIPTOR, SHORT_IMPORT, THUNK, Import, Tables, short_import
from compare import Entry
from retail import Retail
from runtime import members

JUMP_SIZE = 6


@dataclass(frozen=True)
class ImportLibrary:
    owner: str
    symbols: dict[Import, str]
    records: dict[Import, bytes]


def import_library(path: Path, archive: bytes, dll: str, group: tuple[Import, ...]) -> ImportLibrary:
    """Keep the original decorated name even for imports specified by ordinal."""
    names, records = {}, {}
    for provider, raw in members(archive):
        if raw[:4] != b"\0\0\xff\xff":
            continue
        actual, item = short_import(raw)
        if actual != dll or provider != dll:
            raise ValueError(f"unexpected SDK owner for {dll}")
        if item not in group:
            continue
        symbol = raw[SHORT_IMPORT.size:].split(b"\0", 1)[0].decode("ascii")
        if item in names or symbol in names.values():
            raise ValueError(f"ambiguous SDK symbol {symbol}")
        names[item] = symbol
        records[item] = raw
    if names.keys() != set(group):
        raise ValueError(f"missing SDK symbols for {dll}")
    return ImportLibrary(f"{path.stem}:{dll}", names, records)


def slot_addresses(tables: Tables, libraries: dict[str, ImportLibrary]) -> dict[str, int]:
    """Use each descriptor's FirstThunk RVA, including the gaps for null slots."""
    result = {}
    for i, (dll, group) in enumerate(tables.imports.items()):
        start = DESCRIPTOR.unpack_from(tables.descriptors, i * DESCRIPTOR.size)[4]
        for j, item in enumerate(group):
            name = libraries[dll].symbols[item]
            if name in result:
                raise ValueError(f"ambiguous SDK import {name}")
            result[name] = tables.base + start + j * THUNK.size
    return result


def check_map(path: Path, tables: Tables, libraries: dict[str, ImportLibrary],
              thunks: dict[str, int], slots: dict[str, int], text_rva: int) -> dict[str, int]:
    """Match all public import slots, terminators, descriptors and code thunks."""
    rdata = tables.base + tables.iat_rva
    text = tables.base + text_rva
    expected = {}
    for i, (dll, group) in enumerate(tables.imports.items()):
        lib = libraries[dll]
        label = dll.removesuffix(".dll")
        for item in group:
            symbol = lib.symbols[item]
            expected["__imp_" + symbol] = slots[symbol], lib.owner
        after = slots[lib.symbols[group[-1]]] + THUNK.size
        expected[r"\177" + label + "_NULL_THUNK_DATA"] = after, lib.owner
        descriptor = tables.base + tables.directory_rva + i * DESCRIPTOR.size
        expected["__IMPORT_DESCRIPTOR_" + label] = descriptor, lib.owner
    first = next(iter(tables.imports))
    end = tables.base + tables.directory_rva + len(tables.imports) * DESCRIPTOR.size
    expected["__NULL_IMPORT_DESCRIPTOR"] = end, libraries[first].owner
    owners = {name: lib.owner for lib in libraries.values() for name in lib.symbols.values()}
    seen, addresses = set(), {}
    static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields == ["Static", "symbols"]:
            static = True
        if len(fields) < 2:
            continue
        name = fields[1]
        if name not in expected and name not in thunks:
            if fields[-1].lower().endswith(".dll") or name.startswith("__imp_"):
                raise ValueError(f"unreviewed SDK import in the MAP: {name}")
            continue
        if (static or name in seen or len(fields) < 4
                or not re.fullmatch(r"[0-9a-fA-F]{8}", fields[2])):
            raise ValueError(f"duplicate or malformed SDK symbol {name}")
        seen.add(name)
        address = int(fields[2], 16)
        if name in thunks:
            if (fields[3:] != ["f", owners[name]] or address < text
                    or fields[0] != f"0001:{address - text:08x}"):
                raise ValueError(f"wrong import thunk provider or position for {name}")
            addresses[name] = address
        else:
            va, owner = expected[name]
            if fields[3:] != [owner] or address != va or fields[0] != f"0002:{va - rdata:08x}":
                raise ValueError(f"wrong import slot provider or position for {name}")
    missing = (expected.keys() | thunks.keys()) - seen
    if missing:
        raise ValueError(f"missing SDK import symbol {min(missing)}")
    return addresses


def jump_digest(image: Retail, addresses: dict[str, int], slots: dict[str, int],
                original: dict[str, int], original_slots: dict[str, int]) -> str:
    """Check the actual target before computing the digest at original addresses."""
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.detail = True
    last = 0
    for address in sorted(addresses.values()):
        if address < last:
            raise ValueError("overlapping SDK import thunks")
        last = address + JUMP_SIZE
    digest = hashlib.sha256()
    for name in sorted(original, key=original.__getitem__):
        address = addresses[name]
        raw = image.read(address, JUMP_SIZE, code=True)
        insn = next(decoder.disasm(raw, address), None)
        if (insn is None or insn.id != x86.X86_INS_JMP or insn.size != JUMP_SIZE
                or len(insn.operands) != 1 or insn.operands[0].type != x86.X86_OP_MEM
                or insn.disp_offset != 2 or insn.disp_size != THUNK.size):
            raise ValueError(f"expected an indirect jump in the SDK thunk for {name}")
        mem = insn.operands[0].mem
        if mem.base or mem.index or mem.segment or mem.disp != slots[name]:
            raise ValueError(f"wrong IAT target for {name}")
        # Only the verified absolute IAT operand changes when LINK moves the slot.
        digest.update(THUNK.pack(original[name]))
        digest.update(name.encode("ascii") + b"\0")
        digest.update(raw[:insn.disp_offset])
        digest.update(THUNK.pack(original_slots[name]))
    return digest.hexdigest()


@dataclass(frozen=True)
class ImportThunks:
    libraries: dict[str, ImportLibrary]
    original: dict[str, int]
    slots: dict[str, int]
    digest: str

    def verify(self, image: Retail, path: Path, tables: Tables, text_rva: int) -> None:
        slots = slot_addresses(tables, self.libraries)
        addresses = check_map(path, tables, self.libraries, self.original, slots, text_rva)
        if jump_digest(image, addresses, slots, self.original, self.slots) != self.digest:
            raise ValueError("linked SDK import thunks disagree with the original records")
        print(f"SDK import providers verified: {len(slots)} slots, "
              f"{len(addresses)} indirect jumps ({JUMP_SIZE * len(addresses)} bytes)")


def reviewed_thunks(libraries: dict[str, ImportLibrary], tables: Tables,
                    entries: dict[str, Entry], digest: str, original: Retail | None) -> ImportThunks:
    slots = slot_addresses(tables, libraries)
    addresses = {name: entries[name].address for name in slots
                 if name in entries and entries[name].kind == "reference"}
    if not addresses or len(set(addresses.values())) != len(addresses):
        raise ValueError("missing or ambiguous original import thunk addresses")
    if original and jump_digest(original, addresses, slots, addresses, slots) != digest:
        raise ValueError("SDK import thunk records disagree with the original image")
    return ImportThunks(libraries, addresses, slots, digest)
