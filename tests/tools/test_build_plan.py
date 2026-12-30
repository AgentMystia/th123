"""A selective build must have exactly the object's normal inputs and order."""

from pathlib import Path

import pytest

import build
import build_plan
from build import dependencies, ltcg_flags
from project import CONFIG, ROOT
from test_cpp import select_objects, suite_options, suite_plan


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
        groups = suite_plan(source.parent.name, "sp1", options)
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


@pytest.fixture
def combined(sources):
    directory, config = sources
    child = directory.parent / "input"
    child.mkdir()
    for name in ("keyboard", "pad", "poll"):
        (child / (name + ".cpp")).touch()
    config["groups_before"] = {"mode.cpp": ["input"]}
    build_plan.CONFIG["ltcg"]["input"] = {"sources": ["pad.cpp", "keyboard.cpp"]}
    return directory, child


def test_combined_group_has_one_owner_and_preserves_source_order(combined):
    game, devices = combined
    parent, child = build_plan.plan(["game", "input"], "sp1")
    assert parent.linked == (game / "scene.cpp", devices / "pad.cpp",
                             devices / "keyboard.cpp", game / "mode.cpp")
    assert child.regular == (devices / "poll.cpp",) and not child.linked
    assert build_plan.plan(["input", "game"], "sp1") == [child, parent]
    assert build_plan.plan(["game"], "sp1") == [parent]
    standalone, = build_plan.plan(["input"], "sp1")
    assert standalone.linked == parent.linked[1:3] and standalone.regular == child.regular


def test_selected_suite_can_use_the_group_without_its_parent(combined):
    modules = {"modules": ["game"], "include": ["input/input_ltcg.obj", "replay.obj"]}
    devices, game = suite_plan("input", "sp1", modules)
    assert devices.linked and not game.linked
    assert [p.name for p in game.regular] == ["replay.cpp", "setup.cpp"]
    modules["include"] = ["game_ltcg.obj", "input/input_ltcg.obj"]
    devices, game = suite_plan("input", "sp1", modules)
    assert not devices.linked and game.linked
    with pytest.raises(ValueError, match="expected one object for input/input_ltcg.obj"):
        select_objects(devices.objects() + game.objects(), modules)


@pytest.mark.parametrize("before", [
    {"scene.cpp": ["input", "input"]}, {"unknown.cpp": ["input"]},
    {"scene.cpp": ["unknown"]}, {"mode.cpp": ["game"]},
])
def test_ambiguous_or_missing_groups_are_rejected(combined, before):
    build_plan.CONFIG["ltcg"]["game"]["groups_before"] = before
    with pytest.raises(ValueError, match="LTCG"):
        build_plan.plan(["input", "game"], "sp1")


def test_combined_source_cannot_be_shared_a_second_time(combined):
    game, _ = combined
    other = game.parent / "io"
    other.mkdir()
    (other / "file.cpp").touch()
    build_plan.CONFIG["ltcg"]["io"] = {"shared_sources": ["input/keyboard.cpp"]}
    with pytest.raises(ValueError, match="used by both game and io"):
        build_plan.plan(["game", "io", "input"], "sp1")


def test_combined_input_hash_covers_child_source_and_header(combined, monkeypatch, tmp_path):
    _, child = combined
    monkeypatch.setattr(build, "DEV", tmp_path)
    (tmp_path / "msvc-in-container.sh").write_text("# synthetic compiler wrapper\n")
    keyboard = child / "keyboard.cpp"
    keyboard.write_text('#include "keys.h"\n')
    header = child / "keys.h"
    header.write_text("void Poll();\n")

    def key():
        parent, = build_plan.plan(["game"], "sp1")
        return build.input_hash(list(parent.linked), "sp1", [])

    initial = key()
    header.write_text("bool Poll();\n")
    changed = key()
    assert changed != initial
    keyboard.write_text('#include "keys.h"\nbool Poll() { return false; }\n')
    assert key() != changed


def test_group_selection_follows_the_native_provider(combined, monkeypatch):
    import project

    config = build_plan.CONFIG
    config["link"] = {"select_any": {
        "input/input_ltcg.obj": ["watch"], "input/poll.obj": ["read"],
        "game/game_ltcg.obj": ["update"],
    }}
    monkeypatch.setattr(project, "CONFIG", config)
    assert project.library_owners(["input"]) == {
        "watch": "input/input_ltcg.obj", "read": "input/poll.obj",
    }
    assert project.library_owners(["game", "input"]) == project.library_owners() == {
        "watch": "game/game_ltcg.obj", "read": "input/poll.obj", "update": "game/game_ltcg.obj",
    }


def test_link_order_tracks_selected_groups_and_preserves_unranked_order(combined, monkeypatch):
    import project

    config = build_plan.CONFIG
    config["link"] = {"select_any": {
        "input/input_ltcg.obj": ["watch"], "input/poll.obj": ["read"],
        "game/game_ltcg.obj": ["update"],
    }}
    monkeypatch.setattr(project, "CONFIG", config)
    parent = Path("game/game_ltcg.obj")
    child = Path("input/input_ltcg.obj")
    regular = Path("input/poll.obj")
    others = [Path("input/keys.obj"), Path("game/main.obj")]
    assert project.link_order([*others, regular, child]) == [child, regular, *others]
    assert project.link_order([*others, regular, parent]) == [parent, regular, *others]


def test_complete_build_assigns_each_source_once():
    from project import catalogs

    groups = build_plan.plan(catalogs()[0], "sp1")
    sources = [source for group in groups for source in (*group.regular, *group.linked)]
    assert len(sources) == len(set(sources))
    assert set(sources) == {source for group in groups
                            for source in build_plan.source_files(ROOT / "src" / group.output.name)}


@pytest.fixture
def partial_group(sources):
    game, group = sources
    groups = build_plan.CONFIG["ltcg"]
    for module, files in (("input", ["pad", "keyboard"]), ("io", ["data"])):
        folder = game.parent / module
        folder.mkdir()
        groups[module] = {"sources": [name + ".cpp" for name in files]}
        for name in files:
            (folder / (name + ".cpp")).touch()
    (game.parent / "input/read.cpp").touch()
    group["sources_before"] = {"mode.cpp": ["input/keyboard.cpp"]}
    group["groups_before"] = {"mode.cpp": ["io"]}
    return game, groups


@pytest.mark.parametrize("reverse", [True, False])
def test_transfer_precedes_group_at_same_position(partial_group, reverse):
    game, _ = partial_group
    source = game.parent
    names = ["input", "io", "game"]
    groups = build_plan.plan(names[::-1] if reverse else names, "sp1")
    modules = {g.output.name: g for g in groups}
    assert modules["game"].linked == (
        game / "scene.cpp", source / "input/keyboard.cpp", source / "io/data.cpp", game / "mode.cpp")
    assert modules["input"].linked == (source / "input/pad.cpp",)
    assert modules["input"].regular == (source / "input/read.cpp",)
    assert not modules["io"].linked
    single, = build_plan.plan(["game"], "sp1")
    assert single == modules["game"]


def test_standalone_transfer_keeps_a_separate_optimizer_cache(partial_group):
    game, _ = partial_group
    combined, _ = build_plan.plan(["input", "game"], "sp1")
    regular, full = build_plan.plan(["input"], "sp1")
    assert regular.regular == combined.regular and not regular.linked
    assert regular.output == combined.output
    assert full.linked == (game.parent / "input/pad.cpp", game.parent / "input/keyboard.cpp")
    assert not full.regular and full.ltcg_object != combined.ltcg_object
    assert full.ltcg_object.parts[-4:] == ("sp1", "standalone", "input", "input_ltcg.obj")
    options = {"modules": ["game"], "include": ["input/input_ltcg.obj"]}
    candidates = [obj for g in suite_plan("input", "sp1", options) for obj in g.objects()]
    assert select_objects(candidates, options) == [full.ltcg_object]
    options["include"].append("game/game_ltcg.obj")
    candidates = [obj for g in suite_plan("input", "sp1", options) for obj in g.objects()]
    assert select_objects(candidates, options)[0] == combined.ltcg_object


@pytest.mark.parametrize("before", [
    [], {"missing.cpp": ["input/keyboard.cpp"]}, {"mode.cpp": []},
    {"mode.cpp": "input/keyboard.cpp"}, {"mode.cpp": [None]},
    {"mode.cpp": ["input/./keyboard.cpp"]}, {"mode.cpp": ["game/scene.cpp"]},
    {"mode.cpp": ["input/bad.cpp"]}, {"mode.cpp": ["input/read.cpp"]},
    {"mode.cpp": ["input/pad.cpp", "input/keyboard.cpp"]},
    {"mode.cpp": ["input/keyboard.cpp", "input/keyboard.cpp"]},
])
def test_invalid_transfers(partial_group, before):
    _, groups = partial_group
    groups["game"]["sources_before"] = before
    with pytest.raises(ValueError):
        build_plan.plan(["input", "game"], "sp1")


@pytest.mark.parametrize("change", ["two receivers", "nested", "whole group", "shared"])
def test_conflicting_transfers(partial_group, change):
    game, groups = partial_group
    if change == "whole group":
        groups["game"]["groups_before"]["mode.cpp"].append("input")
    if change == "shared":
        groups["game"]["shared_sources"] = ["input/keyboard.cpp"]
    if change in ("two receivers", "nested"):
        other = game.parent / "other"
        other.mkdir()
        (other / "setup.cpp").touch()
        target = "input/pad.cpp" if change == "two receivers" else "game/scene.cpp"
        groups["other"] = {"sources": ["setup.cpp"], "sources_before": {"setup.cpp": [target]}}
    with pytest.raises(ValueError):
        build_plan.plan(list(groups), "sp1")


def test_missing_transfer_rejected_only_for_its_build(partial_group):
    game, _ = partial_group
    (game.parent / "input/keyboard.cpp").unlink()
    standalone, = build_plan.plan(["io"], "sp1")
    assert [p.name for p in standalone.linked] == ["data.cpp"]
    with pytest.raises(ValueError, match="missing shared LTCG source"):
        build_plan.plan(["game"], "sp1")
