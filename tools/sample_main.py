"""Sample the running game's main thread: CGame active flag and hottest call sites.

Usage: python sample_main.py [samples]
"""
import collections
import ctypes
import struct
import subprocess
import sys
import time

import run_debug as rd
import snapshot_stacks as ss

ENGINE_CGAME_PTR = 0x44319c     # retail engine.dll: global CGame* (see README_NATIVE.md)
CGAME_ACTIVE_OFFSET = 0x34      # CGame::m_bActiveApp


def main():
    samples = int(sys.argv[1]) if len(sys.argv) > 1 else 200
    out = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq portal2.exe', '/FO', 'CSV', '/NH'],
                         capture_output=True, text=True).stdout
    pid = int(out.split(',')[1].strip('"'))
    s = ss.Snapshot(None)
    s.attach(pid)
    eng = next(b for b, (p, _) in s.modules.items() if p.lower().endswith('engine.dll'))
    game = struct.unpack('<I', s.read(eng + ENGINE_CGAME_PTR, 4))[0]
    print('CGame active flag =', s.read(game + CGAME_ACTIVE_OFFSET, 1)[0])
    h = rd.k32.OpenThread(0x1FFFFF, False, ss.threads_of(pid)[0])
    tops = collections.Counter()
    interesting = ('client.dll', 'engine.dll', 'vgui2', 'vguimatsurface', 'inputsystem')
    for _ in range(samples):
        rd.k32.SuspendThread(h)
        ctx = rd.WOW64_CONTEXT()
        ctx.ContextFlags = rd.WOW64_CONTEXT_FULL
        rd.k32.Wow64GetThreadContext(h, ctypes.byref(ctx))
        data = s.read(ctx.Esp, 0x1000) or b''
        rd.k32.ResumeThread(h)
        frames = []
        for i in range(0, len(data) - 3, 4):
            v = struct.unpack_from('<I', data, i)[0]
            base, path = s.module_at(v)
            if base and v - base > 0x1000 and any(m in path.lower() for m in interesting):
                prev = s.read(v - 6, 6) or b''
                if len(prev) == 6 and (prev[1] == 0xE8 or prev[4] == 0xFF or prev[0] == 0xFF):
                    frames.append(s.describe(v))
            if len(frames) >= 3:
                break
        tops[' <- '.join(frames)] += 1
        time.sleep(0.01)
    for f, c in tops.most_common(10):
        print(c, f)


if __name__ == '__main__':
    main()
