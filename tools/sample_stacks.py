"""Sample where a running (possibly hung) 32-bit Portal 2 process is spending time.

Usage: python sample_stacks.py [--samples N] [--pid PID]
Does not attach a debugger (works alongside run_debug.py): each sample suspends
a thread for a moment, reads EIP/ESP, and resumes it. Prints the hottest
thread's EIP histogram and a symbolized stack scan of its last sample.
"""
import argparse
import collections
import ctypes
import ctypes.wintypes as wt
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = Path(r'D:\SteamLibrary\steamapps\common\Portal 2')
MOD = ROOT / 'game/portal2_native'

k32 = ctypes.WinDLL('kernel32', use_last_error=True)
psapi = ctypes.WinDLL('psapi', use_last_error=True)
dbghelp = ctypes.WinDLL('dbghelp', use_last_error=True)


class WOW64_CONTEXT(ctypes.Structure):
    _fields_ = [('ContextFlags', wt.DWORD)] + [(n, wt.DWORD) for n in
               ('Dr0', 'Dr1', 'Dr2', 'Dr3', 'Dr6', 'Dr7')] + [('FloatSave', ctypes.c_byte * 112)] + \
              [(n, wt.DWORD) for n in ('SegGs', 'SegFs', 'SegEs', 'SegDs', 'Edi', 'Esi', 'Ebx', 'Edx', 'Ecx',
                                       'Eax', 'Ebp', 'Eip', 'SegCs', 'EFlags', 'Esp', 'SegSs')] + \
              [('ExtendedRegisters', ctypes.c_byte * 512)]


class THREADENTRY32(ctypes.Structure):
    _fields_ = [('dwSize', wt.DWORD), ('cntUsage', wt.DWORD), ('th32ThreadID', wt.DWORD),
                ('th32OwnerProcessID', wt.DWORD), ('tpBasePri', wt.LONG), ('tpDeltaPri', wt.LONG), ('dwFlags', wt.DWORD)]


class MODULEINFO(ctypes.Structure):
    _fields_ = [('lpBaseOfDll', ctypes.c_void_p), ('SizeOfImage', wt.DWORD), ('EntryPoint', ctypes.c_void_p)]


class SYMBOL_INFO(ctypes.Structure):
    _fields_ = [('SizeOfStruct', wt.ULONG), ('TypeIndex', wt.ULONG), ('Reserved', ctypes.c_ulonglong * 2),
                ('Index', wt.ULONG), ('Size', wt.ULONG), ('ModBase', ctypes.c_ulonglong), ('Flags', wt.ULONG),
                ('Value', ctypes.c_ulonglong), ('Address', ctypes.c_ulonglong), ('Register', wt.ULONG),
                ('Scope', wt.ULONG), ('Tag', wt.ULONG), ('NameLen', wt.ULONG), ('MaxNameLen', wt.ULONG),
                ('Name', ctypes.c_char * 512)]


class IMAGEHLP_LINE64(ctypes.Structure):
    _fields_ = [('SizeOfStruct', wt.DWORD), ('Key', ctypes.c_void_p), ('LineNumber', wt.DWORD),
                ('FileName', ctypes.c_char_p), ('Address', ctypes.c_ulonglong)]


k32.OpenProcess.restype = wt.HANDLE
k32.OpenThread.restype = wt.HANDLE
k32.CreateToolhelp32Snapshot.restype = wt.HANDLE
k32.Wow64GetThreadContext.argtypes = [wt.HANDLE, ctypes.POINTER(WOW64_CONTEXT)]
k32.SuspendThread.argtypes = [wt.HANDLE]
k32.ResumeThread.argtypes = [wt.HANDLE]
k32.CloseHandle.argtypes = [wt.HANDLE]
k32.ReadProcessMemory.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
psapi.EnumProcessModulesEx.argtypes = [wt.HANDLE, ctypes.POINTER(ctypes.c_void_p), wt.DWORD, ctypes.POINTER(wt.DWORD), wt.DWORD]
psapi.GetModuleFileNameExW.argtypes = [wt.HANDLE, ctypes.c_void_p, wt.LPWSTR, wt.DWORD]
psapi.GetModuleInformation.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.POINTER(MODULEINFO), wt.DWORD]
dbghelp.SymInitializeW.argtypes = [wt.HANDLE, wt.LPCWSTR, wt.BOOL]
dbghelp.SymLoadModuleExW.argtypes = [wt.HANDLE, wt.HANDLE, wt.LPCWSTR, wt.LPCWSTR, ctypes.c_ulonglong, wt.DWORD, ctypes.c_void_p, wt.DWORD]
dbghelp.SymLoadModuleExW.restype = ctypes.c_ulonglong
dbghelp.SymFromAddr.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.POINTER(ctypes.c_ulonglong), ctypes.POINTER(SYMBOL_INFO)]
dbghelp.SymGetLineFromAddr64.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.POINTER(wt.DWORD), ctypes.POINTER(IMAGEHLP_LINE64)]
dbghelp.SymSetOptions.argtypes = [wt.DWORD]

CONTEXT_FULL = 0x10007


def find_pid():
    out = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq portal2.exe', '/FO', 'CSV', '/NH'],
                         capture_output=True, text=True).stdout
    for line in out.splitlines():
        parts = line.strip('"').split('","')
        if len(parts) > 1 and parts[0].lower() == 'portal2.exe':
            return int(parts[1])
    raise SystemExit('portal2.exe is not running')


def threads(pid):
    snap = k32.CreateToolhelp32Snapshot(4, 0)
    te = THREADENTRY32()
    te.dwSize = ctypes.sizeof(te)
    ok = k32.Thread32First(snap, ctypes.byref(te))
    while ok:
        if te.th32OwnerProcessID == pid:
            yield te.th32ThreadID
        ok = k32.Thread32Next(snap, ctypes.byref(te))
    k32.CloseHandle(snap)


def modules(hproc):
    arr = (ctypes.c_void_p * 1024)()
    needed = wt.DWORD()
    psapi.EnumProcessModulesEx(hproc, arr, ctypes.sizeof(arr), ctypes.byref(needed), 1)  # LIST_MODULES_32BIT
    mods = []
    for i in range(needed.value // ctypes.sizeof(ctypes.c_void_p)):
        name = ctypes.create_unicode_buffer(520)
        psapi.GetModuleFileNameExW(hproc, arr[i], name, 520)
        info = MODULEINFO()
        psapi.GetModuleInformation(hproc, arr[i], ctypes.byref(info), ctypes.sizeof(info))
        mods.append((info.lpBaseOfDll or 0, info.SizeOfImage, name.value))
    return mods


class Symbols:
    def __init__(self, hproc, mods):
        self.hproc = hproc
        self.mods = mods
        dbghelp.SymSetOptions(0x2 | 0x10)  # UNDNAME | LOAD_LINES
        dbghelp.SymInitializeW(hproc, f'{MOD / "bin"};{GAME / "bin"};{GAME / "portal2/bin"}', False)
        for base, size, path in mods:
            dbghelp.SymLoadModuleExW(hproc, None, path, None, base, size, None, 0)

    def module(self, addr):
        for base, size, path in self.mods:
            if base <= addr < base + size:
                return base, Path(path).name
        return None, None

    def describe(self, addr):
        base, name = self.module(addr)
        if base is None:
            return f'{addr:08x}'
        sym = SYMBOL_INFO()
        sym.SizeOfStruct = ctypes.sizeof(SYMBOL_INFO) - 512
        sym.MaxNameLen = 511
        disp = ctypes.c_ulonglong()
        text = f'{name}+{addr - base:x}'
        if dbghelp.SymFromAddr(self.hproc, addr, ctypes.byref(disp), ctypes.byref(sym)):
            text += f' {sym.Name.decode(errors="replace")}+{disp.value:x}'
            line = IMAGEHLP_LINE64()
            line.SizeOfStruct = ctypes.sizeof(line)
            ld = wt.DWORD()
            if dbghelp.SymGetLineFromAddr64(self.hproc, addr, ctypes.byref(ld), ctypes.byref(line)):
                text += f' ({Path(line.FileName.decode(errors="replace")).name}:{line.LineNumber})'
        return text


def sample(hthread):
    if k32.SuspendThread(hthread) == 0xFFFFFFFF:
        return None
    ctx = WOW64_CONTEXT()
    ctx.ContextFlags = CONTEXT_FULL
    ok = k32.Wow64GetThreadContext(hthread, ctypes.byref(ctx))
    k32.ResumeThread(hthread)
    return ctx if ok else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--samples', type=int, default=200)
    ap.add_argument('--pid', type=int)
    ap.add_argument('--stack-words', type=int, default=4096)
    args = ap.parse_args()
    pid = args.pid or find_pid()
    hproc = k32.OpenProcess(0x1F0FFF, False, pid)
    mods = modules(hproc)
    syms = Symbols(hproc, mods)
    handles = {tid: k32.OpenThread(0x1F03FF, False, tid) for tid in threads(pid)}
    hist = collections.defaultdict(collections.Counter)
    last = {}
    for _ in range(args.samples):
        for tid, h in handles.items():
            ctx = sample(h)
            if ctx:
                hist[tid][ctx.Eip] += 1
                last[tid] = (ctx.Eip, ctx.Esp, ctx.Ebp)
        time.sleep(0.005)
    # A spinning thread shows many distinct EIPs inside game code; waiting threads sit on one address.
    def busy(tid):
        return sum(1 for a in hist[tid] if syms.module(a)[1] not in (None, 'ntdll.dll', 'wow64cpu.dll', 'KERNELBASE.dll'))
    order = sorted(hist, key=busy, reverse=True)
    for tid in order[:3]:
        print(f'=== thread {tid}: {len(hist[tid])} distinct EIPs')
        funcs = collections.Counter()
        for a, n in hist[tid].items():
            funcs[syms.describe(a).split('+')[0] + ' ' + (syms.describe(a).split(' ')[1].split('+')[0] if ' ' in syms.describe(a) else '')] += n
        for f, n in funcs.most_common(12):
            print(f'  {n:5d}  {f}')
        eip, esp, ebp = last[tid]
        print(f'  last EIP {syms.describe(eip)}')
        print('  ebp chain:')
        frame = ebp
        for _ in range(64):
            pair = (ctypes.c_uint32 * 2)()
            got = ctypes.c_size_t()
            if not frame or not k32.ReadProcessMemory(hproc, frame, pair, 8, ctypes.byref(got)):
                break
            print(f'    {syms.describe(pair[1])}')
            if pair[0] <= frame:
                break
            frame = pair[0]
        buf = (ctypes.c_uint32 * args.stack_words)()
        got = ctypes.c_size_t()
        k32.ReadProcessMemory(hproc, esp, buf, ctypes.sizeof(buf), ctypes.byref(got))
        shown = 0
        for i in range(got.value // 4):
            w = buf[i]
            base, name = syms.module(w)
            if base is not None and name and name.lower().endswith(('.dll', '.exe')):
                d = syms.describe(w)
                if ' ' in d:
                    print(f'    [esp+{i*4:05x}] {d}')
                    shown += 1
                    if shown >= 400:
                        break


if __name__ == '__main__':
    main()
