"""Assemble every provider-coherent block as one unit and measure byte safety.

block_pilot.py [--from va] [--to va] [--limit n] [--out DIR] [--json report]

For each block of build/evidence/round6/blocks.json the spec names every sole-provider
out-of-line definition of the block in original order (`keep src/x.cpp Class::fn`),
plus the `template class X<T>;` line whenever a member of X<T> is in the block, and
`keephdr` for files that only contribute free functions.  Mangled names are
undecorated with the RTM undname.exe through Wine.  Each unit is compiled with the
flags of its first file's module and compared with build/sp1 like unit_pilot.py.
"""
import json
import os
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
sys.path.insert(0, str(ROOT / "tools/experiments/round7"))
from build import DEV  # noqa: E402
from build_plan import plan  # noqa: E402
from project import catalogs  # noqa: E402
import unit_pilot  # noqa: E402
from tu_infer import read_map  # noqa: E402

UNDNAME = "/workspace/th123-dev/tools/msvc8-rtm/bin/undname.exe"


def arg(name, default=None):
    args = sys.argv[1:]
    if name in args:
        return args[args.index(name) + 1]
    for a in args:
        if a.startswith(name + "="):
            return a[len(name) + 1:]
    return default


_cache = {}


def undecorate(name):
    """`Class::member` (owner without template arguments) and the template id, or None."""
    if name in _cache:
        return _cache[name]
    env = dict(os.environ, WINEPREFIX="/workspace/th123-dev/wineprefix", WINEARCH="win32", WINEDEBUG="-all",
               WINEPATH="Z:\\workspace\\th123-dev\\tools\\msvc8-rtm\\bin")
    try:
        out = subprocess.run([str(DEV / "run-wine-qemu.sh"), "wine", UNDNAME, name], env=env, capture_output=True,
                             text=True, errors="replace", timeout=60).stdout
    except subprocess.SubprocessError:
        out = ""
    text = out.replace("\r", "")
    m = re.search(r'is :- "(.*)"', text)
    result = None
    template_id = None
    if m:
        sig = m.group(1)
        call = re.search(r"(__thiscall|__cdecl|__stdcall)\s+(.*)$", sig)
        target = call.group(2) if call else sig
        target = target.split("(")[0]
        target = re.sub(r"\b(class|struct|union|enum)\b", "", target)
        target = re.sub(r"\s+", "", target)
        target = target.replace("`scalar'destructor'", "_G")
        if "::" in target:
            owner, fn = target.rsplit("::", 1)
            template_id = owner
            owner_plain = re.sub(r"<.*>", "", owner)
            fn = re.sub(r"<.*>", "", fn)
            if "`" in fn:
                result = None                     # scalar/vector deleting destructor or adjustor thunk
            elif owner_plain.startswith(("std", "stdext")) or "operator" in fn:
                result = None                     # library template: emitted automatically
            else:
                result = f"{owner_plain}::{fn}"
        else:
            result = target if "`" not in target else None   # a free function: keephdr covers it
    _cache[name] = (result, template_id)
    return _cache[name]


def source_map():
    modules, _ = catalogs()
    table = {}
    for module in plan(modules, "sp1"):
        for source in module.regular:
            obj = module.object_for(source)
            table[obj.name] = (source.relative_to(ROOT), module.output.name)
    return table


def spec_for(block, sources):
    spec = []
    files = []          # (source path, [keys]) in first-appearance order
    hdrs = []
    wanted = defaultdict(list)
    missing = []
    seen_addresses = set()
    for entry in block["names"]:
        name = entry["name"]
        if entry["address"] in seen_addresses:
            continue  # ICF aliases of one folded copy: take the first name only
        seen_addresses.add(entry["address"])
        providers = entry["providers"]
        if len(providers) != 1 or entry["defined_in"] != 1 or name.startswith(("??_G", "??_E", "??_F", "??_7", "??_9")):
            continue
        source = sources.get(providers[0])
        if source is None:
            continue
        key, template_id = undecorate(name)
        if key is None:
            continue
        rel, module = source
        if "::" not in key:
            if rel not in hdrs:
                hdrs.append(rel)
            continue
        if rel not in [f for f, _ in files]:
            files.append((rel, []))
        for f, keys in files:
            if f == rel:
                if key not in keys:
                    keys.append(key)
                if template_id and "<" in template_id and template_id not in keys:
                    keys.append(template_id)
    for rel in hdrs:
        spec.append(f"keephdr {rel}")
    for rel, keys in files:
        spec.append(f"keep {rel} " + " ".join(keys))
    return spec, files, missing


def main():
    lo = int(arg("--from", "420000"), 16)
    hi = int(arg("--to", "7e0000"), 16)
    limit = int(arg("--limit", "0"))
    out = Path(arg("--out", str(ROOT / "build/exp_r7/blocks")))
    out.mkdir(parents=True, exist_ok=True)
    sources = source_map()
    blocks = [b for b in json.loads((ROOT / "build/evidence/round6/blocks.json").read_text(encoding="utf-8"))
              if lo <= int(b["start"], 16) < hi]
    if limit:
        blocks = blocks[:limit]
    book = unit_pilot.address_book()
    baseline = unit_pilot.candidate_sections()
    every = unit_pilot.candidate_all()
    # The candidate MAP names the provider the linker chose for each registered
    # symbol; its bytes are the ones `make match` verified against the original.
    map_syms, _ = read_map(ROOT / "build/sp1/candidate/th123.map")
    report = []
    for index, block in enumerate(blocks):
        spec, files, _ = spec_for(block, sources)
        start, end = int(block["start"], 16), int(block["end"], 16)
        row = {"start": block["start"], "end": block["end"], "names": len(block["names"]),
               "files": [str(f) for f, _ in files], "keep": sum(len(k) for _, k in files), "hdr": len(spec) - len(files)}
        if not spec:
            row["status"] = "empty"
            report.append(row)
            continue
        name = f"b{index:03d}_{block['start']}"
        source_text, modules = unit_pilot.assemble(spec)
        first = Path(next(line.split()[1] for line in spec if line.split()[0] in ("keep", "keephdr")))
        flags_module = first.parts[1] if first.parts[0] == "src" else first.parts[0]
        from build import flags_for
        flags = flags_for(flags_module)
        source = out / f"{name}.cpp"
        source.write_text(source_text, encoding="utf-8")
        try:
            unit_pilot.run(str(DEV / "msvc-in-container.sh"), "sp1", *flags, "/c", "/I" + unit_pilot.windows(ROOT / "src"),
                           "/Fo" + unit_pilot.windows(out) + "\\", unit_pilot.windows(source), log=out / f"{name}.log")
        except subprocess.CalledProcessError:
            log = (out / f"{name}.log").read_text(errors="replace")
            errors = [l for l in log.replace("\r", "").splitlines() if "error C" in l][:3]
            row.update(status="compile-failed", errors=errors)
            report.append(row)
            print(f"{name}: compile failed {errors[:1]}", flush=True)
            continue
        ordered = unit_pilot.comdat_order(out / f"{name}.obj")
        merged = unit_pilot.coff.Object.parse((out / f"{name}.obj").read_bytes())
        same = changed = other = gl_only = 0
        changed_names = []
        emitted = set()
        block_names = {n["name"] for n in block["names"]}
        in_block = 0
        for number, size, _, nrel, syms in ordered:
            sym = syms[0][0] if syms else "?"
            emitted.add(sym)
            if sym in block_names:
                in_block += 1
            base = baseline.get(sym)
            linked = map_syms.get(sym)
            provider = linked[0][1] if linked else None
            if base is None or provider is None:
                other += 1
            elif provider.endswith("_ltcg.obj"):
                gl_only += 1
            elif any(data == merged.sections[number].data for data, where in every.get(sym, [])
                     if where.endswith("/" + provider)):
                same += 1
            else:
                changed += 1
                changed_names.append(sym)
        row.update(status="ok", same=same, changed=changed, other=other, gl_only=gl_only, in_block=in_block,
                   coverage=round(in_block / max(1, len({n["name"] for n in block["names"]})), 3),
                   changed_names=changed_names[:12], comdats=len(ordered), module=flags_module)
        report.append(row)
        print(f"{name}: {block['start']}-{block['end']} {row['names']:3d} names, {len(files):2d} files, "
              f"{row['same']:4d} same, {row['changed']:3d} changed, {row['gl_only']:3d} gl, in-block {in_block:3d}, "
              f"{len(ordered):4d} COMDATs, {flags_module}", flush=True)
    target = Path(arg("--json", str(ROOT / "build/evidence/round7/block_pilot.json")))
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(report, indent=1, ensure_ascii=False), encoding="utf-8")
    ok = [r for r in report if r.get("status") == "ok"]
    clean = [r for r in ok if r["same"] > 0 and r["changed"] == 0]
    untested = sum(r["changed"] == r["same"] == 0 for r in ok)
    print(f"\n{len(report)} blocks: {len(ok)} compiled, {len(clean)} with all compared names identical, {untested} untested, "
          f"{sum(1 for r in report if r.get('status') == 'compile-failed')} failed to compile, "
          f"{sum(1 for r in report if r.get('status') == 'empty')} empty")
    print(f"names compared: {sum(r['same'] + r['changed'] for r in ok)}, changed: {sum(r['changed'] for r in ok)}; "
          f"GL-only providers: {sum(r.get('gl_only', 0) for r in ok)}; "
          f"in-block coverage: {sum(r['in_block'] for r in ok)} / {sum(r['names'] for r in ok)}")


if __name__ == "__main__":
    main()
