"""Build game/portal2asw_content: a content-only view of game/portal2asw.

The engine loads DLLs from the bin folder of every mounted game directory.
game/portal2asw/bin holds Alien Swarm builds (game_shader_dx9.dll,
matchmaking.dll) that must never load into retail Portal 2, so the native
gameinfo mounts this view instead. Folders are directory junctions and files
are hard links: nothing is copied, and bin/ and shaders/ are left out.
"""
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'game/portal2asw'
DST = ROOT / 'game/portal2asw_content'
EXCLUDE = {'bin', 'shaders', 'gameinfo.txt', 'run_server.bat', 'steam.inf'}


def main():
    # Idempotent: only missing links are created, so it is safe while the game
    # runs (it holds the VPKs open).
    DST.mkdir(parents=True, exist_ok=True)
    for entry in sorted(SRC.iterdir()):
        if entry.name.lower() in EXCLUDE:
            continue
        target = DST / entry.name
        if target.exists() or target.is_junction():
            continue
        if entry.is_dir():
            subprocess.run(['cmd', '/c', 'mklink', '/J', str(target), str(entry)], check=True,
                           capture_output=True)
        else:
            os.link(entry, target)
        print('mounted', entry.name)

    # The engine loads resource/<game folder>_<language>.txt; alias the mod's files.
    res = ROOT / 'game/portal2_native/resource'
    res.mkdir(parents=True, exist_ok=True)
    for f in (SRC / 'resource').glob('portal2asw_*.txt'):
        alias = res / f.name.replace('portal2asw_', 'portal2_native_', 1)
        if alias.exists():
            continue
        os.link(f, alias)
    print('localization aliases in', res)


if __name__ == '__main__':
    main()
