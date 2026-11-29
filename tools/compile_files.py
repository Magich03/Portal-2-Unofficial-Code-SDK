"""Compile selected source files of a generated game project (no link).

Usage: python compile_files.py client|server FILE [FILE...]
FILE paths are relative to src/. Errors are printed; the full log is in
build/logs/compile-<side>.log.
"""
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MSBUILD = r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe'


def main():
    side, files = sys.argv[1], sys.argv[2:]
    project = ROOT / f'src/game/{side}/{side}_portal2.vcxproj'
    # SelectedFiles must match the project's Include attributes exactly.
    includes = re.findall(r'<ClCompile Include="([^"]+)"', project.read_text(encoding='utf-8-sig'))
    rel = []
    for f in files:
        target = (ROOT / 'src' / f).resolve()
        match = [i for i in includes if (project.parent / i).resolve() == target]
        if not match:
            sys.exit(f'{f} is not in {project.name}')
        rel.append(match[0])
    env = {k.upper(): v for k, v in os.environ.items()}
    env['_CL_'] = ' /WX- /Od /Ob0'
    log = ROOT / f'build/logs/compile-{side}.log'
    with log.open('w', encoding='utf-8') as out:
        r = subprocess.run([MSBUILD, str(project), '/t:ClCompile', '/p:SelectedFiles=' + '%3B'.join(rel),
                            '/p:Configuration=Release', '/p:Platform=Win32', '/p:PlatformToolset=v143',
                            '/p:WindowsTargetPlatformVersion=10.0.26100.0', '/verbosity:minimal', '/nologo'],
                           env=env, stdout=out, stderr=subprocess.STDOUT)
    errors = [l for l in log.read_text(encoding='utf-8', errors='replace').splitlines() if re.search(r'\berror\b', l)]
    for l in errors[:int(os.environ.get('MAXERR', '60'))]:
        print(re.sub(r'\s*\[[^\]]*\.vcxproj\]$', '', l.replace(str(ROOT / 'src') + '\\', '')))
    print(f'{len(errors)} error lines, exit {r.returncode}')
    sys.exit(r.returncode)


if __name__ == '__main__':
    main()
