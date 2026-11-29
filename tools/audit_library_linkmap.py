"""Report archive contributions in a linked MSVC map, without claiming API completeness."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re


def contributions(path, archive):
    pattern = re.compile(r"\s+[0-9a-fA-F]+:[0-9a-fA-F]+\s+(\S+)\s+[0-9a-fA-F]+\s+.*?\b" + re.escape(archive) + r":(\S+)\s*$")
    result = set()
    for line in path.read_text(errors="replace").splitlines():
        match = pattern.fullmatch(line)
        if match:
            result.add((match[1], match[2]))
    return sorted(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--coverage", type=Path, required=True)
    parser.add_argument("--archive", required=True, help="Map archive name without .lib")
    parser.add_argument("--map", type=Path, action="append", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    coverage = json.loads(args.coverage.read_text())
    candidate = Path(coverage["candidate"]["path"])
    if hashlib.sha256(candidate.read_bytes()).hexdigest() != coverage["candidate"]["sha256"]:
        parser.error("Coverage is stale: regenerate it for the current candidate archive")
    missing = set(coverage["missing"])
    report = {"archive": args.archive, "candidate": coverage["candidate"], "maps": [],
              "limitations": "Map contributions include retained unused functions, inline/template code and archive internals. Missing names are not an API count or a proof of required unresolved references. Existing map hashes identify the audited builds; this does not relink or prove ABI/behavior compatibility."}
    for path in args.map:
        rows = contributions(path, args.archive)
        absent = [(symbol, member) for symbol, member in rows if symbol in missing]
        report["maps"].append({"path": path.as_posix(), "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "contribution_count": len(rows), "reference_only_count": len(absent),
            "reference_only_by_member": dict(sorted(Counter(member for _, member in absent).items())),
            "reference_only_symbols": [{"symbol": symbol, "member": member} for symbol, member in absent]})
        print(f"{path.name}: {len(rows)} archive contributions, {len(absent)} reference-only names")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
