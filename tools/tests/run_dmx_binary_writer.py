"""Cross-read source-written DMX with both independent implementations."""
import os
from pathlib import Path
import subprocess
import sys
import uuid
from compare_math_outputs import disable_windows_error_dialogs
candidate, oracle, fixtures, runtime, reference_runtime = map(Path, sys.argv[1:])
out = Path.cwd() / "dmx-writer-results" / uuid.uuid4().hex
out.mkdir(parents=True)
disable_windows_error_dialogs()
def run(exe, args, dlls):
    env = os.environ.copy()
    env["PATH"] = str(dlls.resolve()) + os.pathsep + env.get("PATH", "")
    subprocess.run([str(exe.resolve()), *map(str, args)], env=env, check=True, timeout=30)
run(candidate, [fixtures.resolve(), out.resolve()], runtime)
run(candidate, [out.resolve()], runtime)
run(oracle, [out.resolve()], reference_runtime)
print("PASS: source-written binary DMX graphs read by source and historical oracle")
