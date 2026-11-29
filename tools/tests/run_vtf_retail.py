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
if not bindings or manifest.read_text().splitlines() != [item["path"] for item in bindings]:
    raise RuntimeError("Fixture manifest and hash bindings disagree")
for index,item in enumerate(bindings):
    if hashlib.sha256(Path(item["path"]).read_bytes()).hexdigest()!=item["sha256"]:
        raise RuntimeError("Retail fixture changed: "+item["path"])
    if (index+1)%500==0:print("Verified",index+1,"fixture hashes",flush=True)
out=(Path.cwd()/"vtf-retail-results"/uuid.uuid4().hex).resolve();out.mkdir(parents=True)
disable_windows_error_dialogs()
for name,exe,folder in [("candidate",candidate,runtime),("reference",reference,reference_runtime)]:
    env=os.environ.copy();env["PATH"]=str(folder.resolve())+os.pathsep+env.get("PATH","")
    subprocess.run([str(exe.resolve()),str(manifest.resolve()),str(out/(name+".bin"))],env=env,check=True,timeout=120)
a=(out/"candidate.bin").read_bytes();b=(out/"reference.bin").read_bytes()
if a != b:
    first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a),len(b)))
    raise RuntimeError(f"Decoded retail textures differ at byte {first}: {out}")
import struct
cursor=0
for item in bindings:
    if cursor+164>len(a):raise RuntimeError("Missing texture record: "+item["entry"])
    count=struct.unpack_from("<I",a,cursor+160)[0]
    if count>32:raise RuntimeError("Invalid resource count")
    cursor+=164+count*24
if cursor!=len(a):raise RuntimeError("Unexpected extra or truncated texture records")
summary={"files":len(bindings),"asset_bytes":sum(item["bytes"] for item in bindings),"canonical_bytes":len(a),"canonical_sha256":hashlib.sha256(a).hexdigest(),"bindings_sha256":hashlib.sha256(manifest.with_name("bindings.json").read_bytes()).hexdigest(),"payload_digest":"MD5 of stored image levels, thumbnail and each metadata resource; absent historical mip bytes excluded and source zero-fill checked"}
(out/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
print("PASS: decoded retail texture metadata and payload digests match:",len(a),"bytes across",len(bindings),"textures")
