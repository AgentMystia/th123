"""Check the selected members of the VC8 static runtime archives in memory."""

import hashlib
from collections.abc import Iterator, Mapping
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType

import runtime_callbacks
import runtime_ctype
import runtime_initializers
import runtime_labels
from coff import (
    CODE, COMDAT, DIR32, INITIALIZED, REL32, SELECT_ANY, SELECT_NODUPLICATES, UNINITIALIZED,
    Object, Relocation, Section, Symbol,
)
from compare import LOCAL_PREFIX, Definition, Entry, MatcherProvider
from project import CONFIG, DEV, library_owners
from runtime_blocks import (
    CodeBlock, block_members, check_function_table, check_private_table, check_span, check_table,
    function_tables,
)
from runtime_dispatch import DispatchTable, dispatch_tables
from runtime_jumps import EXCEPT_LIST, PROVIDER, ROUTINES, absolute_source, jump_reference
from setup_runtime import archive_path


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


def shared_members(options: dict, requested: list[str]) -> dict[str, tuple[str, ...]]:
    """Each group names the MAP provider first, then every other copy."""
    groups = options.get("shared", [])
    if not isinstance(groups, list):
        raise ValueError("invalid shared runtime groups")
    shared = {}
    for group in groups:
        if not isinstance(group, dict) or set(group) != {"members", "symbols"}:
            raise ValueError("invalid shared runtime group")
        names, symbols = group["members"], group["symbols"]
        if (not isinstance(names, list) or len(names) < 2
                or not all(name in requested for name in names) or len(set(names)) != len(names)):
            raise ValueError("invalid shared runtime members")
        if not isinstance(symbols, list) or not symbols:
            raise ValueError("missing shared runtime symbols")
        for symbol in symbols:
            if not isinstance(symbol, str) or not symbol or symbol in shared:
                raise ValueError("invalid or repeated shared runtime symbol")
            if any(symbol in keys for keys in CONFIG["link"].get("select_any", {}).values()):
                raise ValueError(f"cannot select a single runtime copy of {symbol}")
            shared[symbol] = tuple(names)
    return shared


@dataclass(frozen=True, init=False)
class Library:
    """Only retain immutable members from a pinned compiler archive."""

    path: Path
    sha256: str
    jump_source: str | None
    objects: Mapping[str, bytes]
    shared: Mapping[str, tuple[str, ...]]
    private: Mapping[tuple[str, str], str]
    private_tails: Mapping[str, tuple[str, str]]
    initializers: Mapping[str, str]
    callbacks: runtime_callbacks.Callbacks | None
    blocks: Mapping[str, Mapping[str, int]]
    dispatch_tables: Mapping[str, DispatchTable]
    block_aliases: Mapping[str, str]
    block_handlers: Mapping[str, runtime_labels.Handler]
    tables: Mapping[str, Mapping[str, int]]
    function_tables: Mapping[str, tuple[tuple[str, str], ...]]
    private_tables: Mapping[str, Mapping[str, int]]
    table_arrays: Mapping[str, tuple[str, ...]]

    def __init__(self, lib: str, compiler: str):
        options = CONFIG["link"]["runtime"][lib]
        directories = {"sp1": "msvc8-sp1-libs", "rtm": "msvc8-rtm/lib"}
        directory = DEV / "tools" / directories[compiler]
        if lib not in ("libcpmt", "libcmt"):
            raise ValueError(f"unknown VC8 runtime library {lib}")
        path = (archive_path(DEV) if lib == "libcmt" and compiler == "sp1"
                else directory / (lib + ".lib"))
        raw = path.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        if digest != options.get(compiler):
            raise ValueError(f"{path} does not match the pinned runtime")
        requested = options.get("members", [])
        if not isinstance(requested, list) or not all(isinstance(n, str) for n in requested):
            raise ValueError(f"invalid member selection for {lib}")
        tables = block_members(options.get("tables", {}))
        functions = function_tables(options.get("function_tables", {}))
        private_tables = block_members(options.get("private_tables", {}), allow_single=True)
        arrays = options.get("table_arrays", {})
        if (not isinstance(arrays, dict) or not arrays.keys() <= tables.keys()
                or not all(isinstance(targets, list) and len(targets) >= 2
                           and all(isinstance(t, str) and t for t in targets)
                           and len(set(targets)) == len(targets) for targets in arrays.values())):
            raise ValueError("invalid runtime table pointer arrays")
        if tables.keys() & private_tables.keys():
            raise ValueError("a runtime member cannot have both private and public tables")
        if not (tables.keys() | private_tables.keys() | functions.keys()) <= set(requested):
            raise ValueError("runtime tables require selected archive members")
        aliases = options.get("block_aliases", {})
        labels = block_members(options.get("blocks", {}), options.get("block_prefixes"),
                               allow_single=bool(aliases))
        blocks = runtime_labels.with_aliases(labels, aliases)
        dispatch = dispatch_tables(options.get("dispatch_tables", {}), blocks)
        handlers = runtime_labels.handlers(options.get("block_handlers", {}), blocks, dispatch)
        requested = requested + list(blocks)
        initializers = options.get("initializers", {})
        if "initializers" in options:
            if (lib != "libcmt" or not isinstance(initializers, dict)
                    or set(initializers) != {"member", "initialize", "terminate"}
                    or not all(isinstance(v, str) and v for v in initializers.values())
                    or initializers["initialize"] == initializers["terminate"]):
                raise ValueError("invalid CRT initializer member")
            requested.append(initializers["member"])
        callbacks = None
        if "callbacks" in options:
            if (not initializers or runtime_callbacks.WINDOWS not in requested
                    or runtime_callbacks.CONSOLE in requested):
                raise ValueError("runtime callbacks require the VC8 WinMain and boundary members")
            callbacks = runtime_callbacks.Callbacks(options["callbacks"], members(raw))
        if not requested or len(set(requested)) != len(requested):
            raise ValueError(f"empty or repeated member selection for {lib}")
        jump_source = absolute_source(lib, requested, members(raw),
                                      handler_block=PROVIDER in handlers)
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
        shared = shared_members(options, [k for k in requested if k != initializers.get("member")])
        if any(key in shared for pairs in functions.values() for pair in pairs for key in pair):
            raise ValueError("a runtime function table requires unique providers")
        if any(name in blocks for group in shared.values() for name in group):
            raise ValueError("a complete runtime block cannot provide a shared COMDAT")
        # A qualified local name is the canonical record for an explicitly
        # listed set of private COMDATs. Names alone never imply folding.
        private = {}
        for key, group in shared.items():
            if not key.startswith(LOCAL_PREFIX):
                continue
            prefix = f"{LOCAL_PREFIX}{lib}:{group[0]}!"
            label = key.removeprefix(prefix)
            if not key.startswith(prefix) or not label or "!" in label:
                raise ValueError(f"invalid shared private name {key}")
            for member in group:
                if (member, label) in private:
                    raise ValueError(f"repeated shared private function in {member}")
                private[member, label] = key
        tails = options.get("private_tails", {})
        if (not isinstance(tails, dict) or not tails.keys() <= set(requested)
                or tails.keys() & blocks.keys() or initializers.get("member") in tails
                or any(member in tails for group in shared.values() for member in group)
                or not all(isinstance(pair, list) and len(pair) == 2 and pair[0] != pair[1]
                           and all(isinstance(k, str) and k and not k.startswith(LOCAL_PREFIX)
                                   for k in pair) for pair in tails.values())):
            raise ValueError("invalid private tail call selection")
        tails = {member: tuple(pair) for member, pair in tails.items()}
        object.__setattr__(self, "private_tails", MappingProxyType(tails))
        object.__setattr__(self, "initializers", MappingProxyType(dict(initializers)))
        object.__setattr__(self, "callbacks", callbacks)
        object.__setattr__(self, "private", MappingProxyType(private))
        object.__setattr__(self, "blocks", blocks)
        object.__setattr__(self, "block_aliases", MappingProxyType(dict(aliases)))
        object.__setattr__(self, "block_handlers", handlers)
        object.__setattr__(self, "dispatch_tables", dispatch)
        object.__setattr__(self, "tables", tables)
        object.__setattr__(self, "function_tables", functions)
        object.__setattr__(self, "private_tables", private_tables)
        arrays = {name: tuple(targets) for name, targets in arrays.items()}
        object.__setattr__(self, "table_arrays", MappingProxyType(arrays))
        object.__setattr__(self, "shared", MappingProxyType(shared))
        object.__setattr__(self, "path", path)
        object.__setattr__(self, "sha256", digest)
        object.__setattr__(self, "jump_source", jump_source)
        object.__setattr__(self, "objects", MappingProxyType(selected))

    def record(self) -> dict:
        record = {
            "archive": self.path.name,
            "sha256": self.sha256,
            "members": {name: hashlib.sha256(data).hexdigest()
                        for name, data in self.objects.items()},
        }
        if self.initializers:
            record["initializers"] = dict(self.initializers)
        if self.callbacks:
            record["callbacks"] = self.callbacks.record()
        if self.private_tails:
            record["private_tails"] = {k: list(v) for k, v in self.private_tails.items()}
        if self.jump_source:
            record["absolute"] = {EXCEPT_LIST: {
                "member": PROVIDER, "sha256": self.jump_source, "value": 0,
            }}
        if self.blocks:
            record["blocks"] = {name: dict(group) for name, group in self.blocks.items()}
        if self.block_aliases:
            record["block_aliases"] = dict(self.block_aliases)
        if self.block_handlers:
            record["block_handlers"] = {
                name: {"symbol": h.symbol, "offset": h.offset, "records": h.records}
                for name, h in self.block_handlers.items()
            }
        if self.dispatch_tables:
            record["dispatch_tables"] = {
                name: {"symbol": table.symbol, "slots": table.slots}
                for name, table in self.dispatch_tables.items()
            }
        if self.tables:
            record["tables"] = {name: dict(group) for name, group in self.tables.items()}
        if self.function_tables:
            record["function_tables"] = {k: [list(p) for p in v] for k, v in self.function_tables.items()}
        if self.table_arrays:
            record["table_arrays"] = {name: list(group) for name, group in self.table_arrays.items()}
        if self.private_tables:
            record["private_tables"] = {name: dict(group) for name, group in self.private_tables.items()}
        if self.shared:
            record["shared"] = {key: list(names) for key, names in self.shared.items()}
        return record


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

    jump_reference: Relocation | None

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
        ref = jump_reference(name, obj, symbols[0], section)
        if ref and not library.jump_source:
            raise ValueError("missing absolute jump symbol")
        object.__setattr__(self, "jump_reference", ref)
        super().__init__(Path(library.path.name) / Path(name).name, symbols[0], section)

    def check_code(self, entry: Entry) -> None:
        if (entry.module != "runtime" or entry.kind != "library" or entry.prefix
                or entry.symbol != self.symbol.name or entry.size != len(self.section.data)):
            raise ValueError(f"{self.source} requires one complete runtime library entry")


def local_key(library: Library, name: str, target: Symbol) -> str:
    return f"{LOCAL_PREFIX}{library.path.stem}:{name}!{target.name}"


@dataclass(frozen=True, init=False)
class LocalDataUser(Definition):
    """A pinned COMDAT referring to initial data in the same archive member."""

    data: Mapping[str, Definition]

    def __init__(self, library: Library, name: str, key: str, entries: dict[str, Entry]):
        if type(library) is not Library:
            raise ValueError("expected a pinned runtime library")
        obj = Object.parse(library.objects[name])
        source = [(s, z) for s, z in obj.definitions() if s.name == key]
        if len(source) != 1 or entries[key].kind != "library" or entries[key].module != "runtime":
            raise ValueError(f"expected one runtime function for {key}")
        super().__init__(Path(library.path.name) / Path(name).name, *source[0])
        self.check_code(entries[key])
        data = {}
        for rel in self.section.relocations:
            target = rel.target
            local = local_key(library, name, target)
            if local not in entries:
                continue
            if (rel.kind != DIR32 or self.section.data[rel.offset:rel.offset + 4] != bytes(4)
                    or target.name in entries or target.external or target.is_function
                    or target.section <= 0 or target.offset or target.fallback):
                raise ValueError(f"{local} needs a direct local data reference")
            section = obj.sections[target.section]
            symbols = [s for s in obj.symbols.values()
                       if s.section == target.section and s.name != ".data"]
            entry = entries[local]
            if (entry.module != "runtime" or entry.kind != "literal" or entry.prefix or not entry.size
                    or entry.size != len(section.data) or symbols != [target]
                    or section.name != ".data" or not section.flags & INITIALIZED
                    or section.flags & (CODE | COMDAT | UNINITIALIZED) or section.relocations):
                raise ValueError(f"{local} must occupy its entire initialized data section")
            data[local] = Definition(self.path, target, section)
        if not data:
            raise ValueError(f"no local data reference in {key}")
        object.__setattr__(self, "data", MappingProxyType(data))

    def target_name(self, target: Symbol) -> str:
        name = super().target_name(target)
        for local, definition in self.data.items():
            if target == definition.symbol:
                return local
        return name


@dataclass(frozen=True)
class LocalFunctionUser(Definition):
    """Resolve private functions by their original COFF symbols, never by basename."""

    functions: Mapping[Symbol, str]

    def target_name(self, target: Symbol) -> str:
        return self.functions.get(target, super().target_name(target))


def local_functions(library: Library, name: str, obj: Object,
                    entries: dict[str, Entry]) -> Mapping[Symbol, str]:
    """Require direct calls or an explicit public tail transfer in the same member."""
    functions = {}
    for symbol, section in obj.definitions():
        local = local_key(library, name, symbol)
        key = library.private.get((name, symbol.name), local)
        if key != local and local in entries:
            raise ValueError(f"duplicate private runtime record for {local}")
        entry = entries.get(key)
        if not entry or entry.kind != "library":
            continue
        labels = [s for s in obj.symbols.values()
                  if s.section == symbol.section and (s.external or s.is_function)]
        if (entry.module != "runtime" or entry.prefix or entry.symbol != key
                or not section.data or len(section.data) != entry.size or section.name != ".text"
                or not section.flags & CODE or not section.flags & COMDAT
                or section.selection != SELECT_NODUPLICATES or labels != [symbol]
                or not symbol.static or symbol.external or not symbol.is_function
                or symbol.offset or symbol.fallback
                or symbol.name in entries or key in functions.values()):
            raise ValueError(f"{key} needs one complete private function COMDAT")
        if any(other != key and e.size and e.start == entry.start for other, e in entries.items()):
            raise ValueError(f"duplicate runtime function address for {key}")
        functions[symbol] = key
    tail = library.private_tails.get(name)
    if not functions and not tail:
        return {}
    called = set()
    jumps = []
    children = {s: set() for s in functions}
    for symbol, section in obj.definitions():
        entry = entries.get(functions.get(symbol, symbol.name))
        if not entry or entry.kind != "library" or entry.module != "runtime":
            continue
        public = (symbol.external and symbol.is_function and not symbol.offset and not entry.prefix
                  and section.name == ".text" and section.flags & CODE and section.flags & COMDAT
                  and len(section.data) == entry.size)
        if tail and symbol.name == tail[0]:
            labels = [s for s in obj.symbols.values()
                      if s.section == symbol.section and (s.external or s.is_function)]
            if (not public or symbol.fallback or section.selection != SELECT_NODUPLICATES
                    or labels != [symbol]):
                raise ValueError(f"{name} needs one public entry for the private tail call")
        for rel in section.relocations:
            if rel.target not in functions:
                if tail and rel.target.static and rel.target.is_function:
                    raise ValueError(f"undeclared private target in {name}")
                continue
            if (tail == (symbol.name, rel.target.name) and public and rel.kind == REL32
                    and rel.offset >= 1 and rel.offset + 4 == len(section.data)
                    and section.data[-5:] == b"\xe9" + bytes(4)):
                jumps.append(rel.target)
                continue
            if (rel.kind != REL32 or rel.offset < 1
                    or section.data[rel.offset - 1:rel.offset + 4] != b"\xe8" + bytes(4)):
                raise ValueError(f"{functions[rel.target]} needs a direct local call")
            if public:
                called.add(rel.target)
            elif symbol in functions:
                children[symbol].add(rel.target)
    if tail:
        # Every private helper in this member must be reachable from the
        # separately registered public entry's final transfer.
        if len(jumps) != 1:
            raise ValueError(f"{name} needs one declared private tail call")
        called.clear()
        while jumps:
            target = jumps.pop()
            if target not in called:
                called.add(target)
                jumps.extend(children[target])
    if called != functions.keys():
        raise ValueError(f"{name} needs a public caller for each private function")
    return MappingProxyType(functions)


def check_shared_target(obj: Object, table: frozenset[Symbol], entries: dict[str, Entry],
                        definition: Definition, rel: Relocation) -> None:
    """Require a public declaration or a separately verified definition in this member."""
    target = rel.target
    if (not target.external or target.fallback or target.static or target.section < 0
            or target.section == definition.symbol.section or (not target.section and target.offset)):
        raise ValueError(f"non-external shared relocation target in {definition.symbol.name}")
    if not target.section:
        return
    data = definition.section.data
    if data[rel.offset:rel.offset + 4] != bytes(4):
        raise ValueError(f"shared reference to {target.name} needs a zero addend")
    if rel.kind == DIR32 and target in table:
        return
    # The function must have its own complete record and an unambiguous entry.
    section = obj.sections[target.section]
    symbols = [s for s in obj.symbols.values()
               if s.section == target.section and (s.external or s.is_function)]
    if (rel.kind != REL32 or rel.offset < 1 or data[rel.offset - 1] != 0xe8
            or not target.is_function or target.offset or symbols != [target]
            or not section.flags & CODE or not section.flags & COMDAT or section.name != ".text"
            or section.selection != SELECT_NODUPLICATES):
        raise ValueError(f"unverified shared relocation target {target.name}")
    check_span(entries.get(target.name), target.name, "library", len(section.data))


def shared_identity(section: Section) -> tuple:
    # Public COFF declarations and definitions have different section numbers.
    # check_shared_target has already checked the definition and its offset.
    fixups = tuple((r.offset, r.kind, r.target.name, r.target.is_function)
                   for r in section.relocations)
    return section.name, section.flags, section.selection, section.associated, section.data, fixups


def check_folded_calls(library: Library, key: str, definition: Definition,
                       entries: dict[str, Entry]) -> None:
    """local_functions already checked each complete section and its public caller."""
    section = definition.section
    for rel in section.relocations:
        target = rel.target
        name = definition.target_name(target)
        if (rel.kind != REL32 or rel.offset < 1
                or section.data[rel.offset - 1:rel.offset + 4] != b"\xe8" + bytes(4)
                or not target.is_function or target.fallback or target.offset):
            raise ValueError(f"{key} requires direct calls with no addend")
        if target.external:
            if target.section or target.static or name not in entries or not entries[name].is_code:
                raise ValueError(f"unverified external call from {key} to {name}")
        elif not target.static or library.shared.get(name) != library.shared[key]:
            raise ValueError(f"unverified folded call from {key} to {name}")


def check_shared(entry: Entry, definition: Definition,
                 obj: Object, table: frozenset[Symbol], entries: dict[str, Entry]) -> None:
    """Require identical SELECT_ANY sections, including every relocation."""
    symbol, section = definition.symbol, definition.section
    if (entry.kind not in ("library", "literal") or entry.prefix or symbol.offset
            or not symbol.external or symbol.is_function != entry.is_code
            or not section.flags & COMDAT or section.selection != SELECT_ANY
            or bool(section.flags & CODE) != entry.is_code or len(section.data) != entry.size):
        raise ValueError(f"{entry.symbol} needs an external SELECT_ANY function or literal")
    for rel in section.relocations:
        check_shared_target(obj, table, entries, definition, rel)


def check_copies(entry: Entry, definition: Definition, copies: list[Definition]) -> None:
    if any(d.path == definition.path for d in copies):
        raise ValueError(f"repeated {entry.symbol} in {definition.source}")
    if copies and shared_identity(definition.section) != shared_identity(copies[0].section):
        raise ValueError(f"conflicting shared runtime sections for {entry.symbol}")


def matcher_providers(libraries: list[Library], entries: dict[str, Entry],
                      index: dict[str, list[Definition]]) -> dict[str, str]:
    """Allow competition only for the archived users verified in the WinMain link."""
    from matcher_archive import matcher_archive

    link = CONFIG["link"]
    paths = list(dict.fromkeys(d.path for defs in index.values() for d in defs))
    matcher = matcher_archive(link["matcher"], paths, entries, index, library_owners(), libraries)
    only = link.get("application", {}).get("only", [])
    selected = {}
    for name, owner in matcher.providers.items():
        if name in entries and entries[name].module == "runtime" and entries[name].selectable:
            if any(isinstance(d, MatcherProvider) for d in index.get(name, [])):
                raise ValueError(f"multiple providers for runtime symbol {name}")
            if not isinstance(only, list) or only.count(name) != 1:
                raise ValueError(f"{name}: expected an application-only runtime provider")
            selected[name] = owner
    return selected


def add_runtime(libraries: list[Library], entries: dict[str, Entry],
                index: dict[str, list[Definition]]) -> dict[str, str]:
    """Index runtime records, retaining every competing source COMDAT."""
    records = {k: e for k, e in entries.items() if e.module == "runtime" and e.kind != "reference"}
    matcher = {}
    if records.keys() & index.keys() and CONFIG.get("link", {}).get("matcher"):
        matcher = matcher_providers(libraries, entries, index)
    for key, entry in entries.items():
        if key.startswith(LOCAL_PREFIX) and (
                entry.module != "runtime" or entry.kind not in ("literal", "library")):
            raise ValueError(f"{key} is reserved for runtime literals and private functions")
    owners = {}
    found = {}
    prior_symbols, block_symbols = set(), set()
    for library in libraries:
        if type(library) is not Library:
            raise ValueError("expected a pinned runtime library")
        selected = {}
        for name, data in library.objects.items():
            member = Path(name).name
            owner = f"{library.path.stem}:{member}"
            if name in library.blocks:
                block = CodeBlock(library, name, entries)
                for key in block.labels | block.data.keys():
                    if key in index or key in prior_symbols or key in block_symbols:
                        raise ValueError(f"multiple providers for runtime symbol {key}")
                block_symbols.update(block.labels | block.data.keys())
                owners.update(dict.fromkeys(block.labels, owner))
                selected[block.symbol.name] = [block]
                for key, definition in block.data.items():
                    selected[key] = [definition]
                continue
            has_code = False
            obj = Object.parse(data)
            endpoints = name == library.initializers.get("member")
            if endpoints:
                runtime_initializers.check_sections(obj, records)
            if name in ROUTINES and ROUTINES[name] not in records:
                raise ValueError(f"missing C jump record in {owner}")
            table = frozenset()
            if name in library.tables or name in library.private_tables:
                if name in library.tables:
                    labels = library.tables[name]
                    table = check_table(obj, labels, entries, library.table_arrays.get(name, ()))
                    owners.update(dict.fromkeys(labels, owner))
                else:
                    labels = library.private_tables[name]
                    table = check_private_table(obj, labels, entries,
                                                member=(library.path.stem, name))
            character_tables = library.path.stem == "libcmt" and name == runtime_ctype.MEMBER
            if character_tables:
                pointers = runtime_ctype.check_pointers(obj, library.tables.get(name, {}), entries)
                table |= pointers
                owners.update(dict.fromkeys(runtime_ctype.POINTERS, owner))
            if name in library.function_tables:
                pointers = check_function_table(obj, library.function_tables[name], entries)
                table |= pointers
                owners.update(dict.fromkeys((k for k, _ in library.function_tables[name]), owner))
            for key in sorted(s.name for s in table):
                if key in index or key in prior_symbols or key in block_symbols:
                    raise ValueError(f"multiple providers for runtime symbol {key}")
            functions = local_functions(library, name, obj, entries)
            for symbol, section in obj.definitions():
                key = functions.get(symbol, symbol.name)
                prior_symbols.add(key)
                if key in block_symbols:
                    raise ValueError(f"multiple providers for runtime symbol {key}")
                if key not in records:
                    continue
                if symbol.name.startswith(LOCAL_PREFIX):
                    raise ValueError(f"unexpected COFF definition for {key}")
                group = library.shared.get(key)
                if ((key in index and key not in matcher) or key in found
                        or (key in selected and not group)):
                    raise ValueError(f"multiple providers for runtime symbol {key}")
                if symbol.static and records[key].kind == "literal" and symbol not in table:
                    raise ValueError(f"unlisted private runtime table {key}")
                if records[key].kind == "library_block":
                    raise ValueError(f"unlisted runtime block {key}")
                if records[key].kind == "function":
                    raise ValueError(f"runtime entry cannot count as game code: {key}")
                if functions and any(r.target in functions for r in section.relocations):
                    definition = LocalFunctionUser(Path(library.path.name) / member, symbol,
                                                   section, functions)
                elif any(local_key(library, name, r.target) in records for r in section.relocations):
                    definition = LocalDataUser(library, name, key, entries)
                    for local, literal in definition.data.items():
                        if (local in index or local in found
                                or selected.setdefault(local, [literal]) != [literal]):
                            raise ValueError(f"multiple providers for runtime symbol {local}")
                elif name in ROUTINES or (records[key].is_code and not section.flags & COMDAT):
                    definition = SingleFunction(library, name)
                    definition.check_code(records[key])
                else:
                    definition = Definition(Path(library.path.name) / member, symbol, section)
                copies = selected.setdefault(key, [])
                if group:
                    if name not in group:
                        raise ValueError(f"unexpected provider for {key} in {owner}")
                    if key.startswith(LOCAL_PREFIX):
                        check_folded_calls(library, key, definition, entries)
                    else:
                        check_shared(records[key], definition, obj, table, entries)
                    check_copies(records[key], definition, copies)
                copies.append(definition)
                if group and name != group[0]:
                    # A member may supply this symbol only in the WinMain link.
                    alternate = CONFIG["link"].get("application", {}).get("shared", {})
                    if records[key].is_code and alternate.get(key) == owner:
                        has_code = True
                    continue
                if symbol.external or records[key].is_code:
                    owners[key] = owner
                if symbol.external and records[key].kind in ("library", "compiler"):
                    has_code = True
            block_symbols.update(s.name for s in table)
            if not has_code and not endpoints and not character_tables:
                raise ValueError(f"no registered runtime function in {owner}")
        if library.initializers:
            runtime_initializers.check_users(library.initializers, selected, records)
        if library.callbacks:
            callbacks = library.callbacks.definitions(library.objects, selected, records)
            for key, data in callbacks.items():
                if key in index or key in found or key in selected:
                    raise ValueError(f"multiple providers for runtime symbol {key}")
                selected[key] = [data]
        for key, group in library.shared.items():
            if len(selected.get(key, [])) != len(group):
                raise ValueError(f"missing shared runtime copy of {key}")
        found.update(selected)
    missing = records.keys() - found.keys()
    if missing:
        raise ValueError(f"missing runtime symbol {min(missing)}")
    for key, owner in matcher.items():
        if owners.get(key) != owner or len(found[key]) != 1:
            raise ValueError(f"unexpected or duplicate matcher provider for {key}")
        primary, = found[key]
        users = index[key]
        found[key] = [MatcherProvider(primary.path, primary.symbol, primary.section, tuple(users)),
                      *users]
    index.update(found)
    return owners
