"""Model counts from the development DLL's decompiled rope batch loop.

This is static-analysis evidence, not native execution or an SDK regression
test. Keep it separate from the production batching implementation.
"""
import hashlib
import json
from pathlib import Path


def batches(intervals, subdivisions, capacity):
    result = []
    remaining = capacity
    vertices = indices = 0
    first_interval = True
    for interval in range(intervals):
        if remaining == 0:
            result.append(dict(vertices=vertices, indices=indices, final=False))
            # Native flush precedes subdivision emission but follows the previous
            # iteration's span advance. The seed pair uses the advanced span.
            vertices, indices = 2, 0
            remaining = capacity
        remaining -= 1
        vertices += 2 * subdivisions
        indices += 6 * (subdivisions - int(first_interval))
        first_interval = False
    # The native routine unconditionally appends an endpoint pair and quad.
    result.append(dict(vertices=vertices + 2, indices=indices + 6, final=True))
    for batch in result:
        batch['reserved_vertices'] = 2 * subdivisions * capacity + 2
        batch['reserved_indices'] = 6 * subdivisions * capacity
        batch['exceeds_reservation'] = (
            batch['vertices'] > batch['reserved_vertices'] or
            batch['indices'] > batch['reserved_indices'])
    return result


def main():
    root = Path(__file__).resolve().parents[1]
    reference = root / 'evidence/particle-rope-card-decompile.txt'
    data = reference.read_bytes()
    assert b'6f464720d91b3d38d856dd18cadaf0254dffb44f267c9949c52f0bcacfdad4ec' in data
    assert b'RVA: 6154b0;' in data and b'RVA: 61a530;' in data
    cases = []
    for subdivisions in (1, 3, 8):
        for capacity in (1, 2, 4):
            for intervals in (capacity, capacity + 1, 2 * capacity, 2 * capacity + 1):
                output = batches(intervals, subdivisions, capacity)
                overflows = [i for i, batch in enumerate(output) if batch['exceeds_reservation']]
                # Independent closed-form consequence of the reconstructed loop.
                expected = intervals > capacity and intervals % capacity == 0
                assert bool(overflows) == expected
                assert not overflows or overflows == [len(output) - 1]
                cases.append(dict(intervals=intervals, subdivisions=subdivisions,
                                  capacity=capacity, batches=output))
    report = dict(
        scope='Static model of development spline-card mesh counts; not native execution',
        reference=reference.name,
        reference_sha256=hashlib.sha256(data).hexdigest(),
        functions=['0x6154b0', '0x61a530'],
        findings=[
            'Batch restart seeds a pair from the advanced span using the preceding accumulated t.',
            'First nonfinal batch omits the final endpoint pair and quad.',
            'A full final batch after a restart writes two vertices and six indices beyond its reservation.'
        ],
        limitations=[
            'Ghidra analysis was targeted, with whole-program analysis disabled.',
            'Counts derived from decompilation and prior disassembly, not a live mesh capture.',
            'Retail build and oriented vertex variants have not yet been compared.',
            'No unsafe development behavior has been added to production code.'
        ],
        cases=cases)
    destination = root / 'evidence/particle-rope-card-native-counts.json'
    destination.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'{len(cases)} static count scenarios recorded in {destination.name}')


if __name__ == '__main__':
    main()
