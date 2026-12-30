"""Read the i386 COFF sections emitted by VC8 with function-level linking."""

from dataclasses import dataclass, field, replace
from struct import Struct, unpack_from

FILE = Struct("<HHIIIHH")
SECTION = Struct("<8sIIIIIIHHI")
SYMBOL = Struct("<8sIhHBB")
RELOCATION = Struct("<IIH")
DIR32 = 0x06
REL32 = 0x14
CODE = 0x20
INITIALIZED = 0x40
UNINITIALIZED = 0x80
COMDAT = 0x1000
SELECT_NODUPLICATES = 1
SELECT_ANY = 2
SELECT_ASSOCIATIVE = 5
EXTERNAL = 2
STATIC = 3
LABEL = 6
WEAK_EXTERNAL = 105
IMAGE_BASE_SYMBOL = "___ImageBase"


@dataclass(frozen=True)
class Symbol:
    name: str
    offset: int
    section: int
    is_function: bool
    fallback: str | None = None
    external: bool = True
    static: bool = field(default=False, kw_only=True)
    label: bool = field(default=False, kw_only=True)

    def __post_init__(self):
        if self.name == IMAGE_BASE_SYMBOL and (
                not self.external or self.section or self.offset or self.is_function or self.fallback):
            raise ValueError("only LINK may define ___ImageBase")
        if self.fallback == IMAGE_BASE_SYMBOL:
            raise ValueError("___ImageBase cannot be a weak alias")


@dataclass(frozen=True)
class Relocation:
    offset: int
    target: Symbol
    kind: int


@dataclass(frozen=True)
class Section:
    name: str
    flags: int
    data: bytes
    relocations: tuple[Relocation, ...]
    selection: int = 0
    associated: int = 0


@dataclass
class Object:
    symbols: dict[int, Symbol]
    sections: dict[int, Section]

    @classmethod
    def parse(cls, raw: bytes) -> "Object":
        if len(raw) < FILE.size:
            raise ValueError("truncated COFF header")
        machine, count, _, pointer, total, optional, _ = FILE.unpack_from(raw)
        if machine != 0x14C or optional != 0:
            raise ValueError("expected an x86 COFF object from cl /c")
        start = pointer + total * SYMBOL.size
        if pointer < FILE.size + count * SECTION.size or start + 4 > len(raw):
            raise ValueError("invalid COFF section or symbol table")
        length, = unpack_from("<I", raw, start)
        if length < 4 or start + length > len(raw):
            raise ValueError("invalid COFF string table")
        strings = raw[start:start + length]

        def get_string(offset: int) -> str:
            if not 4 <= offset < length:
                raise ValueError("invalid COFF string offset")
            end = strings.find(b"\0", offset)
            if end < 0:
                raise ValueError("unterminated COFF symbol")
            return strings[offset:end].decode("latin-1")

        symbols = {}
        weak = {}
        selections = {}
        parents = {}
        index = 0
        while index < total:
            fields = SYMBOL.unpack_from(raw, pointer + index * SYMBOL.size)
            key, offset, section, kind, storage, auxiliary = fields
            if section > count:
                raise ValueError("COFF symbol names a missing section")
            if key.startswith(b"\0" * 4):
                name = get_string(int.from_bytes(key[4:], "little"))
            else:
                name = key.rstrip(b"\0").decode("latin-1")
            symbols[index] = Symbol(name, offset, section, kind == 0x20,
                                    external=storage == EXTERNAL, static=storage == STATIC,
                                    label=storage == LABEL)
            if storage == WEAK_EXTERNAL:
                if auxiliary != 1 or index + 1 >= total:
                    raise ValueError(f"missing weak external record for {name}")
                weak[index], = unpack_from("<I", raw, pointer + (index + 1) * SYMBOL.size)
            if storage == STATIC and section > 0 and auxiliary and not kind and not offset:
                if index + 1 >= total:
                    raise ValueError(f"missing section definition for {name}")
                parent, selection = unpack_from("<HB", raw, pointer + (index + 1) * SYMBOL.size + 12)
                selections[section] = selection
                if selection == SELECT_ASSOCIATIVE:
                    if not 1 <= parent <= count or parent == section:
                        raise ValueError(f"{name} has an invalid associated section")
                    parents[section] = parent
            index += 1 + auxiliary
        if index != total:
            raise ValueError("invalid COFF auxiliary symbol count")
        for index, target in weak.items():
            if target not in symbols or target in weak:
                raise ValueError("invalid or chained weak external")
            symbols[index] = replace(symbols[index], fallback=symbols[target].name)

        sections = {}
        for number in range(1, count + 1):
            fields = SECTION.unpack_from(raw, FILE.size + (number - 1) * SECTION.size)
            key, _, _, size, data_at, rel_at, _, rel_count, _, flags = fields
            name = key.rstrip(b"\0").decode("latin-1")
            if name.startswith("/") and name[1:].isdigit():
                name = get_string(int(name[1:]))
            data = raw[data_at:data_at + size] if data_at else b""
            if not (flags & UNINITIALIZED) and len(data) != size:
                raise ValueError(f"{name} has truncated data")
            if flags & 0x01000000:
                raise ValueError("extended relocation count is not supported")
            if rel_count and (not rel_at or rel_at + rel_count * RELOCATION.size > len(raw)):
                raise ValueError(f"{name} has truncated relocations")
            relocations = []
            for i in range(rel_count):
                offset, target, kind = RELOCATION.unpack_from(raw, rel_at + i * RELOCATION.size)
                if target not in symbols:
                    raise ValueError(f"{name} references a missing symbol")
                relocations.append(Relocation(offset, symbols[target], kind))
            sections[number] = Section(name, flags, data, tuple(relocations),
                                       selections.get(number, 0), parents.get(number, 0))
        return cls(symbols, sections)

    def definitions(self):
        for symbol in self.symbols.values():
            if symbol.section > 0 and not symbol.name.startswith((".", "$", "@comp.")):
                yield symbol, self.sections[symbol.section]
