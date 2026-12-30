"""The public snapshot contains no PE bytes and verifies every kept definition."""

import json
from dataclasses import replace
from pathlib import Path

import pytest

from coff import CODE, COMDAT, DIR32, SELECT_ANY, Relocation, Section, Symbol
from compare import Definition, Entry, Result
from evidence import row
from project import TARGET, catalogs
from retail import ImportTable
from verified import check_records, export_records


def inputs():
    entry = Entry(0x401000, 5, "function", "run", "game")
    code = b"X" + (0x402004).to_bytes(4, "little")
    result = Result(entry, code, code, [], 1)
    report = {
        "target": TARGET, "flags": dict.fromkeys(catalogs()[0]),
        "summary": {"passed": True}, "results": [row(result)],
    }
    api = Symbol("__imp__ReadFile@20", 0, 0, False)
    fixup = Relocation(1, api, DIR32)
    section = Section(".text", CODE | COMDAT, b"X\4\0\0\0", (fixup,), SELECT_ANY)
    obj = Definition(Path("game/a.obj"), Symbol("run", 0, 1, True), section)
    return report, entry, obj


@pytest.fixture
def saved(tmp_path):
    report, entry, obj = inputs()
    path = tmp_path / "snapshot.json"
    path.write_text(export_records(report, ImportTable({"ReadFile": 0x402000}), "progress"))
    return path, entry, obj


def test_verified_digest_uses_full_relocated_bytes(saved, capsys):
    path, entry, obj = saved
    check_records(path, {"run": entry}, {"run": [obj]}, {}, "progress")
    assert "1 records" in capsys.readouterr().out
    assert set(json.loads(path.read_text())) == {
        "target_sha256", "progress_sha256", "modules", "imports",
    }
    for position in range(entry.size):
        data = bytearray(obj.section.data)
        data[position] ^= 1
        other = replace(obj, section=replace(obj.section, data=bytes(data)))
        with pytest.raises(ValueError, match="changed in game"):
            check_records(path, {"run": entry}, {"run": [other]}, {}, "progress")
        with pytest.raises(ValueError, match="conflicting"):
            check_records(path, {"run": entry}, {"run": [obj, other]}, {}, "progress")


def test_verified_snapshot_requires_passing_full_build():
    table = ImportTable({})
    report, _, _ = inputs()
    with pytest.raises(ValueError, match="passing full"):
        export_records(dict(report, flags={}), table, "progress")
    with pytest.raises(ValueError, match="passing full"):
        export_records(dict(report, summary={"passed": False}), table, "progress")
    report["results"][0]["original_sha256"] = "0" * 64
    with pytest.raises(ValueError, match="passing full"):
        export_records(report, table, "progress")


def test_verified_snapshot_binds_address_length_and_symbol(saved):
    path, entry, obj = saved
    for change in (dict(address=entry.address + 4), dict(kind="library"), dict(symbol="other"),
                   dict(module="scene"), dict(size=4)):
        changed = replace(entry, **change)
        with pytest.raises(ValueError):
            check_records(path, {changed.symbol: changed}, {changed.symbol: [obj]}, {}, "progress")
    with pytest.raises(ValueError, match="missing definition"):
        check_records(path, {"run": entry}, {}, {}, "progress")
    with pytest.raises(ValueError, match="empty record"):
        check_records(path, {}, {}, {}, "progress")


@pytest.mark.parametrize("key,value,reason", [
    ("imports", {}, "unresolved"),
    ("imports", {"ReadFile": "00402004"}, "changed in game"),
    ("imports", {"ReadFile": "bad"}, "invalid import slot"),
    ("target_sha256", "0" * 64, "pinned target"),
    ("progress_sha256", "0" * 64, "progress report changed"),
    ("modules", {"other": "0" * 64}, "changed in game, other"),
])
def test_invalid_snapshot(saved, key, value, reason):
    path, entry, obj = saved
    data = json.loads(path.read_text())
    data[key] = value
    path.write_text(json.dumps(data))
    with pytest.raises(ValueError, match=reason):
        check_records(path, {"run": entry}, {"run": [obj]}, {}, "progress")


def test_stale_progress_fails_even_when_every_object_matches(saved):
    path, entry, obj = saved
    with pytest.raises(ValueError, match="progress report changed"):
        check_records(path, {"run": entry}, {"run": [obj]}, {}, "old progress")


def test_missing_progress_digest_fails_closed(saved):
    path, entry, obj = saved
    data = json.loads(path.read_text())
    del data["progress_sha256"]
    path.write_text(json.dumps(data))
    with pytest.raises(ValueError, match="progress report changed"):
        check_records(path, {"run": entry}, {"run": [obj]}, {}, "progress")
