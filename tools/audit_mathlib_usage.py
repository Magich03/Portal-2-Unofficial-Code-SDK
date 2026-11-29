"""Map missing math archive symbols to built game COFF-object references."""
import argparse
import json
from pathlib import Path
import struct


def undefined_symbols(path):
    data = path.read_bytes()
    if data[:4] == b"\x00\x00\xff\xff":
        if len(data) < 56 or struct.unpack_from("<H", data, 4)[0] < 2:
            raise ValueError(f"Unsupported COFF object: {path}")
        pointer, count = struct.unpack_from("<II", data, 48)
        size, section_format, storage_offset = 20, "<i", 18
    else:
        if len(data) < 20 or struct.unpack_from("<H", data)[0] not in (0x14c, 0x8664):
            raise ValueError(f"Unsupported COFF object: {path}")
        pointer, count = struct.unpack_from("<II", data, 8)
        size, section_format, storage_offset = 18, "<h", 16
    if not pointer or not count:
        return set()
    strings = pointer + count * size
    if strings + 4 > len(data):
        raise ValueError(f"Invalid COFF symbol table: {path}")
    string_end = strings + struct.unpack_from("<I", data, strings)[0]
    if string_end > len(data):
        raise ValueError(f"Invalid COFF string table: {path}")
    result = set()
    index = 0
    while index < count:
        pos = pointer + index * size
        section = struct.unpack_from(section_format, data, pos + 12)[0]
        storage = data[pos + storage_offset]
        value = struct.unpack_from("<I", data, pos + 8)[0]
        if section == 0 and storage == 2 and value == 0:
            if data[pos:pos + 4] == b"\0" * 4:
                offset = struct.unpack_from("<I", data, pos + 4)[0]
                start = strings + offset
                if not strings + 4 <= start < string_end:
                    raise ValueError(f"Invalid COFF symbol name: {path}")
                end = data.index(b"\0", start, string_end)
                name = data[start:end]
            else:
                name = data[pos:pos + 8].split(b"\0", 1)[0]
            result.add(name.decode("ascii"))
        index += 1 + data[pos + storage_offset + 1]
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--coverage", type=Path, default=Path("evidence/mathlib-symbol-coverage.json"))
    parser.add_argument("--build", type=Path, default=Path("build/cmake/windows-x86"))
    parser.add_argument("--output", type=Path, default=Path("evidence/mathlib-game-usage.json"))
    args = parser.parse_args()
    coverage = json.loads(args.coverage.read_text())
    missing = set(coverage["missing"])
    report = {"coverage_candidate": coverage["candidate"], "targets": {},
              "limitations": "Built object references only. Not a full SDK/API audit; library-to-library references and unbuilt consumers are not covered."}
    for target in ("client", "server"):
        paths = sorted((args.build / (target + ".dir") / "RelWithDebInfo").rglob("*.obj"))
        if not paths:
            raise ValueError(f"No built objects found for {target}")
        references = {}
        for path in paths:
            for name in undefined_symbols(path) & missing:
                references.setdefault(name, []).append(path.relative_to(args.build).as_posix())
        report["targets"][target] = {"object_count": len(paths), "missing_references": dict(sorted(references.items()))}
        print(f"{target}: {len(paths)} objects; {len(references)} missing math symbols referenced")
    args.output.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
