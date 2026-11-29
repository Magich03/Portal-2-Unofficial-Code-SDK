import os
from pathlib import Path
import subprocess
import sys
import uuid
from compare_math_outputs import disable_windows_error_dialogs
candidate, reference, manifest, runtime, reference_runtime=map(Path,sys.argv[1:])
if not manifest.is_file():
    print("SKIP: retail fixture manifest must be generated locally")
    sys.exit(77)
import json,hashlib
bindings=json.loads(manifest.with_name("bindings.json").read_text())
for item in bindings:
    if hashlib.sha256(Path(item["path"]).read_bytes()).hexdigest()!=item["sha256"]:
        raise RuntimeError("Retail fixture changed: "+item["path"])
out=(Path.cwd()/"dmx-retail-results"/uuid.uuid4().hex).resolve();out.mkdir(parents=True)
disable_windows_error_dialogs()
for name,exe,folder in [("candidate",candidate,runtime),("reference",reference,reference_runtime)]:
    env=os.environ.copy();env["PATH"]=str(folder.resolve())+os.pathsep+env.get("PATH","")
    subprocess.run([str(exe.resolve()),str(manifest.resolve()),str(out/(name+".bin"))],env=env,check=True,timeout=60)
a=(out/"candidate.bin").read_bytes();b=(out/"reference.bin").read_bytes()
if a!=b:raise RuntimeError("Decoded retail content differs: "+str(out))
print("PASS: decoded retail graph bytes match:",len(a))
