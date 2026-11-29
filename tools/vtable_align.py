"""Show how our compiled virtual table lines up with the Portal 2 reference.

Prints a sequence diff of method names (with signatures where they differ), so the
header edits needed to reach the Portal 2 declaration order are easy to read.

Usage: python vtable_align.py vgui::ISurface IBorder ... [--side client|server]
"""
import argparse
import difflib

import pdbtypes
from verify_native_interface import COMPILER_PDB, slots


def describe(entry):
    name, params, ret, const = entry
    return f"{ret} {name}( {', '.join(p.rstrip('@').strip() for p in params)} ){' const' if const else ''}"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('interfaces', nargs='+')
    parser.add_argument('--side', default='client', choices=['client', 'server'])
    args = parser.parse_args()

    reference = pdbtypes.load(pdbtypes.REFERENCE[args.side], args.interfaces)
    ours = pdbtypes.load(COMPILER_PDB[args.side], args.interfaces)
    for name in args.interfaces:
        if name not in ours or name not in reference:
            print(f'== {name}: missing ({"ours" if name not in ours else "reference"})')
            continue
        own = [describe(e) for _, e in sorted(slots(ours[name]).items())]
        ref = [describe(e) for _, e in sorted(slots(reference[name]).items())]
        print(f'== {name}: ours {len(own)} slots, Portal 2 {len(ref)} slots')
        matcher = difflib.SequenceMatcher(a=own, b=ref, autojunk=False)
        for tag, i1, i2, j1, j2 in matcher.get_opcodes():
            if tag == 'equal':
                continue
            for k in range(i1, i2):
                print(f'  - ours  [{k:3}] {own[k]}')
            for k in range(j1, j2):
                print(f'  + P2    [{k:3}] {ref[k]}')


if __name__ == '__main__':
    main()
