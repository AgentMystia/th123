"""Use the VC8 map file to check the selected providers of duplicate STL routines."""

import argparse
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from build import compile_objects, run, windows
from compare import index_objects, read_entries, select_definitions
from project import CONFIG, DEV, ROOT, catalogs, library_owners, link_order, read_original
from retail import Retail


def read_map(path: Path, symbols: set[str]) -> dict[str, str]:
    selected = {}
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        columns = line.split()
        if len(columns) >= 4 and columns[1] in symbols and ":" in columns[0]:
            name = columns[1]
            if name in selected:
                raise ValueError(f"ambiguous link map entry for {name}")
            selected[name] = columns[-1]
    return selected


def verify(version: str) -> None:
    modules, configs = catalogs()
    entries = read_entries(configs, Retail(read_original()))
    owners = library_owners()
    objects = link_order(compile_objects(modules, version, False))
    index = index_objects(objects)
    participants = set()
    expected = {}
    for symbol in owners:
        if symbol not in entries or entries[symbol].kind != "library":
            raise ValueError(f"orphaned library selection for {symbol} in project.toml")
        entry = entries[symbol]
        definitions = index.get(entry.symbol, [])
        if not definitions:
            raise ValueError(f"missing library definition for {entry.symbol}")
        selected, = select_definitions(entry, definitions, owners)
        expected[entry.symbol] = selected.path
        participants.update(d.path for d in definitions)
    if not expected:
        print("No explicit library selections to verify")
        return

    folder = ROOT / "build" / version / "link"
    folder.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=folder) as temporary:
        work = Path(temporary)
        # The map omits directory names. Give two objects named e.g. playback.obj
        # different basenames without changing their contents or their order.
        copies = {}
        for path in objects:
            if path in participants:
                copy = work / f"input{len(copies):03d}.obj"
                shutil.copyfile(path, copy)
                copies[path] = copy
        map_path = folder / "providers.map"
        # This diagnostic link is deliberately incomplete. Only the map is read.
        # No output DLL survives the temporary directory or is ever executed.
        run(str(DEV / "msvc-in-container.sh"), version, "/nologo", "/LD",
            "/Fe" + windows(work / "providers.dll"), *map(windows, copies.values()),
            "/link", "/NOENTRY", "/NODEFAULTLIB", "/INCREMENTAL:NO",
            "/OPT:REF", "/OPT:NOICF", "/FORCE:UNRESOLVED", "/MAP:" + windows(map_path),
            *(f"/INCLUDE:{name}" for name in expected), log=folder / "providers.log")
        actual = read_map(map_path, set(expected))
        for symbol, path in expected.items():
            if actual.get(symbol) != copies[path].name:
                raise ValueError(f"wrong or missing provider of {symbol} in {map_path}")
            print(f"OK {entries[symbol].address:08x} {path.relative_to(folder.parent)} "
                  f"({len(index[symbol])} definitions)")
    print(f"{len(expected)} selected library providers verified by VC8 LINK")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", choices=CONFIG["compiler"], default=CONFIG["build"]["compiler"])
    try:
        verify(parser.parse_args().compiler)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"check-link: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
