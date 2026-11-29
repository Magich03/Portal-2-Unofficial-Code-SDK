"""Report remaining migration dependencies; --require-clean fails until removed."""
import argparse
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
REBUILT = {'bonesetup', 'meshutils', 'responserules_runtime', 'interfaces', 'jpeglib',
           # Source targets in cmake/Tier1.cmake, linked by CMakeLists.txt.
           'tier1', 'tier2', 'tier3', 'vgui_controls', 'matsys_controls', 'videocfg'}
SOURCE_COMPONENT_GAPS = {
    'vtf': 'Native source object linked; Windows x86 procedural engine callback verified. Broader authoring edge cases, remaining bitmap conversion formats, all engine-owned texture uses and other platform ABIs remain unverified.',
    'npsclient': 'Source Windows driver wrapper linked; physical TrackIR hardware, different-driver reinitialization and concurrency remain unverified.',
    'choreoobjects': 'Runtime is source-built; sceneimage.cpp authoring API still needs cmdlib, scriplib and LZMA source integration.',
    'raytrace': 'Runtime is source-built; AddBSPFace and InitializeFromLoadedBSP still require source bsplib authoring integration.',
    'vpklib': 'Native source implementation linked; broader mutation/cache, I/O failure, concurrency and runtime add-on regressions remain unverified. VPK v2 is not implemented.'}
ENGINE_IMPORTS = {'tier0', 'vstdlib', 'steam_api'}

def audit():
    dependencies = {}
    targets = {}
    for name in ('client', 'server'):
        text = (ROOT / f'cmake/targets/{name}.cmake').read_text()
        def entries(key):
            block = re.search(r'set\(P2_' + name.upper() + '_' + key + r'\n(.*?)\n\)', text, re.S)
            return re.findall(r'"([^"\n]+)"', block.group(1)) if block else []
        sources = [p.replace('${PROJECT_SOURCE_DIR}/', '') for p in entries('SOURCES')]
        targets[name] = {'source_count': len(sources),
                         'missing_sources': [p for p in sources if not (ROOT/p).is_file()],
                         'active_swarm_paths': [p for p in sources if '/swarm/' in p.lower()],
                         'adapter_sources': [p for p in sources if 'native_adapters_' in p],
                         'compatibility_sources': [p for p in sources if 'native_compat' in p]}
        for path in entries('LIBRARIES'):
            relative = path.replace('${PROJECT_SOURCE_DIR}/', '')
            file = ROOT / relative
            stem = file.stem
            item = dependencies.setdefault(relative, {
                'name': stem,
                'status': 'source-built-runtime' if stem in SOURCE_COMPONENT_GAPS else 'source-built' if stem in REBUILT else 'engine-import' if stem in ENGINE_IMPORTS else 'legacy-static-archive',
                'consumers': [],
                'exists': file.is_file(),
                'sha256': hashlib.sha256(file.read_bytes()).hexdigest() if file.is_file() else None,
                'candidate_source_files': len(list((ROOT/'src'/stem).rglob('*.cpp'))) if (ROOT/'src'/stem).is_dir() else 0,
            })
            item['consumers'].append(name)
    legacy = [p for p, d in dependencies.items() if d['status'] == 'legacy-static-archive']
    return {'schema': 1, 'clean_sdk': not legacy and not SOURCE_COMPONENT_GAPS and not any(t['adapter_sources'] or t['compatibility_sources'] or t['missing_sources'] for t in targets.values()),
            'verified_runtime_abi': 'windows-x86', 'targets': targets,
            'source_component_gaps': SOURCE_COMPONENT_GAPS,
            'dependencies': dependencies, 'remaining_legacy_archive_count': len(legacy),
            'known_binary_patch': 'tools/patch_particle_emitter.py (existing particles.lib)',
            'source_availability_note': 'Candidate file counts do not establish a complete library implementation.'}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--require-clean', action='store_true')
    parser.add_argument('--output', type=Path, default=ROOT/'build/dependency-audit.json')
    args = parser.parse_args()
    report = audit()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Legacy static archives: {report["remaining_legacy_archive_count"]}; clean SDK: {report["clean_sdk"]}')
    for name, target in report['targets'].items():
        print(f'{name}: {target["source_count"]} sources, {len(target["adapter_sources"])} adapter files, {len(target["missing_sources"])} missing sources')
    if args.require_clean and not report['clean_sdk']:
        raise SystemExit('Source-only Portal 2 SDK requirements are not yet met; see ' + str(args.output))

if __name__ == '__main__':
    main()
