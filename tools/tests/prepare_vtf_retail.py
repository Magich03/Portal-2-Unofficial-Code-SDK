"""Prepare workspace-only VTF fixtures from read-only retail VPKs."""
import argparse
from contextlib import ExitStack
import hashlib
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import vpk_find

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game', type=Path, default=vpk_find.GAME)
    args = parser.parse_args()
    folder = vpk_find.ROOT / 'build/vtf-retail-fixtures'
    folder.mkdir(parents=True, exist_ok=True)
    bindings = []
    with ExitStack() as stack:
        handles = {}
        for mount in ('portal2', 'portal2_dlc1', 'portal2_dlc2', 'update'):
            archive = args.game / mount / 'pak01_dir.vpk'
            if not archive.is_file():
                continue
            for name, (arc, offset, length, preload, directory_end) in vpk_find.entries(archive, True):
                if not name.lower().endswith('.vtf'):
                    continue
                part = archive if arc == 0x7fff else archive.with_name(archive.name.replace('_dir.vpk', f'_{arc:03d}.vpk'))
                if part not in handles:
                    handles[part] = stack.enter_context(part.open('rb'))
                handle = handles[part]
                handle.seek(offset + (directory_end if arc == 0x7fff else 0))
                tail = handle.read(length)
                if len(tail) != length:
                    raise RuntimeError('Truncated archive entry: ' + name)
                data = preload + tail
                target = folder / (str(len(bindings)).zfill(4) + '.vtf')
                target.write_bytes(data)
                bindings.append({'archive': str(archive), 'entry': name, 'path': str(target.resolve()), 'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()})
    if not bindings:
        raise RuntimeError('No retail textures found')
    (folder / 'bindings.json').write_text(json.dumps(bindings, indent=2) + '\n')
    (folder / 'manifest.txt').write_text(''.join(item['path'] + '\n' for item in bindings))
    print('Prepared', len(bindings), 'retail textures:', sum(item['bytes'] for item in bindings), 'bytes')
if __name__ == '__main__':
    main()
