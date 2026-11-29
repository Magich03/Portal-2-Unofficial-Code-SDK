"""Inspect the retail binary-5 particle definitions without changing them."""
import struct, json
from pathlib import Path
d=Path('outputs/portal2-native/evidence/paint_bomb_fx.pcf').read_bytes()
p=d.index(b'\0')+1
def read(fmt):
 global p
 n=struct.calcsize('<'+fmt); v=struct.unpack_from('<'+fmt,d,p); p+=n
 return v[0] if len(v)==1 else v
def string():
 global p
 end=d.index(b'\0',p); v=d[p:end].decode(); p=end+1; return v
strings=[string() for _ in range(read('i'))]
elements=[]
for _ in range(read('i')):
 t,n=read('i'),read('i'); read('16s')
 elements.append(dict(type=strings[t],name=strings[n],attrs={}))
def value(t):
 if t==1: return {'element':read('i')}
 if t in (2,7): return read('i')
 if t==3: return read('f')
 if t==4: return read('?')
 if t==5: return strings[read('i')]
 if t==6: return read(str(read('i'))+'s').hex()
 if t==8: return read('4B')
 if 9<=t<=14: return read(str({9:2,10:3,11:4,12:3,13:4,14:16}[t])+'f')
 raise ValueError((t,p))
for e in elements:
 for _ in range(read('i')):
  name=strings[read('i')]; t=read('B')
  e['attrs'][name]=[value(t-14) for _ in range(read('i'))] if t>=15 else value(t)
assert p==len(d),(p,len(d))
Path('outputs/portal2-native/evidence/paint_bomb_fx.json').write_text(json.dumps(elements,indent=2))
for i,e in enumerate(elements):
 if 'blob_curve' in e['name'] or e['attrs'].get('functionName')=='render_blobs': print(i,e)
