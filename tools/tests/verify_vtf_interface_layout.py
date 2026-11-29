"""Check actual MSVC VTF layout reports against the existing engine-call mapping.

This is a Windows x86 declaration gate, not runtime validation of a native
texture implementation. Build both vtf_interface_*_probe targets into LOG.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('log', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    contents = args.log.read_text(errors='replace')
    sections = contents.split('IVTFTexture::$vftable@:')[1:]
    if len(sections) != 2:
        raise ValueError('Expected exactly native and legacy compiler layouts')
    layouts = []
    for section in sections:
        rows = [(int(slot), name) for slot, name in re.findall(
            r'^\s*(\d+)\s*\|\s*&IVTFTexture::([^\r\n]+)', section, re.M)]
        layouts.append(rows)
    native = next(rows for rows in layouts if rows and rows[0][1] == '{dtor}')
    legacy = next(rows for rows in layouts if rows and rows[0][1] == 'Init')
    if len(native) != 56 or len(legacy) != 55:
        raise ValueError('Unexpected VTF method count')
    if native[1:] != [(slot+1, name) for slot, name in legacy]:
        raise ValueError('Native layout differs beyond the destructor slot')
    checked = []
    for side in ['client', 'server']:
        path = root / f'src/game/shared/portal2_native/native_adapters_{side}.cpp'
        text = path.read_text()
        calls = [(int(slot), name) for name, slot in re.findall(
            r'NATIVE_TRACE\( "IVTFTexture::([^"\r\n]+)" \);.*?NATIVE_VCALL\( m_pNative, (\d+),', text, re.S)]
        if sorted(calls) != sorted(native[1:]):
            raise ValueError(f'{side} engine-call mapping differs from native declarations')
        checked.append({'side': side, 'path': str(path.relative_to(root)),
                        'sha256': hashlib.sha256(path.read_bytes()).hexdigest(), 'checked_calls': len(calls)})
    result = {'scope': 'MSVC Windows x86 declaration layout; no engine runtime or factory validation',
              'native_slots': native, 'legacy_slots': legacy,
              'existing_engine_call_mapping': checked,
              'log': str(args.log), 'log_sha256': hashlib.sha256(args.log.read_bytes()).hexdigest(),
              'required_atomic_switch': ['native public IVTFTexture declaration',
                  'source-built CreateVTFTexture/DestroyVTFTexture implementation',
                  'remove IVTFTexture adapter mapping on client and server',
                  'compile legacy reference executables against isolated legacy declarations'],
              'runtime_regression_boundary': 'CCamoTextureRegen::RegenerateTextureBits receives engine-owned IVTFTexture'}
    args.output.write_text(json.dumps(result, indent=2)+'\n')
    print('PASS: 56 native slots, 55 legacy slots; all 110 client/server mapped calls agree.')

if __name__ == '__main__':
    main()
