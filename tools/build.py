"""Generate and build the Portal 2 SDK with CMake and modern Visual Studio."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]



def run(command, log, env):
    print(subprocess.list2cmdline([str(value) for value in command]), flush=True)
    with log.open('w', encoding='utf-8') as output:
        result = subprocess.run(command, cwd=ROOT, env=env, stdout=output, stderr=subprocess.STDOUT)
    if result.returncode:
        print(log.read_text(encoding='utf-8', errors='replace')[-6000:])
        raise SystemExit(f'Failed ({result.returncode}). Full log: {log}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generate-only', action='store_true')
    parser.add_argument('--preset', choices=['auto', 'vs2022', 'vs2026', 'windows-x86'], default='auto')
    parser.add_argument('--target', choices=['client', 'server', 'both'], default='both')
    parser.add_argument('--configuration', choices=['Release', 'RelWithDebInfo'], default='Release')
    parser.add_argument('--fast-dev', action='store_true', help='Disable optimization for game DLLs')
    parser.add_argument('--rebuild', action='store_true', help='Rebuild selected targets and verify fresh DLL/PDB outputs')
    parser.add_argument('--toolset', choices=['v143'], help='Optional explicit VS 2022 toolset')
    parser.add_argument('--sdk', help='Optional installed Windows SDK version')
    args = parser.parse_args()
    preset = args.preset
    if preset == 'auto':
        vswhere = Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
        if not vswhere.is_file():
            raise SystemExit('Install Visual Studio 2022 or newer with Desktop development with C++.')
        result = subprocess.run([str(vswhere), '-latest', '-products', '*', '-requires',
                                 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationVersion'],
                                capture_output=True, text=True, check=True)
        version = result.stdout.strip()
        if not version:
            raise SystemExit('No supported Visual Studio C++ toolchain was found.')
        preset = 'vs2026' if int(version.split('.')[0]) >= 18 else 'vs2022'
    build = ROOT / ('build/cmake/windows-x86' if preset == 'windows-x86' else 'build/' + preset)
    logs = ROOT / 'build/logs'
    logs.mkdir(parents=True, exist_ok=True)
    env = {key.upper(): value for key, value in os.environ.items()}
    env['MSBUILDDISABLENODEREUSE'] = '1'
    configure = ['cmake', '--preset', preset,
                 '-DPORTAL2_FAST_DEV=' + ('ON' if args.fast_dev else 'OFF')]
    if args.toolset:
        configure += ['-T', args.toolset]
    if args.sdk:
        configure += ['-DCMAKE_SYSTEM_VERSION=' + args.sdk]
    run(configure, logs / 'generate.log', env)
    solution = build / 'Portal2SDK.sln'
    if not solution.is_file():
        solution = build / 'Portal2SDK.slnx'
    if not solution.is_file():
        raise SystemExit(f'CMake did not produce {solution}')
    print(f'Solution: {solution}')
    if args.generate_only:
        return
    targets = ['client', 'server'] if args.target == 'both' else [args.target]
    started = time.time_ns()
    command = ['cmake', '--build', str(build), '--config', args.configuration,
               '--target', *targets, '--parallel', '2', '--', '/nr:false']
    if args.rebuild:
        command += ['/t:Rebuild']
    run(command, logs / 'game-build.log', env)
    artifacts = []
    for target in targets:
        for suffix in ('.dll', '.pdb'):
            path = build / 'bin' / args.configuration / (target + suffix)
            if not path.is_file():
                raise SystemExit(f'Missing build output: {path}')
            stat = path.stat()
            fresh = stat.st_mtime_ns > started
            if args.rebuild and not fresh:
                raise SystemExit(f'Rebuild did not refresh {path}')
            artifacts.append({'path': str(path), 'mtime_ns': stat.st_mtime_ns,
                              'fresh': fresh, 'size': stat.st_size,
                              'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
            print(f'{path.name}: {"fresh" if fresh else "unchanged incremental output"}')
    deployed = all(
        (ROOT / 'game/portal2_native/bin' / Path(item['path']).name).is_file() and
        hashlib.sha256((ROOT / 'game/portal2_native/bin' / Path(item['path']).name).read_bytes()).hexdigest() == item['sha256']
        for item in artifacts)
    (ROOT / 'build/game-build.json').write_text(json.dumps({
        'configuration': args.configuration, 'artifacts': artifacts,
        'runtime_tested': False, 'deployed': deployed}, indent=2), encoding='utf-8')
    print('Build outputs verified. Deployed matching outputs: ' + str(deployed) + '. Gameplay still needs validation.')


if __name__ == '__main__':
    main()
