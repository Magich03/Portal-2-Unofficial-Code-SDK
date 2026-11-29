"""Compare enumeration-cache behavior across mutation, write and reopen."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference-runtime', type=Path, required=True)
    parser.add_argument('--native-runtime', type=Path, required=True)
    args = parser.parse_args()
    root = Path(tempfile.mkdtemp(prefix='vpk-mutation-', dir=ROOT/'build'))
    runs = {}
    diagnostics = [r"CDynamicFunction: Loading library 'Kernel32\.dll' \([0-9A-Fa-f]+\)",
                   r"CDynamicFunction: Lookup of 'TryEnterCriticalSection' in 'Kernel32\.dll': [0-9A-Fa-f]+",
                   r"CDynamicFunction: Closing library 'Kernel32\.dll' \([0-9A-Fa-f]+\)"]
    for variant in ('reference', 'native'):
        directory = root/variant
        directory.mkdir()
        runtime = getattr(args, variant+'_runtime')
        env = {k.upper(): v for k, v in os.environ.items()}
        env['PATH'] = str(runtime.resolve()) + os.pathsep + env.get('PATH', '')
        exe = ROOT/f'build/cmake/windows-x86/bin/RelWithDebInfo/vpk_{variant}_probe.exe'
        result = subprocess.run([str(exe), 'fixture', 'mutation'], cwd=directory,
                                env=env, capture_output=True, text=True, timeout=30)
        records = [line for line in result.stdout.splitlines()
                   if not any(re.fullmatch(pattern, line) for pattern in diagnostics)]
        runs[variant] = dict(returncode=result.returncode, stdout=result.stdout,
                             stderr=result.stderr, records=records,
                             exe_sha256=hashlib.sha256(exe.read_bytes()).hexdigest())
    reference, native = runs['reference'], runs['native']
    # Four stages, each with nine file-list and nine directory-list records.
    shape = len(reference['records']) == 79 and all(
        reference['records'].count(stage) == 1
        for stage in ('before', 'after', 'after-write', 'after-reopen'))
    passed = shape and all(r['returncode'] == 0 and not r['stderr'] for r in runs.values()) and native['records'] == reference['records']
    report = dict(passed=passed, directory=str(root), runs=runs,
                  scope='Preload-only embedded files; sorted enumeration before/after sibling and nested insertions, Write and reopen. Legacy behavior parity, not cache freshness policy.')
    (ROOT/'evidence/vpk-mutation-tests.json').write_text(json.dumps(report, indent=2)+'\n')
    print('VPK mutation parity:', passed, 'records:', len(reference['records']))
    if not passed:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
