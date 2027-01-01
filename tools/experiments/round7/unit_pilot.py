"""Assemble one translation unit from function-level pieces of candidate files.

unit_pilot.py --variant NAME=SPEC ... [--out DIR] [--print] [--flags MODULE]

SPEC items are comma separated; each is either a spec line or `@file` whose lines are
    include  path                    #include "path"
    text     ...                     raw text, verbatim
    keep     src/x.cpp  A::B C::D    # the file's #includes, typedefs, globals, explicit
                                     # instantiations and static helpers, then only the
                                     # named definitions, in this order
    keephdr  src/x.cpp               # the same without any named definition

The unit is compiled with the flags of MODULE (default: the first kept file's
module) and compared with the candidate objects in build/sp1 like
unity_pilot.py does: every registered name's bytes and the emission order
against the original addresses.
"""
import csv
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
import coff  # noqa: E402
from build import DEV, flags_for, run, windows  # noqa: E402
from comdat_order import comdat_order  # noqa: E402


def arg(name, default=None):
    args = sys.argv[1:]
    if name in args:
        return args[args.index(name) + 1]
    for a in args:
        if a.startswith(name + "="):
            return a[len(name) + 1:]
    return default


def address_book():
    unique = defaultdict(set)
    for path in sorted((ROOT / "config").glob("*.csv")) + sorted((ROOT / "config/metadata").glob("*.csv")):
        with path.open(encoding="utf-8", newline="") as stream:
            for row in csv.DictReader(stream):
                try:
                    address = int(row.get("address") or "", 16)
                except ValueError:
                    continue
                if row.get("symbol"):
                    unique[row["symbol"]].add(address)
    return {n: next(iter(a)) for n, a in unique.items() if len(a) == 1}


def candidate_sections():
    result = {}
    for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
        if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"}:
            continue
        obj = coff.Object.parse(path.read_bytes())
        for number, section in obj.sections.items():
            if section.name != ".text" or not section.flags & coff.COMDAT:
                continue
            for sym in obj.symbols.values():
                if sym.section == number and sym.external and not sym.label:
                    name = path.parent.name + "/" + path.name
                    # Prefer an ordinary /O2 provider over a /GL one: GL code uses
                    # its own calling convention and never matches byte for byte.
                    if sym.name not in result or (result[sym.name][1].endswith("_ltcg.obj") and not name.endswith("_ltcg.obj")):
                        result.setdefault(sym.name, (section.data, name))
                        if result[sym.name][1].endswith("_ltcg.obj"):
                            result[sym.name] = (section.data, name)
    return result


def candidate_all():
    """name -> [(bytes, provider)] over every ordinary /O2 object that defines it."""
    result = defaultdict(list)
    for path in sorted((ROOT / "build/sp1").glob("*/*.obj")):
        if path.parent.name in {"standalone", "tests", "link", "preview", "candidate"} or path.name.endswith("_ltcg.obj"):
            continue
        obj = coff.Object.parse(path.read_bytes())
        for number, section in obj.sections.items():
            if section.name != ".text" or not section.flags & coff.COMDAT:
                continue
            for sym in obj.symbols.values():
                if sym.section == number and sym.external and not sym.label:
                    entry = (section.data, path.parent.name + "/" + path.name)
                    if entry not in result[sym.name]:
                        result[sym.name].append(entry)
    return result


def chunks(source):
    """Split a candidate .cpp into ('include', line) and ('chunk', lines) pieces."""
    lines = source.read_text(encoding="utf-8").splitlines()
    result, current, depth, pending = [], [], 0, []
    for line in lines:
        stripped = line.strip()
        if depth == 0 and not current:
            if not stripped:
                continue
            if stripped.startswith("#"):
                if stripped.startswith("#include"):
                    result.append(("include", line))
                else:
                    result.append(("chunk", [line]))
                continue
            if stripped.startswith("//") or stripped.startswith("/*") or stripped.startswith("*"):
                pending.append(line)
                continue
            current = list(pending)
            pending = []
        current.append(line)
        code = re.sub(r"//.*", "", line)
        code = re.sub(r'"(\\.|[^"\\])*"', '""', code)
        depth += code.count("{") - code.count("}")
        if depth < 0:
            depth = 0
        if depth == 0 and ("}" in code or stripped.endswith(";")):
            result.append(("chunk", current))
            current = []
    if current:
        result.append(("chunk", current))
    if pending:
        result.append(("chunk", pending))
    return result


def qualified(chunk):
    """`A::B` for a function definition chunk, None for anything else."""
    text = "\n".join(chunk)
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    head = text.split("{", 1)[0]
    head = " ".join(head.split())
    m = re.fullmatch(r"template\s+class\s+([\w:]+<[^>]*>)\s*;", head)
    if m:
        return re.sub(r"\s+", "", m.group(1))
    if head.startswith("template"):
        before_paren = head.split("(", 1)[0]
        if ">" in before_paren:
            head = head[head.index(">") + 1:].strip()
    m = re.match(r"(?:[\w:<>,\s\*&]+?\s)?(\w+(?:<[^()]*?>)?(?:::<[^>]*>)?|operator\s*\w+)::(~?\w+|operator\s*\w+)\s*\(", head)
    if not m:
        return None
    owner = re.sub(r"<.*>", "", m.group(1))
    member = re.sub(r"<.*>", "", m.group(2))
    return f"{owner}::{member}"


def is_static_helper(chunk):
    head = chunk[0].strip()
    return head.startswith("static ")


def assemble(spec):
    """Return (unit text, modules).  Every keep line emits the file's non-function
    chunks first (typedefs, globals, explicit instantiations, static helpers) and
    then the wanted definitions in the order they were named."""
    includes, body, modules = [], [], []
    for raw in spec:
        parts = raw.split()
        if not parts or parts[0].startswith("#"):
            continue
        if parts[0] == "include":
            if parts[1] not in includes:
                includes.append(f"#include \"{parts[1]}\"")
        elif parts[0] == "text":
            body.append(" ".join(parts[1:]))
        elif parts[0] in ("keep", "keephdr"):
            path = ROOT / parts[1]
            wanted = parts[2:]
            parts_path = parts[1].split("/")
            modules.append(parts_path[1] if parts_path[0] == "src" else parts_path[0])
            pieces = chunks(path)
            for kind, value in pieces:
                if kind == "include" and value not in includes:
                    includes.append(value)
            functions = {}
            for kind, value in pieces:
                if kind != "chunk":
                    continue
                q = qualified(value)
                template_body = value[0].strip().startswith("template") and any("{" in line for line in value)
                # A generic template definition emits nothing until instantiated; an
                # explicit specialization (`template <>`) is an ordinary function.
                template_body = template_body and not value[0].strip().startswith("template <>")
                if q is None or is_static_helper(value) or template_body:
                    # Template definitions with a body, typedefs, globals and
                    # static helpers stay: they emit nothing until used.
                    body.append("\n".join(value))
                else:
                    functions[q] = value
            for q in wanted:
                if q in functions:
                    body.append("\n".join(functions[q]))
                else:
                    print(f"   WARNING: {q} not found in {parts[1]}")
        else:
            raise SystemExit(f"bad spec line: {raw}")
    return "".join(line + "\n" for line in includes) + "\n" + "".join(b + "\n\n" for b in body), modules


def build(name, spec, out, flags_module=None, show=False, block=None):
    book = address_book()
    baseline = candidate_sections()
    every = candidate_all()
    source_text, modules = assemble(spec)
    module = flags_module or (modules[0] if modules else "battle")
    flags = flags_for(module)
    out.mkdir(parents=True, exist_ok=True)
    source = out / f"{name}.cpp"
    source.write_text(source_text, encoding="utf-8")
    try:
        run(str(DEV / "msvc-in-container.sh"), "sp1", *flags, "/c", "/I" + windows(ROOT / "src"),
            "/Fo" + windows(out) + "\\", windows(source), log=out / f"{name}.log")
    except subprocess.CalledProcessError:
        print(f"== {name}: compile failed, see {out / f'{name}.log'}")
        print((out / f"{name}.log").read_text(errors="replace")[-1500:])
        return None
    obj = out / f"{name}.obj"
    rows = comdat_order(obj)
    print(f"== {name}: flags of {module}: {' '.join(flags)}; {len(rows)} .text COMDATs")
    merged = coff.Object.parse(obj.read_bytes())
    changed = same = unregistered = 0
    gl_only = 0
    ordered = []
    for number, size, _, nrel, syms in rows:
        sym = syms[0][0] if syms else "?"
        ordered.append((book.get(sym), sym, size))
        base = baseline.get(sym)
        if base is None:
            unregistered += 1
        elif base[1].endswith("_ltcg.obj"):
            gl_only += 1
        elif any(data == merged.sections[number].data for data, _ in every.get(sym, [(base[0], base[1])])):
            same += 1
        else:
            changed += 1
            print(f"   CHANGED {sym} ({size} vs {len(base[0])} bytes, candidate {base[1]}, "
                  f"{len(every.get(sym, []))} ordinary providers)")
    print(f"   bytes: {same} same as candidate, {changed} changed, {gl_only} only provided by GL objects, "
          f"{unregistered} not in candidate objects")
    known = [(a, s) for a, s, _ in ordered if a]
    inversions = sum(1 for i in range(len(known)) for j in range(i + 1, len(known)) if known[i][0] > known[j][0])
    pairs = len(known) * (len(known) - 1) // 2
    print(f"   order: {len(known)} registered names, {inversions} inversions of {pairs} pairs")
    if block:
        lo, hi = block
        import json
        blocks = json.loads((ROOT / "build/evidence/round6/blocks.json").read_text(encoding="utf-8"))
        original = {}
        for b in blocks:
            for n in b["names"]:
                a = int(n["address"], 16)
                if lo <= a < hi:
                    original.setdefault(n["name"], a)
        present = [(a, s) for a, s, _ in ordered if a and lo <= a < hi]
        names = {s for _, s in present}
        missing = sorted(set(original) - names, key=lambda n: original[n])
        extra = sorted(((a, s) for a, s in present if s not in original))
        inv = sum(1 for i in range(len(present)) for j in range(i + 1, len(present)) if present[i][0] > present[j][0])
        prs = len(present) * (len(present) - 1) // 2
        print(f"   block [{lo:#x}, {hi:#x}): {len(present)} of {len(original)} original names emitted here, "
              f"{inv} inversions of {prs} pairs, {len(missing)} missing, {len(extra)} extra")
        # Longest increasing run in original order (how much of the block is in sequence).
        seq = [a for a, _ in sorted(present)]
        best = cur = 1 if seq else 0
        for x, y in zip(seq, seq[1:]):
            cur = cur + 1 if y > x else 1
            best = max(best, cur)
        print(f"   longest original-order run: {best} of {len(seq)}")
        if "--print" in sys.argv:
            print("   missing:", ", ".join(f"{original[n]:#x} {n[:60]}" for n in missing))
            print("   extra:", ", ".join(f"{a:#x} {s[:60]}" for a, s in extra))
    if show:
        for address, sym, size in ordered:
            print(f"   {address:08x}  {size:5d}  {sym}" if address else f"   --------  {size:5d}  {sym}")
    (out / f"{name}.order.txt").write_text(
        "".join(f"{a:08x}  {s:5d}  {n}\n" if a else f"--------  {s:5d}  {n}\n" for a, n, s in ordered),
        encoding="utf-8")
    return ordered


def main():
    out = Path(arg("--out", str(ROOT / "build/exp_r7/unit")))
    for value in [a for a in sys.argv[1:] if a.startswith("--variant=")]:
        name, _, files = value[len("--variant="):].partition("=")
        spec = []
        for f in files.split(","):
            if "@" in f:
                spec.extend(Path(f.split("@", 1)[1]).read_text(encoding="utf-8").splitlines())
            else:
                spec.append(f)
        block = tuple(int(v, 16) for v in re.split("[ ,]", arg("--block"))) if arg("--block") else None
        build(name, spec, out, arg("--flags"), "--print" in sys.argv, block)


if __name__ == "__main__":
    main()
