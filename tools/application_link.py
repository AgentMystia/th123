"""Verify CRT providers reached from WinMain in a separate VC8 diagnostic link."""

from collections.abc import Callable
from pathlib import Path
from tempfile import TemporaryDirectory

from build import run, windows
from coff import IMAGE_BASE_SYMBOL
from cpp_initializers import Initializers
from linked_sdk import LinkSDK
from matcher_archive import MatcherArchive
from project import DEV, TARGET
from retail import Retail
from runtime import Library
from runtime_blocks import check_block_map
from runtime_jumps import check_jump_map
from text_layout import TextLayout


def providers(options: dict, libraries: list[Library],
              runtime: dict[str, str], *, sdk: bool = False) -> tuple[dict[str, str], dict[str, str]]:
    """The original subset still needs its reviewed owners, even for shared code."""
    if not isinstance(options, dict) or set(options) - {"with_sdk", "without_sdk"} != {"only", "shared"}:
        raise ValueError("expected application-only symbols and shared providers")
    only, shared = options["only"], options["shared"]
    if (not isinstance(only, list) or not all(isinstance(k, str) and k in runtime for k in only)
            or len(set(only)) != len(only) or not isinstance(shared, dict)):
        raise ValueError("invalid application runtime selection")
    with_sdk = options.get("with_sdk", {})
    without_sdk = options.get("without_sdk", {})
    if (not isinstance(with_sdk, dict) or not isinstance(without_sdk, dict)
            or (shared.keys() & with_sdk.keys())
            or (shared.keys() & without_sdk.keys())
            or (with_sdk.keys() & without_sdk.keys())):
        raise ValueError("expected separate providers for SDK-specific application links")
    subset = {key: owner for key, owner in runtime.items() if key not in only}
    if not subset:
        raise ValueError("no runtime providers in the original subset")
    application = runtime.copy()
    # A different provider is allowed only among the copies checked byte for byte.
    for key, owner in {**shared, **with_sdk, **without_sdk}.items():
        allowed = {f"{lib.path.stem}:{Path(name).name}" for lib in libraries
                   for name in lib.shared.get(key, ())}
        if (key not in subset or not isinstance(owner, str) or owner not in allowed
                or owner == subset[key]):
            raise ValueError(f"invalid shared provider for {key} in the application")
        if key in shared or (sdk and key in with_sdk) or (not sdk and key in without_sdk):
            application[key] = owner
    return subset, application


def check_entry(path: Path) -> None:
    """Check the actual start address and providers for both entry symbols."""
    entries, startup, main = [], [], []
    preferred, bases = [], []
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Preferred", "load", "address", "is"]:
            preferred.append(fields[4:])
        if len(fields) >= 2 and fields[1] == IMAGE_BASE_SYMBOL:
            bases.append(fields)
        if fields[:3] == ["entry", "point", "at"] and len(fields) == 4:
            entries.append(fields[3])
        if len(fields) >= 4 and ":" in fields[0]:
            if fields[1] == "_WinMainCRTStartup":
                startup.append((fields[0], fields[-1]))
            if fields[1] == "_WinMain@16":
                main.append(fields[-1])
    base = f"{TARGET['image_base']:08x}"
    if preferred != [[base]] or bases != [["0000:00000000", IMAGE_BASE_SYMBOL, base, "<linker-defined>"]]:
        raise ValueError(f"{path} is missing the expected linker-defined image base")
    if (len(entries) != 1 or startup != [(entries[0], "libcmt:wincrt0.obj")]
            or main != ["win_main.obj"]):
        raise ValueError(f"{path} is missing the expected WinMain startup path")


def verify_application(version: str, folder: Path, objects: list[Path], libraries: list[Library],
                       runtime: dict[str, str], actual: dict[str, str], options: dict,
                       read_map: Callable[[Path, set[str]], dict[str, str]],
                       layout: TextLayout, matcher: MatcherArchive | None = None,
                       original: Retail | None = None, sdk: LinkSDK | None = None,
                       initializers: Initializers | None = None) -> dict[str, str]:
    """Verify every application provider and return the original subset for its own check."""
    subset, application = providers(options, libraries, runtime, sdk=sdk is not None)
    stale = (runtime.keys() - subset.keys()) & actual.keys()
    if stale:
        raise ValueError(f"{min(stale)} is also present in the subset link")
    linker = DEV / "tools" / f"msvc8-{version}" / "bin" / "link.exe"
    with TemporaryDirectory(dir=folder) as temporary:
        work = Path(temporary)
        path = work / "application.map"
        # The regular command line cannot hold the full application object list.
        # Do not force entry points or archive members. Unfinished references may
        # remain unresolved in this diagnostic. Never execute its image.
        order = work / "text.order"
        layout.ordered.write_order(order)
        inputs = [obj for obj in objects if not matcher or obj not in matcher.inputs]
        inputs.extend(lib.path for lib in libraries)
        if matcher:
            inputs.append(matcher.build(work, linker))
        if sdk:
            inputs = [*sdk.objects, *inputs, *sdk.libraries]
        args = [
            '/ORDER:@"' + windows(order) + '"',
            "/NOLOGO", "/SUBSYSTEM:WINDOWS", "/MACHINE:X86", "/INCREMENTAL:NO",
            "/OPT:REF", "/OPT:ICF", "/NODEFAULTLIB", "/FORCE:UNRESOLVED",
            '/OUT:"' + windows(work / "diagnostic.exe") + '"',
            '/MAP:"' + windows(path) + '"',
            *(f'"{windows(p)}"' for p in inputs),
        ]
        response = work / "application.rsp"
        response.write_text("\n".join(args) + "\n", encoding="ascii")
        run(str(DEV / "wine-qemu-loader.sh"), str(linker), "@" + windows(response),
            log=folder / "application.log")
        check_entry(path)
        layout.original.check_map(path)
        layout.ordered.check_map(path)
        layout.ordered.check_image(work / "diagnostic.exe", original, path)
        if matcher:
            matcher.check_map(path)
        linked = read_map(path, set(application))
        for symbol, owner in application.items():
            if linked.get(symbol) != owner:
                raise ValueError(f"expected {symbol} from {owner} in the application")
        check_jump_map(path, libraries)
        check_block_map(path, libraries, application, work / "diagnostic.exe", initializers)
        if sdk:
            sdk.verify(work / "diagnostic.exe", path, folder / "application.log", layout.ordered.end)
        path.replace(folder / path.name)
    count = len(layout.original.symbols)
    print(f"{count} ordered .text symbols verified at their original addresses")
    unused = len(layout.ordered.unreferenced)
    if unused:
        noun = "alias" if unused == 1 else "aliases"
        print(f"{unused} unused .text {noun} verified in separate images")
    print(f"{len(layout.ordered.symbols) - count} more .text symbols verified at relative offsets")
    print(f"{sum(gap.size for gap in layout.ordered.padding)} alignment bytes verified "
          f"in {len(layout.ordered.padding)} .text gaps")
    print(f"{len(application)} runtime symbols verified from WinMain by VC8 LINK")
    return subset
