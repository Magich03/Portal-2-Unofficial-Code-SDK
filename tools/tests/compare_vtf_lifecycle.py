"""Compare texture-object lifecycle behavior using separately linked interfaces."""
import argparse
import difflib
import json
import os
from pathlib import Path
import subprocess
from compare_math_outputs import disable_windows_error_dialogs

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('candidate');parser.add_argument('reference');parser.add_argument('runtime');parser.add_argument('report')
    args=parser.parse_args();disable_windows_error_dialogs()
    env={k.upper():v for k,v in os.environ.items()};env['PATH']=args.runtime+os.pathsep+env.get('PATH','')
    outputs=[]
    for exe in (args.candidate,args.reference):
        run=subprocess.run([exe],env=env,capture_output=True,text=True,timeout=30)
        if run.returncode:raise RuntimeError(f'{exe}: exit {run.returncode}\n{run.stdout}\n{run.stderr}')
        outputs.append(run.stdout)
    labels=['init','custom','thumbnail','serialized','loaded','deleted','reinit']
    for output in outputs:
        assert [line.split()[0] for line in output.splitlines() if not line.startswith(' ')]==labels
    report={'match':outputs[0]==outputs[1],'stages':labels,'candidate':outputs[0],'reference':outputs[1]}
    Path(args.report).write_text(json.dumps(report,indent=2)+'\n')
    if not report['match']:
        print(''.join(difflib.unified_diff(outputs[1].splitlines(True),outputs[0].splitlines(True),fromfile='reference',tofile='candidate')))
        return 1
    print('All seven native texture lifecycle stages match the reference.');return 0

if __name__=='__main__':raise SystemExit(main())
