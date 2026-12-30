"""Create a compact Markdown snapshot from a passing full comparison."""

import argparse
import json
import sys
from collections import defaultdict
from pathlib import Path

from compare import CODE_KINDS
from evidence import measure, write_atomic
from project import CONFIG, TARGET, catalogs, read_original, verify_compiler
from retail import Retail
from verified import export_records


def text_coverage(image: Retail, results: list[dict]) -> tuple[int, int]:
    """Count distinct complete code spans against the loaded .text section."""
    code = [s for s in image.sections if s.Name.rstrip(b"\0") == b".text" and s.IMAGE_SCN_CNT_CODE]
    if len(code) != 1 or code[0].Misc_VirtualSize <= 0:
        raise ValueError("expected a single nonempty .text section")
    size = code[0].Misc_VirtualSize
    start = image.base + code[0].VirtualAddress
    # The public entry can follow a real prefix in a runtime or EH block.
    # Deduplicate folded aliases by complete range, not by public entry.
    ranges = sorted({(int(row["start"], 16), row["size"]) for row in results
                     if row["kind"] in CODE_KINDS and row["matches"]})
    previous = start
    covered = 0
    for address, length in ranges:
        if length <= 0 or address < start or address + length > start + size:
            raise ValueError(f"code at {address:08x} extends outside .text")
        if address < previous:
            raise ValueError(f"overlapping code at {address:08x}")
        previous = address + length
        covered += length
    return size, covered


def render(report: dict) -> str:
    totals = report["summary"]
    if not totals["passed"] or report["target"] != TARGET:
        raise ValueError("expected a successful comparison against the pinned target")
    if sorted(report["flags"]) != catalogs()[0]:
        raise ValueError("a full comparison is required")
    if report["compiler"] != CONFIG["compiler"][CONFIG["build"]["compiler"]]["version"]:
        raise ValueError("use the default compiler for project snapshots")

    compiler = CONFIG["build"]["compiler"]
    verify_compiler(compiler)
    image = Retail(read_original())
    _, current = measure(image, None, compiler)
    if report != current:
        changed = sorted(key for key in report.keys() | current.keys() if report.get(key) != current.get(key))
        raise ValueError("report differs from current comparison in " + ", ".join(changed))

    # Give each folded body one owner so module counts add up to the global totals.
    owners = {}
    for row in report["results"]:
        if row["kind"] == "function":
            owners.setdefault(row["address"], row)
    modules = defaultdict(list)
    for row in owners.values():
        modules[row["module"]].append(row["size"])
    if len(owners) != totals["matched_functions"] or sum(map(sum, modules.values())) != totals["matched_bytes"]:
        raise ValueError("report totals disagree with the function list")

    size, covered = text_coverage(image, report["results"])
    if covered != sum(totals[kind + "_bytes"] for kind in CODE_KINDS):
        raise ValueError("report totals disagree with the code ranges")
    matched = totals["matched_bytes"]
    compilers = "VC " + report["compiler"]
    if "codec" in report.get("flags", {}):
        from codec_build import VERSION
        compilers += f"，音频解码库使用 VC {VERSION}"
    lines = [
        "# 逐字节核验进度",
        "",
        f"目标为 {TARGET['version']}，使用 {compilers}。运行 `make progress` 可更新此表。",
        "",
        f"已匹配的游戏函数覆盖原版 `.text` 段的 **{matched / size:.2%}**"
        f"（{matched:,} / {size:,} 字节）。",
        "分母采用 PE 节表中的虚拟大小，包含运行库和对齐间隙。分子只计入完整匹配的游戏函数，"
        "不包含下表单列的库函数和编译器辅助代码。此比例不能代表整份 EXE 的完成率。",
        "",
        "合计游戏函数、库函数、运行库代码块、编译器生成函数和异常处理代码，"
        f"已逐字节核对 `.text` 的 **{covered / size:.2%}**（{covered:,} / {size:,} 字节）。"
        f"还有 {size - covered:,} 字节在这些代码范围之外，其中包括对齐间隙。",
        "",
        "| 模块 | 通过的游戏函数 | 通过的字节 |",
        "| --- | ---: | ---: |",
    ]
    for module, sizes in sorted(modules.items()):
        lines.append(f"| [`{module}`](../config/{module}.csv) | {len(sizes):,} | {sum(sizes):,} |")
    lines.extend([
        f"| **合计** | **{len(owners):,}** | **{totals['matched_bytes']:,}** |",
        "",
        "按首地址去重。多个名称共用同一段代码时，表中只归入首个登记模块。",
        "以下内容独立核验，均不计入游戏函数的数量和字节数。",
        "",
        "| 类别 | 通过的项数 | 通过的字节 |",
        "| --- | ---: | ---: |",
    ])
    for label, group, kind in (
        ("库函数", "libraries", "library"),
        ("多入口运行库代码块", "library_blocks", "library_block"),
        ("编译器生成函数", "compiler_helpers", "compiler"),
        ("异常处理代码段", "exception_handlers", "eh_code"),
        ("异常展开表", "exception_tables", "eh_data"),
        ("虚表（含前置指针）", "vtables", "vtable"),
        ("RTTI", "rtti_records", "rtti"),
        ("常量与字符串", "literals", "literal"),
    ):
        lines.append(f"| {label} | {totals['matched_' + group]:,} | {totals[kind + '_bytes']:,} |")
    lines.extend([
        "",
        f"去重后核对了 {totals['relocations']:,} 处重定位，无掩码。"
        f"另有 {len(report['references']):,} 个符号仅用于提供地址。",
        "各符号的候选对象、重定位数、首个差异和编译参数见 `build/match-sp1.json`。",
        "整份 EXE 仍待重建和核对。复现方法见[匹配流程](matching.md)。",
        "",
    ])
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--snapshot", type=Path)
    args = parser.parse_args()
    try:
        report = json.loads(args.report.read_text(encoding="utf-8"))
        content = render(report)
        # render requires the current complete build to pass against the pinned PE.
        if args.snapshot:
            snapshot = export_records(report, Retail(read_original()), content)
            write_atomic(args.snapshot, snapshot)
        write_atomic(args.output, content)
    except (KeyError, TypeError, ValueError, OSError) as error:
        print(f"progress: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
