"""Bind a comparison to the source inputs, COFF objects and address books it used."""

import hashlib
import tomllib
from pathlib import Path
from tempfile import TemporaryDirectory

from build import cached, flags_for, input_hash, ltcg_flags
from build_plan import Module, plan
from compare import Result, compare, index_objects, read_entries
from project import CONFIG, ROOT, TARGET, catalogs, digest, library_owners, link_order
from retail import Retail
from runtime import Library, add_runtime, load_libraries


def write_atomic(path: Path, text: str) -> None:
    """A reader should see either complete snapshot, even during a parallel build."""
    path.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=path.parent) as directory:
        temp = Path(directory) / path.name
        temp.write_text(text, encoding="utf-8")
        if path.exists():
            temp.chmod(path.stat().st_mode & 0o777)
        temp.replace(path)


def verify_configuration(modules: list[str]) -> None:
    """Changing tests alone does not invalidate a comparison. Link order matters."""
    current = tomllib.loads((ROOT / "project.toml").read_text(encoding="utf-8"))
    for section in ("target", "compiler", "build", "link"):
        if current.get(section) != CONFIG.get(section):
            raise ValueError(f"{section} settings changed during verification")
    for module in modules:
        if current.get("ltcg", {}).get(module) != CONFIG.get("ltcg", {}).get(module):
            raise ValueError(f"{module} ltcg settings changed during verification")
    for group in ("select_any", "runtime"):
        providers = list(CONFIG.get("link", {}).get(group, {}))
        if providers != list(current.get("link", {}).get(group, {})):
            raise ValueError("object order changed during verification")


def object_record(path: Path, sources: list[Path], compiler: str, flags: list[str]) -> dict:
    key = input_hash(sources, compiler, flags)
    if not cached(path, key):
        raise ValueError(f"missing or stale {path.name} in {path.parent.name}. Rerun make match")
    return {
        "inputs": [source.relative_to(ROOT).as_posix() for source in sources],
        "inputs_sha256": key,
        "sha256": digest(path),
    }


def manifest(groups: list[Module], paths: list[Path], compiler: str,
             libraries: list[Library]) -> dict:
    """Collect the same inputs used by compile_regular and compile_ltcg."""
    objects = {}
    ltcg = {}
    flags = {}
    for group in groups:
        module = group.output.name
        if module == "codec":
            import codec_build
            codec_build.verify()
        flags[module] = flags_for(module)
        for source in group.regular:
            obj = group.object_for(source)
            record = object_record(obj, [source], compiler, flags[module])
            if module == "codec":
                record["compiler"] = codec_build.VERSION
            objects[f"{module}/{obj.name}"] = record
        if group.linked:
            options, link = ltcg_flags(module)
            ltcg[module] = {**CONFIG["ltcg"][module], "flags": options, "link": link}
            obj = group.ltcg_object
            objects[f"{module}/{obj.name}"] = object_record(
                obj, list(group.linked), compiler, options + link)
    ordered = link_order([obj for group in groups for obj in group.objects()])
    return {
        "format_version": 1,
        "target": TARGET,
        "compiler": CONFIG["compiler"][compiler]["version"],
        "flags": flags,
        "ltcg": ltcg,
        "catalogs": {p.relative_to(ROOT).as_posix(): digest(p) for p in paths},
        "objects": objects,
        "runtime": [lib.record() for lib in libraries],
        "link_order": [f"{p.parent.name}/{p.name}" for p in ordered],
    }


def row(result: Result) -> dict:
    entry = result.entry
    return {
        "module": entry.module, "symbol": entry.symbol, "kind": entry.kind,
        "address": f"{entry.address:08x}", "start": f"{entry.start:08x}", "size": entry.size,
        "compiled_size": len(result.compiled), "matches": result.matches,
        "original_sha256": hashlib.sha256(result.original).hexdigest(),
        "compiled_sha256": hashlib.sha256(result.compiled).hexdigest(),
        "first_difference": result.first_difference(), "errors": result.errors,
        "relocations": result.relocations, "sources": list(result.sources),
        "discarded": list(result.discarded),
    }


def summary(results: list[Result]) -> dict:
    # LINK can fold identical methods onto one address. Count that range only once.
    ranges = {}
    for result in results:
        address = result.entry.start
        if address not in ranges or not result.matches:
            ranges[address] = result

    totals = {
        "relocations": sum(r.relocations for r in ranges.values()),
        "passed": all(result.matches for result in results),
    }
    for kind, label in [
        ("function", "functions"),
        ("library", "libraries"),
        ("library_block", "library_blocks"),
        ("compiler", "compiler_helpers"),
        ("eh_code", "exception_handlers"),
        ("eh_data", "exception_tables"),
        ("literal", "literals"),
        ("vtable", "vtables"),
        ("rtti", "rtti_records"),
    ]:
        group = [r for r in ranges.values() if r.entry.kind == kind]
        totals["registered_" + label] = len(group)
        totals["matched_" + label] = sum(r.matches for r in group)
        totals[kind + "_bytes"] = sum(r.entry.size for r in group if r.matches)
        if kind == "function":
            totals["registered_bytes"] = sum(r.entry.size for r in group)
            totals["matched_bytes"] = totals["function_bytes"]
    return totals


def measure(image: Retail, selection: list[str] | None, compiler: str,
            built: list[Path] | None = None) -> tuple[list[Result], dict]:
    """Compare current objects. With no build step this also audits a saved report."""
    modules, paths = catalogs(selection)
    groups = plan(modules, compiler)
    objects = [obj for group in groups for obj in group.objects()]
    if built is not None and objects != built:
        raise ValueError("source list changed during compilation. Rerun make match")
    libraries = load_libraries(paths, compiler)
    report = manifest(groups, paths, compiler, libraries)
    entries = read_entries(paths, image)
    index = index_objects(link_order(objects))
    add_runtime(libraries, entries, index)
    results = compare(entries, index, image, library_owners(modules))

    # A source, catalog or compiled object could have changed since the build.
    # Recompute the manifest before allowing the result to be published.
    verify_configuration(modules)
    if (catalogs(selection) != (modules, paths)
            or manifest(plan(modules, compiler), paths, compiler,
                        load_libraries(paths, compiler)) != report):
        raise ValueError("input files changed during comparison. Rerun make match")
    report.update({
        "summary": summary(results),
        "results": [row(result) for result in results],
        "references": {name: f"{entry.address:08x}" for name, entry in sorted(entries.items())
                       if entry.kind == "reference"},
    })
    return results, report
