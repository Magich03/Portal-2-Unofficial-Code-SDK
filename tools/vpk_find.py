"""Search Valve VPK directory files for paths containing a substring.

Usage: python vpk_find.py SUBSTRING [VPK_DIR ...]
Defaults to the retail Portal 2 and P2ASW content VPKs. Read-only.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = Path(r'D:\SteamLibrary\steamapps\common\Portal 2')
DEFAULT = [GAME / 'portal2/pak01_dir.vpk', GAME / 'portal2_dlc1/pak01_dir.vpk', GAME / 'portal2_dlc2/pak01_dir.vpk',
           GAME / 'update/pak01_dir.vpk', ROOT / 'game/portal2asw/pak01_dir.vpk']


def cstr(buf, pos):
    end = buf.index(b'\0', pos)
    return buf[pos:end].decode('latin1'), end + 1


def entries(path, with_info=False):
    data = Path(path).read_bytes()
    sig, ver, tree = struct.unpack_from('<III', data, 0)
    header = 12 if ver == 1 else 28
    pos = header
    end = pos + tree
    while pos < end:
        ext, pos = cstr(data, pos)
        if not ext:
            break
        while True:
            folder, pos = cstr(data, pos)
            if not folder:
                break
            while True:
                name, pos = cstr(data, pos)
                if not name:
                    break
                crc, pre, arc, off, length, term = struct.unpack_from('<IHHIIH', data, pos)
                full = f'{folder.strip()}/{name}.{ext}'.lstrip('/')
                if with_info:
                    yield full, (arc, off, length, data[pos + 18:pos + 18 + pre], header + tree)
                else:
                    yield full
                pos += 18 + pre


def extract(vpk, wanted):
    """Return the bytes of one file stored in a VPK."""
    vpk = Path(vpk)
    for name, (arc, off, length, preload, dir_end) in entries(vpk, True):
        if name.lower() != wanted.lower():
            continue
        if arc == 0x7FFF:
            return preload + vpk.read_bytes()[dir_end + off:dir_end + off + length]
        part = vpk.with_name(vpk.name.replace('_dir.vpk', f'_{arc:03d}.vpk'))
        with part.open('rb') as f:
            f.seek(off)
            return preload + f.read(length)
    raise FileNotFoundError(wanted)


def main():
    needle = sys.argv[1].lower()
    vpks = [Path(p) for p in sys.argv[2:]] or DEFAULT
    for vpk in vpks:
        if not vpk.is_file():
            continue
        for e in entries(vpk):
            if needle in e.lower():
                print(f'{vpk.parent.name}/{vpk.name}: {e}')


if __name__ == '__main__':
    main()
