"""Launch retail Portal 2 with the native test mod under a minimal debugger.

Records module loads, debug output and exceptions; on an unhandled exception
(or any access violation inside the mod DLLs) writes a report with registers,
the faulting instruction and a symbolized stack scan, then terminates the game.
Installed game files are never modified.

Usage: python run_debug.py [--map MAP] [--timeout SECONDS] [-- extra game args]
Report: build/logs/run-<timestamp>.txt (also printed).
"""
import argparse
import csv
import subprocess
import ctypes
import ctypes.wintypes as wt
import os
import struct
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = Path(r'D:\SteamLibrary\steamapps\common\Portal 2')
MOD = ROOT / 'game/portal2_native'

k32 = ctypes.WinDLL('kernel32', use_last_error=True)
dbghelp = ctypes.WinDLL('dbghelp', use_last_error=True)

DEBUG_ONLY_THIS_PROCESS = 0x2
CREATE_NEW_CONSOLE = 0x10
DBG_CONTINUE = 0x00010002
DBG_EXCEPTION_NOT_HANDLED = 0x80010001
EXCEPTION_DEBUG_EVENT, CREATE_THREAD_DEBUG_EVENT, CREATE_PROCESS_DEBUG_EVENT = 1, 2, 3
EXIT_THREAD_DEBUG_EVENT, EXIT_PROCESS_DEBUG_EVENT, LOAD_DLL_DEBUG_EVENT = 4, 5, 6
UNLOAD_DLL_DEBUG_EVENT, OUTPUT_DEBUG_STRING_EVENT = 7, 8
WOW64_CONTEXT_FULL = 0x1003F
INT3 = bytes([0xCC])
IGNORED_CODES = {0x406D1388, 0x40010006, 0x4001000A, 0x80000003, 0x4000001F, 0x80000004, 0xE06D7363}


class EXCEPTION_RECORD(ctypes.Structure):
    _fields_ = [('ExceptionCode', wt.DWORD), ('ExceptionFlags', wt.DWORD), ('ExceptionRecord', ctypes.c_void_p),
                ('ExceptionAddress', ctypes.c_void_p), ('NumberParameters', wt.DWORD),
                ('ExceptionInformation', ctypes.c_size_t * 15)]


class EXCEPTION_DEBUG_INFO(ctypes.Structure):
    _fields_ = [('ExceptionRecord', EXCEPTION_RECORD), ('dwFirstChance', wt.DWORD)]


class LOAD_DLL_DEBUG_INFO(ctypes.Structure):
    _fields_ = [('hFile', wt.HANDLE), ('lpBaseOfDll', ctypes.c_void_p), ('dwDebugInfoFileOffset', wt.DWORD),
                ('nDebugInfoSize', wt.DWORD), ('lpImageName', ctypes.c_void_p), ('fUnicode', wt.WORD)]


class CREATE_PROCESS_DEBUG_INFO(ctypes.Structure):
    _fields_ = [('hFile', wt.HANDLE), ('hProcess', wt.HANDLE), ('hThread', wt.HANDLE),
                ('lpBaseOfImage', ctypes.c_void_p), ('dwDebugInfoFileOffset', wt.DWORD),
                ('nDebugInfoSize', wt.DWORD), ('lpThreadLocalBase', ctypes.c_void_p),
                ('lpStartAddress', ctypes.c_void_p), ('lpImageName', ctypes.c_void_p), ('fUnicode', wt.WORD)]


class CREATE_THREAD_DEBUG_INFO(ctypes.Structure):
    _fields_ = [('hThread', wt.HANDLE), ('lpThreadLocalBase', ctypes.c_void_p), ('lpStartAddress', ctypes.c_void_p)]


class OUTPUT_DEBUG_STRING_INFO(ctypes.Structure):
    _fields_ = [('lpDebugStringData', ctypes.c_void_p), ('fUnicode', wt.WORD), ('nDebugStringLength', wt.WORD)]


class EXIT_PROCESS_DEBUG_INFO(ctypes.Structure):
    _fields_ = [('dwExitCode', wt.DWORD)]


class DEBUG_EVENT_UNION(ctypes.Union):
    _fields_ = [('Exception', EXCEPTION_DEBUG_INFO), ('CreateThread', CREATE_THREAD_DEBUG_INFO),
                ('CreateProcessInfo', CREATE_PROCESS_DEBUG_INFO), ('ExitProcess', EXIT_PROCESS_DEBUG_INFO),
                ('LoadDll', LOAD_DLL_DEBUG_INFO), ('DebugString', OUTPUT_DEBUG_STRING_INFO),
                ('pad', ctypes.c_byte * 160)]


class DEBUG_EVENT(ctypes.Structure):
    _fields_ = [('dwDebugEventCode', wt.DWORD), ('dwProcessId', wt.DWORD), ('dwThreadId', wt.DWORD),
                ('u', DEBUG_EVENT_UNION)]


class WOW64_CONTEXT(ctypes.Structure):
    _fields_ = [('ContextFlags', wt.DWORD)] + [(n, wt.DWORD) for n in
               ('Dr0', 'Dr1', 'Dr2', 'Dr3', 'Dr6', 'Dr7')] + [('FloatSave', ctypes.c_byte * 112)] + \
              [(n, wt.DWORD) for n in ('SegGs', 'SegFs', 'SegEs', 'SegDs', 'Edi', 'Esi', 'Ebx', 'Edx', 'Ecx',
                                       'Eax', 'Ebp', 'Eip', 'SegCs', 'EFlags', 'Esp', 'SegSs')] + \
              [('ExtendedRegisters', ctypes.c_byte * 512)]


class STARTUPINFO(ctypes.Structure):
    _fields_ = [('cb', wt.DWORD), ('lpReserved', wt.LPWSTR), ('lpDesktop', wt.LPWSTR), ('lpTitle', wt.LPWSTR),
                ('dwX', wt.DWORD), ('dwY', wt.DWORD), ('dwXSize', wt.DWORD), ('dwYSize', wt.DWORD),
                ('dwXCountChars', wt.DWORD), ('dwYCountChars', wt.DWORD), ('dwFillAttribute', wt.DWORD),
                ('dwFlags', wt.DWORD), ('wShowWindow', wt.WORD), ('cbReserved2', wt.WORD),
                ('lpReserved2', ctypes.c_void_p), ('hStdInput', wt.HANDLE), ('hStdOutput', wt.HANDLE),
                ('hStdError', wt.HANDLE)]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [('hProcess', wt.HANDLE), ('hThread', wt.HANDLE), ('dwProcessId', wt.DWORD), ('dwThreadId', wt.DWORD)]


class SYMBOL_INFO(ctypes.Structure):
    _fields_ = [('SizeOfStruct', wt.ULONG), ('TypeIndex', wt.ULONG), ('Reserved', ctypes.c_ulonglong * 2),
                ('Index', wt.ULONG), ('Size', wt.ULONG), ('ModBase', ctypes.c_ulonglong), ('Flags', wt.ULONG),
                ('Value', ctypes.c_ulonglong), ('Address', ctypes.c_ulonglong), ('Register', wt.ULONG),
                ('Scope', wt.ULONG), ('Tag', wt.ULONG), ('NameLen', wt.ULONG), ('MaxNameLen', wt.ULONG),
                ('Name', ctypes.c_char * 512)]


class IMAGEHLP_LINE64(ctypes.Structure):
    _fields_ = [('SizeOfStruct', wt.DWORD), ('Key', ctypes.c_void_p), ('LineNumber', wt.DWORD),
                ('FileName', ctypes.c_char_p), ('Address', ctypes.c_ulonglong)]


k32.WaitForDebugEvent.argtypes = [ctypes.POINTER(DEBUG_EVENT), wt.DWORD]
k32.ContinueDebugEvent.argtypes = [wt.DWORD, wt.DWORD, wt.DWORD]
k32.ReadProcessMemory.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
k32.Wow64GetThreadContext.argtypes = [wt.HANDLE, ctypes.POINTER(WOW64_CONTEXT)]
k32.FlushInstructionCache.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_size_t]
k32.VirtualProtectEx.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_size_t, wt.DWORD, ctypes.POINTER(wt.DWORD)]
k32.WriteProcessMemory.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
k32.Wow64SetThreadContext.argtypes = [wt.HANDLE, ctypes.POINTER(WOW64_CONTEXT)]
k32.SuspendThread.argtypes = [wt.HANDLE]
k32.ResumeThread.argtypes = [wt.HANDLE]
k32.GetFinalPathNameByHandleW.argtypes = [wt.HANDLE, wt.LPWSTR, wt.DWORD, wt.DWORD]
k32.TerminateProcess.argtypes = [wt.HANDLE, wt.UINT]
k32.CreateProcessW.argtypes = [wt.LPCWSTR, wt.LPWSTR, ctypes.c_void_p, ctypes.c_void_p, wt.BOOL, wt.DWORD,
                               ctypes.c_void_p, wt.LPCWSTR, ctypes.POINTER(STARTUPINFO), ctypes.POINTER(PROCESS_INFORMATION)]
dbghelp.SymInitializeW.argtypes = [wt.HANDLE, wt.LPCWSTR, wt.BOOL]
dbghelp.SymLoadModuleExW.argtypes = [wt.HANDLE, wt.HANDLE, wt.LPCWSTR, wt.LPCWSTR, ctypes.c_ulonglong, wt.DWORD, ctypes.c_void_p, wt.DWORD]
dbghelp.SymLoadModuleExW.restype = ctypes.c_ulonglong
dbghelp.SymFromAddr.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.POINTER(ctypes.c_ulonglong), ctypes.POINTER(SYMBOL_INFO)]
dbghelp.SymGetLineFromAddr64.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.POINTER(wt.DWORD), ctypes.POINTER(IMAGEHLP_LINE64)]
dbghelp.SymSetOptions.argtypes = [wt.DWORD]


class Debugger:
    def __init__(self, log):
        self.log = log
        self.modules = {}      # base -> (path, size)
        self.breakpoints = {}  # address -> (original byte, label)
        self.threads = {}
        self.hproc = None
        self.lines = []
        self.watch_clock = False
        # --argwatch: module name -> rva of a function whose first stack
        # argument must never be an object of our mod DLLs.
        self.argwatch = {}
        self.argwatch_bps = {}   # address -> original byte
        self.rearm = {}          # thread id -> address to re-arm after a single step
        self.argwatch_hits = 0
        self.clock_base = None

    def arm_clock_watch(self, tid):
        if self.clock_base is None:
            return
        ctx = WOW64_CONTEXT()
        ctx.ContextFlags = 0x10010  # debug registers only
        h = self.threads[tid]
        if not k32.Wow64GetThreadContext(h, ctypes.byref(ctx)):
            raise RuntimeError('Cannot read clock watch context')
        ctx.Dr0, ctx.Dr1 = self.clock_base + 0x5b6f8, self.clock_base + 0x5b6fc
        ctx.Dr2, ctx.Dr3 = self.clock_base + 0x5b700, self.clock_base + 0x5b704
        ctx.Dr6, ctx.Dr7 = 0, 0xdddd0055  # four 4-byte write breakpoints
        if not k32.Wow64SetThreadContext(h, ctypes.byref(ctx)):
            raise RuntimeError('Cannot set clock watch context')

    def out(self, s):
        self.lines.append(s)
        self.log.write(s + '\n')
        self.log.flush()

    def read(self, addr, n):
        buf = ctypes.create_string_buffer(n)
        got = ctypes.c_size_t()
        if not k32.ReadProcessMemory(self.hproc, ctypes.c_void_p(addr), buf, n, ctypes.byref(got)):
            return None
        return buf.raw[:got.value]

    def module_at(self, addr):
        for base, (path, size) in self.modules.items():
            if base <= addr < base + size:
                return base, path
        return None, None

    def describe(self, addr):
        base, path = self.module_at(addr)
        if base is None:
            return f'{addr:08x}'
        name = Path(path).name
        sym = SYMBOL_INFO()
        sym.SizeOfStruct = 88  # sizeof(SYMBOL_INFO) with a one-char name
        sym.MaxNameLen = 500
        disp = ctypes.c_ulonglong()
        text = f'{name}+{addr - base:x}'
        if dbghelp.SymFromAddr(self.hproc, addr, ctypes.byref(disp), ctypes.byref(sym)):
            text += f' {sym.Name.decode(errors="replace")}+{disp.value:x}'
            line = IMAGEHLP_LINE64()
            line.SizeOfStruct = ctypes.sizeof(IMAGEHLP_LINE64)
            d = wt.DWORD()
            if dbghelp.SymGetLineFromAddr64(self.hproc, addr, ctypes.byref(d), ctypes.byref(line)):
                text += f' [{Path(line.FileName.decode(errors="replace")).name}:{line.LineNumber}]'
        return text

    def image_size(self, base):
        hdr = self.read(base, 0x400)
        if not hdr:
            return 0x100000
        pe = struct.unpack_from('<I', hdr, 0x3c)[0]
        return struct.unpack_from('<I', hdr, pe + 0x18 + 56)[0]

    def on_load(self, hfile, base):
        buf = ctypes.create_unicode_buffer(1024)
        path = ''
        if hfile and k32.GetFinalPathNameByHandleW(hfile, buf, 1024, 0):
            path = buf.value.replace('\\\\?\\', '')
        size = self.image_size(base)
        self.modules[base] = (path, size)
        dbghelp.SymLoadModuleExW(self.hproc, hfile, path, None, base, size, None, 0)
        if 'portal2_native' in path.lower() or Path(path).name.lower() in ('launcher.dll', 'engine.dll', 'client.dll', 'server.dll'):
            self.out(f'load {base:08x} {path}')
        self.arm_exit_breakpoints(path, base)
        rva = self.argwatch.get(Path(path).name.lower())
        if rva is not None:
            addr = base + rva
            orig = self.read(addr, 1)
            if orig and self.write(addr, INT3):
                self.argwatch_bps[addr] = orig
                self.out(f'argwatch armed at {self.describe(addr)}')

    # Process-exit entry points of the 32-bit system DLLs: a game that quits
    # without an exception is caught here with its stack.
    EXIT_FUNCTIONS = {'kernel32.dll': ('ExitProcess',), 'kernelbase.dll': ('TerminateProcess',),
                      'ntdll.dll': ('RtlExitUserProcess', 'NtTerminateProcess')}

    def arm_exit_breakpoints(self, path, base):
        name = Path(path).name.lower()
        if name not in self.EXIT_FUNCTIONS or 'syswow64' not in path.lower():
            return
        import pefile
        pe = pefile.PE(path, fast_load=True)
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
        for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if e.name and e.name.decode() in self.EXIT_FUNCTIONS[name]:
                addr = base + e.address
                orig = self.read(addr, 1)
                if orig and self.write(addr, b'\xCC'):
                    self.breakpoints[addr] = (orig, f'{name}!{e.name.decode()}')

    def write(self, addr, data):
        old = wt.DWORD()
        k32.VirtualProtectEx(self.hproc, ctypes.c_void_p(addr), len(data), 0x40, ctypes.byref(old))
        n = ctypes.c_size_t()
        ok = k32.WriteProcessMemory(self.hproc, ctypes.c_void_p(addr), data, len(data), ctypes.byref(n))
        k32.VirtualProtectEx(self.hproc, ctypes.c_void_p(addr), len(data), old.value, ctypes.byref(old))
        k32.FlushInstructionCache(self.hproc, ctypes.c_void_p(addr), len(data))
        return ok

    def on_argwatch(self, tid, addr):
        """Check the first stack argument, then step over the original byte."""
        h = self.threads.get(tid)
        ctx = WOW64_CONTEXT()
        ctx.ContextFlags = WOW64_CONTEXT_FULL
        if not h or not k32.Wow64GetThreadContext(h, ctypes.byref(ctx)):
            return
        if 'C_OP_NoiseEmitter::Emit' in self.describe(addr) and ctx.Ecx & 0x80000000:
            self.out(f'INVALID NOISE COUNT ecx={ctx.Ecx:08x} total={ctx.Eax:08x}')
            for label, address, length in [('noise operator',ctx.Edi,0xa0),('noise context',ctx.Edx,0x20),('noise stack',ctx.Esp,0x70)]:
                raw=self.read(address,length) or b''
                self.out(f'{label} {address:08x}')
                for off in range(0,len(raw)-15,16):
                    self.out(f' +{off:02x}: '+' '.join(f'{v:08x}' for v in struct.unpack_from('<4I',raw,off)))
        arg = struct.unpack('<I', self.read(ctx.Esp + 4, 4) or bytes(4))[0]
        vt = self.read(arg, 4) if arg else None
        if vt:
            base, path = self.module_at(struct.unpack('<I', vt)[0])
            if path and 'portal2_native' in path.lower() and self.argwatch_hits < 5:
                self.argwatch_hits += 1
                rec = EXCEPTION_RECORD()
                rec.ExceptionCode = 0x80000003
                rec.ExceptionAddress = addr
                self.out('')
                self.out(f'=== argwatch: {self.describe(addr)} got our object {arg:08x}')
                self.report(tid, rec, True)
        self.write(addr, self.argwatch_bps[addr])
        ctx.Eip = addr
        ctx.EFlags |= 0x100  # single step, then re-arm
        k32.Wow64SetThreadContext(h, ctypes.byref(ctx))
        self.rearm[tid] = addr

    def on_exit_breakpoint(self, tid, addr):
        """Report who is exiting, then let the original instruction run."""
        orig, label = self.breakpoints.pop(addr)
        rec = EXCEPTION_RECORD()
        rec.ExceptionCode = 0x80000003
        rec.ExceptionAddress = addr
        self.out(f'\n=== process exit requested via {label}')
        self.report(tid, rec, True)
        self.write(addr, orig)
        h = self.threads.get(tid)
        ctx = WOW64_CONTEXT()
        ctx.ContextFlags = WOW64_CONTEXT_FULL
        if h and k32.Wow64GetThreadContext(h, ctypes.byref(ctx)):
            ctx.Eip = addr
            k32.Wow64SetThreadContext(h, ctypes.byref(ctx))

    def report(self, tid, rec, first):
        code = rec.ExceptionCode
        addr = rec.ExceptionAddress or 0
        self.out(f'\n=== exception {code:08x} at {self.describe(addr)} '
                 f'({"first" if first else "second"} chance, thread {tid})')
        if code == 0xC0000005 and rec.NumberParameters >= 2:
            kind = {0: 'read', 1: 'write', 8: 'execute'}.get(rec.ExceptionInformation[0], '?')
            self.out(f'access violation: {kind} of {rec.ExceptionInformation[1]:08x}')
        h = self.threads.get(tid)
        if not h:
            return
        ctx = WOW64_CONTEXT()
        ctx.ContextFlags = WOW64_CONTEXT_FULL
        if not k32.Wow64GetThreadContext(h, ctypes.byref(ctx)):
            self.out('(no thread context)')
            return
        self.out('eax={:08x} ebx={:08x} ecx={:08x} edx={:08x} esi={:08x} edi={:08x}'.format(
            ctx.Eax, ctx.Ebx, ctx.Ecx, ctx.Edx, ctx.Esi, ctx.Edi))
        self.out(f'eip={ctx.Eip:08x} esp={ctx.Esp:08x} ebp={ctx.Ebp:08x}')
        # Raw words at the top of the stack (callee arguments live here). Words
        # that point at an object with a vtable in a loaded module are named.
        if 'C_INIT_CreateWithinSphere::InitNewParticlesScalar' in self.describe(ctx.Eip):
            for label, address, length in [('particle collection', ctx.Esi, 0x380), ('initializer arguments', ctx.Ebp, 0x24)]:
                raw = self.read(address, length) or b''
                self.out(f'{label} at {address:08x}:')
                for off in range(0, len(raw) - 15, 16):
                    self.out(f'  +{off:03x}: ' + ' '.join(f'{v:08x}' for v in struct.unpack_from('<4I', raw, off)))
        self.out('stack words:')
        top = self.read(ctx.Esp, 0x40) or b''
        for i in range(0, len(top) - 3, 4):
            v = struct.unpack_from('<I', top, i)[0]
            note = ''
            vt = self.read(v, 4)
            if vt:
                vtv = struct.unpack_from('<I', vt)[0]
                if self.module_at(vtv)[0] is not None:
                    note = f'  -> object, vtable {self.describe(vtv)}'
            self.out(f'  esp+{i:02x}  {v:08x}{note}')
        self.out('stack scan (return addresses into loaded code):')
        # Read page by page: a single read past the stack top fails entirely.
        data = b''
        addr = ctx.Esp
        while len(data) < 0x8000:
            chunk = self.read(addr, 0x1000 - (addr & 0xFFF))
            if not chunk:
                break
            data += chunk
            addr += len(chunk)
        shown = 0
        for i in range(0, len(data) - 3, 4):
            v = struct.unpack_from('<I', data, i)[0]
            base, path = self.module_at(v)
            if base is None or v - base < 0x1000:
                continue
            prev = self.read(v - 6, 6) or b''
            # Keep values preceded by a call instruction.
            if not (len(prev) == 6 and (prev[1] == 0xE8 or prev[4] == 0xFF or prev[0] == 0xFF)):
                continue
            self.out(f'  esp+{i:04x}  {self.describe(v)}')
            shown += 1
            if shown >= 40:
                break

    def run(self, cmdline, cwd, env, timeout, mod_markers):
        si = STARTUPINFO()
        si.cb = ctypes.sizeof(si)
        pi = PROCESS_INFORMATION()
        envblock = ''.join(f'{k}={v}\0' for k, v in env.items()) + '\0'
        if not k32.CreateProcessW(None, ctypes.create_unicode_buffer(cmdline), None, None, False,
                                  DEBUG_ONLY_THIS_PROCESS | 0x400, ctypes.create_unicode_buffer(envblock),
                                  cwd, ctypes.byref(si), ctypes.byref(pi)):
            raise SystemExit(f'CreateProcess failed: {ctypes.get_last_error()}')
        self.hproc = pi.hProcess
        self.pid = pi.dwProcessId
        dbghelp.SymSetOptions(0x2 | 0x10 | 0x200)  # deferred loads, line numbers, fail silently
        dbghelp.SymInitializeW(self.hproc, f'{MOD / "bin"};{GAME / "bin"};{GAME / "portal2/bin"}', False)
        self.threads[pi.dwThreadId] = pi.hThread
        start = time.time()
        ev = DEBUG_EVENT()
        result = 'running'
        while True:
            if timeout and time.time() - start > timeout:
                result = 'timeout'
                break
            if not k32.WaitForDebugEvent(ctypes.byref(ev), 500):
                continue
            status = DBG_CONTINUE
            c = ev.dwDebugEventCode
            if c == CREATE_PROCESS_DEBUG_EVENT:
                info = ev.u.CreateProcessInfo
                self.threads[ev.dwThreadId] = info.hThread
                self.on_load(info.hFile, info.lpBaseOfImage)
            elif c == CREATE_THREAD_DEBUG_EVENT:
                self.threads[ev.dwThreadId] = ev.u.CreateThread.hThread
                if self.watch_clock:
                    self.arm_clock_watch(ev.dwThreadId)
            elif c == EXIT_THREAD_DEBUG_EVENT:
                self.threads.pop(ev.dwThreadId, None)
            elif c == LOAD_DLL_DEBUG_EVENT:
                self.on_load(ev.u.LoadDll.hFile, ev.u.LoadDll.lpBaseOfDll)
                base = ev.u.LoadDll.lpBaseOfDll
                if self.watch_clock and self.modules.get(base, ('', 0))[0].lower().endswith('tier0.dll'):
                    self.clock_base = base
                    for tid in self.threads:
                        self.arm_clock_watch(tid)
                if self.watch_clock and self.modules.get(base, ('', 0))[0].lower().endswith('client.dll'):
                    for tid in self.threads:
                        self.arm_clock_watch(tid)
                    self.out('CLOCK WATCH rearmed at client load')
            elif c == UNLOAD_DLL_DEBUG_EVENT:
                pass
            elif c == OUTPUT_DEBUG_STRING_EVENT:
                info = ev.u.DebugString
                n = info.nDebugStringLength * (2 if info.fUnicode else 1)
                raw = self.read(info.lpDebugStringData, min(n, 4096)) or b''
                text = raw.decode('utf-16-le' if info.fUnicode else 'latin1', errors='replace').rstrip('\0\r\n')
                if text:
                    self.out('dbg: ' + text)
            elif c == EXCEPTION_DEBUG_EVENT:
                info = ev.u.Exception
                rec = info.ExceptionRecord
                code = rec.ExceptionCode
                status = DBG_EXCEPTION_NOT_HANDLED
                if code in (0x80000004, 0x4000001e) and self.watch_clock:
                    self.out('CLOCK WRITE: ' + (self.read(self.clock_base + 0x5b6f8, 16) or b'').hex())
                    self.report(ev.dwThreadId, rec, info.dwFirstChance)
                    self.arm_clock_watch(ev.dwThreadId)
                    status = DBG_CONTINUE
                elif code in (0x80000003, 0x4000001F) and (rec.ExceptionAddress or 0) in self.argwatch_bps:
                    self.on_argwatch(ev.dwThreadId, rec.ExceptionAddress)
                    status = DBG_CONTINUE
                elif code in (0x80000004, 0x4000001e) and ev.dwThreadId in self.rearm:
                    self.write(self.rearm.pop(ev.dwThreadId), INT3)
                    status = DBG_CONTINUE
                elif code in (0x80000003, 0x4000001F) and (rec.ExceptionAddress or 0) in self.breakpoints:
                    self.on_exit_breakpoint(ev.dwThreadId, rec.ExceptionAddress)
                    status = DBG_CONTINUE
                elif code in (0x80000003, 0x4000001F, 0x406D1388):  # breakpoints; SetThreadName (debugger-handled)
                    status = DBG_CONTINUE
                elif code in IGNORED_CODES and info.dwFirstChance:
                    pass
                else:
                    base, path = self.module_at(rec.ExceptionAddress or 0)
                    in_mod = path and any(m in path.lower() for m in mod_markers)
                    if not info.dwFirstChance or in_mod:
                        self.report(ev.dwThreadId, rec, info.dwFirstChance)
                        if not info.dwFirstChance or code == 0xC0000005:
                            result = f'crash {code:08x}'
                            k32.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, status)
                            break
            elif c == EXIT_PROCESS_DEBUG_EVENT:
                result = f'exit {ev.u.ExitProcess.dwExitCode}'
                k32.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, status)
                break
            k32.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, status)
        if result.startswith('crash'):
            k32.TerminateProcess(self.hproc, 1)
        elif result == 'timeout':
            if self.watch_clock:
                # Debug-register breakpoints must not survive debugger detach.
                for h in self.threads.values():
                    if k32.SuspendThread(h) == -1:
                        continue
                    try:
                        ctx = WOW64_CONTEXT()
                        ctx.ContextFlags = 0x10010
                        ctx.Dr0 = ctx.Dr1 = ctx.Dr2 = ctx.Dr3 = ctx.Dr6 = ctx.Dr7 = 0
                        if not k32.Wow64SetThreadContext(h, ctypes.byref(ctx)):
                            raise RuntimeError('Cannot clear clock watch before detach')
                    finally:
                        k32.ResumeThread(h)
            # Never kill a running game (it may be building caches): detach instead.
            k32.DebugSetProcessKillOnExit(False)
            k32.DebugActiveProcessStop(ev.dwProcessId or self.pid)
        return result


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--map')
    ap.add_argument('--timeout', type=float, default=0,
                    help='seconds before detaching (the game keeps running); 0 = wait until it exits or crashes')
    ap.add_argument('--trace', action='store_true', help='log the first call of every adapter method')
    ap.add_argument('--no-dev', action='store_true', help='launch without -dev / +developer 1')
    ap.add_argument('--retail', action='store_true', help='run unmodified retail Portal 2 (reference logs)')
    ap.add_argument('--uidebug', action='store_true', help='GameUI debug output from startup')
    ap.add_argument('--svdebug', action='store_true', help='server movement state every 2 s')
    ap.add_argument('--watch-clock', action='store_true', help='Trace writes to the verified retail tier0 frame clock')
    ap.add_argument('--argwatch', action='append', default=[],
                    help='MODULE+RVA: report calls whose first stack argument is one of our objects')
    ap.add_argument('extra', nargs='*')
    a = ap.parse_args()
    processes = subprocess.run(['tasklist.exe', '/FI', 'IMAGENAME eq portal2.exe', '/FO', 'CSV', '/NH'],
                               capture_output=True, text=True, errors='replace', check=True)
    if any(row and row[0].lower() == 'portal2.exe' for row in csv.reader(processes.stdout.splitlines())):
        raise SystemExit('Portal 2 is already running. Close it before launching another test.')
    if a.watch_clock:
        import pefile
        pe = pefile.PE(str(GAME / 'bin/tier0.dll'))
        # These operands identify the exact clock layout inspected for this test.
        if pe.get_data(0xbe10, 6) != bytes.fromhex('2b0df8b60510') or pe.get_data(0xbe28, 6) != bytes.fromhex('df2d00b70510'):
            raise SystemExit('Clock watch unsupported for this tier0 binary')
    for name in ([] if a.retail else ['client', 'server']):
        if not (MOD / 'bin' / f'{name}.dll').is_file():
            raise SystemExit(f'missing mod {name}.dll')
    args = [str(GAME / 'portal2.exe'), '-game', 'portal2' if a.retail else str(MOD), '-insecure', '-novid', '-windowed', '-noborder', '-w', '1280',
            '-h', '720', '-console', '-nosteamcloud'] + ([] if a.retail else ['-condebug']) + ([] if a.no_dev else ['-dev', '+developer', '1', '+con_notifytime', '0']) + a.extra
    if a.map:
        args += ['+map', a.map]
    cmdline = subprocess.list2cmdline(args)
    env = dict(os.environ)
    env['SteamAppId'] = '620'      # keeps steam_api from relaunching through Steam
    env['SteamGameId'] = '620'
    if a.trace:
        env['P2N_TRACE'] = '1'
    if a.uidebug:
        env['P2N_UIDEBUG'] = '1'
    if a.svdebug:
        env['P2N_SVDEBUG'] = '1'
    logs = ROOT / 'build/logs'
    logs.mkdir(parents=True, exist_ok=True)
    path = logs / f'{"retail" if a.retail else "run"}-{time.strftime("%Y%m%d-%H%M%S")}.txt'
    console = MOD / 'console.log'
    console_before = console.stat() if console.is_file() else None
    print('Crash log:', path, flush=True)
    k32.SetErrorMode(0x8003)
    with path.open('w', encoding='utf-8') as log:
        log.write(cmdline + '\n')
        dbg = Debugger(log)
        dbg.watch_clock = a.watch_clock
        for spec in a.argwatch:
            mod, rva = spec.rsplit('+', 1)
            dbg.argwatch[mod.lower()] = int(rva, 16)
        result = dbg.run(cmdline, str(GAME), env, a.timeout, ('portal2_native',))
        dbg.out(f'\nresult: {result}')
    print(path.read_text(encoding='utf-8')[-12000:])
    console_after = console.stat() if console.is_file() else None
    console_changed = console_after is not None and (console_before is None or
        (console_after.st_mtime_ns, console_after.st_size) !=
        (console_before.st_mtime_ns, console_before.st_size))
    if not a.retail and console_changed:
        print('---- console.log (tail) ----')
        print(console.read_text(encoding='latin1', errors='replace')[-6000:])
    elif not a.retail:
        print('---- No updated mod console.log from this run; old output omitted. ----')


if __name__ == '__main__':
    main()
