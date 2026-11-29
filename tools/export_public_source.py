"""Export the public source tree of the Portal 2 SDK.

The development workspace holds build output, test saves, analysis data and
private reference material that must not be published. This tool copies only:

  - every file under the project that the compiler or linker read during a
    complete build (taken from the MSBuild *.read.*.tlog files of a build
    directory, so the source set is exact rather than guessed),
  - every source of every CMake target, including targets excluded from the
    default build (CMake File API codemodel of the same build directory),
  - the build system, build-time scripts, test sources, documentation and
    license notices,
  - the test mod skeleton and the P2ASW content folder.

Never exported: build output, the private Portal 2 reference sources
(src/third_party/portal2-reference), evidence and analysis data, staged game
DLLs, saves, logs, and the historical VPC project files.

Usage (the build directory needs a codemodel query before configuring:
create an empty build/vs2022/.cmake/api/v1/query/codemodel-v2 file):
  cmake --preset vs2022 && cmake --build --preset vs2022-release
  python tools/export_public_source.py [--build build/vs2022] [--out ../portal2-sdk-public]
"""
import argparse
import fnmatch
import os
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# Always exported, relative to ROOT (globs).
ALWAYS = [
    '.gitignore', 'CMakeLists.txt', 'CMakePresets.json', 'LICENSE.txt', 'THIRD_PARTY_NOTICES.txt',
    'thirdpartylegalnotices.txt', 'README.md', 'Open-Portal2SDK.cmd',
    'cmake/**', 'src/**/CMakeLists.txt', 'src/**/*.cmake',
    'src/third_party/libjpeg-turbo/**', 'src/third_party/icbc/**', 'src/third_party/valve-source-sdk-2013/**',
    'tools/tests/**', 'tools/Open-Portal2SDK.ps1', 'tools/export_public_source.py',
    'tools/gen_adapters.py', 'tools/adapter_manual.py', 'tools/retail_insertions.json',
    'tools/make_import_libs.py', 'tools/prepare_native_shaders.py', 'tools/make_content_mount.py',
    'tools/sync_retail_sound_scripts.py', 'tools/strip_debug_env.py', 'tools/resolve_portal2_native.py',
    'src/particles/**', 'src/shaders/**', 'src/lib/public/tier0.lib', 'src/lib/public/vstdlib.lib',
    'docs/*.md',
    'game/portal2_native/gameinfo.txt', 'game/portal2_native/cfg/**', 'game/portal2_native/resource/**',
    'game/portal2asw/**',
]

# Never exported, even when read by the build (globs, matched case-insensitively).
NEVER = [
    'build/**', 'evidence/**', 'mathlib-test-results/**', 'work/**', 'utils/**',
    'src/third_party/portal2-reference/**',
    'docs/portal2-reference-sources.md',
    'game/portal2asw/bin/**', 'game/portal2asw_content/**',
    '**/Release_*/**', '**/Debug_*/**', '**/*.vcxproj', '**/*.vcxproj.*', '**/*.vpc_crc',
    '**/*.sln', '**/*.log', '**/*.obj', '**/*.pdb', '**/*.ilk', '**/*.exp', '**/*.zip',
    '**/__pycache__/**', '**/*.pyc',
]


def matches(rel, patterns):
    rel = rel.replace('\\', '/').lower()
    for pat in patterns:
        pat = pat.lower()
        if fnmatch.fnmatch(rel, pat):
            return True
        if pat.endswith('/**') and (rel + '/').startswith(pat[:-2]):
            return True
        if pat.startswith('**/') and fnmatch.fnmatch(rel.rsplit('/', 1)[-1], pat[3:]):
            return True
        if pat.startswith('**/') and pat.endswith('/**'):
            part = pat[3:-3]
            if any(fnmatch.fnmatch(seg, part) for seg in rel.split('/')[:-1]):
                return True
    return False


def tlog_reads(build_dir):
    """Upper-case absolute paths of every file the build tools read."""
    reads = set()
    for tlog in Path(build_dir).rglob('*.read.*.tlog'):
        data = tlog.read_bytes()
        text = data.decode('utf-16') if data[:2] in (b'\xff\xfe', b'\xfe\xff') else data.decode('utf-8', 'replace')
        for line in text.splitlines():
            line = line.strip().lstrip('^')
            for part in line.split('|'):
                if part:
                    reads.add(os.path.normcase(os.path.abspath(part)))
    return reads


def target_sources(build_dir):
    """Absolute paths of every source of every CMake target, including targets
    excluded from the default build (CMake File API codemodel)."""
    import json
    reply = Path(build_dir) / '.cmake/api/v1/reply'
    paths = set()
    for target in reply.glob('target-*.json'):
        data = json.loads(target.read_text(encoding='utf-8'))
        for src in data.get('sources', []):
            p = Path(src['path'])
            if not p.is_absolute():
                p = ROOT / p
            paths.add(os.path.normcase(os.path.abspath(p)))
    return paths


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', type=Path, default=ROOT / 'build/vs2022', help='a completely built CMake build directory')
    ap.add_argument('--out', type=Path, default=ROOT.parent / 'portal2-sdk-public')
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()

    reads = tlog_reads(args.build)
    if not reads:
        raise SystemExit(f'No *.read.*.tlog files under {args.build}: build it first.')
    sources = target_sources(args.build)
    if not sources:
        raise SystemExit(f'No CMake File API codemodel under {args.build}: add the query file and reconfigure.')
    reads |= sources

    selected = set()
    for dirpath, dirnames, filenames in os.walk(ROOT):
        rel_dir = os.path.relpath(dirpath, ROOT).replace('\\', '/')
        if rel_dir == '.':
            rel_dir = ''
        # Prune directories that are never exported.
        dirnames[:] = [d for d in dirnames if not matches(f'{rel_dir}/{d}/x'.lstrip('/'), NEVER)]
        for name in filenames:
            rel = f'{rel_dir}/{name}'.lstrip('/')
            if matches(rel, NEVER):
                continue
            path = os.path.normcase(os.path.abspath(os.path.join(dirpath, name)))
            if path in reads or matches(rel, ALWAYS):
                selected.add(rel)

    total = sum((ROOT / r).stat().st_size for r in selected)
    print(f'{len(selected)} files, {total / 1048576:.1f} MiB -> {args.out}')
    if args.dry_run:
        for rel in sorted(selected):
            print(rel)
        return
    if args.out.exists():
        raise SystemExit(f'{args.out} exists; remove it or choose another --out')
    for rel in sorted(selected):
        dst = args.out / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / rel, dst)
    print('done')


if __name__ == '__main__':
    main()
