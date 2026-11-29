import ctypes,struct,json,re,sys
from pathlib import Path
r=Path('outputs/portal2-native');log=max((r/'build/logs').glob('run-*.txt'),key=lambda p:p.stat().st_mtime)
t=log.read_text(errors='replace');matches=re.findall(r'load ([0-9a-f]+) .*portal2_native.*client.dll',t);base=int(matches[-1],16)
k=ctypes.WinDLL('kernel32',use_last_error=True);k.OpenProcess.restype=ctypes.c_void_p;k.ReadProcessMemory.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p];h=k.OpenProcess(0x410,False,int(sys.argv[1]))
def read(a,n):
 b=ctypes.create_string_buffer(n)
 if not k.ReadProcessMemory(h,a,b,n,None):raise RuntimeError(ctypes.get_last_error())
 return b.raw
v=struct.unpack('<5I',read(base+0x92f39c,20));out=[]
for i in range(v[3]):
 ptr=struct.unpack('<I',read(v[0]+i*4,4))[0]-2724;b=read(ptr,2880)
 out.append({'pointer':hex(ptr),'start':struct.unpack_from('<3f',b,2748),'end':struct.unpack_from('<3f',b,2760),'force':struct.unpack_from('<f',b,2772)[0],'flags':list(b[2780:2784]),'materials':[hex(x) for x in struct.unpack_from('<3I',b,2784)],'starttime':struct.unpack_from('<f',b,2872)[0],'frame':struct.unpack_from('<I',b,2876)[0]})
print(json.dumps(out,indent=2));(r/'evidence'/sys.argv[2]).write_text(json.dumps(out,indent=2))
