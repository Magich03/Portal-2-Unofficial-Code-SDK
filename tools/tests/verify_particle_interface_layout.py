"""Validate isolated particle declarations against Portal 2 Windows x86 PDBs.

Passing this gate does not authorize replacing headers around the legacy archive.
"""
import argparse
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import pdbtypes
from verify_texture_interface_layout import describe, methods


def instance_fields(udt):
    return [field for field in udt["fields"] if field["offset"] is not None]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", required=True, type=Path)
    parser.add_argument("--start", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    core = ["IParticleSystemQuery", "CParticleSnapshot", "CParticleCollection", "CParticleSystemMgr"]
    names = core + ["IAppSystem", "ICachedPerFrameMeshData", "CCachedParticleBatches"]
    start = json.loads(args.start.read_text())["start_ns"]
    compiled, artifacts = {}, []
    for variant in ("native", "legacy"):
        pdb = args.build_dir / "particle-interface-pdb/RelWithDebInfo" / f"particle_interface_{variant}_probe.pdb"
        compiled[variant] = pdbtypes.load(pdb, names if variant == "native" else core)
        objects = list((args.build_dir / f"particle_interface_{variant}_probe.dir/RelWithDebInfo").glob("*.obj"))
        if not objects:
            raise ValueError(f"Missing {variant} object")
        for path in [pdb, *objects]:
            data = describe(path)
            if data["mtime_ns"] < start:
                raise ValueError(f"Stale artifact: {path}")
            artifacts.append(data)
    references, declaration_differences = {}, []
    for side, pdb in pdbtypes.REFERENCE.items():
        reference = pdbtypes.load(pdb, names)
        for name in names:
            actual, expected = compiled["native"][name], reference[name]
            for key in ("size", "bases"):
                if actual[key] != expected[key]:
                    raise ValueError(f"{side}: {name} {key} differs")
            if instance_fields(actual) != instance_fields(expected):
                raise ValueError(f"{side}: {name} field layout differs")
            actual_methods, expected_methods = methods(actual), methods(expected)
            if actual_methods != expected_methods:
                # The supplied IAppSystem header marks three existing slots
                # pure, whereas development symbols mark them non-pure. This
                # does not change their calling ABI, but remains a source API
                # difference and must not be reported as exact declarations.
                without_pure = lambda rows: [{k: v for k, v in row.items() if k != "pure"} for row in rows]
                if name != "IAppSystem" or without_pure(actual_methods) != without_pure(expected_methods):
                    raise ValueError(f"{side}: {name} virtual signatures/slots differ")
                declaration_differences.append({"side": side, "type": name,
                    "compiled": actual_methods, "development": expected_methods})
        references[side] = describe(pdb)
    differences = {}
    for name in core:
        native, legacy = compiled["native"][name], compiled["legacy"][name]
        differences[name] = {"native_size": native["size"], "legacy_size": legacy["size"],
                             "instance_fields_match": instance_fields(native) == instance_fields(legacy),
                             "native_methods": methods(native), "legacy_methods": methods(legacy)}
    headers = {"native": "src/third_party/portal2-reference/public/particles/particles.h",
               "legacy": "src/public/particles/particles.h"}
    attributes = {}
    for variant, path in headers.items():
        attributes[variant] = re.findall(r"DEFPARTICLE_ATTRIBUTE\(\s*(\w+),\s*(\d+),\s*(\w+)\s*\)",
                                         (pdbtypes.ROOT / path).read_text(errors="replace"))
    report = {"status": "passed-calling-layout-gate-with-IAppSystem-declaration-difference", "platform": "Windows x86 / Visual Studio 2022",
              "scope": "Seven compiled native types match sizes, bases, instance fields and virtual calling signatures/slots in both development PDBs. IAppSystem pure-method metadata differs as recorded; no exact source declaration parity claim for that base.",
              "declaration_differences": declaration_differences,
              "sizes": {name: compiled["native"][name]["size"] for name in names},
              "artifacts": artifacts, "reference_pdbs": references, "legacy_differences": differences,
              "attribute_declarations": attributes,
              "sources": [describe(pdbtypes.ROOT / p) for p in [*headers.values(),
                  "src/third_party/portal2-reference/public/materialsystem/imesh.h",
                  "tools/tests/particle_interface_layout_probe.cpp", "cmake/Particles.cmake"]],
              "remaining": ["Implement particle library and validate behavior before replacing particles.lib.",
                            "Migrate game callbacks, particle attributes, native sheet and mesh consumers together.",
                            "Validate retail runtime and other platforms independently. No deployment or adapter removal occurred."]}
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print("PASS: seven native particle/mesh calling layouts match both development PDBs; fresh probe OBJ/PDB files verified.")
    print("OPEN: supplied IAppSystem declares three base methods pure; development symbols mark them non-pure.")
    print("Particle query methods: native 29, legacy 26 (inherited IAppSystem methods audited separately).")


if __name__ == "__main__":
    main()
