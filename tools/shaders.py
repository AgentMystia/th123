"""Compile the Direct3D 9 effect sources and serialize their named fields."""

from pathlib import Path
from struct import pack, unpack_from

from project import DEV, ROOT, digest

DLL = DEV / "tools/dxsdk-apr2007/d3dx9_33.dll"
DLL_HASH = "c6b7b2ad7742dde5dd8d1a35fdc1c185e586e551ad9c74d3fb21759cd8ca4da8"
COMPILER = ROOT / "tools/compile_fx.cpp"
SYMBOLS = {
    "background_blend": "g_BackgroundEffect",
    "sprite_shader": "g_SpriteEffectSource",
    "secondary_shader": "g_SecondaryEffectSource",
}

# D3DX writes the terminating NUL but leaves the unused part of the last
# DWORD of each name unspecified. Record the nonzero layout metadata by
# field, distinguishing a declaration from a pass referring to that name.
# No shader program, constant table or state setting is serialized here.
ALIGNMENT = {
    ("parameter", "Tex0"): bytes.fromhex("00 a4 00"),
    ("reference", "pshaderEx0Mask"): bytes.fromhex("e0"),
    ("reference", "pshaderEx0"): bytes.fromhex("e0"),
    ("reference", "pshaderDPFlash"): bytes.fromhex("e0"),
    ("reference", "pshaderDP"): bytes.fromhex("00 80"),
    ("reference", "pshaderFlash"): bytes.fromhex("96 d7 01"),
    ("reference", "pshaderEx0DPLimit"): bytes.fromhex("0f 00"),
}


def pixel_shaders(source: Path) -> list[Path]:
    return sorted(source.with_suffix("").glob("*.psh"))


def effect_dependencies(source: Path) -> list[Path]:
    return sorted([source, Path(__file__), COMPILER, DLL, *pixel_shaders(source)])


def effect_data(data: bytes, programs: dict[str, bytes] | None = None) -> bytes:
    """Link named pixel shaders and serialize DWORD-aligned FX9 name fields."""
    remaining = dict(programs or {})
    def words(offset: int, count: int) -> tuple[int, ...]:
        if offset % 4 or offset + 4 * count > len(data):
            raise ValueError("truncated or unaligned effect record")
        return unpack_from(f"<{count}I", data, offset)

    signature, body_size = words(0, 2)
    if signature != 0xFEFF0901:
        raise ValueError("expected a compiled Direct3D 9 effect")
    # Parameter and technique offsets are relative to the end of this header.
    base = 8
    table = base + body_size
    parameters, techniques, _, _ = words(table, 4)
    cursor = table + 16
    fields = {}
    shaders = {}

    def name_field(offset: int, length: int, category: str) -> str:
        raw = data[offset:offset + length]
        if not raw.endswith(b"\0") or b"\0" in raw[:-1]:
            raise ValueError("invalid effect name")
        name = raw[:-1].decode("ascii")
        space = -length % 4
        alignment = ALIGNMENT.get((category, name), bytes(space))
        if len(alignment) != space:
            raise ValueError(f"incorrect name alignment for {name!r}")
        fields[offset] = (length + space, raw + alignment)
        return name

    def declaration(relative: int, category: str) -> str:
        offset = base + relative
        length, = words(offset, 1)
        if offset + 4 + length > table:
            raise ValueError("effect name extends outside the parameter data")
        return name_field(offset + 4, length, category)

    for _ in range(parameters):
        descriptor, value, _, annotations = words(cursor, 4)
        if annotations or base + descriptor + 12 > table:
            raise ValueError("unsupported effect parameter descriptor")
        kind, _, name = words(base + descriptor, 3)
        parameter = declaration(name, "parameter")
        if kind == 15:  # D3DXPT_PIXELSHADER
            if base + value + 4 > table:
                raise ValueError("invalid pixel shader value")
            number, = words(base + value, 1)
            if not number or number in shaders:
                raise ValueError("invalid pixel shader index")
            shaders[number] = parameter
        cursor += 16

    for _ in range(techniques):
        name, annotations, passes = words(cursor, 3)
        if annotations:
            raise ValueError("unsupported technique annotations")
        declaration(name, "technique")
        cursor += 12
        for _ in range(passes):
            name, annotations, states = words(cursor, 3)
            if annotations:
                raise ValueError("unsupported pass annotations")
            declaration(name, "pass")
            cursor += 12 + states * 16

    # The object table precedes the state assignments. Type 1 is
    # a named object reference. Type 0 holds a complete D3DX program.
    objects, assignments = words(cursor, 2)
    cursor += 8
    for _ in range(objects):
        number, length = words(cursor, 2)
        if number in shaders:
            name = shaders.pop(number)
            program = remaining.pop(name, None)
            if length or not program or len(program) % 4:
                raise ValueError(f"missing or invalid pixel shader {name!r}")
            fields[cursor] = (8, pack("<II", number, len(program)) + program)
        cursor += 8 + ((length + 3) & ~3)
    if remaining or shaders:
        raise ValueError("pixel shader names do not match the declared objects")
    for _ in range(assignments):
        _, _, _, _, kind, length = words(cursor, 6)
        cursor += 24
        if kind == 1:
            name_field(cursor, length, "reference")
        elif kind != 0:
            raise ValueError(f"unknown effect state assignment {kind}")
        cursor += (length + 3) & ~3
    if cursor != len(data):
        raise ValueError("incorrect effect object table length")

    parts = []
    cursor = 0
    for offset, (length, value) in sorted(fields.items()):
        if offset < cursor:
            raise ValueError("overlapping effect fields")
        parts.extend((data[cursor:offset], value))
        cursor = offset + length
    parts.append(data[cursor:])
    return b"".join(parts)


def array_source(symbol: str, data: bytes) -> str:
    """Emit an external read-only array in the temporary build directory."""
    lines = [f"extern const unsigned char {symbol}[{len(data)}] = {{"]
    for i in range(0, len(data), 16):
        lines.append("    " + "".join(f"0x{b:02x}," for b in data[i:i + 16]))
    return "\n".join([*lines, "};", ""])


def compile_effects(sources: list[Path], directory: Path, version: str) -> dict[Path, Path]:
    from build import run, windows

    if digest(DLL) != DLL_HASH:
        raise ValueError(f"unexpected D3DX9 effect compiler at {DLL}")
    exe = directory / "compile_fx.exe"
    run(str(DEV / "msvc-in-container.sh"), version, "/nologo", "/O2", "/MT", "/EHsc",
        "/Fo" + windows(directory / "compile_fx.obj"), "/Fe" + windows(exe),
        windows(COMPILER), "/link", "/INCREMENTAL:NO")
    outputs = {src: directory / (src.stem + ".fxo") for src in sources}
    stages = {src: {p: directory / (src.stem + "." + p.stem + ".pso")
                    for p in pixel_shaders(src)} for src in sources}
    pairs = [windows(path) for files in [outputs, *stages.values()]
             for pair in files.items() for path in pair]
    run("env", "WINEDLLOVERRIDES=d3dx9_33=n;mscoree,mshtml=", str(DEV / "wine-qemu-loader.sh"),
        str(exe), windows(DLL), *pairs)
    inputs = {}
    for source, output in outputs.items():
        cpp = output.with_suffix(".cpp")
        programs = {src.stem: path.read_bytes() for src, path in stages[source].items()}
        data = effect_data(output.read_bytes(), programs)
        cpp.write_text(array_source(SYMBOLS[source.stem], data), encoding="ascii")
        inputs[source] = cpp
    return inputs
