"""Compare source TrackIR wrapper with the archive using a test-only driver."""
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT/'build/cmake/windows-x86'


def main():
    runs = {}
    base = ['layout 68 1', 'before 4', 'null-init 4', 'missing-init 4',
            'shutdown 0', 'after 4']
    expected = {
        'absent': base + ['unchanged 1'],
        'driver': base + ['call signature', 'driver-init 0', 'missing-export 4', 'call data',
                         'driver-data 0', 'packet 7 13 119 45.5 -3.5',
                         'call stop', 'call unregister', 'driver-shutdown 0']}
    rejection = base + ['call signature', 'rejected-init 4', 'rejected-data 4',
                        'rejected-shutdown 0', 'unchanged 1']
    for mode in ('bad-dll', 'bad-app', 'error'):
        expected[mode] = rejection
    repeat = expected['driver'].copy()
    index = repeat.index('missing-export 4')
    repeat[index:index] = ['call signature', 'repeat-init 0', 'failed-reinit 4']
    expected['repeat'] = repeat
    expected['init'] = ['call signature', 'call register 4660', 'call version',
                        'call request 119', 'call profile 7806', 'call cursor-stop',
                        'call start', 'simple-init 9', 'call stop', 'call unregister',
                        'simple-shutdown 0', 'registry-clean 1']
    expected['register-error'] = ['call signature', 'call register 4660', 'simple-init 7',
                                  'call stop', 'call unregister', 'simple-shutdown 0', 'registry-clean 1']
    for case in expected:
        runs[case] = {}
        for variant in ('reference', 'native'):
            exe = BUILD/f'bin/RelWithDebInfo/nps_{variant}_probe.exe'
            command = [str(exe)]
            env = {k.upper(): v for k, v in os.environ.items()}
            env.pop('P2_NPS_TEST_SIGNATURE', None)
            env.pop('P2_NPS_TEST_REGISTER', None)
            if case != 'absent':
                command.append(str(BUILD/('nps-full-fixture/RelWithDebInfo' if case in ('init', 'register-error') else 'nps-fixture/RelWithDebInfo')))
            if case in ('init', 'register-error'):
                command.append('init')
                if case == 'register-error': env['P2_NPS_TEST_REGISTER'] = 'error'
            elif case in ('bad-dll', 'bad-app', 'error'):
                env['P2_NPS_TEST_SIGNATURE'] = case
                command.append('reject')
            elif case == 'repeat':
                command.append('repeat')
            result = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True, timeout=20)
            records = result.stdout.splitlines()
            runs[case][variant] = dict(returncode=result.returncode, records=records,
                                      stderr=result.stderr, exe_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
                                      passed=result.returncode == 0 and not result.stderr and records == expected[case])
    passed = all(r['passed'] for case in runs.values() for r in case.values())
    report = dict(passed=passed, cases=runs,
                  limits=['Test driver only; physical hardware not validated.',
                          'Registry startup tested using a process-local redirected volatile test key, not a real driver installation.',
                          'Repeated initialization across different driver modules and concurrent calls remain unverified.',
                          'Source target is linked into the game; this probe does not validate game input behavior.'])
    (ROOT/'evidence/nps-reference-tests.json').write_text(json.dumps(report, indent=2)+'\n')
    print('NPS reference comparison:', passed)
    if not passed:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
