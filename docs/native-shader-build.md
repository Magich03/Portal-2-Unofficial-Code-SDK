# Native shader build

`cmake --build --preset native-shaderlib` builds
`portal2_shaderlib_native.lib` from the three supplied shader support sources.
The target uses the supplied Portal 2 public headers, independently of the
game's remaining material-system adapters. It is visible in the modern solution
but excluded from the default build and is not deployed into the game.

The maintained header in `src/shaders/include/shaderapi/ishaderdynamic.h` is a
copy of the supplied header with one native ABI correction: slot 236's
`SetTextureFilterMode` takes `bool bHasMips` after sampler and filter mode.
Development symbols identify all three parameters at stack offsets 8, 12 and
16. No default is invented for the third parameter. Shader callers using that
method now supply the actual texture mip state in the maintained
`src/shaders/stdshaders/screenspace_general.cpp`. Reference
snapshots and the external supplied folders remain unchanged.

The maintained `src/shaders/include/materialsystem/imaterialsystem.h` adds
the symbol-verified `IsRenderThreadSafe` and `CopyTextureToRenderTargetEx`
methods at their native slots. Native shader targets include it first because
MSVC searches quoted-include ancestor directories before include paths.

`tools/verify_native_shaderlib.py --reference <stdshader_dx9.pdb>` compares 26
compiled types including inherited interfaces, method slots/signatures,
object sizes, fields and base layouts against development symbols. All pass.
Results are in `evidence/native-shaderlib-interfaces.json`; fresh static-library
and PDB timestamps and hashes are in `evidence/native-shaderlib-build.json`.
These checks do not prove runtime shader output or compatibility with every
retail shader interface revision.

## Native standard shaders

`cmake --build --preset native-shaders` builds `game_shader_dx9.dll` from
122 Windows shader source files plus the shader support library. It links the
source-built tier1, interface and math libraries and engine/system imports;
no legacy SDK static archive or game ABI adapter is linked. It remains excluded
from the default build and is not installed into the test mod.

`tools/prepare_native_shaders.py` generates 366 FXC combination headers and
three VSH combination headers in the build directory. Shader Model 3 aliases
match the supplied list loader exactly for all three input lists (evidence:
`native-shader-list-expansion.json`). A maintained copy of `vsh_prep.pl` adds
`-novcs` header-only mode, retaining the supplied indexing code; CRC32 is loaded
only on its bytecode path. Source snapshots are unchanged. Generated headers
are explicit CMake outputs so the build can restore missing files.

The separate-process `native_shader_dll_test` loads the new DLL with retail
engine dependencies, obtains ShaderDLL004, checks invalid-index handling,
unique shader names, required Portal/paint shaders, and every parameter name.
It passed with 143 shaders and 2,957 parameter records. It does not connect to
an engine rendering context or draw anything. Evidence:
`evidence/native-shader-dll-load-test.json` and
`evidence/native-shader-dll-build.json` (fresh DLL/PDB hashes and link inputs).

## Remaining pipeline work

- Integrate VCS bytecode compilation, including five assembly shaders. No VCS
  files are generated yet. The retail installation has `shadercompile.exe`;
  the development installation also has `shadercompile_dll.dll`. The installed
  Git Perl lacks String::CRC32, but the C++ header-generation path does not
  require it. Do not run the original publishing scripts against Steam.
- Verify the remaining crossing layouts and behavior against retail, then
  test rendered shader output in the isolated mod. No replacement shader DLL
  or VCS files have been staged.

The active Visual Studio solution is generated from the top-level CMake project,
not the historical VPC projects in the source snapshot.
