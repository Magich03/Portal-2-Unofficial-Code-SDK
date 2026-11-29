"""Read-only PE evidence collection. Uses only Python's standard library."""
import argparse
import hashlib
import json
import re
import struct
import uuid
from pathlib import Path


def inspect(path):
    path = Path(path)
    data = path.read_bytes()
    u16 = lambda off: struct.unpack_from('<H', data, off)[0]
    u32 = lambda off: struct.unpack_from('<I', data, off)[0]
    pe = u32(0x3c)
    if data[:2] != b'MZ' or data[pe:pe+4] != b'PE\0\0':
        raise ValueError(f'Not a PE: {path}')
    machine, count = u16(pe+4), u16(pe+6)
    opt = pe+24
    plus = u16(opt) == 0x20b
    imagebase = struct.unpack_from('<Q' if plus else '<I', data, opt+(24 if plus else 28))[0]
    sec = opt+u16(pe+20)
    sections = []
    for i in range(count):
        pos = sec+i*40
        sections.append((data[pos:pos+8].rstrip(b'\0').decode('ascii'), u32(pos+12), u32(pos+8), u32(pos+20), u32(pos+16)))
    def offset(rva):
        if rva < u32(opt+60):
            return rva
        for _, va, vs, raw, size in sections:
            if va <= rva < va+max(vs, size):
                return raw+rva-va
        raise ValueError(f'Unmapped RVA {rva:x}')
    def string(pos):
        return data[pos:data.index(b'\0', pos)].decode('utf-8', errors='replace')
    dirs = opt+(112 if plus else 96)
    imports = []
    imported_symbols = []
    irva = u32(dirs+8)
    if irva:
        pos = offset(irva)
        while any(data[pos:pos+20]):
            library=string(offset(u32(pos+12)))
            imports.append(library)
            thunk=offset(u32(pos) or u32(pos+16))
            symbols=[]
            width=8 if plus else 4
            while True:
                value=struct.unpack_from('<Q' if plus else '<I',data,thunk)[0]
                if not value: break
                symbols.append({'ordinal':value&0xffff} if value & (1<<(width*8-1)) else {'name':string(offset(value)+2)})
                thunk+=width
            imported_symbols.append({'library':library,'symbols':symbols})
            pos += 20
    exports = []
    erva = u32(dirs)
    if erva:
        pos = offset(erva)
        names = offset(u32(pos+32))
        for i in range(u32(pos+24)):
            exports.append(string(offset(u32(names+4*i))))
    pdbs = []
    drva, dsize = u32(dirs+48), u32(dirs+52)
    if drva:
        for pos in range(offset(drva), offset(drva)+dsize, 28):
            raw = u32(pos+24)
            if u32(pos+12) == 2 and data[raw:raw+4] == b'RSDS':
                pdbs.append(dict(guid=str(uuid.UUID(bytes_le=data[raw+4:raw+20])), age=u32(raw+20), path=string(raw+24)))
    pattern = rb'(?:VEngine[A-Za-z_]*|VClient[A-Za-z_]*|ServerGame[A-Za-z_]*|VFileSystem|VMaterialSystem|VPhysics[A-Za-z_]*|VModelInfo[A-Za-z_]*|VEngineCvar|VGUI_[A-Za-z_]*|VInput[A-Za-z_]*|MATCH[A-Za-z_]*|Match[A-Za-z_]*|VSound[A-Za-z_]*|GAMEEVENTSMANAGER|EngineTrace[A-Za-z_]*|VDebugOverlay|VStaticPropMgr|VStudioRender)[0-9]{3}\x00'
    interfaces = [dict(name=m.group()[:-1].decode(), file_offset=hex(m.start())) for m in re.finditer(pattern, data)]
    return dict(path=str(path.resolve()), sha256=hashlib.sha256(data).hexdigest(), bytes=len(data), machine=hex(machine), bits=64 if plus else 32, image_base=hex(imagebase), timestamp=u32(pe+8), imports=imports, imported_symbols=imported_symbols, exports=exports, pdb_references=pdbs, interface_strings=interfaces, caveat='Strings are candidates, not proof that an interface is exported or its virtual method layout matches.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('paths', nargs='+')
    parser.add_argument('--out', required=True)
    args = parser.parse_args()
    result = [inspect(p) for p in args.paths]
    Path(args.out).parent.mkdir(parents=True, exist_ok=True)
    Path(args.out).write_text(json.dumps(result, indent=2), encoding='utf-8')
    for r in result:
        print(r['path'], r['bits'], 'bit', len(r['interface_strings']), 'interface strings')
