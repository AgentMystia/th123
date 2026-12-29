"""Source pins cover the exact upstream files, including their names."""

import hashlib

import pytest

from check_inputs import tree_hash


def test_source_tree_binds_directory_case_order_and_contents(tmp_path):
    directory = tmp_path / "vendor"
    with pytest.raises(ValueError, match="missing input"):
        tree_hash(directory)
    directory.mkdir()
    with pytest.raises(ValueError, match="empty input"):
        tree_hash(directory)

    source = directory / "library.c"
    source.write_bytes(b"body\n")
    (directory / "include").mkdir()
    header = directory / "include" / "api.h"
    header.write_bytes(b"header\n")
    expected = hashlib.sha256(
        b"include/api.h\0" + hashlib.sha256(b"header\n").digest()
        + b"library.c\0" + hashlib.sha256(b"body\n").digest()
    ).hexdigest()
    assert tree_hash(directory) == {"files": 2, "sha256": expected}
    source.write_bytes(b"body\r\n")
    assert tree_hash(directory)["sha256"] != expected
    source.write_bytes(b"body\n")
    header.rename(directory / "include" / "API.h")
    assert tree_hash(directory)["sha256"] != expected
