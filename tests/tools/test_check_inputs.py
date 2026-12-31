"""Source pins cover the exact upstream files, including their names."""

import hashlib
import json

import pytest

import check_inputs
from check_inputs import tree_hash
from project import ROOT


def test_source_tree_binds_directory_case_order_and_contents(tmp_path):
    directory = tmp_path / "vendor"
    with pytest.raises(ValueError, match="missing input"):
        tree_hash(directory)
    directory.mkdir()
    with pytest.raises(ValueError, match="empty input"):
        tree_hash(directory)

    source = directory / "library.c"
    source.write_bytes(b"body\n")
    (directory / "include").mkdir()
    header = directory / "include" / "api.h"
    header.write_bytes(b"header\n")
    expected = hashlib.sha256(
        b"include/api.h\0" + hashlib.sha256(b"header\n").digest()
        + b"library.c\0" + hashlib.sha256(b"body\n").digest()
    ).hexdigest()
    assert tree_hash(directory) == {"files": 2, "sha256": expected}
    source.write_bytes(b"body\r\n")
    assert tree_hash(directory)["sha256"] != expected
    source.write_bytes(b"body\n")
    header.rename(directory / "include" / "API.h")
    assert tree_hash(directory)["sha256"] != expected


def test_bundled_source_directories_match_their_pins():
    # This part of check-inputs needs neither the SDKs nor the original game.
    pins = json.loads((ROOT / "config/inputs.json").read_text(encoding="utf-8"))
    assert pins["source_directories"]
    for path, expected in pins["source_directories"].items():
        assert tree_hash(ROOT / path) == expected, path


def test_ci_toolchain_selects_one_complete_set_of_pins(tmp_path, monkeypatch):
    monkeypatch.setattr(check_inputs, "DEV", tmp_path)
    monkeypatch.setattr(check_inputs, "verify_compiler", lambda version: None)
    root = tmp_path / "tools"
    lock = {"tool_directories": {}, "ci_tool_directories": {}}
    for name in ("shared", "sdk", "libs"):
        folder = root / name
        folder.mkdir(parents=True)
        (folder / "file").write_bytes(b"original")
        lock["tool_directories"][name] = tree_hash(folder)
        if name != "shared":
            (folder / "file").write_bytes(b"ci")
            lock["ci_tool_directories"][name] = tree_hash(folder)

    monkeypatch.delenv("TH123_TOOLCHAIN", raising=False)
    with pytest.raises(ValueError, match="sdk"):
        check_inputs.verify_tools(lock)
    monkeypatch.setenv("TH123_TOOLCHAIN", "ci")
    check_inputs.verify_tools(lock)
    (root / "libs/file").write_bytes(b"original")
    with pytest.raises(ValueError, match="libs"):
        check_inputs.verify_tools(lock)
    (root / "shared/extra").touch()
    with pytest.raises(ValueError, match="shared"):
        check_inputs.verify_tools(lock)
