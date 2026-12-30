"""Link the pattern exception users after the VC8 standard library."""

import re
from dataclasses import dataclass
from pathlib import Path

from build import run, windows
from coff import CODE, COMDAT, SELECT_ANY, SELECT_NODUPLICATES, Object
from compare import Definition, Entry
from project import DEV
from runtime import Library, members
from text_layout import START


@dataclass(frozen=True)
class MatcherArchive:
    inputs: tuple[Path, ...]
    providers: dict[str, str]
    aliases: dict[str, str]

    def build(self, work: Path, linker: Path) -> Path:
        """Use VC8's librarian and read back every input before passing it to LINK."""
        archive = work / "matcher.lib"
        run(str(DEV / "wine-qemu-loader.sh"), str(linker), "/LIB", "/NOLOGO", "/MACHINE:X86",
            "/OUT:" + windows(archive), *map(windows, self.inputs), log=work.parent / "matcher.log")
        expected = {windows(p).replace("\\", "/"): p for p in self.inputs}
        for name, data in members(archive.read_bytes()):
            if name not in expected or expected.pop(name).read_bytes() != data:
                raise ValueError(f"{archive}: unexpected, duplicate or changed member {name}")
        if expected:
            raise ValueError(f"{archive}: missing member {min(expected)}")
        return archive

    def check_map(self, path: Path) -> None:
        positions = {}
        allowed = {"matcher:" + p.name for p in self.inputs}
        for line in path.read_text(encoding="cp932", errors="replace").splitlines():
            fields = line.split()
            if fields and fields[-1].startswith("matcher:") and fields[-1] not in allowed:
                raise ValueError(f"{path}: unexpected matcher member {fields[-1]}")
            if len(fields) < 2 or fields[1] not in self.providers:
                continue
            name = fields[1]
            if (not re.fullmatch("0001:[0-9a-fA-F]{8}", fields[0]) or len(fields) < 5
                    or not re.fullmatch("[0-9a-fA-F]{8}", fields[2])
                    or int(fields[0][5:], 16) + START != int(fields[2], 16)
                    or name in positions or fields[3:-1] not in (["f"], ["f", "i"])
                    or fields[-1] != self.providers[name]):
                raise ValueError(f"{path}: unexpected matcher or runtime provider for {name}")
            positions[name] = (fields[0], fields[2])
        missing = self.providers.keys() - positions.keys()
        if missing:
            raise ValueError(f"{path}: missing matcher or runtime symbol {min(missing)}")
        for alias, target in self.aliases.items():
            if positions[alias] != positions[target]:
                raise ValueError(f"{path}: wrong location for weak alias {alias}")


def matcher_archive(options: dict, objects: list[Path], entries: dict[str, Entry],
                    index: dict[str, list[Definition]], owners: dict[str, str],
                    libraries: list[Library]) -> MatcherArchive:
    """Verify application members and competing runtime references without changing the index."""
    if not isinstance(options, dict) or set(options) != {"members", "references"}:
        raise ValueError("expected matcher members and runtime references")
    if not libraries or any(type(lib) is not Library for lib in libraries):
        raise ValueError("expected pinned runtime libraries")
    sources, references = options["members"], options["references"]
    if (not isinstance(sources, list) or not sources or not all(isinstance(s, str) for s in sources)
            or len(set(sources)) != len(sources) or set(sources) & set(owners.values())
            or not isinstance(references, dict) or not references):
        raise ValueError("invalid matcher archive or conflicting SELECT_ANY owner")
    inputs = tuple(p for p in objects if f"{p.parent.name}/{p.name}" in sources)
    if len(inputs) != len(sources) or len({p.name for p in inputs}) != len(inputs):
        raise ValueError("missing or ambiguous matcher input")

    expected = {}
    for obj in inputs:
        # Require every registered out-of-line game function from this member.
        # LINK must extract the member naturally, without /INCLUDE.
        roots = [name for name, defs in index.items()
                 if len(defs) == 1 and defs[0].path == obj and defs[0].symbol.external
                 and defs[0].section.selection == SELECT_NODUPLICATES
                 and name in entries and entries[name].kind == "function"]
        if not roots:
            raise ValueError(f"{obj}: missing registered matcher function")
        for name in roots:
            definition, = index[name]
            definition.check_code(entries[name])
            if (definition.symbol.offset or not definition.section.flags & CODE
                    or len(definition.section.data) != entries[name].size):
                raise ValueError(f"{name}: expected a complete matcher function")
            expected[name] = "matcher:" + obj.name

    aliases = {}
    for source, symbols in references.items():
        copies = [data for lib in libraries for member, data in lib.objects.items()
                  if f"{lib.path.stem}:{Path(member).name}" == source]
        if len(copies) != 1 or not isinstance(symbols, list) or not symbols:
            raise ValueError(f"unknown or invalid matcher reference provider {source}")
        libobj = Object.parse(copies[0])
        for name in symbols:
            if (not isinstance(name, str) or name in expected
                    or name not in entries or entries[name].kind != "reference"):
                raise ValueError(f"expected a unique runtime reference for {name}")
            weak = [s for s in libobj.symbols.values() if s.name == name and s.fallback]
            target = name
            if weak:
                if len(weak) != 1 or weak[0].section or weak[0].offset or not weak[0].is_function:
                    raise ValueError(f"invalid weak reference {name}")
                target = weak[0].fallback
                if target in expected or target in entries or name in index:
                    raise ValueError(f"conflicting matcher alias {name}")
                aliases[name] = target
            supplied = [Definition(Path(source), s, d) for s, d in libobj.definitions()
                        if s.name == target]
            users = index.get(target, [])
            if (len(supplied) != 1 or not users or any(d.path not in inputs for d in users)
                    or any(not d.symbol.external or not d.symbol.is_function or d.symbol.offset
                           or not d.section.flags & CODE or not d.section.flags & COMDAT
                           or d.section.selection != SELECT_ANY for d in supplied + users)):
                raise ValueError(f"{name}: expected competing matcher and runtime COMDATs")
            expected[name] = expected[target] = source
    return MatcherArchive(inputs, expected, aliases)
