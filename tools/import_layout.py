"""Build the two import regions of .rdata from the pinned x86 SDK archives."""

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

from check_imports import (DESCRIPTOR, ORDINAL, SHORT_IMPORT, THUNK, WORD, Import, Tables,
                           compare_tables, libraries, read_tables, sdk_roots, short_import)
from project import ROOT, TARGET, read_original
from runtime import members


def address(value: str) -> int:
    if not isinstance(value, str) or not re.fullmatch("[0-9a-f]{8}", value):
        raise ValueError(f"invalid import layout address {value!r}")
    return int(value, 16)


def select_imports(dll: str, raw: bytes, wanted: set[str]) -> dict[str, Import]:
    """Resolve linker names even when the on-disk import is only an ordinal."""
    selected = {}
    for member, body in members(raw):
        if body[:4] != b"\0\0\xff\xff":
            continue
        owner, item = short_import(body)
        if member != dll or owner != dll:
            raise ValueError(f"unexpected import DLL in {dll}")
        name = item.name
        if name is None:
            # Winsock uses ordinal imports. Its short COFF members still name
            # the stdcall symbol, e.g. _htons@4, which identifies the IAT slot.
            symbol = body[SHORT_IMPORT.size:].split(b"\0", 1)[0].decode("ascii")
            match = re.fullmatch(r"_(\w+)@\d+", symbol, re.ASCII)
            if not match:
                raise ValueError(f"unexpected ordinal symbol {symbol} in {dll}")
            name = match[1]
        if name not in wanted:
            continue
        if name in selected or item in selected.values():
            raise ValueError(f"duplicate import {name} in {dll}")
        selected[name] = item
    if not selected:
        raise ValueError(f"empty import group for {dll}")
    return selected


def assemble(base: int, first: int, directory: int, slots: dict[str, int],
             groups: dict[str, dict[str, Import]], order: dict, *,
             dll_names_last: bool = False) -> Tables:
    """Place SDK members in descriptor, thunk and hint/name order independently."""
    if not groups or list(groups) != list(order):
        raise ValueError("unexpected DLL descriptor order")
    names = [key for group in groups.values() for key in group]
    if len(names) != len(slots) or set(names) != slots.keys():
        raise ValueError("SDK imports do not cover each reviewed slot exactly once")
    size = THUNK.size * (len(slots) + len(groups))
    if not first or first % 4 or directory % 4 or directory < first + size:
        raise ValueError("invalid import region addresses")
    lookup = directory + DESCRIPTOR.size * (len(groups) + 1)
    strings = bytearray()
    offsets = {}

    def append(text: str, hint: int | None = None) -> None:
        rva = lookup + size + len(strings)
        if not text or "\0" in text or text in offsets or rva >= ORDINAL:
            raise ValueError(f"invalid or repeated import string {text!r}")
        offsets[text] = rva
        if hint is not None:
            strings.extend(WORD.pack(hint))
        strings.extend(text.encode("ascii") + b"\0")
        if len(strings) % 2:
            strings.append(0)

    # Ordinal imports have no hint/name record. Additional records from a
    # later library search follow all the DLL names.
    for phase in ("initial", "remaining"):
        for dll, group in groups.items():
            recipe = order[dll]
            if (not isinstance(recipe, dict) or set(recipe) - {"initial", "remaining"}
                    or not isinstance(recipe.get("initial"), list)
                    or not isinstance(recipe.get("remaining", []), list)):
                raise ValueError(f"invalid name order for {dll}")
            for label in recipe.get(phase, []):
                item = group.get(label) if isinstance(label, str) else None
                if item is None or item.name is None:
                    raise ValueError(f"unexpected named import {label} from {dll}")
                append(item.name, item.value)
            if phase == "initial" and not dll_names_last:
                append(dll)
    # The diagnostic link offers short records before the descriptor members.
    if dll_names_last:
        for dll in groups:
            append(dll)

    # VC8 groups the IAT by case-sensitive DLL name. Every group has its
    # own null thunk. The unbound lookup table uses the same entries.
    thunk = bytearray()
    starts = {}
    imports = {}
    for dll in sorted(groups):
        starts[dll] = len(thunk)
        group = groups[dll]
        labels = sorted(group, key=slots.__getitem__)
        imports[dll] = tuple(group[n] for n in labels)
        for label in labels:
            if slots[label] != base + first + len(thunk):
                raise ValueError(f"unexpected IAT slot for {label}")
            item = group[label]
            if item.name is None:
                value = ORDINAL | item.value
            elif item.name in offsets:
                value = offsets[item.name]
            else:
                raise ValueError(f"missing hint/name entry for {label}")
            thunk.extend(THUNK.pack(value))
        thunk.extend(THUNK.pack(0))

    records = bytearray()
    for dll in groups:
        records.extend(DESCRIPTOR.pack(lookup + starts[dll], 0, 0, offsets[dll], first + starts[dll]))
    records.extend(bytes(DESCRIPTOR.size))
    # The target uses 4 KiB file and section alignment, so .rdata's file
    # offset equals its RVA. The intervening C++ data is a separate region.
    return Tables(base, first, first, directory, bytes(thunk), bytes(records), bytes(thunk),
                  bytes(strings), {dll: imports[dll] for dll in groups})


def rebuild(config: dict, layout: dict, snapshot: dict, roots: dict[str, Path]) -> Tables:
    if any(plan.get("target_sha256") != TARGET["sha256"] for plan in (layout, snapshot)):
        raise ValueError("expected import records for the pinned target")
    slots = {label: address(value) for label, value in snapshot["imports"].items()}
    wanted = set(slots)
    groups = {dll: select_imports(dll, raw, wanted) for dll, _, _, raw in libraries(config, roots)}
    tables = assemble(TARGET["image_base"], address(layout["iat_rva"]), address(layout["directory_rva"]),
                      slots, groups, layout["name_order"])
    for field in ("iat", "descriptors", "lookup", "names"):
        if hashlib.sha256(getattr(tables, field)).hexdigest() != layout["sha256"][field]:
            raise ValueError(f"SDK import layout mismatch in {field}")
    return tables


def check(snapshot_only: bool) -> None:
    def manifest(name: str) -> dict:
        return json.loads((ROOT / "config" / (name + ".json")).read_text(encoding="utf-8"))

    tables = rebuild(manifest("imports"), manifest("import_layout"), manifest("verified"), sdk_roots())
    if not snapshot_only and not compare_tables(read_tables(read_original()), tables):
        raise ValueError("rebuilt SDK import regions differ from the original PE")
    source = "snapshot" if snapshot_only else "original and snapshot"
    total = sum(len(t) for t in tables.imports.values())
    size = len(tables.iat) + len(tables.descriptors) + len(tables.lookup) + len(tables.names)
    print(f"SDK import layout verified against {source}: {len(tables.imports)} DLLs, "
          f"{total} imports, {size} bytes")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--snapshot", action="store_true", help="verify without reading the original EXE")
    args = parser.parse_args()
    try:
        check(args.snapshot)
    except (OSError, KeyError, TypeError, ValueError) as error:
        print(f"import-layout: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
