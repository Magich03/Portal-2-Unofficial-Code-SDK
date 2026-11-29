"""Check direct imports from Portal 2's own DLLs without loading any module."""
import json
import sys
from pathlib import Path
from inspect_pe import inspect

root=Path(__file__).resolve().parents[1]
game=Path(sys.argv[1] if len(sys.argv)>1 else r'D:\SteamLibrary\steamapps\common\Portal 2')
results=[]
for target in ('server','client'):
    path=root/f'game/portal2_native/bin/{target}.dll'
    if not path.is_file():
        results.append({'target':target,'library':str(path),'status':'missing_binary','reason':'The mod DLL has not been successfully built and published.'})
        continue
    binary=inspect(path)
    for group in binary['imported_symbols']:
        name=group['library']
        candidates=[game/'bin'/name,game/'portal2/bin'/name,game/name]
        dependency=next((p for p in candidates if p.is_file()),None)
        if dependency is None:
            results.append({'target':target,'library':name,'status':'not_checked','reason':'Not present at the inspected game-local paths; system/deployment resolution is outside this check.'})
            continue
        provider=inspect(dependency)
        missing=[s['name'] for s in group['symbols'] if 'name' in s and s['name'] not in provider['exports']]
        ordinals=[s['ordinal'] for s in group['symbols'] if 'ordinal' in s]
        results.append({'target':target,'library':name,'path':str(dependency),'sha256':provider['sha256'],'status':'missing_symbols' if missing else 'named_imports_present','missing':missing,'unchecked_ordinals':ordinals})
report={'results':results,'runtime_compatibility_established':False,'limitations':['Checks direct named PE imports only. It does not validate virtual methods, object layouts, exports forwarded to other modules, delayed imports, or runtime initialization.']}
(root/'evidence/mod-import-check.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
for item in results:print(item['target'],item['library'],item['status'],item.get('missing',[]))
raise SystemExit(1 if any(r['status'] in ('missing_symbols','missing_binary') for r in results) else 0)
