"""Compare a final linked executable against the complete pinned file."""

import argparse
import hashlib
import sys
from pathlib import Path

from project import ORIGINAL, TARGET, read_original


def first_difference(expected: bytes, actual: bytes) -> int | None:
    if expected == actual:
        return None
    for i, (left, right) in enumerate(zip(expected, actual)):
        if left != right:
            return i
    return min(len(expected), len(actual))


def describe_byte(data: bytes, index: int) -> str:
    return f"0x{data[index]:02x}" if index < len(data) else "end of file"


def check(candidate: Path) -> int:
    original = read_original()
    if candidate.samefile(ORIGINAL / TARGET["file"]):
        raise ValueError("the candidate must be a separate build output")
    compiled = candidate.read_bytes()
    offset = first_difference(original, compiled)
    digest = hashlib.sha256(compiled).hexdigest()
    print(f"{candidate}: {len(compiled)} bytes, SHA-256 {digest}")
    if offset is not None:
        print(f"FAIL first difference at file offset {offset:#x}: "
              f"expected {describe_byte(original, offset)}, "
              f"got {describe_byte(compiled, offset)} (expected length {len(original)})")
        return 1
    print(f"OK all {len(original)} bytes identical, including headers, resources and padding")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", type=Path, help="path to the rebuilt th123.exe")
    args = parser.parse_args()
    try:
        return check(args.candidate)
    except (OSError, ValueError) as error:
        print(f"check-exe: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
