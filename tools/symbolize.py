"""Resolve module+offset pairs against a DLL's PDB with dbghelp.

Usage: python symbolize.py DLL OFFSET [OFFSET...]   (offsets in hex, RVA)
"""
import ctypes
import ctypes.wintypes as wt
import sys
from pathlib import Path

dbghelp = ctypes.WinDLL('dbghelp', use_last_error=True)


class SYMBOL_INFO(ctypes.Structure):
    _fields_ = [('SizeOfStruct', wt.ULONG), ('TypeIndex', wt.ULONG), ('Reserved', ctypes.c_ulonglong * 2),
                ('Index', wt.ULONG), ('Size', wt.ULONG), ('ModBase', ctypes.c_ulonglong), ('Flags', wt.ULONG),
                ('Value', ctypes.c_ulonglong), ('Address', ctypes.c_ulonglong), ('Register', wt.ULONG),
                ('Scope', wt.ULONG), ('Tag', wt.ULONG), ('NameLen', wt.ULONG), ('MaxNameLen', wt.ULONG),
                ('Name', ctypes.c_char * 1024)]


class IMAGEHLP_LINE64(ctypes.Structure):
    _fields_ = [('SizeOfStruct', wt.DWORD), ('Key', ctypes.c_void_p), ('LineNumber', wt.DWORD),
                ('FileName', ctypes.c_char_p), ('Address', ctypes.c_ulonglong)]


dbghelp.SymInitializeW.argtypes = [wt.HANDLE, wt.LPCWSTR, wt.BOOL]
dbghelp.SymLoadModuleExW.argtypes = [wt.HANDLE, wt.HANDLE, wt.LPCWSTR, wt.LPCWSTR, ctypes.c_ulonglong, wt.DWORD,
                                     ctypes.c_void_p, wt.DWORD]
dbghelp.SymLoadModuleExW.restype = ctypes.c_ulonglong
dbghelp.SymFromAddr.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.POINTER(ctypes.c_ulonglong), ctypes.POINTER(SYMBOL_INFO)]
dbghelp.SymGetLineFromAddr64.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.POINTER(wt.DWORD), ctypes.POINTER(IMAGEHLP_LINE64)]
dbghelp.SymSetOptions.argtypes = [wt.DWORD]

BASE = 0x10000000


def symbolize(dll, offsets):
    h = wt.HANDLE(0x1234)
    dbghelp.SymSetOptions(0x2 | 0x10)
    if not dbghelp.SymInitializeW(h, str(Path(dll).parent), False):
        raise SystemExit('SymInitialize failed')
    import pefile
    size = pefile.PE(str(dll), fast_load=True).OPTIONAL_HEADER.SizeOfImage
    if not dbghelp.SymLoadModuleExW(h, None, str(Path(dll).resolve()), None, BASE, size, None, 0):
        raise SystemExit(f'SymLoadModuleEx failed: {ctypes.get_last_error()}')
    out = []
    for off in offsets:
        addr = BASE + off
        sym = SYMBOL_INFO()
        sym.SizeOfStruct = 88  # sizeof(SYMBOL_INFO) with a one-char name
        sym.MaxNameLen = 1000
        disp = ctypes.c_ulonglong()
        text = f'+{off:x}'
        if dbghelp.SymFromAddr(h, addr, ctypes.byref(disp), ctypes.byref(sym)):
            text += f' {sym.Name.decode(errors="replace")}+{disp.value:x}'
            line = IMAGEHLP_LINE64()
            line.SizeOfStruct = ctypes.sizeof(IMAGEHLP_LINE64)
            d = wt.DWORD()
            if dbghelp.SymGetLineFromAddr64(h, addr, ctypes.byref(d), ctypes.byref(line)):
                text += f'  [{line.FileName.decode(errors="replace")}:{line.LineNumber}]'
        out.append(text)
    return out


if __name__ == '__main__':
    for line in symbolize(sys.argv[1], [int(x, 16) for x in sys.argv[2:]]):
        print(line)
