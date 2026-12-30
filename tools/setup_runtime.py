"""Extract just the VC8 SP1 x86 static C runtime from Microsoft's KB971090."""

import argparse
import hashlib
import os
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from project import CONFIG, DEV

UPDATE = "VS80sp1-KB971090-X86-INTL"
URL = ("https://download.microsoft.com/download/D/2/3/D23F9F62-3DEE-4EC0-B3B9-D64E9F573D1F/"
       + UPDATE + ".exe")
PACKAGE_SIZE = 261194672
ARCHIVE_SIZE = 7705590
PACKAGE_SHA256 = "38494dccecaa3fec1fd7b1cd9b93df5f77bee7305971513364e8fcf9339d3618"
PATCH = UPDATE + ".msp"
CABINET = "PCW_CAB_VS_10837"
MEMBER = "FL_libcmt_lib_____X86.3643236F_FC70_11D3_A536_0090278A1BB8"


def archive_path(dev: Path) -> Path:
    # Keep the earlier SP1 libraries and their original manifest intact.
    return dev / "tools/msvc8-sp1-kb971090/libcmt.lib"


def verify(path: Path, size: int, expected: str) -> None:
    if not path.is_file() or path.stat().st_size != size:
        raise ValueError(f"missing or wrong-sized KB971090 input: {path}")
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != expected:
            raise ValueError(f"unexpected SHA-256 for {path}")


def checked_archive(path: Path) -> Path:
    verify(path, ARCHIVE_SIZE, CONFIG["link"]["runtime"]["libcmt"]["sp1"])
    return path


def provision(dev: Path, package: Path | None = None) -> Path:
    destination = archive_path(dev)
    if destination.exists():
        return checked_archive(destination)
    destination.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=destination.parent) as folder:
        work = Path(folder)
        if package is None:
            package = work / (UPDATE + ".exe")
            subprocess.run(["curl", "-fSL", "--proto", "=https", "--retry", "5",
                            "--retry-delay", "5", "--retry-connrefused", "-o", package, URL],
                           check=True)
        verify(package, PACKAGE_SIZE, PACKAGE_SHA256)
        # Both the executable and the Windows Installer package are read as archives.
        subprocess.run(["cabextract", "-q", "-d", work, "-F", PATCH, package.resolve()], check=True)
        subprocess.run(["7z", "e", "-y", "-o" + str(work), work / PATCH, CABINET],
                       check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["cabextract", "-q", "-d", work, "-F", MEMBER, work / CABINET], check=True)
        source = checked_archive(work / MEMBER)
        # Publish only a complete, verified archive. A concurrent setup may finish first.
        try:
            os.link(source, destination)
        except FileExistsError:
            checked_archive(destination)
    return destination


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, help="use a local copy of the Microsoft update")
    args = parser.parse_args()
    try:
        path = provision(DEV, args.package)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"setup-runtime: {error}", file=sys.stderr)
        return 1
    print(f"OK KB971090 x86 static runtime: {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
