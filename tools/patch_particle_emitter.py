"""Guard signed emission counts in the bundled, source-unavailable particles.lib.

The noise emitter currently rejects zero but accepts negative/overflowed counts.
Two same-size JE -> JLE changes reject them before active-count/buffer writes.
Only the isolated project's library is modified; relocation offsets stay intact.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def patch():
    path = ROOT / 'src/lib/public/particles.lib'
    data = bytearray(path.read_bytes())
    original = bytes.fromhex('85c98942040f841cffffff')
    fixed = bytes.fromhex('85c98942040f8e1cffffff')
    matches = [data.find(s) for s in (original, fixed) if data.count(s) == 1]
    if len(matches) != 1:
        raise RuntimeError('Unrecognized noise emitter; refusing to patch')
    start = matches[0]
    # Both guards are within the same verified C_OP_NoiseEmitter::Emit body.
    second = start + 0x18
    if bytes(data[second:second + 8]) not in (
        bytes.fromhex('85c90f8407ffffff'), bytes.fromhex('85c90f8e07ffffff')):
        raise RuntimeError('Unexpected capacity guard; refusing to patch')
    changed = data[start + 6] != 0x8e or data[second + 3] != 0x8e
    if changed:
        backup = ROOT / 'build/particles-before-count-guard.lib'
        if not backup.exists():
            backup.write_bytes(data)
        data[start + 6] = 0x8e
        data[second + 3] = 0x8e
        path.write_bytes(data)
    print('Noise emitter signed count guards verified' + (' and applied' if changed else ''))


if __name__ == '__main__':
    patch()
