from pathlib import Path
import sys,ctypes
sys.path.insert(0,'outputs/portal2-native/tools')
import symbolize as s
import pefile,capstone
p=r'D:\Stuff\Portal 2 2014 Dev\game\portal2\bin\client.dll'
h=ctypes.c_void_p(0x1234)
s.dbghelp.SymInitializeW(h,str(Path(p).parent),False)
pe=pefile.PE(p,fast_load=True)
s.dbghelp.SymLoadModuleExW(h,None,p,None,s.BASE,pe.OPTIONAL_HEADER.SizeOfImage,None,0)
s.dbghelp.SymFromName.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.POINTER(s.SYMBOL_INFO)]
x=s.SYMBOL_INFO();x.SizeOfStruct=88;x.MaxNameLen=1000
for name in [b'client!CHudPortalCredits::PreparePortalOutroCredits',b'client!CHudPortalCredits::Paint',b'client!CHudPortalCredits::PrepareCredits',b'client!CHudPortalCredits::DrawPortalOutroCreditsLyrics']:
 if s.dbghelp.SymFromName(h,name,ctypes.byref(x)):
  print(name,hex(x.Address),x.Size)
  off=x.Address-s.BASE
  for i in capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32).disasm(pe.get_data(off,min(x.Size or 512,7000)),x.Address):print(hex(i.address),i.mnemonic,i.op_str)
 else:print('not found',name)

