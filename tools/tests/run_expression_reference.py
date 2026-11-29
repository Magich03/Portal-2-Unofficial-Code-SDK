"""Record archived evaluator behavior; this is not a source implementation test."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime-dir', type=Path, required=True,
                        help='Compatible 32-bit SDK runtime for the legacy archive oracle')
    args = parser.parse_args()
    runtime = args.runtime_dir.resolve()
    exe = ROOT / 'build/cmake/windows-x86/bin/RelWithDebInfo/expression_reference_probe.exe'
    if os.name == 'nt':
        import ctypes
        ctypes.windll.kernel32.SetErrorMode(0x0001 | 0x0002 | 0x8000)
    env = {k.upper(): v for k, v in os.environ.items()}
    env['PATH'] = str(runtime) + os.pathsep + env.get('PATH', '')
    result = subprocess.run([str(exe)], env=env, capture_output=True, text=True, timeout=30)
    output = ROOT / 'evidence/expression-reference-output.tsv'
    output.write_text(result.stdout, encoding='utf-8')
    rows = [line.split('\t') for line in result.stdout.splitlines()]
    groups = {kind: [r for r in rows if r[0] == kind] for kind in ('eval', 'vars', 'bound')}
    valid = result.returncode == 0 and len(groups['eval']) >= 60 and all(
        len(group) == len(groups['eval']) for group in groups.values())
    report = {
        'returncode': result.returncode, 'stderr': result.stderr,
        'exe_sha256': digest(exe), 'runtime': str(runtime),
        'tier0_sha256': digest(runtime / 'tier0.dll'),
        'math_archive_sha256': digest(ROOT / 'src/lib/public/mathlib.lib'),
        'tier1_archive_sha256': digest(ROOT / 'src/lib/public/tier1.lib'),
        'public_header_sha256': digest(ROOT / 'src/public/mathlib/expressioncalculator.h'),
        'probe_source_sha256': digest(ROOT / 'tools/tests/expression_reference_probe.cpp'),
        'output_sha256': digest(output), 'output_lines': len(rows),
        'cases': len(groups['eval']), 'recording_valid': valid,
        'source_implementation_complete': False,
        'limitations': 'Characterization of the legacy SDK archive with a compatible runtime; not proof of retail Portal 2 behavior or a replacement implementation.'
    }
    (ROOT / 'evidence/expression-reference-probe.json').write_text(
        json.dumps(report, indent=2) + '\n', encoding='utf-8')
    if not valid:
        raise SystemExit(f'Incomplete oracle recording: exit={result.returncode}, rows={len(rows)}')
    print(f'Recorded {len(groups["eval"])} expressions, variable lists and bound evaluations.')


if __name__ == '__main__':
    main()
