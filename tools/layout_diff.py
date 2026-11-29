"""Side-by-side vtable diff (Portal 2 reference vs our build) for header edits.

Usage: python layout_diff.py client|server TYPE [TYPE...] [--all]
Prints only differing rows unless --all. Signatures are C++ declarators.
"""
import difflib
import sys

import pdbtypes
from gen_adapters import Layout, sig


def rows(lay):
    out = []
    for off in sorted(lay.tables):
        for slot, m in sorted(lay.slots(off).items()):
            out.append((off, slot, m['sname'], sig(m), m['owner']))
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    side, types = args[0], args[1:]
    show_all = '--all' in sys.argv
    ours = pdbtypes.load_closure(pdbtypes.OURS[side], types)
    ref = pdbtypes.load_closure(pdbtypes.REFERENCE[side], types)
    for t in types:
        if t not in ref or t not in ours:
            print(f'== {t}: missing in {"reference" if t not in ref else "ours"}')
            continue
        a, b = rows(Layout(ref, t)), rows(Layout(ours, t))
        ka = [(r[0], r[2], r[3]) for r in a]
        kb = [(r[0], r[2], r[3]) for r in b]
        print(f'== {t}: Portal 2 {len(a)} slots, ours {len(b)} slots')
        sm = difflib.SequenceMatcher(a=ka, b=kb, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal' and not show_all:
                continue
            for r in a[i1:i2]:
                print(f'  {"=" if op == "equal" else "P2"} +{r[0]} [{r[1]:3d}] {r[2]} {r[3]}   ({r[4]})')
            if op != 'equal':
                for r in b[j1:j2]:
                    print(f'  US +{r[0]} [{r[1]:3d}] {r[2]} {r[3]}   ({r[4]})')
                print('  --')


if __name__ == '__main__':
    main()
