"""Render the light and dark README graphics from the verified coverage report."""

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path
from string import Template

from project import ROOT

THEMES = {
    "progress.svg": dict(
        sky1="#f0f9ff", sky2="#bbdff3", bottom="#f1f7fc", text="#142c50", secondary="#355578",
        sun="#ff8c73", back="#91b8d4", snow="#f5fcff", middle="#6597bc", front="#294a78",
        shrine="#9d3339", shine="#ffffff", ink1="#235bb0", ink2="#047e91", helper="#e68132",
        track="#a1acbc"),
    "progress_dark.svg": dict(
        sky1="#0e1d3a", sky2="#354972", bottom="#111f39", text="#f4f8ff", secondary="#bdd4ee",
        sun="#ffab86", back="#546692", snow="#abb9dc", middle="#384571", front="#162141",
        shrine="#4a182e", shine="#ffe5c9", ink1="#589dff", ink2="#4fe0d6", helper="#ffc071",
        track="#697e99"),
}


def fields(report: str) -> dict[str, str]:
    rows = re.findall(r"\*\*(\d+\.\d{2}%)\*\*（([\d,]+) / ([\d,]+) 字节）", report)
    totals = re.findall(r"^\| \*\*合计\*\* \| \*\*([\d,]+)\*\* \| \*\*([\d,]+)\*\* \|$", report, re.M)
    if len(rows) != 2 or len(totals) != 1:
        raise ValueError("expected game, all-code and module totals in the progress report")
    (game_pct, game, size), (pct, covered, size2) = rows
    functions, game2 = totals[0]
    g, n, total = (int(v.replace(",", "")) for v in (game, covered, size))
    if (size != size2 or game != game2 or not 0 < g <= n <= total
            or game_pct != f"{g / total:.2%}" or pct != f"{n / total:.2%}"):
        raise ValueError("coverage totals disagree")
    return dict(percent=pct, digits=pct[:-1], covered=covered, total=size, functions=functions,
                game_percent=game_pct, other_percent=f"{(n - g) / total:.2%}",
                remaining_percent=f"{(total - n) / total:.2%}",
                matched_width=f"{952 * n / total:.3f}", game_width=f"{952 * g / total:.3f}")


def generate(root: Path, check: bool) -> None:
    report = (root / "docs/progress.md").read_bytes()
    snapshot = json.loads((root / "config/verified.json").read_text(encoding="utf-8"))
    if hashlib.sha256(report).hexdigest() != snapshot["progress_sha256"]:
        raise ValueError("unverified report, run make progress")
    data = fields(report.decode("utf-8"))
    template = Template((root / "resources/progress.svg.in").read_text(encoding="utf-8"))
    for name, colors in THEMES.items():
        output = root / "resources" / name
        svg = template.substitute(data, **colors).encode("utf-8")
        if check:
            if output.read_bytes() != svg:
                raise ValueError(f"{name} is stale, run make progress-chart")
        else:
            output.write_bytes(svg)
    print(f"README coverage: {data['percent']} ({data['covered']} / {data['total']} bytes)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    try:
        generate(ROOT, parser.parse_args().check)
    except (OSError, KeyError, ValueError) as error:
        sys.exit(f"progress-chart: {error}")
