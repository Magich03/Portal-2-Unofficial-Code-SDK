"""Validate recorded target hashes and PDB identities without executing game code."""
import hashlib
import json
from pathlib import Path

root=Path(__file__).resolve().parents[1]
evidence=root/'evidence'
checks=[]
def check(name,passed,detail):
    checks.append(dict(name=name,passed=bool(passed),detail=detail))

binaries=json.loads((evidence/'binaries.json').read_text(encoding='utf-8-sig'))
for binary in binaries:
    path=Path(binary['path'])
    digest=hashlib.sha256(path.read_bytes()).hexdigest()
    check('target_sha256',digest==binary['sha256'],str(path))
    check('win32_target',binary['bits']==32,str(path))
for kind in ('client','server'):
    pdb=json.loads((evidence/f'{kind}-pdb-interfaces.json').read_text(encoding='utf-8-sig'))
    binary=next(b for b in binaries if '2014 Dev' in b['path'] and Path(b['path']).name.lower()==kind+'.dll')
    refs=binary['pdb_references']
    check('pdb_identity',any(ref['guid'].strip('{}').lower()==pdb['guid'].strip('{}').lower() and ref['age']==pdb['age'] for ref in refs),pdb['pdb'])
rea=json.loads((evidence/'retail-matchmaking-createinterface.json').read_text(encoding='utf-8-sig'))
check('rea_ghidra_provider',rea['provider']['id']=='ghidra' and rea['provider']['version']=='12.1.4',rea['provider'])
path=Path(rea['subject']['local_path'])
check('rea_target_sha256',hashlib.sha256(path.read_bytes()).hexdigest()==rea['subject']['digest']['sha256'],str(path))
result={'checks':checks,'passed':all(c['passed'] for c in checks),'runtime_compatibility_established':False}
(evidence/'verification.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
for c in checks: print(('PASS' if c['passed'] else 'FAIL'),c['name'],c['detail'])
raise SystemExit(0 if result['passed'] else 1)
