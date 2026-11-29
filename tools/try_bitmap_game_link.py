"""Isolated bitmap link trial using existing CMake client objects; never deploys."""
from pathlib import Path
import hashlib
import json
import os
import re
import subprocess
import time

root = Path(__file__).resolve().parents[1]
build = root / 'build/cmake/windows-x86'
out = build / 'bitmap-link-trial'
out.mkdir(exist_ok=True)
tlog = build / 'client.dir/RelWithDebInfo/client.tlog/link.command.1.tlog'
lines = tlog.read_text(encoding='utf-16').splitlines()
if sum(line.startswith('^') for line in lines) != 1:
    raise RuntimeError('Expected one authoritative link command record')
command = '\n'.join(line for line in lines if not line.startswith('^'))
candidate = build / 'lib/RelWithDebInfo/portal2_bitmap.lib'
old = str(root / 'src/lib/public/bitmap.lib')
pattern = re.compile(re.escape('"' + old + '"'), re.I)
command, replaced = pattern.subn(lambda _: '"' + str(candidate) + '"', command)
if replaced == 1:
    input_mode = 'replace-legacy-bitmap'
elif replaced == 0:
    # The integration configuration may already select the source archive.
    # Replaying it must still prove that no explicit legacy bitmap is present.
    tokens = re.findall(r'"[^"]*"|\S+', command)
    libraries = [token.strip('"').replace('\\', '/').lower() for token in tokens
                 if not token.startswith('/')]
    if any(value.endswith('/bitmap.lib') or value == 'bitmap.lib' for value in libraries):
        raise RuntimeError('Unrecognized explicit legacy bitmap archive')
    if not any(value.endswith('/portal2_bitmap.lib') for value in libraries):
        raise RuntimeError('No source or legacy bitmap archive in recorded link command')
    input_mode = 'replay-source-bitmap'
else:
    raise RuntimeError('Repeated explicit legacy bitmap archives')
for option, filename in [('OUT','client.dll'), ('PDB','client.pdb'), ('IMPLIB','client.lib')]:
    command, count = re.subn(r'/' + option + r':(?:"[^"]*"|\S+)',
        lambda _: '/' + option + ':"' + str(out / filename) + '"', command, flags=re.I)
    if count != 1:
        raise RuntimeError('Missing or repeated output option ' + option)
command = re.sub(r'/MAP(?=\s|$)', lambda _: '/MAP:"' + str(out / 'client.map') + '"', command, flags=re.I)
command += '\n/NODEFAULTLIB:bitmap.lib\n'
vc = Path(r'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207')
sdk = Path(r'C:/Program Files (x86)/Windows Kits/10/Lib/10.0.26100.0')
for directory in [vc/'lib/x86', sdk/'ucrt/x86', sdk/'um/x86']:
    if not directory.is_dir(): raise RuntimeError('Missing toolchain library directory: ' + str(directory))
    command += '/LIBPATH:"' + str(directory) + '"\n'
response = out / 'client.rsp'
response.write_text(command)
environment = {key.upper(): value for key,value in os.environ.items()}
environment['PATH'] = str(Path(r'C:/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x64')) + os.pathsep + environment.get('PATH','')
start = time.time_ns()
with (out/'link.log').open('w') as log:
    result = subprocess.run([str(vc/'bin/Hostx64/x86/link.exe'), '@'+str(response)], cwd=build,
                            env=environment, stdout=log, stderr=subprocess.STDOUT)
report = {'started_ns':start,'exit_code':result.returncode,'input_mode':input_mode,'candidate_sha256':hashlib.sha256(candidate.read_bytes()).hexdigest(),
          'source_tlog_sha256':hashlib.sha256(tlog.read_bytes()).hexdigest(),'response_sha256':hashlib.sha256(response.read_bytes()).hexdigest(),
          'log':str(out/'link.log'),'deployed':False,'limitations':'Reuses existing game objects. A successful link does not validate behavior, layouts, or full SDK completeness.'}
if result.returncode == 0:
    report['artifacts'] = []
    for name in ['client.dll','client.pdb','client.map']:
        path=out/name
        if path.stat().st_mtime_ns <= start: raise RuntimeError('Stale linked artifact: '+str(path))
        report['artifacts'].append({'path':str(path),'modified_ns':path.stat().st_mtime_ns,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
(root/'evidence/bitmap-game-link-trial.json').write_text(json.dumps(report,indent=2)+'\n')
print('Isolated link exit:',result.returncode)
print((out/'link.log').read_text(errors='replace')[-18000:])
