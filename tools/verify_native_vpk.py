"""Validate the maintained native VPK declarations against Portal 2 PDB layouts.

This checks data layout only; nonvirtual method behavior and signatures require
separate implementation tests before the library can replace game dependencies.
"""
import argparse
import hashlib
import json
from pathlib import Path

import pdbtypes

NAMES = ['CPackedStore', 'CPackedStoreFileHandle', 'FileHandleTracker_t']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pdb', type=Path, default=pdbtypes.ROOT /
                        'build/cmake/windows-x86/lib/RelWithDebInfo/vpk_native_layout.pdb')
    parser.add_argument('--reference', type=Path, default=Path(pdbtypes.REFERENCE['client']))
    parser.add_argument('--out', type=Path, default=pdbtypes.ROOT / 'evidence/vpk-native-layout.json')
    args = parser.parse_args()
    ours = pdbtypes.load(args.pdb, NAMES)
    reference = pdbtypes.load(args.reference, NAMES)
    report, failures = {}, []
    for name in NAMES:
        a, b = ours.get(name), reference.get(name)
        match = bool(a and b and a['size'] > 0 and
                     all(a.get(k) == b.get(k) for k in ('size', 'fields', 'bases')))
        report[name] = {'matches': match, 'candidate': a, 'reference': b}
        if not match:
            failures.append(name)
    args.out.write_text(json.dumps({
        'compiler_pdb': str(args.pdb),
        'compiler_pdb_sha256': hashlib.sha256(args.pdb.read_bytes()).hexdigest(),
        'reference_pdb': str(args.reference),
        'types': report, 'failures': failures,
        'limitations': 'Data layout only; implementation, file formats and behavioral parity remain unverified.'
    }, indent=2) + '\n', encoding='utf-8')
    if failures:
        raise SystemExit('Native VPK layout mismatch: ' + ', '.join(failures))
    print('Native VPK: all three types match sizes, field offsets/types and bases.')


if __name__ == '__main__':
    main()
