"""Which candidate files must be split to rebuild the original translation units?

split_plan.py [--from va] [--to va] [--json out]

Uses build/evidence/round6/blocks.json (provider-coherent blocks of the original
.text).  For every candidate object it lists the blocks its registered functions
fall into; a file whose functions all land in one block can be merged whole, a
file spread over several blocks has to be split at function level.  Also prints,
per block, the candidate objects that contribute only a share of their functions.
"""
import json
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")


def arg(name, default=None):
    args = sys.argv[1:]
    return args[args.index(name) + 1] if name in args else default


def main():
    lo = int(arg("--from", "401000"), 16)
    hi = int(arg("--to", "7e0000"), 16)
    blocks = [b for b in json.loads((ROOT / "build/evidence/round6/blocks.json").read_text(encoding="utf-8"))
              if lo <= int(b["start"], 16) < hi]
    file_blocks = defaultdict(lambda: defaultdict(set))   # file -> block index -> names
    block_files = defaultdict(lambda: defaultdict(int))
    for index, block in enumerate(blocks):
        for n in block["names"]:
            for provider in n["providers"]:
                file_blocks[provider][index].add(n["name"])
                block_files[index][provider] += 1
    whole, split, names_total = [], [], 0
    for file, by_block in sorted(file_blocks.items()):
        count = sum(len(v) for v in by_block.values())
        names_total += count
        if len(by_block) == 1:
            whole.append((count, file))
        else:
            split.append((count, file, {blocks[i]["start"]: len(v) for i, v in by_block.items()}))
    print(f"{len(blocks)} blocks in [{lo:#x}, {hi:#x}); {len(file_blocks)} candidate objects contribute "
          f"{names_total} block names")
    print(f"{len(whole)} objects fall entirely into one block ({sum(c for c, _ in whole)} names); "
          f"{len(split)} span several blocks ({sum(c for c, _, _ in split)} names)")
    print("\nobjects spread over several blocks (names per block start):")
    for count, file, where in sorted(split, key=lambda t: -t[0])[:60]:
        print(f"  {count:4d} {file:40s} " + ", ".join(f"{k}:{v}" for k, v in sorted(where.items())))
    # Blocks where one object contributes only part of its functions: the rest is elsewhere.
    print("\nblocks with the fewest contributing objects per name (merge candidates):")
    rows = []
    for index, block in enumerate(blocks):
        files = block_files[index]
        rows.append((len(files), sum(len(n["providers"]) == 1 and n["defined_in"] == 1 for n in block["names"]),
                     block["start"], block["end"], len(block["names"]), ", ".join(f"{f}:{c}" for f, c in sorted(files.items()))))
    for row in sorted(rows)[:40]:
        print(f"  {row[2]}-{row[3]} {row[4]:4d} names, {row[0]:2d} objects, {row[1]:3d} sole out-of-line  {row[5][:150]}")
    if arg("--json"):
        Path(arg("--json")).write_text(json.dumps(
            {"whole": whole, "split": [(c, f, {k: v for k, v in w.items()}) for c, f, w in split]}, indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
