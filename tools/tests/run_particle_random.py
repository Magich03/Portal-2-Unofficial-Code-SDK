"""Verify compiled particle samples against both unchanged development modules."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import pefile
from compare_math_outputs import disable_windows_error_dialogs
root = Path(__file__).resolve().parents[2]
record = json.loads((root / "evidence/particle-random-table-reference.json").read_text())
tables = []
for ref in record["references"]:
    module = Path(ref["module"])
    assert hashlib.sha256(module.read_bytes()).hexdigest() == ref["module_sha256"]
    table = pefile.PE(str(module), fast_load=True).get_data(ref["rva"], ref["size"])
    assert len(table) == 4096 * 4
    assert hashlib.sha256(table).hexdigest() == ref["table_sha256"]
    tables.append(table)
assert tables[0] == tables[1]
expected = Path.cwd() / "particle-random-reference.bin"
expected.write_bytes(tables[0])
env = dict(os.environ)
env["PATH"] = sys.argv[2] + os.pathsep + env.get("PATH", "")
disable_windows_error_dialogs()
sys.exit(subprocess.run([sys.argv[1], str(expected)], env=env).returncode)
