"""Decode ATI scalar blocks independently and verify the legacy channel order."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from analyze_block_alpha import decode


def read(path):
    data = path.read_bytes()
    offset = 0
    records = {}
    while offset < len(data):
        fmt, side, pattern, source_bytes, packed_bytes, repeat = struct.unpack_from('<6I', data, offset)
        offset += 24
        assert fmt in (34, 35) and side in (1, 2, 4, 8)
        assert source_bytes == side * side * 4
        assert packed_bytes == max(1, side // 4) ** 2 * (16 if fmt == 34 else 8)
        assert offset + source_bytes + 2 * packed_bytes <= len(data)
        source = data[offset:offset + source_bytes]
        offset += source_bytes
        a, b = data[offset:offset + packed_bytes], data[offset + packed_bytes:offset + 2 * packed_bytes]
        offset += 2 * packed_bytes
        assert bool(repeat) == (a == b)
        assert (fmt, side, pattern) not in records
        records[fmt, side, pattern] = source, a, b
    assert len(records) == 128
    return records


def errors(fmt, side, source, encoded):
    channels = 2 if fmt == 34 else 1
    result = [0] * channels
    for y in range(side):
        for x in range(side):
            block = ((y // 4) * max(1, side // 4) + x // 4) * channels * 8
            for c in range(channels):
                values = decode(15, encoded[block + 8*c:block + 8*c + 8])
                source_channel = (1 if c == 0 else 2) if channels == 2 else 2
                result[c] += (values[(y % 4) * 4 + x % 4] - source[(y * side + x) * 4 + source_channel]) ** 2
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('candidate', 'reference', 'output'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    candidate, reference = read(args.candidate), read(args.reference)
    assert candidate.keys() == reference.keys()
    rows = []
    for key, (source, a, b) in candidate.items():
        original, ra, rb = reference[key]
        assert source == original and a == b
        ce, re, rbe = (errors(*key[:2], source, p) for p in (a, ra, rb))
        assert all(c <= min(r, rb) for c, r, rb in zip(ce, re, rbe))
        rows.append({'format': key[0], 'side': key[1], 'pattern': key[2],
                     'candidate_error': ce, 'reference_error': re, 'reference_repeat_error': rbe,
                     'reference_deterministic': ra == rb})
    summary = {fmt: {'cases': sum(r['format'] == fmt for r in rows),
                     'candidate_squared_error': sum(sum(r['candidate_error']) for r in rows if r['format'] == fmt),
                     'reference_squared_error': sum(sum(r['reference_error']) for r in rows if r['format'] == fmt),
                     'reference_nonrepeat_cases': sum(not r['reference_deterministic'] for r in rows if r['format'] == fmt)} for fmt in (34, 35)}
    args.output.write_text(json.dumps({'summary': summary, 'records': rows,
        'hashes': {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in (args.candidate, args.reference)}}, indent=2) + '\n')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    main()
