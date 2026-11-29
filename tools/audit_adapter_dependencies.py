"""Explain adapter dependencies using the same compiled types as the generator."""
import hashlib
import json
from collections import deque

import gen_adapters as adapters
import pdbtypes


def analyze(side):
    pdb = adapters.COMPILER_PDB[side]
    pdbtypes.OURS[side] = pdb
    state = adapters.Side(side)
    roots = {name for name in state.adapted
             if not state.layout_same(name) and name not in state.prefix_native}
    edges = {}
    for name in sorted(state.adapted):
        methods = []
        own, _ = state.layouts[name]
        for table in own.tables.values():
            for method in table.values():
                for declaration in [method['ret']] + method['params']:
                    target, _ = adapters.pointee(declaration)
                    if target in state.adapted:
                        methods.append(dict(target=target, method=method['sname'], declaration=declaration))
        edges[name] = methods
    paths = {}
    for name in sorted(state.adapted - roots):
        queue = deque([[name]])
        seen = {name}
        while queue:
            path = queue.popleft()
            if path[-1] in roots:
                paths[name] = path
                break
            for edge in edges[path[-1]]:
                if edge['target'] not in seen:
                    seen.add(edge['target'])
                    queue.append(path + [edge['target']])
        if name not in paths:
            raise RuntimeError(f'{side}: unexplained adapter {name}')
    # This predicts declarations only; callers in legacy archives also need
    # native ABI migration before any runtime wrapper can be removed safely.
    return dict(compiler_pdb=str(pdb), compiler_pdb_sha256=hashlib.sha256(pdb.read_bytes()).hexdigest(),
                adapted_count=len(state.adapted), layout_roots=sorted(roots),
                transitive_paths=paths, pointer_dependencies=edges,
                limitation='Compiled declaration graph, not proof that legacy archives or runtime callers accept native pointers.')


if __name__ == '__main__':
    result = {side: analyze(side) for side in ('client', 'server')}
    output = adapters.ROOT / 'evidence/adapter-dependencies.json'
    output.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    for side, report in result.items():
        print(f'{side}: {report["adapted_count"]} adapters; {len(report["layout_roots"])} layout roots; '
              f'{len(report["transitive_paths"])} retained for pointer dependencies')
        print('Roots:', ', '.join(report['layout_roots']))
        for name, path in report['transitive_paths'].items():
            print('  ' + ' -> '.join(path))
