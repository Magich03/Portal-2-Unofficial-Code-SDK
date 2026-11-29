"""Compare native particle registration calls with maintained source factories.

This is a coverage inventory, not proof of behavioral or game-link parity.
Requires the development client DLL and its adjacent PDB, pefile and capstone.
"""
import argparse
import ctypes
import hashlib
import json
import re
import struct
from pathlib import Path

import capstone
import pefile
from symbolize import BASE, SYMBOL_INFO, dbghelp, wt

ROOT = Path(__file__).resolve().parents[1]
GROUPS = [
    ("operators", "AddBuiltInParticleOperators", 1),
    ("initializers", "AddBuiltInParticleInitializers", 2),
    ("emitters", "AddBuiltInParticleEmitters", 3),
    ("forces", "AddBuiltInParticleForceGenerators", 5),
    ("constraints", "AddBuiltInParticleConstraints", 6),
    ("renderers", "AddBuiltInParticleRenderers", 0),
]
CATEGORIES = {"FUNCTION_RENDERER": 0, "FUNCTION_OPERATOR": 1,
              "FUNCTION_INITIALIZER": 2, "FUNCTION_EMITTER": 3,
              "FUNCTION_FORCEGENERATOR": 5, "FUNCTION_CONSTRAINT": 6}


def inspect(dll):
    pe = pefile.PE(str(dll), fast_load=True)
    if pe.FILE_HEADER.Machine != 0x14c:
        raise ValueError("This decoder is validated only for x86 development binaries")
    handle = wt.HANDLE(0x4591)
    if not dbghelp.SymInitializeW(handle, str(dll.parent), False):
        raise OSError("SymInitialize failed")
    if not dbghelp.SymLoadModuleExW(handle, None, str(dll), None, BASE,
                                  pe.OPTIONAL_HEADER.SizeOfImage, None, 0):
        raise OSError("Development symbols could not be loaded")
    dbghelp.SymFromName.argtypes = [wt.HANDLE, ctypes.c_char_p, ctypes.POINTER(SYMBOL_INFO)]
    def symbol(name):
        info = SYMBOL_INFO(); info.SizeOfStruct = 88; info.MaxNameLen = 1000
        if not dbghelp.SymFromName(handle, name.encode(), ctypes.byref(info)):
            raise ValueError(f"Missing native symbol: {name}")
        return {"name": name, "rva": info.Address - BASE, "size": info.Size}
    factories = {}
    callback_type = ctypes.WINFUNCTYPE(wt.BOOL, ctypes.POINTER(SYMBOL_INFO), wt.ULONG, ctypes.c_void_p)
    @callback_type
    def callback(pointer, size, context):
        info = pointer.contents
        factories[info.Address] = info.Name.decode()
        return True
    dbghelp.SymEnumSymbols.argtypes = [wt.HANDLE, ctypes.c_ulonglong, ctypes.c_char_p, callback_type, ctypes.c_void_p]
    if not dbghelp.SymEnumSymbols(handle, BASE, b"s_*Factory", callback, None):
        raise ValueError("Factory symbol enumeration failed")
    add = symbol("CParticleSystemMgr::AddParticleOperator")["rva"] + BASE
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.detail = True
    # Verify that the manager entry points dispatch to these exact six groups.
    for root_name, expected in [
        ("CParticleSystemMgr::AddBuiltinSimulationOperators", [item[1] for item in GROUPS[:5]]),
        ("CParticleSystemMgr::AddBuiltinRenderingOperators", [GROUPS[5][1]]),
    ]:
        root = symbol(root_name)
        targets = []
        for instruction in decoder.disasm(pe.get_data(root["rva"], root["size"]), BASE + root["rva"]):
            if instruction.mnemonic in ("call", "jmp"):
                if instruction.operands[0].type != capstone.x86.X86_OP_IMM:
                    raise ValueError(f"Indirect registry dispatch in {root_name}")
                targets.append(instruction.operands[0].imm - BASE)
        if targets != [symbol(name)["rva"] for name in expected]:
            raise ValueError(f"Unexpected builtin registry groups in {root_name}")
    result = []
    for group, function, category in GROUPS:
        location = symbol(function)
        pushes = []
        registrations = []
        for instruction in decoder.disasm(pe.get_data(location["rva"], location["size"]), BASE + location["rva"]):
            operands = instruction.operands
            if instruction.mnemonic == "push":
                if operands[0].type != capstone.x86.X86_OP_IMM:
                    raise ValueError(f"Unrecognized push in {function}")
                pushes.append(operands[0].imm & 0xffffffff)
            elif instruction.mnemonic == "call":
                if len(pushes) != 2 or operands[0].type != capstone.x86.X86_OP_IMM or operands[0].imm != add:
                    raise ValueError(f"Unrecognized registration call in {function}")
                factory_address, actual_category = pushes
                if actual_category != category or factory_address not in factories:
                    raise ValueError(f"Unknown factory/category in {function}")
                vtable, name_address, factory_id, obsolete = struct.unpack("<4I", pe.get_data(factory_address - BASE, 16))
                registrations.append({"symbol": factories[factory_address],
                    "name": pe.get_string_at_rva(name_address - BASE).decode(),
                    "factory_id": factory_id, "category": actual_category,
                    "factory_rva": factory_address - BASE, "call_rva": instruction.address - BASE})
                pushes.clear()
            elif instruction.mnemonic not in ("mov", "ret", "nop", "int3"):
                raise ValueError(f"Unrecognized registry instruction: {instruction.mnemonic}")
        if pushes or not registrations:
            raise ValueError(f"Incomplete registry decode: {function}")
        result.append({"group": group, "function": location, "registrations": registrations})
    return result


def audit(dll):
    groups = inspect(dll)
    cmake = (ROOT / "cmake/Particles.cmake").read_text()
    source = {}
    calls = {}
    for path in sorted((ROOT / "src/particles").glob("*.cpp")):
        code = path.read_text()
        relative = path.relative_to(ROOT).as_posix()
        for cls, name, identity in re.findall(r'DEFINE_PARTICLE_OPERATOR\(\s*(\w+)\s*,\s*"([^"\n]+)"\s*,\s*(\w+)\s*\)', code):
            key = f"s_{cls}Factory"
            if key in source:
                raise ValueError(f"Duplicate maintained factory: {key}")
            source[key] = {"path": relative, "name": name, "id_expression": identity,
                           "listed_in_particle_cmake": relative in cmake}
        for category, key in re.findall(r'AddParticleOperator\(\s*(FUNCTION_\w+)\s*,\s*&\s*(s_\w+Factory)\s*\)', code):
            calls.setdefault(key, []).append(CATEGORIES[category])
    seen = set()
    summary = {}
    for group in groups:
        declared = registered = 0
        for item in group["registrations"]:
            key = item["symbol"]; seen.add(key)
            maintained = source.get(key)
            item["source"] = maintained
            item["source_registration_present"] = item["category"] in calls.get(key, [])
            if maintained:
                if maintained["name"] != item["name"]:
                    raise ValueError(f"Factory name mismatch: {key}")
                declared += 1
                registered += bool(maintained["listed_in_particle_cmake"] and item["source_registration_present"])
        summary[group["group"]] = {"native_registrations": len(group["registrations"]),
            "source_declared": declared, "source_registered_and_in_cmake": registered,
            "missing_source": len(group["registrations"]) - declared}
    return {"development_dll": str(dll), "development_dll_sha256": hashlib.sha256(dll.read_bytes()).hexdigest(),
            "summary": summary, "groups": groups,
            "source_factories_outside_native_registry": sorted(set(source) - seen),
            "limitations": ["Counts are development-binary registrations, not a retail or all-platform API audit.",
                "Source declaration/registration presence does not prove implementation completeness, compilation, behavioral parity or game linkage.",
                "Complete native AddBuiltinSimulationOperators/AddBuiltinRenderingOperators integration is not established by this inventory."]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dll", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = audit(args.dll.resolve())
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report["summary"], indent=2))

if __name__ == "__main__":
    main()
