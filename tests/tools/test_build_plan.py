"""A selective build must have exactly the object's normal inputs and order."""

from pathlib import Path

import pytest

import build
import build_plan
from build import dependencies, ltcg_flags
from project import CONFIG, ROOT
from test_cpp import select_objects, suite_options


@pytest.fixture
def sources(tmp_path, monkeypatch):
    directory = tmp_path / "src" / "game"
    directory.mkdir(parents=True)
    for name in ("setup", "replay", "scene", "mode"):
        (directory / f"{name}.cpp").touch()
    monkeypatch.setattr(build_plan, "ROOT", tmp_path)
    group = {"sources": ["scene.cpp", "mode.cpp"]}
    monkeypatch.setattr(build_plan, "CONFIG", {"ltcg": {"game": group}})
    return directory, group


def test_regular_and_ltcg_inputs_keep_their_order(sources):
    directory, _ = sources
    module, = build_plan.plan(["game"], "sp1")
    assert module.regular == (directory / "replay.cpp", directory / "setup.cpp")
    assert module.linked == (directory / "scene.cpp", directory / "mode.cpp")
    assert [obj.name for obj in module.objects()] == ["replay.obj", "setup.obj", "game_ltcg.obj"]
    assert module.output.parts[-3:] == ("build", "sp1", "game")
    assert module.select(set(module.objects())) == module


def test_conditional_local_header_becomes_a_dependency(sources):
    directory, _ = sources
    source = directory / "codec.c"
    source.write_text('#ifdef CUSTOM_CODEC\n#  include "custom.h"\n#endif\n')
    header = directory / "custom.h"
    assert dependencies(source) == [source]
    header.touch()
    assert dependencies(source) == sorted([source, header])
    header.unlink()
    assert dependencies(source) == [source]


def test_bracketed_project_header_uses_include_root(sources, monkeypatch):
    directory, _ = sources
    monkeypatch.setattr(build, "ROOT", directory.parents[1])
    source = directory / "codec.c"
    source.write_text('#include <vendor/api.h>\n#include <stdio.h>\n')
    private = directory / "vendor"
    private.mkdir()
    (private / "api.h").touch()
    public = directory.parent / "vendor"
    public.mkdir()
    header = public / "api.h"
    header.write_text('#include "../vendor/api.h"\n')
    assert dependencies(source) == sorted([source, header])


def test_c_sources_keep_private_includes_and_flat_object_names(sources):
    directory, _ = sources
    vendor = directory / "vendor"
    vendor.mkdir()
    source = vendor / "codec.c"
    header = vendor / "codec.h"
    source.write_text('#include "codec.h"\n')
    header.touch()
    group, = build_plan.plan(["game"], "sp1")
    assert group.regular[-1] == source
    assert group.object_for(source) == group.output / "codec.obj"
    assert dependencies(source) == [source, header]
    # Native output names collide even when paths, case and extensions differ.
    (directory / "Codec.cpp").touch()
    with pytest.raises(ValueError, match="duplicate object"):
        build_plan.plan(["game"], "sp1")


def test_one_ltcg_object_requires_the_whole_group(sources):
    module, = build_plan.plan(["game"], "rtm")
    selected = module.select({module.ltcg_object})
    assert selected.linked == module.linked and selected.regular == ()
    assert selected.objects() == [module.ltcg_object]
    assert selected.output.parts[-3:] == ("build", "rtm", "game")


def test_unselected_objects_do_not_enter_a_test(sources):
    directory, _ = sources
    module, = build_plan.plan(["game"], "sp1")
    selected = module.select({module.output / "setup.obj"})
    assert selected.regular == (directory / "setup.cpp",) and not selected.linked
    assert not module.select({Path("elsewhere/setup.obj")}).objects()


@pytest.mark.parametrize("members", [["replay.cpp", "replay.cpp"], ["absent.cpp"]])
def test_bad_ltcg_members_stop_even_a_narrow_build(sources, members):
    _, config = sources
    config["sources"] = members
    with pytest.raises(ValueError, match="LTCG source"):
        build_plan.plan(["game"], "sp1")


def test_ambiguous_and_missing_modules(sources):
    directory, _ = sources
    with pytest.raises(ValueError, match="repeated module"):
        build_plan.plan(["game", "game"], "sp1")
    with pytest.raises(ValueError, match="no sources"):
        build_plan.plan(["absent"], "sp1")
    (directory / "game_ltcg.cpp").touch()
    with pytest.raises(ValueError, match="duplicate object"):
        build_plan.plan(["game"], "sp1")


def test_each_x86_suite_can_resolve_its_link_inputs():
    for source in sorted((ROOT / "tests").glob("*/*_test.cpp")):
        options = suite_options(source.parent.name, source.stem)
        groups = build_plan.plan([source.parent.name, *options.get("modules", [])], "sp1")
        outputs = [obj for group in groups for obj in group.objects()]
        selected = select_objects(outputs, options)
        assert selected, source
        assert selected == [obj for group in groups for obj in group.select(set(selected)).objects()]


def test_shared_test_group_adds_each_module_once(monkeypatch):
    shared = ["battle/cards.obj", "core/math.obj", "battle/character.obj"]
    local = {"group": "player", "modules": ["core"], "include": ["extra.obj"]}
    monkeypatch.setitem(CONFIG, "tests", {"sample": local})
    monkeypatch.setitem(CONFIG, "test_groups", {"player": shared})
    for _ in range(2):
        opts = suite_options("battle", "sample")
        assert opts["modules"] == ["core"]
        assert opts["include"] == shared + ["extra.obj"]
        assert suite_options("game", "sample")["modules"] == ["core", "battle"]
    assert local["include"] == ["extra.obj"] and local["modules"] == ["core"]


@pytest.mark.parametrize("members", [None, [], ["cards.obj"], ["battle/nested/cards.obj"]])
def test_invalid_test_groups_fail_before_compilation(monkeypatch, members):
    monkeypatch.setitem(CONFIG, "tests", {"sample": {"group": "player"}})
    monkeypatch.setitem(CONFIG, "test_groups", {"player": members} if members is not None else {})
    with pytest.raises(ValueError, match="test group"):
        suite_options("battle", "sample")


def test_core_ltcg_keeps_random_entry_points():
    _, link = ltcg_flags("core")
    roots = {flag for flag in link if flag.startswith("/INCLUDE:")}
    assert {"/INCLUDE:?SeedRandom@@YAXI@Z", "/INCLUDE:?RandomU32@@YAIXZ",
            "/INCLUDE:?RandomRange@@YAII@Z"} <= roots


def test_stale_build_cannot_overwrite_last_good_object(tmp_path, monkeypatch):
    import build

    out = tmp_path / "scene.obj"
    out.write_bytes(b"old")
    staged = tmp_path / "next.obj"
    staged.write_bytes(b"next")
    stamp = out.with_suffix(".sha256")
    stamp.write_text("original")
    monkeypatch.setattr(build, "input_hash", lambda *args: "new")
    assert not build.publish(staged, out, [], "sp1", [], "stale")
    assert out.read_bytes() == b"old" and stamp.read_text() == "original"
    assert build.publish(staged, out, [], "sp1", [], "new")
    assert not staged.exists() and out.read_bytes() == b"next"
    assert build.cached(out, "new")


def test_shared_source_has_one_producer_in_either_module_order(sources):
    directory, config = sources
    shared = directory.parent / "core" / "lock.cpp"
    shared.parent.mkdir()
    shared.touch()
    other = shared.with_name("math.cpp")
    other.touch()
    config["shared_sources"] = ["core/lock.cpp"]
    game, core = build_plan.plan(["game", "core"], "sp1")
    assert game.linked == (directory / "scene.cpp", directory / "mode.cpp", shared)
    assert game.select({game.ltcg_object}).linked == game.linked
    assert shared not in game.regular
    assert core.regular == (other,) and not core.linked
    assert build_plan.plan(["core", "game"], "sp1") == [core, game]
    assert build_plan.plan(["game"], "sp1") == [game]
    standalone, = build_plan.plan(["core"], "sp1")
    assert standalone.regular == (shared, other)


@pytest.mark.parametrize("owner", ["core", "io"])
def test_source_cannot_feed_two_optimizers(sources, owner):
    directory, config = sources
    for module in ("core", "io"):
        root = directory.parent / module
        root.mkdir()
        (root / "lock.cpp").touch()
    config["shared_sources"] = ["core/lock.cpp"]
    group = {"sources": ["lock.cpp"]} if owner == "core" else {"shared_sources": ["core/lock.cpp"]}
    build_plan.CONFIG["ltcg"][owner] = group
    with pytest.raises(ValueError, match="used by both game and " + owner):
        build_plan.plan(["game", owner], "sp1")


@pytest.mark.parametrize("name", [
    "foo.cpp", "../foo.cpp", "/root/foo.cpp", "core/../foo.cpp", "game/setup.cpp",
    "core/missing.cpp", "core/test.h", "core/SCENE.cpp", "core//lock.cpp",
])
def test_shared_ltcg_sources_must_be_unambiguous(sources, name):
    directory, config = sources
    core = directory.parent / "core"
    core.mkdir()
    for file in ("lock.cpp", "SCENE.cpp", "test.h"):
        (core / file).touch()
    config["shared_sources"] = [name]
    with pytest.raises(ValueError, match="LTCG source"):
        build_plan.plan(["game"], "sp1")
