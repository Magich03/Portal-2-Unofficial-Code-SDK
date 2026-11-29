"""Generate and build the Portal 2 SDK with CMake and Visual Studio 2022."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build/cmake/windows-x86'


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
    parser.add_argument('--target', choices=['client', 'server', 'both'], default='both')
    parser.add_argument('--configuration', choices=['Debug', 'Release', 'RelWithDebInfo'], default='RelWithDebInfo')
    parser.add_argument('--fast-dev', action='store_true', help='Disable optimization for game DLLs')
    parser.add_argument('--rebuild', action='store_true', help='Rebuild selected targets and verify fresh DLL/PDB outputs')
    parser.add_argument('--toolset', choices=['v143'], help='Optional explicit VS 2022 toolset')
    parser.add_argument('--sdk', help='Optional installed Windows SDK version')
    args = parser.parse_args()
    logs = ROOT / 'build/logs'
    logs.mkdir(parents=True, exist_ok=True)
    env = {key.upper(): value for key, value in os.environ.items()}
    env['MSBUILDDISABLENODEREUSE'] = '1'
    configure = ['cmake', '--preset', 'windows-x86',
                 '-DPORTAL2_FAST_DEV=' + ('ON' if args.fast_dev else 'OFF')]
    if args.toolset:
        configure += ['-T', args.toolset]
    if args.sdk:
        configure += ['-DCMAKE_SYSTEM_VERSION=' + args.sdk]
    run(configure, logs / 'generate.log', env)
    solution = BUILD / 'Portal2SDK.sln'
    if not solution.is_file():
        raise SystemExit(f'CMake did not produce {solution}')
    print(f'Solution: {solution}')
    if args.generate_only:
        return
    targets = ['client', 'server'] if args.target == 'both' else [args.target]
    started = time.time_ns()
    command = ['cmake', '--build', str(BUILD), '--config', args.configuration,
               '--target', *targets, '--parallel', '2', '--', '/nr:false']
    if args.rebuild:
        command += ['/t:Rebuild']
    run(command, logs / 'game-build.log', env)
    artifacts = []
    for target in targets:
        for suffix in ('.dll', '.pdb'):
            path = BUILD / 'bin' / args.configuration / (target + suffix)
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
    (ROOT / 'build/game-build.json').write_text(json.dumps({
        'configuration': args.configuration, 'artifacts': artifacts,
        'runtime_tested': False, 'deployed': False}, indent=2), encoding='utf-8')
    print('Build outputs verified. Deployment and runtime validation are separate steps.')


if __name__ == '__main__':
    main()
