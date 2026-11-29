"""Record decomposition order and verify independent area/convexity invariants."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime-dir', type=Path, required=True)
    parser.add_argument('--candidate', type=Path,
                        help='Compare a source driver using the legacy step against the full legacy API')
    parser.add_argument('--native', action='store_true', help='Candidate provides both decomposition APIs from source')
    args = parser.parse_args()
    exe = ROOT/'build/cmake/windows-x86/bin/RelWithDebInfo/polygon_decompose_reference_probe.exe'
    env = {k.upper(): v for k, v in os.environ.items()}
    env['PATH'] = str(args.runtime_dir.resolve()) + os.pathsep + env.get('PATH', '')
    result = subprocess.run([str(exe)], cwd=ROOT, env=env,
                            capture_output=True, text=True, timeout=30)
    lines = result.stdout.splitlines()
    cases = [line for line in lines if line.startswith('case ')]
    results = [line for line in lines if line.startswith('result ')]
    passed = (result.returncode == 0 and not result.stderr and 'passed' in lines
              and cases == [f'case {shape} {steps}' for shape in range(6) for steps in range(2)]
              and len(results) == 12)
    report = dict(passed=passed, returncode=result.returncode,
                  stdout=result.stdout, stderr=result.stderr, cases=cases, results=results,
                  executable=str(exe), exe_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
                  scope='Six clockwise planar shapes, one counterclockwise rectangular hole; full and step APIs; independent signed-area, convexity and index checks.',
                  limitations='Legacy reference behavior only; source decomposition is not yet implemented.')
    destination = ROOT/'evidence/polygon-decompose-reference.json'
    if args.candidate:
        candidate = args.candidate.resolve()
        tested = subprocess.run([str(candidate)], cwd=ROOT, env=env,
                                capture_output=True, text=True, timeout=30)
        passed = passed and tested.returncode == 0 and not tested.stderr and tested.stdout == result.stdout
        report.update(passed=passed, candidate=str(candidate),
                      candidate_sha256=hashlib.sha256(candidate.read_bytes()).hexdigest(),
                      candidate_returncode=tested.returncode, candidate_stdout=tested.stdout,
                      candidate_stderr=tested.stderr,
                      limitations='Source outer driver only; incremental decomposition still supplied by the legacy test oracle. No native full-decomposition claim.')
        destination = ROOT/'evidence/polygon-decompose-driver-validation.json'
        if args.native:
            report['limitations'] = 'Source full and step APIs tested on six fixtures only; broader topology and conditioning validation remain.'
            destination = ROOT/'evidence/polygon-decompose-native-validation.json'
    destination.write_text(json.dumps(report, indent=2)+'\n')
    print(result.stdout)
    print('Decomposition reference:', passed)
    if not passed:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
