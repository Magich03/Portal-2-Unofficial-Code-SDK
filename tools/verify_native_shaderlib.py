"""Compare the built native shader support interfaces with Portal 2 symbols."""
import argparse
import hashlib
import json
from pathlib import Path

import pdbtypes
from verify_native_interface import slots

ROOT = Path(__file__).resolve().parents[1]
INTERFACES = ['IShaderDLLInternal', 'IShader', 'IShaderInit', 'IShaderDynamicAPI',
              'IShaderShadow', 'IShaderSystem', 'IMaterialVar', 'IMaterial',
              'IMaterialSystemHardwareConfig', 'IShaderDLL', 'ITexture',
              'ICvar', 'IConVar', 'ConVar', 'ConCommandBase', 'IMaterialSystem',
              'IMatRenderContext', 'FlashlightState_t', 'LightDesc_t',
              'MaterialSystem_Config_t', 'ShaderParamInfo_t', 'ShaderComboSemantics_t',
              'CBasePerMaterialContextData', 'CBasePerInstanceContextData']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', type=Path, required=True)
    parser.add_argument('--pdb', type=Path, default=ROOT / 'build/cmake/windows-x86/lib/RelWithDebInfo/portal2_shaderlib_native.pdb')
    parser.add_argument('--out', type=Path, default=ROOT / 'evidence/native-shaderlib-interfaces.json')
    args = parser.parse_args()
    ours = pdbtypes.load_closure(args.pdb, INTERFACES)
    reference = pdbtypes.load_closure(args.reference, INTERFACES)
    report, failures = {}, []
    # Also compare base interfaces so inherited methods cannot escape the check.
    for name in sorted(set(INTERFACES) | set(ours) | set(reference)):
        if name not in ours or name not in reference:
            report[name] = {'missing_ours': name not in ours, 'missing_reference': name not in reference}
            failures.append(name)
            continue
        a, b = ours[name], reference[name]
        own, ref = slots(a), slots(b)
        differences = {k: {'ours': own.get(k), 'reference': ref.get(k)}
                       for k in own.keys() | ref.keys() if own.get(k) != ref.get(k)}
        def bases(t):
            return sorted((v['name'], v.get('offset')) for v in t['bases'])
        fields_match = a.get('fields', []) == b.get('fields', [])
        matches = not differences and a['size'] == b['size'] and bases(a) == bases(b) and fields_match
        report[name] = dict(slots=len(own), reference_slots=len(ref), differences=differences,
                            size=a['size'], reference_size=b['size'], bases=bases(a),
                            reference_bases=bases(b), fields_match=fields_match, matches=matches)
        if not matches:
            failures.append(name)
    args.out.write_text(json.dumps(dict(ours=str(args.pdb), reference=str(args.reference),
        compiler_pdb_sha256=hashlib.sha256(args.pdb.read_bytes()).hexdigest(),
        interfaces=report, failures=failures), indent=2) + '\n', encoding='utf-8')
    if failures:
        raise SystemExit('Native shader interface differences: ' + ', '.join(failures))
    print(f'Native shader support: {len(report)} types match reference slots, sizes, fields and bases.')


if __name__ == '__main__':
    main()
