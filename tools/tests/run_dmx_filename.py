import os
from pathlib import Path
import subprocess
import sys
import uuid
from compare_math_outputs import disable_windows_error_dialogs
exe, oracle, fixtures, runtime, reference_runtime = map(Path, sys.argv[1:])
out = (Path.cwd() / "dmx-filename-results" / uuid.uuid4().hex).resolve()
out.mkdir(parents=True)
disable_windows_error_dialogs()
def run(executable, runtime_dir, *args):
    env = os.environ.copy(); env["PATH"] = str(runtime_dir.resolve()) + os.pathsep + env.get("PATH", "")
    subprocess.run([str(executable.resolve()), *map(str,args)], env=env, check=True, timeout=30)
run(exe, runtime, fixtures.resolve(), out)
run(oracle, reference_runtime, out)
run(oracle, reference_runtime, out, "text")
print("PASS: filename outputs independently loaded by historical reader (known null text link exception)")
