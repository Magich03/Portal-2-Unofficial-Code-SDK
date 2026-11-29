"""Record explicit project libraries in the latest client/server link commands.

This audits recorded inputs, not transitive linker directives or SDK completeness.
It does not build, deploy, or modify any input library.
"""
import hashlib
import json
from pathlib import Path
import re


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    root = Path(__file__).resolve().parents[1]
    build = root / "build/cmake/windows-x86"
    records = []
    for target in ("client", "server"):
        tlog = build / f"{target}.dir/RelWithDebInfo/{target}.tlog/link.command.1.tlog"
        lines = tlog.read_text(encoding="utf-16").splitlines()
        if sum(line.startswith("^") for line in lines) != 1:
            raise ValueError(f"Ambiguous recorded link command: {tlog}")
        command = " ".join(line for line in lines if not line.startswith("^"))
        tokens = [token.replace('"', '') for token in re.findall(r'(?:[^\s"]|"[^"]*")+', command)]
        libraries = {}
        for token in tokens:
            if token.startswith("/") or not token.lower().endswith(".lib"):
                continue
            path = Path(token)
            if not path.is_absolute():
                path = build / path
            if not path.is_file():
                continue  # System libraries resolved through LIBPATH are outside this audit.
            resolved = path.resolve()
            normalized = str(resolved).replace("\\", "/").lower()
            key = normalized
            if key in libraries:
                libraries[key]["occurrences"] += 1
                continue
            origin = "build-output"
            if "/src/lib/public/" in normalized:
                origin = "external-steam-import" if resolved.name.lower() == "steam_api.lib" else "legacy-archive"
            libraries[key] = {"path": str(resolved), "origin": origin, "occurrences": 1,
                              "sha256": digest(resolved), "mtime_ns": resolved.stat().st_mtime_ns}
        records.append({"target": target, "tlog": str(tlog), "tlog_sha256": digest(tlog),
                        "libraries": list(libraries.values()),
                        "excluded_default_libraries": [t.split(":", 1)[1] for t in tokens
                                                       if t.upper().startswith("/NODEFAULTLIB:")]})
    report = {"status": "recorded-explicit-project-inputs", "targets": records,
              "limitations": "Recorded command audit only: does not resolve implicit archive directives, prove build-output library source provenance, or establish complete implementations/runtime compatibility. No deployment."}
    destination = root / "evidence/game-library-inputs.json"
    destination.write_text(json.dumps(report, indent=2) + "\n")
    for record in records:
        legacy = [Path(item["path"]).name for item in record["libraries"] if item["origin"] == "legacy-archive"]
        print(f"{record['target']}: explicit legacy project archives: {', '.join(legacy)}")
    print(f"Saved {destination}")


if __name__ == "__main__":
    main()
