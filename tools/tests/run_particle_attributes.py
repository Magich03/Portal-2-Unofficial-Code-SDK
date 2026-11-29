"""Run an isolated native instruction oracle; no game module is loaded or modified."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

import capstone
import pefile
from compare_math_outputs import disable_windows_error_dialogs

root = Path(__file__).resolve().parents[2]
record = json.loads((root / "evidence/particle-attribute-copy-development-disassembly.json").read_text())
module = Path(record["module"])
if hashlib.sha256(module.read_bytes()).hexdigest() != record["sha256"]:
    raise RuntimeError("Development oracle module changed; re-inspect the function before testing")
symbol = next(s for s in record["symbols"] if s["name"] == "CParticleAttributeAddressTable::CopyParticleAttributes")
assert symbol["found"] and symbol["size"] == 736
pe = pefile.PE(str(module))
code = pe.get_data(symbol["rva"], symbol["size"])
decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
decoder.detail = True
instructions = list(decoder.disasm(code, symbol["rva"]))
assert sum(i.size for i in instructions) == len(code)
for instruction in instructions:
    if instruction.group(capstone.CS_GRP_CALL):
        raise RuntimeError("Oracle now calls an external function")
    if instruction.group(capstone.CS_GRP_JUMP):
        target = instruction.operands[0]
        assert target.type == capstone.x86.X86_OP_IMM
        assert symbol["rva"] <= target.imm < symbol["rva"] + len(code)
    for operand in instruction.operands:
        if operand.type == capstone.x86.X86_OP_MEM:
            assert operand.mem.base or operand.mem.index, "Absolute memory reference in oracle"
oracle = Path.cwd() / "particle-attribute-copy-oracle.bin"
oracle.write_bytes(code)
env = dict(os.environ)
env["PATH"] = sys.argv[2] + os.pathsep + env.get("PATH", "")
disable_windows_error_dialogs()
result = subprocess.run([sys.argv[1], str(oracle)], env=env)
print("Development oracle SHA256:", hashlib.sha256(code).hexdigest())
sys.exit(result.returncode)
