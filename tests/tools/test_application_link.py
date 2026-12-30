"""Verify both diagnostic MAPs without invoking the Windows toolchain."""

from pathlib import Path
from types import SimpleNamespace

import pytest

import application_link
from check_link import read_map

LIBRARY = SimpleNamespace(path=Path("/vc/libcmt.lib"), blocks={},
                          shared={"_move": ["cpp/a.obj", "cpp/b.obj"]})
RUNTIME = {"_move": "libcmt:a.obj", "_sort": "libcmt:q.obj"}
OPTIONS = {"only": ["_sort"], "shared": {"_move": "libcmt:b.obj"}}
ACTUAL = {"_move": "libcmt:a.obj"}
MAP = """ diagnostic
 Preferred load address is 00400000
 0000:00000000 ___ImageBase           00400000 <linker-defined>
 0001:00000010 _WinMain@16        00401010 f win_main.obj
 0001:00000030 _WinMainCRTStartup 00401030 f libcmt:wincrt0.obj
 0001:00000040 _move              00401040 f i libcmt:b.obj
 0001:00000050 _sort              00401050 f libcmt:q.obj
 entry point at        0001:00000030
"""


def verify(monkeypatch, folder, contents, actual=ACTUAL):
    objects = [folder / "a/one.obj", folder / "with space/two.obj"]
    temporary = []

    def link(*args, log):
        assert args[1].endswith("/msvc8-sp1/bin/link.exe")
        assert args[2].startswith("@Z:")
        rsp = Path(args[2][3:].replace("\\", "/"))
        lines = rsp.read_text().splitlines()
        assert "/SUBSYSTEM:WINDOWS" in lines and "/NODEFAULTLIB" in lines
        assert "/OPT:REF" in lines and "/OPT:ICF" in lines
        assert not any(line.startswith(("/INCLUDE", "/ENTRY", "/NOENTRY")) for line in lines)
        assert lines[-3:] == [f'"{application_link.windows(p)}"' for p in [*objects, LIBRARY.path]]
        assert log == folder / "application.log"
        (rsp.parent / "diagnostic.exe").touch()
        (rsp.parent / "application.map").write_text(contents)
        temporary.append(rsp.parent)

    monkeypatch.setattr(application_link, "run", link)
    try:
        return application_link.verify_application("sp1", folder, objects, [LIBRARY], RUNTIME,
                                                   actual, OPTIONS, read_map)
    finally:
        assert all(not path.exists() for path in temporary)


def test_application_does_not_replace_the_subset_check(monkeypatch, tmp_path):
    assert verify(monkeypatch, tmp_path, MAP) == ACTUAL
    assert (tmp_path / "application.map").read_text() == MAP
    with pytest.raises(ValueError, match="also present"):
        verify(monkeypatch, tmp_path, MAP, RUNTIME)


@pytest.mark.parametrize("change", [
    ("entry point at", "no entry"),
    ("point at        0001:00000030", "point at        0001:00000040"),
    ("_WinMainCRTStartup", "_other"),
    ("libcmt:wincrt0.obj", "libcmt:other.obj"),
    ("win_main.obj", "different.obj"),
    ("libcmt:b.obj", "libcmt:a.obj"),
    ("libcmt:q.obj", "libcmt:other.obj"),
    ("_sort", "_notlinked"),
    ("_sort", "_move"),
])
def test_application_rejects_bad_entry_or_wrong_runtime_member(monkeypatch, tmp_path, change):
    with pytest.raises(ValueError, match="startup path|in the application|ambiguous"):
        verify(monkeypatch, tmp_path, MAP.replace(*change))
    assert not (tmp_path / "application.map").exists()


@pytest.mark.parametrize("options", [
    {},
    {"only": "_sort", "shared": {}},
    {"only": ["_missing"], "shared": {}},
    {"only": ["_sort", "_sort"], "shared": {}},
    {"only": ["_sort", "_move"], "shared": {}},
    {"only": [], "shared": {"_sort": "libcmt:b.obj"}},
    {"only": [], "shared": {"_move": "libcmt:a.obj"}},
    {"only": [], "shared": {"_move": "libcmt:other.obj"}},
    {"only": [], "shared": {"_move": "libcpmt:b.obj"}},
])
def test_unreviewed_application_owner_is_rejected(options):
    with pytest.raises(ValueError):
        application_link.providers(options, [LIBRARY], RUNTIME)


@pytest.mark.parametrize("change", [
    ("Preferred load address is 00400000", "Preferred load address is 00300000"),
    ("0000:00000000", "0001:00000000"),
    ("___ImageBase", "__other"),
    ("00400000 <linker-defined>", "00500000 <linker-defined>"),
    ("<linker-defined>", "foreign.obj"),
    ("<linker-defined>", "<linker-defined>\n 0000:00000000 ___ImageBase 00400000 <linker-defined>"),
])
def test_application_requires_the_real_linker_base(monkeypatch, tmp_path, change):
    with pytest.raises(ValueError, match="linker-defined image base"):
        verify(monkeypatch, tmp_path, MAP.replace(*change))
    assert not (tmp_path / "application.map").exists()
