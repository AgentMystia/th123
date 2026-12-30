"""Map source files to native objects before starting the compiler."""

from dataclasses import dataclass
from pathlib import Path

from project import CONFIG, ROOT, group_owners


@dataclass(frozen=True)
class Module:
    output: Path
    regular: tuple[Path, ...]
    linked: tuple[Path, ...]

    @property
    def ltcg_object(self) -> Path:
        return self.output / f"{self.output.name}_ltcg.obj"

    def object_for(self, source: Path) -> Path:
        return self.output / source.with_suffix(".obj").name

    def objects(self) -> list[Path]:
        result = [self.object_for(path) for path in self.regular]
        if self.linked:
            result.append(self.ltcg_object)
        return result

    def select(self, wanted: set[Path]) -> "Module":
        """A native LTCG object always requires its complete group of sources."""
        regular = tuple(path for path in self.regular if self.object_for(path) in wanted)
        linked = self.linked if self.ltcg_object in wanted else ()
        return Module(self.output, regular, linked)


def source_files(directory: Path) -> list[Path]:
    # Vendored C libraries keep their own header directory.
    return sorted([*directory.glob("*.cpp"), *directory.rglob("*.c"), *directory.glob("*.fx")])


def shared_source(directory: Path, name: str) -> Path:
    parts = Path(name).parts if isinstance(name, str) else ()
    if (len(parts) != 2 or not parts[0].isidentifier() or parts[0] == directory.name
            or not parts[1].endswith(".cpp") or name != "/".join(parts)):
        raise ValueError(f"invalid shared LTCG source {name!r}")
    return directory.parent / name


def source_transfers(groups: dict, active: list[str], combined: dict[str, str]) -> tuple[set[Path], set[str]]:
    """One receiver may take part of a group. Its standalone build retains all sources."""
    owners, transfers = {}, set()
    for owner, group in groups.items():
        before = group.get("sources_before", {})
        if not isinstance(before, dict) or set(before) - set(group.get("sources", [])):
            raise ValueError(f"unknown LTCG insertion point for {owner}")
        for names in before.values():
            if not isinstance(names, list) or not names:
                raise ValueError(f"empty or invalid LTCG transfer for {owner}")
            for name in names:
                source = shared_source(ROOT / "src" / owner, name)
                donor = source.parent.name
                units = groups.get(donor, {}).get("sources", [])
                if (not isinstance(units, list) or units.count(source.name) != 1 or source in transfers
                        or donor in combined or owner in combined
                        or owners.setdefault(donor, owner) != owner):
                    raise ValueError(f"invalid or ambiguous LTCG transfer of {name!r}")
                transfers.add(source)
    for donor in owners:
        if (donor in owners.values() or all(ROOT / "src" / donor / name in transfers
                                           for name in groups[donor]["sources"])):
            raise ValueError(f"expected a partial non-nested transfer from {donor}")
    standalone = {donor for donor, owner in owners.items() if owner not in active}
    return {p for p in transfers if p.parent.name not in standalone}, standalone


def linked_sources(directory: Path, sources: list[Path], transfers: set[Path]) -> tuple[Path, ...]:
    """Return the complete ordered optimizer input, including cross-module units."""
    group = CONFIG.get("ltcg", {}).get(directory.name, {})
    local = group.get("sources", [])
    before = group.get("groups_before", {})
    if set(before) - set(local) or {directory / name for name in local} - set(sources):
        raise ValueError(f"unknown LTCG source for {directory.name}")
    linked = []
    for name in local:
        for unit in group.get("sources_before", {}).get(name, []):
            linked.append(shared_source(directory, unit))
        for child in before.get(name, []):
            folder = directory.parent / child
            linked.extend(linked_sources(folder, source_files(folder), transfers))
        if directory / name not in transfers:
            linked.append(directory / name)
    linked.extend(shared_source(directory, name) for name in group.get("shared_sources", []))
    for source in linked:
        if not source.is_file():
            raise ValueError(f"missing shared LTCG source {source}")
    # CL's /Fo and the CP932 staging directory both use flat, case-insensitive names.
    if len({path.name.lower() for path in linked}) != len(linked):
        raise ValueError(f"repeated LTCG source name for {directory.name}")
    return tuple(linked)


def plan(modules: list[str], version: str, *,
         ltcg_objects: set[str] | None = None) -> list[Module]:
    if len(set(modules)) != len(modules):
        raise ValueError("repeated module in build")
    # A source file has exactly one producer per link. Select LTCG groups first
    # so that a shared unit works the same in either module order. In a build
    # without that group the original module compiles its own standalone object.
    active = [m for m in modules if ltcg_objects is None or f"{m}_ltcg.obj" in ltcg_objects]
    combined = group_owners(CONFIG.get("ltcg", {}), active)
    transfers, standalone = source_transfers(CONFIG.get("ltcg", {}), active, combined)
    inputs = {}
    producers = {}
    for module in modules:
        directory = ROOT / "src" / module
        sources = source_files(directory)
        if not sources:
            raise ValueError(f"no sources for {module}")
        linked = ()
        if module in active and module not in combined:
            linked = linked_sources(directory, sources, transfers)
        else:
            # A group omitted by a test must not claim another group's sources.
            # Its own /GL inputs are not independent native objects either.
            group = CONFIG.get("ltcg", {}).get(module, {})
            omitted = {directory / name for name in group.get("sources", [])}
            sources = [p for p in sources if p not in omitted]
        for source in linked:
            if source in producers:
                raise ValueError(f"LTCG source {source} used by both {producers[source]} and {module}")
            producers[source] = module
        inputs[module] = sources, linked

    result = []
    for module, (sources, linked) in inputs.items():
        regular = tuple(source for source in sources if source not in producers)
        group = Module(ROOT / "build" / version / module, regular, linked)
        outputs = group.objects()
        if len(outputs) != len({path.name.casefold() for path in outputs}):
            raise ValueError(f"duplicate object name in {module}")
        if linked and module in standalone:
            # Isolate the full optimizer input without recompiling regular files.
            if regular:
                result.append(Module(group.output, regular, ()))
            group = Module(group.output.parent / "standalone" / module, (), linked)
        result.append(group)
    return result
