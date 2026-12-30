"""Keep VC6 isolated to Xiph C sources. No Wine or installed SDK is needed."""

import json

import pytest

import build
import codec_build
from build_plan import plan
from check_inputs import tree_hash
from project import ROOT

CODEC = ROOT / "src/codec"


def test_xiph_translation_units_and_private_headers():
    codec, = plan(["codec"], "sp1")
    assert set(codec.regular) == set(CODEC.rglob("*.c"))
    assert not codec.linked
    assert len({obj.name for obj in codec.objects()}) == len(codec.regular) == 22
    assert not any(obj.name == "lookup.obj" for obj in codec.objects())
    assert CODEC / "ogg/ogg.h" in build.dependencies(CODEC / "vorbis/vorbisfile.c")
    lsp = build.dependencies(CODEC / "vorbis/lsp.c")
    assert CODEC / "vorbis/lookup.inc" in lsp
    assert CODEC / "vorbis/lookup_data.h" in lsp


@pytest.fixture
def vc6(tmp_path, monkeypatch):
    toolchain = tmp_path / "msvc6-8168"
    binary = toolchain / "bin/CL.EXE"
    header = toolchain / "include/stdio.h"
    for path in (binary, header):
        path.parent.mkdir(parents=True)
        path.write_bytes(b"original")
    lock = tmp_path / "inputs.json"
    lock.write_text(json.dumps({"tool_directories": {
        f"msvc6-8168/{name}": tree_hash(toolchain / name) for name in ("bin", "include")
    }}))
    monkeypatch.setattr(codec_build, "TOOLCHAIN", toolchain)
    monkeypatch.setattr(codec_build, "LOCK", lock)
    return binary, header, lock


@pytest.mark.parametrize("index", [0, 1])
def test_vc6_rejects_changes_to_the_compiler_and_the_headers(vc6, index):
    codec_build.verify()
    binary, _, lock = vc6
    assert {binary, lock} <= set(codec_build.inputs())
    vc6[index].write_bytes(b"changed")
    with pytest.raises(ValueError, match="unexpected VC6 inputs"):
        codec_build.verify()


@pytest.mark.parametrize("path", ["src/codec/audio.cpp", "src/codec/vorbis/lookup.inc",
                                  "src/core/zlib/adler32.c", "src/codec/../game/test.c"])
def test_vc6_rejects_an_unrelated_input_even_in_a_batch(tmp_path, path):
    with pytest.raises(ValueError, match="only bundled codec C sources"):
        codec_build.compile_codec([CODEC / "ogg/framing.c", ROOT / path], tmp_path, [])


def test_vc6_passes_only_private_includes_and_c_sources(vc6, tmp_path, monkeypatch):
    binary, header, _ = vc6
    calls = []
    monkeypatch.setattr(build, "run", lambda *args: calls.append(args))
    sources = [CODEC / "ogg/framing.c", CODEC / "vorbis/vorbisfile.c"]
    flags = build.flags_for("codec")
    codec_build.compile_codec(sources, tmp_path, flags)
    (call,) = calls
    assert "INCLUDE=" + build.windows(header.parent) in call
    assert "WINEPATH=" + build.windows(binary.parent) in call
    assert call[call.index(str(binary)) + 1:] == (
        *flags, "/c", "/I" + build.windows(CODEC), "/Fo" + build.windows(tmp_path) + "\\",
        *map(build.windows, sources))
