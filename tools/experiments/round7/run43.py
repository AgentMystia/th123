"""Does the candidate's two-step pipeline also isolate natives once the GL objects carry /Z7?

run43.py: compile independent /GL groups with and without /Z7, produce its /LTCGOUT native the way
tools/build.py does (no /DEBUG in the group link), then link that native with reimu.obj under
/DEBUG /OPT:ICF and read from the MAP whether _Xran@vector<E> (native) still folds with
_Xran@vector<ReimuObject*> (plain).  Evidence: build/evidence/round7/run43.out.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
from build import DEV, compiler_source, flags_for, ltcg_flags, run, windows  # noqa: E402
from build_plan import plan  # noqa: E402
from project import catalogs  # noqa: E402

OUT = ROOT / "build/exp_r7/icf_z7"
LINK = DEV / "tools/msvc8-sp1/bin/link.exe"


def build_native(module, debug):
    """Rebuild each control with explicit flags, independent of build/sp1."""
    name = module.output.name
    flags, link = ltcg_flags(name)
    flags = [flag for flag in flags if flag.lower() not in ("/z7", "/zi")]
    if debug:
        flags.append("/Z7")
    tag = name + ("_z7" if debug else "_plain")
    work = OUT / tag
    work.mkdir(exist_ok=True)
    native = OUT / (tag + "_ltcg.obj")
    sources = [windows(compiler_source(source, work)) for source in module.linked]
    run(str(DEV / "msvc-in-container.sh"), "sp1", *flags, "/I" + windows(ROOT / "src"),
        "/Fo" + windows(work) + "\\", "/Fe" + windows(work / "codegen.dll"), *sources,
        "/link", *link, "/LTCGOUT:" + windows(native), log=work / "compile.log")
    return native


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    modules, _ = catalogs()
    planned = {m.output.name: m for m in plan(modules, "sp1")}
    framework, text, reimu = planned["framework"], planned["text"], planned["fighters"]
    plain = build_native(framework, False)
    native = build_native(framework, True)
    text_plain = build_native(text, False)
    text_native = build_native(text, True)
    reimu_src = next(s for s in reimu.regular if s.stem == "reimu")
    reimu_z7 = OUT / "reimu_z7.obj"
    run(str(DEV / "msvc-in-container.sh"), "sp1", *flags_for("fighters"), "/Z7", "/c",
        "/I" + windows(ROOT / "src"), "/Fo" + windows(reimu_z7), windows(compiler_source(reimu_src, OUT)),
        log=OUT / "reimu_z7.log")
    reimu_plain = reimu.output / reimu_src.with_suffix(".obj").name
    print("native", native.stat().st_size, "B;", len(framework.linked), "GL objects")
    variants = {
        "h1_nonz7_native_vs_plain": (plain, reimu_plain, []),
        "h2_z7_native_vs_plain": (native, reimu_plain, []),
        "h3_z7_native_vs_z7_plain": (native, reimu_z7, []),
        "h4_z7_native_vs_plain_nodebug": (native, reimu_plain, ["nodebug"]),
        "h5_z7_native_vs_z7_native": (native, text_native, []),
        "h6_z7_native_vs_nonz7_native": (native, text_plain, []),
        "h7_nonz7_native_vs_nonz7_native": (plain, text_plain, []),
    }
    for name, (nat, other, extra) in variants.items():
        options = ["/NOLOGO", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/FORCE:UNRESOLVED",
                   "/INCREMENTAL:NO", "/OPT:NOREF", "/OPT:ICF", "/MACHINE:X86", "/MAP:" + windows(OUT / f"{name}.map"),
                   "/OUT:" + windows(OUT / f"{name}.dll")]
        if "nodebug" not in extra:
            options.insert(1, "/DEBUG")
        with (OUT / f"{name}.log").open("wb") as log:
            subprocess.run([str(DEV / "run-wine-qemu.sh"), "env", "WINEDEBUG=-all", "wine", str(LINK), *options,
                            windows(nat), windows(other)], stdout=log, stderr=subprocess.STDOUT, check=True)
        rows = [line for line in (OUT / f"{name}.map").read_text(errors="replace").splitlines()
                if "_Xran@?$vector@EV" in line or "_Xran@?$vector@PAVReimuObject" in line or "?_Tidy@?$list@IV" in line
                or "?_Tidy@?$list@PAVReimuObject" in line or "?_Ufill@?$vector@IV" in line or "?_Ufill@?$vector@PAVReimuObject" in line
                or "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z" in line
                or "??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ" in line]
        print(f"== {name}: {' /DEBUG' if 'nodebug' not in extra else 'no /DEBUG'}")
        for line in rows:
            parts = line.split()
            print(f"   {parts[2]} {parts[-1]:24s} {parts[1][:70]}")


if __name__ == "__main__":
    try:
        main()
    finally:
        subprocess.run(["pkill", "-9", "-x", "mspdbsrv.exe"], check=False)
