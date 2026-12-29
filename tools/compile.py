"""Compile all (or selected) modules without requiring the retail executable."""

import argparse
import subprocess
import sys

from build import compile_objects
from project import CONFIG, catalogs


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--module", action="append", help="only build this module (repeatable)")
    parser.add_argument("--compiler", choices=CONFIG["compiler"], default=CONFIG["build"]["compiler"])
    parser.add_argument("--rebuild", action="store_true", help="ignore the object cache")
    args = parser.parse_args()
    try:
        modules, _ = catalogs(args.module)
        objects = compile_objects(modules, args.compiler, args.rebuild)
        print(f"Compiled {len(objects)} objects across {len(modules)} modules ({args.compiler})")
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"compile: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
