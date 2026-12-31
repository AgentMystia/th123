"""Compile the application resources and verify their separate PE32 section."""

import argparse
import hashlib
from pathlib import Path
from struct import Struct, pack
import subprocess
import sys
from tempfile import TemporaryDirectory

import pefile

from build import run
from project import DEV, ROOT, digest, read_original

# The private input is one 32x32, four-bit DIB. Nothing else in the directory
# (group, manifest, RVAs, headers or padding) is an input to the build.
ICON_SHA256 = "26b0f069f760b9c599e2ea48f56720ed01332736ab84e04398317c212f876073"
TOOLS = {
    "rc.exe": "81ef287d42d1c1fa292ba6d01e99d07a4c1c4513f774925e3d5a237202dad8b7",
    "rcdll.dll": "9ee1e23a11a0dba89eb553cf4571bd450376ee204b18bd277b8f56e889f0f701",
}
RESOURCE_RVA = 0x4a3000
FILE_ALIGNMENT = 4096
WIN32_HEADER = Struct("<IIHHHHIHHII")
ICON = (3, 1, 1041)
GROUP = (14, 112, 1041)
MANIFEST = (24, 1, 1033)


def icon_file(bitmap: bytes) -> bytes:
    return pack("<HHHBBBBHHII", 0, 1, 1, 32, 32, 16, 0, 1, 4, len(bitmap), 22) + bitmap


def target_icon(original: bytes) -> bytes:
    pe = pefile.PE(data=original, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_RESOURCE"]])
    directory = pe.DIRECTORY_ENTRY_RESOURCE
    for index, key in enumerate(ICON):
        entries = [entry for entry in directory.entries if entry.id == key]
        if len(entries) != 1:
            raise ValueError(f"expected one application icon at {ICON}")
        directory = entries[0].data if index == 2 else entries[0].directory
    info = directory.struct
    return icon_file(pe.get_data(info.OffsetToData, info.Size))


def records(data: bytes) -> dict[tuple[int, int, int], bytes]:
    """Read the ordinal-only Win32 .res format used by th123.rc."""
    offset = 0
    resources = {}
    while offset < len(data):
        if len(data) - offset < WIN32_HEADER.size:
            raise ValueError("truncated resource header")
        size, length, mark, kind, flag, name, _, _, lang, _, _ = WIN32_HEADER.unpack_from(data, offset)
        if length != WIN32_HEADER.size or mark != 0xffff or flag != 0xffff:
            raise ValueError(f"expected ordinal resource header at {offset:#x}")
        start = offset + length
        end = start + size
        key = kind, name, lang
        if not offset:
            if size or any(key):
                raise ValueError("missing null .res record")
        elif not size or not kind or key in resources:
            raise ValueError(f"empty or duplicate resource {key}")
        else:
            resources[key] = data[start:end]
        offset = (end + 3) & ~3
        if offset > len(data) or any(data[end:offset]):
            raise ValueError(f"truncated or invalid resource at {start:#x}")
    if set(resources) != {ICON, GROUP, MANIFEST}:
        raise ValueError("unexpected application resource IDs or languages")
    return resources


def padding(size: int) -> bytes:
    # The resource updater starts a new run at each alignment boundary.
    pattern = b"PADDINGXXPADDING"
    return (pattern * ((size + len(pattern) - 1) // len(pattern)))[:size]


def section(resources: dict[tuple[int, int, int], bytes], rva: int) -> bytes:
    """Write type, name and language directories, followed by entries and payloads."""
    if not resources or not 0 <= rva < 1 << 32:
        raise ValueError("invalid resource section")
    nodes = {}
    for key in sorted(resources):
        if len(key) != 3 or not all(0 <= i <= 0xffff for i in key):
            raise ValueError(f"invalid ordinal resource {key}")
        for depth in range(3):
            nodes.setdefault(key[:depth], set()).add(key[depth])

    directories = sorted(nodes, key=lambda key: (len(key), key))
    addresses = {}
    offset = 0
    for key in directories:
        addresses[key] = offset | 0x80000000
        offset += 16 + 8 * len(nodes[key])
    for key in sorted(resources):
        addresses[key] = offset
        offset += 16

    data = bytearray()
    for key in directories:
        children = nodes[key]
        data.extend(pack("<IIHHHH", 0, 0, 4, 0, 0, len(children)))
        for child in sorted(children):
            data.extend(pack("<II", child, addresses[key + (child,)]))
    payload = bytearray()
    for key, body in sorted(resources.items()):
        if not body or rva + offset + len(payload) + len(body) > 1 << 32:
            raise ValueError(f"invalid resource extent for {key}")
        data.extend(pack("<IIII", rva + offset + len(payload), len(body), 1252, 0))
        payload.extend(body)
        payload.extend(padding(-len(body) % 4))
    return bytes(data + payload)


def build(icon: bytes, work: Path) -> tuple[bytes, bytes]:
    tools = DEV / "tools/msvc8-rtm/bin"
    for name, expected in TOOLS.items():
        if digest(tools / name) != expected:
            raise ValueError(f"unexpected VC8 resource compiler input: {name}")
    source = ROOT / "resources"
    (work / "th123.ico").write_bytes(icon)
    (work / "th123.rc").write_bytes((source / "th123.rc").read_bytes())
    xml = (source / "application.manifest").read_text(encoding="ascii").rstrip("\n")
    manifest = xml.replace("\n", "\r\n").encode("ascii")
    (work / "application.manifest").write_bytes(manifest)
    run("env", "-C", str(work), str(DEV / "wine-qemu-loader.sh"), str(tools / "rc.exe"),
        "/x", "/c1252", "/fo", "th123.res", "th123.rc")
    compiled = (work / "th123.res").read_bytes()
    items = records(compiled)
    group = pack("<HHHBBBBHHIH", 0, 1, 1, 32, 32, 16, 0, 1, 4, len(items[ICON]), 1)
    if icon_file(items[ICON]) != icon or items[MANIFEST] != manifest or items[GROUP] != group:
        raise ValueError("unexpected icon, icon group or manifest from the resource compiler")
    return compiled, section(items, RESOURCE_RVA)


def check(original: bytes, compiled: bytes) -> None:
    pe = pefile.PE(data=original, fast_load=True)
    directory = pe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_RESOURCE"]]
    sections = [s for s in pe.sections if s.Name.rstrip(b"\0") == b".rsrc"]
    if len(sections) != 1:
        raise ValueError("expected a single .rsrc section")
    target = sections[0]
    if not (directory.VirtualAddress == target.VirtualAddress == RESOURCE_RVA
            and directory.Size == target.Misc_VirtualSize == len(compiled)
            and pe.OPTIONAL_HEADER.FileAlignment == FILE_ALIGNMENT):
        raise ValueError("incorrect .rsrc layout")
    expected = target.get_data()
    complete = compiled + padding(-len(compiled) % FILE_ALIGNMENT)
    if len(complete) != target.SizeOfRawData or len(expected) != len(complete):
        raise ValueError("incorrect .rsrc file size")
    if expected != complete:
        diff = next(i for i, (a, b) in enumerate(zip(expected, complete)) if a != b)
        raise ValueError(f".rsrc differs at +{diff:#x}: expected {expected[diff]:02x}, got {complete[diff]:02x}")
    print(f"Verified .rsrc at RVA {RESOURCE_RVA:#x}, {len(compiled)} virtual bytes, "
          f"{len(complete)} file bytes including padding")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--icon", type=Path, help="supply the standalone application icon")
    parser.add_argument("--check", action="store_true", help="compare with the original resource section")
    parser.add_argument("--extract-icon", type=Path,
                        help="write the pinned icon from the original to this whitelist input")
    args = parser.parse_args()
    out = ROOT / "build/resources"
    try:
        if args.extract_icon:
            icon = target_icon(read_original())
            if hashlib.sha256(icon).hexdigest() != ICON_SHA256:
                raise ValueError("extracted icon does not match the pinned input")
            args.extract_icon.parent.mkdir(parents=True, exist_ok=True)
            args.extract_icon.write_bytes(icon)
            print(f"Extracted {args.extract_icon} ({len(icon)} bytes, SHA-256 {ICON_SHA256})")
            return 0
        original = read_original() if args.check or not args.icon else None
        icon = args.icon.read_bytes() if args.icon else target_icon(original)
        if hashlib.sha256(icon).hexdigest() != ICON_SHA256:
            raise ValueError("expected the pinned TH123 icon")
        out.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=out) as work:
            compiled, data = build(icon, Path(work))
            if args.check:
                check(original, data)
            (out / "th123.res").write_bytes(compiled)
            (out / "th123.rsrc").write_bytes(data + padding(-len(data) % FILE_ALIGNMENT))
            print(f"Built {out / 'th123.res'} and standalone .rsrc section")
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError, pefile.PEFormatError) as error:
        print(f"resources: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
