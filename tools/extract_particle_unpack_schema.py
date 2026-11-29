"""Recover a captured native DMX unpack initializer without executing the DLL.

Accepts straight-line mov/xor/or table initialization with the usual initial
once-only guard. Fails on unsupported instructions rather than guessing values.
The reference DLL must match the captured evidence SHA-256.
"""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path
import pefile


def extract(dll, evidence, class_name):
    captured = json.loads(evidence.read_text())
    if hashlib.sha256(dll.read_bytes()).hexdigest() != captured['dll_sha256']:
        raise ValueError('Reference DLL does not match evidence')
    pe = pefile.PE(str(dll))
    symbol = next(item for item in captured['symbols']
                  if item['name'] == f'DmxElementUnpackInit<{class_name}>')
    memory, registers = {}, {}
    # Captured disassembly uses the symbol loader's synthetic base.
    image_base = 0x10000000

    def value(text):
        if text in registers:
            return registers[text]
        if text.startswith('0x') or text.lstrip('-').isdigit():
            return int(text, 0) & 0xffffffff
        raise ValueError(f'Unsupported source: {text}')

    for line in symbol['instructions']:
        operation = line.split(': ', 1)[1]
        mnemonic = operation.split(' ', 1)[0]
        if mnemonic in ('push', 'pop', 'test', 'jne', 'ret'):
            continue
        destination, source = operation.split(' ', 1)[1].split(', ')
        if mnemonic == 'mov':
            result = value(source)
        elif mnemonic == 'xor' and destination == source:
            result = 0
        elif mnemonic == 'or':
            if destination.startswith('dword ptr'):
                continue  # initialization guard; not a table value
            result = registers.get(destination, 0) | value(source)
        else:
            raise ValueError(f'Unsupported operation: {operation}')
        match = re.fullmatch(r'dword ptr \[(0x[0-9a-f]+)\]', destination)
        if match:
            memory[int(match[1], 16)] = result
        elif destination in ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi'):
            registers[destination] = result
        else:
            raise ValueError(f'Unsupported destination: {destination}')

    def word(address):
        if address in memory:
            return memory[address]
        return struct.unpack('<I', pe.get_data(address-image_base, 4))[0]

    def string(address):
        return pe.get_string_at_rva(address-image_base).decode() if address else None

    base, rows = registers['eax'], []
    for index in range(256):
        address = base+44*index
        name, default, kind, offset, size = [word(address+4*i) for i in range(5)]
        if not name:
            break
        rows.append(dict(name=string(name), default=string(default), type=kind,
                         offset=offset, size=size))
    else:
        raise ValueError('No unpack table terminator')
    return dict(dll_sha256=captured['dll_sha256'], initializer_rva=hex(symbol['rva']),
                table_va=hex(base), row_stride=44, fields=rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dll', required=True, type=Path)
    parser.add_argument('--evidence', required=True, type=Path)
    parser.add_argument('--class-name', required=True)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    result = extract(args.dll, args.evidence, args.class_name)
    args.output.write_text(json.dumps(result, indent=2)+'\n')
    print(f"Extracted {len(result['fields'])} fields for {args.class_name}")
