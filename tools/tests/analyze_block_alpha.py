"""Independently decode BC2/BC3 alpha and compare against the legacy encoder."""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def decode(fmt, block):
    if fmt == 14:
        return [((block[i // 2] >> (4 * (i % 2))) & 15) * 17 for i in range(16)]
    assert fmt == 15
    a, b = block[:2]
    if a > b:
        palette = [a, b] + [((7 - i) * a + i * b) // 7 for i in range(1, 7)]
    else:
        palette = [a, b] + [((5 - i) * a + i * b) // 5 for i in range(1, 5)] + [0, 255]
    bits = int.from_bytes(block[2:], 'little')
    return [palette[(bits >> (3 * i)) & 7] for i in range(16)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    data = args.input.read_bytes()
    assert len(data) == 1020 * 52
    groups = {fmt: {'blocks': 0, 'exact_blocks': 0, 'better': 0, 'worse': 0,
                    'candidate_squared_error': 0, 'reference_squared_error': 0} for fmt in (14, 15)}
    records = []
    keys = set()
    for offset in range(0, len(data), 52):
        fmt, side, pattern, x, y = struct.unpack_from('<5I', data, offset)
        key = (fmt, side, pattern, x, y)
        assert key not in keys
        keys.add(key)
        samples = data[offset + 20:offset + 36]
        candidate = data[offset + 36:offset + 44]
        reference = data[offset + 44:offset + 52]
        ce = sum((a-b)**2 for a,b in zip(samples, decode(fmt, candidate)))
        re = sum((a-b)**2 for a,b in zip(samples, decode(fmt, reference)))
        group = groups[fmt]
        group['blocks'] += 1
        group['exact_blocks'] += candidate == reference
        group['better'] += ce < re
        group['worse'] += ce > re
        group['candidate_squared_error'] += ce
        group['reference_squared_error'] += re
        records.append({'key': key, 'candidate_error': ce, 'reference_error': re})
    result = {'blocks': len(records), 'formats': groups, 'records': records,
              'input_sha256': hashlib.sha256(data).hexdigest()}
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(groups, indent=2))
    assert all(g['blocks'] == 510 and g['worse'] == 0 for g in groups.values())


if __name__ == '__main__':
    main()
