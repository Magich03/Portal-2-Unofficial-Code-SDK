# P2ASW → native Windows Portal 2: development workspace

**Status: development mod. The user completed the campaign; a clean, source-only Portal 2 SDK is still in progress.**

The modern Visual Studio 2022/CMake build and remaining dependency boundaries
are documented in [SDK modernization](docs/sdk-modernization.md). The source-built libraries and remaining gaps are tracked by
`tools/audit_sdk_dependencies.py`; eight legacy archives, the scene-image
authoring gap, and ABI adapters remain. See [the main README](README.md) for
the supported Visual Studio 2022 entry point.

This is an isolated copy of your P2ASW source, with a separate experimental
`PORTAL2_NATIVE` build target, analysis tools, and measured ABI reference data.
Original game DLLs are not replaced. The original P2ASW source and 2014 reference
are preserved. Earlier test runs used Portal 2's shared Steam Cloud config slot;
this is not complete isolation of user settings. Copyright and license files
are preserved in this copy.

## Testing mod destination

New DLLs belong only in `game/portal2_native/bin/client.dll` and
`game/portal2_native/bin/server.dll` within this workspace. Build scripts publish
to that folder, not to the installed game. The native gameinfo mounts Portal 2
content using Steam app ID 620 and points at the separate testing mod.

`Launch-TestMod.ps1` checks that **both mod DLLs exist and match successful build
records** before starting Portal 2 with `-game` pointing at this mod. It never
copies or replaces an installed DLL. It also requires the native port-complete
status, which remains false while the known interface mismatches are unresolved.
Compilation is not proof of runtime ABI compatibility. The user completed a campaign playthrough with the legacy build. The new CMake
build has passed a map-startup smoke test; complete regression coverage remains
outstanding.

## Work implemented

### Current build result

Both Win32 DLLs compile and load in retail Portal 2. Earlier JPEG/import blockers
listed in the original investigation were resolved before this session.

The one-frame menu freeze was caused by ASW's hardware mini-profiler writing
past retail's profiler sentinel into the `Plat_FloatTime` origin. Native builds
now disable that incompatible profiler. Hardware write-breakpoint evidence is
in `evidence/ui-clock-fix.json`; the user confirmed that the menu responds.

Triple Laser (`sp_a2_triple_laser`) exposed a second infinite loop: the brush
adapter treated the engine's zero result as success. It also passed a 20-byte
ASW record array where retail writes 24-byte records. `tools/adapter_manual.py`
now queries the required count, translates each field, and returns false for
an invalid brush. Both generated adapters include the fix.

The next runtime failures were incompatible query-cache and particle worker
jobs. Native `CParallelProcessor` now uses its existing Begin/Process/End path
on the calling thread. This is a temporary compatibility fallback; other job
APIs are not covered and the full worker-job ABI port remains outstanding.

`SoundInfo_t` now includes the native random-seed field, and
`SpatializationInfo_t` includes the native multi-origin outputs. PDB comparison
and compiled assertions check the sizes and output-pointer offsets.
`evidence/sound-layout-fix.json` records the passing comparison. Model render
packets now unwrap environment-cubemap adapters before entering studiorender.
Projected-light state adapters also unwrap embedded texture/material pointers
before retail shadow and material systems use their private methods.

Use `python tools/run_debug.py --map sp_a2_triple_laser --uidebug` for development
testing. The older `Launch-TestMod.ps1` deliberately still requires a completed
port. Full gameplay, paint, save/load, and remaining rendering paths are not
validated. See the newest `build/logs/run-*.txt` for actual runtime results.

### Source and tooling changes

- Added the `PORTAL2_NATIVE` VPC conditional and separate native mod output path.
- Disabled Alien Swarm filesystem memory patches and hooks in the native server
  initialization path. Their signatures and fixed `0x1dc` object offset cannot
  be used against Portal 2 without verification.
- Removed the server's required Swarm matchmaking extension lookup in native mode.
- Excluded three Swarm-only `IServerGameDLL` declarations in native mode:
  `GetMatchmakingGameData`, `SupportsRandomMaps`, and `ShouldTimeoutClient`.
- Added Portal 2's four interleaved unscaled viewport fields to native
  `CViewSetup`. The x86 compiler passes all 41 ordinary field offsets against the
  matched 2014 PDB and the 260-byte size. Runtime handling of those fields still
  needs integration with the client renderer.
- Replaced legacy `typeinfo.h` includes with `<typeinfo>` and corrected the
  floating-point `abs` call in `LoopingLerp_Hermite` to `fabs` for current MSVC.
- Corrected the paint-HUD format argument to use `ConVar::GetInt()`.
- Selected the existing explicit-template script-binding path for modern MSVC,
  instead of the legacy overload path that left `GetScriptDesc<T>` unresolved.
- Matched the modern CRT declarations of `_recalloc_base` and `_msize_base`.
  This fixes compilation declarations; it does not constitute a runtime audit
  of the legacy allocator or cross-module memory ownership.
- Rebuilt `bonesetup.lib` and `meshutils.lib` from their supplied source with
  v143. Added the modern CRT's `legacy_stdio_definitions.lib` at link time.
- Added direct-project builds and repaired the bundled VPC's missing solution
  configuration mappings.

## Verified evidence

`evidence/binaries.json` records SHA-256, PE architecture, imports, exports,
CodeView PDB identities, and interface-string candidates for both game builds.
All six primary DLLs are x86. Strings alone do not prove interface availability.

`tools/pdb_interfaces.cpp` is a locally built, read-only Microsoft DIA reader.
The client and server PDB GUIDs and ages match their respective 2014 DLLs.
`evidence/client-pdb-interfaces.json` and `server-pdb-interfaces.json` contain
method slots and signatures. `client-pdb-layouts.json` records structure fields.
These PDBs are references for the 2014 build, not matching symbols for retail.

`tools/verify_evidence.py` checks target hashes, PDB identities, and the REA result.
`evidence/verification.json` records those checks. `abi-probe-before.log` records
the original camera-layout failure; `abi-probe.log` records the passing native
size and camera-offset checks. Size matches alone do not establish complete ABI
compatibility, and bitfield positions were not checked by that probe.

REA source was cloned from <https://github.com/morluto/rea>, commit
`7e3a19863835215491b55fba7127a78bad6a7709`. The workspace-local released CLI is
`rea-agents@6.4.0`. REA successfully used Ghidra 12.1.4 on the retail matchmaking
DLL: `evidence/retail-matchmaking-createinterface.json` is the original result.
Its factory entry is at `0x10025190` for the recorded binary hash.

Whole-program REA analysis of retail server.dll timed out after 900 seconds.
The separate targeted Ghidra script `tools/TargetFactory.java` succeeded and
saved `evidence/retail-server-factory.txt`. It used `-noanalysis`, explicitly
reports partial coverage, and did not execute the game. It recovered the retail
factory's registered-interface list traversal. It is not a whole-program audit.

## Build and analysis commands

Run these from this workspace root:

```powershell
python tools/build.py --generate-only
python tools/build.py --target server
python tools/build.py --target client
python tools/build.py --target both --fast-dev
python tools/verify_evidence.py
python tools/check_mod_imports.py
python tools/compare_interfaces.py
.\tools\rea.ps1 function 'D:\SteamLibrary\steamapps\common\Portal 2\portal2\bin\matchmaking.dll' CreateInterface --provider ghidra --json
```

The build script rebuilds the two supplied support-library projects before the
game DLLs. It uses installed VS 2022 Build Tools, the v143 toolset, Windows SDK
10.0.26100.0, and Win32. It normalizes duplicate case variants of environment
keys before MSBuild. Warnings remain visible; v143 builds disable warnings as
errors for this old code. Override `--toolset`, `--sdk`, or `--msbuild` if needed.
The original upstream project was designed for VS 2013/v120_xp. Its compiler is
not present at the usual installed location on this machine. Modernizing an old
SDK includes binary-library work; Microsoft documents the
[pre-2015 ABI boundary](https://learn.microsoft.com/en-us/cpp/porting/binary-compat-2015-2017)
and the [limited legacy stdio compatibility library](https://learn.microsoft.com/en-us/cpp/porting/overview-of-potential-upgrade-issues-visual-cpp).

Logs are in `build/logs`. New DLL build hashes are written only after successful
compilation and publication. During this investigation, builds additionally
used process-local `_CL_=/Od /Ob0` to shorten development compilation.

REA uses `D:\tools\ghidra_12.1.4_PUBLIC` and the existing full JDK selected by
`JAVA_HOME`. In Codex's restricted subprocess sandbox, Node's Java launch was
denied with EPERM; the same REA operation succeeded outside that sandbox.
No global MCP registration or Java/Ghidra installation was changed.

## Work still required for a functioning port

- Complete runtime validation on Triple Laser, then test portal traversal,
  interactions, shutdown, and other maps. A completed loading screen alone is
  not proof of playable gameplay.
- Finish the worker-job ABI (including CFunctor, CJob, and synchronization
  objects); the current native parallel-processing fallback is synchronous.
- Finish remaining rendering paths, embedded interface-pointer conversions,
  and unsupported methods listed in `evidence/adapters-client.md` and
  `evidence/adapters-server.md`.
- Port the paint API and its callers. Portal 2 uses sphere-paint methods and
  byte-valued paint powers; ASW color-based declarations are different.
- Port and validate save/restore structures before relying on save/load.
- Audit all shared structures and network send/receive tables, and eventually
  test co-op. The 2014 debug symbols are reference data, not matching retail
  symbols; retail validation is still required for each changed ABI.

Do not copy these development DLLs over the original game DLLs.
