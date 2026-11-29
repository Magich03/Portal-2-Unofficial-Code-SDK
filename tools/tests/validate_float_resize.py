"""Validate resize independently; characterize the legacy ownership defect.

This is deliberately not a candidate/reference pixel comparison: the legacy
routine returns storage that an unrelated allocation can reuse.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import uuid

from compare_math_outputs import disable_windows_error_dialogs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=["bitmap_float_resize"])
    parser.add_argument("candidate", type=Path)
    parser.add_argument("reference", type=Path)
    parser.add_argument("--runtime-dir", required=True, type=Path)
    parser.add_argument("--reference-runtime-dir", required=True, type=Path)
    args = parser.parse_args()
    disable_windows_error_dialogs()
    output = Path.cwd() / "mathlib-test-results" / args.case / uuid.uuid4().hex
    output.mkdir(parents=True)
    records = []

    def run(name, executable, runtime, argument, expected):
        if not (runtime / "tier0.dll").is_file():
            raise ValueError(f"Missing runtime: {runtime}")
        env = {k.upper(): v for k, v in os.environ.items()}
        env["PATH"] = str(runtime.resolve()) + os.pathsep + env.get("PATH", "")
        result = subprocess.run([str(executable.resolve()), str(argument)], env=env,
                                capture_output=True, text=True, errors="replace", timeout=30)
        record = {"name": name, "executable": str(executable.resolve()),
                  "sha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
                  "mtime_ns": executable.stat().st_mtime_ns,
                  "returncode": result.returncode, "stdout": result.stdout, "stderr": result.stderr}
        records.append(record)
        (output / "results.json").write_text(json.dumps(records, indent=2) + "\n")
        if result.returncode != expected:
            raise RuntimeError(f"{name}: expected exit {expected}, got {result.returncode}: {result.stderr}")
        return result

    pixels = output / "candidate.bin"
    run("independent-resize", args.candidate, args.runtime_dir, pixels, 0)
    if pixels.stat().st_size != 27648:
        raise ValueError("Not all 32 resize fixtures completed")
    run("source-ownership", args.candidate, args.runtime_dir, "--ownership", 0)
    legacy = run("legacy-ownership-defect", args.reference, args.reference_runtime_dir, "--ownership", 9)
    if "same_pixel_address=1" not in legacy.stderr:
        raise ValueError("Legacy failure did not demonstrate shared pixel storage")
    print("PASS: 32 independent resize fixtures and source storage ownership.")
    print("CONFIRMED LEGACY DEFECT: unrelated allocation aliases resized pixels; no pixel parity claimed.")
    print(f"Evidence: {output}")


if __name__ == "__main__":
    main()
