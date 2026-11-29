# Portal 2 SDK migration

A source-built SDK for the existing Portal 2 engine, under development. The
verified target is Windows x86. This is not a replacement engine or a completed
source-only SDK. Existing gameplay fixes are preserved in the test mod.

## Repository contents

This checkout contains the SDK source, build scripts, tests, and transitional library dependencies. Local game content, saves, generated builds, debug evidence, and the private Portal 2 reference snapshot are excluded. Optional targets that require that snapshot are skipped when it is absent. The repository is not yet a complete source-only SDK or a ready-to-run game distribution.

## Open in modern Visual Studio

Use Visual Studio 2022 with **Desktop development with C++**, the **MSVC v143
x86/x64 build tools**, a Windows SDK, and CMake 3.25 or newer. The full Visual
Studio editor is needed to open the solution; Build Tools alone can compile it.

Double-click `Open-Portal2SDK.cmd`. It generates and opens:

`build/cmake/windows-x86/Portal2SDK.sln`

`python tools/build.py --generate-only --fast-dev` generates the same modern solution without opening the editor. `tools/build.py` no longer invokes the historical VPC generator.

Select **RelWithDebInfo | Win32**. The solution includes the game DLLs, source
libraries, tests, and the native shader support target. Do not use the historical
VPC-generated projects under `src`; the active build is the top-level CMake
project. Visual Studio 2013 and its compiler are not required.

Alternatively, open this folder in Visual Studio and select the `windows-x86`
CMake preset. The preset selects Visual Studio 2022 and the Win32 ABI; its default toolset is v143.

## Build from a terminal

Run from this folder:

```powershell
cmake --preset windows-x86
cmake --build --preset game
cmake --build --preset native-shaderlib
cmake --build --preset native-shaders
```

`cmake --build --preset windows-x86` builds the default targets, including tests.
The native shader library and shader DLL are explicit targets. Their bytecode
pipeline and rendering validation remain unfinished. They are not automatically deployed.

Game outputs are in `build/cmake/windows-x86/bin/RelWithDebInfo`; static libraries
are in `build/cmake/windows-x86/lib/RelWithDebInfo`. A successful compile alone
does not prove ABI compatibility. Verify fresh DLL/PDB timestamps, interface
checks and regression tests before copying outputs into `game/portal2_native/bin`.
Never replace DLLs in the Steam installation or original P2ASW directory.

## Remaining migration work

Five legacy archives remain: bitmap, dmxloader, mathlib, particles and vtf. ABI adapters and compatibility code also remain. The
shader DLL builds from supplied Portal 2 sources and passes a separate-process
loading/registration check. Bytecode generation and rendering are not yet
validated. No additional platform is claimed to work.

Run `python tools/audit_sdk_dependencies.py --require-clean` to check the
source-only completion gate. It currently fails intentionally.

See [migration evidence and history](docs/sdk-modernization.md),
[supplied-source provenance](docs/portal2-reference-sources.md), and
[test-mod details](README_NATIVE.md).

## Attribution and source notices

This project retains P2ASW-derived code and the original source notices. The
[original P2ASW README](docs/P2ASW-upstream-README.md) preserves its credits,
usage guidelines and historical instructions; those old build instructions do
not describe the active CMake build. Supplied reference files retain their
copyright notices. This project is not affiliated with Valve.
