"""Paths and immutable inputs shared by the TH123 build and comparison tools."""

import hashlib
import os
import re
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEV = Path(os.environ.get("TH123_DEV", ROOT.parent / "th123-dev"))
ORIGINAL = Path(os.environ.get("TH123_ORIGINAL", ROOT.parent / "th123-original"))
CONFIG = tomllib.loads((ROOT / "project.toml").read_text(encoding="utf-8"))
TARGET = CONFIG["target"]


def catalogs(selected: list[str] | None = None) -> tuple[list[str], list[Path]]:
    """Cross-module metadata may depend on definitions in several objects."""
    config = ROOT / "config"
    available = sorted(p.stem for p in config.glob("*.csv") if p.stem != "common")
    modules = available if selected is None else selected
    if not modules or len(set(modules)) != len(modules):
        raise ValueError("expected one or more distinct modules")
    for module in modules:
        if not re.fullmatch(r"[a-z][a-z0-9_]*", module) or module not in available:
            raise ValueError(f"unknown module {module!r}")
    paths = [config / f"{module}.csv" for module in modules]
    if (config / "common.csv").is_file():
        paths.append(config / "common.csv")
    if sorted(modules) == available:
        paths.extend(sorted((config / "metadata").glob("*.csv")))
    return modules, paths


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_original() -> bytes:
    path = ORIGINAL / TARGET["file"]
    data = path.read_bytes()
    if len(data) != TARGET["size"] or hashlib.sha256(data).hexdigest() != TARGET["sha256"]:
        raise ValueError(f"{path} is not the pinned {TARGET['version']} executable")
    return data


def verify_compiler(version: str) -> None:
    directory = DEV / "tools" / f"msvc8-{version}" / "bin"
    for name, expected in CONFIG["compiler"][version].items():
        if name != "version" and digest(directory / name) != expected:
            raise ValueError(f"{directory / name} does not match the pinned compiler")


def link_order(paths: list[Path]) -> list[Path]:
    preferred = list(CONFIG.get("link", {}).get("select_any", {}))
    rank = {name: i for i, name in enumerate(preferred)}
    return sorted(paths, key=lambda p: rank.get(f"{p.parent.name}/{p.name}", len(preferred)))


def library_owners(modules: list[str] | None = None) -> dict[str, str]:
    """Resolve COMDAT selection per decorated name, before identical code folding."""
    owners = {}
    for path, symbols in CONFIG.get("link", {}).get("select_any", {}).items():
        # A standalone module still checks all of its own definitions if the
        # full link would select a provider outside this build.
        if modules is not None and path.partition("/")[0] not in modules:
            continue
        for symbol in symbols:
            if symbol in owners:
                raise ValueError(f"two library owners for {symbol}")
            owners[symbol] = path
    return owners
