"""Reject stale, partial or altered comparison results before publishing progress."""

import copy
import hashlib
import json
from pathlib import Path
from types import SimpleNamespace

import pytest

import build
import build_plan
import evidence
import progress
import project
from compare import Entry, Result


def test_catalogs_include_metadata_only_with_the_whole_program(tmp_path, monkeypatch):
    monkeypatch.setattr(project, "ROOT", tmp_path)
    config = tmp_path / "config"
    (config / "metadata").mkdir(parents=True)
    for name in ("game", "core", "common", "metadata/types"):
        (config / (name + ".csv")).touch()
    assert project.catalogs() == (["core", "game"], [
        config / "core.csv", config / "game.csv", config / "common.csv",
        config / "metadata/types.csv"])
    assert project.catalogs(["game"])[1] == [config / "game.csv", config / "common.csv"]
    assert project.catalogs(["game", "core"])[1][-1] == config / "metadata/types.csv"
    for names in ([], ["missing"], ["core", "core"], ["../game"], ["common"]):
        with pytest.raises(ValueError):
            project.catalogs(names)


def test_joint_catalogs_include_the_selected_provider_once(tmp_path, monkeypatch):
    monkeypatch.setattr(project, "ROOT", tmp_path)
    config = tmp_path / "config"
    config.mkdir()
    for name in ("game", "sound", "handles", "menu"):
        (config / (name + ".csv")).touch()
    providers = {"game": ["handles"]}
    monkeypatch.setattr(project, "CONFIG", {"link": {"module_providers": providers}})
    selected = ["game", "sound"]
    modules, paths = project.catalogs(selected)
    assert selected == ["game", "sound"]
    assert modules == ["game", "sound", "handles"]
    assert paths == [config / (name + ".csv") for name in modules]
    assert project.catalogs(["game"])[0] == ["game"]
    assert project.catalogs(["menu", "sound"])[0] == ["menu", "sound"]
    explicit = ["handles", "game", "sound"]
    assert project.catalogs(explicit)[0] == explicit
    assert project.catalogs()[0] == ["game", "handles", "menu", "sound"]
    for names in (["game", "missing"], ["game", "handles", "handles"]):
        with pytest.raises(ValueError):
            project.catalogs(names)
    for invalid in ("handles", ["missing"], ["game"], ["handles", "handles"]):
        providers["game"] = invalid
        with pytest.raises(ValueError, match="provider module"):
            project.catalogs(selected)


@pytest.fixture
def sample(tmp_path, monkeypatch):
    monkeypatch.setattr(build, "DEV", tmp_path)
    (tmp_path / "msvc-in-container.sh").write_text("# synthetic compiler wrapper\n")
    compiler = project.CONFIG["build"]["compiler"]
    source = tmp_path / "src" / "sample" / "scene.cpp"
    source.parent.mkdir(parents=True)
    source.write_text('#include "scene.h"\n')
    header = source.with_suffix(".h")
    header.write_text("int Value();\n")
    obj = tmp_path / "build" / compiler / "sample" / "scene.obj"
    obj.parent.mkdir(parents=True)
    obj.write_bytes(b"synthetic object")
    catalog = tmp_path / "config" / "sample.csv"
    catalog.parent.mkdir()
    catalog.write_text("test")
    config_file = Path(project.ROOT / "project.toml").read_bytes()
    (tmp_path / "project.toml").write_bytes(config_file)
    for module in (project, evidence, build_plan):
        monkeypatch.setattr(module, "ROOT", tmp_path)
    key = evidence.input_hash([source], compiler, evidence.flags_for("sample"))
    obj.with_suffix(".sha256").write_text(f"{key} {project.digest(obj)}\n")

    entry = Entry(0x401000, 3, "function", "sample", "sample")
    alias = Entry(0x401000, 3, "function", "also_sample", "sample")
    ref = Entry(0x401100, 0, "reference", "external", "sample")
    contents = b"xyz"
    results = [Result(e, contents, contents, [], 2, ("sample/scene.obj",)) for e in (entry, alias)]
    monkeypatch.setattr(evidence, "index_objects", lambda paths: {})
    monkeypatch.setattr(evidence, "read_entries", lambda *args: {
        "sample": entry, "also_sample": alias, "external": ref})
    monkeypatch.setattr(evidence, "compare", lambda *args: results)
    monkeypatch.setattr(progress, "verify_compiler", lambda v: None)
    monkeypatch.setattr(progress, "read_original", lambda: b"")
    text = SimpleNamespace(Name=b".text\0\0\0", IMAGE_SCN_CNT_CODE=True, VirtualAddress=0x1000,
                           Misc_VirtualSize=24, SizeOfRawData=512)
    image = SimpleNamespace(base=0x400000, sections=[text])
    monkeypatch.setattr(progress, "Retail", lambda data: image)
    _, report = evidence.measure(None, None, compiler, [obj])
    return SimpleNamespace(report=report, obj=obj, source=source, header=header,
                           catalog=catalog, results=results, compiler=compiler)


def test_progress_reproduces_every_symbol_and_counts_alias_once(sample):
    report = json.loads(json.dumps(sample.report))
    assert report["summary"]["matched_functions"] == 1
    assert report["summary"]["relocations"] == 2
    assert report["objects"]["sample/scene.obj"]["sha256"] == project.digest(sample.obj)
    assert report["link_order"] == ["sample/scene.obj"]
    assert report["catalogs"] == {"config/sample.csv": project.digest(sample.catalog)}
    for row in report["results"]:
        assert row["compiled_sha256"] == row["original_sha256"] == hashlib.sha256(b"xyz").hexdigest()
    snapshot = progress.render(report)
    assert "| **1** | **3** |" in snapshot
    assert "**12.50%**（3 / 24 字节）" in snapshot


def test_text_coverage_counts_code_prefixes_once_and_leaves_gaps(sample):
    # The first two entries cover one folded game function, followed by a
    # gap, a runtime block with two entries and a handler with a cleanup.
    data = [
        ("function", 0, 0, 3), ("function", 0, 0, 3),
        ("library_block", 4, 6, 5), ("library_block", 4, 8, 5),
        ("eh_code", 9, 10, 2), ("compiler", 11, 11, 3), ("library", 22, 22, 2),
        ("eh_data", 24, 24, 8), ("literal", 32, 32, 4),
    ]
    rows = [{"kind": kind, "start": f"{0x401000 + start:08x}", "size": size,
             "address": f"{0x401000 + entry:08x}", "matches": True}
            for kind, start, entry, size in data]
    image = progress.Retail(b"")
    assert progress.text_coverage(image, list(reversed(rows))) == (24, 15)
    rows[-3]["matches"] = False
    assert progress.text_coverage(image, rows) == (24, 13)
    with pytest.raises(ValueError, match="overlapping"):
        progress.text_coverage(image, rows + [dict(rows[0], size=4)])
    with pytest.raises(ValueError, match="outside .text"):
        progress.text_coverage(image, rows + [dict(rows[0], start="00401017")])


def test_progress_separates_game_coverage_from_all_code(sample):
    for entry in [Entry(0x401004, 2, "library", "helper", "sample"),
                  Entry(0x401020, 2, "literal", "table", "sample")]:
        sample.results.append(Result(entry, b"ab", b"ab", [], 0, ("sample/scene.obj",)))
    _, report = evidence.measure(None, None, sample.compiler, [sample.obj])
    rendered = progress.render(report)
    assert "**12.50%**（3 / 24 字节）" in rendered
    assert "**20.83%**（5 / 24 字节）" in rendered
    assert "还有 19 字节" in rendered


def test_coverage_rejects_ambiguous_code_or_out_of_bounds_ranges(sample):
    image = progress.Retail(b"")
    code = image.sections[0]
    image.sections.append(code)
    with pytest.raises(ValueError, match="single nonempty"):
        progress.render(sample.report)
    image.sections.pop()
    code.Misc_VirtualSize = 2
    with pytest.raises(ValueError, match="outside .text"):
        progress.render(sample.report)


@pytest.mark.parametrize("change", ["header", "object", "new_source", "catalog"])
def test_edit_after_a_successful_build_rejects_the_old_report(sample, change):
    if change == "header":
        sample.header.write_text("long Value();\n")
    if change == "object":
        sample.obj.write_bytes(b"changed")
    if change == "new_source":
        sample.source.with_name("other.cpp").touch()
    if change == "catalog":
        sample.catalog.write_text("different")
    with pytest.raises(ValueError, match="stale|differs"):
        progress.render(sample.report)


def test_catalog_change_during_comparison_is_reported(sample, monkeypatch):
    def change_during_compare(*args):
        sample.catalog.write_text("additional entries")
        return sample.results

    monkeypatch.setattr(evidence, "compare", change_during_compare)
    with pytest.raises(ValueError, match="changed during comparison"):
        evidence.measure(None, None, sample.compiler)


def test_build_and_comparison_must_use_the_same_object_list(sample):
    with pytest.raises(ValueError, match="source list"):
        evidence.measure(None, None, sample.compiler, [])


@pytest.mark.parametrize("field", [
    "flags", "ltcg", "catalogs", "objects", "link_order", "summary", "results", "references",
])
def test_valid_summary_cannot_conceal_an_edited_report(sample, field):
    report = copy.deepcopy(sample.report)
    if field == "summary":
        report["summary"]["relocations"] += 1
    elif field == "results":
        # Removing a folded name would leave byte totals unchanged.
        report["results"].pop()
    else:
        report[field] = {"unexpected": 1}
    with pytest.raises(ValueError, match="full comparison|differs"):
        progress.render(report)


def test_progress_rechecks_the_actual_body(sample):
    sample.results[1].compiled = b"xy!"
    with pytest.raises(ValueError, match="differs"):
        progress.render(sample.report)


def test_snapshot_write_is_atomic_on_failure(tmp_path, monkeypatch):
    path = tmp_path / "docs" / "progress.md"
    evidence.write_atomic(path, "first")

    def fail(*args):
        raise OSError("cannot publish")

    monkeypatch.setattr(Path, "replace", fail)
    with pytest.raises(OSError, match="cannot publish"):
        evidence.write_atomic(path, "next")
    assert path.read_text() == "first"
    assert list(path.parent.iterdir()) == [path]


def test_only_link_groups_in_the_current_comparison_can_invalidate_it(sample):
    config = sample.catalog.parents[1] / "project.toml"
    with config.open("a") as stream:
        stream.write('\n[ltcg.other]\nsources = ["elsewhere.cpp"]\n')
    evidence.verify_configuration(["sample"])
    with config.open("a") as stream:
        stream.write('\n[ltcg.sample]\nsources = ["scene.cpp"]\n')
    with pytest.raises(ValueError, match="sample ltcg settings"):
        evidence.verify_configuration(["sample"])


def test_reordering_ltcg_sources_invalidates_the_object_and_evidence(sample):
    # CL gets an ordered list even if both translation units include the same
    # header. LINK's inlining decisions depend on this order.
    other = sample.source.with_name("other.cpp")
    other.write_bytes(sample.source.read_bytes())
    inputs = [sample.source, other]
    flags = ["/GL", "/LTCG"]
    obj = sample.obj.with_name("sample_ltcg.obj")
    obj.write_bytes(b"first order")
    key = build.input_hash(inputs, sample.compiler, flags)
    obj.with_suffix(".sha256").write_text(f"{key} {project.digest(obj)}\n")
    record = evidence.object_record(obj, inputs, sample.compiler, flags)
    assert record["inputs"] == ["src/sample/scene.cpp", "src/sample/other.cpp"]

    reversed_inputs = inputs[::-1]
    assert not build.cached(obj, build.input_hash(reversed_inputs, sample.compiler, flags))
    with pytest.raises(ValueError, match="stale sample_ltcg.obj"):
        evidence.object_record(obj, reversed_inputs, sample.compiler, flags)
