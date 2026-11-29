import os
from pathlib import Path
import subprocess
import sys
import uuid
from compare_math_outputs import disable_windows_error_dialogs
candidate, reference, fixtures, runtime, reference_runtime = map(Path, sys.argv[1:])
out=(Path.cwd()/"dmx-header-results"/uuid.uuid4().hex).resolve();out.mkdir(parents=True)
disable_windows_error_dialogs()
for name, exe, directory in [("candidate",candidate,runtime),("reference",reference,reference_runtime)]:
    env=os.environ.copy();env["PATH"]=str(directory.resolve())+os.pathsep+env.get("PATH","")
    subprocess.run([str(exe.resolve()),str(out/(name+".bin")),str(fixtures.resolve())],env=env,check=True,timeout=30)
a=(out/"candidate.bin").read_bytes();b=(out/"reference.bin").read_bytes()
if len(a)!=208 or a!=b:
    import struct
    print("candidate",list(struct.iter_unpack("ii",a)))
    print("reference",list(struct.iter_unpack("ii",b)))
    raise RuntimeError("DMX header matrix differs: "+str(out))
print("PASS: 26 header acceptance/value results match historical library")
