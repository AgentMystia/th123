"""Verify both diagnostic MAPs without invoking the Windows toolchain."""

from pathlib import Path
from types import SimpleNamespace

import pytest

import application_link
from check_link import read_map
from matcher_archive import MatcherArchive
from text_layout import Padding, Placement, TextLayout, TextPrefix

LIBRARY = SimpleNamespace(path=Path("/vc/libcmt.lib"), blocks={}, tables={}, jump_source=None,
                          initializers={}, function_tables={}, private_tables={},
                          shared={"_move": ["cpp/a.obj", "cpp/b.obj"]})
RUNTIME = {"_move": "libcmt:a.obj", "_sort": "libcmt:q.obj"}
OPTIONS = {"only": ["_sort"], "shared": {"_move": "libcmt:b.obj"}}
ACTUAL = {"_move": "libcmt:a.obj"}
MAP = """ diagnostic
 Preferred load address is 00400000
 0000:00000000 ___ImageBase           00400000 <linker-defined>
 0001:00000000 00000060H .text CODE
 0001:00000000 _first             00401000 f one.obj
 0001:00000010 _later             00401010 f one.obj
 0001:00000020 _WinMain@16        00401020 f win_main.obj
 0001:00000030 _WinMainCRTStartup 00401030 f libcmt:wincrt0.obj
 0001:00000040 _move              00401040 f i libcmt:b.obj
 0001:00000050 _sort              00401050 f libcmt:q.obj
 entry point at        0001:00000030
"""


def verify(monkeypatch, folder, contents, actual=ACTUAL, matcher=None, padding=(), sdk=None):
    objects = [folder / "a/one.obj", folder / "with space/two.obj"]
    temporary = []
    prefix = TextPrefix(0x401010, {"_first": Placement(0x401000, "one.obj")}, {})
    ordered = TextPrefix(0x401020, {**prefix.symbols, "_later": Placement(0x401010, "one.obj")}, {},
                         padding=padding)

    def link(*args, log):
        assert args[1].endswith("/msvc8-sp1/bin/link.exe")
        assert args[2].startswith("@Z:")
        rsp = Path(args[2][3:].replace("\\", "/"))
        lines = rsp.read_text().splitlines()
        assert "/SUBSYSTEM:WINDOWS" in lines and "/NODEFAULTLIB" in lines
        assert "/OPT:REF" in lines and "/OPT:ICF" in lines
        order = rsp.parent / "text.order"
        assert f'/ORDER:@"{application_link.windows(order)}"' in lines
        assert order.read_text() == "first\nlater\n"
        assert not any(line.startswith(("/INCLUDE", "/ENTRY", "/NOENTRY")) for line in lines)
        inputs = ([objects[0], LIBRARY.path, rsp.parent / "matcher.lib"] if matcher
                  else [*objects, LIBRARY.path])
        if sdk:
            inputs = [*sdk.objects, *inputs, *sdk.libraries]
        assert lines[-len(inputs):] == [f'"{application_link.windows(p)}"' for p in inputs]
        if matcher:
            assert not any("two.obj" in s for s in lines)
        assert log == folder / "application.log"
        (rsp.parent / "diagnostic.exe").touch()
        (rsp.parent / "application.map").write_text(contents)
        temporary.append(rsp.parent)

    monkeypatch.setattr(application_link, "run", link)
    try:
        return application_link.verify_application("sp1", folder, objects, [LIBRARY], RUNTIME,
                                                   actual, OPTIONS, read_map,
                                                   TextLayout(prefix, ordered), matcher, sdk=sdk)
    finally:
        assert all(not path.exists() for path in temporary)


def test_private_provider_depends_on_the_actual_sdk_inputs(monkeypatch, tmp_path):
    monkeypatch.setitem(OPTIONS, "without_sdk", OPTIONS["shared"])
    monkeypatch.setitem(OPTIONS, "shared", {})
    sdk = SimpleNamespace(objects=[], libraries=[], verify=lambda *args: None)
    base = MAP.replace("libcmt:b.obj", "libcmt:a.obj")
    assert verify(monkeypatch, tmp_path, MAP) == ACTUAL
    assert verify(monkeypatch, tmp_path, base, sdk=sdk) == ACTUAL
    for contents, inputs in [(base, None), (MAP, sdk)]:
        with pytest.raises(ValueError, match="expected _move from"):
            verify(monkeypatch, tmp_path, contents, sdk=inputs)


def test_with_sdk_provider_applies_only_to_sdk_link(monkeypatch, tmp_path):
    monkeypatch.setitem(OPTIONS, "with_sdk", OPTIONS["shared"])
    monkeypatch.setitem(OPTIONS, "shared", {})
    sdk = SimpleNamespace(objects=[], libraries=[], verify=lambda *args: None)
    base = MAP.replace("libcmt:b.obj", "libcmt:a.obj")
    assert verify(monkeypatch, tmp_path, base) == ACTUAL
    assert verify(monkeypatch, tmp_path, MAP, sdk=sdk) == ACTUAL
    for contents, inputs in [(MAP, None), (base, sdk)]:
        with pytest.raises(ValueError, match="expected _move from"):
            verify(monkeypatch, tmp_path, contents, sdk=inputs)


@pytest.mark.parametrize("field", ["with_sdk", "without_sdk"])
@pytest.mark.parametrize("override", [
    [], {"_missing": "libcmt:a.obj"}, {"_move": "libcmt:other.obj"},
    {"_move": "libcmt:a.obj"}, {"_sort": "libcmt:q.obj"},
])
@pytest.mark.parametrize("sdk", [True, False])
def test_sdk_selection_always_validates_all_owners(field, override, sdk):
    options = {**OPTIONS, "shared": {}, field: override}
    with pytest.raises(ValueError, match="providers|provider"):
        application_link.providers(options, [LIBRARY], RUNTIME, sdk=sdk)


@pytest.mark.parametrize("extra", [
    {"without_sdk": OPTIONS["shared"]},
    {"with_sdk": OPTIONS["shared"]},
    {"shared": {}, "with_sdk": OPTIONS["shared"], "without_sdk": OPTIONS["shared"]},
])
def test_sdk_and_ordinary_provider_lists_must_be_disjoint(extra):
    with pytest.raises(ValueError, match="separate providers"):
        application_link.providers({**OPTIONS, **extra}, [LIBRARY], RUNTIME)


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


def test_application_checks_the_ordered_prefix_before_publishing_the_map(monkeypatch, tmp_path):
    with pytest.raises(ValueError, match="position"):
        verify(monkeypatch, tmp_path, MAP.replace("00401000 f one.obj", "00401010 f one.obj"))
    assert not (tmp_path / "application.map").exists()


@pytest.mark.parametrize(("replacement", "reason"), [
    ("00401010 f two.obj", "provider for _later"),
    ("00401030 f one.obj", "position"),
])
def test_application_checks_relative_locations_before_publishing_the_map(
        monkeypatch, tmp_path, replacement, reason):
    with pytest.raises(ValueError, match=reason):
        verify(monkeypatch, tmp_path, MAP.replace("00401010 f one.obj", replacement))
    assert not (tmp_path / "application.map").exists()


def test_matcher_members_are_only_searched_after_the_runtime(monkeypatch, tmp_path):
    matcher = MatcherArchive((tmp_path / "with space/two.obj",), {"_two": "matcher:two.obj"}, {})
    monkeypatch.setattr(MatcherArchive, "build", lambda self, work, linker: work / "matcher.lib")
    contents = MAP + " 0001:00000060 _two 00401060 f matcher:two.obj\n"
    assert verify(monkeypatch, tmp_path, contents, matcher=matcher) == ACTUAL
    with pytest.raises(ValueError, match="missing matcher"):
        verify(monkeypatch, tmp_path, MAP, matcher=matcher)


def test_application_rejects_missing_padding_input_before_publishing_the_map(monkeypatch, tmp_path):
    # The mock linker writes the expected MAP but leaves the temporary PE empty.
    with pytest.raises(ValueError, match="diagnostic PE"):
        verify(monkeypatch, tmp_path, MAP, padding=(Padding(0x401018, 0x401018, 8),))
    assert not (tmp_path / "application.map").exists()


def test_sdk_members_precede_project_objects_and_a_failed_check_does_not_publish(monkeypatch, tmp_path):
    calls = []

    def inspect(image, path, log, end):
        assert image.is_file() and image.parent == path.parent
        assert path.read_text() == MAP and log == tmp_path / "application.log"
        assert end == 0x401020
        calls.append(image)
        raise ValueError("bad SDK input")

    sdk = SimpleNamespace(objects=[tmp_path / "sdk/a.obj"], libraries=[tmp_path / "sdk/b.lib"],
                          verify=inspect)
    with pytest.raises(ValueError, match="bad SDK input"):
        verify(monkeypatch, tmp_path, MAP, sdk=sdk)
    assert len(calls) == 1 and not calls[0].exists()
    assert not (tmp_path / "application.map").exists()
