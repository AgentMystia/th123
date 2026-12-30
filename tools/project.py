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
    # Standalone checks retain every local definition. A joint build can
    # require a separate provider for an otherwise ambiguous SELECT_ANY.
    if len(modules) > 1:
        providers = CONFIG.get("link", {}).get("module_providers", {})
        modules = list(modules)
        for module in modules:
            required = providers.get(module, [])
            if not isinstance(required, list):
                raise ValueError(f"expected a list of provider modules for {module}")
            for name in required:
                if name not in available or name == module or required.count(name) != 1:
                    raise ValueError(f"invalid provider module {name!r} for {module}")
                if name not in modules:
                    modules.append(name)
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


def native_provider(path: str, combined: dict[str, str]) -> str:
    """Only the grouped object follows its parent. Regular objects keep their names."""
    module, _, obj = path.partition("/")
    if module in combined and obj == f"{module}_ltcg.obj":
        parent = combined[module]
        return f"{parent}/{parent}_ltcg.obj"
    return path


def link_order(paths: list[Path]) -> list[Path]:
    # The first requested provider wins even when several groups become one.
    active = [p.parent.name for p in paths if p.name == f"{p.parent.name}_ltcg.obj"]
    combined = group_owners(CONFIG.get("ltcg", {}), active)
    preferred = CONFIG.get("link", {}).get("select_any", {})
    rank = {}
    for i, name in enumerate(preferred):
        rank.setdefault(native_provider(name, combined), i)
    return sorted(paths, key=lambda p: rank.get(f"{p.parent.name}/{p.name}", len(preferred)))


def group_owners(groups: dict, modules: list[str]) -> dict[str, str]:
    """Find the selected optimizer for each group brought into another one."""
    result = {}
    for parent in modules:
        for children in groups.get(parent, {}).get("groups_before", {}).values():
            for child in children:
                if child not in groups or not child.isidentifier() or not groups[child].get("sources"):
                    raise ValueError(f"unknown LTCG group {child}")
                if groups[child].get("groups_before"):
                    raise ValueError(f"nested LTCG group {child} in {parent}")
                if child in result:
                    raise ValueError(f"LTCG group {child} used by both {result[child]} and {parent}")
                result[child] = parent
    return result


def library_owners(modules: list[str] | None = None) -> dict[str, str]:
    """Resolve COMDAT selection per decorated name, before identical code folding."""
    groups = CONFIG.get("ltcg", {})
    combined = group_owners(groups, list(groups) if modules is None else modules)
    owners = {}
    for path, symbols in CONFIG.get("link", {}).get("select_any", {}).items():
        # A standalone module still checks all of its own definitions if the
        # full link would select a provider outside this build.
        if modules is not None and path.partition("/")[0] not in modules:
            continue
        path = native_provider(path, combined)
        for symbol in symbols:
            if symbol in owners:
                raise ValueError(f"two library owners for {symbol}")
            owners[symbol] = path
    return owners
