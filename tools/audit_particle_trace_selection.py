"""Record the development WorldIntersectTNew cache-selection bit operations.

This inspects a narrow instruction sequence, not native function execution.
"""
import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

import capstone
import pefile


def bits(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


def floating(value):
    return struct.unpack('<f', struct.pack('<I', value))[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dll', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    pe = pefile.PE(str(args.dll))
    rva = 0x59fd03
    data = pe.get_data(rva, 33)
    expected = bytes.fromhex('0f5fca0f2855d00f28da0f28c10fc2c2020f54ca0f2890900700000f55d80f56cb')
    if data != expected:
        raise SystemExit('Instruction bytes differ; this audit applies only to the recorded development build.')
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    instructions = [f'{i.address:08x}: {i.mnemonic} {i.op_str}'
                    for i in md.disasm(data, 0x10000000 + rva)]
    cases = []
    maximum = floating(0x7f7fffff)
    for old, distance in [(maximum, 0.0), (maximum, 1.0), (maximum, 4.0),
                          (0.5, 0.25), (0.5, 1.0), (4.0, 4.0), (0.0, 1.0)]:
        comparison = 0xffffffff if distance <= old else 0
        result_bits = (bits(distance) & bits(old)) | ((~bits(old) & 0xffffffff) & comparison)
        result_float = floating(result_bits)
        cases.append({'previous': old, 'candidate': distance,
                      'select_plane': bool(comparison),
                      'result_bits': f'0x{result_bits:08x}',
                      'result_float': result_float if math.isfinite(result_float) else str(result_float),
                      'ordinary_minimum': min(old, distance)})
    report = {
        'dll': str(args.dll.resolve()),
        'sha256': hashlib.sha256(args.dll.read_bytes()).hexdigest(),
        'rva': hex(rva), 'bytes': data.hex(), 'instructions': instructions,
        'expression': '(bits(candidate) & bits(previous)) | (~bits(previous) & bits(candidate <= previous))',
        'interpretation': 'This is not MaskedAssign(comparison,candidate,previous). Plane point/normal selection uses the comparison mask normally.',
        'cases': cases,
        'limitations': 'Development bytes only; scalar bit-operation reconstruction, not execution of WorldIntersectTNew. Retail comparison and nonfinite behavior remain unverified.'
    }
    args.output.write_text(json.dumps(report, indent=2, allow_nan=False) + '\n')
    print(f'Verified instruction bytes; recorded {len(cases)} bit-selection cases.')


if __name__ == '__main__':
    main()
