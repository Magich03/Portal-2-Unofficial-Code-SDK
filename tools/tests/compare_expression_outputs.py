"""Compare source and legacy expression evaluators in separate processes."""
import argparse
import hashlib
import json
import os
import math
import struct
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
KINDS = ('eval\t', 'vars\t', 'assigned\t', 'bound\t', 'api\t')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime-dir', type=Path, required=True)
    parser.add_argument('--reference-runtime-dir', type=Path, required=True)
    parser.add_argument('--candidate', type=Path)
    parser.add_argument('--reference', type=Path)
    args = parser.parse_args()
    if os.name == 'nt':
        import ctypes
        ctypes.windll.kernel32.SetErrorMode(0x0001 | 0x0002 | 0x8000)
    runs = {}
    for name, runtime in [('candidate', args.runtime_dir), ('reference', args.reference_runtime_dir)]:
        exe = (getattr(args, name) or ROOT / f'build/cmake/windows-x86/bin/RelWithDebInfo/expression_{name}_probe.exe').resolve()
        env = {k.upper(): v for k, v in os.environ.items()}
        env['PATH'] = str(runtime.resolve()) + os.pathsep + env.get('PATH', '')
        result = subprocess.run([str(exe)], env=env, capture_output=True, text=True, timeout=30)
        output = ROOT / f'evidence/expression-{name}-output.tsv'
        output.write_text(result.stdout, encoding='utf-8')
        runs[name] = dict(returncode=result.returncode, stderr=result.stderr,
            executable=str(exe), executable_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
            runtime=str(runtime.resolve()),
            records=[line for line in result.stdout.splitlines() if line.startswith(KINDS)])
    a, b = runs['candidate']['records'], runs['reference']['records']
    differences, noise_deltas = [], []
    for i, (x, y) in enumerate(zip(a, b)):
        if x == y:
            continue
        ax, by = x.split('\t'), y.split('\t')
        # Noise is computed by separately validated source math primitives.
        # Preserve exact parse/status/name fields and bound the float result.
        accepted = False
        if len(ax) == len(by) and ax[:3] == by[:3] and ax[0] in ('eval', 'bound') and ax[1].startswith('noise('):
            numeric = (3, 4) if ax[0] == 'eval' else (3,)
            delta = []
            for column in numeric:
                av = struct.unpack('<f', bytes.fromhex(ax[column])[::-1])[0]
                bv = struct.unpack('<f', bytes.fromhex(by[column])[::-1])[0]
                delta.append(abs(av-bv) if math.isfinite(av) and math.isfinite(bv) else float('inf'))
            accepted = max(delta) <= 1e-6 and all(ax[j] == by[j] for j in range(len(ax)) if j not in numeric)
            if accepted:
                noise_deltas.extend(delta)
        if not accepted:
            differences.append({'row': i, 'candidate': x, 'reference': y})
    record_counts = {name: {kind.rstrip('\t'): sum(row.startswith(kind) for row in run['records'])
                           for kind in KINDS} for name, run in runs.items()}
    expected_counts = {'eval': 1602, 'vars': 1602, 'assigned': 1602, 'bound': 1602, 'api': 13}
    passed = len(a) == len(b) and all(counts == expected_counts for counts in record_counts.values()) and not differences and all(
        run['returncode'] == 0 for run in runs.values())
    report = dict(passed=passed, runs=runs, differences=differences,
                  record_counts=record_counts, expected_counts=expected_counts,
                  noise_absolute_tolerance=1e-6, noise_max_delta=max(noise_deltas, default=0),
                  limitation='Legacy archive comparison; not a complete retail or cross-platform validation.')
    (ROOT / 'evidence/expression-source-validation.json').write_text(
        json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'{len(a)} candidate records, {len(b)} reference records; {len(differences)} differences.')
    for difference in differences[:12]:
        print(difference)
    raise SystemExit(0 if passed else 1)


if __name__ == '__main__':
    main()
