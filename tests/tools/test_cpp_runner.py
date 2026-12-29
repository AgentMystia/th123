"""Regression tests for the x86 test runner's handling of Wine diagnostics."""

import subprocess

import pytest

import test_cpp


@pytest.mark.parametrize("message", [
    b"Assertion failed: condition, file test.cpp, line 12\r\n",
    b"wine: Unhandled exception 0x40000015 in thread 198\n",
    b"Unhandled page fault on read access\n",
    b"Backtrace:\n",
    b"wine: test.exe, starting debugger...\n",
])
def test_debugger_exit_is_not_success(tmp_path, monkeypatch, message):
    def report_success(*args, log):
        log.write_bytes(message)

    monkeypatch.setattr(test_cpp, "run", report_success)
    with pytest.raises(ValueError, match="sample.exe"):
        test_cpp.run_executable(tmp_path / "sample.exe", tmp_path, [])


def test_diagnostics_preserve_successful_output(tmp_path, monkeypatch, capsys):
    def report_success(*args, log):
        assert "--fixture" in args
        log.write_bytes(b"error: XDG_RUNTIME_DIR is invalid\nverified\n")

    monkeypatch.setattr(test_cpp, "run", report_success)
    test_cpp.run_executable(tmp_path / "sample.exe", tmp_path, ["--fixture"])
    assert capsys.readouterr().out.endswith("verified\n")


def test_loader_error_propagates(tmp_path, monkeypatch):
    def fail(*args, log):
        raise subprocess.CalledProcessError(2, args)

    monkeypatch.setattr(test_cpp, "run", fail)
    with pytest.raises(subprocess.CalledProcessError):
        test_cpp.run_executable(tmp_path / "sample.exe", tmp_path, [])
