"""Does the candidate's two-step pipeline also isolate natives once the GL objects carry /Z7?

run43.py: compile the framework /GL group with /Z7 added, produce its /LTCGOUT native the way
tools/build.py does (no /DEBUG in the group link), then link that native with reimu.obj under
/DEBUG /OPT:ICF and read from the MAP whether _Xran@vector<E> (native) still folds with
_Xran@vector<ReimuObject*> (plain).  Evidence: build/evidence/round7/run43.out.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path("/workspace/th123")
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/experiments/round6"))
from build import DEV, compiler_source, flags_for, ltcg_flags, run, windows  # noqa: E402
from build_plan import plan  # noqa: E402
from project import catalogs  # noqa: E402

OUT = ROOT / "build/exp_r7/icf_z7"
LINK = DEV / "tools/msvc8-sp1/bin/link.exe"


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    modules, _ = catalogs()
    planned = plan(modules, "sp1")
    framework = next(m for m in planned if m.linked and m.output.name == "framework")
    reimu = next(m for m in planned if m.output.name == "fighters")
    flags, link = ltcg_flags("framework")
    work = OUT / "fw"
    work.mkdir(exist_ok=True)
    objects = []
    for source in framework.linked:
        obj = work / source.with_suffix(".obj").name
        if not obj.exists():
            run(str(DEV / "msvc-in-container.sh"), "sp1", *flags_for("framework"), "/GL", "/Z7", "/c",
                "/I" + windows(ROOT / "src"), "/Fo" + windows(obj), windows(compiler_source(source, work)),
                log=work / (source.stem + ".log"))
        objects.append(obj)
    native = OUT / "framework_z7_ltcg.obj"
    if not native.exists():
        run(str(DEV / "run-wine-qemu.sh"), "env", "WINEDEBUG=-all", "wine", str(LINK), "/NOLOGO", "/LTCG", "/DLL",
            *link, "/OUT:" + windows(OUT / "fw.dll"), "/LTCGOUT:" + windows(native),
            *[windows(o) for o in objects], log=OUT / "ltcg.log")
    # a second /Z7 native (text) to test native-vs-native folding under /DEBUG
    text = next(m for m in planned if m.linked and m.output.name == "text")
    tflags, tlink = ltcg_flags("text")
    twork = OUT / "text"
    twork.mkdir(exist_ok=True)
    tobjs = []
    for source in text.linked:
        obj = twork / source.with_suffix(".obj").name
        if not obj.exists():
            run(str(DEV / "msvc-in-container.sh"), "sp1", *flags_for("text"), "/GL", "/Z7", "/c",
                "/I" + windows(ROOT / "src"), "/Fo" + windows(obj), windows(compiler_source(source, twork)),
                log=twork / (source.stem + ".log"))
        tobjs.append(obj)
    text_native = OUT / "text_z7_ltcg.obj"
    if not text_native.exists():
        run(str(DEV / "run-wine-qemu.sh"), "env", "WINEDEBUG=-all", "wine", str(LINK), "/NOLOGO", "/LTCG", "/DLL",
            *tlink, "/OUT:" + windows(OUT / "text.dll"), "/LTCGOUT:" + windows(text_native),
            *[windows(o) for o in tobjs], log=OUT / "ltcg_text.log")
    reimu_src = next(s for s in reimu.regular if s.stem == "reimu")
    reimu_z7 = OUT / "reimu_z7.obj"
    if not reimu_z7.exists():
        run(str(DEV / "msvc-in-container.sh"), "sp1", *flags_for("fighters"), "/Z7", "/c",
            "/I" + windows(ROOT / "src"), "/Fo" + windows(reimu_z7), windows(compiler_source(reimu_src, OUT)),
            log=OUT / "reimu_z7.log")
    reimu_plain = reimu.output / reimu_src.with_suffix(".obj").name
    print("native", native.stat().st_size, "B;", len(objects), "GL objects")
    variants = {
        "h1_nonz7_native_vs_plain": (framework.ltcg_object, reimu_plain, []),
        "h2_z7_native_vs_plain": (native, reimu_plain, []),
        "h3_z7_native_vs_z7_plain": (native, reimu_z7, []),
        "h4_z7_native_vs_plain_nodebug": (native, reimu_plain, ["nodebug"]),
        "h5_z7_native_vs_z7_native": (native, text_native, []),
        "h6_z7_native_vs_nonz7_native": (native, text.ltcg_object, []),
        "h7_nonz7_native_vs_nonz7_native": (framework.ltcg_object, text.ltcg_object, []),
    }
    for name, (nat, plain, extra) in variants.items():
        options = ["/NOLOGO", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/FORCE:UNRESOLVED",
                   "/INCREMENTAL:NO", "/OPT:NOREF", "/OPT:ICF", "/MACHINE:X86", "/MAP:" + windows(OUT / f"{name}.map"),
                   "/OUT:" + windows(OUT / f"{name}.dll")]
        if "nodebug" not in extra:
            options.insert(1, "/DEBUG")
        with (OUT / f"{name}.log").open("wb") as log:
            subprocess.run([str(DEV / "run-wine-qemu.sh"), "env", "WINEDEBUG=-all", "wine", str(LINK), *options,
                            windows(nat), windows(plain)], stdout=log, stderr=subprocess.STDOUT, check=False)
        rows = [line for line in (OUT / f"{name}.map").read_text(errors="replace").splitlines()
                if "_Xran@?$vector@EV" in line or "_Xran@?$vector@PAVReimuObject" in line or "?_Tidy@?$list@IV" in line
                or "?_Tidy@?$list@PAVReimuObject" in line or "?_Ufill@?$vector@IV" in line or "?_Ufill@?$vector@PAVReimuObject" in line
                or "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z" in line
                or "??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ" in line]
        print(f"== {name}: {' /DEBUG' if 'nodebug' not in extra else 'no /DEBUG'}")
        for line in rows:
            parts = line.split()
            print(f"   {parts[2]} {parts[-1]:24s} {parts[1][:70]}")
    subprocess.run(["pkill", "-9", "-x", "mspdbsrv.exe"], check=False)


if __name__ == "__main__":
    main()
