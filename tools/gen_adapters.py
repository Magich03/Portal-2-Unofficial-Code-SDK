"""Generate Alien-Swarm-ABI <-> Portal 2-ABI adapters for engine interfaces.

The game DLLs (and the prebuilt Alien Swarm libraries they link) are compiled
against Alien Swarm interface headers. Portal 2's engine exports the same
interface names with different vtables. This tool emits

  forward adapters  for engine-implemented types: derive from the Alien Swarm
                    class and call the Portal 2 object by vtable slot;
  reverse adapters  for game-implemented types the engine calls: present the
                    Portal 2 vtable and call our Alien Swarm implementation;

converting adapted object pointers in both directions on every call
(see src/game/shared/portal2_native/native_abi.h).

Layouts come from two PDBs read through DIA:
  ours      - game/portal2_native/bin/<side>.pdb (Alien Swarm headers)
  reference - the 2014 Portal 2 PDB, adjusted by tools/retail_insertions.json
              (measured against retail with rtti_vtables.py)
Direction comes from RTTI base-class lists of the retail engine DLLs and of
our DLL (evidence/implementers-*.json, also from rtti_vtables.py).

Methods without an automatic mapping use bodies from tools/adapter_manual.py,
or report NativeUnsupported() at runtime. evidence/adapters-<side>.md lists them.

Usage:
  python gen_adapters.py analyze client|server
  python gen_adapters.py generate client|server
"""
import argparse
import json
import re
from collections import defaultdict
from pathlib import Path

import pdbtypes

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'src'
OUT_DIR = SRC / 'game/shared/portal2_native'

# Engine interfaces obtained from the app-system factory: type -> (our version, retail version)
FACTORY = {
    'client': {
        'IVEngineClient': ('VEngineClient013', 'VEngineClient015'),
        'IVModelRender': ('VEngineModel016',) * 2,
        'IVEfx': ('VEngineEffects001',) * 2,
        'IEngineTrace': ('EngineTraceClient004',) * 2,
        'IVRenderView': ('VEngineRenderView013',) * 2,
        'IVDebugOverlay': ('VDebugOverlay004',) * 2,
        'IDataCache': ('VDataCache003',) * 2,
        'IVModelInfoClient': ('VModelInfoClient004',) * 2,
        'IEngineVGui': ('VEngineVGui001',) * 2,
        'INetworkStringTableContainer': ('VEngineClientStringTable001',) * 2,
        'ISpatialPartition': ('SpatialPartition001',) * 2,
        'IShadowMgr': ('VEngineShadowMgr002',) * 2,
        'IStaticPropMgrClient': ('StaticPropMgrClient005',) * 2,
        'IEngineSound': ('IEngineSoundClient003',) * 2,
        'IFileSystem': ('VFileSystem017',) * 2,
        'IUniformRandomStream': ('VEngineRandom001',) * 2,
        'IGameUIFuncs': ('VENGINE_GAMEUIFUNCS_VERSION005',) * 2,
        'IGameEventManager2': ('GAMEEVENTSMANAGER002',) * 2,
        'ISoundEmitterSystemBase': ('VSoundEmitter003',) * 2,
        'IInputSystem': ('InputSystemVersion001',) * 2,
        'IAvi': ('VAvi001',) * 2,
        'IBik': ('VBik001',) * 2,
        'ISceneFileCache': ('SceneFileCache002',) * 2,
        'IXboxSystem': ('XboxSystemInterface001', 'XboxSystemInterface002'),
        'IUploadGameStats': ('ServerUploadGameStats001',) * 2,
        'IScriptManager': ('VScriptManager009',) * 2,
        'IMaterialSystem': ('VMaterialSystem080',) * 2,
        'IMaterialSystemHardwareConfig': ('MaterialSystemHardwareConfig013',) * 2,
        'IStudioRender': ('VStudioRender026',) * 2,
        'IMDLCache': ('MDLCache004',) * 2,
        'ICvar': ('VEngineCvar007',) * 2,
        'ILocalize': ('Localize_001',) * 2,
        'IMatSystemSurface': ('MatSystemSurface006',) * 2,
        'vgui::ISurface': ('VGUI_Surface031',) * 2,
        'vgui::IVGui': ('VGUI_ivgui008',) * 2,
        'vgui::IPanel': ('VGUI_Panel009',) * 2,
        'vgui::IInput': ('VGUI_Input005',) * 2,
        'vgui::IInputInternal': ('VGUI_InputInternal001',) * 2,
        'vgui::ISchemeManager': ('VGUI_Scheme010',) * 2,
        'vgui::ISystem': ('VGUI_System010',) * 2,
        'IMatchFramework': ('MATCHFRAMEWORK_001',) * 2,
        'IKeyValuesSystem': ('KeyValuesSystem002',) * 2,
    },
    'server': {
        'IVEngineServer': ('VEngineServer022',) * 2,
        'IVModelInfo': ('VModelInfoServer002',) * 2,
        'IEngineTrace': ('EngineTraceServer004',) * 2,
        'IVDebugOverlay': ('VDebugOverlay004',) * 2,
        'IDataCache': ('VDataCache003',) * 2,
        'INetworkStringTableContainer': ('VEngineServerStringTable001',) * 2,
        'ISpatialPartition': ('SpatialPartition001',) * 2,
        'IStaticPropMgrServer': ('StaticPropMgrServer002',) * 2,
        'IEngineSound': ('IEngineSoundServer003',) * 2,
        'IFileSystem': ('VFileSystem017',) * 2,
        'IUniformRandomStream': ('VEngineRandom001',) * 2,
        'IGameEventManager2': ('GAMEEVENTSMANAGER002',) * 2,
        'ISoundEmitterSystemBase': ('VSoundEmitter003',) * 2,
        'ISceneFileCache': ('SceneFileCache002',) * 2,
        'IXboxSystem': ('XboxSystemInterface001', 'XboxSystemInterface002'),
        'IScriptManager': ('VScriptManager009',) * 2,
        'IMaterialSystem': ('VMaterialSystem080',) * 2,
        'IMDLCache': ('MDLCache004',) * 2,
        'ICvar': ('VEngineCvar007',) * 2,
        'IMatchFramework': ('MATCHFRAMEWORK_001',) * 2,
        'IServerPluginHelpers': ('ISERVERPLUGINHELPERS001',) * 2,
        'IKeyValuesSystem': ('KeyValuesSystem002',) * 2,
    },
}

# Interfaces the retail engine requests from this module: version -> type.
# Only these get reverse adapters; our own code must keep getting our objects.
EXPORTS = {
    'client': {
        'VClient016': 'IBaseClientDLL',
        'VClientEntityList003': 'IClientEntityList',
        'ClientLeafSystem002': 'IClientLeafSystemEngine',
        'VClientPrediction001': 'IPrediction',
        'ClientRenderTargets001': 'IClientRenderTargets',
        'VClientDllSharedAppSystems001': 'IClientDLLSharedAppSystems',
        'VCLIENTMATERIALSYSTEM001': 'IClientMaterialSystem',
        'GameUI011': 'IGameUI',
        'GameConsole004': 'IGameConsole',
        'ClientAlphaPropertyMgrV001': 'IClientAlphaPropertyMgr',
    },
    'server': {
        'ServerGameDLL005': 'IServerGameDLL',
        'ServerGameEnts001': 'IServerGameEnts',
        'ServerGameClients004': 'IServerGameClients',
        'ServerGameTags001': 'IServerGameTags',
        'VServerDllSharedAppSystems001': 'IServerDLLSharedAppSystems',
    },
}

# Header-edited to the Portal 2 layout instead (game-only users, callback heavy);
# pointers to these pass through unchanged.
HEADER_EDITED = {
    'IPrediction', 'IClientLeafSystemEngine',
    # Existing raw VGUI boundary; native declarations verified against the built PDB.
    'vgui::ISystem',
    'IPhysics', 'IPhysicsEnvironment', 'IPhysicsObject', 'IPhysicsCollision', 'IPhysicsSurfaceProps',
    'IPhysicsShadowController', 'IPhysicsMotionController', 'IPhysicsSpring', 'IPhysicsConstraint',
    'IPhysicsConstraintGroup', 'IPhysicsFluidController', 'IPhysicsVehicleController',
    'IPhysicsPlayerController', 'IPhysicsFrictionSnapshot', 'IPhysicsCollisionSet', 'IPhysicsGameTrace',
    'IPhysicsObjectPairHash', 'IPhysicsCollisionData', 'IPhysicsTraceFilter',
    'ICollideable', 'IHandleEntity', 'IClientEntity', 'IClientNetworkable', 'IClientRenderable',
    'IClientUnknown', 'IClientThinkable', 'IClientModelRenderable', 'IClientAlphaProperty',
    'IServerNetworkable', 'IServerUnknown', 'IServerEntity',
}

# Game classes that appear in engine signatures only as opaque handles.
OPAQUE_PREFIXES = ('C_', 'CBase', 'vgui::Panel', 'vgui::Menu', 'vgui::BuildGroup', 'vgui::IHTML',
                   'CNewParticleEffect', 'IClientVehicle', 'IRagdoll', 'ISave', 'IRestore',
                   'IAchievement', 'ResponseRules::', 'CFunctor', 'CUtl')

# Alien Swarm name -> Portal 2 name, where only the name changed.
RENAMES = {
    ('IVEngineClient', 'CopyFile'): 'CopyLocalFile',
    ('IMaterialSystem', 'RegisterPaintMapDataManager'): 'RegisterPaintmapDataManager',
    ('IVEngineServer', 'HasPaintMap'): 'HasPaintmap',
}


def load_json(path, default):
    return json.loads(path.read_text(encoding='utf-8')) if path.is_file() else default


RETAIL_INSERTIONS = load_json(ROOT / 'tools/retail_insertions.json', {})
# Reference slots at/after which a retail vtable is not understood (reshuffled).
RETAIL_UNSAFE_FROM = {'IInputSystem': 53}


# Win32 A/W macros some translation units had active when they compiled our headers.
WIN32_MACROS = {'CopyFile', 'LoadCursorFromFile', 'GetObject', 'CreateFont', 'DrawText', 'PostMessage',
                'SendMessage', 'GetCurrentDirectory', 'SetCurrentDirectory', 'CreateEvent', 'GetUserName',
                'LoadLibrary', 'FindFirstFile', 'FindNextFile', 'DeleteFile', 'MoveFile', 'GetFileAttributes',
                'GetClassName', 'GetMessage', 'CreateDirectory', 'GetCommandLine', 'RegisterClass'}


def simple(name):
    s = name.split('::')[-1]
    if s[-1:] in ('A', 'W') and s[:-1] in WIN32_MACROS:
        return s[:-1]
    return s


def ident(name):
    return re.sub(r'\W', '_', name)


class Layout:
    """Flattened vtables of one UDT: {subobject offset: {slot: method}}."""

    def __init__(self, udts, name):
        self.udts, self.name = udts, name
        self.tables = defaultdict(dict)
        self.subnames = {}
        self.missing = set()
        self.found = name in udts
        self._walk(name, 0)

    def _walk(self, name, offset):
        t = self.udts.get(name)
        if t is None:
            self.missing.add(name)
            return
        self.subnames.setdefault(offset, name)
        for b in sorted(t['bases'], key=lambda b: b['offset']):
            self._walk(b['name'], offset + b['offset'])
        for m in t['methods']:
            if m['offset'] is None or not m['intro']:
                continue
            self.tables[offset].setdefault(m['offset'] // 4, dict(m, owner=name, sname=simple(m['name'])))

    def slots(self, offset=0):
        return self.tables.get(offset, {})

    def has_vtable(self):
        return any(self.tables.values())


def clean(decl):
    return re.sub(r'\s+', ' ', decl.replace('@', '')).strip()


def sig_noconst(m):
    return sig(dict(m, const=False))


def sig(m):
    s = m['ret'] + '(' + ','.join(m['params']) + (',...' if m['varargs'] else '') + ')' + (' const' if m['const'] else '')
    return re.sub(r'\s+', '', s.replace('@', ''))


POINTEE = re.compile(r'^(?:const\s+)?(?:volatile\s+)?::([\w:]+(?:<.*>)?)\s*((?:\*\s*(?:const\s*)?)+|&)\s*(?:@)?$')


def pointee(decl):
    """(type, suffix) for pointer/reference declarators of UDTs, else (None, None)."""
    m = POINTEE.match(decl.strip())
    if not m:
        return None, None
    return m.group(1), re.sub(r'\s|const', '', m.group(2))


def is_opaque(name):
    return name.startswith(OPAQUE_PREFIXES) or name in HEADER_EDITED


class Side:
    def __init__(self, side):
        self.side = side
        self.engine_impl = set(load_json(ROOT / 'evidence/implementers-engine.json', {}))
        self.ours_impl = set(load_json(ROOT / f'evidence/implementers-{side}.json', {}))
        self.ours, self.ref = {}, {}
        self.layouts = {}
        self.discover()
        self.classify()

    def load(self, names):
        names = [n for n in names if n not in self.ours]
        if names:
            self.ours.update(pdbtypes.load_closure(pdbtypes.OURS[self.side], names))
            self.ref.update(pdbtypes.load_closure(pdbtypes.REFERENCE[self.side], names))

    def discover(self):
        roots = list(FACTORY[self.side]) + list(EXPORTS[self.side].values())
        seen, queue = set(), roots
        while queue:
            batch = sorted({t for t in queue if t not in seen})
            queue = []
            if not batch:
                break
            seen.update(batch)
            self.load(batch)
            for name in batch:
                t = self.ours.get(name)
                if not t:
                    continue
                for m in t['methods']:
                    for d in [m['ret']] + m['params']:
                        p, _ = pointee(d)
                        if p and p not in seen and not is_opaque(p):
                            queue.append(p)
        for name in seen:
            if name in self.ours and not is_opaque(name):
                lay = Layout(self.ours, name)
                if lay.has_vtable():
                    self.layouts[name] = (lay, Layout(self.ref, name))

    def layout_same(self, name):
        lo, lr = self.layouts[name]
        if not lr.found or lr.missing or lo.missing:
            return False
        if set(lo.tables) != set(lr.tables):
            return False
        insertions = RETAIL_INSERTIONS.get(name, [])
        for off in lo.tables:
            ours = lo.slots(off)
            ref = lr.slots(off)
            if insertions and off == 0:
                # The retail table has measured extra slots the reference PDB lacks:
                # our declaration must name a method there, and the reference
                # methods move up by the inserted count.
                inserted = {first + i for first, n in insertions for i in range(n)}
                if not inserted <= set(ours):
                    return False
                ref = {s + sum(n for first, n in insertions if s >= first): m for s, m in ref.items()}
                ours = {s: m for s, m in ours.items() if s not in inserted}
            a = [(s, m['sname'], sig(m)) for s, m in sorted(ours.items())]
            b = [(s, m['sname'], sig(m)) for s, m in sorted(ref.items())]
            if a != b:
                return False
        return True

    def layout_prefix(self, name, exported):
        """An engine-implemented type we only call may declare fewer methods than
        the engine: every slot we declare must match the reference exactly and lie
        before any measured retail change. The engine never calls through our
        declaration, so the missing tail cannot be reached."""
        if name in self.ours_impl or name in exported or name not in self.engine_impl:
            return False
        lo, lr = self.layouts[name]
        if not lr.found or lr.missing or lo.missing:
            return False
        if set(lo.tables) != {0} or set(lr.tables) != {0}:
            return False
        ours, ref = lo.slots(0), lr.slots(0)
        if not ours or len(ours) >= len(ref):
            return False
        changed_from = min((first for first, _ in RETAIL_INSERTIONS.get(name, [])), default=None)
        unsafe = RETAIL_UNSAFE_FROM.get(name)
        for slot, m in ours.items():
            r = ref.get(slot)
            if r is None or r['sname'] != m['sname'] or sig(r) != sig(m):
                return False
            if (changed_from is not None and slot >= changed_from) or (unsafe is not None and slot >= unsafe):
                return False
        return True

    def classify(self):
        exported = set(EXPORTS[self.side].values())
        self.forward, self.reverse = set(), set()
        self.prefix_native = {n for n in self.layouts if not self.layout_same(n) and self.layout_prefix(n, exported)}
        adapted = {n for n in self.layouts if not self.layout_same(n) and n not in self.prefix_native}
        changed = True
        while changed:
            changed = False
            for name, (lo, _) in self.layouts.items():
                if name in adapted:
                    continue
                if any(pointee(d)[0] in adapted for tab in lo.tables.values() for m in tab.values()
                       for d in [m['ret']] + m['params']):
                    adapted.add(name)
                    changed = True
        self.adapted = adapted
        for name in adapted:
            eng = name in self.engine_impl or name in FACTORY[self.side]
            ours = name in self.ours_impl or name in exported
            if eng:
                self.forward.add(name)
            if ours:
                self.reverse.add(name)
            if not eng and not ours:
                self.forward.add(name)   # unknown implementer: assume engine
        self.raw = sorted(set(self.layouts) - adapted)

    # ---- matching -------------------------------------------------------
    def forward_methods(self, name):
        lo, lr = self.layouts[name]
        out = []
        for off in sorted(lo.tables):
            ref_tab = lr.slots(off) if lr.subnames.get(off) == lo.subnames.get(off) else {}
            by_name = defaultdict(list)
            for slot, m in sorted(ref_tab.items()):
                by_name[m['sname']].append((slot, m))
            ours_by_name = defaultdict(list)
            for slot, m in sorted(lo.slots(off).items()):
                ours_by_name[m['sname']].append(slot)
            for slot, m in sorted(lo.slots(off).items()):
                rec = dict(m, subobject=off, slot=slot, target=None)
                want = RENAMES.get((name, m['sname']), m['sname'])
                cands = by_name.get(want, [])
                # const on the method does not change the ABI.
                exact = [s for s, c in cands if sig(c) == sig(m)] or \
                    [s for s, c in cands if sig_noconst(c) == sig_noconst(m)]
                if m['sname'].startswith('~') or m['sname'] == '__vecDelDtor':
                    rec['status'] = 'destructor'
                elif exact:
                    k = ours_by_name[m['sname']].index(slot)
                    rec['status'], rec['target'] = 'forward', exact[min(k, len(exact) - 1)]
                elif cands:
                    rec['status'] = 'signature_changed'
                    rec['reference'] = [sig(c) for _, c in cands]
                else:
                    rec['status'] = 'missing'
                if rec['target'] is not None and off == 0:
                    rec['target'] += sum(n for first, n in RETAIL_INSERTIONS.get(name, []) if rec['target'] >= first)
                    unsafe = RETAIL_UNSAFE_FROM.get(name)
                    if unsafe is not None and rec['target'] >= unsafe:
                        rec['status'], rec['target'] = 'retail_changed', None
                out.append(rec)
        return out

    def reverse_methods(self, name):
        lo, lr = self.layouts[name]
        out = []
        ours_tab = lo.slots(0)
        by_name = defaultdict(list)
        for slot, m in sorted(ours_tab.items()):
            by_name[m['sname']].append((slot, m))
        ref_tab = lr.slots(0)
        top = max(ref_tab) + 1 if ref_tab else 0
        ref_by_name = defaultdict(list)
        for slot, m in sorted(ref_tab.items()):
            ref_by_name[m['sname']].append(slot)
        inv = {v: k[1] for k, v in RENAMES.items() if k[0] == name}
        for slot in range(top):
            m = ref_tab.get(slot)
            if m is None:
                out.append({'slot': slot, 'status': 'gap'})
                continue
            rec = dict(m, slot=slot, target=None)
            cands = by_name.get(inv.get(m['sname'], m['sname']), [])
            exact = [(s, c) for s, c in cands if sig(c) == sig(m)] or \
                [(s, c) for s, c in cands if sig_noconst(c) == sig_noconst(m)]
            if m['sname'].startswith('~') or m['sname'] == '__vecDelDtor':
                rec['status'] = 'destructor'
            elif exact:
                k = ref_by_name[m['sname']].index(slot)
                s, c = exact[min(k, len(exact) - 1)]
                rec['status'], rec['target'], rec['ours'] = 'forward', s, c
            elif cands:
                rec['status'] = 'signature_changed'
                rec['ours_sigs'] = [sig(c) for _, c in cands]
            else:
                rec['status'] = 'missing'
            out.append(rec)
        return out


# ---- emission --------------------------------------------------------------

def load_manual():
    path = ROOT / 'tools/adapter_manual.py'
    scope = {}
    if path.is_file():
        exec(compile(path.read_text(encoding='utf-8'), str(path), 'exec'), scope)
    return scope.get('FORWARD', {}), scope.get('REVERSE', {}), scope.get('INCLUDES', {}), \
        scope.get('EXTRA', {}), scope.get('SKIP_REVERSE', set()), scope.get('SKIP_FORWARD', set())


FACTORY_DECL = 'void *(*)(const char *, int *)'


def params_of(m, conv=None, adapted=()):
    """Return (declaration list, argument list) for a method record."""
    decls, args = [], []
    for i, d in enumerate(m['params']):
        n = f'a{i}'
        decls.append(d.replace('@', n) if '@' in d else f'{d} {n}')
        t, suffix = pointee(d)
        if conv == 'NativeToEngine' and clean(d) == FACTORY_DECL:
            # Factories passed into engine objects must be the engine's own.
            args.append(f'NativeEngineFactory( {n} )')
        elif conv and t in adapted and suffix in ('*', '&'):
            args.append(f'{conv}( {n} )')
        else:
            args.append(n)
    return decls, args


def call_types(m):
    ts = [clean(d) for d in m['params']]
    if m['varargs']:
        ts.append('...')
    return '( ' + ', '.join(ts) + ' )' if ts else '()'


def ret_conv(m, conv, adapted):
    t, suffix = pointee(m['ret'])
    return conv if t in adapted and suffix in ('*', '&') else ''


def needs_manual(m, adapted):
    for d in [m['ret']] + m['params']:
        t, suffix = pointee(d)
        if t in adapted and suffix not in ('*', '&'):
            return f'{t} passed as {suffix}'
    for d in [m['ret']] + m['params']:
        if 'unnamed' in d or '<?>' in d:
            return 'unnamed type'
    return None


def emit_body(m, obj, slot, conv_in, conv_out, adapted, qualified):
    decls, args = params_of(m, conv_in, adapted)
    ret = clean(m['ret'])
    rc = ret_conv(m, conv_out, adapted)
    # The typedef keeps template commas and function-pointer syntax out of the macro.
    mfp = f'NATIVE_VCALL( {obj}, {slot}, NativeRet_t, {call_types(m)} )'
    lines = [f'typedef NativeId< {ret} >::type NativeRet_t;']
    if m['varargs']:
        if not m['params'] or clean(m['params'][-1]) not in ('const char *', 'char *'):
            return None
        fmt = f'a{len(m["params"]) - 1}'
        lines.append('char szNativeBuf[4096];')
        lines.append('va_list vaNative;')
        lines.append(f'va_start( vaNative, {fmt} );')
        lines.append('_vsnprintf_s( szNativeBuf, sizeof( szNativeBuf ), _TRUNCATE, ' + fmt + ', vaNative );')
        lines.append('va_end( vaNative );')
        args = args[:-1] + ['"%s"', 'szNativeBuf']
    call = f'{mfp}( {", ".join(args)} )' if args else f'{mfp}()'
    if ret == 'void':
        lines.append(call + ';')
    elif rc:
        lines.append(f'return {rc}( {call} );')
    else:
        lines.append(f'return {call};')
    return lines


def method_head(m, name_override=None):
    decls, _ = params_of(m)
    if m['varargs']:
        decls.append('...')
    const = ' const' if m['const'] else ''
    ret = clean(m['ret'])
    if '(' in ret or ',' in ret:
        ret = f'NativeId< {ret} >::type'
    return f'virtual {ret} {name_override or m["sname"]}( {", ".join(decls)} ){const}'


def abi_only(m):
    """Copy of a Portal 2 method record whose pointer/reference types are void *
    (always ABI-identical), for stubs of methods our headers cannot name."""
    def sub(d):
        t, suffix = pointee(d)
        return ('void *@' if '@' in d else 'void *') if t else d
    return dict(m, ret=sub(m['ret']), params=[sub(d) for d in m['params']])


def unsupported(label, m):
    return [f'NativeUnsupported( "{label}" );', f'return NativeDefault< {clean(m["ret"])} >();']


def find_headers(side, names):
    """Map type names to an #include path through the project's include roots."""
    roots = [SRC / 'public', SRC / 'common', SRC / 'game/shared', SRC / f'game/{side}',
             SRC / f'game/{side}/portal2', SRC / f'game/{side}/portal2/gameui']
    want = {simple(n): n for n in names}
    found = {}
    pat = re.compile(r'^\s*(?:class|struct|abstract_class)\s+(?:\w+\s+)?(' + '|'.join(map(re.escape, want)) + r')\s*(?::[^;{]*)?\{',
                     re.M)
    for root in roots:
        for h in sorted(root.rglob('*.h')):
            rel = h.relative_to(root).as_posix()
            if '/x360' in rel or 'ps3' in rel.lower():
                continue
            try:
                text = h.read_text(encoding='latin1')
            except OSError:
                continue
            for m in pat.finditer(text):
                found.setdefault(want[m.group(1)], rel)
        if len(found) == len(want):
            break
    return found


def expand_manual(text, name, ref_layout, reverse):
    """Manual bodies may use $SLOT(Method) / $SLOT(Method,k) for the k-th Portal 2
    overload's primary-vtable slot (retail-adjusted), and $OURS for our object."""
    insertions = RETAIL_INSERTIONS.get(name, [])
    slots = sorted(ref_layout.slots(0).items())

    def slot(mo):
        method, k = mo.group(1), int(mo.group(2) or 0)
        found = [s for s, m in slots if m['sname'] == method]
        if len(found) <= k:
            raise SystemExit(f'adapter_manual: {name} has no Portal 2 slot for {method}#{k}')
        s = found[k]
        return str(s + sum(n for first, n in insertions if s >= first))
    text = re.sub(r'\$SLOT\((\w+)(?:\s*,\s*(\d+))?\)', slot, text)
    text = text.replace('$OURS', f'static_cast< ::{name} * >( m_pOurs )')
    return text.strip('\n').split('\n')


def generate(side, write=True):
    s = Side(side)
    fwd_manual, rev_manual, includes, extra, skip_rev, skip_fwd = load_manual()
    adapted = s.adapted
    headers = find_headers(side, adapted)
    report = defaultdict(list)
    types = sorted(adapted)
    ids = {n: i + 1 for i, n in enumerate(types)}
    out = []
    w = out.append
    w('// GENERATED by tools/gen_adapters.py - do not edit. Manual bodies: tools/adapter_manual.py')
    w('#include "cbase.h"')
    incs = includes.get(side, []) + includes.get('common', [])
    for n in sorted(adapted):
        h = headers.get(n)
        if h is None:
            report[n].append('no defining header found; add one to INCLUDES in adapter_manual.py')
        elif h not in incs:
            incs.append(h)
    for inc in incs:
        w(f'#include "{inc}"')
    w('#include <stdarg.h>')
    w('#include <stdio.h>')
    w('#include <type_traits>')
    w('#include "portal2_native/native_abi.h"')
    w('')
    w('#ifdef PORTAL2_NATIVE')
    w('#pragma warning( disable : 4100 4189 4505 4702 4996 )')
    # windows.h A/W macros (CopyFile, LoadCursorFromFile, ...) would rename overrides.
    names = sorted({m['sname'] for n in adapted for lo in [s.layouts[n][0]] for tab in lo.tables.values() for m in tab.values()}
                   | {m['sname'] for n in adapted for lr in [s.layouts[n][1]] for tab in lr.tables.values() for m in tab.values()})
    for nm in names:
        if re.fullmatch(r'[A-Za-z_]\w*', nm):
            w(f'#ifdef {nm}\n#undef {nm}\n#endif')
    w('')
    w('template < class R > inline R NativeDefault()')
    w('{ typedef typename std::remove_reference< R >::type T; static char s_Buf[ sizeof( T ) + 16 ]; return *( T * )s_Buf; }')
    w('template <> inline void NativeDefault< void >() {}')
    w('')
    for n in types:
        w(f'#define NATIVE_TYPE_{ident(n)} {ids[n]}')
        w(f'template <> struct NativeTraits< ::{n} > {{ enum {{ Type = {ids[n]} }}; static const NativeMakeAdapterFn MakeForward; static const NativeMakeAdapterFn MakeReverse; }};')
    w('')
    if 'ITexture' in adapted:
        w('::ITexture *NativeTextureToEngine( ::ITexture *pTexture ) { return NativeToEngine( pTexture ); }')
        w('')
    if 'IMatRenderContext' in adapted:
        w('// The render context Portal 2 rendering calls take explicitly.')
        w('static ::IMatRenderContext *NativeRenderContext()')
        w('{')
        w('\tCMatRenderContextPtr pRenderContext( g_pMaterialSystem );')
        w('\treturn NativeToEngine( ( ::IMatRenderContext * )pRenderContext );')
        w('}')
        w('')
    for n in types:
        lo, lr = s.layouts[n]
        cls = f'CNativeFwd_{ident(n)}'
        if n in s.forward and n not in skip_fwd:
            w(f'// ---- {n}: forward adapter (engine implementation) ----')
            w(f'class {cls} : public ::{n}')
            w('{')
            w('public:')
            w('\tvoid *m_pNative;')
            w(f'\texplicit {cls}( void *p ) : m_pNative( p ) {{}}')
            w(f'\tstatic void *Make( void *p ) {{ return static_cast< ::{n} * >( new {cls}( p ) ); }}')
            if not lr.found:
                report[n].append('no Portal 2 reference layout; every call reports NativeUnsupported')
            seen_heads = set()
            for m in s.forward_methods(n):
                if m['status'] == 'destructor':
                    continue
                head = method_head(m)
                if head in seen_heads:
                    continue
                seen_heads.add(head)
                key = f'{n}::{m["sname"]}'
                manual = fwd_manual.get(f'{key}{call_types(m)}', fwd_manual.get(key))
                body = None
                if manual is not None:
                    body = expand_manual(manual, n, lr, False)
                elif m['status'] == 'forward':
                    why = needs_manual(m, adapted)
                    if why:
                        report[n].append(f'{m["sname"]}: {why}; unsupported until a manual body is added')
                    else:
                        obj = 'm_pNative' if m['subobject'] == 0 else f'NativeSub( m_pNative, {m["subobject"]} )'
                        body = emit_body(m, obj, m['target'], 'NativeToEngine', 'NativeFromEngine', adapted, n)
                        if body is None:
                            report[n].append(f'{m["sname"]}: varargs without trailing format string')
                else:
                    detail = m.get('reference', '')
                    report[n].append(f'{m["sname"]}{call_types(m)} [{m["status"]}] {detail}')
                if body is None:
                    body = unsupported(key, m)
                w(f'\t{head}')
                w('\t{')
                w(f'\t\tNATIVE_TRACE( "{key}" );')
                for line in body:
                    w(f'\t\t{line}')
                w('\t}')
            for line in extra.get(f'{n}:forward', []):
                w(f'\t{line}')
            w('};')
            w(f'const NativeMakeAdapterFn NativeTraits< ::{n} >::MakeForward = &{cls}::Make;')
        else:
            w(f'const NativeMakeAdapterFn NativeTraits< ::{n} >::MakeForward = NULL;')
        if n in s.reverse and n not in skip_rev:
            rcls = f'CNativeRev_{ident(n)}'
            if len(lr.tables) > 1:
                report[n].append('reverse adapter for a multiple-inheritance type: only the primary vtable is presented')
            w(f'// ---- {n}: reverse adapter (our implementation, Portal 2 vtable) ----')
            w(f'class {rcls}')
            w('{')
            w('public:')
            if not lr.found:
                report[n].append('no Portal 2 reference layout for reverse adapter; passes our object through')
            for m in s.reverse_methods(n) if lr.found else []:
                slot = m['slot']
                if m['status'] == 'gap':
                    w(f'\tvirtual void s{slot}_gap() {{ NativeUnsupported( "{n} slot {slot}" ); }}')
                    continue
                if m['status'] == 'destructor':
                    w(f'\tvirtual void *s{slot}_dtor( unsigned int ) {{ return this; }}')
                    continue
                key = f'{n}::{m["sname"]}'
                src = m['ours'] if m['status'] == 'forward' else abi_only(m)
                head = method_head(src, f's{slot}_{m["sname"]}')
                manual = rev_manual.get(f'{key}{call_types(m)}', rev_manual.get(key))
                body = None
                if manual is not None:
                    body = expand_manual(manual, n, lr, True)
                elif m['status'] == 'forward':
                    why = needs_manual(src, adapted)
                    if why:
                        report[n].append(f'reverse {m["sname"]}: {why}')
                    else:
                        tslot = m['target']
                        body = emit_body(src, 'm_pOurs', tslot, 'NativeFromEngine', 'NativeToEngine', adapted, n)
                else:
                    report[n].append(f'reverse {m["sname"]}{call_types(m)} [{m["status"]}] {m.get("ours_sigs", "")}')
                if body is None:
                    body = unsupported(f'{key} (engine call)', src)
                w(f'\t{head}')
                w('\t{')
                w(f'\t\tNATIVE_TRACE( "{key} (engine call)" );')
                for line in body:
                    w(f'\t\t{line}')
                w('\t}')
            for line in extra.get(f'{n}:reverse', []):
                w(f'\t{line}')
            w('\tvoid *m_pOurs;')
            w(f'\texplicit {rcls}( void *p ) : m_pOurs( p ) {{}}')
            w(f'\tstatic void *Make( void *p ) {{ return new {rcls}( p ); }}')
            w('};')
            if lr.found:
                w(f'const NativeMakeAdapterFn NativeTraits< ::{n} >::MakeReverse = &{rcls}::Make;')
            else:
                w(f'const NativeMakeAdapterFn NativeTraits< ::{n} >::MakeReverse = NULL;')
        else:
            w(f'const NativeMakeAdapterFn NativeTraits< ::{n} >::MakeReverse = NULL;')
        w('')
    emit_factory(s, w)
    w('#endif // PORTAL2_NATIVE')
    if write:
        OUT_DIR.mkdir(parents=True, exist_ok=True)
        (OUT_DIR / f'native_adapters_{side}.cpp').write_text('\n'.join(out) + '\n', encoding='utf-8')
        write_report(s, report, side)
    return s, report


def emit_factory(s, w):
    side = s.side
    w('// ---- factory wrapping ----')
    w('struct NativeFactoryEntry_t { const char *pOurs; const char *pEngine; void *( *fnWrap )( void * ); };')
    w('static const NativeFactoryEntry_t s_NativeFactory[] = {')
    for t, (v_ours, v_eng) in sorted(FACTORY[side].items(), key=lambda x: x[1][0]):
        if t in s.adapted:
            w(f'\t{{ "{v_ours}", "{v_eng}", []( void *p ) -> void * {{ return NativeFromEngine( ( ::{t} * )p ); }} }},')
        else:
            w(f'\t{{ "{v_ours}", "{v_eng}", NULL }},')
    w('};')
    w('static NativeCreateInterfaceFn s_fnNativeEngineFactory;')
    w('static void *NativeFactory( const char *pName, int *pReturnCode )')
    w('{')
    w('\tfor ( const NativeFactoryEntry_t &e : s_NativeFactory )')
    w('\t{')
    w('\t\tif ( V_strcmp( pName, e.pOurs ) )')
    w('\t\t\tcontinue;')
    w('\t\tvoid *p = s_fnNativeEngineFactory( e.pEngine, pReturnCode );')
    w('\t\treturn ( p && e.fnWrap ) ? e.fnWrap( p ) : p;')
    w('\t}')
    w('\treturn s_fnNativeEngineFactory( pName, pReturnCode );')
    w('}')
    w('NativeCreateInterfaceFn NativeEngineFactory( NativeCreateInterfaceFn fn )')
    w('{')
    w('\treturn ( fn == &NativeFactory && s_fnNativeEngineFactory ) ? s_fnNativeEngineFactory : fn;')
    w('}')
    w('NativeCreateInterfaceFn NativeWrapFactory( NativeCreateInterfaceFn fnEngine )')
    w('{')
    w('\tif ( fnEngine == &NativeFactory || !fnEngine )')
    w('\t\treturn fnEngine;')
    w('\t// One engine factory per module: every caller passes the same appsystem factory.')
    w('\ts_fnNativeEngineFactory = fnEngine;')
    w('\treturn &NativeFactory;')
    w('}')
    w('')
    # IMaterialVar's inline accessors (GetType, Get*ValueFast) read data members,
    # which on a forward adapter are not the engine's: point them at the target.
    w('const ::IMaterialVar *NativeMaterialVarData( const ::IMaterialVar *pVar )')
    w('{')
    if 'IMaterialVar' in s.adapted:
        w('\tvoid *pNative = NativeAdapterTarget( NATIVE_TYPE_IMaterialVar, false, pVar );')
        w('\treturn pNative ? ( const ::IMaterialVar * )pNative : pVar;')
    else:
        w('\treturn pVar;')
    w('}')
    w('')
    w('// ---- exported interfaces ----')
    w('struct NativeExportEntry_t { const char *pName; void *( *fnWrap )( void * ); InstantiateInterfaceFn fnOriginal; };')
    w('static NativeExportEntry_t s_NativeExports[] = {')
    for v, t in sorted(EXPORTS[side].items()):
        if t in s.adapted and t in s.reverse:
            w(f'\t{{ "{v}", []( void *p ) -> void * {{ return NativeToEngine( ( ::{t} * )p ); }}, NULL }},')
    w('\t{ NULL, NULL, NULL }')
    w('};')
    n = sum(1 for v, t in EXPORTS[side].items() if t in s.adapted and t in s.reverse)
    for i in range(max(n, 1)):
        w(f'static void *NativeExport{i}() {{ NativeExportEntry_t &e = s_NativeExports[ {i} ]; return e.fnWrap( e.fnOriginal() ); }}')
    w('extern InterfaceReg *s_pInterfaceRegs;\t// tier1 interface.cpp')
    w('static InstantiateInterfaceFn s_NativeExportThunks[] = { ' +
      ', '.join(f'&NativeExport{i}' for i in range(max(n, 1))) + ' };')
    w('void NativeInstallExportAdapters()')
    w('{')
    w('\tfor ( InterfaceReg *pReg = s_pInterfaceRegs; pReg; pReg = pReg->m_pNext )')
    w('\t{')
    w('\t\tfor ( int i = 0; s_NativeExports[ i ].pName; ++i )')
    w('\t\t{')
    w('\t\t\tNativeExportEntry_t &e = s_NativeExports[ i ];')
    w('\t\t\tif ( e.fnOriginal || V_strcmp( pReg->m_pName, e.pName ) )')
    w('\t\t\t\tcontinue;')
    w('\t\t\te.fnOriginal = pReg->m_CreateFn;')
    w('\t\t\tpReg->m_CreateFn = s_NativeExportThunks[ i ];')
    w('\t\t}')
    w('\t}')
    w('}')
    w('')


def write_report(s, report, side):
    lines = [f'# Adapter report ({side})', '',
             'Generated by `tools/gen_adapters.py`. Items listed here report `NativeUnsupported` at',
             'runtime (or need a manual body in `tools/adapter_manual.py`).', '',
             f'- adapted types: {len(s.adapted)} (forward {len(s.forward)}, reverse {len(s.reverse)})',
             f'- layout-identical, passed raw: {", ".join(s.raw)}', '']
    for n in sorted(report):
        lines.append(f'## {n}')
        lines += [f'- {x}' for x in report[n]]
        lines.append('')
    (ROOT / f'evidence/adapters-{side}.md').write_text('\n'.join(lines), encoding='utf-8')


def analyze(side):
    s, report = generate(side, write=False)
    print(f'adapted {len(s.adapted)}: forward {len(s.forward)}, reverse {len(s.reverse)}; raw {len(s.raw)}')
    if s.prefix_native:
        print('native prefix (engine table longer, unreached tail):', ', '.join(sorted(s.prefix_native)))
    for n in sorted(s.adapted):
        tag = ('F' if n in s.forward else '-') + ('R' if n in s.reverse else '-')
        print(f'  {tag} {n:34s} manual items: {len(report.get(n, []))}')
    print('raw:', ', '.join(s.raw))
    print('total manual items:', sum(len(v) for v in report.values()))


COMPILER_PDB = {side: ROOT / f'build/cmake/windows-x86/{side}.dir/RelWithDebInfo/vc143.pdb' for side in ('client', 'server')}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', choices=['analyze', 'generate'])
    ap.add_argument('side', choices=['client', 'server'])
    ap.add_argument('--ours-pdb', type=Path, help='PDB with our layouts (default: the CMake compiler PDB, else the staged mod PDB)')
    a = ap.parse_args()
    if a.ours_pdb:
        if not a.ours_pdb.is_file():
            ap.error('PDB does not exist: ' + str(a.ours_pdb))
        pdbtypes.OURS[a.side] = a.ours_pdb.resolve()
    elif COMPILER_PDB[a.side].is_file():
        # The linked DLL PDB keeps one record per type name. For types the legacy
        # static archives also define (compiled with Alien Swarm headers), that
        # record can be the archive's, not ours. The compiler PDB holds only the
        # types of our own translation units.
        pdbtypes.OURS[a.side] = COMPILER_PDB[a.side]
    print(f'our layouts: {pdbtypes.OURS[a.side]}')
    if a.cmd == 'analyze':
        analyze(a.side)
    else:
        s, report = generate(a.side)
        print(f'wrote native_adapters_{a.side}.cpp: {len(s.adapted)} adapted types, '
              f'{sum(len(v) for v in report.values())} manual items (evidence/adapters-{a.side}.md)')


if __name__ == '__main__':
    main()
