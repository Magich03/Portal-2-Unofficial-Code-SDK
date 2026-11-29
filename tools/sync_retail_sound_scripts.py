"""Copy retail Portal 2's sound scripts into the native mod so they win over P2ASW's.

P2ASW ships its own copies of several sound scripts in portal2asw_content/scripts, and
that directory comes before the retail game directories in the mod's search path. Its
voice-over scripts point at sound/vo_converted/ (files P2ASW re-encoded because the
Alien Swarm engine could not play Portal 2's VO); some of those are .mp3 or missing,
and the retail engine plays the original sound/vo/ files fine. Its manifest also lacks
the DLC sound scripts and its operator stacks are an older revision.

This copies the newest retail version of each file (portal2_dlc2, then portal2_dlc1,
then portal2) into game/portal2_native/scripts, which is first in the search path.
Retail and P2ASW files are only read, never modified.

Usage: python sync_retail_sound_scripts.py
"""
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = Path(r'D:\SteamLibrary\steamapps\common\Portal 2')
SEARCH = ['portal2_dlc2', 'portal2_dlc1', 'portal2']
DEST = ROOT / 'game/portal2_native/scripts'

FILES = [
    'game_sounds_manifest.txt',
    'sound_operator_stacks.txt',
    'soundmixers.txt',
    'soundscapes_manifest.txt',
    'game_sounds_vo.txt',
    'game_sounds_auto_generated.txt',
    'game_sounds_announcer_auto_generated.txt',
    'game_sounds_cave_auto_generated.txt',
    'game_sounds_cores_auto_generated.txt',
    'game_sounds_sphere03_auto_generated.txt',
    'game_sounds_turret_auto_generated.txt',
]


def main():
    DEST.mkdir(parents=True, exist_ok=True)
    for name in FILES:
        for d in SEARCH:
            src = GAME / d / 'scripts' / name
            if src.is_file():
                shutil.copyfile(src, DEST / name)
                print(f'{name}: {d}')
                break
        else:
            print(f'{name}: not found in retail, skipped')


if __name__ == '__main__':
    main()
