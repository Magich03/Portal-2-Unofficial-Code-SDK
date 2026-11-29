"""Compare complete source/legacy BC1, BC2 and BC3 images after decoding."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from analyze_block_alpha import decode as decode_alpha


def records(path):
    data = path.read_bytes()
    offset = 0
    result = {}
    while offset < len(data):
        fmt, side, pattern, source_size, packed_size, ok = struct.unpack_from('<6I', data, offset)
        offset += 24
        assert side >= 4 and side % 4 == 0 and source_size == side * side * 4
        assert offset + source_size + packed_size <= len(data)
        source = data[offset:offset + source_size]
        packed = data[offset + source_size:offset + source_size + packed_size]
        offset += source_size + packed_size
        if fmt in (13, 14, 15) and ok:
            assert packed_size == side * side // (2 if fmt == 13 else 1)
            assert (fmt, side, pattern) not in result
            result[fmt, side, pattern] = source, packed
    return result


def errors(fmt, side, source, packed):
    rgb_error = 0.0
    alpha_error = 0
    stride = 8 if fmt == 13 else 16
    weights = (0.3086000084877014, 0.6093999743461609, 0.0820000022649765)
    for y in range(0, side, 4):
        for x in range(0, side, 4):
            pos = ((y // 4) * (side // 4) + x // 4) * stride
            block = packed[pos:pos + stride]
            a, b, indices = struct.unpack_from('<HHI', block, stride - 8)
            def expand(v):
                r, g, blue = v >> 11, (v >> 5) & 63, v & 31
                return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (blue << 3) | (blue >> 2))
            p = [expand(a), expand(b)]
            if fmt != 13 or a > b:
                p += [tuple((2 * u + v) // 3 for u, v in zip(*p)), tuple((u + 2 * v) // 3 for u, v in zip(*p))]
            else:
                p += [tuple((u + v) // 2 for u, v in zip(*p)), (0, 0, 0)]
                assert all((indices >> (2 * i)) & 3 != 3 for i in range(16))
            alpha = decode_alpha(fmt, block[:8]) if fmt != 13 else [255] * 16
            for i in range(16):
                pixel = ((y + i // 4) * side + x + i % 4) * 4
                color = p[(indices >> (2 * i)) & 3]
                rgb_error += sum(weights[c] * (source[pixel + c] - color[c]) ** 2 for c in range(3))
                if fmt != 13:
                    alpha_error += (source[pixel + 3] - alpha[i]) ** 2
    return rgb_error, alpha_error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('reference', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    candidate, reference = records(args.candidate), records(args.reference)
    assert candidate.keys() == reference.keys() and len(candidate) == 72
    output = []
    for key, (src, packed) in candidate.items():
        original, legacy = reference[key]
        assert src == original
        ce, ca = errors(*key[:2], src, packed)
        re, ra = errors(*key[:2], src, legacy)
        assert ca <= ra
        output.append({'format': key[0], 'side': key[1], 'pattern': key[2],
                       'candidate_color_error': ce, 'reference_color_error': re,
                       'candidate_alpha_error': ca, 'reference_alpha_error': ra})
    summary = {}
    for fmt in (13, 14, 15):
        group = [r for r in output if r['format'] == fmt]
        summary[fmt] = {'images': len(group),
                        'color_better': sum(r['candidate_color_error'] < r['reference_color_error'] - 1e-6 for r in group),
                        'color_worse': sum(r['candidate_color_error'] > r['reference_color_error'] + 1e-6 for r in group),
                        **{name: sum(r[name] for r in group) for name in ('candidate_color_error', 'reference_color_error', 'candidate_alpha_error', 'reference_alpha_error')}}
    result = {'summary': summary, 'records': output,
              'input_hashes': {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in (args.candidate, args.reference)}}
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(summary, indent=2))
    # Compression need not be byte-identical, but aggregate color quality must
    # not regress; alpha is checked per image above. Keep individual deltas.
    assert all(g['candidate_color_error'] <= g['reference_color_error'] + 1e-6 for g in summary.values())


if __name__ == '__main__':
    main()
