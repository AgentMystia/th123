"""Only the separately linked and tested preview may become an artifact."""

from contextlib import nullcontext
from struct import unpack_from
from types import SimpleNamespace

import pytest

import check_link
import preview
from resources import ICON_SHA256
from project import digest


def test_preview_needs_the_complete_sdk_link():
    with pytest.raises(ValueError, match="SP1 compiler and SDK"):
        check_link.verify("sp1", preview=True)
    with pytest.raises(ValueError, match="SP1 compiler and SDK"):
        check_link.verify("rtm", sdk=True, preview=True)


def test_preview_icon_is_distinct_from_retail(tmp_path):
    icon = preview.preview_icon()
    assert unpack_from("<HHHBBBBHHII", icon) == (0, 1, 1, 32, 32, 16, 0, 1, 4, 744, 22)
    assert len(icon) == 766
    assert len(set(icon[-128:])) > 1
    path = tmp_path / "preview.ico"
    path.write_bytes(icon)
    assert digest(path) != ICON_SHA256


@pytest.mark.parametrize("failure", [
    "LNK4088", "error LNK2001", "dll", "no entry", "wrong machine", "missing resources",
    "silent", "wrong message", None,
])
def test_preview_requires_a_clean_link_and_confirmed_native_run(tmp_path, monkeypatch, failure):
    exe = tmp_path / "th123.exe"
    path = tmp_path / "preview.map"
    log = tmp_path / "preview.log"
    log.write_text(failure or "")
    monkeypatch.setattr(preview, "check_entry", lambda p: None)
    header = SimpleNamespace(Machine=0x8664 if failure == "wrong machine" else 0x14c,
                             Characteristics=0x2002 if failure == "dll" else 2)
    optional = SimpleNamespace(Magic=0x10b, Subsystem=2, AddressOfEntryPoint=int(failure != "no entry"),
                               DATA_DIRECTORY=[None, None, SimpleNamespace(Size=int(failure != "missing resources"))])
    pe = SimpleNamespace(FILE_HEADER=header, OPTIONAL_HEADER=optional)
    monkeypatch.setattr(preview.pefile, "PE", lambda *args, **kwargs: nullcontext(pe))
    calls = []

    def run(program, folder, args):
        calls.append((program, args))
        output = "TH123 preview: startup checks passed\r\n" if not failure else failure
        (folder / "test.log").write_text("" if failure == "silent" else output)

    monkeypatch.setattr(preview, "run_executable", run)
    if failure:
        with pytest.raises(ValueError):
            preview.check_preview(exe, path, log)
    else:
        preview.check_preview(exe, path, log)
    expected = [(exe, ["--self-test"])] if failure in ("silent", "wrong message", None) else []
    assert calls == expected
