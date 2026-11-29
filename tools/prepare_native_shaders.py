"""Generate native shader combo headers in the build tree, without publishing.

Uses the supplied fxc_prep.pl directly: CRC32 and the legacy nmake/publishing
scripts are unnecessary for C++ include generation. Bytecode is a separate step.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / 'src/third_party/portal2-reference'


def entries(directory, lists):
    result = {}
    assembly = []
    for name in lists:
        for line in (directory / (name + '.txt')).read_text().splitlines():
            line = line.split('//', 1)[0].strip()
            if not line:
                continue
            if re.fullmatch(r'[A-Za-z0-9_]+\.(?:vsh|psh)', line, re.I):
                assembly.append(line)
                continue
            if not re.fullmatch(r'[A-Za-z0-9_]+\.fxc(?:-----[A-Za-z0-9_]+)?', line):
                raise ValueError(f'Unsupported shader-list entry in {name}: {line}')
            source, _, alias = line.partition('-----')
            base = alias or Path(source).stem
            # The supplied buildallshaders batch selects DIRECTX_FORCE_MODEL=30
            # for this list; filenames deliberately retain their older suffixes.
            if name == 'stdshader_dx9_30':
                targets = [re.sub(r'_ps(?:2x|20b|20)$', '_ps30',
                           re.sub(r'_vs(?:20|xx)$', '_vs30', base, flags=re.I), flags=re.I)]
            else:
                targets = ([base.replace('_ps2x', '_ps20'), base.replace('_ps2x', '_ps20b')]
                           if '_ps2x' in base else [base.replace('_vsxx', '_vs20')])
            for target in targets:
                if target in result and result[target] != source:
                    raise ValueError(f'Conflicting shader target: {target}')
                result[target] = source
    return result, assembly


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--perl', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--list-headers', action='store_true', help='Print generated header paths for CMake without writing files')
    parser.add_argument('--lists', nargs='+', default=['stdshader_dx9_20b', 'stdshader_dx9_30', 'stdshader_dx9_20b_new'])
    args = parser.parse_args()
    output = args.output.resolve()
    if not output.is_relative_to((ROOT / 'build').resolve()):
        raise SystemExit('Shader preparation output must be inside this SDK build directory.')
    source = REFERENCE / 'materialsystem/stdshaders'
    shaders, assembly = entries(source, args.lists)
    if args.list_headers:
        print(json.dumps(['fxctmp9_tmp/' + target + '.inc' for target in shaders] +
                         ['vshtmp9_tmp/' + Path(s).stem + '.inc' for s in assembly if s.lower().endswith('.vsh')]))
        return
    missing = sorted({v for v in shaders.values() if not (source / v).is_file()})
    if missing:
        raise SystemExit('Missing shader sources: ' + ', '.join(missing))
    output.mkdir(parents=True, exist_ok=True)
    # Stage inputs rather than letting generators write beside reference sources.
    for path in source.iterdir():
        if path.is_file() and path.suffix.lower() in {'.fxc', '.h', '.vsh', '.psh'}:
            shutil.copy2(path, output / path.name)
    env = {key.upper(): value for key, value in os.environ.items()}
    env.pop('DIRECTX_FORCE_MODEL', None)
    env['DYNAMIC_SHADERS'] = '0'
    env['VALVE_NO_AUTO_P4_SHADERS'] = '1'
    manifest = []
    prep = REFERENCE / 'devtools/bin/fxc_prep.pl'
    with (output / 'prepare.log').open('w', encoding='utf-8') as log:
        for index, (target, shader) in enumerate(shaders.items(), 1):
            include = output / 'fxctmp9_tmp' / (target + '.inc')
            # A stale output must never count as a successful generation.
            if include.exists():
                include.unlink()
            command = [str(args.perl.resolve()), '-I', prep.parent.as_posix(),
                       prep.as_posix(), '-novcs', shader + '-----' + target]
            result = subprocess.run(command, cwd=output, env=env, stdout=log, stderr=subprocess.STDOUT)
            if result.returncode or not include.is_file() or not include.stat().st_size:
                raise SystemExit(f'Failed generating {target}; see {output / "prepare.log"}')
            manifest.append(dict(source=shader, target=target,
                                 sha256=hashlib.sha256(include.read_bytes()).hexdigest()))
            if index % 25 == 0:
                print(f'Generated {index}/{len(shaders)} combo headers', flush=True)
        for shader in assembly:
            if not shader.lower().endswith('.vsh'):
                continue
            include = output / 'vshtmp9_tmp' / (Path(shader).stem + '.inc')
            if include.exists():
                include.unlink()
            command = [str(args.perl.resolve()), '-I', prep.parent.as_posix(),
                       (ROOT / 'tools/shaders/vsh_prep.pl').as_posix(), '-novcs',
                       '-source', REFERENCE.as_posix(), shader]
            result = subprocess.run(command, cwd=output, env=env, stdout=log, stderr=subprocess.STDOUT)
            if result.returncode or not include.is_file() or not include.stat().st_size:
                raise SystemExit(f'Failed generating {shader}; see {output / "prepare.log"}')
            manifest.append(dict(source=shader, target=Path(shader).stem,
                                 sha256=hashlib.sha256(include.read_bytes()).hexdigest()))
    (output / 'manifest.json').write_text(json.dumps(dict(lists=args.lists,
        generator=str(prep), outputs=manifest, pending_assembly_shaders=assembly,
        bytecode_generated=False), indent=2) + '\n')
    print(f'Generated {len(manifest)} combo headers; no game files published.')


if __name__ == '__main__':
    main()
