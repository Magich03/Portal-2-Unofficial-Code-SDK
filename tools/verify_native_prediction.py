"""Verify the built Win32 prediction contract and artifact freshness without loading DLLs."""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import pdbtypes


def methods(t):
    result = []
    for method in t['methods']:
        m = {k: method[k] for k in ('ret', 'params', 'const', 'offset', 'intro', 'pure')}
        # DIA emits a qualified destructor name for modern MSVC and an
        # unqualified one for the reference compiler. Preserve its actual ABI.
        m['name'] = method['name'].rsplit('::', 1)[-1]
        result.append(m)
    return sorted(result, key=lambda m: (m['offset'], m['name']))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bin', type=Path, default=pdbtypes.ROOT / 'build/cmake/windows-x86/bin/RelWithDebInfo')
    parser.add_argument('--build-start', type=Path, default=pdbtypes.ROOT / 'build/logs/native-prediction-build-start.json')
    parser.add_argument('--out', type=Path, default=pdbtypes.ROOT / 'evidence/native-prediction-interface-validation.json')
    args = parser.parse_args()
    own = pdbtypes.load(args.bin / 'client.pdb', ['IPrediction'])['IPrediction']
    reference = pdbtypes.load(pdbtypes.REFERENCE['client'], ['IPrediction'])['IPrediction']
    if methods(own) != methods(reference):
        raise SystemExit('Prediction interface differs from the reference PDB')
    generated = (pdbtypes.ROOT / 'src/game/shared/portal2_native/native_adapters_client.cpp').read_text()
    if 'IPrediction' in generated or 'VClientPrediction001' in generated:
        raise SystemExit('Prediction is still intercepted by the generated adapter')
    start = json.loads(args.build_start.read_text())['started_unix']
    artifacts = []
    for name in ('client.dll', 'client.pdb'):
        path = args.bin / name
        st = path.stat()
        if st.st_mtime <= start:
            raise SystemExit('Stale build artifact: ' + str(path))
        artifacts.append(dict(path=str(path), size=st.st_size,
            modified_local=datetime.datetime.fromtimestamp(st.st_mtime).astimezone().isoformat(),
            sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    report = dict(methods_match_development_pdb=True, methods=methods(own),
        prediction_adapter_absent=True, artifacts=artifacts, runtime_verified=False,
        limitations='Checks declarations, generated export path and freshness; does not prove runtime behavior or full prediction parity.')
    args.out.write_text(json.dumps(report, indent=2) + '\n')
    print('Native prediction declarations match; adapter absent; DLL/PDB are fresh.')


if __name__ == '__main__':
    main()
