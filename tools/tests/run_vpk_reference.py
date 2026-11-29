"""Record VPK archive behavior without accessing game content or deployed DLLs."""
import argparse
import ctypes
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import struct
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]


def inspect_archive(directory):
    """Independently parse the VPK v1 entries emitted by this fixture."""
    raw = (directory/'fixture_dir.vpk').read_bytes()
    marker, version, tree_size = struct.unpack_from('<III', raw)
    if marker != 0x55aa1234 or version != 1:
        raise ValueError('Unexpected reference archive format')
    end, pos = 12 + tree_size, 12

    def string():
        nonlocal pos
        stop = raw.index(b'\0', pos, end)
        value = raw[pos:stop].decode('ascii')
        pos = stop + 1
        return value

    entries = {}
    while True:
        extension = string()
        if not extension:
            break
        while True:
            path = string()
            if not path:
                break
            while True:
                name = string()
                if not name:
                    break
                if pos + 6 > end:
                    raise ValueError('Truncated entry')
                crc, preload = struct.unpack_from('<IH', raw, pos)
                pos += 6
                parts = []
                while True:
                    if pos+2>end:
                        raise ValueError('Truncated part index')
                    chunk, = struct.unpack_from('<H',raw,pos)
                    if chunk==0xffff:
                        pos+=2
                        break
                    if pos+10>end:
                        raise ValueError('Truncated part descriptor')
                    chunk,offset,length=struct.unpack_from('<HII',raw,pos)
                    parts.append({'chunk':chunk,'offset':offset,'body_length':length})
                    pos+=10
                if not parts or pos + preload > end:
                    raise ValueError('Unexpected entry framing')
                prefix = raw[pos:pos+preload]
                pos += preload
                chunk,offset,length=(parts[0][k] for k in ('chunk','offset','body_length'))
                body = raw[end:] if chunk == 0x7fff else (directory/f'fixture_{chunk:03d}.vpk').read_bytes()
                payload = prefix + body[offset:offset+length]
                if len(payload) != preload+length or zlib.crc32(payload) != crc:
                    raise ValueError('Payload length/CRC mismatch')
                key = ('' if path == ' ' else path+'/') + name + ('' if extension == ' ' else '.'+extension)
                if key in entries:
                    raise ValueError('Duplicate directory entry')
                entries[key] = {'preload': preload, 'chunk': chunk, 'offset': offset,
                                'body_length': length, 'crc': crc, 'payload_hex': payload.hex(),'parts':parts}
    if pos != end:
        raise ValueError('Directory length mismatch')
    expected = {'folder/alpha.txt': b'replacement-payload-with-new-content',
                'root.dat': b'preload-only', 'folder/sub/child.txt': b'xy',
                'folder/beta.txt': b'xy', 'folder/sub.deep/leaf.bin': b'xy',
                'folder/multipart.bin': b'part-body', 'later.dat': b'later'}
    if {k: bytes.fromhex(v['payload_hex']) for k,v in entries.items()} != expected:
        raise ValueError('Unexpected round-trip data')
    return {'version': version, 'directory_size': tree_size, 'entries': entries}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime-dir', type=Path, required=True)
    parser.add_argument('--multi', action='store_true')
    parser.add_argument('--native', action='store_true', help='Run the source implementation and compare to recorded oracle output')
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    env = {k.upper(): v for k, v in os.environ.items()}
    env['PATH'] = str(args.runtime_dir.resolve()) + os.pathsep + env.get('PATH', '')
    directory = Path(tempfile.mkdtemp(prefix='vpk-reference-', dir=ROOT / 'build'))
    variant = 'native' if args.native else 'reference'
    exe = ROOT / f'build/cmake/windows-x86/bin/RelWithDebInfo/vpk_{variant}_probe.exe'
    command = [str(exe), 'fixture'] + (['multi'] if args.multi else [])
    result = subprocess.run(command, cwd=directory, env=env,
                            capture_output=True, text=True, timeout=30)
    files = {p.name: {'bytes': p.stat().st_size,
                     'sha256': hashlib.sha256(p.read_bytes()).hexdigest(),
                     'hex': p.read_bytes().hex()}
             for p in directory.iterdir() if p.is_file()}
    expected_records = ['empty\t1', 'add\t0', 'same\t1', 'update\t2', 'preload\t0',
                        'written', 'reopened\t0', 'open\tmissing.txt\t0',
                        'extra\t0\t0', 'extra\t1\t0', 'extra\t2\t0','multipart\t0',
                        'repack\t2','append\t0','rewritten']
    diagnostics, lines = [], []
    diagnostic_patterns = [
        r"CDynamicFunction: Loading library 'Kernel32\.dll' \([0-9A-Fa-f]+\)",
        r"CDynamicFunction: Lookup of 'TryEnterCriticalSection' in 'Kernel32\.dll': [0-9A-Fa-f]+",
        r"CDynamicFunction: Closing library 'Kernel32\.dll' \([0-9A-Fa-f]+\)"]
    for line in result.stdout.splitlines():
        if any(re.fullmatch(pattern,line) for pattern in diagnostic_patterns):
            diagnostics.append(line)
        else:
            lines.append(line)
    records = '\n'.join(lines)+'\n'
    valid = (result.returncode == 0 and len(lines) == 38 and len(files) > 0
             and all(line in lines for line in expected_records))
    valid = valid and all(sum(line.startswith(f'{kind}\t{i}\t') for line in lines)==1
                          for kind in ('list','dirs') for i in range(9))
    parsed, parse_error = None, None
    if valid:
        try:
            parsed = inspect_archive(directory)
        except (ValueError, OSError, struct.error) as exc:
            parse_error = str(exc)
            valid = False
    report = {'returncode': result.returncode, 'stdout': result.stdout,
              'records': records, 'support_library_diagnostics': diagnostics,
              'stderr': result.stderr, 'directory': str(directory), 'files': files,
              'recording_valid': valid, 'exe_sha256': hashlib.sha256(exe.read_bytes()).hexdigest(),
              'parsed_archive': parsed, 'parse_error': parse_error,
              'archive_sha256': hashlib.sha256((ROOT/'src/lib/public/vpklib.lib').read_bytes()).hexdigest(),
              'runtime_directory': str(args.runtime_dir.resolve()),
              'limitations': 'Legacy archive characterization, not replacement or retail engine behavior validation.'}
    mode = 'multi' if args.multi else 'embedded'
    if args.native:
        oracle = json.loads((ROOT/f'evidence/vpk-reference-{mode}.json').read_text())
        matches = oracle['recording_valid'] and records == oracle.get('records',oracle['stdout']) and files == oracle['files']
        report['reference_matches'] = matches
        report['limitations'] = 'Fixture parity only; multipart, other formats, listing and broader behavior remain unverified.'
        valid = valid and matches
    report['recording_valid'] = valid
    (ROOT/f'evidence/vpk-{variant}-{mode}.json').write_text(json.dumps(report, indent=2)+'\n')
    print(result.stdout, end='')
    print(result.stderr, end='')
    if not valid:
        raise SystemExit(f'Incomplete VPK reference recording: {result.returncode}')
    print(f'Recorded {len(files)} synthetic archive files in {directory}')


if __name__ == '__main__':
    main()
