"""The README should display the same numbers as the published comparison."""

import hashlib
import json
import shutil
from xml.etree import ElementTree

import pytest

from progress_chart import THEMES, fields, generate
from project import ROOT

REPORT = """游戏函数 **60.00%**（1,200 / 2,000 字节）
全部代码 **75.00%**（1,500 / 2,000 字节）
| **合计** | **123** | **1,200** |
"""


def test_chart_distinguishes_game_from_other_code_and_gaps():
    values = fields(REPORT)
    assert (values["percent"], values["game_percent"], values["other_percent"],
            values["remaining_percent"]) == ("75.00%", "60.00%", "15.00%", "25.00%")
    assert values["game_width"] == "571.200"
    assert values["matched_width"] == "714.000"
    assert values["functions"] == "123"


@pytest.mark.parametrize("old,new", [
    ("60.00%", "68.00%"), ("1,500", "2,100"), ("1,200", "1,800"),
    ("**123**", "123"), ("**1,200**", "**124**"), ("2,000", "2,100"),
])
def test_inconsistent_report_is_rejected(old, new):
    with pytest.raises(ValueError):
        fields(REPORT.replace(old, new, 1))


def test_chart_rejects_modified_report_and_stale_theme(tmp_path):
    for folder in ("config", "docs", "resources"):
        (tmp_path / folder).mkdir()
    path = tmp_path / "docs/progress.md"
    path.write_text(REPORT)
    snapshot = {"progress_sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
    (tmp_path / "config/verified.json").write_text(json.dumps(snapshot))
    shutil.copy(ROOT / "resources/progress.svg.in", tmp_path / "resources")
    generate(tmp_path, check=False)
    generate(tmp_path, check=True)
    for name in THEMES:
        chart = tmp_path / "resources" / name
        root = ElementTree.parse(chart).getroot()
        assert root.attrib["role"] == "img"
        assert "75.00%" in root.find("{*}title").text
        assert "1,500 / 2,000" in root.find("{*}desc").text
        chart.write_text("stale")
        with pytest.raises(ValueError, match="stale"):
            generate(tmp_path, check=True)
        generate(tmp_path, check=False)
    path.write_text(REPORT + "change")
    with pytest.raises(ValueError, match="unverified"):
        generate(tmp_path, check=False)
