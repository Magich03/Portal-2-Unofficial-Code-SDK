"""Create hash-bound BC1 recompression samples from workspace retail fixtures.

These are decoded, previously compressed assets, not original artist sources.
The restricted parser accepts complete, single-frame 2D DXT1 or BGR/BGRA files.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from analyze_compressonator_probe import decode


ROOT = Path(__file__).resolve().parents[2]


def image_span(data, formats):
    if len(data) < 80 or data[:4] != b'VTF\0':
        return None
    major, minor, header = struct.unpack_from('<3I', data, 4)
    width, height, flags, frames = struct.unpack_from('<HHIH', data, 16)
    fmt = struct.unpack_from('<I', data, 52)[0]
    depth = struct.unpack_from('<H', data, 63)[0] if minor >= 2 else 1
    mips = data[56]
    if (major != 7 or minor > 5 or fmt not in formats or frames != 1 or depth != 1
            or flags & 0x4000 or min(width, height) < 64 or mips not in range(1, 16)):
        return None
    if width & (width - 1) or height & (height - 1):
        return None
    count = struct.unpack_from('<I', data, 68)[0] if minor >= 3 else 0
    if header > len(data) or count > 32 or header < (80 if minor >= 2 else 64) + count * 8:
        return None
    if count:
        records = [struct.unpack_from('<II', data, 80 + i * 8) for i in range(count)]
        offsets = [value for tag, value in records if tag == 0x30]
        if len(offsets) != 1:
            return None
        start = offsets[0]
    else:
        low_fmt = struct.unpack_from('<I', data, 57)[0]
        low_w, low_h = data[61:63]
        if low_w and low_h and low_fmt != 13:
            return None
        start = header + (((low_w + 3) // 4) * ((low_h + 3) // 4) * 8 if low_w and low_h else 0)
    def size(w, h):
        return max(1, w // 4) * max(1, h // 4) * 8 if fmt == 13 else w * h * (3 if fmt == 3 else 4)
    total = sum(size(max(1, width >> m), max(1, height >> m)) for m in range(mips))
    if start < header or start + total > len(data):
        return None
    top = start + total - size(width, height)
    return width, height, top, fmt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--uncompressed', action='store_true')
    args = parser.parse_args()
    formats = (3, 12) if args.uncompressed else (13,)
    folder = ROOT / 'build/vtf-retail-fixtures'
    eligible = []
    seen = set()
    for binding in json.loads((folder / 'bindings.json').read_text()):
        if binding['sha256'] in seen:
            continue
        with Path(binding['path']).open('rb') as stream:
            header = stream.read(80)
        if len(header) < 80 or struct.unpack_from('<I', header, 52)[0] not in formats:
            continue
        data = Path(binding['path']).read_bytes()
        span = image_span(data, formats)
        if span:
            assert hashlib.sha256(data).hexdigest() == binding['sha256']
            eligible.append((binding, span))
            seen.add(binding['sha256'])
    eligible.sort(key=lambda item: item[0]['entry'])
    assert len(eligible) >= 48
    chosen = [eligible[i * (len(eligible) - 1) // 47] for i in range(48)]
    target = ROOT / ('build/compression-retail-uncompressed' if args.uncompressed else 'build/compression-retail')
    target.mkdir(exist_ok=True)
    bindings = []
    with (target / 'input.bin').open('wb') as output:
        for index, (binding, (width, height, top, fmt)) in enumerate(chosen):
            data = Path(binding['path']).read_bytes()
            # Block-aligned center crop, selected independently of encoder output.
            x0, y0 = ((width - 64) // 8) * 4, ((height - 64) // 8) * 4
            rgba = bytearray(64 * 64 * 4)
            if fmt == 13:
                for y in range(0, 64, 4):
                    for x in range(0, 64, 4):
                        offset = top + (((y0 + y) // 4) * (width // 4) + (x0 + x) // 4) * 8
                        block = data[offset:offset + 8]
                        for i, rgb in enumerate(decode(block)):
                            p = ((y + i // 4) * 64 + x + i % 4) * 4
                            rgba[p:p + 4] = bytes((*rgb, 255))
            else:
                bpp = 3 if fmt == 3 else 4
                for y in range(64):
                    for x in range(64):
                        offset = top + ((y0 + y) * width + x0 + x) * bpp
                        b, g, r = data[offset:offset + 3]
                        p = (y * 64 + x) * 4
                        rgba[p:p + 4] = bytes((r, g, b, 255))
            output.write(struct.pack('<6I', 13, 64, index, len(rgba), 2048, 1))
            output.write(rgba)
            output.write(bytes(2048))
            bindings.append({**binding, 'source_dimensions': [width, height], 'source_format': fmt,
                             'top_mip_offset': top, 'crop': [x0, y0, 64, 64],
                             'rgba_sha256': hashlib.sha256(rgba).hexdigest()})
    manifest = {'eligible_textures': len(eligible), 'selection': '48 evenly spaced unique hashes in entry-name order',
                'scope': 'opaque BC1 encoding of center crops; decoded BC1 or original uncompressed BGR/BGRA bytes, alpha ignored',
                'input_sha256': hashlib.sha256((target / 'input.bin').read_bytes()).hexdigest(), 'bindings': bindings}
    (target / 'bindings.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print('Prepared', len(bindings), 'retail crops from', len(eligible), 'eligible textures')


if __name__ == '__main__':
    main()
