"""Check the selected library and deleting destructor providers in VC8 LINK maps."""

import argparse
import re
import shutil
import subprocess
import sys
from functools import partial
from pathlib import Path
from tempfile import TemporaryDirectory

from application_link import verify_application
from build import compile_objects, run, windows
from compare import LOCAL_PREFIX, index_objects, read_catalogs, read_entries, select_definitions
from cpp_initializers import Initializers
from linked_sdk import link_sdk
from matcher_archive import matcher_archive
from project import CONFIG, DEV, ROOT, catalogs, library_owners, link_order, read_original
from retail import Retail
from runtime import Library, add_runtime, load_libraries
from runtime_blocks import check_block_map
from runtime_jumps import check_jump_map
from text_duplicates import check_unused_aliases
from text_layout import check_text_folds, text_layout
from verified import check_records


def private_providers(libraries: list[Library]) -> dict[str, tuple[str, ...]]:
    return {key: tuple(f"{lib.path.stem}:{Path(name).name}" for name in group)
            for lib in libraries for key, group in lib.shared.items() if key.startswith(LOCAL_PREFIX)}


def read_map(path: Path, symbols: set[str], *,
             folded: dict[str, tuple[str, ...]] | None = None, icf: bool = False) -> dict[str, str]:
    # VC8 reports private functions under their raw names in "Static symbols".
    # Other members can have unrelated functions with exactly the same names.
    folded = folded or {}
    private = {}
    rows = {}
    remaining = {}
    for key in symbols:
        if key.startswith(LOCAL_PREFIX):
            archive, member = key.removeprefix(LOCAL_PREFIX).split(":", 1)
            member, _, label = member.partition("!")
            primary = f"{archive}:{Path(member).name}"
            group = folded.get(key, (primary,))
            if not group or group[0] != primary or not label or label in symbols:
                raise ValueError(f"ambiguous private function in link map: {key}")
            for owner in group:
                if (label, owner) in private:
                    raise ValueError(f"ambiguous private function in link map: {key}")
                private[label, owner] = key
            # The subset uses /OPT:NOICF with only the primary caller. The
            # application folds every listed copy and emits a row for each.
            if key in folded:
                remaining[key] = len(group) if icf else 1
    selected = {}
    locations = set()
    static = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        if line.strip() == "Static symbols":
            static = True
        columns = line.split()
        if len(columns) >= 4 and ":" in columns[0]:
            name = columns[1]
            key = private.get((name, columns[-1]))
            if key:
                if (not static or len(columns) != 5 or columns[3] != "f"
                        or not re.fullmatch(r"[0-9a-fA-F]{4}:[0-9a-fA-F]{8}", columns[0])
                        or not re.fullmatch(r"[0-9a-fA-F]{8}", columns[2])):
                    raise ValueError(f"invalid or duplicate private function in link map: {key}")
                if key in remaining:
                    remaining[key] -= 1
                    if remaining[key] < 0 or rows.setdefault(key, columns) != columns:
                        raise ValueError(f"conflicting folded private function in link map: {key}")
                    if key in selected:
                        continue
                location = int(columns[2], 16)
                if location in locations:
                    raise ValueError(f"invalid or duplicate private function in link map: {key}")
                locations.add(location)
                name = key
            elif name not in symbols or name.startswith(LOCAL_PREFIX):
                continue
            if name in selected:
                raise ValueError(f"ambiguous link map entry for {name}")
            selected[name] = columns[-1]
    for key, count in remaining.items():
        if count:
            raise ValueError(f"missing folded private function in link map: {key}")
    return selected


def verify(version: str, snapshot: Path | None = None, *, sdk: bool = False,
           preview: bool = False) -> None:
    if preview and (not sdk or version != "sp1"):
        raise ValueError("the development executable needs the SP1 compiler and SDK inputs")
    modules, configs = catalogs()
    original = None
    if snapshot is None:
        original = Retail(read_original())
        entries = read_entries(configs, original)
    else:
        entries = read_catalogs(configs)
    owners = library_owners()
    objects = link_order(compile_objects(modules, version, False))
    index = index_objects(objects)
    libraries = load_libraries(configs, version)
    # Only the application needs retail startup order. Keep the independent
    # forced-provider link in its original module order and check its own table.
    subset_objects = objects
    subset_initializers = initializers = None
    if any(lib.callbacks for lib in libraries):
        subset_initializers = Initializers.collect(objects, entries, original)
        objects, initializers = subset_initializers.arrange(objects, index, owners)
        # Derive implicit SELECT_ANY owners from the actual command line as well.
        ranks = {path: i for i, path in enumerate(objects)}
        for definitions in index.values():
            if len(definitions) > 1:
                definitions.sort(key=lambda d: ranks[d.path])
    runtime = add_runtime(libraries, entries, index)
    if snapshot is not None:
        progress = (ROOT / "docs" / "progress.md").read_text(encoding="utf-8")
        check_records(snapshot, entries, index, owners, progress)
    if sdk and (not runtime or not owners or "application" not in CONFIG["link"]):
        raise ValueError("SDK verification requires the application link")
    participants = set()
    expected = {}
    for symbol in owners:
        if symbol in runtime:
            raise ValueError(f"cannot force runtime symbol {symbol} into the link")
        if symbol not in entries or not entries[symbol].selectable:
            raise ValueError(f"invalid COMDAT selection for {symbol} in project.toml")
        entry = entries[symbol]
        definitions = index.get(entry.symbol, [])
        if not definitions:
            raise ValueError(f"missing COMDAT definition for {entry.symbol}")
        selected, = select_definitions(entry, definitions, owners)
        expected[entry.symbol] = selected.path
        participants.update(d.path for d in definitions)
    if not expected:
        if runtime:
            raise ValueError("no application roots for runtime verification")
        print("No explicit COMDAT selections to verify")
        return

    folder = ROOT / "build" / version / "link"
    folder.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=folder) as temporary:
        work = Path(temporary)
        # The map omits directory names. Give two objects named e.g. playback.obj
        # different basenames without changing their contents or their order.
        copies = {}
        for path in subset_objects:
            if path in participants:
                copy = work / f"input{len(copies):03d}.obj"
                shutil.copyfile(path, copy)
                copies[path] = copy
        map_path = folder / "providers.map"
        # This diagnostic link is incomplete. Read its MAP and CRT pointer tables only.
        # No output DLL survives the temporary directory or is ever executed.
        # Search the pinned archives after the regular objects. No runtime
        # symbol is forced into the link with /INCLUDE.
        # Pass the objects and libraries through a response file so deep
        # checkout paths stay under Windows' 32 KB command-line limit. cl.exe
        # does not accept /link inside a response file, and does not expand
        # @files after /link, so the linker options stay on the command line.
        cl_args = [
            "/nologo", "/LD", "/Fe" + windows(work / "providers.dll"),
            *map(windows, copies.values()),
            *(windows(lib.path) for lib in libraries),
        ]
        link_args = [
            "/NOENTRY", "/NODEFAULTLIB", "/INCREMENTAL:NO",
            "/OPT:REF", "/OPT:NOICF", "/FORCE:UNRESOLVED", "/MAP:" + windows(map_path),
            *(f"/INCLUDE:{name}" for name in expected),
        ]
        cl_response = work / "providers.rsp"
        cl_response.write_text("\n".join(cl_args) + "\n", encoding="ascii")
        run(str(DEV / "msvc-in-container.sh"), version, "@" + windows(cl_response),
            "/link", *link_args, log=folder / "providers.log")
        folded = private_providers(libraries)
        actual = read_map(map_path, set(expected) | set(runtime), folded=folded)
        if runtime and "application" in CONFIG["link"]:
            matcher = matcher_archive(CONFIG["link"].get("matcher"), objects, entries, index,
                                      owners, libraries)
            layout = text_layout(CONFIG["link"].get("text_prefix_end"),
                                 CONFIG["link"].get("text_ranges"), objects, entries, index, owners,
                                 matcher_members=matcher.inputs)
            layout = check_unused_aliases(layout, CONFIG["link"].get("text_unreferenced", {}),
                                          entries, index, owners, objects, copies, map_path,
                                          work / "providers.dll")
            read_application = partial(read_map, folded=folded, icf=True)
            extra = link_sdk(work, entries, snapshot, original) if sdk else None
            runtime = verify_application(version, folder, objects, libraries, runtime,
                                         actual, CONFIG["link"]["application"], read_application, layout,
                                         matcher, original, extra, initializers)
            check_text_folds(folder / "application.map", CONFIG["link"].get("text_folds", {}),
                             layout.ordered.end, objects, entries, index, owners)
        check_jump_map(map_path, libraries)
        check_block_map(map_path, libraries, runtime, work / "providers.dll",
                        subset_initializers.subset(copies) if subset_initializers else None)
        for symbol, owner in runtime.items():
            if actual.get(symbol) != owner:
                raise ValueError(f"expected {symbol} from {owner} in {map_path}")
        for symbol, path in expected.items():
            if actual.get(symbol) != copies[path].name:
                raise ValueError(f"wrong or missing provider of {symbol} in {map_path}")
            print(f"OK {entries[symbol].address:08x} {path.relative_to(folder.parent)} "
                  f"({len(index[symbol])} definitions)")
        if preview:
            from preview import build_preview
            build_preview(version, objects, libraries, matcher, extra, layout)
    if runtime:
        print(f"{len(runtime)} runtime symbols verified by VC8 LINK")
    print(f"{len(expected)} selected COMDAT providers verified by VC8 LINK")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", choices=CONFIG["compiler"], default=CONFIG["build"]["compiler"])
    parser.add_argument("--snapshot", type=Path,
                        help="verify all records against a published digest and check LINK providers without the PE")
    parser.add_argument("--sdk", action="store_true",
                        help="link the x86 SDKs and verify imports, DirectX data and unfinished references")
    parser.add_argument("--preview", action="store_true",
                        help="also link and run the separate loose-file preview after SDK verification")
    args = parser.parse_args()
    try:
        verify(args.compiler, args.snapshot, sdk=args.sdk, preview=args.preview)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"check-link: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
