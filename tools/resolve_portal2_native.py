"""Resolve PORTAL2_NATIVE conditionals as if the macro were always defined.

The SDK targets Portal 2 only, so code under PORTAL2_NATIVE is simply Portal 2
code. Conditionals that test the macro are removed: the PORTAL2_NATIVE branch
is kept, the other branch is dropped. Conditions combined with other macros
keep only the other part. Unknown condition forms stop the tool.

Usage: python resolve_portal2_native.py FILE... [--write]
"""
import argparse
import difflib
import re
from pathlib import Path

MACRO = re.compile(r'\bPORTAL2_NATIVE\b')
DEF = r'defined\s*\(?\s*PORTAL2_NATIVE\s*\)?'

# Conditions -> True, False, or a replacement condition string.
SIMPLIFY = [
    (rf'^{DEF}$', True),
    (rf'^!\s*{DEF}$', False),
    (rf'^{DEF}\s*&&\s*(.+)$', lambda m: m.group(1)),
    (rf'^!\s*{DEF}\s*&&\s*.+$', False),
    (rf'^.+\|\|\s*{DEF}$', True),
    (rf'^(defined\s*\(\s*INFESTED_DLL\s*\))\s*\|\|\s*\(\s*defined\s*\(\s*PORTAL2\s*\)\s*&&\s*!\s*{DEF}\s*\)$', lambda m: m.group(1)),
]


def evaluate(cond):
    cond = re.sub(r'\s*//.*$', '', cond).strip()
    for pat, result in SIMPLIFY:
        m = re.match(pat, cond)
        if m:
            return result(m) if callable(result) else result
    raise ValueError('unhandled condition: ' + cond)


def resolve(text):
    out = []
    # Stack entries: None for unrelated conditionals, or a dict for resolved ones.
    stack = []
    for line in text.splitlines(True):
        s = line.strip()
        d = re.match(r'#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)', s)
        emitting = all(e is None or e['emit'] for e in stack)
        if d:
            kind, rest = d.group(1), d.group(2).strip()
            if kind in ('ifdef', 'ifndef', 'if'):
                cond = rest
                if kind == 'ifdef':
                    cond = f'defined({rest.split()[0]})'
                elif kind == 'ifndef':
                    cond = f'!defined({rest.split()[0]})'
                if MACRO.search(cond) and not re.search(r'PORTAL2_NATIVE_\w', cond):
                    value = evaluate(cond)
                    if isinstance(value, str):
                        stack.append(None)
                        if emitting:
                            indent = line[:len(line) - len(line.lstrip())]
                            out.append(f'{indent}#if {value}\n')
                        continue
                    stack.append({'emit': value, 'value': value})
                    continue
                stack.append(None)
            elif kind == 'elif':
                if stack and stack[-1] is not None:
                    raise ValueError('#elif after a resolved PORTAL2_NATIVE condition')
            elif kind == 'else':
                if stack and stack[-1] is not None:
                    stack[-1]['emit'] = not stack[-1]['value']
                    continue
            elif kind == 'endif':
                top = stack.pop()
                if top is not None:
                    continue
        if all(e is None or e['emit'] for e in stack):
            out.append(line)
    if stack:
        raise ValueError('unbalanced conditionals')
    return ''.join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('files', nargs='+', type=Path)
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args()
    for f in args.files:
        old = f.read_text(encoding='latin-1')
        try:
            new = resolve(old)
        except ValueError as e:
            print(f'!! {f}: {e}')
            continue
        if new != old:
            print(''.join(difflib.unified_diff(old.splitlines(True), new.splitlines(True), str(f), str(f), n=0)))
            if args.write:
                f.write_text(new, encoding='latin-1')


if __name__ == '__main__':
    main()
