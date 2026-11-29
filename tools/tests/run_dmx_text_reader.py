import os
from pathlib import Path
import subprocess
import sys
import uuid
from compare_math_outputs import disable_windows_error_dialogs
writer, reader, fixtures, runtime = map(Path, sys.argv[1:])
out = Path.cwd() / "dmx-text-reader-results" / uuid.uuid4().hex
out.mkdir(parents=True)
disable_windows_error_dialogs()
env = os.environ.copy(); env["PATH"] = str(runtime.resolve()) + os.pathsep + env.get("PATH", "")
def run(exe, *args):
    subprocess.run([str(exe.resolve()), *[str(a.resolve()) for a in args]], env=env, check=True, timeout=30)
run(reader, fixtures)
run(writer, fixtures, out)
run(reader, out)
print("PASS: source reader loads all eight historical/source text graphs, including null links")
