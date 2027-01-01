"""Build the game with VC8 and the audio codec with its own C toolchain."""

import csv
import fcntl
import hashlib
import json
import re
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_plan import Module, plan
from project import CONFIG, DEV, ROOT, digest, verify_compiler

INCLUDE = re.compile(rb'^\s*#\s*include\s*(?:"([^"]+)"|<([^>]+)>)', re.MULTILINE)


def windows(path: Path) -> str:
    return "Z:" + str(path.absolute()).replace("/", "\\")


def dependencies(source: Path) -> list[Path]:
    if source.suffix == ".fx":
        from shaders import effect_dependencies
        return effect_dependencies(source)
    paths = set()
    include = ROOT / "src"
    if source.is_relative_to(include / "codec"):
        include /= "codec"
    queue = [source]
    while queue:
        path = queue.pop()
        if path in paths:
            continue
        paths.add(path)
        for quoted, bracketed in INCLUDE.findall(path.read_bytes()):
            relative = Path((quoted or bracketed).decode("ascii"))
            local = path.parent / relative
            header = local if quoted and local.is_file() else include / relative
            # Optional headers in inactive branches may be absent (libpng).
            # Track them as soon as they exist. CL rejects missing active includes.
            if header.is_file():
                queue.append(header.resolve())
    return sorted(paths)


def flags_for(module: str) -> list[str]:
    build = CONFIG["build"]
    return build["flags"] + build["module_flags"].get(module, [])


def compiler_source(source: Path, destination: Path) -> Path:
    """Keep Japanese text in Git as UTF-8. Feed VC8 its original code page."""
    text = source.read_text(encoding="utf-8")
    if text.isascii():
        return source
    output = destination / "cp932" / source.name
    output.parent.mkdir(exist_ok=True)
    output.write_bytes(text.encode("cp932"))
    return output


def input_hash(sources: list[Path], version: str, options: list[str]) -> str:
    # LTCG inlining can change when two translation units trade places.
    # Only the transitive dependencies below are an unordered set.
    items = [version, options, CONFIG["compiler"][version], [str(path) for path in sources]]
    inputs = {path for source in sources for path in dependencies(source)}
    inputs.add(Path(__file__))
    if all(path.is_relative_to(ROOT / "src/codec") for path in sources):
        import codec_build
        inputs.update(codec_build.inputs())
    else:
        inputs.add(DEV / "msvc-in-container.sh")
    for path in sorted(inputs):
        items.append((str(path), digest(path)))
    return hashlib.sha256(json.dumps(items).encode()).hexdigest()


def run(*args: str, log: Path | None = None) -> None:
    cmd = [DEV / "run-wine-qemu.sh", "env", "WINEDEBUG=-all", *args]
    if log is None:
        subprocess.run(cmd, check=True)
        return
    with log.open("wb") as output:
        try:
            subprocess.run(cmd, stdout=output, stderr=subprocess.STDOUT, check=True)
        except subprocess.CalledProcessError:
            print(log.read_text(errors="replace"))
            raise


def cached(obj: Path, key: str) -> bool:
    stamp = obj.with_suffix(".sha256")
    return obj.is_file() and stamp.is_file() and stamp.read_text() == f"{key} {digest(obj)}\n"


def publish(staged: Path, obj: Path, sources: list[Path], version: str,
            options: list[str], key: str) -> bool:
    """Leave the last good object untouched if a header changed during compilation."""
    if input_hash(sources, version, options) != key:
        return False
    staged.replace(obj)
    obj.with_suffix(".sha256").write_text(f"{key} {digest(obj)}\n")
    return True


def compile_vc8(sources: list[Path], output: Path, staging: Path,
                version: str, flags: list[str]) -> None:
    generated = {}
    effects = [source for source in sources if source.suffix == ".fx"]
    if effects:
        from shaders import compile_effects
        generated = compile_effects(effects, staging, version)
    inputs = [generated.get(source) or compiler_source(source, output) for source in sources]
    run(str(DEV / "msvc-in-container.sh"), version, *flags, "/c",
        "/I" + windows(ROOT / "src"), "/Fo" + windows(staging) + "\\",
        *map(windows, inputs))


def compile_regular(sources: list[Path], output: Path, version: str, rebuild: bool) -> list[Path]:
    if output.name == "codec":
        import codec_build
        codec_build.verify()
    flags = flags_for(output.name)
    objects = [output / source.with_suffix(".obj").name for source in sources]
    pending = {}
    for source, obj in zip(sources, objects):
        key = input_hash([source], version, flags)
        if rebuild or not cached(obj, key):
            pending[source] = (obj, key)
    if pending:
        with TemporaryDirectory(dir=output) as temp:
            if output.name == "codec":
                codec_build.compile_codec(list(pending), Path(temp), flags)
            else:
                compile_vc8(list(pending), output, Path(temp), version, flags)
            changed = []
            for source, (obj, key) in pending.items():
                if not publish(Path(temp) / obj.name, obj, [source], version, flags, key):
                    changed.append(source.name)
            if changed:
                raise ValueError(f"inputs changed while building {output.name}: {', '.join(changed)}")
    return objects


def ltcg_flags(module: str) -> tuple[list[str], list[str]]:
    with (ROOT / "config" / f"{module}.csv").open(encoding="utf-8", newline="") as stream:
        roots = [
            f"/INCLUDE:{r['symbol']}" for r in csv.DictReader(stream)
            if r["kind"] in ("public", "public_library", "public_reference", "public_compiler")
        ]
    flags = flags_for(module) + ["/GL", "/Z7", "/LD"]
    link = ["/LTCG", "/OPT:REF", "/INCREMENTAL:NO", *roots]
    if CONFIG["ltcg"][module].get("partial", False):
        # An incomplete module cannot produce a standalone DLL. Its intermediate
        # object retains all fixups. The comparator still requires every target.
        link.extend(["/NOENTRY", "/NODEFAULTLIB", "/FORCE:UNRESOLVED"])
    return flags, link


def compile_ltcg(sources: list[Path], output: Path, version: str, rebuild: bool) -> Path:
    """Keep the native COFF object LINK produces after whole-program optimization."""
    module = output.name
    obj = output / f"{module}_ltcg.obj"
    flags, link = ltcg_flags(module)
    key = input_hash(sources, version, flags + link)
    if rebuild or not cached(obj, key):
        inputs = [compiler_source(source, output) for source in sources]
        with TemporaryDirectory(dir=output) as temp:
            work = Path(temp)
            native = work / "native.obj"
            run(str(DEV / "msvc-in-container.sh"), version, *flags,
                "/I" + windows(ROOT / "src"), "/Fo" + windows(work) + "\\",
                "/Fe" + windows(work / "codegen.dll"), *map(windows, inputs),
                "/link", *link, "/LTCGOUT:" + windows(native), log=output / "ltcg.log")
            if not publish(native, obj, sources, version, flags + link, key):
                raise ValueError(f"inputs changed while building {obj}")
    return obj


def compile_groups(groups: list[Module], version: str, rebuild: bool) -> list[Path]:
    verify_compiler(version)
    outputs = []
    for group in groups:
        if not group.regular and not group.linked:
            continue
        destination = group.output
        destination.mkdir(parents=True, exist_ok=True)
        # A module may be requested by the comparator and several test suites at once.
        with (destination / ".build.lock").open("a") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            if group.regular:
                outputs.extend(compile_regular(list(group.regular), destination, version, rebuild))
            if group.linked:
                outputs.append(compile_ltcg(list(group.linked), destination, version, rebuild))
    return outputs


def compile_objects(modules: list[str], version: str, rebuild: bool) -> list[Path]:
    return compile_groups(plan(modules, version), version, rebuild)
