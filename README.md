# Portal 2 Unofficial SDK

Source-built Portal 2 `client.dll` and `server.dll` for an isolated mod running on
Steam's Windows Portal 2 engine. This project does not build or replace the engine.

## Build

Install Visual Studio 2022 or newer with **Desktop development with C++**, a Windows
SDK, CMake 3.25 or newer, and Python 3. Run `Open-Portal2SDK.cmd`, select
**Release | Win32**, and build the solution. The launcher selects the newest
installed Visual Studio and generates the solution with CMake. Alternatively run
`createportal2projects.bat` to generate it without opening Visual Studio.
The root `Portal2SDK.lnk` shortcut opens the generated solution under
`build/vs2026/Portal2SDK.slnx` (or `build/vs2022/Portal2SDK.sln`).

Command-line build with Visual Studio 2026:

```powershell
cmake --preset vs2026
cmake --build --preset vs2026-release
```

Use the `vs2022` / `vs2022-release` presets for Visual Studio 2022. The source lists
and dependencies are in `cmake/game-source`. The default solution contains the game
DLLs and their required source libraries; it does not build tests, engine modules,
or unrelated SDK tools.

After linking, each DLL and PDB is copied to `game/portal2_native/bin`. Deployment
checks SHA-256 hashes and reports missing or locked files as errors. Set
`PORTAL2_INSTALL_DIR` if Steam's Portal 2 installation is not found automatically.
The original installation is only read. F5 starts retail Portal 2 with this mod;
close an existing game before launching another instance.

## Dependencies and runtime boundary

The game and 25 supporting static-library targets are built from source.
`tier0`, `vstdlib`, and Steam API use runtime import libraries. The puzzle editor
and ATI texture-compression archives remain binary dependencies because their
implementation sources are unavailable here. They are not represented as
source-built components.

The maintained client, server, and shared game sources come from the Portal 2
engine workspace, with retail API boundaries retained or verified explicitly.
Engine-only cascaded-shadow rendering is excluded because Steam's retail material
system does not implement that API. Windows x86 Release is the validation target;
other platform and Debug runtime compatibility are not claimed.

Visual Studio 2026 Release clean rebuild passed. The updated DLLs loaded on the
Steam retail engine and normal walking was confirmed in-game. The complete campaign
has not been replayed after this source replacement.

A fresh checkout requires locally supplied vendor prerequisites before configuring;
see [local dependencies](docs/local-dependencies.md). These binaries are not published.
