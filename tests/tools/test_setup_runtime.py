"""Exercise provisioning without distributing or executing vendor binaries."""

import hashlib
import json
from pathlib import Path

import pytest

import setup_runtime as setup
from project import CONFIG, ROOT

PACKAGE = b"fixture update"
ARCHIVE = b"fixture archive"


@pytest.fixture
def staging(monkeypatch, tmp_path):
    sha = hashlib.sha256(ARCHIVE).hexdigest()
    monkeypatch.setattr(setup, "CONFIG", {"link": {"runtime": {"libcmt": {"sp1": sha}}}})
    monkeypatch.setattr(setup, "PACKAGE_SIZE", len(PACKAGE))
    monkeypatch.setattr(setup, "PACKAGE_SHA256", hashlib.sha256(PACKAGE).hexdigest())
    monkeypatch.setattr(setup, "ARCHIVE_SIZE", len(ARCHIVE))
    calls = []

    def run(args, *, check, **kwargs):
        assert check
        calls.append(args[0])
        if args[0] == "curl":
            assert setup.URL.startswith("https://download.microsoft.com/")
            assert args[-1] == setup.URL
            args[args.index("-o") + 1].write_bytes(PACKAGE)
        elif args[0] == "cabextract":
            _, _, _, work, flag, name, source = args
            assert flag == "-F"
            if name == setup.PATCH:
                assert source.read_bytes() == PACKAGE
                (work / name).write_bytes(b"MSP")
            else:
                assert name == setup.MEMBER and source.read_bytes() == b"CAB"
                supplied = tmp_path / "wrong"
                (work / name).write_bytes(supplied.read_bytes() if supplied.exists() else ARCHIVE)
        else:
            assert args[:2] == ["7z", "e"] and args[-1] == setup.CABINET
            assert args[-2].read_bytes() == b"MSP"
            (args[-2].parent / setup.CABINET).write_bytes(b"CAB")

    monkeypatch.setattr(setup.subprocess, "run", run)
    return calls


@pytest.mark.parametrize("offline", [True, False])
def test_only_the_verified_x86_archive_survives(staging, tmp_path, offline):
    package = tmp_path / "update file.exe"
    package.write_bytes(PACKAGE)
    result = setup.provision(tmp_path, package if offline else None)
    assert result == tmp_path / "tools/msvc8-sp1-kb971090/libcmt.lib"
    assert result.read_bytes() == ARCHIVE and list(result.parent.iterdir()) == [result]
    assert staging == ([] if offline else ["curl"]) + ["cabextract", "7z", "cabextract"]
    staging.clear()
    assert setup.provision(tmp_path) == result and not staging
    result.write_bytes(b"x" * len(ARCHIVE))
    with pytest.raises(ValueError, match="SHA-256"):
        setup.provision(tmp_path)
    assert not staging and result.read_bytes() != ARCHIVE


def test_wrong_package_never_reaches_an_extractor(staging, tmp_path):
    package = tmp_path / "update.exe"
    for raw in (b"", b"x" * len(PACKAGE)):
        package.write_bytes(raw)
        with pytest.raises(ValueError, match="wrong-sized|SHA-256"):
            setup.provision(tmp_path, package)
        assert not staging and not setup.archive_path(tmp_path).exists()


def test_wrong_extracted_archive_is_not_published(staging, tmp_path):
    (tmp_path / "wrong").write_bytes(b"x" * len(ARCHIVE))
    with pytest.raises(ValueError, match="SHA-256"):
        setup.provision(tmp_path)
    assert not list(setup.archive_path(tmp_path).parent.iterdir())


def test_archive_and_input_tree_pins_agree():
    path = setup.archive_path(Path("dev"))
    key = path.parent.relative_to("dev/tools").as_posix()
    digest = bytes.fromhex(CONFIG["link"]["runtime"]["libcmt"]["sp1"])
    expected = hashlib.sha256(path.name.encode("ascii") + b"\0" + digest).hexdigest()
    pins = json.loads((ROOT / "config/inputs.json").read_text(encoding="utf-8"))
    assert pins["tool_directories"][key] == {"files": 1, "sha256": expected}
