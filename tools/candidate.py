"""Build the strict, resource-bearing application executable and publish it with evidence."""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from struct import unpack_from
from tempfile import TemporaryDirectory

import pefile

from application_inputs import prepare
from application_link import check_entry
from build import run, windows
from pdb_seed import guid_age, with_guid_age
from project import CONFIG, DEV, ROOT, TARGET, digest, verify_compiler
from resources import ICON_SHA256, build

CVTRES_SHA256 = "91b2e82a6bc7dff3cd1336caec81d515b7422c39a5ae19d5dc87673239f00430"
# The original image carries a read-only .rsrc (0x40000040) and a filled-in
# CheckSum.  cvtres only marks the resource sections read-only with /READONLY,
# and LINK only stores the checksum it computes with /RELEASE.
CVTRES_FLAGS = ("/NOLOGO", "/MACHINE:X86", "/READONLY")
LINK_FLAGS = ("/NOLOGO", "/SUBSYSTEM:WINDOWS", "/MACHINE:X86", "/INCREMENTAL:NO",
              "/OPT:REF", "/OPT:ICF", "/NODEFAULTLIB", "/RELEASE")
RSRC_CHARACTERISTICS = 0x40000040
# Release metadata observed in the original image.  The RSDS GUID and Age
# reach the image only through the PDB LINK finds before the final link; the
# path is a documented linker option.  Both are declared inputs with a source.
RELEASE = json.loads((ROOT / "config/inputs.json").read_text(encoding="utf-8"))["release_metadata"]
RSDS_GUID = bytes.fromhex(RELEASE["rsds"]["guid"])
RSDS_AGE = int(RELEASE["rsds"]["age"])
RSDS_PATH = RELEASE["rsds"]["path"]
LINK_LOCALE = ("LANG=ja_JP.UTF-8", "LC_ALL=ja_JP.UTF-8")
# LINK reads the wall clock through Wine's ntdll.  The image builds the
# LD_PRELOAD library from tools/ci/fake_time.c, which hands the declared
# TimeDateStamp to every process of the link while leaving other clocks alone.
FAKE_TIME_SOURCE = ROOT / "tools/ci/fake_time.c"
FAKE_TIME_LIBRARY = "libth123faketime.so"
TIMESTAMP = int(RELEASE["timestamp"]["value"], 0)


def read_rsds(exe: Path) -> dict:
    """Return every CodeView RSDS record of the image's debug directory."""
    raw = exe.read_bytes()
    with pefile.PE(data=raw, fast_load=True) as pe:
        directory = pe.OPTIONAL_HEADER.DATA_DIRECTORY[6]
        if not directory.Size:
            raise ValueError("expected a debug directory from /DEBUG")
        rva, size = directory.VirtualAddress, directory.Size
        if size % 28:
            raise ValueError("debug directory size is not a multiple of 28")
        offset = pe.get_offset_from_rva(rva)
        records = []
        for index in range(size // 28):
            _, stamp, _major, _minor, kind, length, data_rva, data_ptr = unpack_from(
                "<IIHHIIII", raw, offset + 28 * index)
            data = raw[data_ptr:data_ptr + length]
            record = {"type": kind, "timestamp": stamp, "size": length, "rva": data_rva,
                      "file_offset": data_ptr}
            if kind == 2 and data[:4] == b"RSDS":
                path = data[24:].split(b"\0", 1)[0]
                record.update({"guid": data[4:20].hex(), "age": int.from_bytes(data[20:24], "little"),
                               "path_hex": path.hex(), "path": path.decode("utf-8", "replace")})
            records.append(record)
        return {"rva": rva, "size": size, "timestamp": pe.FILE_HEADER.TimeDateStamp, "records": records}


def check_rsds(exe: Path) -> dict:
    """Require the declared GUID, Age and path in the only debug record."""
    info = read_rsds(exe)
    records = info["records"]
    if len(records) != 1 or records[0]["type"] != 2 or "guid" not in records[0]:
        raise ValueError(f"expected one RSDS debug record, found {records}")
    record = records[0]
    expected_path = RSDS_PATH.encode("utf-8")
    actual_path = bytes.fromhex(record["path_hex"])
    if (record["guid"] != RSDS_GUID.hex() or record["age"] != RSDS_AGE
            or actual_path != expected_path or record["timestamp"] != info["timestamp"]):
        raise ValueError(
            f"RSDS record differs from the declared release metadata: guid {record['guid']} "
            f"age {record['age']} timestamp {record['timestamp']:#x} path {record['path']!r}")
    if record["size"] != 24 + len(expected_path) + 1:
        raise ValueError(f"unexpected RSDS record size {record['size']:#x}")
    return info


def strict_log(log: Path) -> None:
    """Reject forced, unresolved or otherwise incomplete links."""
    text = log.read_text(encoding="cp932", errors="replace")
    bad = []
    if "LNK4088" in text:
        bad.append("LNK4088 (forced image)")
    if re.search(r"\berror LNK\d+:", text):
        bad.append("link error")
    if "unresolved external symbol" in text:
        bad.append("unresolved symbol")
    if bad:
        raise ValueError(f"{log}: {', '.join(sorted(set(bad)))}")


def check_image(exe: Path, timestamp: int | None = TIMESTAMP) -> dict:
    """Check the published image is a complete Win32 application with resources."""
    raw = exe.read_bytes()
    with pefile.PE(data=raw, fast_load=True) as pe:
        header, optional = pe.FILE_HEADER, pe.OPTIONAL_HEADER
        if (header.Machine != 0x14C or not header.Characteristics & 0x0002
                or header.Characteristics & 0x2000 or optional.Magic != 0x10B
                or optional.Subsystem != 2 or not optional.AddressOfEntryPoint
                or optional.ImageBase != TARGET["image_base"]):
            raise ValueError("expected a Win32 x86 application at the target image base")
        if timestamp is not None and header.TimeDateStamp != timestamp:
            raise ValueError(f"TimeDateStamp {header.TimeDateStamp:#x} is not the declared "
                             f"{timestamp:#x}; the fake time library did not reach LINK")
        directories = optional.DATA_DIRECTORY
        if not directories[2].Size or not directories[2].VirtualAddress:
            raise ValueError("expected a resource directory in the candidate")
        sections = []
        for section in pe.sections:
            name = section.Name.rstrip(b"\0").decode("ascii")
            if name == ".rsrc" and section.Characteristics != RSRC_CHARACTERISTICS:
                raise ValueError("expected a read-only .rsrc section as in the original")
            sections.append({
                "name": name,
                "rva": section.VirtualAddress,
                "virtual_size": section.Misc_VirtualSize,
                "file_offset": section.PointerToRawData,
                "file_size": section.SizeOfRawData,
                "characteristics": section.Characteristics,
            })
        computed = pe.generate_checksum()
        if optional.CheckSum != computed:
            raise ValueError("expected the /RELEASE checksum in the image header")
        return {
            "size": len(raw),
            "sha256": hashlib.sha256(raw).hexdigest(),
            "entry_rva": optional.AddressOfEntryPoint,
            "image_base": optional.ImageBase,
            "size_of_image": optional.SizeOfImage,
            "size_of_headers": optional.SizeOfHeaders,
            "section_alignment": optional.SectionAlignment,
            "file_alignment": optional.FileAlignment,
            "checksum": optional.CheckSum,
            "computed_checksum": computed,
            "timestamp": header.TimeDateStamp,
            "sections": sections,
            "directories": [
                {"rva": d.VirtualAddress, "size": d.Size} for d in directories
            ],
        }


def manifest(paths: list[tuple[str, Path]]) -> list[dict]:
    """Record every file that reaches the link, including tools and resource inputs."""
    rows = []
    for kind, path in paths:
        data = path.read_bytes()
        rows.append({
            "kind": kind,
            "path": str(path),
            "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
        })
    return rows


def link_arguments(order: Path, exe: Path, map_path: Path, pdb: Path | None,
                   files: list[Path]) -> list[str]:
    """The strict link command; /DEBUG adds the PDB and the declared RSDS path."""
    args = [
        *LINK_FLAGS,
        *(["/DEBUG", f'/PDB:"{windows(pdb)}"', f"/PDBALTPATH:{RSDS_PATH}"] if pdb else []),
        f'/ORDER:@"{windows(order)}"',
        f'/OUT:"{windows(exe)}"', f'/MAP:"{windows(map_path)}"',
        *(f'"{windows(path)}"' for path in files),
    ]
    return args


def link(linker: Path, args: list[str], response: Path, log: Path,
         timestamp: int | None = TIMESTAMP) -> None:
    """Run LINK with the Japanese ANSI code page the RSDS path is written in.

    The wall clock the link sees is the declared release timestamp.  The
    library stays inert for wineserver and for every process started without
    TH123_FAKE_TIME, so compiles and other links keep the real clock.
    """
    # Every argument is ASCII except the declared path, which is given to
    # LINK in the code page it decodes (CP932) before storing it as UTF-8.
    response.write_text("\n".join(args) + "\n", encoding="cp932")
    fake_time = () if timestamp is None else (
        f"LD_PRELOAD={FAKE_TIME_LIBRARY}", f"TH123_FAKE_TIME={timestamp:#x}")
    run(*fake_time, *LINK_LOCALE, str(DEV / "wine-qemu-loader.sh"), str(linker),
        "@" + windows(response), log=log)


def build_candidate(version: str, snapshot: Path, icon: Path, output: Path,
                    evidence: Path, *, debug: bool = True,
                    timestamp: int | None = TIMESTAMP) -> dict:
    """Link once in a fresh directory and atomically publish the result."""
    verify_compiler(version)
    icon_data = icon.read_bytes()
    if hashlib.sha256(icon_data).hexdigest() != ICON_SHA256:
        raise ValueError(f"{icon}: expected the pinned TH123 application icon")
    output.parent.mkdir(parents=True, exist_ok=True)
    # A failed run must not leave a previous executable looking like this run's result.
    output.unlink(missing_ok=True)
    linker = DEV / "tools" / f"msvc8-{version}" / "bin" / "link.exe"
    cvtres = DEV / "tools/msvc8-rtm/bin/cvtres.exe"
    if digest(cvtres) != CVTRES_SHA256:
        raise ValueError("unexpected VC8 resource converter")
    with TemporaryDirectory(dir=output.parent, prefix=".candidate-") as temporary:
        work = Path(temporary)
        try:
            inputs = prepare(version, snapshot, work)
            if inputs.sdk is None:
                raise ValueError("the candidate requires the complete SDK inputs")
            compiled, _ = build(icon_data, work)
            resource = work / "resources.obj"
            run(str(DEV / "wine-qemu-loader.sh"), str(cvtres), *CVTRES_FLAGS,
                "/OUT:" + windows(resource), windows(work / "th123.res"))
            objects = inputs.link_objects()
            archive = inputs.matcher.build(work, linker)
            files = [*inputs.sdk.objects, *objects, resource,
                     *(lib.path for lib in inputs.libraries), archive, *inputs.sdk.libraries]
            order = work / "text.order"
            inputs.layout.ordered.write_order(order)
            map_path = work / "th123.map"
            exe = work / "th123.exe"
            pdb = work / "th123.pdb" if debug else None
            seed = None
            if debug:
                # LINK keeps the GUID of the PDB it finds and raises its Age by
                # one.  A first link supplies a well-formed PDB; its GUID and
                # Age are then set to the declared values before the final link.
                seed_dir = work / "seed"
                seed_dir.mkdir()
                seed_pdb = seed_dir / "th123.pdb"
                link(linker, link_arguments(order, seed_dir / "th123.exe", seed_dir / "th123.map",
                                            seed_pdb, files),
                     seed_dir / "th123.rsp", seed_dir / "link.log", timestamp=timestamp)
                if not seed_pdb.is_file():
                    raise ValueError("the seed link did not produce a PDB")
                seed = with_guid_age(seed_pdb.read_bytes(), RSDS_GUID, RSDS_AGE - 1)
                if guid_age(seed) != (RSDS_GUID, RSDS_AGE - 1):
                    raise ValueError("the seed PDB does not carry the declared GUID and Age")
                pdb.write_bytes(seed)
            args = link_arguments(order, exe, map_path, pdb, files)
            response = work / "th123.rsp"
            log = work / "link.log"
            link(linker, args, response, log, timestamp=timestamp)
            strict_log(log)
            check_entry(map_path)
            info = check_image(exe, timestamp)
            if info["entry_rva"] != optional_entry(map_path):
                raise ValueError("candidate entry point disagrees with its MAP")
            if debug:
                info["rsds"] = check_rsds(exe)
                info["pdb_seed_sha256"] = hashlib.sha256(seed).hexdigest()
            # Everything that can be verified before publication is verified.
            record = {
                "version": version,
                "snapshot": str(snapshot),
                "snapshot_sha256": digest(snapshot),
                "project_sha256": digest(ROOT / "project.toml"),
                "inputs": manifest([
                    ("object", path) for path in objects
                ] + [
                    ("library", lib.path) for lib in inputs.libraries
                ] + [
                    ("matcher_member", path) for path in inputs.matcher.inputs
                ] + [
                    ("sdk_object", path) for path in inputs.sdk.objects
                ] + [
                    ("sdk_library", path) for path in inputs.sdk.libraries
                ] + [
                    ("matcher_archive", archive),
                    ("resource_object", resource),
                    ("resource_source", work / "th123.res"),
                    ("fake_time_source", FAKE_TIME_SOURCE),
                    ("icon", icon),
                    ("resource_script", ROOT / "resources/th123.rc"),
                    ("manifest", ROOT / "resources/application.manifest"),
                ]),
                "tools": [
                    {"name": name, "sha256": digest(DEV / "tools" / f"msvc8-{version}" / "bin" / name)}
                    for name in ("cl.exe", "c1.dll", "c1xx.dll", "c2.dll", "link.exe")
                ] + [
                    {"name": "rc.exe", "sha256": digest(DEV / "tools/msvc8-rtm/bin/rc.exe")},
                    {"name": "rcdll.dll", "sha256": digest(DEV / "tools/msvc8-rtm/bin/rcdll.dll")},
                    {"name": "cvtres.exe", "sha256": digest(cvtres)},
                ],
                "command": " ".join(args),
                "debug": debug,
                "fake_time": None if timestamp is None else {
                    "library": FAKE_TIME_LIBRARY, "source": str(FAKE_TIME_SOURCE),
                    "timestamp": f"{timestamp:#x}"},
                "release_metadata": RELEASE if (debug or timestamp is not None) else None,
                "image": info,
            }
            record["inputs"].append({"kind": "snapshot", "path": str(snapshot),
                                     "bytes": snapshot.stat().st_size,
                                     "sha256": record["snapshot_sha256"]})
            out = work / "evidence"
            out.mkdir()
            shutil.copyfile(map_path, out / "th123.map")
            shutil.copyfile(response, out / "th123.rsp")
            shutil.copyfile(order, out / "text.order")
            shutil.copyfile(log, out / "link.log")
            if debug:
                (out / "th123-seed.pdb").write_bytes(seed)
                shutil.copyfile(pdb, out / "th123.pdb")
            (out / "inputs.json").write_text(
                json.dumps(record, indent=2, sort_keys=True) + "\n", encoding="utf-8")
            (out / "SHA256SUMS").write_text(
                f"{info['sha256']}  th123.exe\n", encoding="ascii")
            # Publish only after the image and its evidence are complete.
            os.replace(exe, output)
            if evidence.exists():
                shutil.rmtree(evidence)
            os.replace(out, evidence)
            print(f"Candidate built: {output}  {info['size']} bytes  SHA256 {info['sha256']}")
            print(f"Entry RVA {info['entry_rva']:#x}, image size {info['size_of_image']:#x}")
            return info
        except Exception:
            output.unlink(missing_ok=True)
            raise


def optional_entry(map_path: Path) -> int:
    """Convert the MAP's segment:offset entry to an RVA in the first section."""
    for line in map_path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:3] == ["entry", "point", "at"] and len(fields) == 4:
            segment, offset = fields[3].split(":")
            if segment != "0001":
                raise ValueError(f"{map_path}: unexpected entry segment {segment}")
            return 0x1000 + int(offset, 16)
    raise ValueError(f"{map_path}: missing entry point")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", choices=CONFIG["compiler"],
                        default=CONFIG["build"]["compiler"])
    parser.add_argument("--snapshot", type=Path, default=ROOT / "config/verified.json")
    parser.add_argument("--icon", type=Path, default=ROOT / "build/resources/th123.ico")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--evidence", type=Path)
    parser.add_argument("--no-debug", action="store_true",
                        help="omit /DEBUG, the PDB and the RSDS record")
    parser.add_argument("--no-fake-time", action="store_true",
                        help="let LINK read the real clock instead of the declared timestamp")
    args = parser.parse_args()
    output = args.output or ROOT / "build" / args.compiler / "th123.exe"
    evidence = args.evidence or output.parent / "candidate"
    try:
        build_candidate(args.compiler, args.snapshot, args.icon, output, evidence,
                        debug=not args.no_debug, timestamp=None if args.no_fake_time else TIMESTAMP)
        return 0
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError,
            pefile.PEFormatError) as error:
        print(f"candidate: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
