"""Which functions of a GL group depend on other files of the same group?

gl_split.py MODULE [--out DIR]

For every source file of the /GL group MODULE the file is compiled alone with the
group's flags and /LTCGOUT; its native object is compared with the group's native
object (build/sp1/MODULE/MODULE_ltcg.obj) COMDAT by COMDAT.  A function whose
bytes differ (or that only one side emits) is affected by cross-file inlining, so
its file and the file providing the inlined definition must stay in one unit.

The lone link keeps every COMDAT of the file with /OPT:NOREF instead of
/INCLUDE: /INCLUDE makes the symbol externally visible, and the LTCG code
generator then gives it the public calling convention, which alone changes the
bytes of every function that the group compiles with its private GL-only
convention (argument registers, `this` in ESI).

Template instantiations are emitted by every file that uses them and the group
keeps one copy, so a lone copy that differs from the group copy is only evidence
of cross-file inlining when no lone copy of the group reproduces it.  The
summary therefore lists per file the functions that only it defines and that
still differ ("own-differ"), and the shared functions that none of the lone
copies reproduces ("unreproduced").
"""
import json
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
import coff  # noqa: E402
from build import DEV, compiler_source, flags_for, ltcg_flags, run, windows  # noqa: E402
from build_plan import plan  # noqa: E402
from project import catalogs  # noqa: E402


def natives(path):
    obj = coff.Object.parse(Path(path).read_bytes())
    result = {}
    for number, section in obj.sections.items():
        if not section.name.startswith(".text") or not section.flags & coff.COMDAT:
            continue
        names = [s.name for s in obj.symbols.values() if s.section == number and s.external and not s.label]
        if names:
            result[names[0]] = section.data
    return result


def main():
    module_name = sys.argv[1]
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "build/exp_r7/glsplit" / module_name
    out.mkdir(parents=True, exist_ok=True)
    modules, _ = catalogs()
    module = next(m for m in plan(modules, "sp1") if m.linked and m.output.name == module_name)
    group = natives(module.ltcg_object)
    flags, _link = ltcg_flags(module_name)
    report = {}
    lone = {}
    for source in module.linked:
        work = out / source.stem
        work.mkdir(exist_ok=True)
        single = work / "native.obj"
        if not single.exists():
            try:
                gl = work / "file.obj"
                run(str(DEV / "msvc-in-container.sh"), "sp1", *flags_for(module_name), "/GL", "/c",
                    "/I" + windows(ROOT / "src"), "/Fo" + windows(gl), windows(compiler_source(source, work)),
                    log=work / "cl.log")
                # Keep every function of the file: a lone link would otherwise drop the
                # ones only other files reach.  Unresolved group definitions keep their fixups.
                run(str(DEV / "run-wine-qemu.sh"), "env", "WINEDEBUG=-all",
                    "wine", str(DEV / "tools/msvc8-sp1/bin/link.exe"), "/NOLOGO", "/LTCG", "/DLL", "/INCREMENTAL:NO",
                    "/OPT:NOREF", "/NOENTRY", "/NODEFAULTLIB", "/FORCE:UNRESOLVED", "/MACHINE:X86",
                    "/OUT:" + windows(work / "codegen.dll"), "/LTCGOUT:" + windows(single),
                    windows(gl), log=work / "ltcg.log")
            except subprocess.CalledProcessError:
                print(f"{source.name}: compile failed", flush=True)
                report[source.name] = {"status": "failed"}
                continue
        lone[source.name] = natives(single)
    definers = defaultdict(list)
    for name_, files in ((n, [f for f in lone if n in lone[f]]) for n in group):
        definers[name_] = files
    reproduced = {n: [f for f in definers[n] if lone[f][n] == group[n]] for n in group}
    unreproduced = sorted(n for n in group if n in definers and not reproduced[n])
    for file_name, alone in lone.items():
        own = [n for n in alone if n in group and definers[n] == [file_name]]
        shared = [n for n in alone if n in group and len(definers[n]) > 1]
        own_differ = sorted(n for n in own if group[n] != alone[n])
        entry = report.setdefault(file_name, {})
        entry.update({
            "own": len(own), "own_differ": len(own_differ), "own_differ_names": own_differ,
            "shared": len(shared), "shared_reproduced": sum(1 for n in shared if file_name in reproduced[n]),
            "dropped": sorted(n for n in alone if n not in group)[:20],
            "dropped_count": sum(1 for n in alone if n not in group),
        })
        print(f"{file_name:32s} own {len(own):4d} (differ {len(own_differ):3d})  shared {len(shared):4d}  "
              f"reproduced {entry['shared_reproduced']:4d}  dropped {entry['dropped_count']:3d}", flush=True)
        for name in own_differ[:8]:
            print(f"      own-differ: {name[:100]}", flush=True)
    missing = sorted(n for n in group if n not in definers)
    report["_group"] = {"names": len(group), "unreproduced": len(unreproduced), "unreproduced_names": unreproduced,
                        "missing": len(missing), "missing_names": missing[:40]}
    (out / "report.json").write_text(json.dumps(report, indent=1), encoding="utf-8")
    print(f"\n{len(lone)} files compiled, {len(group)} group functions, {len(missing)} in no lone file, "
          f"{len(unreproduced)} reproduced by no lone copy, "
          f"{sum(r['own_differ'] for r in report.values() if 'own_differ' in r)} own-differ overall")
    for name in unreproduced[:12]:
        print(f"      unreproduced ({len(definers[name])} definers): {name[:90]}", flush=True)


if __name__ == "__main__":
    main()
