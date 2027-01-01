#!/usr/bin/env python3
"""Archivo de la placa K10. Version corta de scripts/build-a04br3-board.py (mouseos/UniXNU-a04br3): solo el gancho y el llavero sustituto."""
import json, shutil, struct, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
KIT = ROOT / 'kits/k10'
out = ROOT / 'build/k10-board'; out.mkdir(parents=True, exist_ok=True)
rec = json.loads((ROOT / 'build/xnu/ios-obj/DEVELOPMENT_ARM64_BCM2837/iokit/DEVELOPMENT/IOPlatformExpert.cpo.json').read_text().strip().rstrip(','))

def compila(src):
    dst = out / (src.stem + '.o'); a = rec['arguments']; c, i = [], 0
    while i < len(a):
        v = a[i]
        if v == rec['file']: c.append(str(src))
        elif v in ('-o', '-MF', '-MT', '-MJ'):
            if v == '-o': c += ['-o', str(dst)]
            i += 1
        elif v == '-Xclang' and a[i + 1].startswith('-W'): i += 1
        elif not v.startswith('-W'): c.append(v)
        i += 1
    c += ['-Wall', '-Wextra', '-Wno-unused-parameter', '-Wno-c99-designator', '-Wno-reorder-init-list', '-Wno-deprecated-enum-enum-conversion',
          '-I', str(ROOT / '.cache/xnu-work/osfmk')]
    r = subprocess.run(c, cwd=rec['directory'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if r.returncode: raise SystemExit(r.stdout[-3500:])
    if struct.unpack_from('<4I', dst.read_bytes()) != (0xfeedfacf, 0x100000c, 0, 1): raise SystemExit(f'{dst}: formato inesperado')
    return dst

def texto(p):
    sys.path.insert(0, str(ROOT / 'kits/NativePrelink'))
    from native_prelink import macho
    d = p.read_bytes(); s = next(s for g in macho(d)['segments'] for s in g['sections'] if s['name'] == '__text')
    return d[s['fileoff']:s['fileoff'] + s['size']]

objs = [compila(KIT / n) for n in ('K10Board.cpp', 'KeyStoreProbe.cpp')]
# El inicializador de NativeKeyStoreEvents se ejecuta tarde, desde KeyStoreProbe.cpp; las instrucciones no cambian.
ev = ROOT / 'build/native-keystore-events/NativeKeyStoreEvents.o'; late = out / 'NativeKeyStoreEvents.late.o'
oc = Path(subprocess.run(['brew', '--prefix', 'llvm'], capture_output=True, text=True).stdout.strip()) / 'bin/llvm-objcopy'
oc = str(oc) if oc.is_file() else shutil.which('llvm-objcopy')
subprocess.run([oc, '--remove-section=__DATA,__mod_init_func', '--globalize-symbol=__GLOBAL__sub_I_NativeKeyStoreEvents.cpp', str(ev), str(late)], check=True)
if texto(ev) != texto(late): raise SystemExit('cambiaron las instrucciones del llavero')
lib = out / 'libK10Board.a'; lib.unlink(missing_ok=True)
subprocess.run(['xcrun', 'ar', 'rcs', str(lib), *map(str, objs), str(late)], check=True)
print('placa K10:', lib)
