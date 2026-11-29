"""Verify that interfaces are declared natively (Portal 2 layout) and no longer adapted.

For each named interface and side, compares our compiled declaration - read from the
CMake compiler PDB, which holds only our translation units' types - with the Portal 2
development PDB: every virtual slot's name, parameters, return type and const-ness.
Then checks that the generated adapter source no longer defines an adapter for it.

Usage: python verify_native_interface.py IEngineTrace IDataCacheClient ... [--out FILE]
"""
import argparse
import json
import re
from pathlib import Path

from gen_adapters import WIN32_MACROS

import pdbtypes

COMPILER_PDB = {side: pdbtypes.ROOT / f'build/cmake/windows-x86/{side}.dir/RelWithDebInfo/vc143.pdb'
                for side in ('client', 'server')}
ADAPTERS = {side: pdbtypes.ROOT / f'src/game/shared/portal2_native/native_adapters_{side}.cpp'
            for side in ('client', 'server')}


def slots(t):
    result = {}
    for m in t['methods']:
        if m.get('offset') is None or m['name'].endswith('__vecDelDtor'):
            continue
        name = m['name'].rsplit('::', 1)[-1]
        # The reference PDB names some methods through Windows A/W macros (LoadCursorFromFileA).
        if name[:-1] in WIN32_MACROS and name[-1] in 'AW':
            name = name[:-1]
        result[m['offset']] = (name, tuple(m['params']), m['ret'], bool(m.get('const')))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('interfaces', nargs='+')
    parser.add_argument('--out', type=Path)
    parser.add_argument('--allow-prefix', nargs='*', default=[], help='interfaces whose engine table may continue past our last declared slot')
    args = parser.parse_args()

    reference = pdbtypes.load(pdbtypes.REFERENCE['client'], args.interfaces)
    report = {}
    failures = []
    for side in ('client', 'server'):
        ours = pdbtypes.load(COMPILER_PDB[side], args.interfaces)
        adapters = ADAPTERS[side].read_text(encoding='utf-8', errors='replace')
        for name in args.interfaces:
            if name not in ours:
                report.setdefault(name, {})[side] = 'not compiled on this side'
                continue
            own, ref = slots(ours[name]), slots(reference[name])
            keys = sorted(set(own) | set(ref))
            if name in args.allow_prefix:
                keys = [k for k in keys if k in own]          # the engine's tail beyond ours is not declared
            diffs = {k: dict(ours=own.get(k), reference=ref.get(k)) for k in keys if own.get(k) != ref.get(k)}
            mangled = name.replace('::', '__')
            adapted = re.search(rf'class CNative(Fwd|Rev)_{re.escape(mangled)}', adapters) is not None
            if diffs:
                failures.append(f'{side} {name}: {len(diffs)} slot differences')
            if adapted:
                failures.append(f'{side} {name}: still adapted')
            report.setdefault(name, {})[side] = dict(slots=len(own), reference_slots=len(ref), prefix=name in args.allow_prefix, matches_reference=not diffs,
                                                     differences=diffs, adapter_present=adapted)
    if args.out:
        args.out.write_text(json.dumps(dict(reference=str(pdbtypes.REFERENCE['client']),
            ours={s: str(p) for s, p in COMPILER_PDB.items()}, interfaces=report), indent=2, default=list) + '\n',
            encoding='utf-8')
    if failures:
        raise SystemExit('\n'.join(failures))
    print('Native declarations match the Portal 2 reference and are not adapted: ' + ', '.join(args.interfaces))


if __name__ == '__main__':
    main()
