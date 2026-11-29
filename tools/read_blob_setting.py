import ctypes,struct,json,re,sys
from pathlib import Path
r=Path('outputs/portal2-native');log=max((r/'build/logs').glob('run-*.txt'),key=lambda p:p.stat().st_mtime)
t=log.read_text(errors='replace');matches=re.findall(r'load ([0-9a-f]+) .*portal2_native.*client.dll',t);base=int(matches[-1],16)
k=ctypes.WinDLL('kernel32',use_last_error=True);k.OpenProcess.restype=ctypes.c_void_p;k.ReadProcessMemory.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p];h=k.OpenProcess(0x410,False,int(sys.argv[1]))
def read(a,n):
 b=ctypes.create_string_buffer(n)
 if not k.ReadProcessMemory(h,a,b,n,None):raise RuntimeError(ctypes.get_last_error())
 return b.raw
ptr=base+0x9293c8
b=read(ptr,88)
parent=struct.unpack_from('<I',b,28)[0]
print('convar',hex(ptr),'parent',hex(parent))
b=read(parent,88)
print('value words',struct.unpack_from('<4I',b,36))
sp=struct.unpack_from('<I',b,36)[0]
print('value',read(sp,16).split(bytes([0]))[0])
