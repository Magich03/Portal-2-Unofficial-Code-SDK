"""Verify compiled native texture interfaces against Portal 2 development PDBs.

This proves Windows x86 declarations only, not legacy caller or retail runtime
compatibility. Keep adapters until the callers themselves have migrated.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import pdbtypes


def describe(path):
    path = Path(path)
    return {"path": str(path), "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "mtime_ns": path.stat().st_mtime_ns}


def methods(udt):
    return sorted([
        {"name": m["name"].split("::")[-1],
         **{key: m[key] for key in ("offset", "ret", "params", "const", "varargs", "pure")}}
        for m in udt["methods"]], key=lambda m: m["offset"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--start", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    names = ["ITexture", "ITextureRegenerator"]
    start = json.loads(args.start.read_text())["start_ns"]
    compiled, artifacts = {}, []
    for variant in ("native", "legacy"):
        pdb = args.build_dir / "texture-interface-pdb/RelWithDebInfo" / f"texture_interface_{variant}_probe.pdb"
        compiled[variant] = pdbtypes.load(pdb, names)
        files = [pdb] + list((args.build_dir / f"texture_interface_{variant}_probe.dir/RelWithDebInfo").glob("*.obj"))
        if len(files) < 2:
            raise ValueError(f"Missing {variant} object output")
        for path in files:
            artifact = describe(path)
            if artifact["mtime_ns"] < start:
                raise ValueError(f"Stale probe output: {path}")
            artifacts.append(artifact)
    references = {}
    for side, pdb in pdbtypes.REFERENCE.items():
        reference = pdbtypes.load(pdb, names)
        for name in names:
            actual = compiled["native"][name]
            if actual["size"] != 4 or reference[name]["size"] != actual["size"]:
                raise ValueError(f"{side}: incorrect size for {name}")
            if methods(reference[name]) != methods(actual):
                raise ValueError(f"{side}: signature or slot mismatch for {name}")
        references[side] = describe(pdb)
    layouts = {variant: {name: methods(types[name]) for name in names}
               for variant, types in compiled.items()}
    if [len(layouts["native"][n]) for n in names] != [32, 4]:
        raise ValueError("Unexpected native interface size")
    if [len(layouts["legacy"][n]) for n in names] != [29, 2]:
        raise ValueError("Legacy declarations changed: reassess migration boundary")
    result = {
        "status": "passed", "scope": "Windows x86 compiled declarations against client and server development PDBs",
        "artifacts": artifacts, "reference_pdbs": references, "layouts": layouts,
        "sources": [describe(pdbtypes.ROOT / p) for p in [
            "src/public/materialsystem/itexture.h",
            "src/third_party/portal2-reference/public/materialsystem/itexture.h",
            "tools/tests/texture_interface_layout_probe.cpp"]],
        "remaining_switch_requirements": [
            "Replace production declarations and rebuild every caller, including legacy static library consumers.",
            "Update/remove native adapter generation and its old one-argument Download override atomically.",
            "Verify engine-owned ITexture pointers and both directions of regenerator callbacks at runtime.",
            "Verify current retail implementations and additional platform ABIs separately."]}
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print("PASS: 32 texture and 4 regenerator slots/signatures match both Portal 2 development PDBs; fresh objects/PDBs verified.")


if __name__ == "__main__":
    main()
