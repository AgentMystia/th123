"""Build only the Xiph C sources with VC6. Keep linking and C++ on VC8."""

import json
from pathlib import Path

from check_inputs import tree_hash
from project import DEV, ROOT

VERSION = "12.00.8168"
TOOLCHAIN = DEV / "tools/msvc6-8168"
LOCK = ROOT / "config/inputs.json"


def verify() -> None:
    directories = json.loads(LOCK.read_text(encoding="utf-8"))["tool_directories"]
    for folder in ("bin", "include"):
        expected = directories[f"msvc6-8168/{folder}"]
        if tree_hash(TOOLCHAIN / folder) != expected:
            raise ValueError(f"unexpected VC6 inputs in {TOOLCHAIN / folder}")


def inputs() -> list[Path]:
    return [Path(__file__), LOCK, DEV / "wine-qemu-loader.sh",
            *(TOOLCHAIN / "bin").glob("*")]


def compile_codec(sources: list[Path], destination: Path, flags: list[str]) -> None:
    from build import run, windows

    if not sources or not all(p.suffix == ".c" and p.resolve().is_relative_to(ROOT / "src/codec")
                              for p in sources):
        raise ValueError("the VC6 toolchain accepts only bundled codec C sources")
    directory = TOOLCHAIN / "bin"
    run("env", "-u", "CL", "-u", "_CL_", "WINEPATH=" + windows(directory),
        "INCLUDE=" + windows(TOOLCHAIN / "include"), str(DEV / "wine-qemu-loader.sh"),
        str(directory / "CL.EXE"), *flags, "/c", "/I" + windows(ROOT / "src/codec"),
        "/Fo" + windows(destination) + "\\", *map(windows, sources))
