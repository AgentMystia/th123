"""Run x86 behavior checks against the same objects the byte comparator reads."""

import argparse
import hashlib
import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from build import compile_groups, flags_for, run, windows
from build_plan import Module, plan
from check_link import read_map
from project import CONFIG, DEV, ROOT, link_order
from setup_runtime import archive_path, checked_archive


def suite_options(module: str, name: str) -> dict:
    """Expand shared object lists without changing the global test configuration."""
    options = CONFIG.get("tests", {}).get(name, {})
    if "group" not in options:
        return options
    group = options["group"]
    shared = CONFIG.get("test_groups", {}).get(group)
    if not shared:
        raise ValueError(f"unknown or empty test group {group}")
    modules = list(options.get("modules", []))
    for path in shared:
        owner, sep, obj = path.partition("/")
        if not owner or not sep or "/" in obj or not obj.endswith(".obj"):
            raise ValueError(f"expected module/object.obj in test group {group}, got {path}")
        if owner != module and owner not in modules:
            modules.append(owner)
    return {**options, "modules": modules, "include": [*shared, *options.get("include", [])]}


def select_objects(objects: list[Path], options: dict) -> list[Path]:
    """Keep the configured link order. Allow qualification for common filenames."""
    if "include" in options and "exclude" in options:
        raise ValueError("choose include or exclude for a test executable")
    including = "include" in options
    names = options.get("include" if including else "exclude", [])
    selection = set()
    for name in names:
        matches = [path for path in objects if name in (path.name, f"{path.parent.name}/{path.name}")]
        if len(matches) != 1:
            raise ValueError(f"expected one object for {name}, found {len(matches)}")
        selection.add(matches[0])
    return [path for path in objects if (path in selection) == including]


def suite_plan(module: str, version: str, options: dict) -> list[Module]:
    """Allow a suite to select a standalone /GL group when its parent is absent."""
    names = [module, *options.get("modules", [])]
    objects = None
    if "include" in options:
        objects = {Path(obj).name for obj in options["include"]}
    return plan(names, version, ltcg_objects=objects)


def objects_for_test(module: str, version: str, options: dict) -> list[Path]:
    groups = suite_plan(module, version, options)
    candidates = [path for group in groups for path in group.objects()]
    wanted = set(select_objects(candidates, options))
    selected = [group.select(wanted) for group in groups]
    return link_order(compile_groups(selected, version, False))


def verify_test_providers(link_map: Path, providers: dict[str, list[str]],
                          selected: list[Path]) -> None:
    """Check the actual test executable before running any private LTCG calls."""
    expected = {}
    for owner, symbols in providers.items():
        if len([path for path in selected if path.name == owner]) != 1 or not symbols:
            raise ValueError(f"unknown or ambiguous test provider {owner}")
        for name in symbols:
            if name in expected:
                raise ValueError(f"repeated test provider for {name}")
            expected[name] = owner
    actual = read_map(link_map, set(expected))
    for name, owner in expected.items():
        if actual.get(name) != owner:
            raise ValueError(f"{link_map.name}: expected {name} from {owner}, got {actual.get(name)}")


def run_executable(exe: Path, work: Path, args: list[str]) -> None:
    """Reject a Wine debugger exit even when the loader reports success."""
    log = work / "test.log"
    run("env", "-C", str(work), str(DEV / "wine-qemu-loader.sh"), str(exe), *args, log=log)
    output = log.read_text(errors="replace")
    if output:
        print(output, end="", flush=True)
    failure = re.search(
        r"(?im)^[ \t]*(?:assertion failed\b|(?:wine:\s*)?unhandled (?:exception|page fault)\b"
        r"|backtrace:)|\bstarting debugger\b", output)
    if failure:
        raise ValueError(f"{exe.name}: {failure.group().strip()}")


def run_suite(module: str, version: str, retail: bool, selected_test: str | None) -> int:
    tests = sorted((ROOT / "tests" / module).glob("*_test.cpp"))
    if selected_test:
        tests = [path for path in tests if path.stem == selected_test]
    if not tests:
        raise ValueError(f"no C++ tests found for {module}")
    destination = ROOT / "build" / version / "tests" / module
    destination.mkdir(parents=True, exist_ok=True)
    flags = [flag for flag in flags_for(module) if flag != "/DNDEBUG"]
    if module == "codec":
        flags.append("/I" + windows(ROOT / "src/codec"))
    # Put the same C runtime used for the full comparison ahead of default libraries.
    runtime = [checked_archive(archive_path(DEV))] if version == "sp1" else []
    for source in tests:
        exe = destination / source.with_suffix(".exe").name
        obj = exe.with_suffix(".obj")
        print(f"Testing {module}/{source.name}", flush=True)
        options = suite_options(module, source.stem)
        selected = objects_for_test(module, version, options)
        # A driver may instantiate an ordinary STL method with the same name
        # as a private, register-optimized LTCG version. Put the game objects
        # first for these tests, then confirm the selection in the LINK map.
        providers = options.get("providers", {})
        link_map = exe.with_suffix(".map")
        inputs = [*selected, source] if providers else [source, *selected]
        map_flags = ["/MAP:" + windows(link_map)] if providers else []
        run(str(DEV / "msvc-in-container.sh"), version, *flags, "/I" + windows(ROOT / "src"),
            "/UNDEBUG", "/Fo" + windows(obj), "/Fe" + windows(exe), *map(windows, inputs), *map(windows, runtime),
            "/link", "/INCREMENTAL:NO", "/OPT:REF", "/OPT:ICF", *map_flags,
            "user32.lib", "gdi32.lib", "winmm.lib", "ole32.lib")
        if providers:
            verify_test_providers(link_map, providers, selected)
        # Tests that use Win32 file APIs must never share the user's profile directory.
        with TemporaryDirectory(dir=destination) as work:
            args = []
            if retail and "fixture" in options:
                original = DEV / "retail-game" / options["fixture"]
                fixture = original.read_bytes()
                if hashlib.sha256(fixture).hexdigest() != options["fixture_sha256"]:
                    raise ValueError(f"unexpected fixture contents in {original}")
                (Path(work) / "fixture.bin").write_bytes(fixture)
                args = ["--fixture"]
            run_executable(exe, Path(work), args)
            if args:
                if (Path(work) / "roundtrip.bin").read_bytes() != fixture:
                    raise ValueError(f"round trip differs for {original.name}")
                print(f"  {original.name}: {len(fixture)} bytes identical after load and save")
    return len(tests)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--module", action="append", help="select a module (repeatable)")
    parser.add_argument("--compiler", choices=CONFIG["compiler"], default=CONFIG["build"]["compiler"])
    parser.add_argument("--retail", action="store_true", help="include pinned retail file tests")
    parser.add_argument("--test", help="run only this test executable in the requested module")
    args = parser.parse_args()
    if args.test and not args.module:
        parser.error("--test requires --module")
    modules = args.module or sorted({p.parent.name for p in (ROOT / "tests").glob("*/*_test.cpp")})
    try:
        if not modules:
            raise ValueError("no C++ tests found")
        passed = sum(run_suite(module, args.compiler, args.retail, args.test) for module in modules)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"test_cpp: {error}", file=sys.stderr)
        return 1
    print(f"{passed} x86 test executables passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
