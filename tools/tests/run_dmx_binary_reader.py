"""Run the native graph reader against hash-bound historical fixtures."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from compare_math_outputs import disable_windows_error_dialogs
exe, fixtures, runtime = map(Path, sys.argv[1:])
root = Path(__file__).resolve().parents[2]
binding = json.loads((root / "evidence/dmx-file-reference-fixtures.json").read_text())
for item in binding["fixtures"]:
    path = root / item["path"]
    if hashlib.sha256(path.read_bytes()).hexdigest() != item["sha256"]:
        raise RuntimeError(f"Reference fixture changed: {path}")
disable_windows_error_dialogs()
env = os.environ.copy()
env["PATH"] = str(runtime.resolve()) + os.pathsep + env.get("PATH", "")
subprocess.run([str(exe.resolve()), str(fixtures.resolve())], env=env, check=True, timeout=30)
