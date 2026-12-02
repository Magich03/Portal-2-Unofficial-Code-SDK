"""Generate x86 import libraries from the installed retail Portal 2 DLLs."""
import argparse
import os
import subprocess
import sys
from pathlib import Path

import pefile

ROOT = Path(__file__).resolve().parents[1]
def lib_exe():
    vswhere = Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
    install = subprocess.run([str(vswhere), '-latest', '-products', '*', '-requires',
                              'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'],
                             capture_output=True, text=True, check=True).stdout.strip()
    root = Path(install) / 'VC'
    version = (root / 'Auxiliary/Build/Microsoft.VCToolsVersion.default.txt').read_text().strip()
    result = root / 'Tools/MSVC' / version / 'bin/Hostx64/x86/lib.exe'
    if not result.is_file():
        raise SystemExit('Install the Visual Studio C++ toolchain first.')
    return result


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
