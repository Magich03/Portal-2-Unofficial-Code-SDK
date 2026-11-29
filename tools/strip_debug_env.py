"""Remove environment-gated port bring-up diagnostics (getenv( "P2N_..." )).

Removes:
  - `static const bool X = getenv( "P2N_..." ) != NULL;` and every `if ( X ... )` statement,
  - every `if ( ... getenv( "P2N_..." ) ... )` statement (with its block or single statement),
  - comment lines directly above a removed statement that mention P2N_.

Prints a unified diff per file; pass --write to apply.
Usage: python strip_debug_env.py FILE... [--write]
"""
import argparse
import difflib
import re
from pathlib import Path

ENV = re.compile(r'getenv\(\s*"P2N_\w+"\s*\)')


def match_paren(s, i):
    """s[i] == '('; returns index after the matching ')'."""
    depth = 0
    while i < len(s):
        c = s[i]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                return i + 1
        elif c in '"\'':
            i = skip_literal(s, i)
            continue
        i += 1
    raise ValueError('unbalanced parentheses')


def skip_literal(s, i):
    q = s[i]
    i += 1
    while s[i] != q:
        i += 2 if s[i] == '\\' else 1
    return i + 1


def statement_end(s, i):
    """Index after the statement starting at s[i] (a block or up to ';')."""
    while s[i] in ' \t\r\n':
        i += 1
    if s[i] == '{':
        depth = 0
        while True:
            c = s[i]
            if c in '"\'':
                i = skip_literal(s, i)
                continue
            if s.startswith('//', i):
                i = s.index('\n', i)
                continue
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
    if s.startswith('if', i) and not s[i + 2].isalnum():
        return if_end(s, i)
    depth = 0
    while True:
        c = s[i]
        if c in '"\'':
            i = skip_literal(s, i)
            continue
        if c in '({':
            depth += 1
        elif c in ')}':
            depth -= 1
        elif c == ';' and depth == 0:
            return i + 1
        i += 1


def if_end(s, i):
    """s[i:] starts with 'if'; returns index after the whole if statement."""
    j = match_paren(s, s.index('(', i))
    return statement_end(s, j)


def line_start(s, i):
    return s.rfind('\n', 0, i) + 1


def remove_span(s, a, b):
    """Remove s[a:b] plus whole lines it occupied, and P2N_ comments directly above."""
    a = line_start(s, a)
    nl = s.find('\n', b)
    b = len(s) if nl == -1 else nl + 1
    while True:
        prev = line_start(s, a - 1) if a > 0 else 0
        line = s[prev:a]
        if a > 0 and line.strip().startswith('//') and ('P2N_' in line or line.strip() == '//'):
            a = prev
        else:
            break
    return s[:a] + s[b:]


def strip(s):
    # Flags cached in static locals.
    for m in list(re.finditer(r'^[ \t]*static const bool (\w+) = ' + ENV.pattern + r' != NULL;[^\n]*\n', s, re.M)):
        pass
    while True:
        m = re.search(r'^[ \t]*static const bool (\w+) = ' + ENV.pattern + r' != NULL;[^\n]*\n', s, re.M)
        if not m:
            break
        name = m.group(1)
        s = remove_span(s, m.start(), m.end() - 1)
        while True:
            u = re.search(r'\bif\s*\(\s*!?\s*\(?\s*' + name + r'\b', s)
            if not u:
                break
            s = remove_span(s, u.start(), if_end(s, u.start()))
    # Inline conditions.
    while True:
        m = ENV.search(s)
        if not m:
            break
        k = s.rfind('if', 0, m.start())
        while k > 0 and (s[k - 1].isalnum() or s[k - 1] == '_'):
            k = s.rfind('if', 0, k)
        s = remove_span(s, k, if_end(s, k))
    return s


def tidy(old, s):
    """Drop static locals the removed diagnostics left unused, and emptied #ifdef blocks."""
    for m in re.finditer(r'^[ \t]*static [\w ]+? (s_\w+)(?:\[[^\]]*\])? = [^;\n]+;[ \t]*\n', old, re.M):
        name = m.group(1)
        uses = re.findall(r'\b' + name + r'\b', s)
        if not uses:
            continue
        # Only its declaration and plain assignments remain.
        lines = [l for l in s.split('\n') if re.search(r'\b' + name + r'\b', l)]
        if all(re.match(r'^\s*(static [\w ]+? )?' + name + r'\b(\[[^\]]*\])?\s*=[^=]', l) for l in lines):
            s = '\n'.join(l for l in s.split('\n') if not re.search(r'\b' + name + r'\b', l))
    s = re.sub(r'^[ \t]*#ifdef (\w+)[ \t]*\n(?:[ \t]*\n)*[ \t]*#endif[^\n]*\n', '', s, flags=re.M)
    return s


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('files', nargs='+', type=Path)
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args()
    for f in args.files:
        old = f.read_text(encoding='latin-1')
        new = tidy(old, strip(old))
        if new == old:
            continue
        print(''.join(difflib.unified_diff(old.splitlines(True), new.splitlines(True), str(f), str(f), n=1)))
        if args.write:
            f.write_text(new, encoding='latin-1')


if __name__ == '__main__':
    main()
