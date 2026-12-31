"""Verify toolchains, bundled library sources and unpacked retail files, read only."""

import argparse
import hashlib
import json
import os
import sys
from pathlib import Path

from project import CONFIG, DEV, ORIGINAL, ROOT, read_original, verify_compiler


def file_hash(path: Path) -> str:
    # The largest data file is nearly 1 GB. Avoid bringing it all into memory.
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def tree_hash(root: Path) -> dict:
    """Bind the case-sensitive path and SHA-256 of each file, in path order."""
    if not root.is_dir():
        raise ValueError(f"missing input directory {root}")
    files = sorted(path for path in root.rglob("*") if path.is_file())
    if not files:
        raise ValueError(f"empty input directory {root}")
    tree = hashlib.sha256()
    for path in files:
        tree.update(path.relative_to(root).as_posix().encode("utf-8") + b"\0")
        tree.update(bytes.fromhex(file_hash(path)))
    return {"files": len(files), "sha256": tree.hexdigest()}


def verify_tools(lock: dict) -> None:
    for version in CONFIG["compiler"]:
        verify_compiler(version)
    tools = lock["tool_directories"]
    # CI extracts stock SDK files and SP1 libraries from the pinned archives.
    # Select the complete set together, keeping the original workspace pins strict.
    if os.environ.get("TH123_TOOLCHAIN") == "ci":
        tools = tools | lock["ci_tool_directories"]
    for relative, expected in tools.items():
        root = DEV / "tools" / relative
        actual = tree_hash(root)
        if actual != expected:
            raise ValueError(f"tool inputs changed under {root}: {actual}")
        print(f"OK {relative} ({actual['files']} files)")


def verify(*, tools_only: bool = False) -> None:
    lock = json.loads((ROOT / "config/inputs.json").read_text(encoding="utf-8"))
    verify_tools(lock)
    if tools_only:
        return
    read_original()
    for relative, expected in lock["source_directories"].items():
        actual = tree_hash(ROOT / relative)
        if actual != expected:
            raise ValueError(f"vendored inputs changed under {relative}: {actual}")
        print(f"OK {relative} ({actual['files']} files)")
    for relative, expected in lock["retail_files"].items():
        path = ORIGINAL / "full" / relative
        if path.stat().st_size != expected["size"] or file_hash(path) != expected["sha256"]:
            raise ValueError(f"retail input changed: {path}")
    print(f"OK {len(lock['retail_files'])} unpacked retail files and the analysis executable")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tools-only", action="store_true", help="check the installed toolchain only")
    args = parser.parse_args()
    try:
        verify(tools_only=args.tools_only)
    except (ValueError, OSError, KeyError) as error:
        print(f"check-inputs: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
