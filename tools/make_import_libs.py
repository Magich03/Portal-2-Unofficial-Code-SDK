"""Generate x86 import libraries from the retail Portal 2 tier0/vstdlib DLLs.

The supplied lib/public/tier0.lib and vstdlib.lib describe Alien Swarm's
exports. Linking the native target against them can bind imports that the
Portal 2 DLLs do not export. This writes lib/portal2_native/{tier0,vstdlib}.lib.
"""
import argparse
import subprocess
import sys
from pathlib import Path

import pefile

ROOT = Path(__file__).resolve().parents[1]
MSVC = Path(r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC')

# Exports deliberately left out so the game DLL's own definition binds instead
# (src/game/shared/portal2_native/native_keyvalues.cpp).
LOCAL = {'vstdlib': {'KeyValuesSystem'}}


def lib_exe():
    for v in sorted(MSVC.iterdir(), reverse=True):
        p = v / 'bin/Hostx64/x86/lib.exe'
        if p.is_file():
            return p
    raise SystemExit('lib.exe not found')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--game', default=r'D:\SteamLibrary\steamapps\common\Portal 2')
    a = ap.parse_args()
    out = ROOT / 'src/lib/portal2_native'
    out.mkdir(parents=True, exist_ok=True)
    for name in ('tier0', 'vstdlib'):
        dll = Path(a.game) / 'bin' / f'{name}.dll'
        pe = pefile.PE(str(dll), fast_load=True)
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
        lines = [f'LIBRARY {name}.dll', 'EXPORTS']
        for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if not e.name:
                continue
            sym = e.name.decode()
            if sym in LOCAL.get(name, ()):
                continue
            sec = pe.get_section_by_rva(e.address)
            data = sec is not None and not (sec.Characteristics & 0x20000000)
            lines.append(f'  {sym}{" DATA" if data else ""}')
        df = out / f'{name}.def'
        df.write_text('\n'.join(lines) + '\n', encoding='ascii')
        r = subprocess.run([str(lib_exe()), '/nologo', '/machine:x86', f'/def:{df}', f'/out:{out / (name + ".lib")}'],
                           capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
        print(f'{name}.lib: {len(lines) - 2} exports from {dll}')


if __name__ == '__main__':
    main()
