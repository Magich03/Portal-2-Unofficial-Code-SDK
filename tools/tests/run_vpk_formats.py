"""Check legacy VPK format acceptance and bounded native-parser rejection."""
import argparse
import ctypes
import hashlib
import json
import os
import re
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference-runtime',type=Path,required=True)
    parser.add_argument('--native-runtime',type=Path,required=True)
    args=parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    tree=b'txt\0 \0probe\0'+struct.pack('<IHHIIH',zlib.crc32(b'abc'),3,0x7fff,0,0,0xffff)+b'abc\0\0\0'
    cases={
        'unversioned':tree,
        'version0':struct.pack('<III',0x55aa1234,0,len(tree))+tree,
        'version1':struct.pack('<III',0x55aa1234,1,len(tree))+tree,
    }
    for name in ('standalone_relative','standalone_absolute','explicit_directory_name'):
        cases[name]=cases['version1']
    invalid={
        'truncated_header':struct.pack('<II',0x55aa1234,1),
        'oversized_directory':struct.pack('<III',0x55aa1234,1,0xffffffff)+tree,
        'truncated_entry':struct.pack('<III',0x55aa1234,1,16)+tree[:16],
        'missing_terminators':struct.pack('<III',0x55aa1234,1,len(tree)-3)+tree[:-3],
        'unterminated_string':b'txt',
        'no_data_descriptor':b'txt\0 \0probe\0'+struct.pack('<IHH',0,0,0xffff)+b'\0\0\0',
        'overflowing_payload':b'txt\0 \0probe\0'+struct.pack('<IHHIIH',0,0,0x7fff,0x7fffffff,10,0xffff)+b'\0\0\0',
    }
    root=Path(tempfile.mkdtemp(prefix='vpk-formats-',dir=ROOT/'build'))
    results={}
    for name,data in {**cases,**invalid}.items():
        runs={}
        variants=['reference','native'] if name in cases else ['native']
        for variant in variants:
            directory=root/(name+'-'+variant);directory.mkdir()
            filename='fixture.vpk' if name.startswith('standalone_') else 'fixture_dir.vpk'
            (directory/filename).write_bytes(data)
            argument='fixture'
            if name=='standalone_relative':argument=filename
            if name=='standalone_absolute':argument=str(directory/filename)
            if name=='explicit_directory_name':argument=filename
            runtime=args.reference_runtime if variant=='reference' else args.native_runtime
            env={k.upper():v for k,v in os.environ.items()}
            env['PATH']=str(runtime.resolve())+os.pathsep+env.get('PATH','')
            exe=ROOT/f'build/cmake/windows-x86/bin/RelWithDebInfo/vpk_{variant}_probe.exe'
            result=subprocess.run([str(exe),argument,'inspect'],cwd=directory,env=env,capture_output=True,text=True,timeout=15)
            # This probe has exactly two records. Unexpected output fails below.
            expected='empty\t0\nopen\tprobe.txt\t1\t3\t3\t32767\t3\t616263\t3\t0\n' if name in cases else 'empty\t1\nopen\tprobe.txt\t0\n'
            diagnostics=[r"CDynamicFunction: Loading library 'Kernel32\.dll' \([0-9A-Fa-f]+\)",
                         r"CDynamicFunction: Lookup of 'TryEnterCriticalSection' in 'Kernel32\.dll': [0-9A-Fa-f]+",
                         r"CDynamicFunction: Closing library 'Kernel32\.dll' \([0-9A-Fa-f]+\)"]
            records='\n'.join(line for line in result.stdout.splitlines()
                              if not any(re.fullmatch(pattern,line) for pattern in diagnostics))+'\n'
            passed=result.returncode==0 and records==expected
            runs[variant]={'exit':result.returncode,'stdout':result.stdout,'stderr':result.stderr,'passed':passed,
                           'exe_sha256':hashlib.sha256(exe.read_bytes()).hexdigest()}
        results[name]={'input_hex':data.hex(),'runs':runs}
    passed=all(run['passed'] for case in results.values() for run in case['runs'].values())
    (ROOT/'evidence/vpk-format-tests.json').write_text(json.dumps({'passed':passed,'directory':str(root),'cases':results,
        'limitations':'Malformed inputs tested only against the native implementation; no legacy crash equivalence claimed.'},indent=2)+'\n')
    for name,case in results.items():
        print(name, {v:r['passed'] for v,r in case['runs'].items()})
    if not passed:raise SystemExit('VPK format checks failed; see evidence/vpk-format-tests.json')


if __name__=='__main__':main()
