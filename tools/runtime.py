"""Check the selected members of the VC8 static runtime archives in memory."""

import hashlib
from collections.abc import Iterator, Mapping
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType

from coff import CODE, COMDAT, Object
from compare import Definition, Entry
from project import CONFIG, DEV


def members(raw: bytes) -> Iterator[tuple[str, bytes]]:
    """Read a Microsoft COFF archive. Member paths are labels, never output files."""
    if raw[:8] != b"!<arch>\n":
        raise ValueError("invalid COFF archive signature")
    names = None
    offset = 8
    while offset < len(raw):
        header = raw[offset:offset + 60]
        length = header[48:58].strip()
        if len(header) != 60 or header[58:] != b"`\n" or not length.isdigit():
            raise ValueError(f"invalid archive header at {offset:#x}")
        start = offset + 60
        end = start + int(length)
        offset = end + end % 2
        if offset > len(raw) or (end % 2 and raw[end] != 10):
            raise ValueError("truncated or misaligned archive member")
        name = header[:16].rstrip()
        if name == b"/":  # The two linker indexes precede the object files.
            continue
        if name == b"//":
            if names is not None:
                raise ValueError("repeated archive name table")
            names = raw[start:end]
            continue
        if name.startswith(b"/"):
            if names is None or not name[1:].isdigit():
                raise ValueError("invalid archive name reference")
            index = int(name[1:])
            if index >= len(names) or (index and names[index - 1] != 0):
                raise ValueError("invalid archive name offset")
            stop = names.find(b"\0", index)
            if stop < 0:
                raise ValueError("unterminated archive member name")
            name = names[index:stop]
        else:
            name = name.removesuffix(b"/")
        if not name or b"\0" in name:
            raise ValueError("empty or invalid archive member name")
        yield name.decode("ascii").replace("\\", "/"), raw[start:end]


@dataclass(frozen=True, init=False)
class Library:
    """Only retain immutable members from a pinned compiler archive."""

    path: Path
    sha256: str
    objects: Mapping[str, bytes]

    def __init__(self, lib: str, compiler: str):
        options = CONFIG["link"]["runtime"][lib]
        directories = {"sp1": "msvc8-sp1-libs", "rtm": "msvc8-rtm/lib"}
        directory = DEV / "tools" / directories[compiler]
        if lib not in ("libcpmt", "libcmt"):
            raise ValueError(f"unknown VC8 runtime library {lib}")
        path = directory / (lib + ".lib")
        raw = path.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        if digest != options.get(compiler):
            raise ValueError(f"{path} does not match the pinned runtime")
        requested = options.get("members", [])
        if not isinstance(requested, list) or not all(isinstance(n, str) for n in requested):
            raise ValueError(f"invalid member selection for {lib}")
        if not requested or len(set(requested)) != len(requested):
            raise ValueError(f"empty or repeated member selection for {lib}")
        selected = {}
        # LINK maps name the member only by its basename.
        basenames = {Path(name).name.lower() for name in requested}
        seen = set()
        for name, data in members(raw):
            base = Path(name).name.lower()
            if base in basenames:
                if base in seen:
                    raise ValueError(f"ambiguous archive member {lib}:{base}")
                seen.add(base)
            if name in requested:
                selected[name] = data
        if selected.keys() != set(requested):
            raise ValueError(f"missing archive member in {lib}")
        object.__setattr__(self, "path", path)
        object.__setattr__(self, "sha256", digest)
        object.__setattr__(self, "objects", MappingProxyType(selected))

    def record(self) -> dict:
        return {
            "archive": self.path.name,
            "sha256": self.sha256,
            "members": {name: hashlib.sha256(data).hexdigest()
                        for name, data in self.objects.items()},
        }


def load_libraries(catalogs: list[Path], compiler: str) -> list[Library]:
    """Only a full comparison uses the runtime address book."""
    metadata = [p.name for p in catalogs if p.parent.name == "metadata"]
    if not metadata:
        return []
    settings = CONFIG.get("link", {}).get("runtime", {})
    if bool(settings) != ("runtime.csv" in metadata):
        raise ValueError("link.runtime and metadata/runtime.csv must be used together")
    return [Library(lib, compiler) for lib in settings]


@dataclass(frozen=True, init=False)
class SingleFunction(Definition):
    """A pinned CRT member whose entire .text has one public entry."""

    def __init__(self, library: Library, name: str):
        if type(library) is not Library:
            raise ValueError("expected a pinned runtime library")
        obj = Object.parse(library.objects[name])
        code = [(i, s) for i, s in obj.sections.items() if s.flags & CODE]
        if len(code) != 1:
            raise ValueError(f"{name} needs exactly one code section")
        number, section = code[0]
        if section.name != ".text" or section.flags & COMDAT or not section.data:
            raise ValueError(f"{name} needs a complete non-COMDAT .text section")
        # Include local function symbols and untyped public aliases in the count.
        symbols = [s for s in obj.symbols.values() if s.section == number
                   and (s.external or s.is_function)]
        if len(symbols) != 1 or not symbols[0].external or not symbols[0].is_function:
            raise ValueError(f"{name} needs exactly one external function")
        if symbols[0].offset:
            raise ValueError(f"{name} has a nonzero entry offset")
        for rel in section.relocations:
            if rel.target.section == number and rel.target.offset >= len(section.data):
                raise ValueError(f"{name} has an out-of-range local relocation target")
        super().__init__(Path(library.path.name) / Path(name).name, symbols[0], section)

    def check_code(self, entry: Entry) -> None:
        if (entry.module != "runtime" or entry.kind != "library" or entry.prefix
                or entry.symbol != self.symbol.name or entry.size != len(self.section.data)):
            raise ValueError(f"{self.source} requires one complete runtime library entry")


def add_runtime(libraries: list[Library], entries: dict[str, Entry],
                index: dict[str, list[Definition]]) -> dict[str, str]:
    """Index only runtime-owned records, never replace a source-built definition."""
    records = {k: e for k, e in entries.items() if e.module == "runtime" and e.kind != "reference"}
    owners = {}
    found = {}
    for library in libraries:
        for name, data in library.objects.items():
            member = Path(name).name
            owner = f"{library.path.stem}:{member}"
            has_code = False
            for symbol, section in Object.parse(data).definitions():
                key = symbol.name
                if key not in records:
                    continue
                if key in index or key in found:
                    raise ValueError(f"multiple providers for runtime symbol {key}")
                if records[key].kind == "function":
                    raise ValueError(f"runtime entry cannot count as game code: {key}")
                if records[key].is_code and not section.flags & COMDAT:
                    definition = SingleFunction(library, name)
                    definition.check_code(records[key])
                else:
                    definition = Definition(Path(library.path.name) / member, symbol, section)
                found[key] = [definition]
                if symbol.external or records[key].is_code:
                    owners[key] = owner
                if symbol.external and records[key].kind in ("library", "compiler"):
                    has_code = True
            if not has_code:
                raise ValueError(f"no registered runtime function in {owner}")
    missing = records.keys() - found.keys()
    if missing:
        raise ValueError(f"missing runtime symbol {min(missing)}")
    index.update(found)
    return owners
