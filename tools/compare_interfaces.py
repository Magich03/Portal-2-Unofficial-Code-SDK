"""Compare declaration order to 2014 PDB slots (triage, not an ABI proof)."""
import difflib
import json
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
headers = {'IVEngineClient':'cdll_int.h', 'IBaseClientDLL':'cdll_int.h',
           'IVEngineServer':'eiface.h', 'IServerGameDLL':'eiface.h',
           'IServerGameEnts':'eiface.h', 'IServerGameClients':'eiface.h',
           'IVModelInfo':'engine/ivmodelinfo.h', 'IFileSystem':'filesystem.h',
           'IMaterialSystem':'materialsystem/imaterialsystem.h'}
report = []
for fname in ('client-pdb-interfaces.json','server-pdb-interfaces.json'):
    pdb = json.loads((root/'evidence'/fname).read_text(encoding='utf-8-sig'))
    for t in pdb['types']:
        if t['name'] not in headers: continue
        path = root/'src/public'/headers[t['name']]
        src = path.read_text(errors='replace')
        src = re.sub(r'/\*.*?\*/|//[^\n]*', '', src, flags=re.S)
        match = re.search(r'\b(?:abstract_class|class)\s+'+re.escape(t['name'])+r'\s*(?::[^\{;]+)?\{',src)
        if not match: continue
        start = match.end(); pos=start; depth=1
        while depth:
            if src[pos]=='{': depth+=1
            if src[pos]=='}': depth-=1
            pos+=1
        body = src[start:pos-1]
        names = re.findall(r'\bvirtual\s+[^;{}]*?\b(~?\w+)\s*\(',body)
        actual = [m['name'] for m in sorted(t['methods'], key=lambda m:m['offset'] if m['offset'] is not None else -1)]
        diff = list(difflib.unified_diff(names,actual,fromfile='P2ASW declarations (includes conditional branches)',tofile='2014 Windows PDB virtual methods',lineterm=''))
        report.append(dict(name=t['name'],header=str(path.relative_to(root)),source_count=len(names),pdb_count=len(actual),source_methods=names,pdb_methods=actual,diff=diff))
(root/'evidence/interface-comparison.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
with (root/'evidence/interface-comparison.txt').open('w',encoding='utf-8') as f:
    f.write('TRIAGE ONLY: conditional branches, inherited methods, overloads, constness and structures need separate validation.\n\n')
    for r in report:
        f.write(r['name']+'\n'+'\n'.join(r['diff'])+'\n\n')
        print(r['name'],r['source_count'],'source declarations;',r['pdb_count'],'PDB methods')
