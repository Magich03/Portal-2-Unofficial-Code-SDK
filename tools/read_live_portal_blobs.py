import ctypes,struct,json,re,sys
from pathlib import Path
r=Path('outputs/portal2-native');log=max((r/'build/logs').glob('run-*.txt'),key=lambda p:p.stat().st_mtime)
t=log.read_text(errors='replace');matches=re.findall(r'load ([0-9a-f]+) .*portal2_native.*client.dll',t);base=int(matches[-1],16)
k=ctypes.WinDLL('kernel32',use_last_error=True);k.OpenProcess.restype=ctypes.c_void_p;k.ReadProcessMemory.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p];h=k.OpenProcess(0x410,False,int(sys.argv[1]))
def read(a,n):
 b=ctypes.create_string_buffer(n)
 if not k.ReadProcessMemory(h,a,b,n,None):raise RuntimeError(ctypes.get_last_error())
 return b.raw

import time,collections,math
def u(a):return struct.unpack('<I',read(a,4))[0]
def vec(a):
 b=read(a,20);p,_,_,n,_=struct.unpack('<5I',b)
 assert n<10000
 return [u(p+i*4) for i in range(n)]
out=[]
for sample in range(3):
 rows=[]
 for stream in vec(base+0x92a4f8):
  stream-=3584
  for ptr in vec(stream+3624):
   b=read(ptr,236)
   rows.append({'ptr':hex(ptr),'temp':struct.unpack_from('<3f',b,20),'prev':struct.unpack_from('<3f',b,56),'pos':struct.unpack_from('<3f',b,44),'vel':struct.unpack_from('<3f',b,68),'scale':struct.unpack_from('<f',b,144)[0],'portal':hex(struct.unpack_from('<I',b,212)[0]),'teleports':struct.unpack_from('<I',b,232)[0],'beam':b[208],'silent':b[209]})
 out.append(rows)
 print('sample',sample,'count',len(rows),'teleports',dict(collections.Counter(r['teleports'] for r in rows)))
 print('ghosts',[(r['ptr'],tuple(round(v,1) for v in r['pos']),tuple(round(v,3) for v in r['temp']),r['teleports']) for r in rows if r['portal']!='0xffffffff'][:15])
 if sample<2:time.sleep(1)
(r/'evidence'/'live-portal-blobs.json').write_text(json.dumps(out,indent=2))
