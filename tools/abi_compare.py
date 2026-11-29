"""Compare interface vtables and struct layouts between a Portal 2 reference PDB
and a PDB from our native build (both read through DIA by pdb_interfaces.exe).

Usage:
  python abi_compare.py client|server [--types T1 T2 ...] [--json OUT]

The reference PDB is the 2014 development build; retail-specific vtable
insertions are tracked separately (evidence/retail-vs-dev) and applied by the
adapter generator, not here.
"""
import argparse
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIA = r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\DIA SDK\bin\amd64\msdia140.dll'
REF = {
    'client': r'D:\Stuff\Portal 2 2014 Dev\game\portal2\bin\Client.pdb',
    'server': r'D:\Stuff\Portal 2 2014 Dev\game\portal2\bin\Server.pdb',
}
OURS = {
    'client': ROOT / 'game/portal2_native/bin/client.pdb',
    'server': ROOT / 'game/portal2_native/bin/server.pdb',
}

COMMON = [
    'IAppSystem', 'IBaseFileSystem', 'IFileSystem', 'ICvar', 'ConCommandBase', 'ConVar', 'ConCommand',
    'IConVar', 'IMaterialSystem', 'IMaterial', 'ITexture', 'IMatRenderContext', 'IMaterialVar',
    'IMesh', 'IVertexBuffer', 'IIndexBuffer', 'IMaterialSystemHardwareConfig', 'IStudioRender',
    'IDataCache', 'IMDLCache', 'IPhysics', 'IPhysicsEnvironment', 'IPhysicsObject',
    'IPhysicsCollision', 'IPhysicsSurfaceProps', 'IPhysicsShadowController', 'IPhysicsMotionController',
    'IVModelInfo', 'IEngineTrace', 'IVDebugOverlay', 'ISpatialPartition', 'IGameEventManager2',
    'IGameEvent', 'INetworkStringTableContainer', 'INetworkStringTable', 'IUniformRandomStream',
    'ISoundEmitterSystemBase', 'ISceneFileCache', 'IScriptManager', 'IScriptVM', 'IEngineSound',
    'IStaticPropMgr', 'IInputSystem', 'IMatchFramework', 'IMatchSession', 'IMatchExtensions',
    'IHandleEntity', 'ICollideable', 'CGlobalVarsBase', 'CGlobalVars', 'ClientClass', 'ServerClass',
    'RecvTable', 'RecvProp', 'SendTable', 'SendProp', 'studiohdr_t', 'CViewSetup', 'Ray_t',
    'CBaseTrace', 'CGameTrace', 'csurface_t', 'model_t', 'IGameMovement', 'CMoveData',
    'IXboxSystem', 'IUploadGameStats', 'IEngineVGui', 'IVEngineCache', 'KeyValues',
    'IKeyValuesSystem', 'ILocalize', 'IProcessUtils', 'IEffects',
]
SIDE = {
    'client': COMMON + [
        'IVEngineClient', 'IBaseClientDLL', 'IVModelInfoClient', 'IVModelRender', 'IVEfx',
        'IVRenderView', 'IShadowMgr', 'IStaticPropMgrClient', 'IGameUIFuncs', 'IClientEntityList',
        'IPrediction', 'IClientEntity', 'IClientNetworkable', 'IClientRenderable', 'IClientUnknown',
        'IClientThinkable', 'IClientModelRenderable', 'IClientAlphaProperty', 'IClientLeafSystemEngine',
        'IClientRenderTargets', 'IClientMode', 'IGameConsole', 'IGameUI', 'IMatSystemSurface',
        'vgui::ISurface', 'vgui::IPanel', 'vgui::IVGui', 'vgui::IInput', 'vgui::ISystem',
        'vgui::ISchemeManager', 'vgui::IScheme', 'vgui::IInputInternal', 'IClientTools',
        'IClientEngineTools', 'IAvi', 'IBik', 'IEngineClientReplay', 'IClientDLLSharedAppSystems',
        'IClientVirtualReality', 'IVideoServices', 'IParticleSystemQuery', 'CParticleSystemDefinition',
    ],
    'server': COMMON + [
        'IVEngineServer', 'IServerGameDLL', 'IServerGameEnts', 'IServerGameClients', 'IServerGameTags',
        'IVModelInfo', 'IStaticPropMgrServer', 'IPlayerInfoManager', 'IBotManager', 'IServerPluginHelpers',
        'IServerNetworkable', 'IServerUnknown', 'IServerEntity', 'IServerTools', 'IServerDLLSharedAppSystems',
        'IServerGCLobby', 'IHLTVDirector', 'IVoiceServer', 'edict_t', 'CBaseEdict', 'IServerFoundry',
    ],
}


def dump(pdb, types):
    out = subprocess.run([str(ROOT / 'tools/pdb_interfaces.exe'), DIA, str(pdb), *types],
                         capture_output=True, text=True, encoding='utf-8', errors='replace')
    if out.returncode:
        raise SystemExit(f'pdb_interfaces failed on {pdb}: {out.stderr}')
    data = json.loads(out.stdout)
    by = {}
    for t in data['types']:
        # Prefer the definition (non-zero size) when forward references also appear.
        if t['name'] not in by or (t['size'] and not by[t['name']]['size']):
            by[t['name']] = t
    return by


def norm(t):
    return t.replace('struct ', '').replace('class ', '').replace('enum ', '').replace(' ', '')


def vtable(t):
    ms = [m for m in t['methods'] if m['offset'] is not None and m['intro']]
    ms.sort(key=lambda m: m['offset'])
    return [(m['offset'] // 4, m['name'].split('::')[-1], norm(m['type']), m.get('const', False)) for m in ms]


def compare(side, types, out_json=None):
    ref, ours = dump(REF[side], types), dump(OURS[side], types)
    report = {}
    for name in types:
        a, b = ref.get(name), ours.get(name)
        if not a or not b:
            report[name] = {'status': 'missing_reference' if not a else 'missing_ours'}
            continue
        r = {'size': [a['size'], b['size']], 'bases': [[x['name'] for x in a['bases']], [x['name'] for x in b['bases']]]}
        va, vb = vtable(a), vtable(b)
        r['vtable'] = {'reference': va, 'ours': vb}
        r['vtable_equal'] = [(n, s, c) for _, n, s, c in va] == [(n, s, c) for _, n, s, c in vb] and \
            [i for i, *_ in va] == [i for i, *_ in vb]
        fa = sorted((f['offset'], f['name'], norm(f['type'])) for f in a['fields'] if f['offset'] is not None and f['data_kind'] == 7)
        fb = sorted((f['offset'], f['name'], norm(f['type'])) for f in b['fields'] if f['offset'] is not None and f['data_kind'] == 7)
        r['fields_equal'] = fa == fb
        if not r['fields_equal']:
            r['fields'] = {'reference': fa, 'ours': fb}
        ok = r['vtable_equal'] and r['fields_equal'] and a['size'] == b['size'] and r['bases'][0] == r['bases'][1]
        r['status'] = 'same' if ok else 'differs'
        report[name] = r
    if out_json:
        Path(out_json).write_text(json.dumps(report, indent=1), encoding='utf-8')
    for name, r in report.items():
        if r['status'] == 'same':
            continue
        extra = ''
        if 'size' in r:
            extra = f"size {r['size'][0]}/{r['size'][1]} vt {len(r['vtable']['reference'])}/{len(r['vtable']['ours'])}" \
                    f"{'' if r['vtable_equal'] else ' VT'}{'' if r['fields_equal'] else ' FIELDS'}" \
                    f"{'' if r['bases'][0] == r['bases'][1] else ' BASES'}"
        print(f"{r['status']:18s} {name:32s} {extra}")
    same = sum(1 for r in report.values() if r['status'] == 'same')
    print(f'{side}: {same}/{len(report)} identical')
    return report


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('side', choices=['client', 'server'])
    p.add_argument('--types', nargs='*')
    p.add_argument('--json')
    a = p.parse_args()
    compare(a.side, a.types or SIDE[a.side], a.json or ROOT / f'evidence/abi-{a.side}.json')


if __name__ == '__main__':
    main()
