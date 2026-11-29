"""Run source and legacy image encoders and retain decoded-quality evidence."""
import os
from pathlib import Path
import subprocess
import sys
import uuid
from compare_math_outputs import disable_windows_error_dialogs

candidate, reference, runtime = map(Path, sys.argv[1:])
output = Path.cwd() / 'bitmap-compression-results' / uuid.uuid4().hex
output.mkdir(parents=True)
env = os.environ.copy()
env['PATH'] = str(runtime.resolve()) + os.pathsep + env.get('PATH', '')
disable_windows_error_dialogs()
for name, exe in [('candidate', candidate), ('reference', reference)]:
    subprocess.run([str(exe.resolve()), str(output / (name + '.bin'))], env=env, check=True, timeout=120)
subprocess.run([sys.executable, str(Path(__file__).with_name('analyze_dxt_images.py')),
                str(output / 'candidate.bin'), str(output / 'reference.bin'), str(output / 'comparison.json')], check=True)
for name, exe in [('candidate', candidate), ('reference', reference)]:
    subprocess.run([str(exe.resolve()), '--normal', str(output / (name + '-normal.bin'))], env=env, check=True, timeout=120)
subprocess.run([sys.executable, str(Path(__file__).with_name('analyze_dxt5ga.py')),
                str(output / 'candidate-normal.bin'), str(output / 'reference-normal.bin'), str(output / 'normal-comparison.json')], check=True)
print('Compression comparison retained:', output)
for name, exe in [('candidate', candidate), ('reference', reference)]:
    subprocess.run([str(exe.resolve()), '--ati', str(output / (name + '-ati.bin'))], env=env, check=True, timeout=120)
subprocess.run([sys.executable, str(Path(__file__).with_name('analyze_ati_encoding.py')),
                str(output / 'candidate-ati.bin'), str(output / 'reference-ati.bin'), str(output / 'ati-comparison.json')], check=True)
