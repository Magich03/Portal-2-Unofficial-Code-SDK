# Visual Studio game build

Run `Open-Portal2SDK.cmd` after provisioning the local prerequisites. CMake generates
a Win32 solution for the newest full Visual Studio installation. Select Release.
`createportal2projects.bat` generates without opening the editor.

The solution builds client/server and 25 supporting source libraries. Tests, engine
modules and unrelated tools are excluded. Explicit target dependencies determine
build order. Release DLLs retain PDBs. After linking, DLL/PDB files are copied to
`game/portal2_native/bin` with SHA-256 verification; locked or missing outputs fail
the build. `PORTAL2_DEPLOY_TO_GAME=OFF` disables deployment; `stage-mod` performs it
explicitly. Steam is read-only and supplies the engine/content/matchmaking runtime.

The maintained Portal 2 client/server/shared tree replaces the previous game code.
Retail surface-data layout and console iterator interfaces are retained explicitly;
engine-only cascaded-shadow APIs are excluded. Shared files under historical hl2
paths are retained where Portal 2 targets include them. Unreferenced other-game
source was removed using build source lists and compiler dependency records.

Validation: VS 2026 Release clean Rebuild completed with 28 successful projects,
zero failures and two intentionally skipped utility targets. Retail loading and
normal player movement were confirmed. Full campaign regression, Debug and other
platforms remain unverified. Local binaries are described in local-dependencies.md.
