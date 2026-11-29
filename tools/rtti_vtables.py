"""Extract MSVC x86 RTTI vtables from a PE and compare two builds slot by slot.

Usage:
  python rtti_vtables.py dump DLL [--json OUT]
  python rtti_vtables.py diff REFERENCE_DLL TARGET_DLL [--json OUT] [--filter REGEX]

Every vtable is located through its CompleteObjectLocator, so class names come
from the binary itself. Slots are compared with a normalized instruction
fingerprint (mnemonics and register operands; addresses and immediates masked),
which tolerates relinking but flags reordered or inserted virtual methods.
Read-only: binaries are never loaded or executed.
"""
import argparse
import json
import re
import struct
import sys

from pathlib import Path

import capstone
import pefile


class Image:
    def __init__(self, path):
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.data = self.pe.get_memory_mapped_image()
        self.code = [(self.base + s.VirtualAddress, self.base + s.VirtualAddress + s.Misc_VirtualSize)
                     for s in self.pe.sections if s.Characteristics & 0x20000000]
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def u32(self, va):
        off = va - self.base
        if off < 0 or off + 4 > len(self.data):
            return None
        return struct.unpack_from('<I', self.data, off)[0]

    def is_code(self, va):
        return any(lo <= va < hi for lo, hi in self.code)

    def fingerprint(self, va, count=24):
        off = va - self.base
        out = []
        # Follow a leading jmp thunk (incremental-link style) once.
        for _ in range(2):
            insn = next(self.md.disasm(self.data[off:off + 16], va), None)
            if insn and insn.mnemonic == 'jmp' and insn.op_str.startswith('0x'):
                target = int(insn.op_str, 16)
                if self.is_code(target):
                    va, off = target, target - self.base
                    continue
            break
        for insn in self.md.disasm(self.data[off:off + 160], va):
            ops = re.sub(r'0x[0-9a-f]+', 'N', insn.op_str)
            out.append(insn.mnemonic + ' ' + ops)
            if len(out) >= count or insn.mnemonic in ('ret', 'int3'):
                break
        return '|'.join(out)

    def vtables(self):
        data, base = self.data, self.base
        # Type descriptors: [pVFTable][spare][".?AV...@@\0"]
        tds = {}
        for m in re.finditer(rb'\.\?A[VU][^\x00]{1,400}?@@\x00', data):
            tds[base + m.start() - 8] = m.group()[:-1].decode('latin1')
        # Complete object locators: sig(0) offset cdOffset pTD pCHD
        cols = {}
        for off in range(0, len(data) - 20, 4):
            sig, voff, cd, ptd = struct.unpack_from('<IIII', data, off)
            if sig == 0 and ptd in tds and voff < 0x10000:
                cols[base + off] = (tds[ptd], voff)
        result = {}
        for off in range(0, len(data) - 8, 4):
            col = struct.unpack_from('<I', data, off)[0]
            if col not in cols:
                continue
            start = base + off + 4
            slots = []
            va = start
            while True:
                p = self.u32(va)
                if p is None or not self.is_code(p):
                    break
                slots.append(p)
                va += 4
                if self.u32(va) in cols:
                    break
            if not slots:
                continue
            name, voff = cols[col]
            key = f'{demangle(name)}+{voff:#x}' if voff else demangle(name)
            result.setdefault(key, {'va': start, 'slots': slots})
        return result

    def hierarchies(self):
        """{class: [base class names]} from each primary CompleteObjectLocator's
        ClassHierarchyDescriptor (signature, attributes, count, pBaseClassArray)."""
        data, base = self.data, self.base
        tds = {}
        for m in re.finditer(rb'\.\?A[VU][^\x00]{1,400}?@@\x00', data):
            tds[base + m.start() - 8] = m.group()[:-1].decode('latin1')
        out = {}
        for off in range(0, len(data) - 20, 4):
            sig, voff, cd, ptd, pchd = struct.unpack_from('<IIIII', data, off)
            if sig or ptd not in tds or voff:
                continue
            n, arr = self.u32(pchd + 8), self.u32(pchd + 12)
            if n is None or arr is None or n > 512:
                continue
            names = []
            for i in range(1, n):
                bcd = self.u32(arr + 4 * i)
                td = self.u32(bcd) if bcd else None
                if td in tds:
                    names.append(demangle(tds[td]))
            out.setdefault(demangle(tds[ptd]), sorted(set(names)))
        return out


def demangle(td):
    # .?AVCEngineClient@@ -> CEngineClient ; nested scopes A@B@@ -> B::A
    body = td[4:-2]
    parts = [p for p in body.split('@') if p]
    return '::'.join(reversed(parts)) if parts else td


def dump(path):
    img = Image(path)
    out = {}
    for name, vt in sorted(img.vtables().items()):
        out[name] = {'va': hex(vt['va']), 'count': len(vt['slots']),
                     'slots': [{'va': hex(s), 'fp': img.fingerprint(s)} for s in vt['slots']]}
    return out


def diff(ref_path, tgt_path, flt=None):
    ref, tgt = dump(ref_path), dump(tgt_path)
    rx = re.compile(flt) if flt else None
    report = {'reference': ref_path, 'target': tgt_path, 'classes': {}}
    for name in sorted(set(ref) | set(tgt)):
        if rx and not rx.search(name):
            continue
        a, b = ref.get(name), tgt.get(name)
        if not a or not b:
            report['classes'][name] = {'status': 'only_reference' if a else 'only_target'}
            continue
        mism = [i for i in range(min(a['count'], b['count']))
                if a['slots'][i]['fp'] != b['slots'][i]['fp']]
        status = 'same' if a['count'] == b['count'] and not mism else (
            'count_differs' if a['count'] != b['count'] else 'bodies_differ')
        report['classes'][name] = {'status': status, 'reference_count': a['count'],
                                   'target_count': b['count'], 'differing_slots': mism,
                                   'reference_va': a['va'], 'target_va': b['va']}
    return report


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='cmd', required=True)
    d = sub.add_parser('dump'); d.add_argument('dll'); d.add_argument('--json')
    c = sub.add_parser('diff'); c.add_argument('reference'); c.add_argument('target')
    c.add_argument('--json'); c.add_argument('--filter')
    h = sub.add_parser('bases', help='implemented-interface map: {base: [classes]} over several DLLs')
    h.add_argument('dlls', nargs='+'); h.add_argument('--json', required=True)
    args = p.parse_args()
    if args.cmd == 'bases':
        impl = {}
        for dll in args.dlls:
            for cls, bases in Image(dll).hierarchies().items():
                for b in bases:
                    impl.setdefault(b, []).append(f'{Path(dll).name}:{cls}')
        Path(args.json).write_text(json.dumps(impl, indent=1, sort_keys=True), encoding='utf-8')
        print(len(impl), 'base types')
        return
    if args.cmd == 'dump':
        res = dump(args.dll)
        for n, v in res.items():
            print(f"{v['count']:4d} {v['va']} {n}")
    else:
        res = diff(args.reference, args.target, args.filter)
        counts = {}
        for n, v in res['classes'].items():
            counts[v['status']] = counts.get(v['status'], 0) + 1
            if v['status'] in ('count_differs', 'bodies_differ'):
                print(f"{v['status']:14s} {v.get('reference_count')}->{v.get('target_count')} "
                      f"slots{v['differing_slots'][:12]} {n}")
        print('summary', counts)
    if args.json:
        with open(args.json, 'w', encoding='utf-8') as f:
            json.dump(res, f, indent=1)


if __name__ == '__main__':
    main()
