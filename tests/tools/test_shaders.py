"""Exercise the FX9 serializer without the SDK, a game image or a GPU."""

from struct import pack

import pytest

import build
from build_plan import plan
import shaders


def words(*values):
    return pack(f"<{len(values)}I", *values)


def sample(fill):
    # A parameter, one technique and a pass assigning a named object. The
    # program deliberately contains the same text as the reference.
    def name(value):
        text = value + b"\0"
        return words(len(text)) + text + fill * (-len(text) % 4)

    param = name(b"Tex0")
    tech = name(b"Demo")
    body = words(5, 4, 20, 0, 0) + param + tech + name(b"P0")
    program = name(b"pshaderFlash")
    return b"".join((
        words(0xfeff0901, len(body)), body,
        words(1, 1, 1, 2), words(0, 0, 0, 0),
        words(20 + len(param), 0, 1), words(20 + len(param) + len(tech), 0, 1),
        words(0x93, 0, 0, 0), words(1, 1),
        words(1, len(program)), program,
        words(0, 0, 0xffffffff, 0, 1), name(b"pshaderFlash"),
    ))


def test_alignment_depends_on_field_role_and_leaves_programs_intact():
    source = sample(b"\xcc")
    original = source.replace(b"Tex0\0\xcc\xcc\xcc", b"Tex0\0\0\xa4\0")
    original = original.replace(b"Demo\0\xcc\xcc\xcc", b"Demo\0\0\0\0")
    original = original.replace(b"P0\0\xcc", b"P0\0\0")
    original = original[:-3] + bytes.fromhex("96 d7 01")
    assert shaders.effect_data(source) == original
    assert shaders.effect_data(original) == original
    assert b"pshaderFlash\0\xcc\xcc\xcc" in original


def test_no_alignment_rule_can_hide_a_shader_change():
    source = sample(b"\0")
    changed = source.replace(b"pshaderFlash", b"pshaderOther", 1)
    assert shaders.effect_data(changed) != shaders.effect_data(source)


@pytest.mark.parametrize("data", [
    b"", b"XXXX" + sample(b"x")[4:], sample(b"x")[:-1], sample(b"x") + b"x",
    sample(b"x").replace(b"Tex0\0", b"Tex01"),
    sample(b"x").replace(words(1, 1, 1, 2), words(1, 1, 1, 2) + words(1)),
])
def test_reject_malformed_effect(data):
    with pytest.raises(ValueError):
        shaders.effect_data(data)


def test_effect_sources_bind_the_native_toolchain_and_have_unique_outputs():
    effects, = plan(["effects"], "sp1")
    sources = {src.stem: src for src in effects.regular if src.suffix == ".fx"}
    assert sources.keys() == shaders.SYMBOLS.keys()
    for name, src in sources.items():
        assert effects.object_for(src).name == name + ".obj"
        programs = set(src.with_suffix("").glob("*.psh"))
        assert programs
        assert set(build.dependencies(src)) == {
            src, shaders.COMPILER, shaders.DLL, shaders.ROOT / "tools/shaders.py", *programs,
        }


def test_generated_declaration_uses_read_only_external_linkage():
    text = shaders.array_source("g_Test", bytes([0, 0xff, 0]))
    assert text == "extern const unsigned char g_Test[3] = {\n    0x00,0xff,0x00,\n};\n"


def pixel_effect():
    # One empty named pixel shader object. Other objects must remain intact.
    body = words(15, 4, 20, 0, 0) + words(4) + b"Dot\0" + words(2)
    return b"".join((
        words(0xfeff0901, len(body)), body,
        words(1, 0, 0, 3), words(0, 28, 0, 0),
        words(2, 0), words(2, 0), words(1, 4), b"test",
    ))


def test_pixel_shader_link_uses_parameter_name_and_object_index():
    data = pixel_effect()
    expected = data[:-20] + words(2, 8) + b"abcdefgh" + words(1, 4) + b"test"
    assert shaders.effect_data(data, {"Dot": b"abcdefgh"}) == expected


@pytest.mark.parametrize("programs", [
    {}, {"Dot": b""}, {"Dot": b"xx"}, {"Other": b"1234"},
    {"Dot": b"1234", "Unused": b"5678"},
])
def test_pixel_shader_link_requires_exact_set_of_complete_programs(programs):
    with pytest.raises(ValueError):
        shaders.effect_data(pixel_effect(), programs)
