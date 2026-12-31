"""Round 3 experiment: a true /LTCG final link of every GL group.

usage: PYTHONPATH=tools python3 build/exp_r3/ltcglink.py <outdir> [--no-order]
"""
import hashlib, shutil, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, 'tools')
from application_inputs import prepare
from build import compiler_source, flags_for, ltcg_flags, windows
from build_plan import plan
from project import CONFIG, DEV, ROOT, catalogs
from resources import build as build_resources, ICON_SHA256

out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
work = out / 'inputs'
shutil.rmtree(work, ignore_errors=True)
work.mkdir(parents=True, exist_ok=True)
shutil.rmtree(out / 'evidence', ignore_errors=True)
for stale in ('th123.exe', 'th123.map', 'th123.pdb'):
    (out / stale).unlink(missing_ok=True)
no_order = '--no-order' in sys.argv
all_includes = '--includes' in sys.argv
version = 'sp1'
inp = prepare(version, ROOT / 'config/verified.json', work)
modules, _ = catalogs()
gl_objects = []
roots = []
for module in plan(modules, version):
    if not module.linked:
        continue
    roots += [flag for flag in ltcg_flags(module.output.name)[1] if flag.startswith('/INCLUDE:')]
    dest = out / 'gl' / module.output.name
    dest.mkdir(parents=True, exist_ok=True)
    inputs = [compiler_source(s, dest) for s in module.linked]
    if (dest / 'done').exists() and len(list(dest.glob('*.obj'))) == len(inputs):
        print(f'{module.output.name}: reusing {len(inputs)} GL objects', flush=True)
        gl_objects += sorted(dest.glob('*.obj'))
        continue
    flags = flags_for(module.output.name) + ['/GL', '/c']
    cmd = [str(DEV / 'msvc-in-container.sh'), version, '/nologo', *flags,
           '/I' + windows(ROOT / 'src'), '/Fo' + windows(dest) + '\\', *map(windows, inputs)]
    t = time.time()
    log = dest / 'cl.log'
    with open(log, 'wb') as stream:
        r = subprocess.run(cmd, stdout=stream, stderr=subprocess.STDOUT, env={**__import__('os').environ, 'WINEDEBUG': '-all'})
    objs = sorted(dest.glob('*.obj'))
    print(f'{module.output.name}: cl exit {r.returncode}, {len(objs)} GL objects, {time.time()-t:.0f}s', flush=True)
    if r.returncode or len(objs) != len(inputs):
        print(log.read_text(encoding='cp932', errors='replace')[-2000:]); sys.exit(1)
    (dest / 'done').write_text('ok\n')
    gl_objects += objs
gl_by_module = {}
for module in plan(modules, version):
    if module.linked:
        gl_by_module[module.ltcg_object.name] = sorted((out / 'gl' / module.output.name).glob('*.obj'))
natives = {p for p in inp.objects if p.name.endswith('_ltcg.obj')}
# Each group's GL objects take the place of its native object in the reviewed order.
ordered = []
for p in inp.link_objects():
    ordered += gl_by_module.get(p.name, [p])
normal = [p for p in inp.objects if p not in natives]
icon = (ROOT / 'build/resources/th123.ico').read_bytes()
assert hashlib.sha256(icon).hexdigest() == ICON_SHA256
build_resources(icon, work)
resource = work / 'resources.obj'
cvtres = DEV / 'tools/msvc8-rtm/bin/cvtres.exe'
subprocess.run([str(DEV / 'wine-qemu-loader.sh'), str(cvtres), '/NOLOGO', '/MACHINE:X86', '/READONLY',
                '/OUT:' + windows(resource), windows(work / 'th123.res')], check=True)
linker = DEV / f'tools/msvc8-{version}/bin/link.exe'
archive = inp.matcher.build(work, linker)
order = out / 'text.order'
inp.layout.ordered.write_order(order)
names = [l.strip() for l in order.read_text(encoding='ascii').splitlines() if l.strip()]
includes = ['/INCLUDE:' + n for n in names] if all_includes else roots
files = [*inp.sdk.objects, *ordered, resource,
         *[lib.path for lib in inp.libraries], archive, *inp.sdk.libraries]
exe = out / 'th123.exe'; map_path = out / 'th123.map'
args = ['/NOLOGO', '/SUBSYSTEM:WINDOWS', '/MACHINE:X86', '/INCREMENTAL:NO', '/LTCG',
        '/OPT:REF', '/OPT:ICF', '/NODEFAULTLIB', '/RELEASE',
        *([] if no_order else [f'/ORDER:@"{windows(order)}"']),
        *includes, f'/OUT:"{windows(exe)}"', f'/MAP:"{windows(map_path)}"',
        *(f'"{windows(p)}"' for p in files)]
rsp = out / 'th123.rsp'; rsp.write_text('\n'.join(args) + '\n', encoding='ascii')
log = out / 'link.log'
with open(log, 'wb') as stream:
    r = subprocess.run([str(DEV / 'wine-qemu-loader.sh'), str(linker), '@' + windows(rsp)],
                       stdout=stream, stderr=subprocess.STDOUT, env={**__import__('os').environ, 'WINEDEBUG': '-all'})
text = log.read_text(encoding='cp932', errors='replace')
print('link exit', r.returncode, 'errors', text.count('error LNK'), 'warnings', text.count('warning LNK'),
      'LNK4037', text.count('LNK4037'))
for line in text.splitlines():
    if 'error' in line: print('  ', line[:160])
print('GL objects', len(gl_objects), 'normal objects', len(normal), 'natives replaced', len(natives))
print('size', exe.stat().st_size if exe.exists() else 'missing',
      hashlib.sha256(exe.read_bytes()).hexdigest() if exe.exists() else '')
