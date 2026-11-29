"""Cached access to UDT layouts read from PDBs by pdb_interfaces.exe (DIA)."""
import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIA = r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\DIA SDK\bin\amd64\msdia140.dll'
CACHE = ROOT / 'build/pdbcache'

REFERENCE = {
    'client': r'D:\Stuff\Portal 2 2014 Dev\game\portal2\bin\Client.pdb',
    'server': r'D:\Stuff\Portal 2 2014 Dev\game\portal2\bin\Server.pdb',
}
OURS = {
    'client': ROOT / 'game/portal2_native/bin/client.pdb',
    'server': ROOT / 'game/portal2_native/bin/server.pdb',
}


def load(pdb, names):
    """Return {name: udt} for the requested names (definitions preferred)."""
    pdb = Path(pdb)
    st = pdb.stat()
    key = hashlib.sha1(f'bitfields-v2|{pdb}|{st.st_size}|{st.st_mtime_ns}|{sorted(names)}'.encode()).hexdigest()[:20]
    cache = CACHE / f'{pdb.stem}-{key}.json'
    if cache.is_file():
        data = json.loads(cache.read_text(encoding='utf-8'))
    else:
        out = subprocess.run([str(ROOT / 'tools/pdb_interfaces.exe'), DIA, str(pdb), *sorted(names)],
                             capture_output=True, text=True, encoding='utf-8', errors='replace')
        if out.returncode:
            raise SystemExit(f'pdb_interfaces failed on {pdb}: {out.stderr}')
        data = json.loads(out.stdout)
        CACHE.mkdir(parents=True, exist_ok=True)
        cache.write_text(json.dumps(data), encoding='utf-8')
    by = {}
    for t in data['types']:
        if t['name'] not in by or (t['size'] and not by[t['name']]['size']):
            by[t['name']] = t
    return by


def load_closure(pdb, names):
    """Load the named UDTs plus all of their base classes."""
    want, have = set(names), {}
    while want - set(have):
        have.update(load(pdb, sorted(want)))
        for t in list(have.values()):
            want.update(b['name'] for b in t['bases'])
        want |= set()  # bases discovered above are fetched on the next pass
        missing = want - set(have)
        if missing and all(m not in load(pdb, sorted(missing)) for m in missing):
            break
    return have
