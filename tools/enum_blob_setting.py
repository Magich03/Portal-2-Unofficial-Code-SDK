import sys,ctypes
from pathlib import Path
sys.path.insert(0,'outputs/portal2-native/tools');import symbolize as s
import pefile
p=Path('outputs/portal2-native/game/portal2_native/bin/client.dll');h=ctypes.c_void_p(0x5678)
s.dbghelp.SymInitializeW(h,str(p.parent),False)
s.dbghelp.SymLoadModuleExW(h,None,str(p),None,s.BASE,pefile.PE(str(p),fast_load=True).OPTIONAL_HEADER.SizeOfImage,None,0)
CB=ctypes.WINFUNCTYPE(ctypes.c_bool,ctypes.POINTER(s.SYMBOL_INFO),ctypes.c_ulong,ctypes.c_void_p)
@CB
def cb(x,size,ctx):
 print(hex(x.contents.Address),x.contents.Size,x.contents.Name.decode(errors='replace'));return True
s.dbghelp.SymEnumSymbols.argtypes=[ctypes.c_void_p,ctypes.c_ulonglong,ctypes.c_char_p,CB,ctypes.c_void_p]
s.dbghelp.SymEnumSymbols(h,s.BASE,b'*p2n_paintblob_isosurface*',cb,None)
