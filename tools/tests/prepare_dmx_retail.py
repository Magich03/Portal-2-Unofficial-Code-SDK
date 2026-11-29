"""Make workspace-only test copies of PCFs from a local retail installation.

Original VPKs are read-only. Retail assets are never part of the SDK sources.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import vpk_find

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game",type=Path,default=vpk_find.GAME)
    args=parser.parse_args()
    folder=vpk_find.ROOT/"build/dmx-retail-fixtures"
    folder.mkdir(parents=True,exist_ok=True)
    bindings=[]
    for mount in ("portal2","portal2_dlc1","portal2_dlc2","update"):
        archive=args.game/mount/"pak01_dir.vpk"
        if not archive.is_file():continue
        for name in vpk_find.entries(archive):
            if not name.lower().endswith(".pcf"):continue
            data=vpk_find.extract(archive,name)
            target=folder/(str(len(bindings)).zfill(3)+".pcf")
            target.write_bytes(data)
            header=data.split(b"\0",1)[0].split(b"\n",1)[0].decode("ascii",errors="replace")
            bindings.append({"archive":str(archive),"entry":name,"header":header,"path":str(target.resolve()),"sha256":hashlib.sha256(data).hexdigest()})
    if not bindings:raise RuntimeError("No retail particle assets found")
    (folder/"bindings.json").write_text(json.dumps(bindings,indent=2)+"\n")
    (folder/"manifest.txt").write_text("".join(item["path"]+"\n" for item in bindings))
    print("Prepared",len(bindings),"local retail fixtures in",folder)
if __name__=="__main__":main()
