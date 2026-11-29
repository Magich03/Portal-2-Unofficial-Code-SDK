"""Audit the coordinated native VTF game switch; runtime success is separate."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET

def digest(path):
    return {'path':str(path),'mtime_ns':path.stat().st_mtime_ns,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--build-dir',type=Path,required=True)
    parser.add_argument('--artifact-dir',type=Path,required=True)
    parser.add_argument('--start',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--client-start',type=Path,help='Optional later client-only rebuild start')
    args=parser.parse_args();root=Path(__file__).resolve().parents[2]
    start=json.loads(args.start.read_text())['start_ns']
    public=root/'src/public/vtf/vtf.h';reference=root/'src/third_party/portal2-reference/public/vtf/vtf.h'
    assert public.read_bytes()==reference.read_bytes(),'Production declaration differs from verified native snapshot'
    legacy=root/'tools/tests/legacy_include/vtf/vtf.h'
    assert 'virtual ~IVTFTexture' not in legacy.read_text(errors='replace'),'Legacy oracle header has native destructor'
    records=[];ns={'m':'http://schemas.microsoft.com/developer/msbuild/2003'}
    for side in ('client','server'):
        source=root/f'src/game/shared/portal2_native/native_adapters_{side}.cpp'
        text=source.read_text()
        assert 'CNativeFwd_IVTFTexture' not in text and 'CNativeRev_IVTFTexture' not in text
        assert 'NATIVE_TYPE_IVTFTexture' not in text and 'NativeTraits< ::IVTFTexture >' not in text
        callbacks=re.findall(r'virtual void (?:s\d+_)?RegenerateTextureBits\([^)]*::IVTFTexture \*a1[^)]*\)\s*\{(.*?)\n\t\}',text,re.S)
        assert callbacks,f'{side}: texture regeneration boundary not found'
        for body in callbacks:
            assert not re.search(r'Native(?:From|To)Engine\(\s*a1\s*\)',body),f'{side}: native VTF callback pointer is still converted'
        artifact_start=json.loads(args.client_start.read_text())['start_ns'] if side=='client' and args.client_start else start
        artifacts=[]
        for suffix in ('dll','pdb','map'):
            path=args.artifact_dir/f'{side}.{suffix}'
            assert path.stat().st_mtime_ns>=artifact_start,f'Stale output: {path}'
            artifacts.append(digest(path))
        mapping=(args.artifact_dir/f'{side}.map').read_text(errors='replace')
        assert not re.search(r'\bvtf:',mapping,re.I),f'{side}: legacy archive contributes symbols'
        if side=='client':
            assert re.search(r'\?CreateVTFTexture@@.*portal2_vtf_native:',mapping), 'Factory not provided by source archive'
            assert re.search(r'\?DestroyVTFTexture@@.*portal2_vtf_native:',mapping), 'Destructor not provided by source archive'
            project=ET.parse(args.build_dir/'client.vcxproj')
            groups=[g for g in project.findall('m:ItemDefinitionGroup',ns) if 'RelWithDebInfo' in g.get('Condition','')]
            assert len(groups)==1
            dependencies=groups[0].find('m:Link/m:AdditionalDependencies',ns).text
            assert 'portal2_vtf_native.lib' in dependencies
            assert not re.search(r'(?:^|[;\\/])vtf\.lib(?:;|$)',dependencies,re.I)
        records.append({'side':side,'adapter_source':digest(source),'artifacts':artifacts})
    report={'scope':'Windows x86 source VTF linkage, native production declaration, adapter removal and fresh game artifacts. Engine runtime validation is NOT implied.','headers':[digest(public),digest(reference),digest(legacy)],'builds':records,'game_runtime_verified':False}
    args.output.write_text(json.dumps(report,indent=2)+'\n')
    print('PASS: native VTF declarations and source linkage; no VTF adapters or legacy archive contributions; six fresh game artifacts.')

if __name__=='__main__':main()
