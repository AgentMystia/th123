"""The final link channel refuses incomplete or forced images."""

import json
from pathlib import Path
from struct import pack, pack_into

import pefile
import pytest

import candidate
from test_diff_exe import make_pe


def test_strict_log_rejects_forced_and_unresolved_links(tmp_path):
    log = tmp_path / "link.log"
    for text in ("", "LINK: warning LNK4089: ...\n", "LINK: warning LNK4210: ...\n"):
        log.write_text(text, encoding="cp932")
        candidate.strict_log(log)
    for text in ("LNK4088: image forced", "error LNK2001: unresolved external symbol",
                 "foo.obj : error LNK2019: unresolved external symbol \"x\""):
        log.write_text(text, encoding="cp932")
        with pytest.raises(ValueError, match="link error|LNK4088|unresolved"):
            candidate.strict_log(log)


def test_image_must_be_a_complete_win32_application(tmp_path):
    good = tmp_path / "good.exe"
    raw = bytearray(make_pe(entry=0x1000,
                            sections=((".text", 0x1000, 0x200, b"\x90" * 0x200),
                                      (".rsrc", 0x2000, 0x400, b"\xcc" * 0x200)),
                            directories=[(0, 0)] * 2 + [(0x2000, 0x10)] + [(0, 0)] * 13,
                            timestamp=candidate.TIMESTAMP))
    # The second section table entry carries the read-only resource
    # characteristics of cvtres /READONLY; the header carries the checksum.
    with pefile.PE(data=bytes(raw)) as pe:
        section = pe.sections[1]
        assert section.Name.rstrip(b"\0") == b".rsrc"
        rsrc_flags, checksum = section.get_file_offset() + 36, pe.OPTIONAL_HEADER.get_field_absolute_offset("CheckSum")
        stamp = pe.FILE_HEADER.get_field_absolute_offset("TimeDateStamp")
    pack_into("<I", raw, rsrc_flags, candidate.RSRC_CHARACTERISTICS)
    with pefile.PE(data=bytes(raw)) as pe:
        pack_into("<I", raw, checksum, pe.generate_checksum())
    good.write_bytes(bytes(raw))
    info = candidate.check_image(good)
    assert info["entry_rva"] == 0x1000 and info["image_base"] == 0x400000
    assert info["checksum"] == info["computed_checksum"] != 0
    assert info["timestamp"] == candidate.TIMESTAMP == 0x4E72D68B
    assert [s["name"] for s in info["sections"]] == [".text", ".rsrc"]
    writable = bytearray(raw)
    pack_into("<I", writable, rsrc_flags, 0xC0000040)
    unchecked = bytearray(raw)
    pack_into("<I", unchecked, checksum, 0)
    unstamped = bytearray(raw)
    pack_into("<I", unstamped, stamp, 0x6B365511)
    for name, data in [
        ("dll.exe", bytes(raw)),
        ("nores.exe", make_pe(timestamp=candidate.TIMESTAMP)),
        ("writable.exe", bytes(writable)),
        ("unchecked.exe", bytes(unchecked)),
        ("unstamped.exe", bytes(unstamped)),
    ]:
        path = tmp_path / name
        path.write_bytes(data)
        if name == "dll.exe":
            image = bytearray(data)
            image[0x56:0x58] = (0x2102).to_bytes(2, "little")  # COFF Characteristics
            path.write_bytes(image)
        with pytest.raises(ValueError, match="Win32 x86|resource|\\.rsrc|checksum|TimeDateStamp"):
            candidate.check_image(path)
    # Without a declared timestamp any TimeDateStamp is accepted.
    assert candidate.check_image(good, None)["timestamp"] == candidate.TIMESTAMP
    assert candidate.CVTRES_FLAGS[-1] == "/READONLY" and "/RELEASE" in candidate.LINK_FLAGS


def test_map_entry_and_missing_entry(tmp_path):
    path = tmp_path / "th123.map"
    path.write_text(" entry point at        0001:004373f5\n", encoding="cp932")
    assert candidate.optional_entry(path) == 0x4383F5
    path.write_text("no entry\n", encoding="cp932")
    with pytest.raises(ValueError, match="entry"):
        candidate.optional_entry(path)


def make_rsds(guid, age, path, timestamp):
    """A .rdata body holding one debug directory entry and its RSDS record."""
    record = b"RSDS" + guid + pack("<I", age) + path + b"\0"
    # .rdata starts at RVA 0x2000 / file offset 0x400; the record follows the
    # 28-byte directory and 4 bytes of alignment padding.
    directory = pack("<IIHHIIII", 0, timestamp, 0, 0, 2, len(record), 0x2038, 0x438)
    return directory + bytes(0x1C) + record


def rsds_image(body, entries=1):
    return make_pe(sections=((".text", 0x1000, 0x200, b"\x90" * 0x200),
                             (".rdata", 0x2000, 0x400, body.ljust(0x400, b"\0"))),
                   directories=[(0, 0)] * 6 + [(0x2000, 28 * entries)] + [(0, 0)] * 9)


def test_rsds_record_must_match_the_declared_release_metadata(tmp_path, monkeypatch):
    guid, path = bytes(range(16)), "c:\\works\\th123.pdb".encode("utf-8")
    monkeypatch.setattr(candidate, "RSDS_GUID", guid)
    monkeypatch.setattr(candidate, "RSDS_AGE", 6)
    monkeypatch.setattr(candidate, "RSDS_PATH", path.decode("utf-8"))
    exe = tmp_path / "rsds.exe"
    exe.write_bytes(rsds_image(make_rsds(guid, 6, path, 0)))
    info = candidate.check_rsds(exe)
    record = info["records"][0]
    assert record["guid"] == guid.hex() and record["age"] == 6 and record["type"] == 2
    assert record["path_hex"] == path.hex() and record["size"] == 24 + len(path) + 1
    for bad in (make_rsds(guid, 7, path, 0), make_rsds(bytes(16), 6, path, 0),
                make_rsds(guid, 6, b"c:\\other.pdb", 0), make_rsds(guid, 6, path, 1)):
        exe.write_bytes(rsds_image(bad))
        with pytest.raises(ValueError, match="RSDS record differs"):
            candidate.check_rsds(exe)
    exe.write_bytes(rsds_image(make_rsds(guid, 6, path, 0) * 2, entries=2))
    with pytest.raises(ValueError, match="one RSDS debug record"):
        candidate.check_rsds(exe)
    exe.write_bytes(make_pe())
    with pytest.raises(ValueError, match="debug directory"):
        candidate.check_rsds(exe)
    declared = json.loads((candidate.ROOT / "config/inputs.json").read_text(encoding="utf-8"))
    assert declared["release_metadata"]["rsds"]["guid"] == "e33e5e8a21607e4fa43534ac42a230b7"
    assert declared["release_metadata"]["rsds"]["age"] == candidate.RSDS_AGE == 6
    assert "東方非想天則" in declared["release_metadata"]["rsds"]["path"]
    assert declared["release_metadata"]["rsds"]["path"].encode("cp932")
    assert declared["release_metadata"]["timestamp"]["value"] == "0x4e72d68b"
    assert candidate.TIMESTAMP == 0x4E72D68B and candidate.FAKE_TIME_SOURCE.is_file()


def test_failed_build_never_leaves_the_previous_candidate(tmp_path, monkeypatch):
    output = tmp_path / "th123.exe"
    output.write_bytes(b"previous")
    evidence = tmp_path / "candidate"
    icon = tmp_path / "icon.ico"
    icon.write_bytes(b"icon")
    monkeypatch.setattr(candidate, "ICON_SHA256", candidate.hashlib.sha256(b"icon").hexdigest())
    monkeypatch.setattr(candidate, "verify_compiler", lambda version: None)
    # The Python-only job has no VC8 installation. Supply a pinned test file
    # so the normal converter check runs before the simulated prepare failure.
    monkeypatch.setattr(candidate, "DEV", tmp_path)
    converter = tmp_path / "tools/msvc8-rtm/bin/cvtres.exe"
    converter.parent.mkdir(parents=True)
    converter.write_bytes(b"test converter")
    monkeypatch.setattr(candidate, "CVTRES_SHA256", candidate.digest(converter))

    def fail(*args, **kwargs):
        raise ValueError("boom")

    monkeypatch.setattr(candidate, "prepare", fail)
    with pytest.raises(ValueError, match="boom"):
        candidate.build_candidate("sp1", tmp_path / "snapshot.json", icon, output, evidence)
    assert not output.exists() and not evidence.exists()
