"""Compare COFF archive public symbols; this is coverage evidence, not ABI proof."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


def symbols(dumpbin, archive):
    output = subprocess.check_output(
        [dumpbin, "/linkermember:1", str(archive)], text=True, errors="replace"
    )
    # Stop at the end of the linker-member table: dumpbin may print other
    # archive metadata whose hexadecimal columns resemble symbol entries.
    table = re.search(r"\d+ public symbols\s*\n\s*\n((?:[^\n]+\n)+)", output)
    if not table:
        return set()
    return set(re.findall(r"^\s+[0-9A-Fa-f]+\s+(\S+)\s*$", table[1], re.MULTILINE))


def describe(path):
    return {"path": path.as_posix(), "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--dumpbin", default="dumpbin")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    old = symbols(args.dumpbin, args.reference)
    new = symbols(args.dumpbin, args.candidate)
    if not old or not new:
        parser.error("Both inputs must contain public COFF symbols")
    report = {
        "reference": describe(args.reference), "candidate": describe(args.candidate),
        "reference_symbol_count": len(old), "candidate_symbol_count": len(new),
        "common_count": len(old & new), "missing": sorted(old - new),
        "added": sorted(new - old),
        "limitations": "Includes compiler-emitted inline/template symbols. Matching names do not prove layouts, semantics, or platform compatibility.",
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"Common: {len(old & new)}; reference-only: {len(old - new)}; candidate-only: {len(new - old)}")


if __name__ == "__main__":
    main()
