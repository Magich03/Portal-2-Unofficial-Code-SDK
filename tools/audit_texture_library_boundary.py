"""Record named texture/material/sheet references in remaining legacy archives.

Indirect virtual calls are not named COFF externals. This audit identifies
positive dependencies; it cannot certify an archive as free of interface use.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
INTERFACE_NAMES = re.compile(r"CSheet|CMaterialReference|CTextureReference|ITexture|IMaterial")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dumpbin", required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "evidence/texture-legacy-library-boundary.json")
    args = parser.parse_args()
    report = {}
    for name in ("particles", "bitmap", "mathlib", "dmxloader"):
        path = ROOT / "src/lib/public" / (name + ".lib")
        raw = path.read_bytes()
        if not raw.startswith(b"!<arch>\n"):
            raise ValueError(f"Not a COFF archive: {path}")
        output = subprocess.check_output([args.dumpbin, "/nologo", "/symbols", str(path)],
                                         text=True, errors="replace")
        matches = sorted({m.group(1) for m in re.finditer(
            r"^.*UNDEF.*External\s+\|\s+(\S+)", output, re.MULTILINE)
            if INTERFACE_NAMES.search(m.group(1))})
        # Verify this read-only audit did not race a build replacing the input.
        digest = hashlib.sha256(raw).hexdigest()
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Archive changed during audit: {path}")
        report[name] = {"path": str(path), "sha256": digest,
                        "undefined_named_texture_material_sheet_symbols": matches}
        print(f"{name}: {len(matches)} named dependencies")
    report["limitations"] = (
        "Named external symbol references only; indirect virtual calls do not carry their interface name. "
        "Zero matches does not prove absence of interface use. No archives are extracted or modified.")
    report["migration_requirements"] = [
        "Migrate the particle library's CSheet construction, destruction and sample consumers together to the native 512-sample API.",
        "Migrate material-reference helpers and their consumers together to verified native material interfaces.",
        "Audit indirect texture/material virtual calls before removing adapter boundaries; named-symbol absence is insufficient."]
    args.output.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
