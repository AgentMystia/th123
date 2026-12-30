"""Check complete relocated sections against per-module hashes of a verified build."""

import hashlib
import json
from collections import defaultdict
from pathlib import Path

from compare import Definition, Entry, placed_code, providers, relocate
from project import TARGET, catalogs
from retail import ImportTable, Retail


def fingerprints(rows: list[dict], digest_key: str) -> dict[str, str]:
    """Bind each digest to its symbol, VA, full span and relocation count, including aliases."""
    if not rows:
        raise ValueError("empty record snapshot")
    groups = defaultdict(list)
    for row in rows:
        groups[row["module"]].append([
            row[k] for k in ("symbol", "kind", "address", "start", "size", "relocations", digest_key)
        ])
    return {
        module: hashlib.sha256(json.dumps(sorted(records), separators=(",", ":")).encode()).hexdigest()
        for module, records in groups.items()
    }


def export_records(report: dict, image: Retail, progress: str) -> str:
    """Called only after progress has remeasured the full build against the original."""
    if (report["target"] != TARGET or not report["summary"]["passed"]
            or sorted(report["flags"]) != catalogs()[0]
            or any(not r["matches"] or r["original_sha256"] != r["compiled_sha256"]
                   for r in report["results"])):
        raise ValueError("a passing full comparison is required to publish a snapshot")
    snapshot = {
        "target_sha256": TARGET["sha256"],
        "progress_sha256": hashlib.sha256(progress.encode("utf-8")).hexdigest(),
        "imports": {name: f"{address:08x}" for name, address in image.imports.items()},
        "modules": fingerprints(report["results"], "original_sha256"),
    }
    return json.dumps(snapshot, indent=2, sort_keys=True) + "\n"


def check_records(path: Path, entries: dict[str, Entry], index: dict[str, list[Definition]],
                  owners: dict[str, str], progress: str) -> None:
    """Replay the compiler-side checks. Never construct or report a PE comparison."""
    snapshot = json.loads(path.read_text(encoding="utf-8"))
    if (not isinstance(snapshot, dict) or snapshot.get("target_sha256") != TARGET["sha256"]
            or not isinstance(snapshot.get("imports"), dict)
            or not isinstance(snapshot.get("modules"), dict)):
        raise ValueError(f"{path}: expected a snapshot for the pinned target")
    if snapshot.get("progress_sha256") != hashlib.sha256(progress.encode("utf-8")).hexdigest():
        raise ValueError(f"{path}: progress report changed. Run make progress with the original PE")
    imports = {}
    for name, address in snapshot["imports"].items():
        if not isinstance(address, str) or len(address) != 8 or any(c not in "0123456789abcdef" for c in address):
            raise ValueError(f"{path}: invalid import slot for {name}")
        imports[name] = int(address, 16)
    slots = ImportTable(imports)
    bases = placed_code(entries, index)
    rows = []
    for entry in entries.values():
        if entry.kind == "reference":
            continue
        definitions = providers(entry, entries, index, owners)
        if not definitions:
            raise ValueError(f"{entry.symbol}: missing definition")
        digest = None
        for definition in definitions:
            data, errors = relocate(definition, entry, entries, slots, bases)
            if errors:
                raise ValueError(f"{entry.symbol}: {errors[0]}")
            if len(data) != entry.size:
                raise ValueError(f"{entry.symbol}: expected {entry.size} bytes, got {len(data)}")
            current = hashlib.sha256(data).hexdigest()
            if digest is not None and current != digest:
                raise ValueError(f"{entry.symbol}: conflicting definition in {definition.path}")
            digest = current
        rows.append({
            "module": entry.module, "symbol": entry.symbol, "kind": entry.kind,
            "address": f"{entry.address:08x}", "start": f"{entry.start:08x}", "size": entry.size,
            "relocations": len(definitions[0].section.relocations), "compiled_sha256": digest,
        })
    expected = snapshot["modules"]
    actual = fingerprints(rows, "compiled_sha256")
    changed = sorted(k for k in expected.keys() | actual.keys() if expected.get(k) != actual.get(k))
    if changed:
        raise ValueError(f"{path}: records changed in {', '.join(changed)}. Run make match with the original PE")
    print(f"Snapshot verified for {len(rows)} records in {len(actual)} modules. No original PE was read.")
