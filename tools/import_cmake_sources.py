"""One-time migration of the measured working target lists, not a build step.

The resulting CMake lists are checked-in project inputs and can be maintained
without VPC. No legacy build events or absolute machine paths are imported.
"""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
NS = {'m': 'http://schemas.microsoft.com/developer/msbuild/2003'}
PROJECTS = {'client': 'game/client/client_portal2.vcxproj',
            'server': 'game/server/server_portal2.vcxproj',
            'bonesetup': 'bonesetup/bonesetup.vcxproj',
            'meshutils': 'meshutils/meshutils.vcxproj'}

def main():
    destination = ROOT / 'cmake/targets'
    destination.mkdir(parents=True, exist_ok=True)
    for name, relative in PROJECTS.items():
        project = ROOT / 'src' / relative
        tree = ET.parse(project).getroot()
        def path(value):
            resolved = (project.parent / value.replace('\\', '/')).resolve()
            return '${PROJECT_SOURCE_DIR}/' + resolved.relative_to(ROOT).as_posix()
        group = next(g for g in tree.findall('m:ItemDefinitionGroup', NS) if 'Release|' in g.get('Condition', ''))
        def field(section, key):
            node = group.find(f'm:{section}/m:{key}', NS)
            return node.text or '' if node is not None else ''
        sources = tree.findall('.//m:ClCompile[@Include]', NS)
        lists = {'SOURCES': [path(n.get('Include')) for n in sources],
                 'NO_PCH': [path(n.get('Include')) for n in sources
                            if any(c.text == 'NotUsing' for c in n)],
                 'INCLUDES': [path(p) for p in field('ClCompile', 'AdditionalIncludeDirectories').split(';') if p],
                 'DEFINITIONS': list(dict.fromkeys(d for d in field('ClCompile', 'PreprocessorDefinitions').split(';')
                                   if d and d != '_CRT_NO_VA_START_VALIDATION' and not d.startswith(('PROJECTDIR=', '%(', 'VPC', 'NDEBUG')))),
                 'LIBRARIES': [path(n.get('Include')) for n in tree.findall('.//m:Library', NS)]}
        lines = ['# Explicit migrated target inputs. Maintain here; VPC is not used by CMake.']
        for category, values in lists.items():
            lines.append(f'set(P2_{name.upper()}_{category}')
            lines.extend(f'    "{value}"' for value in values)
            lines.append(')')
        (destination / f'{name}.cmake').write_text('\n'.join(lines) + '\n', encoding='utf-8')
        print(f'{name}: {len(lists["SOURCES"])} sources')

if __name__ == '__main__':
    main()
