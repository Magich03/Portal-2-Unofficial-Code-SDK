"""Validate DXT5-GA channel semantics and decoded normal-component error."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from analyze_block_alpha import decode as decode_alpha


def read(path):
    data = path.read_bytes()
    cursor = 0
    result = {}
    while cursor < len(data):
        side, pattern, source_bytes, packed_bytes, repeated = struct.unpack_from('<5I', data, cursor)
        cursor += 20
        assert side in (1, 2, 4, 8) and source_bytes == side * side * 4
        assert packed_bytes == max(1, side // 4) ** 2 * 16
        assert cursor + source_bytes + packed_bytes * 2 <= len(data)
        source = data[cursor:cursor + source_bytes]
        cursor += source_bytes
        a = data[cursor:cursor + packed_bytes]
        b = data[cursor + packed_bytes:cursor + packed_bytes * 2]
        cursor += packed_bytes * 2
        assert bool(repeated) == (a == b)
        assert (side, pattern) not in result
        result[side, pattern] = source, a, b
    assert len(result) == 64
    return result


def error(side, source, encoded):
    green_error = alpha_error = 0
    for y in range(side):
        for x in range(side):
            offset = ((y // 4) * max(1, side // 4) + x // 4) * 16
            block = encoded[offset:offset + 16]
            a, b, indices = struct.unpack_from('<HHI', block, 8)
            def expand(v):
                return (((v >> 11) << 3) | ((v >> 11) >> 2),
                        (((v >> 5) & 63) << 2) | (((v >> 5) & 63) >> 4),
                        ((v & 31) << 3) | ((v & 31) >> 2))
            p = [expand(a), expand(b)]
            p += [tuple((2*u+v)//3 for u,v in zip(*p)), tuple((u+2*v)//3 for u,v in zip(*p))]
            i = (y % 4) * 4 + x % 4
            color = p[(indices >> (2*i)) & 3]
            alpha = decode_alpha(15, block[:8])[i]
            assert color[0] == color[2] == 0
            pixel = (y * side + x) * 4
            green_error += (color[1] - source[pixel + 1]) ** 2
            alpha_error += (alpha - source[pixel + 2]) ** 2
    return green_error, alpha_error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('reference', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    candidate, reference = read(args.candidate), read(args.reference)
    assert candidate.keys() == reference.keys()
    records = []
    for key, (source, a, b) in candidate.items():
        original, ra, rb = reference[key]
        assert source == original and a == b
        ce, ca = error(key[0], source, a)
        re, ralpha = error(key[0], source, ra)
        rbe, rba = error(key[0], source, rb)
        records.append({'side': key[0], 'pattern': key[1], 'candidate_green_error': ce,
                        'candidate_alpha_error': ca, 'reference_green_error': re,
                        'reference_alpha_error': ralpha, 'reference_repeat_green_error': rbe,
                        'reference_repeat_alpha_error': rba, 'reference_deterministic': ra == rb})
        assert ce <= min(re, rbe) and ca <= min(ralpha, rba)
    summary = {'cases': len(records), 'source_deterministic': True,
               'reference_nonrepeat_cases': sum(not r['reference_deterministic'] for r in records),
               **{name: sum(r[name] for r in records) for name in ('candidate_green_error', 'candidate_alpha_error', 'reference_green_error', 'reference_alpha_error')}}
    args.output.write_text(json.dumps({'summary': summary, 'records': records,
        'hashes': {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in (args.candidate, args.reference)}}, indent=2) + '\n')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    main()
