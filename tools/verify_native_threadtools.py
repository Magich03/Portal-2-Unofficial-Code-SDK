"""Verify the built Win32 tier0 sync-object layouts against Portal 2 and the retail tier0.

Checks, without loading any DLL:
  - the retail tier0.dll CThreadSyncObject/CThreadEvent constructors write a byte at +4
    (so Portal 2 sync objects are 8 bytes);
  - the built client and server PDBs give the sync objects the same sizes and field
    offsets as the Portal 2 development PDB;
  - native_layout_checks.cpp (static_asserts incl. CJob) was compiled in both builds;
  - every tier0.dll function the built DLLs import is exported by the retail tier0.dll;
  - the built DLL/PDB files are newer than the recorded build start.
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path

import capstone
import pefile

import pdbtypes

RETAIL_TIER0 = Path(r'D:\SteamLibrary\steamapps\common\Portal 2\bin\tier0.dll')
TYPES = ['CThreadSyncObject', 'CThreadEvent', 'CThreadSemaphore', 'CThreadRWLock']
# The linked PDB keeps the legacy tier1/tier2 archive's CJob record (44 bytes), so our
# CJob (48) is checked by static_assert in native_layout_checks.cpp instead.
COMPILE_CHECKED = ['CJob', 'CThreadSpinRWLock']


def layout(t):
    return dict(size=t['size'], fields=[(f['offset'], f['name'], f['type']) for f in t.get('fields', [])])


def retail_constructor_writes():
    pe = pefile.PE(str(RETAIL_TIER0))
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    exports = {e.name.decode(): e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
    result = {}
    for name in ('??0CThreadSyncObject@@IAE@XZ', '??0CThreadEvent@@QAE@_N@Z'):
        writes = []
        for ins in md.disasm(pe.get_data(exports[name], 96), 0):
            if ins.mnemonic == 'mov' and ins.op_str.startswith('byte ptr ['):
                writes.append(ins.op_str)
            if ins.mnemonic == 'ret':
                break
        result[name] = writes
    if not all(any('+ 4]' in w for w in writes) for writes in result.values()):
        raise SystemExit('Retail tier0 constructors no longer write m_bCreatedHandle at +4')
    return result


def tier0_imports_resolved(dll):
    retail = pefile.PE(str(RETAIL_TIER0))
    exported = {e.name.decode() for e in retail.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
    ours = pefile.PE(str(dll))
    imported = sorted(i.name.decode() for d in ours.DIRECTORY_ENTRY_IMPORT
                      if d.dll.decode().lower() == 'tier0.dll' for i in d.imports if i.name)
    missing = [n for n in imported if n not in exported]
    if missing:
        raise SystemExit(f'{dll.name} imports tier0 functions retail does not export: {missing}')
    return dict(count=len(imported), spin_lock=[n for n in imported if 'SpinRWLock' in n])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bin', type=Path, default=pdbtypes.ROOT / 'build/cmake/windows-x86/bin/RelWithDebInfo')
    parser.add_argument('--build-start', type=Path, default=pdbtypes.ROOT / 'build/logs/threadsync-build-start.json')
    parser.add_argument('--out', type=Path, default=pdbtypes.ROOT / 'evidence/native-threadtools-layout.json')
    args = parser.parse_args()

    retail = retail_constructor_writes()
    reference = pdbtypes.load(pdbtypes.REFERENCE['client'], TYPES)
    sides = {}
    for side in ('client', 'server'):
        own = pdbtypes.load(args.bin / f'{side}.pdb', TYPES)
        for name in TYPES:
            if layout(own[name]) != layout(reference[name]):
                raise SystemExit(f'{side} {name} differs: {layout(own[name])} vs {layout(reference[name])}')
        sides[side] = {name: layout(own[name]) for name in TYPES}

    start = json.loads(args.build_start.read_text(encoding='utf-8-sig'))['started_unix']
    checks = []
    for side in ('client', 'server'):
        objs = list((pdbtypes.ROOT / 'build/cmake/windows-x86').glob(f'{side}.dir/**/native_layout_checks.obj'))
        if not objs or max(o.stat().st_mtime for o in objs) <= start:
            raise SystemExit(f'native_layout_checks.obj was not compiled for {side} in this build')
        checks.append(str(max(objs, key=lambda o: o.stat().st_mtime)))
    imports = {side: tier0_imports_resolved(args.bin / f'{side}.dll') for side in ('client', 'server')}
    artifacts = []
    for name in ('client.dll', 'client.pdb', 'server.dll', 'server.pdb'):
        path = args.bin / name
        st = path.stat()
        if st.st_mtime <= start:
            raise SystemExit('Stale build artifact: ' + str(path))
        artifacts.append(dict(path=str(path), size=st.st_size,
            modified_local=datetime.datetime.fromtimestamp(st.st_mtime).astimezone().isoformat(),
            sha256=hashlib.sha256(path.read_bytes()).hexdigest()))

    report = dict(retail_tier0=str(RETAIL_TIER0), retail_constructor_byte_writes=retail,
        layouts_match_development_pdb=True, layouts=sides,
        compile_time_checked=dict(types=COMPILE_CHECKED, objects=checks),
        tier0_imports_resolved_by_retail=imports, artifacts=artifacts, runtime_verified=False,
        limitations='Checks declared layouts, the retail constructors and artifact freshness. Legacy static '
                    'archives keep their own compiled layouts; POSIX sync-object layouts are not checked.')
    args.out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('Sync-object and job layouts match Portal 2; retail tier0 confirms the 8-byte sync object; DLL/PDB are fresh.')


if __name__ == '__main__':
    main()
