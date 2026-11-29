"""Import user-supplied Portal 2 reference sources without replacing working code.

Original directories are read-only inputs. Existing snapshots must match; this
tool never overwrites a changed reference. It does not execute supplied scripts.
"""
import argparse
import hashlib
import json
import shutil
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE_EXTENSIONS = {
    '.h', '.cpp', '.c', '.inl', '.inc', '.asm', '.mm', '.fxc', '.vsh',
    '.psh', '.fp', '.vp', '.cg', '.vpc', '.vgc', '.def', '.rc', '.rc2',
    '.dlg', '.txt', '.mak', '.pl', '.bat', '.cmd', '.dsp', '.dsw', '.mdp',
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sdk', type=Path, required=True)
    parser.add_argument('--shaders', type=Path, required=True,
                        help='Directory containing the shader source files')
    args = parser.parse_args()
    sdk, shaders = args.sdk.resolve(strict=True), args.shaders.resolve(strict=True)
    destination = ROOT / 'src/third_party/portal2-reference'
    files, excluded, shader_comparison = [], [], []
    # Preflight the entire import before any writes.
    for source in sorted(sdk.rglob('*')):
        if not source.is_file():
            continue
        relative = source.relative_to(sdk)
        if source.suffix.lower() not in SOURCE_EXTENSIONS:
            excluded.append(relative.as_posix())
            continue
        sha = digest(source)
        target = destination / relative
        if target.exists() and digest(target) != sha:
            raise SystemExit(f'Reference conflict; preserved existing file: {target}')
        current = ROOT / 'src' / relative
        files.append(dict(path=relative.as_posix(), bytes=source.stat().st_size,
                          sha256=sha, current_source=('identical' if digest(current) == sha
                          else 'different') if current.is_file() else 'absent'))
    for source in sorted(shaders.rglob('*')):
        if not source.is_file():
            continue
        relative = source.relative_to(shaders)
        duplicate = sdk / 'materialsystem/stdshaders' / relative
        same = duplicate.is_file() and digest(source) == digest(duplicate)
        shader_comparison.append(dict(path=relative.as_posix(), sha256=digest(source),
                                      matches_sdk=same))
        if not same:
            raise SystemExit(f'Shader sources differ; review before importing: {relative}')
    for entry in files:
        source, target = sdk / entry['path'], destination / entry['path']
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists():
            shutil.copy2(source, target)
        if digest(target) != entry['sha256']:
            raise SystemExit(f'Copy verification failed: {target}')
    report = dict(timestamp_utc=datetime.now(timezone.utc).isoformat(),
                  sdk_source=str(sdk), shader_source=str(shaders),
                  destination=str(destination), files=files, excluded=excluded,
                  shader_comparison=shader_comparison,
                  compiled_into_game=False,
                  provenance='User-supplied local files; upstream revision and license not established.')
    output = ROOT / 'evidence/user-portal2-source-import.json'
    output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Verified {len(files)} source files; excluded {len(excluded)} non-source files.')
    print(f'{len(shader_comparison)} separate shader files match the SDK copy exactly.')
    print(f'Manifest: {output}')


if __name__ == '__main__':
    main()
