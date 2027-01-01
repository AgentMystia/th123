"""Regression checks for the layout experiments using synthetic x86 snippets."""

from struct import pack
from types import SimpleNamespace

import capstone
import pytest

from experiments.round6.tu_infer import merged_ranges
from experiments.round7 import fold_bytes, gl_split

A, B = 0x401000, 0x402000
X, Y = 0x410000, 0x411000


def compare(a, b, *, targets=None):
    assert len(a) == len(b)
    data = {A: a, B: b, **(targets or {})}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    image = SimpleNamespace(md=md, base=0x400000, limit=0x500000,
                            lengths={k: len(v) for k, v in data.items()},
                            read=lambda va, size: data[va][:size])
    return fold_bytes.classify(image, A, B, len(a))


def branch(start, target, opcode=b"\xe8"):
    return opcode + pack("<i", target - start - len(opcode) - 4)


@pytest.mark.parametrize("opcode", [b"\xe8", b"\xe9", b"\x0f\x85"])
def test_relative_fields_use_body_offsets_and_decoded_width(opcode):
    # A short local jump keeps its displacement. The external branch does not.
    def body(va, target):
        return b"\xeb\x01\x90" + branch(va + 3, target, opcode) + b"\xc3"

    assert compare(body(A, X), body(B, X)) == "RELATIVE"
    assert compare(body(A, X), body(B, Y)) == "TARGET"
    assert compare(body(A, X), body(B, X)[:-1] + b"\x90") == "CODE"
    assert compare(body(A, X), body(A, X)) == "TARGET"
    assert compare(body(A, A), body(B, B)) == "IDENTICAL"


def test_short_external_branch_and_opcode_mismatch():
    target = A + 64
    left = b"\xeb" + pack("<b", target - A - 2)
    right = b"\xeb" + pack("<b", target - (A + 16) - 2)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    image = SimpleNamespace(md=md)
    assert fold_bytes.fields(image, A, left) == fold_bytes.fields(image, A + 16, right)
    assert compare(branch(A, X), branch(B, X, b"\xe9")) == "CODE"


def test_indirect_memory_references_keep_the_opcode_and_modrm():
    operand = lambda va: pack("<I", va)
    assert compare(b"\xff\x15" + operand(X), b"\xff\x15" + operand(Y)) == "TARGET"
    assert compare(b"\xff\x15" + operand(X), b"\xff\x25" + operand(Y)) == "CODE"
    assert compare(b"\x90\xe8", b"\x91\xe8") == "UNDECODED"


def test_same_target_prefix_is_insufficient_for_chain():
    prefix = bytes(32)
    a, b = branch(A, X), branch(B, Y)
    assert compare(a, b, targets={X: prefix, Y: prefix}) == "CHAIN"
    assert compare(a, b, targets={X: prefix, Y: prefix + b"x"}) == "TARGET"
    assert compare(a, b, targets={X: prefix + b"x", Y: prefix + b"y"}) == "TARGET"


def test_merged_ranges_cover_first_block_and_empty_provider_set():
    blocks = [(10, 14, ["x.obj"], 2), (19, 23, ["y.obj"], 2)]
    assert merged_ranges(8, 24, blocks, [12, 19]) == [(8, 12), (12, 19), (19, 24)]
    assert merged_ranges(8, 24, [], []) == [(8, 24)]
    assert merged_ranges(8, 8, [], []) == []


def test_gl_missing_and_changed_are_disjoint():
    group = {"missing": b"a", "changed": b"b", "shared": b"c"}
    lone = {"a.cpp": {"changed": b"d", "shared": b"x"}, "b.cpp": {"shared": b"c"}}
    _, reproduced, missing, changed = gl_split.compare_group(group, lone)
    assert missing == ["missing"]
    assert changed == ["changed"]
    assert reproduced["shared"] == ["b.cpp"]
