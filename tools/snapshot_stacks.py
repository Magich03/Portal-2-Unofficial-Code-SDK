"""Print a symbolized stack scan of every thread of a running portal2.exe.

Works while another debugger (run_debug.py) is attached: threads are only
suspended for the moment it takes to copy their context and stack.
Usage: python snapshot_stacks.py [--pid PID] [--all]
"""
import argparse
import ctypes
import ctypes.wintypes as wt
import struct
import subprocess
from pathlib import Path

import run_debug as rd

k32 = rd.k32
psapi = ctypes.WinDLL('psapi', use_last_error=True)
TH32CS_SNAPTHREAD = 0x4


class THREADENTRY32(ctypes.Structure):
    _fields_ = [('dwSize', wt.DWORD), ('cntUsage', wt.DWORD), ('th32ThreadID', wt.DWORD),
                ('th32OwnerProcessID', wt.DWORD), ('tpBasePri', wt.LONG), ('tpDeltaPri', wt.LONG), ('dwFlags', wt.DWORD)]


k32.CreateToolhelp32Snapshot.restype = wt.HANDLE
k32.Thread32First.argtypes = [wt.HANDLE, ctypes.POINTER(THREADENTRY32)]
k32.Thread32Next.argtypes = [wt.HANDLE, ctypes.POINTER(THREADENTRY32)]
k32.OpenThread.restype = wt.HANDLE
k32.OpenProcess.restype = wt.HANDLE
psapi.EnumProcessModulesEx.argtypes = [wt.HANDLE, ctypes.POINTER(wt.HMODULE), wt.DWORD, ctypes.POINTER(wt.DWORD), wt.DWORD]
psapi.GetModuleFileNameExW.argtypes = [wt.HANDLE, wt.HMODULE, wt.LPWSTR, wt.DWORD]


class Snapshot(rd.Debugger):
    def attach(self, pid):
        self.hproc = k32.OpenProcess(0x1F0FFF, False, pid)
        if not self.hproc:
            raise SystemExit(f'OpenProcess failed: {ctypes.get_last_error()}')
        rd.dbghelp.SymSetOptions(0x2 | 0x10 | 0x200)
        rd.dbghelp.SymInitializeW(self.hproc, f'{rd.MOD / "bin"};{rd.GAME / "bin"};{rd.GAME / "portal2/bin"}', False)
        mods = (wt.HMODULE * 1024)()
        need = wt.DWORD()
        psapi.EnumProcessModulesEx(self.hproc, mods, ctypes.sizeof(mods), ctypes.byref(need), 0x1)  # 32-bit
        buf = ctypes.create_unicode_buffer(1024)
        for i in range(need.value // ctypes.sizeof(wt.HMODULE)):
            base = mods[i] or 0
            psapi.GetModuleFileNameExW(self.hproc, mods[i], buf, 1024)
            size = self.image_size(base)
            self.modules[base] = (buf.value, size)
            rd.dbghelp.SymLoadModuleExW(self.hproc, None, buf.value, None, base, size, None, 0)

    def out(self, s):
        print(s)


def threads_of(pid):
    snap = k32.CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0)
    te = THREADENTRY32()
    te.dwSize = ctypes.sizeof(te)
    ok = k32.Thread32First(snap, ctypes.byref(te))
    out = []
    while ok:
        if te.th32OwnerProcessID == pid:
            out.append(te.th32ThreadID)
        ok = k32.Thread32Next(snap, ctypes.byref(te))
    k32.CloseHandle(snap)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pid', type=int)
    ap.add_argument('--all', action='store_true', help='include threads parked in the kernel only')
    a = ap.parse_args()
    pid = a.pid
    if not pid:
        out = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq portal2.exe', '/FO', 'CSV', '/NH'], capture_output=True, text=True).stdout
        pid = int(out.split(',')[1].strip('"'))
    s = Snapshot(None)
    s.attach(pid)
    for tid in threads_of(pid):
        h = k32.OpenThread(0x1FFFFF, False, tid)
        if not h:
            continue
        k32.SuspendThread(h)
        ctx = rd.WOW64_CONTEXT()
        ctx.ContextFlags = rd.WOW64_CONTEXT_FULL
        k32.Wow64GetThreadContext(h, ctypes.byref(ctx))
        data = b''
        addr = ctx.Esp
        while len(data) < 0x6000:
            chunk = s.read(addr, 0x1000 - (addr & 0xFFF))
            if not chunk:
                break
            data += chunk
            addr += len(chunk)
        k32.ResumeThread(h)
        k32.CloseHandle(h)
        frames = [s.describe(ctx.Eip)]
        for i in range(0, len(data) - 3, 4):
            v = struct.unpack_from('<I', data, i)[0]
            base, path = s.module_at(v)
            if base is None or v - base < 0x1000:
                continue
            prev = s.read(v - 6, 6) or b''
            if len(prev) == 6 and (prev[1] == 0xE8 or prev[4] == 0xFF or prev[0] == 0xFF):
                frames.append(s.describe(v))
            if len(frames) >= 28:
                break
        interesting = any(m in ' '.join(frames).lower() for m in ('client.dll', 'server.dll', 'engine.dll', 'materialsystem', 'shaderapi'))
        if a.all or interesting:
            print(f'\n--- thread {tid}  eip={ctx.Eip:08x}')
            for f in frames:
                print('   ', f)


if __name__ == '__main__':
    main()
