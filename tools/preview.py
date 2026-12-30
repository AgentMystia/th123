"""Link a separate, runnable Win32 development build and test it before publication."""

from pathlib import Path
from struct import pack
from tempfile import TemporaryDirectory

import pefile

from application_link import check_entry
from build import compiler_source, flags_for, run, windows
from linked_sdk import LinkSDK
from matcher_archive import MatcherArchive
from project import DEV, ROOT, digest
from resources import build, icon_file
from runtime import Library
from test_cpp import run_executable
from text_layout import TextLayout


def preview_icon() -> bytes:
    """Draw a small four-bit ice crystal for the preview without the retail icon."""
    palette = (0x000000, 0x172549, 0x205789, 0x38C8CD, 0xACFAF9, 0xFFFFFF)
    bitmap = bytearray(pack("<IiiHHIIiiII", 40, 32, 64, 1, 4, 0, 0, 0, 0, 0, 0))
    bitmap.extend(pack("<16I", *palette, *([0] * (16 - len(palette)))))
    mask = bytearray()
    for row in range(31, -1, -1):
        pixels = []
        for col in range(32):
            x, y = abs(2 * col - 31), abs(2 * row - 31)
            if x + y > 50 or max(x, y) == 31:
                color = 0
            elif min(x, y) == 1 and max(x, y) <= 23:
                color = 5
            elif (x == y and x <= 17) or (x + y == 18 and min(x, y) <= 7):
                color = 4
            elif x + y <= 13:
                color = 3
            else:
                color = 2 if row < 16 else 1
            pixels.append(color)
        bitmap.extend((a << 4) | b for a, b in zip(pixels[::2], pixels[1::2]))
        mask.extend(pack(">I", sum((not c) << (31 - i) for i, c in enumerate(pixels))))
    return icon_file(bitmap + mask)


def check_preview(exe: Path, link_map: Path, log: Path) -> None:
    """Reject diagnostic links and malformed images before the native smoke test."""
    check_entry(link_map)
    if any(s in log.read_bytes() for s in (b"LNK4088", b"error LNK")):
        raise ValueError("incomplete preview link")
    with pefile.PE(str(exe), fast_load=True) as pe:
        if (pe.FILE_HEADER.Machine != 0x14c or not pe.FILE_HEADER.Characteristics & 2
                or pe.FILE_HEADER.Characteristics & 0x2000
                or pe.OPTIONAL_HEADER.Magic != 0x10b or pe.OPTIONAL_HEADER.Subsystem != 2
                or not pe.OPTIONAL_HEADER.AddressOfEntryPoint
                or not pe.OPTIONAL_HEADER.DATA_DIRECTORY[2].Size):
            raise ValueError("expected a Win32 x86 application with resources")
    with TemporaryDirectory(dir=exe.parent) as scratch:
        run_executable(exe, Path(scratch), ["--self-test"])
        output = (Path(scratch) / "test.log").read_bytes().splitlines()
        if b"TH123 preview: startup checks passed" not in output:
            raise ValueError("missing preview startup confirmation")


def build_preview(version: str, objects: list[Path], libraries: list[Library],
                  matcher: MatcherArchive, sdk: LinkSDK, layout: TextLayout) -> None:
    """Reuse the checked inputs, replacing just WinMain and adding loose-file support."""
    folder = ROOT / "build" / version
    output = folder / "preview"
    output.mkdir(parents=True, exist_ok=True)
    linker = DEV / "tools" / f"msvc8-{version}" / "bin" / "link.exe"
    main = folder / "framework" / "win_main.obj"
    if objects.count(main) != 1:
        raise ValueError("expected exactly one application entry object")
    with TemporaryDirectory(dir=folder) as temporary:
        work = Path(temporary)
        obj = work / main.name
        source = compiler_source(ROOT / "src/framework/win_main.cpp", work)
        launcher = ROOT / "preview/launch.cpp"
        run(str(DEV / "msvc-in-container.sh"), version, *flags_for("framework"),
            "/DTH123_PREVIEW", "/c", "/I" + windows(ROOT / "src"), "/Fo" + windows(work) + "\\",
            windows(source), windows(launcher))
        build(preview_icon(), work)
        # The SP1 link distribution does not include cvtres. Use the matching
        # tool from the same RTM directory that supplied the resource compiler.
        cvtres = DEV / "tools/msvc8-rtm/bin/cvtres.exe"
        if digest(cvtres) != "91b2e82a6bc7dff3cd1336caec81d515b7422c39a5ae19d5dc87673239f00430":
            raise ValueError("unexpected VC8 resource converter")
        resource = work / "resources.obj"
        run(str(DEV / "wine-qemu-loader.sh"), str(cvtres), "/NOLOGO", "/MACHINE:X86",
            "/OUT:" + windows(resource), windows(work / "th123.res"))
        regular = [obj if p == main else p for p in objects if p not in matcher.inputs]
        inputs = [*sdk.objects, *regular, work / "launch.obj", resource,
                  *(lib.path for lib in libraries), matcher.build(work, linker), *sdk.libraries]
        exe = work / "th123.exe"
        path = work / "preview.map"
        log = folder / "preview.log"
        order = work / "preview.order"
        layout.ordered.write_order(order)
        args = [
            "/NOLOGO", "/SUBSYSTEM:WINDOWS", "/MACHINE:X86", "/INCREMENTAL:NO",
            "/OPT:REF", "/OPT:ICF", "/NODEFAULTLIB",
            f'/ORDER:@"{windows(order)}"', f'/OUT:"{windows(exe)}"', f'/MAP:"{windows(path)}"',
            *(f'"{windows(p)}"' for p in inputs),
        ]
        response = work / "preview.rsp"
        response.write_text("\n".join(args) + "\n", encoding="ascii")
        run(str(DEV / "wine-qemu-loader.sh"), str(linker), "@" + windows(response), log=log)
        check_preview(exe, path, log)
        checksum = digest(exe)
        (output / "SHA256SUMS").write_text(f"{checksum}  th123.exe\n", encoding="ascii")
        (output / "README.txt").write_bytes((ROOT / "preview/README.txt").read_bytes())
        path.replace(folder / "preview.map")
        exe.replace(output / exe.name)
        print(f"Preview built and tested: {output / exe.name}  SHA256 {checksum}")
