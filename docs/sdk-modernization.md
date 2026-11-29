# Portal 2 SDK migration

The target is a Portal 2 game SDK built from maintainable source, using direct
engine interfaces and current development tools. Existing campaign fixes stay
in the same codebase. Original copyright and license notices remain intact;
reconstructed code must not be represented as an official Valve release.

## Current boundary

The CMake build removes VPC and legacy project build events from the build path.
It uses explicit source lists and builds `bonesetup`, `meshutils`, `responserules_runtime`, and `interfaces` from source.
It does **not** yet remove the Alien Swarm static libraries, compatibility
shims, generated vtable adapters, or the existing particle archive patch.
These remain real blockers to a clean SDK, not optional cosmetic cleanup.

`python tools/audit_sdk_dependencies.py` writes the current dependency inventory.
`--require-clean` returns a failure while the compatibility dependencies remain.
The CMake `PORTAL2_REQUIRE_SOURCE_DEPENDENCIES` option likewise refuses to call
the migration build source-only. Header availability is not implementation
availability: several required libraries have no corresponding source here.

## Build

Open this directory in Visual Studio 2022 and select the `windows-x86` preset,
or run:

```
cmake --preset windows-x86
cmake --build --preset windows-x86
```

Artifacts go into `build/cmake/windows-x86/bin/RelWithDebInfo`, independently of
the live mod. `stage-mod` is an explicit build target for copying the resulting
DLLs and symbols into this workspace's test mod. It must be used with the mod
closed. No target writes into Steam's installation or the original P2ASW tree.
The existing development launcher still tracks builds made by `tools/build.py`;
new CMake artifacts are not implicitly marked runtime-validated.

`tools/import_cmake_sources.py` records how the initial source lists were
migrated. It is not called by CMake. Maintain `cmake/targets/*.cmake` directly.

## Dependency replacement order

1. Establish the reproducible modern build and archive inventory.
2. Rebuild available supporting libraries; verify their exported symbols,
   object layouts and runtime behavior before replacing an archive.
3. Implement missing foundational libraries from available, appropriately
   licensed sources or documented behavior. Preserve allocator ownership,
   threading contracts and engine-facing data layouts.
4. Replace the foreign particle implementation and its binary patch with
   source. Preserve the campaign's gel, funnel, portal and save/load fixes.
5. Migrate each engine interface to its measured Portal 2 declaration and
   callers, then remove its adapter. Prebuilt consumers must be replaced first:
   changing a header cannot change the ABI already compiled into an archive.
6. Remove obsolete shims, unsupported Swarm game targets and content mounts
   after the dependency and runtime tests demonstrate they are unused.
7. Verify the engine ABI for additional platforms and add platform targets.

Each removal requires a build and relevant runtime checks. Completing a
campaign demonstrates useful gameplay coverage, but does not establish
multiplayer, every save scenario, or cross-platform binary compatibility.

## Platform boundary

The existing retail engine requires Windows x86 game DLLs. Current MSVC can
build them; x64 is not a drop-in replacement. Shared gameplay code should remain
portable, with OS services and ABI-sensitive code kept at explicit boundaries.
Linux/macOS support must use their own measured engine interfaces, calling
conventions, library implementations and build checks. The current CMake build
rejects unimplemented platform combinations instead of producing mislabeled
binaries. Cross-platform support is an objective, not a completed feature.

## Validation

Visual Studio 2022 Win32 RelWithDebInfo configured and built both game DLLs
successfully. `fmtstr_forwarding` passes argument-forwarding, literal-percent,
append and truncation checks without prebuilt SDK libraries. The formatting
code now uses standard `va_list` forwarding instead of walking caller stack
arguments; the compiler variadic validation remains enabled.

Build logs: `build/logs/cmake-final.log`. Remaining dependencies are recorded
in `build/dependency-audit.json`; a successful build does not mean that the
source-only migration is complete.

A 60-second debug smoke test loaded `sp_a4_finale4` with no detected crash.
This does not replace campaign regression testing. The campaign-tested mod
DLLs were restored afterward; CMake artifacts remain in the build directory.
See `evidence/sdk-modernization.json` for hashes and the runtime log.

## Standalone interface service library

`src/interfaces` replaces the prebuilt `interfaces.lib` with standard C++ source.
It retains the public global names and ConnectInterfaces/DisconnectInterfaces/
ReconnectInterface entry points used by existing game code. Factory calls use
typed storage accessors; this library contains no vtable adapters, hard-coded
engine offsets, Windows API calls, or dependencies on the old SDK archives.
The factories supplied by the current game still include adapters elsewhere.

Its standalone build is independent of the Windows x86 engine build:

```
cmake -S src/interfaces -B build/interfaces-standalone
cmake --build build/interfaces-standalone --config Release
ctest --test-dir build/interfaces-standalone -C Release --output-on-failure
cmake --install build/interfaces-standalone --config Release --prefix build/interfaces-package
```

Consumers may use `find_package(Portal2Interfaces CONFIG REQUIRED)` and link
`Portal2SDK::interfaces`. This package is the interface service library only,
not a complete engine SDK. Windows x86 and x64 builds/tests are covered locally;
Linux/macOS compiler and engine integration tests have not been performed.
The platform-neutral implementation does not make the retail engine 64-bit.

The lifecycle regression test covers first-provider selection, aliases,
preassigned pointers, missing services, nested connections, reconnect, and
reinitialization. Null factories and unmatched disconnects are handled safely.

The installed-package consumer regression also passes on Windows x64. Both
game DLLs link successfully against the new source-built interface library;
18 legacy static archives remain in the migration build.

The interface-library replacement passed a 60-second boss-map startup check.
Campaign-tested mod DLLs were restored afterward. Runtime warnings and exact
validation scope are recorded in `evidence/interfaces-library-replacement.json`.

## Choreography runtime

The CMake game targets now build actor, channel, event, and scene implementation
files from `src/game/shared` into a new `choreoobjects.lib`. The old archive is
not linked by either game DLL. Existing public types and game callers remain.
Both DLLs build successfully. The opt-in `-p2sdk-test-choreo` test runs after
map initialization and checks binary serialization/CRC, event properties,
actor/channel ownership, and deep copying without changing map entities.
The test is included only when CMake `BUILD_TESTING` is enabled.

This is a runtime replacement, not a complete choreography-tool port.
`sceneimage.cpp` still requires missing cmdlib/scriplib/LZMA dependencies before
the scene-image authoring API can be supplied from source. The audit records
that gap separately and continues to reject source-only SDK completion.
No header-only stub or replacement that always succeeds was introduced.

## JPEG source replacement

The CMake build vendors libjpeg-turbo 3.2.0 at the commit and archive SHA-256
recorded in `evidence/jpeg-source-provenance.json`. Upstream sources and license
files are preserved. `THIRD_PARTY_NOTICES.txt` records distribution attribution.
The upstream project is built separately with ExternalProject, without network
access during configuration/build. It uses v6b ABI compatibility, the current
static MSVC CRT, and portable C implementations (SIMD is disabled for now).

`PORTAL2_SOURCE_JPEG` excludes the old fake `__iob_func` table from CMake-built
game DLLs. The legacy VPC path still needs that shim until it is retired.
The JPEG integration regression deliberately uses the existing game headers
and tests compression, decompression, stdio, and malformed-input handling.

The server no longer contains the Alien Swarm VPK memory-layout patch or its
bone-matrix detour. Those initialization calls were already disabled for
Portal 2; their dead implementations, MinHook includes, and pattern-scanning
helpers have now been removed from the active server code/build. The modern
build no longer links either MinHook archive or compiles the private VPK
replacement. Portal 2 continues to provide its own filesystem and VPK support.

JPEG validation: the existing-header ABI/stdio/malformed-input integration
regression passes, as do all 203 upstream tests in the x86 RelWithDebInfo build.
Both game DLLs link successfully (`build/logs/cmake-jpeg-final.log`). The compiled
compatibility object has no `__iob_func` or `LegacyCrtFile` symbols. Removing the
unused MinHook archives plus replacing JPEG leaves 14 legacy archives; this
does not resolve the remaining engine adapters or the scene-authoring gap.

### Math library candidate (not deployed)

`portal2_mathlib` is an explicit, excluded-from-default-build candidate. Its
working sources are based on Valve Source SDK 2013 commit
`be57e3d01ac7d7aa6a2cacbfef187c0b46616db0`; untouched reference files and license
notices are retained under `src/third_party/valve-source-sdk-2013`.
`evidence/mathlib-source-provenance.json` records the imported file hashes.

The candidate compiles with VS 2022 against the current Portal 2 headers.
Changes account for the CPU-information reference return, signed SIMD masks,
header-inline functions, renamed light fields, and the SIMD frustum API. The
obsolete 3DNow selection path is excluded. No public layouts were changed.

This is not a usable replacement yet. `evidence/mathlib-symbol-coverage.json`
records 735 common symbols and 628 reference-only symbols. These counts include
compiler-generated inline/template symbols and are not an API completion score.
Known substantive gaps include box buoyancy, Cholesky/eigen solvers, expression calculation,
KDOP, plane fitting, polygon utilities and simplex. Existing modules also need
semantic comparison with Portal 2. Only the component validations below are established; whole-library numerical or gameplay equivalence is not claimed.

Rebuild explicitly with `cmake --build --preset windows-x86 --target portal2_mathlib`.
Use `tools/compare_library_symbols.py` with the reference and candidate archives
and a VS `dumpbin` path to regenerate coverage evidence. Before switching game
links, implement the required APIs and run numerical, layout and gameplay checks.
The game still links its previous math library; the legacy count remains 14.


Frustum implementation validation: `src/mathlib/frustum.cpp` implements the
six-plane API using Portal 2's two SIMD plane packets, including zeroed unused
lanes and cached sign/absolute-normal fields. Constructor, setters, getters and
culling evaluation order were checked against the reference archive's disassembly.
The source candidate and the reference archive both pass the same test executable
source: layout assertions, exact-contact boundaries, setter/getter round trips,
and 20,000 deterministic random cases checked against an independent eight-corner
geometry oracle. Both produce digest `4577bd54` for the packet bytes and results.
Evidence: `evidence/frustum-source-validation.json`.

Build the explicit `frustum_test` and `frustum_reference_test` targets to repeat.
These excluded migration tests are not added to the default build or deployment.
The source test needs no engine DLLs; the reference test resolves tier0 through
the Portal 2 `bin` directory on its process PATH. This does not modify the game.
The comparison validates the bundled reference archive on Windows x86, not all
retail platform ABIs or every mathlib function. NaN/infinity behavior and broader
game regressions remain outside this test's scope.


Fast trigonometry validation: `src/mathlib/fast_trig.cpp` supplies `FastSinCos`
and `FastCos` directly, using the reference polynomial/range reduction without
inline assembly, dispatch pointers or legacy archives. The standalone cosine
keeps its distinct rounding path. The file is compiled with strict floating-point
ordering; unsupported integer conversions are handled explicitly in C++.

The candidate x86, reference x86 and standalone candidate x64 executables produce
bit-for-bit identical results for 100,015 inputs, including signed zeros,
subnormals, extreme floats and nonfinite values. Finite inputs with magnitude
at most 1000 also pass an independent standard-library accuracy check (maximum
observed absolute error 0.000156879425, threshold 0.0003).
`evidence/fast-trig-source-validation.json` records hashes, results and limits.
The standalone project `tools/tests/math_primitives` builds and tests without
any engine headers or libraries; it was validated with VS 2022 x64. Its CMake
flags also disable reassociation/FMA for non-MSVC compilers, but those toolchains
have not yet been tested. This does not establish a 64-bit engine or full mathlib
ABI. Non-default floating-point environments remain unverified.

Explicit migration targets: `fast_trig_candidate_test` and
`fast_trig_reference_test`. Each accepts an optional output filename containing
input/sine/cosine/standalone-cosine binary32 records for differential comparison.
The candidate remains excluded from game links until the other math APIs and
behavioral checks are complete. Fourteen legacy dependencies still remain.


Lighting API validation: the candidate now implements the independently callable
spotlight reciprocal-spread update and brightness-distance query. The public
`VectorNormalize(Vector&)` entry point is also implemented. Both lighting test
executables pass 10,000 randomized attenuation-equation checks and edge cases.
Cone cosines, reciprocal spread and flags match the reference exactly. Distance
results have maximum scaled difference 1.191570733306928e-7 (threshold 1e-6), so
these are tolerance comparisons rather than bitwise equivalence. Zero and
3/-4/0 vector-normalization cases pass. See
`evidence/lightdesc-source-validation.json`; full SIMD lighting is still untested.

`tools/audit_mathlib_usage.py` reads standard and bigobj COFF undefined symbols
from existing built game objects, intersecting them with missing archive symbols.
Its output is `evidence/mathlib-game-usage.json`. Parser results were cross-checked
with VS dumpbin on client achievement_notification_panel and server gameinterface
objects (280 and 291 undefined symbols respectively). The initial scan covered 713
client and 612 server objects and identified seven distinct missing APIs used
directly by the game: AreBoundsValid, IsPointInBounds, Q_log2,
ConcatTransforms_Aligned, SetupMatrixAxisToAxisRot, and FourVectors'
CalcClosestPointOnLineSIMD and RotateManyBy. These entry points have now been implemented, as described below.
This is not a full SDK completeness audit: references originating in other static
libraries, unbuilt tools and other game consumers must also be addressed before
replacement. The source candidate is still not deployed; 14 legacy archives remain.


Geometry integration entry points are now supplied by the source candidate:
AreBoundsValid, IsPointInBounds, Q_log2, the correctly typed aligned matrix
composition, axis-to-axis rotation, four-vector output-array rotation and line
projection (including its parameter helper). `geometry_candidate_test` and
`geometry_reference_test` pass 10,000 randomized cases with independent checks
of axis mapping, matrix products and all four distinct SIMD lanes. Both also pass
bounds/log2 edges, zero-count rotation and the reference's antiparallel-axis
identity behavior. Maximum output scaled difference is 1.1920928955078125e-7;
see `evidence/geometry-source-validation.json` for coverage and remaining limits.

The refreshed COFF usage scan finds **zero missing math symbols directly referenced
by the existing built client/server objects**. This is a link-coverage milestone,
not SDK completion: archive-to-archive references, unbuilt consumers, the remaining
math APIs and full semantic equivalence still require work. The experimental server now links with the candidate (details below), but no
runtime test has been performed. Default game builds still use the old
archive and the legacy count remains 14. Next steps are a separate integration
link, resolving its library dependencies, then runtime regression validation;
full SDK API completion remains required even if those game checks pass.


Experimental integration linking is available with
`-DPORTAL2_EXPERIMENTAL_SOURCE_MATHLIB=ON`. It routes mathlib to the source target,
adds `/NODEFAULTLIB:mathlib.lib` to prevent implicit legacy fallback, and places
client/server DLL/PDB/import-library artifacts in `build/cmake/windows-x86/mathlib-integration`.
It does not stage them into the test mod. The option defaults to OFF and was reset
to OFF after this link check. The baseline outputs and running-mod files were not
replaced. `stage-mod` remains an explicit action and follows the configured targets.

The first integration links exposed eight client and two server transitive gaps.
Implemented QuaternionLn, QuaternionExp, QuaternionAverageExponential,
quat_identity, DecodeICE and g_SIMD_EveryOtherMask. Quaternion tests pass 5,000
normalized-input cases with optional weights, count-zero identity, count-one
copying, logarithm/exponential round trips and norm checks. Maximum absolute
difference from the reference is 4.76837158203125e-7 (threshold 2e-6).
ICE tests pass every length from 0 through 63, preserving incomplete trailing
blocks and buffer guards; a null key is a no-op. The new decoder uses an eight-byte
temporary instead of a buffer-sized stack allocation. The reference test supplies
only tier1's memcpy entry point using the CRT. Evidence is recorded in
`evidence/math-transitive-validation.json`.

The experimental **server.dll links successfully without the old math archive**.
The client now has four remaining link errors: the Camera_t overloads of
ComputeScreenSpacePosition, ComputeProjectionMatrix and ComputeViewMatrix, plus
DNoiseSIMD(FourVectors const&). See `build/logs/cmake-math-integration-client.log`.
These implementations, full remaining SDK APIs, and runtime regression checks
are still required. The legacy archive count remains 14; a successful server
link alone is not enough to mark mathlib replaced or claim gameplay equivalence.


Camera completion and integration check: `src/mathlib/camera.cpp` now implements
all six public view/projection/screen-position overloads. The fixed 3x4 alignment
matrix was verified from the reference camera object, and the 4x4 view path keeps
the reference's two-axis rotation construction. Projection uses horizontal FOV,
width/height aspect ratio, a negative view-z forward axis, and depth endpoints 0/1.
The overload returning an intermediate camera matrix retains the reference's
camera-to-world contents despite the historical parameter name in the header.

Both test executables pass 5,000 randomized cameras with view-origin, near/far
projection, overload-agreement, center-ray and off-axis screen checks against an
independent perspective equation. Candidate/reference matrices differ by at most
1.3216773974283935e-5 using abs(delta)/max(1,abs(reference)); screen positions differ
by at most 0.000701904296875 pixels. The comparisons use matrix tolerance 2e-5 and
absolute screen tolerance 0.001 pixel: relative error is unsuitable near the
zero-pixel screen edge. See `evidence/camera-source-validation.json` for limits.

The renewed experimental client link now reports only DNoiseSIMD(FourVectors const&)
as unresolved (`build/logs/cmake-math-integration-camera.log`). The experimental
option was restored OFF afterward; no DLLs were staged. Particle-noise semantics,
full remaining math APIs and gameplay regressions still need verification before
removing mathlib from the legacy dependency count.


Vector-noise and successful integration: DNoiseSIMD is a trilinearly interpolated
vector field, not the derivative of scalar NoiseSIMD. The three permutations
match the existing noisedata.h exactly. The missing fixed 256-vector sample table
is retained as decimal binary32 literals in noisevectors.h, with extraction
provenance/hashes in evidence/noise-vector-table-provenance.json. No binary code
is embedded and the implementation has no runtime dependency on the old archive.
Both overloads preserve the reference's coordinate quantization and x/y/z
interpolation order. 10,000 four-lane cases (120,000 output floats) are bit-for-bit
identical to the reference; lane-isolation, range and overload checks pass.
Evidence: evidence/noise-source-validation.json. CurlNoiseSIMD was subsequently
implemented and validated below; broader mathlib source completion remains required.

Both client.dll and server.dll now link with the source math candidate while
/NODEFAULTLIB:mathlib.lib prevents fallback. A 60-second isolated-mod boss-map
smoke test reached active rendering and LevelInitPostEntity without a debugger
crash; the choreography test passed. Log: build/logs/run-20261016-000002.txt.
Existing material/model and bone-access warnings remain. This does not establish
full gameplay equivalence. All four baseline DLL/PDB files were restored from
build/cmake/mathlib-smoke-backup and hash-verified afterward; no original game
files were replaced. evidence/mathlib-integration-smoke.json records link hashes,
runtime scope and restoration. Default configuration remains experimental math
OFF until the remaining SDK APIs and broader validation are addressed; audit count
remains 14 legacy archives rather than claiming full mathlib replacement.

### Build artifact verification

After every game build, inspect and report the modification times of both game DLLs.
For a clean rebuild, require each DLL to be newer than the build start and its previous
copy; a successful command alone is insufficient. For an incremental no-op, explicitly
report that the DLL was unchanged rather than claiming it was rebuilt. After staging,
compare SHA-256 hashes of both DLLs and their PDBs against the build outputs, and report
the timestamps in `game/portal2_native/bin`. Never copy into the Steam installation.


### Curl noise and Cholesky source implementations (2026-10-16)

`src/mathlib/curlnoise.cpp` implements CurlNoiseSIMD with the reference sample
translations, sequential rounding and component differences. The expanded noise
comparison covers 10,000 four-lane cases and 240,000 floats, all bitwise identical.
See `evidence/curlnoise-source-validation.json` and `build/logs/cmake-curlnoise.log`.

`src/mathlib/cholesky.cpp` supplies all six out-of-line Cholesky3x3_t methods:
Init, IsValid, FillLeft, FillRight, SolveLeft and SolveRight. The implementation
preserves clamped diagonal roots, minimum reciprocal denominator and conditioning
cutoff. Both candidate and reference pass 10,000 positive definite systems with
independent double-precision reconstruction and equation residual checks, plus
seven singular/indefinite/small-diagonal/identity cases. Across 420,063 compared
floats, maximum scaled difference is 1.3709068298339844e-6 (tolerance 2e-6).
See `evidence/cholesky-source-validation.json` and `build/logs/cmake-cholesky.log`.
These tests cover finite inputs and the default floating-point environment on
Windows x86; no other platform ABI is claimed. Current symbol inventory is 751
shared symbols, 612 reference-only, 84 candidate-only; this includes compiler
artifacts and is not an API completion percentage.

The user's clean game rebuild was separately published to the isolated mod with
experimental source math OFF. DLL times are October 16 00:12:41 (client) and
00:15:33 (server), local time. DLL/PDB hashes match the build outputs; evidence is
`evidence/game-rebuild-20261016.json`. The earlier pre-rebuild baseline is backed
up in `build/cmake/pre-rebuild-stage-20261016`. This published rebuild has not yet
received a gameplay test. The noise/Cholesky library work did not replace it.


### KDop bounding-volume source implementation (2026-10-16)

`src/mathlib/kdop.cpp` now supplies AddPointSet, CreateFromPointSet and all three
exported direction arrays. Init, union, intersection and emptiness operations
remain the existing public inline API. Direction literals round-trip the exact
reference bits, with extraction provenance in `evidence/kdop-directions-provenance.json`.
Projection addition order and SIMD min/max operand order preserve reference behavior.

Candidate and reference passed 10,000 point sets (0..33 points), comparing all
320,000 bound floats bit-for-bit. Independent double-precision projections,
incremental/union equivalence, zero/negative-count no-op updates, point containment,
disjoint bounds and empty intersections also pass. The tests exercise finite bounded
inputs on Windows x86; other platform ABIs and nonfinite input behavior are not
claimed. Results: `evidence/kdop-source-validation.json`; build log:
`build/logs/cmake-kdop.log`. Updated symbol inventory: 757 common, 606 reference-only,
84 candidate-only (including compiler artifacts; not an API completion percentage).

The isolated test-mod DLL/PDB timestamps and hashes were checked against the
October 16 rebuild manifest and remain unchanged. No game DLL rebuild or staging
was needed for this excluded candidate library target.


### Plane fitting source implementation (2026-10-16)

`src/mathlib/planefit.cpp` and the new public `mathlib/planefit.h` implement the
three axis-dependent least-squares fits and their template instantiations. They
preserve the reference output clearing, minimum point count, determinant cutoff,
axis swapping, normal orientation and extended-precision intercept calculation.
The routines minimize residuals in the selected coordinate, not orthogonal distance.

Both libraries pass 30,000 exact/noisy fits checked against independent centered
regression in double precision. Maximum scaled reference difference across 120,075
floats is 6.586313247680664e-6, below 2e-5. Degenerate-input output clearing passes;
all tested determinant-boundary outputs match byte-for-byte. Evidence:
`evidence/planefit-source-validation.json`; build log: `build/logs/cmake-planefit.log`.
Large translated coordinates, nonfinite inputs and other platform ABIs remain
outside this validation scope. No test-mod game DLLs were replaced for this
candidate-library addition.


### Geometry measures and line clipping (2026-10-16)

`src/mathlib/geometry_measure.cpp` adds TriangleArea, TetrahedronVolume,
ClipLineSegmentToPlane and ComputeSquaredError. The plane-fit public header now
also declares the squared-error API. Rejected segments use vec3_invalid; boundary
points stay on the retained side. Source preserves the reference arithmetic order
where observed, including the unrolled squared-error dot products.

Both candidate and reference pass 10,000 cases per API against independent double
geometry calculations, plus unit-simplex, degenerate, empty and boundary cases.
A nearly flat tetrahedron exposed cancellation in the reference volume calculation;
the volume oracle uses a bound based on the absolute determinant terms instead
of only the small final volume. Maximum scaled reference differences are
7.52e-7 (area), 3.24e-5 (volume), 2.62e-6 (squared error), 3.82e-6 (clipping).
Evidence and exact tolerances: `evidence/geometry-measure-source-validation.json`.
Build log: `build/logs/cmake-geometry-measure.log`. These are finite bounded-input
Windows x86 tests, not broader platform or gameplay validation. Quadric error
methods were inspected and already have source implementations inline in the
public header; absence of their standalone archive symbols is not a missing API.


### Plane-array frustum generators (2026-10-16)

`src/mathlib/frustum_generate.cpp` supplies the missing VPlane-array perspective
overload and orthographic generator. It preserves plane ordering, inward normals,
camera-relative distances and the reference normalization epsilon. The existing
Frustum_t implementation remains available.

Both candidates and reference pass 5,000 varied camera poses (yaw/pitch/roll),
asymmetric orthographic boxes, varied perspective fields of view, interior grids
and exterior points beyond every face. All normals pass unit-length checks.
Across 240,000 compared floats, maximum scaled difference is 1.9538267324744455e-5
(tolerance 2.5e-5); maximum absolute difference is 6.103515625e-5. Evidence:
`evidence/frustum-generate-source-validation.json`; build log:
`build/logs/cmake-frustum-generate.log`. Inputs use orthonormal camera bases and
valid finite projection parameters; this does not validate other platform ABIs.
No game DLLs were rebuilt or staged for this candidate-library addition.


### Restored vector-transform entry points (2026-10-16)

`src/mathlib/vector_transform.cpp` supplies VectorTransformSSE and VectorRotateSSE
as standard C++ functions; declarations are now available in public mathlib.h.
The disabled assembly implementations and disabled private declarations were
removed. The contract remains three float components, no 16-byte alignment
requirement, and nonoverlapping input/output buffers.

Compiler inspection found that MSVC `/arch:SSE /fp:strict` generated x87 extended
intermediates for these expressions. This file uses `/arch:SSE2 /fp:strict` to
preserve reference single-precision arithmetic without inline assembly. Candidate
and reference now match all 60,000 output floats exactly over 10,000 matrices.
Both pass independent double-precision product checks and guarded buffers placed
directly before inaccessible pages, detecting fourth-float overreads/writes.
Identity/translation checks and leading write canaries also pass. Evidence:
`evidence/vector-transform-source-validation.json`; log:
`build/logs/cmake-vector-transform.log`. Other platform ABIs remain unverified.
These candidate-library tests did not rebuild or replace game DLLs.


### Tileable sparse noise and wrap safety (2026-10-16)

The missing TileableSparseConvolutionNoise callback API is declared in noise.h
and shares the source sparse-noise implementation. The reference tileable and
ordinary callback functions have identical 147-line disassemblies. Inspection
also identified an unchecked perm_a[ix] lookup: neighboring X cells can be -1
or 256 despite the table containing only 256 elements. The shared source now
masks that neighbor index. This intentionally corrects undefined reference
behavior; the migration does not emulate an out-of-bounds table read.

Candidate/reference comparison uses 10,000 defined interior points and three
callbacks (30,000 outputs), with maximum absolute difference
2.384185791015625e-7 (tolerance 5e-7). Source-only tests verify exact period-256
translations and seam continuity for all three axes, six seam coordinates and
three callbacks. Evidence: `evidence/sparse-noise-source-validation.json`;
log: `build/logs/cmake-sparse-noise.log`. Undefined reference seam behavior is
excluded from numerical equivalence claims. No game DLLs were staged.


### Repeatable library validation (2026-10-16)

Repeated math-test definitions were consolidated into `cmake/MathlibTests.cmake`.
The explicit `mathlib-validation-build` target builds all 14 candidate/reference
pairs; none of the oracle binaries are part of the default SDK/game outputs.
Run:

```powershell
cmake --preset windows-x86 "-DPORTAL2_TEST_RUNTIME_DIR=D:/SteamLibrary/steamapps/common/Portal 2/bin"
cmake --build --preset windows-x86 --target mathlib-validation-build
ctest --test-dir build/cmake/windows-x86 -C RelWithDebInfo -L mathlib --output-on-failure
```

`tools/tests/compare_math_outputs.py` runs both programs in fresh UUID directories
under the build's `mathlib-test-results`, preserves outputs/logs, rejects unexpected
lengths/nonfinite values, and enforces each component's established exact or numeric
comparison profile. Camera screen coordinates use absolute pixel tolerance;
lighting flags/cone values and plane-fit boundary records remain exact. Frustum
packet tests require the known culling digest. Binary timestamps are printed.

All 14 comparisons pass together after rebuilding. The comparator also rejected
39 injected truncation/value/NaN corruptions across its 13 binary profiles.
Evidence: `evidence/mathlib-validation-suite.json` and the referenced JUnit report.
The first attempt hit Windows temporary-folder permissions; retained build-local
run directories fixed this without relaxing comparison checks. Game DLL/PDB
hashes and timestamps remain unchanged from the October 16 clean rebuild.

### Orientation helpers (2026-10-16)

`src/mathlib/orientation.cpp` implements `VectorPerpendicularToVector` and
`QuaternionLookAt` in source. The latter uses +Y as forward and +Z as projected
up. Single-precision evaluation and the reference's trace-based degenerate
behavior are preserved, with strict floating-point/SSE2 compilation on Windows.
No adapter or legacy archive is used by these implementations.

The candidate/reference test covers 10,000 unit directions, seven zero/axis
directions and 49 look-at edge pairs. All 280,868 output bytes match exactly.
Independent checks cover perpendicularity, length and quaternion-rotated basis
directions; geometric basis checks exclude ill-conditioned half-turn conversion
and nearly parallel up vectors, which remain covered by the reference comparison.
All 15 math comparisons pass after rebuilding the suite. Evidence and exact
artifact timestamps/hashes: `evidence/orientation-source-validation.json`.
The symbol inventory is now 778 common / 585 reference-only / 85 candidate-only;
these include compiler-generated symbols and are not an API completion percentage.
The game DLL/PDB hashes and timestamps remain at the October 16 clean-build
baseline. No runtime or additional-platform compatibility is claimed for this step.

### SOA vector-matrix conversion (2026-10-16)

`src/mathlib/simdvectormatrix_soa.cpp` fills the missing
`CSIMDVectorMatrix::CreateFromCSOAAttributes` method. It copies the first slice's
three selected scalar attributes into FourVectors, retaining stored padding lanes.
It uses inline container accessors and has no tier1 archive calls of its own.

Tests cover widths 1..65 and heights 1..9 (585 shapes), three attribute orders
including repeated fields, two input slices, storage reuse/resizing and an empty
source. Independent element checks and all 3,635,280 output bytes agree with the
reference. The standalone reference initially faulted with default CRT allocation;
both test binaries now use the game's `memoverride.cpp` for aligned storage.
Legacy tier1 is used only to allocate the test source containers and remains a
separate migration dependency. All 16 math comparisons pass after rebuilding.
Evidence: `evidence/simd-matrix-soa-source-validation.json`, including timestamps,
hashes and the JUnit report. Symbol inventory: 783 common / 580 reference-only /
85 candidate-only (includes inline/compiler symbols, not an API percentage).
Game DLL/PDB timestamps and hashes remain unchanged; no game deployment was made.

### Symmetric eigensolver (2026-10-16)

Added `src/mathlib/eigen.cpp` and public `mathlib/eigen.h` for `Diagonalizer`.
It returns an eigenvector quaternion and unsorted eigenvalues for the symmetric
3x3 portion of a matrix, ignoring translation. Its 24-iteration Jacobi rotation,
pivot tie order and single-precision stop conditions follow the reference archive.

Across 10,000 symmetric matrices (including zero and repeated diagonal spectra),
the isolated new algorithm linked to reference primitives matches all output bytes.
The all-source math build passes independent quaternion-norm and double-precision
eigenpair residual checks. Existing source math primitives produce small numerical
differences: maximum quaternion component difference 7.239e-5; maximum scaled
eigenvalue difference 1.830e-5. The separate full-source comparison permits 1e-4
absolute quaternion error and 2e-5 scaled eigenvalue error; the isolation comparison
remains bit-exact. No claims cover nonsymmetric, nonfinite or extreme-scale inputs.

All 18 math comparisons pass after rebuilding. Evidence with binary hashes and
timestamps: `evidence/eigen-source-validation.json`. Symbol inventory is now
785 common / 578 reference-only / 85 candidate-only; compiler-generated symbols
remain included. Game DLL/PDB timestamps and hashes were checked unchanged.

### Polygon geometry and test crash reporting (2026-10-16)

Added source implementations and public declarations for all three `IsConcave`
overloads and `IsPointInPolygonPrism`. Preserve winding conventions, unnormalized
side-plane tolerance, signed distance on success, and untouched distance on failure.
10,000 rotated/translated polygon cases pass reference boolean comparisons and
bounded distance comparisons, with independent double turn and 2D half-plane
checks plus explicit vertex/tolerance boundaries. The prism contract requires a
convex planar polygon of at least three vertices. Evidence:
`evidence/polygon-source-validation.json`.

The legacy polygon object dragged in an unrelated `_V_memmove` reference; linking
old tier1 instead introduced obsolete debug imports. A test-only standard memmove
implementation supplies the real operation without those imports. It is absent
from the candidate library and game. All 19 math comparisons now pass.

Following a user report of a reference-test crash dialog, the runner now sets
process-local Windows error-mode flags inherited by its tests and saves numeric
failure codes next to stdout/stderr. It changes no machine-wide or game settings.
An inherited-mode and injected-exit-code check verified that a 0xc0000005 result
is retained as a failure; this is not a native exception test. Evidence:
`evidence/math-test-crash-reporting.json`. No stale test/crash-reporter process was
found. Close test-owned error windows if they appear, as requested by the user.
Game DLL/PDB timestamps and hashes remain unchanged.

### Scalar buoyancy (2026-10-16)

Added `GetPyramidBuoyancy` and `GetBoxBuoyancy` in `src/mathlib/box_buoyancy.cpp`,
with public contracts in `mathlib/box_buoyancy.h`. Face polygons are clipped at
z=0 and integrated as signed tetrahedra. Outputs retain first volume moments in
XYZ and volume in W; XYZ is not a normalized center. Box inputs are right-handed
half-edge vectors followed by the center.

10,000 oriented boxes produce 320,000 bytes identical to the original scalar
library. Independent tests check volume bounds, 1,000 axis-aligned analytic cuts,
full/dry integrals and five exact water-plane contact configurations. All 20 math
comparisons pass. Evidence, timestamps and hashes:
`evidence/box-buoyancy-source-validation.json`. SIMD buoyancy entry points remain
missing and are not claimed covered. No game DLLs were rebuilt or staged; their
timestamps and hashes remain at the October 16 clean-build baseline. No gameplay,
additional-platform or extreme/nonfinite-input validation is claimed.

### SIMD buoyancy (2026-10-16)

Added `GetBoxBuoyancy3x4` and `GetBoxBuoyancy4x3` in
`src/mathlib/box_buoyancy_simd.cpp`. Face triangles are integrated together in
SIMD lanes after polygon clipping. This is a source geometry implementation, not
a call through the old library. The reference probe established that SIMD output
is [X first moment, Y first moment, 0, volume]; unlike the scalar API it does not
return a Z moment. Public declarations document both packed layouts.

Tests cover 10,000 boxes, full three-axis rotations, varied extents, 1,000
axis-aligned cases and exact water-plane contacts. Both layouts agree byte for
byte within each implementation, ignored W input lanes are tested, and output Z
is zero. Maximum scaled difference from the reference is 3.3141e-5 against a
1e-4 bound; the source and original analytic SIMD algorithms are not bit-identical.
All 21 math comparisons pass. Evidence and artifact timestamps/hashes:
`evidence/box-buoyancy-simd-source-validation.json`.

Performance parity is not benchmarked. Extreme inputs, arbitrary skewed bases,
gameplay and other platform ABIs remain unverified. Game DLL/PDB timestamps and
hashes remain unchanged. Symbol inventory: 797 common / 566 reference-only /
87 candidate-only, including compiler artifacts rather than only public APIs.

### Simplex linear programming (2026-10-16)

Added the source `CSimplex` API in `mathlib/simplex.h` and `src/mathlib/simplex.cpp`.
The dictionary pivot algorithm, entry points, numeric states and 32-byte Windows
x86 layout come from the archived library disassembly. Descriptive enum and field
names are new; no PDB class definition was available. The solver maximizes c*x
under A*x <= b and x >= 0, and reports the negative objective as the original does.

Corrected two archive defects: its solution allocation reserves only n+1 floats
but accesses n+m+1, and its gather step leaves nonbasic slack values stale. The
reference test enlarges only its owned buffers before calling original methods;
it does not replace the solver algorithm. The source clears every solution cell.
One thousand bounded problems and four state cases match reference results in
all 16,048 output bytes. Independent vertex enumeration verifies optima and
feasibility; source-only residual checks verify slacks. Additional source tests
cover 1..64 variables with twice as many constraints, negative bounds, split
phases, reuse, numerical pivot failure, invalid dimensions and empty problems.

All 22 math tests pass. Evidence, rebuilt archive/test timestamps and hashes are
in `evidence/simplex-source-validation.json`. Deployed game DLL/PDB timestamps and
hashes are unchanged. This is candidate-library validation, not gameplay or new
platform validation. Diagnostic print formatting is not byte-for-byte compatible;
ill-conditioned and nonfinite inputs are not exhaustively validated. Symbol
inventory is 831 common / 532 reference-only / 169 candidate-only, including
compiler-generated symbols, not a public API completion percentage.

### Native convex bounds (2026-10-16)

Added `FindConvexShapeLooseAABB(const fltx4*, int, Vector*, Vector*)` in
`src/mathlib/convex_bounds.cpp`, declared in `mathlib/convex_bounds.h`. Portal 2
generates each initial face from its expanded plane as well as clipping against
expanded planes; the older float-pointer routine used unexpanded initial faces.
The new implementation retains the 100-unit plane expansion and 100000-unit
initial quad half-scale, with two reusable heap buffers instead of retaining all
polygons in repeated stack allocations. It directly implements the native API.

Tests cover 1,100 boxes and regular prisms, rotations, duplicate planes, optional
outputs and failed intersections. Independent expanded-shape formulas check the
geometry within 0.15 units, allowing finite-quad clipping cancellation. With
identical shared math primitives, all 26,400 output bytes match the reference.
The all-source pipeline has maximum absolute difference 0.02301025390625 units,
within a 0.05-unit reference bound. All 24 math tests pass. Evidence and rebuilt
artifact timestamps/hashes: `evidence/convex-bounds-source-validation.json`.

The old float-pointer polyhedron generator remains to migrate; this native API
addition does not claim the entire polyhedron implementation is migrated. No
gameplay or other-platform validation was performed. The deployed game DLL/PDB
timestamps and hashes remain unchanged. Symbol inventory is 832 common / 531
reference-only / 242 candidate-only, including compiler and template symbols.

### Polyhedron bounds integration (2026-10-16)

Removed the old float-pointer loose-bounds routine. `GeneratePolyhedronFromPlanes`
now constructs native `fltx4` inward-facing planes and calls the verified Portal 2
bounds implementation. Public generator input remains the original float-pointer
signature; no binary adapter is involved. Existing linked clipping internals
remain and are not claimed fully migrated.

Added 200 generated oriented boxes and 200 clipped halves, checking analytic
centers and volumes, index ranges, polygon edge connectivity, exactly two incident
faces per edge, and ordinary/temporary result allocation. Candidate and reference
counts agree exactly; maximum position difference is 0.00017547607421875 units
and maximum scaled volume difference is 4.25970853108211e-6. Test limits are 0.05
units and 0.002 scaled volume. The edge traversal check was corrected against both
implementations: the selected endpoint is the end of the directed polygon edge.
Both test variants provide real `_V_memmove` semantics through test-only support;
no geometry is supplied by that fixture.

All 25 math tests pass. Artifact timestamps/hashes and scope are recorded in
`evidence/polyhedron-source-validation.json`. Game DLLs/PDBs remain unchanged;
the experimental source-math game option remains OFF. Arbitrary convex and
degenerate shapes, gameplay, and additional platform ABIs remain unverified.

### Polyhedron grid rounding (2026-10-16)

Added the recovered `PolyhedronFloatStandardize` entry point. The archive's
`_kfPointRounding` constant is 0x36000000 (1/524288); the out-of-line function
evaluates `floor(input*524288+0.5)/524288` with extended intermediates. The source
uses double intermediates to preserve float boundary values before floor.

All 400,000 output bytes match the reference for 60,000 midpoint/adjacent values
and 40,000 finite float bit patterns. Independent checks cover grid membership,
half-grid error, idempotence and ties toward positive infinity. All 26 math tests
pass. Evidence and rebuilt timestamps/hashes are recorded in
`evidence/polyhedron-rounding-source-validation.json`. Game DLLs/PDBs are unchanged.

This validates the standalone entry point only. The reference's inlined geometry
rounding uses float intermediates, so replacing those expressions with this helper
would not automatically preserve behavior. Clipping integration remains pending;
NaN/infinity, additional ABIs and gameplay are not claimed validated.

### Native clipping planes and grid integration (2026-10-16)

`ClipLinkedGeometry` and both source callers now use packed `fltx4` planes.
The public generator/clipper float-array signatures remain as in the reference.
Initial bounds, working planes and new intersection vertices now use the native
inline float-precision grid rounding. This is separate from the exported
extended-precision rounding helper. Point-plane distance accumulation follows
the reference order `(x+y-distance)+z`; this source compiles with strict SSE2
arithmetic. The older pointer-linked geometry allocator/layout still remains.

Expanded tests include 200 oriented boxes, 200 clipped halves, 40 tetrahedra,
40 diagonal-cut triangular prisms, empty/no-op clips and temporary result memory.
Checks cover analytic centers/volumes, Euler characteristic, edge connectivity,
index ranges and edge incidence. Counts agree exactly. Maximum reference position
difference is 0.00030517578125 units; maximum scaled volume difference is
1.6227620779772675e-5, within existing 0.05/0.002 limits. Results are not bitwise
identical. All 26 math tests pass. Evidence, artifact times and hashes:
`evidence/native-clipping-source-validation.json`.

The source archive and affected test executables were rebuilt. The reference test
was already current after its expanded fixture build. Deployed game DLL/PDB
timestamps/hashes are unchanged; source-math game integration remains OFF.
This does not prove exhaustive inline float behavior, arbitrary degenerate hulls,
complete polyhedron migration, gameplay parity or additional platform support.

### Source ray-tracing candidate (2026-10-16)

Imported Valve's `raytrace.cpp`, `trace2.cpp`, `trace3.cpp` and VPC manifest from
the existing pinned public SDK revision, retaining pristine copies and license.
Provenance: `evidence/raytrace-source-provenance.json`. The new EXCLUDE_FROM_ALL
`portal2_raytrace` target builds the first two files against the Portal 2 header.
Added the native culling template/dispatch and ray-stream cull-mode parameters;
front culling retains positive direction-dot-normal and back culling negative,
as verified in the archived library disassembly. Removed unused authoring includes
and replaced unqualified min/max with standard functions.

`raytrace-validation-build` builds independent candidate and reference tests.
12,000 ray results across a 32-triangle planar scene agree in all 240,000 output
bytes. Tests independently check hits/misses, distance, normals, mixed-sign ray
bundles and all three cull modes. The shared comparison runner now permits a
separate reference runtime. Configure `PORTAL2_RAYTRACE_REFERENCE_RUNTIME_DIR` to
a compatible 32-bit SDK bin directory. Locally it is the installed Source SDK
Base 2013 Singleplayer bin; the candidate uses retail Portal 2. The old oracle's
tier1 archive requests `AssertValidStringPtr`, absent from the Portal 2 runtime.
The downloaded pinned devtools DLLs are 64-bit and are not used. No shim was added.

All 27 math/raytrace tests pass; the raytrace test also passed after strengthening
comparison to bitwise equality. Evidence, timestamps/hashes and runtime provenance:
`evidence/raytrace-source-validation.json`. Game DLLs/PDBs remain unchanged.

This is not a replacement of the game dependency yet. Missing public methods:
BSP face/loading APIs, serialization size/write/read, and triangle vertex
extraction. `trace3.cpp` still needs BSP authoring dependencies. Streams,
transparency callbacks, skip IDs, finite endpoints, varied meshes and lighting
need further tests. The audit still reports 14 legacy archives and both game
adapters. No gameplay or new-platform support is claimed.

### Native raytrace triangle reconstruction and serialization size (2026-10-16)

Added `CacheOptimizedTriangle::ExtractVerticesFromIntersectionFormat`, preserving
native projection and arithmetic ordering. 10,000 intersection records match
360,000 reference bytes exactly, with independent plane/edge checks. Another
1,000 generated triangles round-trip through intersection format for all three
projection axes and both windings. Invalid/degenerate records are not covered.

Added `RayTracingEnvironment::GetSerializationNumBytes`: 48-byte header,
8-byte nodes, 48-byte triangles, 4-byte indices and optional 12-byte colors.
8,000 reference comparisons agree bitwise, including separate color counts,
unknown flag bits, empty arrays and block boundaries. Materials and lights do
not contribute. This does not implement or validate serialization read/write.

All 29 math/raytrace CTests pass. Evidence with timestamps, hashes, comparison
outputs and unchanged staged game artifacts: `evidence/raytrace-vertices-source-validation.json`
and `evidence/raytrace-size-source-validation.json`. The source archive was rebuilt;
game DLLs/PDBs were not changed. Symbol inventory is now 220 common, 251
reference-only and 18 candidate-only symbols; these are not API completion counts.

Still missing: serialization write/read and BSP face/loading APIs, broader
raytrace behavioral tests, game integration, remaining legacy libraries and
adapter removal. Existing memoverride CRT accessor recursion warnings remain
unresolved outside tested paths. No new platform or gameplay support is claimed.

### Native raytrace serialization writer (2026-10-16)

Implemented `RayTracingEnvironment::Serialize` with native version-1 header,
node/triangle/index/color order and buffer-controlled endian conversion. Triangle
IDs are numerically converted to floats, as in the archived implementation;
the unused triangle byte is written as zero. Optional colors and unknown header
flag bits are retained consistently with the native writer.

80 comparisons cover both endian orders, optional colors, mixed leaf/split
nodes, bounds, large signed IDs, all triangle fields and index arrays. Each
result agrees with an independent byte encoder and the archive. All 30 library
CTests pass. Evidence: `evidence/raytrace-serialize-source-validation.json`.
The source archive/executables were rebuilt and timestamps/hashes recorded;
all four staged game DLL/PDB timestamps and hashes remain unchanged.

This test uses the real legacy tier1 CUtlBuffer on both sides and runs both
variants on the historical SDK runtime required by that archive. This is an
explicit remaining dependency, not an adapter or a claim of source-only tier1.
Deserialization, BSP authoring, text-buffer behavior, failed writes, game
integration, remaining archives and adapters still need work.

### Native raytrace deserialization (2026-10-16)

Implemented `UnSerialize` alongside the writer. It restores bounds, nodes,
intersection triangles, indices and colors. Header version/flags are consumed
without overwriting destination environment flags, matching native behavior.
Materials/lights and reserved triangle padding remain unchanged. IDs use numeric
float-to-integer conversion.

The existing 80 serialization cases now also read independently encoded bytes
into prepopulated scenes, verify retained state and array resizing, and check
byte-exact reserialization. Another 800 rays through a serialized/restored
planar scene agree with the original and independent hit/distance expectations.
All 30 library tests pass. Artifact timestamps/hashes and unchanged staged
game DLL/PDB checks are in `evidence/raytrace-deserialize-source-validation.json`.
Symbol inventory: 295 common, 176 reference-only, 21 candidate-only (not an API
completion measure).

Malformed/truncated/count-overflow/text inputs remain unvalidated. This is still
a candidate using legacy tier1 buffer support in its serialization tests, not
a fully source-built replacement deployed to the game. BSP authoring, broader
raytrace tests, other archives and adapter removal remain outstanding.

### Native ray streams verified (2026-10-16)

Added `raytrace_stream` to the aggregate build and reference CTests. All 5,376
results agree bit-for-bit (129,024 bytes). The test covers eight sign groups,
three cull modes, zero through seven rays per group, partial/full batches,
stream reuse, repeated empty finishes and ray lengths. Independent planar
hit/miss, distance and normal checks complement the archive comparison.

The initial short-ray endpoint assumption was disproven by running the archive:
a short ray from (0,0,-6) to (-0.75,-1,-3) can report a hit at distance 6.5
when bundled with longer rays. The triangle leaf path has no individual TMax
hit test. Short-ray outputs remain in the exact reference comparison; this SDK
does not claim strict endpoint clipping for this API. No production code was
changed to hide that native behavior.

All 31 math/raytrace tests pass. Evidence and timestamps/hashes:
`evidence/raytrace-stream-source-validation.json`. New test executables were
rebuilt; the source library needed no rebuild and all four staged game DLL/PDB
artifacts remain unchanged. Broader mesh/callback/lighting coverage, BSP and
buffer integration, remaining legacy libraries and adapter removal are pending.

### Source tier1 buffer boundary (2026-10-16)

Imported eight official tier1 source files at the existing pinned Valve SDK
revision, preserving pristine copies and license. Provenance:
`evidence/tier1-buffer-source-provenance.json`. The EXCLUDE_FROM_ALL
`portal2_tier1_buffer` target currently builds utlbuffer.cpp and byteswap.cpp.
Implementation uses the native GetString(char*,int) declaration and scalar
datamap field offsets; newer Swap overloads absent from the header were omitted.
Direct GetString and datamap swapping parity tests are still required.

The raytrace serialization candidate now links the source buffer first. Its
link map confirms CUtlBuffer constructors and operations come from the new
archive. 80 binary format cases and 800 restored-scene ray checks pass against
the archived implementation. All 31 library tests pass. Evidence including
timestamps/hashes and link map: `evidence/tier1-buffer-source-validation.json`.

This is not a complete tier1 replacement: legacy string helpers still resolve
from tier1 and require the historical runtime in this test. Additional imported
string sources are not compiled yet. Text/delimited I/O, overflow behavior and
datamap field swapping need direct tests. Game DLL/PDB hashes and timestamps
remain unchanged; no dependency count reduction or new-platform claim is made.

### Direct buffer behavior validation (2026-10-16)

Added `tier1-buffer-validation-build` and the `tier1_buffer` reference CTest.
8,576 cases cover binary/text strings of lengths 1..64 with capacities 0..66.
The 2,812,928 comparison bytes agree exactly: decoded strings, output guard
bytes, cursor positions and validity. Independent checks verify truncation,
consumption of the next token, default unbounded reading and seek-to-start.
Another 1,000 integer/float pairs per endian order exercise growth, exact
round-trips, read overflow and seek recovery. Link maps prove the candidate
uses source CUtlBuffer and the reference uses the archived implementation.

All 32 library tests pass. Evidence with executable timestamps/hashes and
unchanged staged game DLL/PDB checks: `evidence/tier1-buffer-direct-validation.json`.
No production source changed this step, so the library archive legitimately
retains its previous timestamp. Quoted strings, embedded datamap swapping,
external-buffer write overflow and malformed inputs still need validation.
The remaining legacy string dependencies and wider SDK migration remain open.

### Source string dependencies and retail runtime (2026-10-16)

The newer pinned SDK string class has a different layout. Imported official
2015 single-player `strtools.cpp` and `utlstring.cpp` at revision
0d8dceea4310fde5706b3ce1c70609d72a38efdf, retaining pristine copies/provenance.
That branch uses the native header's CUtlBinaryBlock-backed string layout.
The multiplayer variant was inspected but is not used. The source target now
also compiles characterset and generichash. Newer Unicode/utlbinaryblock imports
remain uncompiled.

Matched native function parameters (removed old file/line arguments), two-argument
RemoveDotSlashes, and native underscored string entry points. Omitted methods
absent from the native header and newer date-format helpers. Old imported
pointer-validator calls became null assertions, avoiding an unavailable runtime
entry point. Added CRT-backed case-insensitive comparison entry points; direct
locale/magnitude parity testing remains necessary before broader use.

Both buffer and raytrace serialization candidates now link without legacy
tier1 and run on retail Portal 2's runtime. Link maps show source strtools and
no legacy tier1 objects. All 32 library tests pass, including exact buffer and
serialization comparisons. Evidence: `evidence/tier1-source-strings-validation.json`.
New archive/executable timestamps and hashes are recorded. The four staged game
DLL/PDB artifacts are unchanged. This removes a tested-path dependency, not the
whole tier1 game dependency; full utilities, CUtlString behavior, remaining
libraries and adapters still require migration/validation.

### Native string comparison fixes (2026-10-16)

Direct tests found a recursive non-ASCII fallback caused by the platform
stricmp macro and real semantic mismatches in imported/CRT comparisons.
Replaced those algorithms in `string_compare.cpp` using archived disassembly
and output comparisons: unbounded case-insensitive comparison uses unsigned
bytes, ASCII lowercase folding and a byte-difference return, with the native
right-string terminator rule. Bounded comparisons use signed byte ordering,
ASCII uppercase folding where applicable, and -1/0/1. Explicit signedness
avoids platform char-default dependence. Nonpositive bounds return zero
without decrementing INT_MIN. No tolerance was relaxed.

65,536 byte pairs through six APIs agree in all 1,572,864 output bytes.
Independent checks cover zero/negative counts and overlapping memory moves
in both directions, fill/copy/compare and guards. All 33 library tests pass.
Evidence: `evidence/tier1-native-comparison-validation.json`, including rebuilt
archive/test timestamps and hashes. Staged game DLLs/PDBs remain unchanged.
Formatting, path utilities, CUtlString behavior and datamap swaps still need
direct coverage; wider tier1, remaining libraries and adapters remain open.

### Native CUtlString operations (2026-10-16)

Added the missing Clear method, matching the native length reset without
freeing storage. Corrected SetDirect to native semantics: reserve nChars+1,
copy nChars via the binary block and terminate at nChars. The stored length
is nChars, so Length reports nChars-1 for positive input. This unusual behavior
is confirmed by archived disassembly and runtime tests, not inferred from
what a modern string API should do. Native negative-index modulo wrapping also
makes Right(length) empty; the test records that behavior.

768 construction/copy/assignment/direct-copy/append/format/substring/replace
results agree in all 396,288 output bytes, with independent expected contents
and metadata. Clear, Purge, copy independence and trailing-slash removal pass.
All 34 library tests pass. Evidence: `evidence/tier1-utlstring-validation.json`,
including rebuilt archive/executable timestamps and hashes. Staged game DLL/PDB
artifacts remain unchanged. Empty negative-index slicing, external buffers,
self-aliasing append, arbitrary formats and path methods remain unvalidated.
Full tier1 and wider SDK migration are still unfinished.

### Source CRC32 and MD5 (2026-10-16)

Added pinned official checksum sources to the tier1 candidate, retaining
pristine files and provenance in `evidence/tier1-checksum-source-provenance.json`.
Omitted newer MD5Value_t APIs absent from the native header. PseudoRandom reads
its four digest bytes with memcpy instead of an unaligned typed pointer.
CRC32_t retains its Windows ABI type and has a 32-bit static assertion.

4,096 cases cover lengths 0..1023 and four alignment offsets, exact CRC/MD5
outputs, table wrapping, pseudo-random seeds and incremental updates. All
458,752 output bytes match the archive. Standard vectors and an independent
CRC polynomial loop pass; Python hashlib/zlib independently verify every
record, including pseudo-random digest bytes. All 35 library tests pass.
Evidence/timestamps/hashes: `evidence/tier1-checksum-validation.json`. The new
archive and test executables were rebuilt; staged game DLL/PDB files remain
unchanged. CRC's unsigned-long ABI and word loads still need platform-specific
treatment before LP64 or strict-alignment support. Full tier1, other archives
and adapter removal remain outstanding.


### Native bit-buffer source candidate (2026-10-16)

Compiled bitbuf.cpp and the formerly disabled newbitbuf.cpp from the pinned
Valve source in evidence/tier1-bitbuf-source-provenance.json. Kept Portal 2
headers unchanged: old_bf_read is distinct from the native CBitRead-based
bf_read; coordinate precision uses EBitCoordType; Win32 long symbol types
are retained. Removed imported methods absent from this API. Fixed byte-
versus-word buffer indexing and implemented native scalar reader entry points.

The new tier1_bitbuf test independently packs every width 1..32 across all
starting offsets 0..31, exercises both writers/readers and peeking, then checks
unaligned bulk writes, coordinates, all three MP precision modes and strings.
2,097,152 standard-writer comparison bytes match the archive exactly. Source
CBitWrite additionally matches the independently checked standard output.
The archive itself fails that latter assertion: its coordinate flags take the
low bit of the integer/fraction, and partial-byte writes may spill high bits
across a word boundary. The source normalizes presence flags and masks the
partial byte. These are intentional correctness changes, not claimed parity
for the affected archived CBitWrite methods. Reference tests still compare all
standard output; only corrected-fast-writer assertions are source-only.

All 36 selected library tests pass. Evidence, executable/archive timestamps,
map and output hashes: evidence/tier1-bitbuf-validation.json. Candidate links
no old tier1 objects. Staged client/server DLLs and PDBs are unchanged.
Still pending: variable-bit native entry points, cell-coordinate/wide-string
methods, overflow and signed/normal/vector/angle coverage, excision, full tier1
replacement and game integration. This remains a candidate library. Win32
long-width validation does not establish additional platform support.


### Native variable-bit and cell-coordinate APIs (2026-10-16)

Implemented bf_write::WriteUBitVar, old_bf_read::ReadUBitVar, cell-coordinate
read/write methods on both implementations, and both wide-string readers.
Native archive disassembly established the 6/10/14/34-bit integer scheme,
3/5-bit cell fractions and integral mode, and UTF-16 string termination rules.
Headers and public layouts remain unchanged.

Added 4,096 integer/cell-coordinate cases and 640 wide-string cases. Tests cover
encoding thresholds, all 32 starting offsets, cell widths 1..16, precision
modes, UTF-16 high-bit/surrogate units, newline mode, truncated output buffers,
guards and the next field after reading. All 4,194,304 comparison bytes match;
all 36 library tests pass. Evidence: evidence/tier1-bitbuf-native-validation.json.
Archive and test timestamps recorded; staged game DLL/PDB hashes unchanged.

Symbol scan (evidence/tier1-bitbuf-native-symbols.json) identifies remaining
bf_write WriteBitFloat and wide WriteString entry points. CBitWrite also
has an unimplemented wide WriteString declaration absent from the archive.
Inspect signed16 wide-writer semantics before implementing: the native writer
appears to clear high bits of positive UTF-16 units. Current reader tests use
WriteWord fixtures and therefore validate readers independently of that path.
Overflow/truncated-input and wider geometry encoding validation remain. These
candidate tests do not establish full tier1 replacement or game integration.


### Bit-buffer writer symbol coverage (2026-10-16)

Implemented bf_write::WriteBitFloat and wide WriteString, and CBitWrite's
header-declared wide overload (absent from the archived library). Restored
bf_write's native separate magnitude/sign writes for partial-overflow parity.
All 65,536 UTF-16 code units confirm the native bf_write overload clears the
high bit through signed-short serialization; that behavior is retained.
The CBitWrite overload preserves all code-unit bits and is tested independently.

Added 65,536 finite float bit patterns, 5,120 signed boundary roundtrips and
1,088 partial-overflow byte/cursor/status comparisons. Archived old_bf_read
misreads signed width1 through its zero-width read; the source reader correctly
returns 0 or -1. That deliberate difference has a source-only assertion, with
both readers checked against expected values for widths2..32. Reference output
comparison totals 12,661,248 exact bytes. All 36 library tests pass.

No archive symbols for the four bit-buffer classes remain missing, per
 evidence/tier1-bitbuf-writers-symbols.json. This does not establish complete
behavioral parity: read overflow, geometry encodings and excision remain to be
validated. Evidence and timestamps: evidence/tier1-bitbuf-writers-validation.json.
Staged game DLL/PDB files are unchanged. Full tier1 replacement, integration,
other libraries and native interface migration remain outstanding.


### Native memory pool source (2026-10-16)

Added pinned Valve mempool.cpp to the source tier1 candidate, using existing
native headers and class-scoped growth modes. Implemented native allocation
membership and corrected fixed-size pool reuse after Clear: native permits a
first blob to be allocated again, unlike the imported source's blanket denial.
Membership deliberately uses the blob data origin and a block-size modulus,
matching disassembly; explicit alignment can make valid returned pointers fail
that historical check. No public layout changes or adapter layer were added.

2,880 cases cover sizes1..64, all growth modes, initial counts1..8, allocation
reuse/exhaustion, Clear/reallocation, lifetime peak counts, zeroing, oversize
rejection and alignments1..64. Payload integrity is independently checked.
All 46,848 recorded result bytes match the reference. All 37 library tests pass;
no CUtlMemoryPool archive symbols are missing. Evidence and timestamps:
evidence/tier1-mempool-validation.json; source provenance is recorded separately.
Candidate map has no legacy tier1 objects. Staged game DLL/PDB files unchanged.

Pending coverage includes allocation failures, debug leak reporting, threaded
wrappers, invalid constructor parameters, partial-size zeroing and large counts.
This does not complete tier1 or replace the game's legacy dependency yet.


### Native Windows memory-stack source (2026-10-16)

Added pinned Valve memstack.cpp to the tier1 candidate. Native archive inspection
showed CommitTo also shrinks commitments and protects live allocations; the
imported source only grew. Implemented both directions, registered-allocation
state/methods and native allocation-failure hooks without changing the header.
Windows reserve/commit/decommit/release calls remain an explicit platform boundary.

360 configurations cover five alignments, three commit quanta, three initial
commit levels and eight allocation sequences. Checks independently verify
aligned offsets, zeroed rounded bytes, used/committed counts, marks, commitment
floors, shrinking while memory is owned, exhaustion, FreeAll modes, preserved
live data, zero-size allocations and VirtualQuery page state after decommit.
All 236,160 result bytes match the archived implementation; all 38 library tests
pass. All CMemoryStack archive symbols are present in the candidate.

Evidence/timestamps: evidence/tier1-memstack-validation.json. Provenance and
symbol inventory are recorded separately. Staged game DLL/PDB files remain
unchanged. OS failure injection, debug accounting, reinitialization and invalid
parameters remain untested. Non-Windows and X360 paths are not validated platform
support. Full tier1 replacement and game integration remain outstanding.


### Native symbol tables (2026-10-16)

Added CUtlSymbol/CUtlSymbolTable source with native 16-bit hash decorations,
hash-first comparison, two-byte record alignment and native pool capacity.
12,288 insertion records match IDs, hashes, offsets and capacities exactly;
lookup, case modes, duplicate/null/empty strings, long strings, stable pointers,
RemoveAll/reuse and global symbols pass. All 39 library tests pass. Evidence:
evidence/tier1-symbol-validation.json. Staged DLL/PDB files unchanged.
Filename symbol tables remain pending: native uses CCountedStringPool rather
than the imported newer hash-table representation. Concurrency/limits/failure
coverage and full tier1 integration are outstanding.

Scope clarification: deliver a Portal 2 game SDK that links to the existing
engine. Implementing engine.dll, renderer, physics engine or Steam runtime is
outside scope. Adapter removal requires native declarations/layouts plus game
and SDK-library call sites built against them. Source helper-library work alone
does not eliminate the generated forward/reverse adapters still in both targets.


## SDK-only priority (2026-10-16)

The user clarified that the deliverable is an SDK for the existing Portal 2 engine, not a replacement engine. Prioritize verified native interface declarations and removal of runtime ABI adapters, followed by the remaining SDK support libraries. Preserve campaign fixes, modern Visual Studio/CMake builds, and portable source boundaries; additional platform support requires separate ABI and runtime verification. Keep Steam and the original P2ASW installation untouched. Deploy only to the isolated test mod and verify newly linked DLL/PDB timestamps. The app goal objective cannot be edited with the currently available goal controls; this section records the revised working scope.

### Native prediction prerequisite identified

The native `IPrediction::PreEntityPacketReceived` takes three integers: commands acknowledged, current world update packet, and server ticks elapsed. The current reverse adapter drops the third argument. The 2014 client implementation compares acknowledged commands with elapsed server ticks and, for physically simulated predictable entities, calls `ShiftIntermediateData_TickAdjust(server_ticks_elapsed - commands_acknowledged, m_nCommandsPredicted)` and sets the split-screen slot's `m_bPerformedTickShift`. Both the history adjustment and its downstream flag handling must be migrated before claiming native prediction behavior. The existing game does not implement the history-adjustment method or that flag. This evidence is from the development binary; retail confirmation remains required.

The symbol reader now supports `function:QualifiedName` queries for named parameters, RVA, and code length. It was rebuilt successfully. The recorded reference parameters, layout, and disassembly are in `evidence/native-prediction-migration.json`. No prediction adapter was removed and no game DLL was rebuilt in this research step.

### Prediction history implementation (2026-10-16)

Added `C_BaseEntity::ShiftIntermediateData_TickAdjust` and the shared `prediction_history.h` history operation. Forward shifts recycle old buffers and fill the tail with the last saved sample; backward shifts move history later and fill the head with the first sample. Oversized forward shifts clamp to the saved count; backward shifts beyond the saved count are ignored, matching the inspected development implementation. The entity entry point guards invalid history counts.

The Visual Studio Win32 `prediction_history` test passed 46,357 cases across history lengths 0..150, both shift directions and integer extremes, checking sample contents, unique buffer ownership, guard bytes, and untouched inactive slots. This is source regression coverage, not a retail runtime comparison. Evidence: `evidence/prediction-history-validation.json`.

The client build is running in exec session 30209, log `build/logs/prediction-client-build.log`; poll that existing session before starting another build. No staging was requested for this intermediate change. The interface adapter remains until the three-argument callback, physical simulation classification, and tick-shift flag are connected and verified. Development disassembly confirms `ComputeFirstCommandToExecute` disables both prediction skip-ahead optimizations after a tick shift, then clears the flag. Other error-reset behavior also differs and remains tracked for migration.

### Native prediction callback connected

The first history implementation build (session 30209) completed successfully; both client DLL and PDB were newer than its build start. Their hashes and timestamps are recorded in the history validation evidence. Staged mod binaries were not changed.

Updated IPrediction and CPrediction to the native three-argument callback. Added the base physical-simulation classification (false by default, existing C_BaseToggle override supplies its behavior), history adjustment on elapsed-tick mismatch, and per-slot tick-shift tracking. Both skip-ahead paths now respect a tick shift, and the flag clears after processing and on shutdown. Removed the IPrediction generated wrapper and VClientPrediction001 export interception. Remaining prediction error-reset differences are not claimed migrated.

The complete 270-byte development and retail PreEntityPacketReceived instruction sequences match after normalizing absolute addresses; vtables and the comparison are recorded in `evidence/prediction-native-vtables.json`. This does not replace runtime validation.

A second client build is active in session 29543 (`build/logs/native-prediction-client-build.log`); poll it before another build. On completion, verify fresh DLL/PDB timestamps and native IPrediction slots using the built PDB, then run relevant regression checks. No adapter-free runtime claim yet.

Generator caveat: full regeneration from the current staged PDB also introduced an unrelated vgui::ISystem wrapper where the checked-in factory was raw. That change was excluded from this prediction migration. The generator marks IPrediction header-native, but its unrelated VGUI output drift still needs reconciliation. Checked-in client adapted types now total 57 (50 forward, 10 reverse); some types have both directions.

### Compiled prediction contract verified

Build sessions 29543 and 62376 both completed successfully. `tools/verify_native_prediction.py` compares all IPrediction methods, signatures, qualifiers and offsets with the development PDB, normalizing only qualified method names; it checks that generated code no longer intercepts prediction and requires DLL/PDB timestamps newer than the recorded build start. This check passes. It does not claim full behavior equivalence.

The generator now accepts `--ours-pdb` to inspect build outputs without staging them. The previous VGUI regeneration discrepancy is resolved: built vgui::ISystem declarations match the reference, and it is explicitly retained as an existing native boundary. A fresh generation produced 57 adapted client types with no unrelated behavioral changes (only removed unused prediction macro guards and renumbered internal type identifiers).

Backed up the staged client DLL/PDB, then copied the verified build into the isolated test mod; hashes and timestamps match. Evidence: `evidence/native-prediction-staging.json`. A 60-second Triple Laser smoke run is active under the crash logger in exec session 57163, launched with `+cl_cloud_settings 0`. Poll this handle for its result; timeout means debugger detaches and leaves the game open, not a crash. No original engine DLLs were replaced.

Smoke session 57163 completed: debugger detached at the configured 60-second limit, with no observed crash. Triple Laser loaded and SV-STATE records show normal server user-command processing with zero ignored commands. The game remains running. This is startup/map-idle coverage only; movement, multiplayer tick-mismatch and campaign regressions remain unverified. See native prediction interface validation evidence for the exact log.

### Native leaf-system interface in progress

Implemented the fifth native IClientLeafSystemEngine slot, RenderInFastReflections(handle, bool), replacing an empty adapter body. The implementation preserves the invalid-handle sentinel behavior and stores the reflection bit. RenderableInfo_t now allocates native bit widths (7 general flags, reflection and two shadow flags, then split-screen/translucency/model bits); newly created entries initialize the new flags false. Removed the leaf-system adapter from generated client code; 56 adapted client types remain.

This does NOT complete fast-reflection rendering: SetupRenderInfo_t's fast flag and filtering, effective entity/hierarchy eligibility propagation, and the optimized reflection list path remain to be ported and verified. The existing renderer's disabled fast flag is deliberately not enabled before these are implemented. Shadow flag consumers remain incomplete as well. Reference disassembly and findings: `evidence/native-leaf-reflections-research.json`.

Client build is active in exec session 18733, log `build/logs/native-leaf-client-build.log`, start record `build/logs/native-leaf-build-start.json`. Poll that handle before another build. Verify native interface and packed layout against the resulting PDB and DLL/PDB freshness on completion. Nothing from this leaf-system change has been staged; the running mod still uses the verified native-prediction build.

### Leaf contract verified; native effect flags corrected

Leaf client build session 18733 completed successfully. All IClientLeafSystemEngine method signatures and offsets match the reference PDB, including the implemented fifth method, and DLL/PDB timestamps are newer than the build start. Evidence is `evidence/native-leaf-interface-validation.json`. Rendering consumption and runtime validation remain incomplete, and this build was not staged.

Added `enumvalues:PREFIX` to the DIA symbol reader to inspect anonymous enums. Both Portal 2 development client and server PDBs agree on all 15 EF_ constants. Corrected four shared-header values: EF_MARKED_FOR_FAST_REFLECTION 0x1000 -> 0x400; EF_NOSHADOWDEPTH 0x300 -> 0x800; EF_SHADOWDEPTH_NOCACHE 0x800 -> 0x1000; EF_NOFLASHLIGHT 0x400 -> 0x2000. The old shadow-depth value overlapped item-blink and parent-animation bits. All source constants now match both PDBs. Evidence: `evidence/native-effect-flags.json`.

Both client and server are rebuilding in exec session 88641, with log `build/logs/native-effects-build.log` and timestamp record `build/logs/native-effects-build-start.json`. Poll that existing session before restarting or editing shared compiled sources. Verify fresh DLL/PDBs and compiled constants before staging. No new game binaries have been deployed. Old custom mod saves may contain the incorrect flag values; compatibility is unverified and should not be silently claimed or translated without evidence.

Further native evidence: fast-reflection eligibility checks the entity and move-parent chain for the native 0x400 bit; OnFastReflectionRenderingChanged compares the leaf-system flag, updates it on change and recursively processes move children/siblings. This behavior and render-list filtering still need implementation before enabling the currently disabled fast-render flag.

### Packed layout and retail setter verification

Extended DIA field output with bit_position and bit_length, and versioned the PDB layout cache to prevent stale schemas. Rebuilt the symbol reader successfully. The compiled CClientLeafSystem::RenderableInfo_t matches every reference field offset, every bit position/width, and total size 72. Evidence: `evidence/native-leaf-packed-layout.json`.

Located CClientLeafSystem through RTTI in development and retail client binaries and compared the complete 64-byte fifth-slot RenderInFastReflections implementation. The instruction sequences match after absolute-address normalization; the development RVA is independently confirmed as 0xddd60. Evidence: `evidence/native-leaf-retail-setter.json`.

The shared effect-flag rebuild remains live in exec session 88641 and has advanced into server source compilation. Do not restart it; poll it for completion and verify both DLL/PDB pairs against `build/logs/native-effects-build-start.json`. No additional game source edits or deployments were made during this verification step.

### Reflection flag propagation and normal-list filtering implemented

Effect build session 88641 completed successfully. Both newly linked DLL/PDB pairs are newer than its start timestamp; both compiled PDBs contain the exact native EF_ constants. Recorded hashes and timestamps in `evidence/native-effects-build-validation.json`.

Added effective fast-reflection eligibility through the move-parent chain and recursive update of move children, with early-out when an existing leaf flag already matches. Connected updates to leaf registration, parent changes, and Set/Add/Remove/ClearEffects on the client. Added the leaf flag getter with the native invalid-handle false result. Enabled passing the view fast-render flag to SetupRenderInfo_t; the ordinary draw-list path now keeps leaf markers and eligible objects, preserving order and decrementing rejected objects' render-frame counters as in the reference.

These changes are compiling in exec session 19287 (`build/logs/native-reflection-build.log`; start timestamp `build/logs/native-reflection-build-start.json`). Poll it before editing compiled sources or restarting. They are NOT staged. Runtime tests must cover flag toggles, marked parents with unmarked children, reparenting, unmarked objects excluded only from fast views, and ordinary/portal views remaining correct. The separate optimized fast-reflection draw-list path and shadow-depth consumers are still incomplete. No claim of complete reflection parity is made.

### Optimized native fast-reflection path implemented

Session 19287 completed successfully for client and server; all four artifacts are newer than that build's start. Recorded hashes/timestamps in `evidence/native-reflection-build-validation.json`; no deployment or runtime claim.

Implemented BuildRenderablesListForFastReflections from the reference routine: scan registered renderables, omit disabled/viewmodel and already-processed entries, mark frame, filter reflection eligibility, compute/cache bounds, cull against the first frustum, choose render group, and submit alpha 255/leaf zero/no two-pass. Added native r_fastreflectionfastpath default 1 (confirmed in the reference constructor) and selected this path from BuildRenderablesList. The previously added ordinary-list filtering remains for the convar-disabled path.

Corrected CClientRenderablesList::CEntry to native 6-bit model type, 1-bit shadow-depth-no-cache, 1-bit two-pass layout. All identified entry construction paths initialize the new bit; AddRenderableToRenderList now carries it through for normal and fast-reflection entries. Shadow eligibility/cache-setting API consumers still remain incomplete and are not claimed covered by this layout correction.

Client build is active in exec session 55164 with log `build/logs/native-fast-reflection-build.log` and start record `build/logs/native-fast-reflection-build-start.json`. Poll the existing session, verify fresh outputs and entry bit layout, then perform targeted reflection regression tests before deployment. The running mod remains unchanged.

### Reflection runtime regression found and fixed a propagation omission

Optimized-path build 55164 succeeded. Added an opt-in client regression (`-p2sdk-test-reflections`) that creates/release temporary client entities using the local player's precached model and performs 31 checks of ancestor combinations, Add/Remove/ClearEffects, reparenting, and the invalid handle. Test build initially failed because Release is protected on C_BaseEntity; corrected cleanup to call the public IClientNetworkable interface and build 43699 passed. Native leaf interface and CEntry packed layout match the reference; all staged artifact timestamps/hashes were checked (see `evidence/reflection-runtime-staging.json`).

The old idle test mod ignored its close request and kept DLLs locked. The first staging attempt failed before replacing client.dll; a following launcher started another blocked process. Both were verified as this isolated mod and stopped, then staging was rerun successfully before launching the actual test. No original engine DLLs were changed.

The actual run `build/logs/run-20261016-134213.txt` failed reparent-away: effective eligibility became false but the descendant's stored leaf flag remained true. Runtime evidence is `evidence/reflection-hierarchy-runtime.json`. Fixed the missing direct SetParent path by moving notification into LinkChild and UnlinkChild, covering both direct and network hierarchy changes and hierarchy detach. Removed redundant HierarchySetParent-only notification.

Fix build is active in exec session 99249 (`build/logs/reflection-reparent-build.log`, start `build/logs/reflection-reparent-build-start.json`). Poll that existing build; verify fresh client artifacts, stage only after the test process exits, and rerun the 31 checks. Do not claim the hierarchy regression passes until that run succeeds. Render-list output tests remain outstanding beyond these hierarchy checks.

### Reflection hierarchy runtime regression passes

Fix build 99249 succeeded. Fresh client DLL/PDB timestamps and hashes were verified before staging to the isolated mod; the prior verified regression process was stopped before replacement. Evidence: `evidence/reflection-reparent-staging.json`. Staged IPrediction/IClientLeafSystemEngine signatures and slots and CEntry packed size/bit layout match the reference (see `evidence/reflection-reparent-contracts.json`).

Actual run `build/logs/run-20261016-134641.txt` passes all 31 hierarchy/flag checks, including the previously failing reparent-away case. Temporary entities were released. The 60-second debugger observation finished by timeout/detach with no observed crash; the game remains running. Updated `evidence/reflection-hierarchy-runtime.json` preserves the failed run and records the passing run and coverage limits. Session 72915 is terminal.

Remaining work includes actual draw-list/visual reflection assertions for both paths, shadow-depth flag consumers, other remaining adapters and support-library replacements. This runtime pass is not a complete rendering or SDK completion claim.

### Native tier0 sync-object layout (2026-10-16)

Retail Portal 2 `tier0.dll` builds thread sync objects as 8 bytes: the exported
`CThreadSyncObject` constructor clears a `bool m_bCreatedHandle` at +4 and
`CThreadEvent( bool )` sets it (verified by disassembling the retail exports).
The Alien Swarm header declared only the 4-byte handle, so every CThreadEvent,
CThreadSemaphore or CThreadFullMutex constructed by tier0 in game objects wrote
one byte past the object; `CJob::m_CompleteEvent` is the last field of CJob, and
CThreadRWLock's two events overlapped its counters.

Added `m_bCreatedHandle` to the Windows `CThreadSyncObject` under
`PORTAL2_NATIVE` (matching the retail constructors, the development PDB and the
CS:GO-era reference header). Sizes now match the development PDB:
CThreadSyncObject/CThreadEvent/CThreadSemaphore 8, CThreadRWLock 36, CJob 48.

The linked PDB keeps the legacy tier1/tier2 archives' 44-byte CJob type record,
so `src/game/shared/portal2_native/native_layout_checks.cpp` (both targets)
asserts our compiled sizes. The legacy archives only import CThreadEvent::Set
and the spin-lock functions, and define CJob::Abort/IsFinished (fields below
+32, identical in both layouts) and QueueCall instantiations for their own
types that hand functors to the engine; none define CFunctorJob. So no shared
inline code depends on the CJob tail.

`python tools/verify_native_threadtools.py` re-checks the retail constructors,
compares the built client/server PDB layouts with the development PDB, checks
that the assertion object was compiled, and checks artifact freshness. It
passes. Evidence: `evidence/native-threadtools-layout.json`. Staged to the
isolated test mod (previous DLLs in `build/stage-backup-threadsync`); a 90-second
`sp_a3_crazy_box` save-load smoke run (`build/logs/run-20261016-154950.txt`) had
no exception. This is startup/idle coverage only.

Not changed: CThread/CWorkerThread (unused by the built game code) and the
legacy archives' own 4-byte sync objects and functors without the virtual
destructor, which go away when those archives are rebuilt from source. POSIX
sync-object layouts are not verified.

### Native CThreadSpinRWLock (2026-10-16)

Portal 2's spin lock is 8 bytes (a 16-bit reader count and writing flag in one
atomic word, then the writer thread id), and Portal 2's tier0.dll exports every
method, including the const overloads, SpinLockFor*, IsLockedFor*, the
*_UnforcedInline variants and operator=. The Alien Swarm header declared the
older 16-byte lock with inline TryLock/LockForWrite bodies using a different
protocol. Our DLLs already imported the constructor and Lock/Unlock functions
and never called TryLock*, so no lock ran mixed protocols; only the declared
size and the unused inline bodies were Alien Swarm.

Under `PORTAL2_NATIVE` on Windows, the class is now the Portal 2 declaration
with no inline bodies, so every call (ours and the prebuilt archives', which
import the same exports on locks they own) runs tier0's implementation. The old
class and bodies remain for other configurations. `native_layout_checks.cpp`
asserts 8 bytes. The verifier now also checks that every tier0 function the
built client (60) and server (69) import is exported by the retail tier0.dll,
so a missing export is caught before load. It passes. Staged (previous DLLs in
`build/stage-backup-spinlock`); a 90-second `sp_a3_crazy_box` save-load smoke
run (`build/logs/run-20261016-160041.txt`) had no exception. Startup/idle
coverage only.

Note: Windows PowerShell 5.1 `Get-Date -UFormat %s` returns local time as Unix
time. Build-start records must use `[DateTimeOffset]::UtcNow.ToUnixTimeSeconds()`
or a file's `CreationTimeUtc`, or freshness checks compare against a wrong time.

### Native datacache/MDL-cache notification interfaces (2026-10-16)

Portal 2 declares `IDataCacheClient` and `IMDLCacheNotify` with a virtual
destructor in slot 0, so their methods sit at slots 1-2; ours started at slot 0
and both needed adapters. Added the destructors under `PORTAL2_NATIVE`. No legacy
archive references either interface. Regeneration removed exactly the client
forward/reverse `IDataCacheClient` and forward `IMDLCacheNotify` adapters and the
server forward `IDataCacheClient`/`IMDLCacheNotify` adapters (client adapted
types 56 -> 54, server 30 -> 29); every other adapter is unchanged apart from
internal type ids.

Generator input fix: the linked DLL PDB keeps one record per type name. For
types a legacy archive also defines, it can keep the archive's Alien Swarm
definition - here IDataCacheClient/IMDLCacheNotify (both sides) and CJob (client)
showed old layouts although our code was compiled with the new ones. The
compiler PDB (`build/cmake/windows-x86/<side>.dir/RelWithDebInfo/vc143.pdb`)
contains only our translation units' types and showed the correct layouts.
`gen_adapters.py` now uses it by default (falling back to the staged mod PDB)
and prints which PDB it read. A full regeneration with it changed only the
intended adapters, so no earlier adapter decision depended on a stale record.
Layout verifiers that read linked PDBs should prefer the compiler PDB as well.
`native_layout_checks.cpp` also contains a never-executed anchor function that
makes the compiler emit complete definitions of types our code otherwise only
passes by pointer.

Staged (previous DLLs in `build/stage-backup-datacache`); a 90-second
`sp_a3_crazy_box` save-load smoke run (`build/logs/run-20261016-161226.txt`) had
no exception or NativeUnsupported report. Evidence:
`evidence/native-datacache-notify.json`. Startup/idle coverage only.

### Native IEngineTrace (2026-10-16)

`IEngineTrace` now has the Portal 2 declaration: `GetBrushesInAABB` fills a
`CBrushQuery` (engine-owned brush list released by its destructor) and takes a
cmodel index; `GetBrushInfo( brush, contents, BrushSideInfo_t *, capacity )`
returns the side count, 0 for an invalid brush or minus the required count;
`BrushSideInfo_t` holds a `cplane_t` (24 bytes); `GetMeshesFromDisplacementsInAABB`
and `GetBrushesInCollideable` complete the table. Callers were moved to the
native API in the reference's form: the brush-contact functions in
`portal_player_shared.cpp`, four brush queries in `PortalSimulation.cpp`, and
`StaticCollisionPolyhedronCache.cpp`. The client and server forward adapters and
the hand-written conversion bodies are removed (client adapted types 54 -> 53,
server 29 -> 28). Follow-up: one PortalSimulation query keeps the AABB form where
the reference uses `GetBrushesInCollideable`.

Convention change: public engine-facing headers changed in this pass carry the
Portal 2 declarations unconditionally, as Valve's Portal 2 headers do; their
Alien Swarm alternatives were removed instead of being kept behind
`PORTAL2_NATIVE` (every build defines it, so those branches were dead).
`PORTAL2_NATIVE` remains for port-specific code. Existing guarded headers from
earlier passes still need individual review.

`tools/verify_native_interface.py NAME...` compares each interface's compiled
slots (compiler PDB) with the development PDB and checks that no adapter
remains. It passes for IEngineTrace, IDataCacheClient and IMDLCacheNotify;
CBrushQuery, BrushSideInfo_t and virtualmeshlist_t also match. Staged (backup
`build/stage-backup-enginetrace`); 90-second save-load smoke run
`build/logs/run-20261016-163019.txt` had no exception. Portal placement and
paint contact on brush entities still need in-game testing. Evidence:
`evidence/native-enginetrace-interface.json`.

### Native matchmaking and input interfaces (2026-10-16)

Public headers now carry the Portal 2 declarations (unconditionally):
`IMatchTitle` (`GetTitleSettingsFlags`, `DescribeTitleDlcs`, `RunFrame`,
`TitleSettingsFlags_t`), `IPlayerLocal` (`UpdatePlayerTitleData` with a
`TitleDataFieldsDescription_t` key, `GetAwardsData`, `UpdateAwardsData`), and
the title description structs: `TitleAchievementsDescription_t` and
`TitleAvatarAwardsDescription_t` are 12 bytes in Portal 2 (ours were 8, so the
loading-tip panel walked the engine's achievement array with the wrong stride),
`TitleDataFieldsDescription_t` gains the `m_nUserDataValue0` union and the Portal 2
`DataType_t` values, and `TitleDlcDescription_t` is added (24 bytes, with
`m_iSupportedPlatforms`). No caller used the removed `IsMultiplayer` or old
`UpdatePlayerTitleData`.

`IInputSystem`: Portal 2 has no `SetPrimaryUserId` (only unbuilt hl2/template UI
called it) and adds `SetMouseCursorVisible`, `ResetCursorIcon`,
`GetRawMouseAccumulators` and `GetNumSteamControllersConnected`. A fingerprint
diff of the 2014 and retail `inputsystem.dll` CInputSystem vtables (59 vs 66
slots) shows slots 0-51 unchanged and a different, newer Steam controller method
set from slot 52 that no available reference names. The header is declared
through slot 51 with a comment; nothing calls past it. tier2.lib only defines the
`g_pInputSystem` pointer.

Generator rule `layout_prefix`: an interface the engine implements and we only
call (not implemented or exported by our DLLs) is native when every slot we
declare equals the reference and lies before any measured retail change; the
engine never calls through our declaration, so its longer table is not reached.
It applied to IInputSystem, vgui::IInput, IMatchSystem and IDatacenter; other
matches (IBik, IStudioRender, ITextureRegenerator) stay adapted because they pass
adapted types. Removed adapters: client IMatchTitle, IPlayerLocal,
IPlayerManager, IMatchFramework, IMatchSystem, IDatacenter, IInputSystem,
vgui::IInput (53 -> 45 adapted types); server the six matchmaking types
(28 -> 22).

`verify_native_interface.py` gained `--allow-prefix`, Win32 A/W name
normalisation and exact adapter-class matching; it passes for all eleven
interfaces moved to native so far. The four description structs match the
development PDB. Staged (backup `build/stage-backup-mminput`); 90-second
save-load smoke run `build/logs/run-20261016-164454.txt` had no exception.
Evidence: `evidence/native-matchmaking-input-interfaces.json`.

### Native sound, Xbox system and data cache interfaces (2026-10-16)

`IEngineSound` now has the Portal 2 declaration (24 slots, unconditional):
both `EmitSound` overloads return the sound guid and take the sound entry name,
its `HSOUNDSCRIPTHASH` and a random seed before the wave name;
`EmitSentenceByIndex` takes the seed; `StopSound` takes the entry hash;
`EmitAmbientSound` returns `int`; `StopSoundByGuid` takes `bForceSync`. MSVC
groups overloaded virtuals in reverse declaration order, so the `float`
attenuation overload is declared first (as in f-stop) to give Portal 2's slot 20
(`soundlevel_t`) and slot 24 (`float`). `soundflags.h` gains the Portal 2 flags
`SND_IS_SCRIPTHANDLE`, `SND_UPDATE_DELAY_FOR_CHOREO`, `SND_GENERATE_GUID`
(`SND_FLAG_BITS_ENCODE` 13), and `isoundemittersystembase.h` gains
`HSOUNDSCRIPTHASH` / `SOUNDEMITTER_INVALID_HASH`.

`CSoundEmitterSystem` passes version-2 sound entries (Portal 2 operator stacks)
straight to the engine: entry name, hash, seed and `SND_IS_SCRIPTHANDLE`. This
replaces the adapter's thread-local "pending sound entry" side channel, which
is removed from `native_abi`. Version-2 entries are stopped by entry name and
hash.

`IXboxSystem` reorders the container methods after `DiscoverUserData` and
`IDataCacheSection` gains its virtual destructor, both as in the development
PDB. Removed adapters: IEngineSound, IXboxSystem, IDataCacheSection, IDataCache
(client 45 -> 41 adapted types, server 22 -> 18). `verify_native_interface.py`
passes for all four. Staged (backup `build/stage-backup-sound`); 90-second
save-load smoke run `build/logs/run-20261016-204642.txt` had no exception.
Sound playback (music, VO, turrets, menu music stop) still needs in-game
listening. Evidence: `evidence/native-sound-xbox-datacache.json`.

### Supplied Portal 2 hardware interface (2026-11-06)

Imported the supplied `public/materialsystem/imaterialsystemhardwareconfig.h`
unchanged from the verified reference snapshot. Both client and server compiler
PDBs now match all 63 reference virtual methods, including static control flow,
sRGB capabilities, the two-argument shadow-filter query, and lightmap scale.
Removed the manual shadow-filter adapter that supplied fixed arguments. The
generator recognizes the native declaration directly, without a HEADER_EDITED
override. Both generated hardware-config wrappers are gone.

The development and retail `CHardwareConfig` vtable scans have matching counts
and normalized instruction fingerprints. This is supporting ABI evidence, not
a proof that entire function bodies or behavior are identical. See
`evidence/native-hardware-interface.json`,
`evidence/native-hardware-shaderapi-retail-vtables.json`, and
`evidence/native-hardware-migration.json`.

Built both game DLLs successfully. A full server rebuild was needed to remove
stale compiler type records; the final build used the automatically classified
native interface. Fresh DLL/PDB timestamps and staged hashes are recorded in
`evidence/native-hardware-staging.json`. Originals were backed up inside the
workspace; only the isolated test mod received the new binaries. Runtime smoke
test results are recorded separately in the migration evidence.

The dependency audit had not been updated for existing source targets in
`cmake/Tier1.cmake`. Verified the generated game projects link the build outputs
for tier1, tier2, tier3, vgui_controls, matsys_controls and videocfg, and corrected
the audit. Eight legacy archives remain: bitmap, dmxloader, mathlib, npsclient,
particles, raytrace, vpklib and vtf. Source-only completion still fails.

Shader DLL compilation is not integrated yet. Legacy stdshader call sites still
need migration to the supplied Portal 2 shader sources and native query arguments;
this interface migration does not claim shader-build or shader-output validation.

### Native shader support and modern solution entry (2026-11-06)

Added the isolated `portal2_shaderlib_native` CMake target from the supplied
shader support sources. It builds successfully under MSVC v143. Ten compiled
interfaces match the development shader PDB after correcting the native
`SetTextureFilterMode` signature in a maintained header copy to include
`bHasMips`; the supplied snapshot is unchanged. Build hashes and interface
results are in `evidence/native-shaderlib-build.json` and
`evidence/native-shaderlib-interfaces.json`. Bytecode generation and a complete
shader DLL remain unimplemented; see `docs/native-shader-build.md`.

Added `Open-Portal2SDK.cmd` and its PowerShell editor locator, modern build
presets, and a minimum MSVC 2022 check. Generated and inspected 146 C++ projects:
all use v143. The machine has VS2022 Build Tools but no VS2022 editor; the launcher
correctly generates the solution and reports that limitation (exit 2). Its
configure-only path passes. Evidence: `evidence/modern-visual-studio-projects.json`.
Root README now documents the active modern build; the original P2ASW README
and usage notices are preserved in `docs/P2ASW-upstream-README.md`. Legacy
reference projects are not active build inputs. Eight legacy archives remain;
modernizing the project files does not remove those dependencies.

### Native shader DLL and generated combinations (2026-11-06)

Added CMake targets `portal2_shader_headers`, `portal2_stdshader_objects`,
`portal2_game_shader`, and the separate-process `native_shader_dll_test`.
`native-shaders` is the new build preset. All 122 selected Windows standard
shader translation units compile. Generated 366 FXC and three VSH combination
headers; the three input-list expansions match the supplied Perl loader,
including Shader Model 3 aliases. Five assembly shaders still need bytecode.

The maintained `tools/shaders/vsh_prep.pl` adds a header-only mode and defers
CRC32 loading until bytecode work. It preserves the supplied indexing functions.
The maintained screen-space shader passes each texture's `IsMipmapped()` value
to the verified third `SetTextureFilterMode` parameter. Original reference
snapshots were hash-checked unchanged.

The shader DLL links source-built shaderlib, tier1, interfaces and the math
candidate, plus engine/system imports. No legacy SDK static archive or game ABI
adapter is linked. Fresh DLL/PDB timestamps, hashes, exports and linker inputs
are recorded in `evidence/native-shader-dll-build.json`. Separate-process loading
against retail engine dependencies passes: ShaderDLL004 registers 143 distinct
shaders and 2,957 valid parameter records. No rendering context was connected,
so this does not prove drawing or bytecode compatibility.

A deleted-header test first exposed that Visual Studio ignored a byproduct-only
declaration. Headers are now explicit custom-command outputs. Repeating the test
with no source changes regenerated the deleted file with the original hash:
`evidence/native-shader-header-regeneration.json`. All 150 generated C++ projects
still use v143. Nothing was staged into the mod or Steam installation.

Remaining shader work: VCS bytecode generation, remaining retail boundary checks,
and actual rendered-output regression tests. The game DLLs still have eight
legacy archives and their remaining adapters. The overall goal remains open.

### Shader boundary validation and expression-calculator contract (2026-11-06)

The native shader checker now covers 26 types, including material-system and
render-context methods, texture interfaces and shared structure fields. The
supplied material header omitted IsRenderThreadSafe and
CopyTextureToRenderTargetEx; a maintained header adds their symbol-verified
signatures. Native shader targets load it first to avoid MSVC's quoted-include
ancestor search choosing the old reference copy. All 26 types match development
symbols. The rebuilt DLL/PDB timestamps were checked and the separate-process
load test again passed 143 shaders and 2,957 parameter records. Rendering and
bytecode validation are still pending.

Refreshed math-library symbol coverage against the current archive. There are
531 reference-only symbols, including compiler-generated inline/template
symbols; this is not a count of missing API methods. CExpressionCalculator and
EvaluateExpression remain real source implementation gaps. Imported the supplied
public expressioncalculator.h unchanged into the maintained public math headers.

Added the excluded-from-default expression_reference_probe target and repeatable
tools/tests/run_expression_reference.py runner. It records 65 expressions across
evaluation, variable-list construction and subsequent bound evaluation (195
records), with hashes in evidence/expression-reference-probe.json. The old
archive requires the compatible 32-bit Source SDK Base 2013 reference runtime:
retail Portal 2 lacks an assertion export, while the older downloaded reference
runtime in build/raytrace-reference-runtime is 64-bit. Neither is substituted
into the game. No shim or SDK output dependency was added.

The oracle accepts trailing input and incomplete additions, and variable-list
construction can change later evaluation of malformed input. These observations
guide the pending source parser; they do not establish retail behavior. No
source evaluator is implemented yet, and all eight game archive dependencies
remain. No game DLL or original installation file was modified in this step.

### Source expression calculator (2026-11-06)

Added src/mathlib/expressioncalculator.cpp to portal2_mathlib. It implements the
supplied CExpressionCalculator interface and EvaluateExpression, including the
parser stages, variable access and built-in function groups. It uses existing
source math/tier1 APIs and has no legacy-library fallback. The unchanged public
header retains the supplied class layout. The legacy archive now has no missing
CExpressionCalculator or EvaluateExpression symbols in the candidate; refreshed
overall coverage is 936 common symbols and 427 reference-only symbols (including
inline/template emissions, not 427 missing APIs).

The expression-validation-build target builds separate source and archive
executables. Configure PORTAL2_EXPRESSION_REFERENCE_RUNTIME_DIR to a compatible
32-bit SDK runtime to enable CTest mathlib_expression. The source executable
uses the retail Portal 2 runtime; only the archive oracle uses Source SDK Base
2013 Singleplayer. No runtime DLL is copied or substituted into the game.

Comparison covers 1,602 expressions / 6,408 records: precedence and right
association, conditionals, malformed input/function calls, variable discovery,
case-sensitive assignment versus case-insensitive parsing, name prefixes,
generated arithmetic/unary functions and 503 noise samples. Parse decisions,
variable lists and non-noise results are exact. Noise alone has a fixed absolute
tolerance of 1e-6, with measured maximum 8.940696716308594e-7. The source noise
primitive's rounding is not bit-identical to the archived implementation.
Evidence: expression-source-validation.json and expression-build.json; all four
test EXE/PDB timestamps postdate the recorded build start.

This comparison is not proof of every expression, every built-in's domain,
deep-recursion behavior, direct indexed-variable edge cases or retail engine
ABI/platform parity. Broader fuzz and API tests remain appropriate before game
integration. Eight legacy game archives still remain; the math candidate has
other API gaps. No game DLL was rebuilt or deployed by this step.

### Expression reuse regression (2026-11-06)

Added 13 stateful API checkpoints covering named and indexed updates, repeated
SetExpression, rediscovery, evaluation failure/recovery, case variants and
constant expressions. The reference demonstrated that variable discovery keeps
existing bindings and stable indices, even if a new expression no longer uses
them. The source implementation incorrectly cleared both vectors. It now
preserves them and appends newly discovered variables. This changes actual
source behavior, not just the test expectations.

CTest mathlib_expression passes all 6,421 records. The runner requires exact
record counts for each category, so a missing fixture group cannot silently
pass. Existing noise-only tolerance is unchanged. This closes the tested reuse
and valid indexed-update gap; invalid indices, deep recursion and broader
function-domain behavior are not claimed validated. The isolated test binaries
and PDBs were linked after the recorded start time. No game deployment occurred.

### Compiled adapter dependency audit (2026-11-06)

Added tools/audit_adapter_dependencies.py using the generator's current compiler
PDB selection, discovery and classification logic. The generated
evidence/adapter-dependencies.json records compiler PDB hashes, mismatched
layout roots, pointer-bearing methods and a shortest explanatory path for every
transitively adapted interface. Unexplained adapters fail the audit.

Current result: client 29 adapters comprise 17 layout roots and 12 transitive
dependents; server 13 comprise 11 roots and two dependents. IIndexBuffer already
has native slots but returns IMesh. IAvi, IBik, IBrushSurface, IMaterialProxy,
ISchemeSurface and IVEfx depend on IMaterial. IMaterial also connects to texture
and material-variable APIs. These wrappers cannot safely be removed in
isolation. Native shader declarations provide verified source contracts, but
the remaining legacy library callers must also migrate before raw pointers can
cross those boundaries.

IGameUI is a separate layout root with reverse-adapter fallback implementations
for LoadingProgressWantsIsolatedRender, IsPlayingFullScreenVideo and
IsTransitionEffectEnabled; migration must implement and verify their actual
game behavior rather than copy the fallback constants into a native interface.
This audit does not itself remove adapters or validate runtime behavior. No
game source declarations, generated adapters or deployed binaries changed.

### Native GameUI interface (2026-11-06)

Added the three supplied native IGameUI declarations to the maintained header.
All 24 compiled slots match the development symbols on client and server.
Regenerated the client adapters and removed the three obsolete manual GameUI
fallback bodies. The reverse GameUI wrapper is gone: client adapter count is
28, server remains 13. Loading-progress and transition queries now reach the
existing CGameUI/base-panel implementations instead of constant false results.

Implemented VGui_IsPlayingFullScreenVideo and connected CGameUI's previously
unfinished query to it. Development Client.dll function RVA 1889888 (203 bytes)
checks the video registry in reverse order, PANEL_GAMEDLL parent, visibility,
enabled state, valid BIK handle, material, and exact screen dimensions. PDB
fields/method slots and the direct GetSize call support this reconstruction;
recorded in evidence/native-gameui-video-reference.json. No raw member offsets
or virtual-slot calls were added to the source. VideoPanel material starts null.

The existing VideoPanel constructor still parents its panel to PANEL_GAMEUIDLL;
this change does not alter that lifecycle or assert that all existing playback
paths qualify as native fullscreen videos. HUD credits and embedded-video
behavior need runtime verification alongside the native query criteria.

Client/server builds passed; final DLL/PDB timestamps and hashes are in
evidence/native-gameui-build.json. Declaration checks are in
evidence/native-gameui-interface.json, and the dependency graph was refreshed.
Nothing was staged. Before deployment, exercise menu/loading-screen updates,
transition effects and ending opera/credits. This is compiled native interface
migration, not completed runtime or campaign validation.

### Native GameUI isolated-mod load check (2026-11-06)

Backed up all four previous mod DLL/PDB files under
build/backups/native-gameui-stage-20261106-211350, verified source build hashes
and timestamps, and staged only into game/portal2_native/bin. Staged hashes
match the build artifacts (evidence/native-gameui-staging.json).

Ran retail Portal 2 with this mod, Triple Laser, UI diagnostics and
cl_cloud_settings 0 under the debugger for 60 seconds. The log shows the loading
panel appearing, a connected player in the level and the loading panel closing.
The debugger recorded no exception and ended with result: timeout; it detached
and left the game running. Process 7760 was subsequently confirmed responding.
Evidence: native-gameui-runtime.json and build/logs/run-20261106-211400.txt.

Existing missing material/model warnings remain. No screenshot was captured.
Movement/pause-menu confirmation, transition appearance and ending-video
regressions remain unverified. This is a successful startup/load smoke check,
not full campaign validation or ongoing crash monitoring. Steam and the original
P2ASW source files were not modified by staging.

### Client material callback migration in progress (2026-11-06)

Added native SetMaterialProxyData to IClientMaterialSystem and an initialized
m_pProxyData member to CClientMaterialSystem. Recording-entity selection now
scans cl_entitylist for either the proxy's entity pointer or its renderable
pointer. It falls back to view->GetCurrentlyDrawingEntity only when the
material system is single-threaded, then retains the existing tool-recording
checks. The native setter is a pointer store at offset 4; class size is 8.
Development disassembly, PDB layout, function identities and global-symbol
resolution are in evidence/native-client-material-reference.json. The supplied
CMaterial::CallBindProxy brackets proxy callbacks with SetMaterialProxyData
and SetMaterialProxyData(NULL), confirming the pointer lifetime.

The build is not yet validated. Active exec session 13322 runs the game preset;
its output is build/logs/native-client-material-build.log, with start time in
native-client-material-start.json. It was confirmed live and compiling client
sources. Poll this handle before starting another build. Session 20833 is the
development-versus-retail RTTI comparison, also confirmed live; its eventual
output is evidence/native-client-material-retail-vtables.json.

After terminal build success, remove the obsolete manual callback fallback,
regenerate client/server adapters from their new compiler PDBs, rebuild,
verify native interface/class layouts and fresh DLL/PDB timestamps, and test
recording behavior. The existing generated wrappers and deployed test-mod
DLLs remain unchanged at this checkpoint. No adapter removal or runtime
validation is claimed yet.

### Native client material interface linked (2026-11-06)

The initial build reached an expected obsolete-wrapper error: the server's
generated CNativeFwd_IClientMaterialSystem lacked the new pure virtual method.
With both new compiler declarations available, removed the empty manual
SetMaterialProxyData fallback and regenerated client/server adapters. The
IClientMaterialSystem wrappers disappeared. Current totals: client 27, server
12. The final game build passed (native-client-material-final-build.log).

All three native interface slots match the development symbols. The compiled
CClientMaterialSystem size (8), m_pProxyData offset (4), type and base layout
also match. Both DLL/PDB pairs have modification times after the final build
start, with hashes in evidence/native-client-material-build.json. Interface and
class evidence are native-client-material-interface.json and
native-client-material-class.json.

Retail has the same three vtable slots and short fingerprints. Because the
fingerprint stops at an early return, separately compared the complete bounded
GetCurrentRecordingEntity (166 bytes) and SetMaterialProxyData (13 bytes)
instruction streams. They match after normalizing relocated image addresses,
while retaining local branch offsets and member offsets. This stronger evidence
is in native-client-material-full-functions.json; called-function behavior and
actual tool recording remain untested.

The running GameUI test mod was left unchanged. These new material-callback
DLLs are built but not staged. Runtime tests should exercise tool recording
with direct entity and renderable proxy pointers, null/unmatched proxies,
non-recording entities, and single/threaded rendering fallback behavior.


### Source raytrace runtime linked into client (2026-11-06)

The client now links portal2_raytrace from source instead of the legacy raytrace archive. The client build succeeded and its DLL/PDB timestamps are newer than the recorded build start. All five raytrace reference-comparison tests passed (core, vertices, size, serialization and stream). Generated project link inputs select portal2_raytrace; all generated project toolsets are v143. Evidence: evidence/raytrace-game-build.json and build/cmake/windows-x86/raytrace-game-validation.xml.

Seven legacy archives remain. AddBSPFace and InitializeFromLoadedBSP still need BSP authoring integration, so the raytrace public API is not complete. This build has not been deployed or gameplay-tested; the running test mod remains unchanged.


### Raytrace fallback prevention and standalone VPK candidate (2026-11-06)

The game build passed with /NODEFAULTLIB:raytrace.lib, preventing implicit legacy archive fallback. The client DLL/PDB were freshly linked after the recorded start; updated hashes are in evidence/raytrace-game-build.json. No deployment occurred.

Added the EXCLUDE_FROM_ALL portal2_vpklib source candidate. packedstore.cpp now includes SDK and standard headers directly instead of the game cbase.h; removed an unused conflicting annotation macro. The standalone v143 static-library build passed with a fresh archive timestamp. Evidence: vpklib-candidate-build.json and vpklib-symbol-coverage.json.

The archive comparison found 320 common names, 156 reference-only names and 201 candidate-only names; these include compiler emissions and do not prove API parity. CPackedStore::AddFile is declared but has no implementation in this source. Native layout/signature checks and read/write/cache behavioral comparisons remain pending. The candidate is not linked into the game; seven legacy game archives remain. Original files and the running test mod remain untouched.


### Native VPK layout verified; older candidate rejected for substitution (2026-11-06)

DIA comparison proves the older packedstore.cpp candidate uses a 21,552-byte CPackedStore while Portal 2 uses 10,948 bytes. It doubles the file-handle array from 512 to 1,024 and adds cache/signature state. Its Write function is entirely commented out; AddFile has no implementation. A successful static archive build therefore does not make it a usable replacement. Details: evidence/vpklib-layout-comparison.json and vpklib-candidate-build.json.

Imported the supplied native declaration unchanged into src/vpklib/include/vpklib/packedstore.h, exposed only through portal2_vpk_native_headers. Its hash/provenance is in evidence/vpk-native-header-provenance.json. The separate vpk_native_layout target compiles it with the modern toolchain. tools/verify_native_vpk.py passes all three types: CPackedStore (10948), CPackedStoreFileHandle (36) and FileHandleTracker_t (20), comparing complete field names/types/offsets and bases, not just sizes. Evidence: vpk-native-layout.json. This is a declaration/layout check; nonvirtual signatures and behavior are not validated by DIA layout output.

The older candidate and the native declaration remain isolated from each other and from game consumers. Next work must implement native VPK read/write operations, including AddFile and Write, and compare behavior on synthetic archives before replacing the legacy game dependency. Seven legacy archives still remain; no game DLL was rebuilt or staged by this step.


### VPK writer/readback reference fixtures (2026-11-06)

Added the isolated vpk_reference_probe target, using the maintained native header and the old archive as an oracle. Its test-only filesystem implements real file operations in a fresh workspace fixture directory; unexercised service methods abort explicitly. The archived implementation needs both the constructor filesystem argument and g_pFullFileSystem. An initial run without the global service exited with an access violation before producing data; the completed harness supplies both, disables Windows error dialogs and passes.

Run tools/tests/run_vpk_reference.py with --runtime-dir pointing to the compatible Source SDK Base 2013 Singleplayer bin, optionally --multi. Both modes pass eleven output records and independent Python parsing of the emitted VPK v1 directory, payload lengths and CRC32 values. Cases cover new, identical and changed content; preload plus body; preload-only root files; case-insensitive lookup; missing files; reopen/readback and EOF. Exact archive bytes and parsed records are in evidence/vpk-reference-embedded.json and vpk-reference-multi.json. Fresh EXE/PDB hashes and timestamps are in vpk-reference-build.json.

The fixture shows append-only replacement data, version-1 headers, and chunk rollover before the next file: with a 32-byte limit, a 13-byte body followed by a 33-byte replacement stays in chunk 0 (46 bytes total), while the subsequent preload-only file gets an empty chunk 1. Preserve these observed semantics in the native implementation instead of assuming the limit splits a file.

These are reference characterization tests, not a completed native VPK implementation or proof of full retail behavior. AddFile, Write and the other native operations still need implementation and differential tests, including multipart inputs, malformed archives and additional filesystem paths. No game DLLs or original installations were modified.


### Native VPK read/write implementation and byte parity (2026-11-06)

Added portal2_vpk_native using the verified Portal 2 header, with maintained directory helpers from the existing Valve-attributed source and new storage operations in packedstore_native_io.inc. Implements constructor/destructor, native file/write handle management, OpenFile/ReadData, AddFile and Write. Uses the supplied IBaseFileSystem for storage and source-built tier1; the test explicitly blocks implicit vpklib.lib fallback. The older incompatible portal2_vpklib candidate is not used by this target.

Both embedded and multi-chunk fixtures pass: exact stdout fixture records and byte-for-byte archive files match the oracle, including preload/body bytes, CRC32, replacement append offsets and chunk rollover. Independent parsing checks the emitted v1 directory and payloads. Source tier1 emits three CDynamicFunction diagnostics on stdout; the runner preserves raw output and separately recognizes only those exact message patterns, while requiring all eleven fixture records and exact archives. Unknown extra output remains a failure. Evidence: vpk-native-embedded.json and vpk-native-multi.json.

The implementation compiler PDB matches all three native class layouts (vpk-native-implementation-layout.json). Archive, compiler PDB, probe EXE and PDB timestamps are fresh after build start, with hashes in vpk-native-build.json. Symbol audit shows the remaining named class methods are the four listing overloads and BuildFindFirstCache. Multipart authoring currently returns EPADD_ERROR rather than claiming unsupported behavior; broader format/error/path/threading and reopening tests remain. Only v1 loading is implemented. This is real source implementation progress, not a completed public VPK library or game integration. Seven legacy game archives remain and no DLLs were staged.


### Native VPK listing and insertion order (2026-11-06)

Implemented the four listing overloads and BuildFindFirstCache. The inherited directory-listing code initially returned garbage for a root wildcard and disagreed with the archive on null patterns. Inspected archive disassembly (build/vpk-reference-disassembly.txt), then rewrote directory enumeration with initialized bounded strings, retained cache trailing slashes, reference prefix/extension filtering and null-pattern behavior. Cache construction now frees previous owned entries and the temporary file list. The game development PDB lookup contained no GetFileAndDirLists function bodies, so this behavior evidence is explicitly from the legacy archive, not a retail-code comparison.

Expanded fixtures with nested and dotted directory names, sibling files and nine listing patterns. The first expanded run exposed a writer ordering difference despite identical parsed contents: newly added names must prepend at each directory level. Replaced sorted maps with ordered entries that preserve loaded order and prepend new names. Both embedded and multi modes now pass all 32 exact records and byte-identical archive files, with independent CRC/payload parsing. Reports: vpk-native-embedded.json and vpk-native-multi.json.

The updated symbol audit has no missing named CPackedStore methods; remaining archive-only names include compiler emissions and are not counted as public API gaps. Native layouts still pass. Fresh archive/PDB/probe timestamps and hashes are recorded in vpk-native-build.json. Multipart support, non-v1 formats, reopen/error/path/concurrency behavior and cache mutation remain incomplete or unverified. The source library is not linked into game consumers; seven legacy game archives remain.


### VPK multipart and reopen/update parity (2026-11-06)

Inspected AddFile archive disassembly and added a two-part fixture. The reference writes the same body for each descriptor, then stores preload data after the descriptor terminator; ordinary file-handle reads use the first body plus preload. Implemented this behavior with bounded descriptor allocation and retained the native layout. Duplicate detection now includes preload size as shown by the reference; chunk rollover uses strictly greater than the configured size. Exact-boundary behavior is supported by disassembly but not yet a dedicated fixture.

Extended the fixture to reopen for writing, change only an existing file preload length, append a new file and reopen again. This exposed replacement ordering: the file entry must move to the front of its directory while the enclosing directory/extension order stays unchanged. Corrected that ordering. Both embedded and external-chunk modes pass all 38 records and exact archive bytes; independent parsing verifies payloads and CRCs, including the multipart descriptors. Native layout verification still passes. Fresh archive/PDB/probe timestamps and hashes are in evidence/vpk-native-build.json.

Evidence: vpk-native-embedded.json, vpk-native-multi.json, vpk-native-implementation-layout.json. Current validation covers the exercised multipart/reopen profiles, not every count, format, I/O failure or concurrent operation. Non-v1 loading, broader mutation/cache/path tests and game integration remain outstanding. No game DLL was staged; seven legacy game archives remain.


### VPK legacy-format loading and malformed-input checks (2026-11-06)

The archive constructor disassembly accepts raw directory data and versioned headers <=1, and explicitly errors on versions above 1. Added native unversioned and version-0 loading alongside v1. A new inspect-only probe verifies metadata-only payloads in all three forms against the archive. Native-only fixtures reject seven malformed inputs without crashes: short header, oversized directory, short entry, missing terminators, unterminated string, missing part descriptor and overflowing payload range. Evidence: vpk-format-tests.json; raw output is preserved and only the exact known support-library diagnostics are excluded from record comparisons.

The loader now reads embedded content in blocks rather than one byte per filesystem call, and discards a directory if its embedded-content load is incomplete. Descriptor parsing checks part presence and integer ranges. The malformed tests are bounded fixtures, not exhaustive fuzzing or failure injection. V2 remains unsupported; the legacy oracle is not evidence of retail v2 behavior.

Both existing 38-record authoring/reopen/listing profiles still pass with exact archive bytes, and native layouts still match. Fresh archive/compiler-PDB/probe timestamps and hashes are updated in vpk-native-build.json. Game integration, mutation-cache behavior, additional I/O/path/threading validation and campaign regression remain. No deployed DLLs or original installations were changed.


### Native VPK game integration and startup test (2026-11-07)

The client now links portal2_vpk_native with the verified native header, and explicitly disables fallback to vpklib.lib. The generated project was checked in all configurations; the game compiler PDB passes native VPK layout verification. Six legacy archives remain. Client DLL/PDB timestamps are newer than this build start. Server outputs were unchanged and verified against their earlier successful build, not presented as newly rebuilt. All four deployed files were backed up and hash-verified in the isolated test mod (evidence/vpk-game-staging.json).

An initial launch exited before loading mod DLLs while another Source game was reported running. A restricted retry encountered Steam IPC access failures and did not reach the mod DLLs; its printed console tail was stale and is not validation evidence. Restarting only that verified test instance outside the sandbox loaded both isolated DLLs and sp_a2_triple_laser. The 60-second debugger run observed no crash, reached connected in-level state and recorded a successful portal shot, then detached leaving the game running. Evidence: build/logs/run-20261107-000340.txt and evidence/vpk-game-build.json. A viewmodel bone-access warning remains; startup success does not establish rendering, add-on VPK use or campaign correctness.

Broader VPK mutation/cache, failed I/O, concurrency and path tests remain, and v2 is not implemented. Original Steam and P2ASW files were not replaced.


### VPK enumeration during mutation (2026-11-07)

Added a dedicated mutation probe and tools/tests/run_vpk_mutation.py. The fixture builds the enumeration cache with one preload-only file, inserts a sibling and nested file, lists again, writes, lists again, then reopens and lists. All 79 records match the legacy library exactly (evidence/vpk-mutation-tests.json, including probe hashes and raw output). Probe executables were freshly linked; no game DLL was rebuilt or deployed.

The observed behavior distinguishes GetFileList from GetFileAndDirLists: direct file enumeration sees new entries immediately; directory enumeration retains its initial cached contents across AddFile and Write, and refreshes after reopen. This is a verified legacy behavior, not proof of retail authoring semantics. No automatic cache invalidation was added. The test covers sorted listings of preload-only embedded files and two successful insertions; replacement, error recovery, concurrent use and formatted/unsorted enumeration still require coverage.


### Source TrackIR wrapper candidate (2026-11-07)

Identified npsclient.lib as the Windows NaturalPoint driver wrapper. Added an excluded portal2_npsclient source target using the existing NPSClient.h packet declaration. It discovers the registered driver, verifies its two 200-byte signature fields, resolves typed stdcall entry points, performs the observed registration/version/request/profile/start sequence, and forwards tracking data and shutdown. Archive disassembly records the request mask 0x77 and profile ID 0x1e7e. Packet size 68, alignment 1 and signature size 400 are checked. No archive fallback or replacement driver is used by the candidate.

Separate source/reference probes pass seven absent-driver records and fourteen test-driver records, including exact packet values, unchanged output on missing driver, callback ordering and ignored shutdown errors. The deterministic DLL fixture is only under the build test directory; no registry changes or physical hardware are used. Evidence: nps-reference-tests.json, nps-source-build.json. Library/compiler-PDB and probe timestamps are newer than the build start, with hashes recorded.

The implementation intentionally bounds registry reads/signature comparisons and releases failed driver loads; these hardening choices are not exact malformed-input legacy parity. Registry discovery, NPS_Init orchestration, failed signatures, repeated initialization and real hardware remain to validate. Internal legacy globals and its no-op DllMain are not SDK API replacements. This target is not linked into the game: six legacy archives still remain and running/deployed DLLs were unchanged.


### TrackIR error paths, startup and game integration (2026-11-07)

Expanded the source/reference comparison to eight cases and 92 records per variant. It verifies both rejected signature strings, a signature callback error, missing export fallback, repeated initialization with the same driver, a failed later load retaining prior data callbacks, startup ordering and registration failure propagation. The full startup fixture checks window 0x1234, request mask 0x77, profile 0x1e7e, ignored intermediate errors, final start result propagation, and shutdown ordering despite callback errors. Both variants match every expected record. Tests redirect HKCU only inside each probe to a unique volatile test subtree, restore the mapping and delete the subtree; actual NaturalPoint settings are untouched.

Linked portal2_npsclient into the client and disabled npsclient.lib fallback. Updated the obsolete comment about the archive-provided no-op DllMain; the existing adapter initializer remains pending adapter migration. Client and server DLL/PDB timestamps are newer than this build start; generated link settings and hashes are recorded in nps-game-build.json. Backed up and hash-verified all four isolated-mod deployed files in nps-game-staging.json. The dependency audit now reports five legacy archives (bitmap, dmxloader, mathlib, particles, vtf).

Real TrackIR hardware and game input remain unverified. Reinitialization with different driver modules, concurrency and broader registry failure cases remain gaps. Startup smoke is recorded separately after the debugger finishes; integration is not a claim of complete SDK or hardware validation.

Startup result: build/logs/run-20261107-004946.txt loaded both staged mod DLLs and reached connected in-level state on sp_a2_triple_laser. No debugger exception occurred during the 60-second window. The debugger detached and left the game running. This does not exercise physical TrackIR input.


### Source polygon simplification (2026-11-07)

Restored the full supplied public polygon header to the maintained tree, with explicit vector and qualified tier1 includes. Added SimplifyPolygon to the source math library using archive-verified traversal/removal ordering, predecessor retention and strict per-vertex signed-area threshold. It preserves legacy behavior even when a sufficiently large threshold removes every vertex; no unverified three-vertex floor was introduced. QEM simplification and decomposition are declared by the supplied SDK header but remain unimplemented. CQuadricError methods identified in the symbol difference are already inline in the maintained header and are not by themselves proof of missing public methods.

Added mathlib_polygon_simplify to CMake/CTest. All 980,000 output bytes match the archive across 5,000 fixtures: counts zero through sixteen, clockwise/counterclockwise winding, convex/dented polygons, duplicate and collinear points, nonpositive and positive thresholds, translations and all three coordinate planes. Explicit square fixtures check the strict 0.5 threshold and next representable larger threshold. Independent count and ordered-subset assertions also pass. Existing 10,000-case polygon concavity/prism regression still passes. Evidence: polygon-simplify-source-validation.json and polygon-simplify-validation.xml. Fresh library/compiler-PDB and test timestamps/hashes are recorded.

The symbol audit now finds 943 common and 420 reference-only symbols; the latter include inline/compiler emissions and are not a missing-API count. SimplifyPolygon is no longer missing. Math remains a candidate, and no game DLL was built or deployed for this change. Five legacy game archives and the remaining native-interface work remain.


### Source quadric-error polygon simplification (2026-11-07)

Implemented SimplifyPolygonQEM in polygon_qem.cpp using the supplied CQuadricError API. Each vertex receives the polygon plane plus the two incident edge-plane quadrics. The algorithm scans edges in input order, accepts strictly lower errors, tests both endpoints when optimal placement is disabled, otherwise solves the combined quadric, collapses the chosen edge, and recomputes the three affected vertex quadrics. It retains the reference four-vertex floor and first-candidate tie behavior.

The initial test isolated two real rounding differences. CQuadricError::InitFromTriangle now preserves the compiled SDK multiplication grouping (including scale-first cross coefficients), while its layout and mathematical definition stay unchanged. The source Cholesky solver was compiled with SSE rather than SSE2 scalar settings; matching the archive's observed sqrtss/divss/mulss operations removes accumulated optimal-position drift. Cholesky source now uses /fp:strict and /arch:SSE2 on the verified Windows build. No archive calls or behavior shims are used by the source library.

Both the all-source test and the algorithm-only test (legacy primitives as an oracle isolation tool) now match every one of 392,000 bytes across 2,000 fixtures, covering both placement modes, five error limits and zero to sixteen input vertices. Output count/four-vertex floor, finite results and endpoint membership are independently asserted. The comparison was tightened to exact bytes after resolving the numerical cause. Cholesky, area simplification and concavity/prism regressions pass as well: five CTests total. Evidence: polygon-qem-source-validation.json and polygon-qem-validation.xml. Fresh library/compiler-PDB/test timestamps and hashes are recorded.

Symbol coverage is now 958 common and 405 reference-only symbols, including compiler/inline emissions. Decomposition remains missing. QEM tests still need arbitrary orientation, degenerate geometry and broader conditioning cases; the tested profiles do not establish complete math or platform parity. Math remains a candidate library and deployed game DLLs were not changed.


### Polygon decomposition reference fixtures (2026-11-07)

Added an excluded polygon_decompose_reference_probe and repeatable run_polygon_decompose_reference.py runner. Six clockwise planar shapes (triangle, square, L, U, collinear-edge square, rectangular hole) pass both full and incremental APIs: twelve cases with independent area conservation, convexity, valid-index and bounded-iteration checks. Exact partition order and each incremental remaining boundary/first-index are retained in evidence/polygon-decompose-reference.json. The hole case begins by bridging the hole into the outer index loop and emits no partition on that first step, so the wrapper must reuse its empty partition rather than append a result immediately. Full and incremental fixture outputs agree. Fresh probe DLL-independent executable/PDB timestamps and hashes are recorded.

DIA identified DecomposePolygon_Step at RVA 51824 (4695 bytes) and DecomposePolygon at RVA 57696 (113 bytes) in this reference executable; signatures are recorded in polygon-decompose-reference-functions.json. Source decomposition is still unimplemented. These fixtures are reference evidence for the pending source implementation, not a library-completion claim. Game DLLs were not changed.

REA/Ghidra completed successfully (exit 0); the complete normalized decompilation is retained in evidence/polygon-decompose-step-decompile.json. Its inspected control flow grows a convex partition in both directions, rejects candidates containing other nonduplicate vertices, bridges intersecting/enclosed holes, then removes the accepted interior indices. The former session 88616 is terminal and must not be treated as a pending analysis.

### Polygon decomposition containment and driver (2026-11-07)

Added source IsPointInPolygon and PointsInsideConvexArea in polygon_containment.cpp, preserving unnormalized edge-plane tolerance, Z/Y/X accumulation, half-open cyclic ranges and componentwise duplicate-vertex exclusion. The excluded reference harness calls the archive's private optimized functions using DIA/disassembly-verified registers and RVAs. Its input image SHA-256 is enforced before running; these test-only calls are never part of the SDK library or game. Rebuilding that reference executable requires revalidating its bindings. Ordinary linking cannot call these private symbols.

The 5,000-case containment comparison passes exactly (40,000 bytes), with convex polygons of 3�12 vertices, interior/exterior and near-vertex samples, coordinate-plane permutations, translations, wrapped point indices and negative/wrapped scan ranges. Independent center inclusion, exterior exclusion and duplicate exclusion checks pass. This does not yet cover arbitrary plane orientation or all degeneracies.

Added the source DecomposePolygon outer driver in its own translation unit. The isolated driver test uses the legacy incremental step and compares all twelve existing full/step fixtures exactly, including reuse of the empty partition after bridging a hole. The test renames only the source driver symbol to avoid a duplicate definition from the reference archive. DecomposePolygon_Step, line/diagonal intersection and hole-selection implementation still remain; no full native decomposition claim is made. The source driver presently has an unresolved step dependency until that implementation is completed.

Evidence: polygon-decompose-helpers-validation.json, polygon-decompose-driver-validation.json, polygon-containment-reference-binding.json, and polygon-decompose-helpers-validation.xml. Fresh source math archive/compiler PDB and candidate/reference/driver EXE/PDB timestamps and SHA-256 values were checked. Math remains a candidate, with five legacy game archives remaining. This change did not build or deploy game DLLs.


### Native line-intersection prerequisite (2026-11-07)

While tracing polygon hole selection, found that the existing CalcLineToLineIntersectionSegment implementation unconditionally dereferenced both optional point outputs. The reference polygon routine supplies null for those pointers. Moved the implementation from mathlib_base.cpp into line_intersection.cpp and restored the observed Portal 2 behavior: both parameter outputs remain required; point outputs are written only when both point pointers are non-null; failed/degenerate queries preserve all outputs. Dot products retain the reference Z/Y/X accumulation and the existing strict 1e-6 degeneracy threshold.

The dedicated translation unit uses strict SSE2 arithmetic. The initial out-of-line scalar dot helper was emitted with x87 arithmetic because of the x86 float-return ABI; marking it inline permits the observed scalar SSE evaluation and removes the exact-comparison differences. No tolerance was widened. The test now matches all 720,000 bytes across 5,000 geometries and four optional-point masks (20,000 calls), including random/skew lines, parallel lines, zero-length and near-degenerate lines, known crossings, sentinel preservation on failure and mask independence. Both-null and individually-null cases are covered. NaNs/infinities and input/output alias combinations remain outside this fixture scope.

The existing 10,000-case geometry regression passes after rebuilding its missing reference executable. Evidence: line-intersection-source-validation.json and line-intersection-validation.xml. Fresh archive/compiler PDB and all four test EXE/PDB timestamps and hashes were verified. The running game is untouched; no DLL deployment occurred. This removes a prerequisite bug but does not finish decomposition, the five remaining legacy game archives or interface migration.

Further decomposition analysis: LineSegmentIntersectsPolygon is private at RVA 45248 (660 bytes), with vA passed in ESI and the other eight arguments on the stack. FindLineSegmentIntersectingDiagonal is at RVA 46080 (255 bytes) with ordinary cdecl parameters. The hash-verified reference probe remains b89a47eb50f416a5b98d0b7d9a6b8ece11b2e2626781e30b61d1b2273ee06ce8. Its line-intersection epsilon read from the image is 0.001f. The compiled routine ignores CalcLineToLineIntersectionSegment's return value and applies unusual parameter bounds; these need reference fixtures before implementing hole selection rather than assuming a textbook segment test.


### Polygon edge and hole selection (2026-11-07)

Added source LineSegmentIntersectsPolygon and FindLineSegmentIntersectingDiagonal in polygon_intersection.cpp. The implementation preserves reference nearest-time selection, tolerances, edge endpoints, endpoint-side comparisons and first-hole tie behavior. The compiled routine accepts the polygon edge parameter above 0.001 without an upper bound; this observed behavior was retained rather than replaced with a textbook bounded segment intersection. Source uses the independently verified line solver and no legacy archive calls.

A 5,000-case multi-hole test covers 3�8-vertex polygons, three translated coordinate planes, random phase/radius/query segments, nearest selection across three holes and empty hole lists. Return/time/index and untouched-output invariants pass. All defined output fields compare bitwise against private reference functions in the hash-checked oracle image. The reference test support uses ESI for the private line routine and ordinary cdecl for the hole routine; this is excluded test infrastructure, not production ABI adaptation.

The archive ignores line-solver failure and subsequently reads uninitialized or stale parameters. The fixture independently classifies these failures using the separately tested solver; exactly three direct queries and nine multi-hole queries contain such edges. Their undefined reference output fields are excluded, with the case indices recorded in polygon-intersection-source-validation.json. Initial unfiltered comparison showed differences at cases 2369 and 4246, including a pointer-like subnormal time. This is not reported as full bitwise parity. The source explicitly skips failed intersections, and direct source-only tests verify zero-length diagonals and all-degenerate polygons produce no intersection and preserve ancillary outputs. The exclusion counts are fixed assertions, not an adjustable tolerance.

Fresh library/compiler-PDB and both EXE/PDB timestamps and hashes were verified. Evidence: polygon-intersection-source-validation.json and polygon-intersection-validation.xml. DecomposePolygon_Step still needs implementation and broader topology validation; math remains a candidate, five game archives remain, and no game DLLs were built or deployed.


### Source incremental polygon decomposition (2026-11-07)

Implemented DecomposePolygon_Step in polygon_decompose_step.cpp and connected it to the source driver and verified containment/intersection helpers. It scans for a concave start, grows a convex region forward or backward with closure checks, trims regions containing other nonduplicate vertices, resolves intersecting/enclosed holes, splices bridges with duplicated endpoints and removes accepted interior indices. The original first-index update and empty-partition behavior are preserved. Decomposition-specific turn accumulation orders match the inspected compiled routine. All production operations are source-built and use native declarations; no reference archive calls are present in these routines.

The six original full/step fixtures pass exactly, including the rectangular hole's bridge and subsequent partitions. A new 1,000-case radial polygon test covers 3�18 vertices, convex/concave polygons, varied initial indices and translated XY/YZ/ZX planes. All 1,456,000 output bytes match: step counts, final first-index, remaining boundary and each partition's ordered indices. Independent checks verify bounded incremental termination, valid indices, convexity, signed-area conservation, absence of proper pairwise edge crossings and absence of partition-centroid containment in another partition. The full driver also agrees on fixtures whose initial index is zero.

These tests do not establish arbitrary topology support: multi-hole arrangements, arbitrary plane normals, near-degeneracies and malformed inputs still require wider validation. ResolveHole safely stops if no intercept is returned, while the archive assumes an intercept; the already documented failed line-solver hardening remains. Math is still a candidate and has not been deployed into gameplay.

Evidence: polygon-decompose-source-validation.json, polygon-decompose-native-validation.json and polygon-decompose-native-validation.xml. Fresh source archive/compiler PDB and three EXE/PDB pairs were checked. The symbol audit now reports 1,020 common symbols, 343 reference-only and 370 candidate-only. Both public decomposition APIs are present. Remaining differences still include compiler/inline/private emissions and are not a missing-public-API count; MatrixTransformPlane is among the remaining named entries needing audit. Five legacy game archives and the interface migration remain. No game DLL rebuild or deployment occurred.


### Plane-transform API and complete math suite (2026-11-07)

Replaced the local inline VMatrix MatrixTransformPlane body with the supplied Portal 2-style external declaration and a source implementation in plane_transform.cpp. The implementation preserves reference row/distance accumulation and the existing orthogonal-transform convention; it does not silently substitute a general inverse-transpose transform. Type/sign metadata remains caller-owned. A snapshot of the input makes in-place transforms defined; the inspected archive alias branch instead reads an uninitialized temporary, so source alias results are checked against the defined non-alias result.

The dedicated test passes 5,000 matrices (80,000 exactly matching bytes), including identity, known translation, randomized scale/shear matrices and nonunit normals. Metadata preservation is checked in both normal and source in-place calls. Fresh source archive/compiler PDB and both EXE/PDB pairs were verified. Symbol audit: 1,021 common, 342 reference-only and 370 candidate-only; MatrixTransformPlane now has the native library symbol.

Rebuilt mathlib-validation-build successfully using serial MSBuild after the initial parallel invocation exited without a diagnostic. All 37 mathlib-labeled CTest tests passed in 57.58 seconds, including the new decomposition/intersection tests and existing primitives, geometry, noise, SIMD, expression and algorithm-isolation fixtures. Their established tolerances and documented undefined-oracle exclusions still apply; this is not an exhaustive or cross-platform proof. Evidence: plane-transform-source-validation.json and mathlib-full-validation.xml; build log mathlib-full-validation-build.log. The next integration step is an isolated source-math client/server build, followed by runtime validation. Math remains a candidate and five legacy game archives remain. No game DLLs were built/deployed this turn.


### Source-math game integration build (2026-11-07)

Configured the existing Win32 CMake build with PORTAL2_EXPERIMENTAL_SOURCE_MATHLIB=ON. Both client and server successfully rebuilt and linked into mathlib-integration/bin/RelWithDebInfo. The JPEG child build failed under the restricted process environment; the authorized external-process retry completed. Native math is explicit in both generated project dependencies and mathlib.lib is in IgnoreSpecificDefaultLibraries. Link maps contain 688 client and 644 server source-math symbol contributions and no legacy mathlib contributors. The COFF game-object audit found zero references to missing math symbols across 715 client and 609 server objects. These checks do not prove unbuilt SDK consumers or all behavior.

Fresh local DLL/PDB times: client 2026-11-07 04:21:10, server 04:23:47. All four files are newer than the recorded build start, and SHA-256 hashes are recorded in mathlib-game-build-20261107.json. Existing mod DLL/PDB files were backed up, copied with metadata, and hash-verified at build/cmake/source-math-baseline-20261107-0424. Nothing was deployed; original Steam and P2ASW files remain untouched.

Runtime test is pending because the earlier Portal 2 test process (PID 10724, started 01:37:58 local) remains running. An asynchronous question asks whether to close/restart that test session or keep it running; no answer has arrived as of this record. Do not terminate it merely because time elapsed. The cache currently remains experimental math ON, so subsequent builds still write the isolated mathlib-integration outputs. Default CMake option remains OFF; five legacy archives remain in the baseline migration inventory until integration is accepted. Resume with process state/user answer, stage only the four verified mod files once the game is closed, verify deployed hashes, then run the debugger. If user keeps playing, continue independent SDK work without interrupting the session.


### Bitmap candidate: mipmap dimension APIs (2026-11-07)

Added the excluded portal2_bitmap source candidate and bitmap-validation-build target. The first implementations are both GetMipMapLevelDimensions overloads and GetNumMipMapLevels. The inspected archive distinguishes the overloads: the 2D pointer form clamps only while advancing levels, while the 3D reference form clamps even at level zero. Negative shifts are reproduced using defined signed division/remainder arithmetic, without assuming another platform's signed-right-shift behavior. Sequential assignments preserve aliased output arguments.

All 320,000 output bytes match the legacy archive across 10,000 cases, including 1,728 combinations of special dimensions, random large dimensions, negative/zero levels, INT_MIN/INT_MAX, 2D and 3D aliasing. Independent bit-length mip-count and clamp invariants pass. Fresh archive/compiler PDB and two EXE/PDB pairs were checked; evidence is bitmap-mips-source-validation.json and bitmap-mips-validation.xml.

This is the start of the bitmap library, not its replacement. Native Bitmap_t in the supplied snapshot has stride/ownership fields absent from the current public header; its migration must be verified before switching callers. Metadata, memory sizing, conversions, compression, file I/O, resampling and other APIs remain. No bitmap linkage or game deployment changed. Source-math integration binaries remain ready and backed up, awaiting the existing restart question; PID 10724 was still running at the latest check. Five legacy archives remain in the baseline inventory.


### Source math game smoke test — 2026-11-07

Deployed the verified client/server DLLs and PDBs from the isolated mathlib-integration output to the test mod after user authorized testing. All four hashes matched build evidence and timestamps were newer than build start. Triple Laser loaded under the debugger; the 60-second run recorded no crash and detached leaving the game running. Log: `build/logs/run-20261107-053228.txt`. This validates startup and map loading only, not campaign regressions or full API/platform coverage. Other legacy libraries and adapters remain.


### Source bitmap format metadata — 2026-11-07

`src/bitmap/imageformat_info.cpp` now provides the stable image-format metadata table, including UNKNOWN and all 61 enumerated formats. The Win32 reference comparison verifies all names and fields exactly (6,696 serialized bytes), plus 12-byte layout and field offsets. Historical reference values, including swapped ATI names and R16F table flags, are intentionally preserved rather than silently normalized. The 10,000-case mipmap comparison still passes. Fresh library and candidate executable/PDB timestamps and hashes are recorded in `evidence/bitmap-formats-source-validation.json`. This source candidate is not game-linked; conversion, filtering, image I/O, sizing and native Bitmap_t remain before replacing bitmap.lib. Portal 2 native ABI and additional platforms require further validation.


### Source bitmap memory sizing — 2026-11-07

`src/bitmap/image_memory.cpp` implements both GetMemRequired overloads and forward/reverse mip byte offsets without calling the legacy archive. Explicit unsigned arithmetic preserves the engine ABI low-32-bit result for oversized allocations. Compressed block dimensions, volume-depth rules, adjusted-height output and partial/full mip chains match the current Win32 reference, including its zero result for DXT1_ONEBITALPHA sizing. The differential suite covers all 62 metadata entries and 95,232 cases (3,047,424 bytes exactly equal), odd/zero/negative dimensions, large allocations and partial/full chains. Known-size and overload/null-output checks also pass. All three bitmap tests passed after the final edit. Fresh library/PDB and candidate EXE/PDB timestamps and hashes: `evidence/bitmap-memory-source-validation.json`. Still candidate-only: conversion, filtering, image I/O, Bitmap_t and remaining APIs are required before game integration.


### Source bitmap orientation — 2026-11-07

Added RotateImageLeft, RotateImage180 and SwapAxes in `src/bitmap/image_orientation.cpp`, supporting aliasing without a legacy-library call. Reference-defined behavior matches exactly across 3,600 cases (14,875,200 bytes), including odd square dimensions, unchanged odd center rows/columns, all formats and compressed rejection. The reference SwapAxes implementation has a four-byte temporary: wider pixels corrupt its return address (captured in `build/logs/bitmap-orientation-reference-debug.txt`). Those 120 cases are excluded from differential comparison and independently checked in the source implementation against mathematical transpose and twice-transposed identity; the source uses a 16-byte temporary. All four bitmap tests pass. The archive oracle requires legacy runtime dependencies in its test executable only; the candidate links only portal2_bitmap. Fresh library/test artifacts are recorded in `evidence/bitmap-orientation-source-validation.json`. Candidate remains unintegrated: flips, conversion, filtering, image I/O and native Bitmap_t still need implementation/validation.


### Source bitmap flips — 2026-11-07

Added horizontal and vertical flips in `src/bitmap/image_orientation.cpp`. Source code swaps bytes directly in-place and copies tightly-packed source rows into optional destination strides without temporary stack allocations. All 23,424 reference cases match exactly; 384 wide-pixel horizontal alias cases are checked independently rather than relying on the archive fixed temporary. Every tested output is also checked against a mathematical flip, including padding and guard bytes and separate-source preservation. Tested dimensions are 0,1,2,3,4,7,8,16 across all formats, packed distinct/in-place buffers and distinct padded destinations. All five bitmap tests pass. Negative strides, padded aliasing and partial overlap remain unvalidated. Six fresh build artifacts are hash/timestamp recorded in `evidence/bitmap-flips-source-validation.json`. Conversion, filtering, image I/O, Bitmap_t and remaining APIs still prevent replacing bitmap.lib in the game.


### Source bitmap gamma correction — 2026-11-07

`src/bitmap/image_gamma.cpp` implements ConstructGammaTable and both GammaCorrectRGBA8888 overloads. The float/double rounding stages match the reference; nonfinite/out-of-range conversion is explicit rather than undefined. RGB correction preserves destination alpha, whereas equal-gamma distinct-buffer copying includes alpha. A local table replaces shared mutable cache state. All 1,000 tables and 4,000 image cases match exactly (4,480,000 bytes); tests include selected zero/negative gamma pairs, same/distinct buffers, zero width/depth, positive monotonicity/endpoints, guards and source/alpha preservation. All six bitmap tests pass. Six freshly built library/test artifacts are recorded in `evidence/bitmap-gamma-source-validation.json`. This does not establish every rounding boundary or additional-platform behavior. Candidate remains unintegrated pending pixel conversion, filtering, image I/O, Bitmap_t and remaining APIs.


### Source byte-channel conversion rows — 2026-11-07

Added nine internal nonoverlapping row converters in `src/bitmap/image_conversion_rows.cpp`: RGBA to ABGR/RGB/BGR/ARGB/BGRA/BGRX and RGB/BGR/BGRA to RGBA. Explicit byte-channel mappings preserve unused destination bytes and insert opaque alpha where appropriate; no alignment or endianness assumptions. All 4,626 cases match the archive public dispatcher on single rows, with independent expected mappings and whole-buffer/source checks. Private archive row symbols cannot be linked directly, so reference-only wrappers call ConvertImageFormat; the candidate never does. All seven bitmap tests pass. Six fresh artifacts are recorded in `evidence/bitmap-conversion-rows-source-validation.json`. General ConvertImageFormat dispatch, additional formats and row-stride handling are still pending, along with filtering, file I/O and native Bitmap_t. No game library replacement/deployment is claimed.


### Source intensity, alpha and bluescreen rows — 2026-11-07

Extended `src/bitmap/image_conversion_rows.cpp` with ten conversions between RGBA8888 and I8, IA88, A8, RGB888_BLUESCREEN and BGR888_BLUESCREEN. Reference single-precision intensity weighting/truncation is preserved; A8 replicates alpha to all four RGBA channels; exact blue key decodes to transparent black and only zero alpha encodes as key blue. All 1,000 rows match the public archive dispatcher exactly (1,088,000 bytes), including black/white, key colors and alpha zero/one; source and guard preservation pass. All eight bitmap tests passed. Six fresh build artifacts are recorded in `evidence/bitmap-special-rows-source-validation.json`. The candidate now has 19 conversion row routines, but general dispatch, other formats, strides, filtering, file I/O and native Bitmap_t remain before game integration.


### Source packed 16-bit pixel rows — 2026-11-07

Added eight conversion rows between RGBA8888 and BGR565, BGRX5551, BGRA5551 and BGRA4444 in `src/bitmap/image_conversion_packed.cpp`. Explicit little-endian reads/writes support unaligned input without host-endian assumptions. All 65,536 packed words in each format at two alignments match the reference public dispatcher, plus 524,288 RGBA packing inputs. Round trips preserve words except the unused BGRX bit; source and destination guards pass. BGRA4444 retains the reference expansion maximum of 240. Exact comparison covers 6,684,672 bytes; all nine bitmap tests passed. Six fresh artifacts: `evidence/bitmap-packed-rows-source-validation.json`. Source bitmap now has 27 row converters but still lacks general dispatch/strides, other formats, filtering, file I/O and native Bitmap_t; no game replacement is claimed.


### Source channel-order and UV rows — 2026-11-07

Added nine rows: ABGR/ARGB/BGRX to RGBA and RGBA to/from UV88, UVWQ8888 and UVLX8888. UV88 expansion clears blue and alpha; UVWQ/UVLX retain raw channel bytes. The channel suite now checks 18 format pairs over 9,252 aligned/unaligned rows (10,066,176 exact bytes) against the reference dispatcher, with independently checked mappings and untouched guards/source. There are now 36 source row converters. Consolidated CMake bitmap tests through one function, preserving reference-only archive/runtime linkage and source-only checks. All nine tests passed after rebuild. Fresh artifacts: `evidence/bitmap-channel-rows-source-validation.json`. General conversion dispatch/strides, float/compressed handlers, filtering, image I/O and native Bitmap_t remain; no game deployment is claimed.


### Source byte-to-float pixel rows — 2026-11-07

Added RGBA8888 to R32F, RGB323232F and RGBA32323232F in `src/bitmap/image_conversion_float.cpp`, using explicit single-precision reciprocal scaling and unaligned-safe stores. All 3,084 rows match the reference dispatcher bit-for-bit (12,829,440 bytes); independent checks cover rational scaling within 1e-7, exact endpoints, all 256 channel values, counts 0 through 256, four alignment offsets and source/guard preservation. All ten bitmap tests pass. Six fresh artifacts: `evidence/bitmap-float-rows-source-validation.json`. There are 39 source row converters; reverse HDR/half-float, compressed conversion, dispatch/strides, filtering, file I/O and native Bitmap_t remain before game integration.


### Source byte-to-half rows — 2026-11-07

Added RGBA8888 to RGBA16161616F using the supplied Portal 2 float16 normal-value rule (exponent rebias and mantissa truncation) with explicit unaligned little-endian stores. All byte inputs yield zero or a positive normal half; this is not yet a general HDR/float16 converter. The combined float-row suite now matches 4,112 cases exactly (17,105,920 bytes), including all byte values, four alignments, zero-length rows, source/guard preservation and independently decoded half values within 0.0005. All ten bitmap tests pass. Six fresh artifacts and supplied-header provenance are in `evidence/bitmap-half-rows-source-validation.json`. There are 40 source row converters; general HDR/half, compressed formats, dispatcher/strides, filtering, file I/O and native Bitmap_t remain before integration.


### Source half-float decoding — 2026-11-07

Added half RGBA to float RGB/RGBA row conversion following supplied Portal 2 float16 semantics: signed infinity saturates to 65504, NaN becomes positive zero, signed zero and subnormals are preserved. All 65,536 half bit patterns in each channel at four alignments match the reference dispatcher, plus independent exact mathematical decoding, zero-length, source and guard checks. The 2,048 rows match 8,519,680 bytes exactly. All eleven bitmap tests pass. Six fresh artifacts and supplied-header provenance are recorded in `evidence/bitmap-half-decode-source-validation.json`. There are 42 source conversion rows; full float-to-half/HDR conversion, compressed formats, dispatcher/strides, filtering, file I/O and native Bitmap_t remain before integration.


### Source HDR float-to-half encoding — 2026-11-07

Added RGB323232F to RGBA16161616F using explicit bit-field math for Portal 2 truncation, signed zero/NaN behavior, underflow and finite saturation. Reference leaves destination alpha untouched; source preserves it. All 4,096 rows match the dispatcher exactly (8,650,752 bytes), covering decoded half values and adjacent floats, deterministic random bit patterns, four alignments, zero length, source/guard/alpha preservation and an independent frexp/floor quantizer. All twelve bitmap tests passed. Six fresh artifacts plus source provenance: `evidence/bitmap-half-encode-source-validation.json`. There are 43 source row converters. HDR integer/tone-map paths, compressed formats, general dispatch/strides, filtering, file I/O and native Bitmap_t remain before integration.


### Source HDR integer conversion rows — 2026-11-07

Added three RGBA16 integer/float conversion rows, preserving the reference scales: integer to RGB float divides by 4096, integer to half divides by 65536, and half to integer multiplies by 4096 with clamping and truncation. All 65,536 words per channel across four alignments match the reference in 3,072 rows (9,633,792 exact bytes), with independent mathematical checks and source/guard preservation. All thirteen bitmap tests passed. Six freshly rebuilt artifacts and hashes are recorded in `evidence/bitmap-hdr-integer-source-validation.json`. There are 46 source row converters. The candidate remains separate from the game; tone-map/compressed conversions, dispatcher/strides, filtering, image I/O and native Bitmap_t remain.


### Source HDR float-to-integer rows — 2026-11-07

Added RGB323232F to RGBA16161616 with reference upper saturation, signed truncation and low-word behavior for negative inputs, and opaque alpha. NaN and negative overflow are explicitly handled without undefined C++ casts. All 4,096 rows match the legacy dispatcher exactly (8,650,752 bytes), covering half-derived values and adjacent floats, random float bit patterns, four alignments, zero length, source/guards, and independent double/fmod expectations. All fourteen bitmap tests passed. Six fresh artifacts and hashes: `evidence/bitmap-hdr-encode-source-validation.json`. There are 47 source row converters. Tone-mapping requires whole-image FloatBitMap_t processing, so it must not be substituted with per-row clipping. Full conversion dispatch/strides, compressed formats, filtering, image I/O and native bitmap classes remain before game integration.


### Source image conversion dispatcher — 2026-11-07

Added the public ConvertImageFormat entry using the verified row routines, an RGBA intermediate, distinct source/destination strides, same-format copies and the BGRA-to-BGRX direct copy. Preserves separate HDR entry rules rather than forcing all formats through byte RGBA. All 361 pairs among 19 byte/packed formats match the reference across 8,664 three-row cases (17,743,872 exact bytes), including zero width and padded strides; source, padding and guards are checked. All fifteen bitmap tests pass. Fresh candidate/library timestamps and hashes plus unchanged reference hashes are recorded in `evidence/bitmap-dispatch-source-validation.json`. This remains an incomplete, non-game-linked candidate: HDR dispatcher strides, compressed codec/copy paths, tone mapping, unsupported-format behavior and alias/negative-stride cases require further work/validation, followed by filtering, I/O and native bitmap classes.


### Source DXT1 and DXT5 decoding — 2026-11-07

Added shared native DXT1/DXT5 decoding and connected both to ConvertImageFormat for nine reference-supported byte/packed output formats. Small mips crop padded blocks; decode uses local palettes with explicit little-endian reads. Preserved reference transparent cyan RGB and DXT5 packed-alpha low-bit assignment (the latter was identified by a failed comparison and corrected from disassembly). Each codec matches 18,432 images exactly (29,491,200 bytes), with both palette modes, equal endpoints, multi-block layouts, unaligned buffers, guard/source checks and hand-calculated palettes/alpha ramps. All seventeen bitmap tests pass. Fresh source-library/candidate timestamps and hashes plus reused reference hashes: `evidence/bitmap-dxt-source-validation.json`. The source candidate remains outside the game; ATIxN, compression, broader edge/stride coverage, tone mapping, filtering, image I/O and native bitmap classes remain.


### Source ATI decoding and compressed dispatch contracts — 2026-11-07

Added ATI1N/ATI2N to BGRA decoding with shared local scalar interpolation used by DXT5. ATI1N writes red; ATI2N writes red/green; blue and alpha clear. All 16,384 images match the reference exactly (26,214,400 bytes), with independent selector/interpolation checks, all endpoint byte values, both modes/equal endpoints, small mips, multi-block layouts and four alignments. Added 408 compressed dispatch checks (419,424 exact bytes): identical-format copies including alias and ignored strides, plus rejected nonzero-stride decoding. Corrected DXT1_ONEBITALPHA same-format handling to the reference successful zero-byte operation. All nineteen bitmap tests pass, including DXT5 after refactoring its scalar decoder. Artifact timestamps/hashes and coverage: `evidence/bitmap-ati-source-validation.json`. Candidate remains outside the game. Compression, broader partial-block dimensions, HDR dispatch/tone mapping, filtering, I/O and native bitmap classes remain.


### Native Portal 2 Bitmap_t candidate — 2026-11-07

Copied the supplied native header unchanged into the candidate include directory and implemented its allocation/ownership, color access, logical copies, cropped images and clipped/overlapping blits in `src/bitmap/bitmap.cpp`. This differs from the old public Bitmap_t: the native class has stride and ownership and uses malloc/free. Client PDB extraction confirms size 28 and field offsets 0/4/8/12/16/20/24; tests verify this layout and the supplied API contracts, including borrowed buffers, ownership transfer, padded rows, repeated allocation and self-blits. All twenty bitmap tests pass (nineteen reference comparisons plus one native contract test). Four fresh artifacts, header provenance and limitations are in `evidence/bitmap-native-source-validation.json`. The old public header remains in place for legacy callers; native header selection is currently limited to the candidate implementation/test, preventing mixed-layout integration. Native retail behavior and allocator boundaries are not yet validated. Remaining image I/O must be written against this native class; FloatBitMap, filtering, compression, remaining dispatch work and game caller migration remain.


### Source PFM image loading — 2026-11-07

Added PFM header parsing and R32F/RGB323232F/RGBA32323232F loaders against native Bitmap_t and the source CUtlBuffer candidate. Preserved reference cursor reset, strict PF/Pf line recognition, bottom-up rows, caller scale, opaque RGBA alpha, and RGB-triple input consumption even for R32F output. Truncated input is rejected before replacing the caller bitmap (source-only robustness check). All 750 valid image fixtures match reference pixel bytes exactly (3,072,000 bytes), with independent expected values. The oracle uses its legacy Bitmap_t internally; comparison serializes pixels and does not mix layouts. All twenty-one bitmap tests pass. The initial link correctly failed on missing tier0 imports; adding the engine import dependency to the test target fixed it. Six fresh artifact timestamps/hashes and limitations: `evidence/bitmap-pfm-source-validation.json`. Big-endian/broader malformed inputs, image autodetection and other file formats remain unverified/unimplemented; no game integration or complete PFM standards compliance is claimed.


### Source TGA buffer loading — 2026-11-07

Added TGAHeaderSize, buffer GetInfo and buffer LoadRGBA8888 with local palette/packet state: raw grayscale, raw/RLE 24/32-bit truecolor and indexed images with 24/32-bit palettes. Preserved reference header metadata, ID skipping, cursor offsets, row orientation behavior and the distinct reversed-byte order of 32-bit palette entries. All 864 row-contained fixtures match reference pixels exactly (884,736 bytes). A second 864-fixture source-only pass allows cross-row packets: reference DecompressRow retains the run count globally but stores the repeated pixel on its stack, producing uninitialized pixels on later rows; source preserves that pixel for the whole image. The observed reference failure and disassembly justify excluding those cases from exact oracle comparison rather than reproducing undefined values. All twenty-two bitmap tests pass. Six fresh artifacts and coverage: `evidence/bitmap-tga-source-validation.json`. Remaining TGA work includes 16-bit palettes, malformed input coverage, file-name overloads, gamma/mipmap Load and writing; PSD/autodetection, compression/filtering/FloatBitMap and game integration also remain.


### TGA palette completion and buffer writing — 2026-11-07

Added the missing 8-bit grayscale palette path. Inspection corrects the earlier gap note: the reference palette reader implements 8/24/32-bit entries and has no implemented 16-bit path. Loader coverage now includes 1,056 reference fixtures (1,081,344 exact bytes), another 1,056 source fixtures permitting cross-row packets, and every byte truncation of small fixtures with output/dimension preservation. Added a minimum encoded-payload check before allocating image memory. Implemented TGAWriter::WriteToBuffer with reference format aliases, header bytes, append behavior and pixel conversion. All 720 writer cases match exactly (1,480,320 bytes), with independent header/prefix/source checks and color round trips. All twenty-three bitmap tests pass. Ten artifacts freshly built this turn and hashes: `evidence/bitmap-tga-write-source-validation.json`. File-name overloads, gamma/mipmap Load, allocation-free large-image writing, PSD/autodetection, filtering/compression/FloatBitMap and game migration remain.


### Source PSD header queries — 2026-11-07

Implemented buffer IsPSDFile and PSDGetInfo with explicit big-endian header reads and cursor preservation. Matches the reference validation of signature/version/8-bit depth, channel-based format selection, dimensions and gamma; mode and dimensions are not decoding validation. All 7,200 reference cases match exactly (230,400 bytes), including rejected headers and nonzero input offsets. Source-only checks cover 37,440 truncated headers, preserving outputs, cursor and valid buffer state. All twenty-four bitmap tests pass. Six newly linked library/test artifacts have verified fresh timestamps and hashes in `evidence/bitmap-psd-info-source-validation.json`. Initial test compile failed on a missing initializer_list include; corrected before validation. PSD pixels/resources/file-name APIs, other remaining bitmap work and game migration remain; no game DLL was deployed for this candidate work.


### Source PSD composite pixel decoding — 2026-11-07

Implemented PSDReadFileRGBA8888 for native Bitmap_t: 8-bit grayscale, indexed palette, RGB and CMYK; raw/PackBits channels, optional transparency including the fifth CMYK channel, section skipping and nonzero buffer offsets. All 1,080 fixtures match reference bytes exactly (4,423,680 bytes), with independently calculated pixels across single/multiple rows and 129-pixel packet boundaries. Source-only checks reject truncated small fixtures without replacing the caller image and verify PackBits no-op/invalid row behavior. The source validates compressed row lengths; the reference skips the table and mishandles control 128 as a 129-byte run. All twenty-five bitmap tests pass. Six freshly built artifact timestamps/hashes: `evidence/bitmap-psd-source-validation.json`. PSD filename/resource APIs, image autodetection, remaining bitmap filtering/compression/FloatBitMap and game migration remain. ZIP and non-8-bit PSDs are unsupported; large-allocation failure policy remains to review. No game DLL was deployed for this candidate work.


### Source PSD resource metadata — 2026-11-07

Implemented PSDGetImageResources and both resource/file-info FindElement methods with bounded offsets, cursor preservation and first-match semantics. All 256 fixtures match reference metadata bytes and offsets exactly (65,536 bytes). Source-only checks cover every-byte truncation of the container/resources/file-info, all 256 Pascal-name lengths with alignment, and rejection of a 65,536-byte payload that the public 16-bit length cannot represent. The old resource reader assumes empty names; named-resource parsing follows the format layout and is independently checked rather than matched to that limitation. All twenty-six bitmap tests pass; six fresh library/test artifacts and hashes are recorded in `evidence/bitmap-psd-resources-source-validation.json`. PSD filename APIs, autodetection, remaining filtering/compression/FloatBitMap and game migration remain; extended IPTC lengths are unsupported. No game DLL was deployed.


### Native bitmap automatic format loading — 2026-11-07

Implemented LoadBitmapFile using native Bitmap_t and source PSD/TGA/PFM readers, preserving detection precedence and returned image formats. The automatic PFM path reads native R32F or RGB float rows directly, distinct from the conversion helpers that consume RGB triples; the TGA path retains BGR/ABGR/I8 formats. All 72 fixtures match reference type/dimensions/format/pixels exactly (296,064 bytes), with truncated-payload preservation checked on the source side. All twenty-seven bitmap tests pass. Six fresh library/test artifacts and hashes: `evidence/bitmap-load-source-validation.json`. Nonzero-offset and broader malformed autodetection coverage, filename APIs, full TGA filtering/resize Load, remaining bitmap filtering/compression/FloatBitMap and game migration remain. No game DLL was deployed.


### Bitmap integration dependency audit — 2026-11-07

Compared current source archive exports with the legacy archive and scanned all 715 client / 609 server game objects. Two missing bitmap symbols are directly referenced, both by camomaterialproxy: filename TGALoader::GetInfo and TGALoader::Load. Server objects reference none of the missing bitmap names. This is not sufficient for integration: the existing client link map contains 1,383 unique bitmap contributions, including 976 reference-only names from resampling, FloatBitMap, codec and other members. These include retained unused code, compiler symbols and internals; they are not 976 missing public APIs or a proven unresolved-link count. Server map contains no bitmap contribution. Evidence: evidence/bitmap-symbol-coverage.json, evidence/bitmap-game-usage.json and evidence/bitmap-linkmap-usage.json. Added tools/audit_library_linkmap.py with current-candidate hash validation, per-map hashes, deduplication and member grouping; workspace parser smoke checks passed. No C++ rebuild or deployment occurred during this audit.

The TGA filename wrapper uses the engine filesystem, not host stdio. Buffer Load calls gamma-aware GenerateMipmapLevels even for the single-level case, and accepts output capacity at least as large as the source image rather than performing arbitrary resize. Next priority is GenerateMipmapLevels and resampling, then native filesystem wrappers and an isolated link trial. Covering the two direct references alone does not justify archive replacement: codec, float-image, library-to-library dependencies and native layout validation remain.


### Source gamma-aware mipmap generation — 2026-11-07

Implemented GenerateMipmapLevels using a local gamma-aware box filter that samples the original RGBA image separately for every mip. Float operation order and byte rounding follow the reference; no shared gamma cache is used. All 3,060 chains match exactly (12,533,760 bytes), covering five output formats, three gamma values, unequal-gamma RGB, depths 1/2/4 and full/one/two levels. Source and destination guards pass; all twenty-eight bitmap tests pass. Six fresh artifacts and hashes: `evidence/bitmap-mipmap-source-validation.json`. The source initializes temporary alpha from the input for unequal gamma instead of leaving it undefined; exact unequal-gamma comparison therefore uses RGB output. Volume behavior preserves the reference width*height conversion call and depth-based sampling/offsets, including unwritten output slices. Compressed output, general resampler flags/nice/normal/alpha-test filtering, filename filesystem wrappers and game integration remain. Non-power-of-two multi-level chains return before writing rather than consuming failed-resampler output. No game DLL was deployed.


### Source TGA gamma/mipmap buffer loading — 2026-11-07

Implemented buffer TGALoader::Load using the verified RGBA decoder and source mip generator. Preserved the API capacity contract: requested width*height must accommodate source pixels; larger dimensions do not resize the image. Conversion support is checked before writing; malformed inputs leave output intact. All 1,296 cases match reference return values/output bytes exactly (5,313,600 bytes), covering raw grayscale/24/32-bit input, five output formats, mip chains, equal/unequal-gamma RGB and insufficient/exact/oversized capacity. Source-only truncated payload checks pass. All twenty-nine bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-tga-load-source-validation.json`. Filename engine-filesystem wrappers, compressed output, broader non-power-of-two behavior and game integration remain. Unequal-gamma alpha is initialized from source rather than reference undefined bytes. No game DLL was deployed.


### Source TGA filename APIs and direct game symbol coverage — 2026-11-07

Implemented filename GetInfo, LoadRGBA8888 and Load with typed engine filesystem Open/Size/Seek/Read/Close operations and scoped handle closure. Production code uses mounted engine content, not stdio. The IBaseFileSystem declaration matches the supplied Portal 2 snapshot ignoring whitespace; this does not prove full IFileSystem compatibility or complete its adapter migration. A controlled typed filesystem host compares 108 fixtures exactly (556,848 bytes), covering grayscale/24/32-bit images, missing files, short reads, header/RGBA/mip output, balanced handles and absent service. All thirty bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-tga-file-source-validation.json`. Refreshed symbol/object evidence now shows zero missing bitmap symbols directly referenced by 715 client and 609 server objects. This does not cover library-to-library requirements or prove runtime behavior; an isolated link trial and mounted-content runtime validation remain. No game DLL was deployed.


### Source bitmap game-link integration and smoke test — 2026-11-07

Added opt-in PORTAL2_EXPERIMENTAL_SOURCE_BITMAP (default OFF), replacing the explicit bitmap archive and blocking implicit legacy fallback with /NODEFAULTLIB:bitmap.lib. Experimental client/server outputs go to bitmap-integration, separate from baseline and math-only outputs. The existing local cache now enables both experimental source math and bitmap. First isolated link trial needed the Windows SDK resource compiler on PATH; corrected trial succeeded. Added tools/try_bitmap_game_link.py and hashed link evidence. Client map has zero legacy bitmap entries and 335 source bitmap contributions; server has no bitmap contributions. This establishes link coverage, not full SDK/API implementation.

Normal CMake generation passed; the sandbox nested JPEG build failed, and the authorized build outside the sandbox passed for client and server. Verified fresh DLL/PDB timestamps, backed up the prior test-mod files, copied four new artifacts only into game/portal2_native/bin and verified deployed hashes. Evidence: `evidence/bitmap-game-build.json`. The first sandbox launch encountered Steam IPC permission errors and is not a runtime pass; only that identified smoke-test process was closed. Retry log `build/logs/run-20261107-114617.txt` records both isolated mod DLLs loading, Triple Laser connected and debugger timeout after 60 seconds, with no recorded exception. Game remained running after detach. No screenshots were taken. Broader gameplay, texture conversion/compression coverage, native bitmap caller migration, full filesystem adapters and remaining SDK dependencies remain; do not mark the library or SDK migration complete from this smoke test.


### Source normal-map DUDV conversions � 2026-11-07

Implemented ConvertNormalMapRGBA8888ToDUDVMapUVWQ8888, UVLX8888 and UV88 in the source bitmap library. Preserved the reference 127 bias (including wraparound), alpha-to-luminance mapping and in-place packing. All 1,440 cases match exactly (4,469,760 bytes), covering every channel byte, zero dimensions, both alias modes, output guards and source preservation. Source additionally rejects null, negative and overflowing dimensions without writes. All 31 bitmap tests pass. Six freshly built artifacts and hashes are recorded in `evidence/bitmap-normal-dudv-source-validation.json`. The first build attempt hit duplicate environment-key tool-launch failures; retry with normalized environment completed successfully. Normalization, IA88 normal generation, compressed encoding, general resampling and remaining bitmap/SDK APIs are still incomplete. No game DLL rebuild or deployment occurred.


### Source normal-map normalization � 2026-11-07

Implemented NormalizeNormalMapRGBA8888 with maintained VectorNormalize and strict scalar floating-point conversion, preserving alpha. The source bitmap CMake target now declares its source math dependency, exercised without an explicit math link on the candidate test. Exhaustive comparison of all 16,777,216 RGB values matches the reference exactly (69,206,016 bytes including guards); alpha, neutral normal, zero count and source-only invalid-input guards pass. All 32 bitmap tests pass after the dependency change. Six fresh artifacts and hashes: `evidence/bitmap-normalize-source-validation.json`. This validates Win32 RelWithDebInfo only; IA88 normal generation, DXT5GA encoding, general filtering and remaining library/API migration are incomplete. No game DLL was rebuilt or deployed.


### Source height-map normal generation � 2026-11-07

Implemented ConvertIA88ImageToNormalMapRGBA8888 using wrapped forward differences, reference texture-step/bump scaling and maintained VectorNormalize. All 2,352 fixtures match exactly (9,709,056 bytes), covering seven widths, six heights, seven scales from -8.5 to 10 including zero, and eight constant/ramp/checker/edge/impulse/mixed patterns. Alpha, source preservation and output guards pass; source-only invalid dimensions, null and nonfinite scale guards pass. All 33 bitmap tests pass. Six fresh artifacts and hashes: `evidence/bitmap-height-normal-source-validation.json`. Overlapping buffers and extreme finite bump scales are not validated. DXT5GA compression, general resampling, float-image APIs and other SDK migration remain incomplete. No game DLL rebuild or deployment occurred.


### Source float-image resampling � 2026-11-07

Implemented ResampleRGB323232F and ResampleRGBA32323232F as two-dimensional box filters. The reference uses integer width/height ratios, ignores leftover edge pixels and does not consume depth, gamma, color scale/goal or flags; tests preserve and verify these semantics. All 2,700 cases match exactly (22,204,800 bytes), including non-power-of-two sizes, in-place reduction, separate outputs, bounds and source preservation. Independent constant-image checks pass. Source rejects invalid dimensions/null pointers/upsampling rather than reproducing reference divide-by-zero or NaN outputs. All 34 bitmap tests pass; six fresh artifact hashes and timestamps are recorded in `evidence/bitmap-resample-float-source-validation.json`. Nonfinite pixels and arbitrary partial overlap remain unvalidated. RGBA16161616 and RGBA8888 resamplers, codec encoding and broader float-image APIs remain incomplete. No game DLL was rebuilt or deployed.


### Source 16-bit RGBA resampling � 2026-11-07

Implemented ResampleRGBA16161616 with the reference two-dimensional integer box filter, truncating division and output clamp. Explicit unsigned wrapping plus a wide signed interpretation preserves the old accumulator behavior without C++ signed overflow. All 4,055 reference cases match exactly (16,653,720 bytes): 4,050 ordinary cases and five large reductions crossing signed/unsigned accumulator limits, with constant-image, aliasing, ignored options, guard and source-preservation checks. The reference can turn large bright reductions black after accumulator overflow; this behavior is retained and documented, not silently corrected. Invalid dimensions/null pointers/upsampling are rejected. All 35 bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-resample-u16-source-validation.json`. Arbitrary partial overlap remains unvalidated. RGBA8888 filtering, compression, float-image APIs and broader SDK migration remain incomplete. No game DLL rebuild or deployment occurred.


### RGBA8888 resampler reference characterization � 2026-11-07

Added an explicit reference-only probe for the pending source ResampleRGBA8888 implementation. Two independent process runs produce identical 29,140,992-byte outputs across 13,824 fixtures covering all 64 flags, 2D/volume/non-power-of-two shapes, identity/downsample/upsample requests, three gamma pairs, two color settings and three alpha/image patterns. Guard and source-preservation checks pass. Identity requests bypass flags and color adjustment; normal-map mode takes precedence over alpha-test mode. These relationships are asserted against recorded outputs in `evidence/bitmap-resample-rgba-reference-characterization.json`, which also records fresh probe EXE/PDB hashes, baseline archive hash and output paths. This is characterization evidence, not a new source implementation or a candidate test pass. Next work is the smoothing kernel and normal/alpha-test accumulation paths. The previous 35 candidate bitmap tests remain the last completed source suite. No game DLL rebuild or deployment occurred.


### Source smoothing kernel generation � 2026-11-07

Implemented ComputeNiceFilterKernel and CleanupNiceFilterKernel with owned arrays and no shared cache. The radial windowed-sinc computation follows reference sampling order, normalization and inverse-weight scaling. Fifty-four fixtures cover ratios 1/2/4 in width/height and 0/1/2 in depth across repeated lifecycles; dimensions and padding match exactly. Weight comparisons use 1e-7 absolute plus 4e-5 relative tolerance: maximum observed relative difference is 2.96384e-5 and absolute difference 0.0126953125 at weights near -430.7. This is numerical agreement, not bitwise equivalence. The initial fixed normalization-sum check failed in both source and reference for ill-conditioned volume kernels; the check now accounts for floating-point accumulation error. Source validates allocation-size multiplication before allocation and clears state on cleanup. All 36 bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-filter-kernel-source-validation.json`. Fractional ratios, concurrency and other platforms remain unvalidated. RGBA8888 byte output must still be implemented and checked against the full reference probe before claiming pixel-level compatibility. No game DLL rebuild or deployment occurred.


### Source RGBA filter accumulation � 2026-11-07

Added a private shared accumulation stage for the pending RGBA8888 resampler. Color uses the supplied gamma table, normal maps average raw channels, and alpha-test mode accumulates coverage only for source alpha >192. Constant/varying kernel weights and wrap/clamp addressing follow the reference. All 1,728 fixtures match the exported reference template instantiations exactly (41,472 bytes), covering all eight clamp combinations, outside/negative coordinates, 2D/volume images, negative/zero weights, gamma tables, source preservation and output guards. Reference template declarations exist only in the test; production uses a native private helper. All 37 bitmap tests pass. Six fresh artifacts and hashes: `evidence/bitmap-accumulate-source-validation.json`. The fixtures intentionally share artificial weights to isolate accumulation from kernel-generation numerical differences. Final encoding and alpha-coverage adjustment remain before the public RGBA8888 resampler can be implemented and compared with its full probe. No game DLL rebuild or deployment occurred.


### Source alpha-coverage adjustment � 2026-11-07

Implemented private AddAlpha and AdjustAlpha stages: inverse-weight coverage distribution, absolute source-alpha error, and high-frequency threshold promotion of destination alpha. Preserved reference addressing, negative-threshold default 102, zero depth-ratio behavior and repeated adjustment semantics used by volume filtering. All 1,152 direct reference-template fixtures match exactly (718,848 bytes), including constant/varying weights, all clamp combinations, outside coordinates, thresholds, 2D/volume shapes, guards and RGB/source preservation. All 38 bitmap tests pass. Six fresh artifacts and hashes: `evidence/bitmap-alpha-coverage-source-validation.json`. Public RGBA8888 resampling still requires final pixel encoding/orchestration and comparison with the complete 13,824-case reference probe; these private stages alone do not establish end-to-end pixel equivalence. No game DLL rebuild or deployment occurred.


### Source public RGBA8888 resampling — 2026-11-07

Implemented ResampleRGBA8888 by combining the validated filtering, gamma/normal encoding and alpha-coverage stages. All 13,824 reference fixtures match byte for byte (29,140,992 bytes), covering all 64 flags, normal-map precedence, gamma/color scaling, alpha-test coverage, 2D/volume images, identity handling and rejection of unsupported upsampling. All 39 bitmap tests pass; six fresh artifacts and hashes are recorded in `evidence/bitmap-resample-rgba-source-validation.json`. This establishes exact final-byte agreement for these fixtures despite the separately documented numerical differences in smoothing-kernel weights. Arbitrary overlap, larger image coverage and other platforms remain unvalidated. No game DLL was rebuilt or deployed.

The subsequent requested game retest failed twice in portal2.exe before loading mod DLLs; exit code 4294967295 is not evidence of a mod crash or a runtime pass. The console log was stale and excluded. Deployed DLL/PDB hashes still match the earlier verified game build. See `evidence/bitmap-game-retest-20261107.json`.


### Shared public resampler for mipmap generation — 2026-11-07

Removed the duplicate private box filter from GenerateMipmapLevels. Mip chains now call the maintained public ResampleRGBA8888 implementation, preserving initialization of equal-size gamma alpha and reference conversion/volume offsets. All 3,060 reference mip chains still match exactly, and all 39 bitmap tests pass after rebuilding. Four fresh library/test artifacts and hashes: `evidence/bitmap-mipmap-unified-source-validation.json`. Refreshed symbol coverage has 112 common archive symbols; compiler/internal symbols are included, so this is not a completed public-API count. No game DLL rebuild or deployment occurred. Compressed encoding, remaining float-image/file APIs, full native interface migration and other SDK dependencies remain incomplete.


### Source TGA filename writer — 2026-11-07

Implemented TGAWriter::WriteTGAFile through typed IFileSystem Open/Write/Close. RGBA converts one row at a time to BGRA; BGR, BGRA and I8 write directly with caller-supplied signed stride. Preserved supported-format/header behavior, including rejection of RGB888 and A8. All 216 fixtures match reference file bytes and return values exactly (1,771,200 bytes), covering padded and negative strides, source preservation and balanced handles. Source additionally returns false on missing service, failed open and short write instead of ignoring filesystem failures. All 40 bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-tga-write-file-source-validation.json`. The controlled filesystem host validates the API calls but does not replace mounted-content runtime testing. No-allocation rectangle/feather writers, compressed encoding, float-image APIs and remaining SDK migration are incomplete. No game DLL rebuild or deployment occurred.


### Source allocation-free TGA creation and rectangle writing — 2026-11-07

Implemented WriteDummyFileNoAlloc and WriteRectNoAlloc through typed engine filesystem operations, using bounded stack storage. Preserved BGR/BGRA/I8 headers and the rectangle API pixel-stride convention (distinct from full-file byte strides). All 324 reference cases match exactly (2,656,800 bytes); independent expected-pixel checks confirm written rectangles and unchanged surroundings. Cases cover whole/partial/empty rectangles and packed/padded/negative strides. Source additionally checks short reads/writes, failed opens, mismatched formats, bounds and signed offset overflow, and closes handles on rejection. All 41 bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-tga-rect-source-validation.json`. The no-allocation claim concerns these routines, not filesystem internals. Feather blending, compressed encoding, float-image APIs and remaining SDK migration are incomplete. No game DLL rebuild or deployment occurred.


### Source feathered TGA rectangle updates — 2026-11-07

Implemented WriteRectNoAllocFeather with bounded stack storage and typed filesystem operations. Preserved additive guard-band weighting, byte truncation/wrapping, file-edge clipping, pixel strides and reference I8/BGRA file behavior. All 324 reference cases match exactly (2,656,800 bytes), covering three formats, guard bands, clipped edges, signed strides and repeated accumulation. All 42 bitmap tests passed. A subsequent safety refinement removes unused extra source-byte reads for I8; the rebuilt feather comparison passes again, including a protected-memory single-byte input check. Source short-read/write failures close handles. Final six fresh artifacts, both test reports and hashes: `evidence/bitmap-tga-feather-source-validation.json`. All declared TGA writer entry points now have source implementations; this does not establish complete bitmap-library or SDK coverage. Compression, float-image APIs, native interface migration and other library dependencies remain incomplete. No game DLL rebuild or deployment occurred.


### Source image endian entry points — 2026-11-07

Implemented PreConvertSwapImageData (reference no-op), PostConvertSwapImageData and ByteSwapImageData with named format cases and portable element reversal. Preserved row-element counts, complete-row handling and untouched tails. The reference archive needs unavailable XGEndianSwapMemory; a test-only stand-in checks its type/stride and reverses two/four-byte elements. Consequently the 1,860-case exact comparison (1,964,160 bytes) validates legacy wrapper format selection/counts/strides, not the original Xbox helper. Guard/padding and double-swap restoration checks pass. Initial reversed table-branch interpretation was caught and corrected. All 43 bitmap tests pass. Six artifact hashes and per-build freshness are recorded in `evidence/bitmap-endian-source-validation.json`; reference test artifacts were reused from the immediately preceding host build. No additional-platform support is claimed. D3D format mappings, compression, float-image APIs and remaining SDK migration remain incomplete. No game DLL rebuild or deployment occurred.


### Source D3D9 format boundary and conversion predicate — 2026-11-07

Implemented D3DFormatToImageFormat and ImageFormatToD3DFormat with 38 named mapping pairs in a Windows-only source file using the current Windows SDK, plus the historical IsFormatValidForConversion predicate in portable format metadata. All 327 reference records match exactly (5,232 bytes), covering both mapping directions, all current image enums, D3D values 0..255 and nine FOURCC/invalid inputs. Source safely returns UNKNOWN for out-of-range image values. The reference link needs an abort-only XG placeholder; passing tests prove these mapping calls never invoke it. All 44 bitmap tests pass; six fresh artifacts and hashes: `evidence/bitmap-d3d-source-validation.json`. Supplied Portal 2 declarations have identical shared format-name order plus IMAGE_FORMAT_DEFAULT=-2, still absent from the current header; native declaration migration remains open. Format mapping/predicate results do not promise conversion or GPU support. Compression, float-image APIs and remaining SDK work are incomplete. No game DLL rebuild or deployment occurred.


### Native Portal 2 image-format enum declarations — 2026-11-07

Migrated the shared enum declarations to an exact copy of the supplied Portal 2 imageformat_declarations.h; imageformat.h now includes this header instead of defining the old enum block. Snapshot binding/hash is recorded in `evidence/bitmap-native-declarations-binding.json`. Compile-time checks preserve all 61 concrete image-format values, UNKNOWN and format count, while adding the native DEFAULT=-2 tool sentinel. Source metadata safely maps DEFAULT/out-of-range values to UNKNOWN. All 44 bitmap tests passed after the shared-header rebuild; six fresh artifacts and hashes: `evidence/bitmap-native-declarations-validation.json`. Game consumers were not rebuilt or deployed. Supplied POSIX/PS3 enum branches are copied but not platform-validated. Remaining native header differences include target-console arguments on pre/post swapping, POSIX/PS3 bit conversion and bitfield pragmas. Searches of development vtex_dll, vtf2tga, materialsystem and shaderapidx9 PDBs found no pre/post swap names; target-specific behavior still lacks a native oracle. The SDK migration remains incomplete.


### Native image declarations: game integration rebuild (2026-11-07)

Client and server rebuilt successfully with the current source bitmap library and shared native image enum declarations. Both DLLs and PDBs have modification times newer than build start. Deployed only to the isolated test mod after backing up its previous four files; all deployed SHA-256 hashes match build outputs. See `evidence/native-image-game-build.json`.

Runtime validation remains pending. The attempt before deployment loaded retail launcher.dll then exited with code -1 before mod DLLs loaded. PUNT was still running; the user was asked to close it. This does not establish the precise exit cause. Debug launcher now reports launcher.dll loads and suppresses unchanged mod console logs so stale output cannot be mistaken for current validation. See `evidence/native-image-runtime-pending.json`.


### Public native Bitmap_t declaration — 2026-11-07

Promoted the verified Portal 2 Bitmap_t header to src/public/bitmap/bitmap.h, byte-identical to the supplied reference. Removed the duplicate private header and routed implementation and source tests through the public include path. The obsolete 16-byte declaration now exists only under tools/tests/legacy_bitmap for historical archive comparisons; the public/native Win32 layout is 28 bytes. All 44 bitmap tests pass. Explicit 28/16-byte compile assertions were then added to PFM/PSD/load fixtures; those six executables rebuilt and all three comparisons passed again. Fresh library/PDB and test artifact hashes are recorded in evidence/bitmap-public-header-validation.json; reference binding in evidence/bitmap-public-header-binding.json. No game DLL rebuild or deployment occurred in this step. Public Bitmap_t consumers must link the native implementation, not the historical archive; broad SDK dependency migration and other platform validation remain incomplete.


### Native image build startup retry — 2026-11-07

After PUNT closed, the isolated mod loaded both deployed DLLs and started sp_a2_triple_laser. The 60-second debugger observation recorded no exception; the updated console subsequently reached arrival-movie setup. Game left running for movement confirmation. All four deployed hashes still match native-image-game-build.json. This is startup evidence, not a full gameplay pass; later public Bitmap_t promotion and PSD filename work are not in these deployed DLLs. See evidence/native-image-runtime-smoke.json.


### Source PSD filename APIs — 2026-11-07

Implemented IsPSDFile, PSDGetInfo and PSDReadFileRGBA8888 filename/path-ID overloads using typed engine filesystem access, bounded size validation and automatic close on all paths. The existing buffer implementations perform parsing and pixel conversion. All 216 reference cases match exactly (227,232 bytes), with RGB/RGBA/grayscale, multiple sizes, null/GAME search paths, missing files and invalid signatures. Independent pixel checks pass; source-only checks cover short reads from a confirmed-valid PSD, preservation of output metadata/existing bitmap, and absent filesystem service. The historical oracle uses OpenEx(flags=0), now supported by the test host; unsupported host operations continue to abort. All 45 bitmap tests passed; six fresh artifacts and hashes are recorded in evidence/bitmap-psd-file-source-validation.json. Symbol comparison now reports 126 common, 1553 reference-only and 407 candidate-only symbols; these include internal/compiler symbols and are not an API-completeness count. No game DLL rebuild or deployment for this change. Remaining SDK scope stays open.


Triple Laser runtime confirmation: the user confirmed that the chamber loads and movement works with the deployed native-image build. This validates that smoke-test scenario only; subsequent public Bitmap_t/PSD filename changes are not yet deployed, and full campaign regression remains outstanding.


### Native public bitmap/PSD game integration — 2026-11-07

Rebuilt client and server against the latest source library and promoted public Bitmap_t declaration. Both DLLs/PDBs were explicitly relinked; all four modification times are newer than build start. Previous test-mod files were backed up before isolated deployment; hashes match build outputs. Client link map contains 425 source bitmap contributions and zero legacy bitmap contributions; server uses neither bitmap library. The 60-second debugger run loaded both new DLLs, reached Triple Laser player/arrival setup and recorded no exception. Game left open. This is startup smoke evidence only; prior user movement confirmation belongs to the preceding build. Existing asset/interface warnings remain. See evidence/bitmap-api-game-build.json and evidence/bitmap-api-runtime-smoke.json.

Refreshed the baseline dependency audit: 5 legacy archives remain (bitmap, dmxloader, mathlib, particles, vtf). This baseline count includes optional math/bitmap archives even though the current integration configuration uses their source implementations; it is not a claim that those libraries have full SDK API coverage. Adapters and other recorded component gaps remain.


### Native DMX element declarations — 2026-11-07

Compared the supplied DMX public headers with the working SDK. The snapshot supplies declarations only, not dmxloader implementation sources. Migrated dmxelement.h byte-for-byte from the snapshot, adopting its corrected namespace-scoped unpack macro definitions and platform conditionals. Modern MSVC Win32 declaration tests pass for namespace/private-field access, scalar/array/string metadata, actual member offsets, defaults and terminators, plus ordinary non-namespace macros. Fresh test EXE/PDB and binding hashes are recorded in evidence/dmx-declarations-validation.json and evidence/dmx-declarations-binding.json. DMX implementation remains a legacy archive; this is not serialization or runtime ABI validation. Console/POSIX branches are not platform-validated. No game rebuild or deployment occurred.


### Source DMX allocation contexts — 2026-11-08

Implemented BeginDMXContext, EndDMXContext, DecommitDMXMemory and DMXAlloc over the existing source CMemoryStack. Legacy object inspection shows a process-local 2 MiB arena with alignment 4, Boolean active state (not nesting), End resetting/deactivating and explicit decommit resetting without changing active state. Eight cycles of sixteen allocation sizes compare exactly (1,728 bytes), covering offsets, zero-size allocation, retained memory, repeated Begin, decommit, full-capacity exhaustion and inactive allocations. Source additionally rejects overflowing size requests. Both DMX tests pass with six fresh library/test artifacts; evidence/dmx-context-source-validation.json. The historical oracle runtime lacks LoggingSystem_LogAssert, handled only in the test executable by an abort-only import slot; successful tests establish it was not called. No production shim was added. The source context target is intentionally not linked into the game while remaining DMX objects use the old allocator. Elements, attributes, serialization, concurrency and additional-platform validation remain open.


### Source DMX attribute type metadata — 2026-11-08

Implemented CDmxAttribute::AttributeDataSize, ArrayAttributeBasicType and the public type-name table. Exact comparison covers all 29 entries (1,160 bytes), including 16-byte CUtlString/CUtlBinaryBlock storage and 20-byte vectors on Win32. Sizes use named C++ storage types, not a platform-independent numeric ABI assumption. Source safely rejects invalid size queries. The expanding library target is now portal2_dmx, containing contexts and metadata; dmx-validation-build builds the three test paths. All three DMX tests pass. Fresh source library/candidate EXE/PDB and existing reference artifacts are recorded separately in evidence/dmx-metadata-source-validation.json. Element/attribute value operations and serialization still require implementation; no game linkage or deployment changed.


### Source DMX element identity — 2026-11-08

Implemented empty CDmxElement construction/CreateDmxElement, GetType, GetTypeString, GetId and AttributeCount using the source DMX arena, type-symbol table and existing source UUID generation. Inspected archive layout is 52 bytes, with ID at 28 and type at 44. Forty-eight elements across eight contexts match exact deterministic records (4,224 bytes): type interning/case variants, empty/null names, initial empty attributes, layout and outside-context rejection. IDs are independently checked as nonzero and pairwise distinct; random ID bytes are not compared between processes. All four DMX tests pass; six fresh artifacts and hashes in evidence/dmx-identity-source-validation.json. Attribute ownership/destruction, graph cleanup, value operations and serialization remain incomplete, so this source library is not linked into the game. No deployment occurred.


### Source DMX attribute storage and graph ownership — 2026-11-08

Implemented attribute construction/destruction, names/type strings, arena value allocation, typed-array destruction/counts, and string/binary setters. Element AddAttribute, lookup, locking/sorting, RemoveAllAttributes, destruction and CleanupDMX now use source code. Graph cleanup first collects nodes with a deletion mark, then destroys them, handling cycles, shared references and null children. Value storage remains context-owned; string/binary/array secondary allocations are destructed when values change. Inspected archive SetName uses Find rather than AddString; the initial comparison exposed this difference and the source and fixture were corrected. Attribute names are case-sensitive.

All five DMX tests pass. The new fixture compares 1,792 bytes across 112 typed-array cases in eight contexts, also asserting string/binary ownership, array edit identity, scalar replacement, name lookup and graph cleanup. Six freshly built LIB/PDB/EXE artifacts and report hashes are recorded in evidence/dmx-storage-source-validation.json. Cleanup is exercised but has not had independent heap-leak instrumentation. Serialization, conversions, unpack/pack and remaining element/attribute operations remain open. Source DMX is still excluded from game linkage; no game files were deployed or original installations modified.


### Source DMX value defaults — 2026-11-08

Implemented SetToDefaultValue using the supplied Portal 2 type traits for every scalar and RemoveAll for every typed array. Defaults include opaque black Color, identity Quaternion/VMatrix, null element references, zero time/numeric/vector/angle values and empty strings/binary/arrays. The source DMX target now explicitly links source portal2_mathlib for MatrixSetIdentity. The fixture compares 232 cases (all 29 types over eight contexts, 16,704 exact bytes), checking repeated reset, stable scalar addresses, retained array capacity and populated string/binary array clearing. All six DMX tests pass. Six fresh artifacts and report hashes are recorded in evidence/dmx-defaults-source-validation.json. No game linkage or deployment changed.

Copy investigation: the archived SetValue(const CDmxAttribute*) ignores array types and invokes a raw bounded memcpy for scalars, including CUtlString/CUtlBinaryBlock storage. This is not evidence of safe deep-copy semantics. Do not reproduce owning-buffer aliasing as a production solution or claim copying complete; resolve against native Portal 2 usages/contract and validate independent ownership before integrating that API. Serialization, conversions, unpack/pack and remaining element operations are still open.


### Source DMX value serialization — 2026-11-08

Implemented typed storage construction and CDmxAttribute Serialize/Unserialize using the source Portal 2 tier1 buffer helpers. All 13 non-element scalar types and their arrays support binary/text dispatch; element references remain the responsibility of the graph serializer, matching archive rejection at this level. Seven DMX tests pass. The new comparison covers 104 records (425,984 exact bytes), including empty/one/three-value arrays, encoded bytes, decode status/position/count and re-encoded bytes. All 104 decode calls succeeded. Four default text-buffer cases change bytes on re-encoding identically in both implementations (scalar string, populated string arrays and the three-value binary array); do not claim general lossless text file roundtripping from this test. Full file quoting/delimiter handling is not yet implemented. Six fresh artifacts and report hashes: evidence/dmx-serialization-source-validation.json.

Malformed-input and allocation-exhaustion tests, per-array-element serialization, conversions, graph/file serializers, copying and remaining element/unpack operations are still open. No game linkage or deployment changed.


### Source DMX per-array-element serialization — 2026-11-08

Implemented SerializeElement and UnserializeElement for the 13 non-element array types. Reading replaces a prior different type, parses into a local typed value, and appends only on success. Existing arrays retain earlier values. Element-reference arrays remain graph-serializer-owned. Source additionally rejects negative/out-of-range write indices without touching the buffer, instead of invoking the archive's unchecked indexing.

Eight DMX tests pass. The new comparison covers 78 cases (319,488 bytes) across binary/text modes and three successive appends per type: encoded/re-encoded bytes, parse results, cursors and counts match. Empty-input tests separately assert that count increases iff parsing succeeds; they do not compare the return values between executables. Six fresh artifacts/hashes in evidence/dmx-array-element-source-validation.json. File/graph serialization, text conversion, broad malformed-input validation, copying and remaining element/unpack APIs remain open. No game linkage or deployment changed.


### Source DMX text conversion and parser progress — 2026-11-08

Implemented SetValueFromString, GetValueAsString and SerializesOnMultipleLines. Unknown values remain unchanged; strings take literal input; empty/null non-string input and parsing failures restore type defaults. Formatting uses an external text buffer; only scalar binary/matrix types report multiline formatting, matching the oracle (array traits are false).

Malformed binary-array and time-array input exposed non-progress loops in the historical text-array reader; initial oracle probes exited with access violations and the initial source binary-array probe exhausted memory. Added a general progress check in public tier1/utlbufferutil.h: a successful value parse that advances no input returns failure instead of appending forever. DMX conversion then restores the default array. This is a deliberate robustness improvement over the historical failure, not a claim of matching malformed-input crashes.

All nine DMX tests pass. There are 234 exact 2,048-byte comparison records: scalar varied text, array null/empty and generated valid text (valid array input repeated across seven slots), binary values/counts, output formatting and multiline flags. Source-only cases exercise 91 nonempty array inputs with bounded counts plus four invalid binary arrays that reset to empty. Short output buffer guards cover capacities 1,2,7,31. Six freshly built artifacts and report hashes: evidence/dmx-text-conversion-source-validation.json. Full file/graph serialization, copying, remaining element/unpack APIs and broad hostile-input validation remain open. No deployment or game rebuild occurred.


### Source DMX element editing — 2026-11-08

Implemented RemoveAttribute, RemoveAttributeByPtr, RenameAttribute, GetName, SetName and private SetId. Renaming interns the destination through HasAttribute before the lookup-only attribute SetName; case-only changes are ignored and existing destination names are rejected, matching inspected archive behavior. Removal destroys owned values and maintains nested lock counts. Element name remains the string attribute named "name". Public SetValue wrappers were already inline in the supplied header.

Resort now forces the underlying sort when the element marks changed keys: renaming does not set CUtlSortVector's insertion flag. Source-only regression checks rename to a fresh symbol while preserving all other lookups. Ten DMX tests pass, including 88 exact editing snapshots (45,056 bytes), nested locks, foreign/missing removal, conflicts and owned data. Six fresh artifacts/hashes: evidence/dmx-editing-source-validation.json. Private SetId is compiled but awaits file-parser-path validation. File/graph serialization, copying and unpack/pack remain open; no game deployment occurred.


### Source DMX typed attribute copy — 2026-11-08

Implemented SetValue(const CDmxAttribute*) using typed scalar copy and vector assignment. Strings, binary blocks and arrays own independent storage; element pointers preserve referenced graph identity. Self-copy is unchanged, null input is a no-op, and unknown source resets the destination type. This deliberately corrects the archive's unsafe owning-buffer memcpy and unsupported array no-op. The supplied snapshot search found the declaration but no implementation or DMX call-site evidence; do not describe these corrected semantics as verified legacy equivalence. No production adapter or shim is involved.

Eleven DMX tests pass. Eleven scalar values compare exactly (2,816 bytes). Source-only tests cover all 14 array types, distinct vector storage, copied string/binary values surviving source changes, owned array members surviving clearing, self-copy and element-reference identity. Six fresh artifacts and report hashes are recorded in evidence/dmx-copy-source-validation.json. Full file/graph serialization, structure unpack/pack and broader allocation/hostile-input validation remain open; the library is still excluded from game integration.


### DMX file-format oracle fixtures — 2026-11-08

Added dmx_file_reference_test to generate deterministic-ID fixtures through the historical library and validate its graph roundtrips. Eight fixtures are saved under tools/tests/fixtures/dmx, with hashes/provenance in evidence/dmx-file-reference-fixtures.json. Binary encoding is version 5, text keyvalues2 version 1, format dmx version 1. Seven roundtrips validate IDs, names, values, shared references and cycles. The eighth deliberately records an archive defect: the text writer emits a null element-array link as an empty element ID, but its own reader rejects that ID. The identical graph without the null link roundtrips, isolating null handling from cycle/shared-reference behavior. Binary null links succeed. Empty binary roots gain a name attribute on read; empty text roots do not.

These fixtures are file-format evidence for the upcoming source serializer/parser, not source file-API completion. Two fresh oracle EXE/PDB artifacts and their hashes are recorded. The existing source DMX implementation and eleven-test suite were not changed by this fixture-only step. No game deployment occurred.


### Source binary DMX5 graph reader — 2026-11-08

Implemented internal ReadDMXBinary5 and native friend CDmxSerializer. The reader validates the complete binary payload before constructing elements: bounded string dictionary/index checks, element headers/UUIDs, attribute types and spans, lengths and graph indices. It creates all elements before resolving links, preserving shared references and cycles. Attribute payloads use source value readers, with dictionary-indexed scalar strings and explicit element links. Native SetId is now exercised. The version-specific entry point remains internal until public format dispatch is implemented.

All twelve DMX tests pass. Four hash-bound archive-generated binary files load with correct IDs, names, integer/string/binary/array values, cycles/shared references and null links. All 968 strict prefixes of those fixtures are rejected with a null output root. Four fresh LIB/PDB/EXE artifacts and report hashes are in evidence/dmx-binary-reader-source-validation.json. The graph fixtures do not yet exercise every scalar/array type; arena exhaustion and disconnected-node ownership still require work. Versions 1-4, text parser, writers and public filename/buffer dispatch are pending. No game deployment occurred.


### Source binary DMX5 writer — 2026-11-08

Implemented internal WriteDMXBinary5 with iterative reachable-element discovery, a string dictionary, preserved IDs/names and indexed links. Cycles/shared nodes are visited once; null links encode as -1. Scalar strings use dictionary indices, other values use source serializers, and the name attribute is represented in the element header. Data is staged before writing to the destination so unsupported-value failures do not emit a partial graph.

Thirteen DMX tests pass. Four source-generated graph files are independently read by both the source reader and historical UnserializeDMX, validating values, IDs, names, shared identity, cycles and null links. Source reader truncation checks also run on those outputs. Six fresh build artifacts, four generated-file hashes and the report are recorded in evidence/dmx-binary-writer-source-validation.json. This proves semantic interoperability for these graphs, not byte-identical symbol/element ordering or every type/large-graph case. Text, older binary versions, public file dispatch, failure-transaction tests and remaining SDK work are still open. No game deployment occurred.


### Source keyvalues2 text writer — 2026-11-08

Implemented internal WriteDMXKeyValues2. Reachable elements are emitted as top-level entries with IDs, lexically sorted attributes, escaped quoted strings, typed arrays and explicit ID links. Text is staged before destination writes. This deliberately uses a valid flat graph representation rather than duplicating archive inline-element choices or whitespace. Scalar/array binary values are emitted through the existing typed text serialization and escaped for their enclosing quoted token.

Fourteen DMX tests pass. The historical reader loads three source-written text graphs with correct UUIDs, values, escaped strings and shared/cyclic identity. A fourth source-written graph containing a null element-array entry reproduces the isolated historical reader defect and is explicitly asserted as an expected failure, not counted as a successful read. Six fresh build artifacts and all four text-file hashes are in evidence/dmx-text-writer-source-validation.json. Source text reading, all-type/large-graph coverage, older binary versions and public file APIs remain pending. No deployment occurred.


### Source keyvalues2 graph reader — 2026-11-08

Implemented internal ReadDMXKeyValues2 with quoted-token escape decoding, line comments, scalar/array values, nested inline elements and ID references. Parsing builds descriptors and validates ID references before graph allocation; all elements are constructed before link resolution. Null/empty ID links are accepted, correcting the archive reader defect. Duplicate attribute names/IDs, unresolved references and malformed syntax are rejected. Nesting is bounded at 256; full grammar compatibility and resource-limit behavior are not yet established.

All fifteen DMX tests pass. The source reader loads all four historical text fixtures and all four source-written graphs, including both null-array cases. Additional tests cover inline children, inline array members, a reference back to the root, comments, empty float arrays and seven malformed input cases with null output roots. Four fresh artifacts and report hashes: evidence/dmx-text-reader-source-validation.json. All-type graph coverage, arena exhaustion, disconnected-node ownership, older encodings and public file APIs remain open. No game deployment occurred.


### Public DMX buffer entry points � 2026-11-08

Implemented SerializeDMX/UnserializeDMX CUtlBuffer overloads using the source graph readers and writers. Archive ReadDMXHeader inspection establishes that caller text/binary mode must match the encoding; the implementation preserves that rule. Existing graph interoperability tests now exercise these public APIs, with added mismatch, null-output and nonzero-cursor checks. All 15 DMX tests pass. Six freshly rebuilt library/test artifacts and the report are hash-bound in evidence/dmx-buffer-source-validation.json.

This is incremental API coverage, not full archive equivalence: readers currently require canonical dmx 1 headers; broader header syntax/custom format names, older encodings, filename overloads and diagnostic filename handling remain open. Resource-limit and all-type graph validation remain pending. The source library is not integrated into the game and no DLLs were deployed.


### Source DMX filename APIs � 2026-11-08

Implemented both public filename overloads through typed IFileSystem calls. Relative paths without a path ID resolve against the filesystem current directory, matching the archive's path-selection rule. Binary/text encoding follows the caller's requested mode. Reads reject empty/oversized files and incomplete transfers; scoped file ownership closes handles on all exits. Writes encode before opening so invalid graphs do not truncate an existing destination, detect short writes, flush and inspect file status. Writes are not atomic after opening; I/O failures can leave partial output.

All 16 DMX tests pass. New filename coverage includes 16 graph/mode/path-ID roundtrips, relative filenames, short reads/writes, flush failure, oversized/empty inputs, missing paths, absent filesystem and preservation of an existing file when encoding fails. The historical reader independently loads generated binary and text graphs, retaining the explicitly expected historical null text-array failure. Fresh library/PDB and test executable/PDB timestamps and hashes are in evidence/dmx-filename-source-validation.json.

This validates typed service calls with a test filesystem, not engine-runtime integration or historical streaming/resource behavior. Whole-file buffering, canonical-header restrictions, older encodings, filename diagnostics, remaining DMX structure APIs and full resource/type coverage remain gaps. Source DMX is still excluded from the game link; no DLL deployment occurred.


### DMX headers and token-search progress � 2026-11-08

Replaced exact canonical header matching with native token parsing shared by binary and text readers. Custom format names/versions, accepted whitespace/capitalization and legacy keyvalues2_v1/keyvalues2_flat_v1 text headers now load. Binary header termination is bounded by the input and requires a NUL. Earlier binary layouts remain unsupported. The reference text loader does not gate parsing on the declared text encoding version; the source follows that behavior.

Truncation tests exposed a pre-existing CUtlBuffer::GetToken progress bug: when a missing delimiter leaves a window of token length or token length plus one, its advance can go backward or remain zero. Corrected the retained overlap to token length minus one. Added 520 absent-token and 520 end-of-buffer success cases to the source buffer test. Historical malformed missing-delimiter behavior is not treated as a compatibility requirement; the differential header matrix avoids that nonterminating case and the source truncation corpus covers it.

All 18 selected tests pass (17 DMX and tier1_buffer). All 26 header acceptance/value records match the historical archive, and existing graph, filename and truncation tests pass again after the shared helper fix. Ten fresh library/test artifacts and report hashes are recorded in evidence/dmx-header-source-validation.json. Streaming-window token tests, older binary layouts, full text grammar/resource coverage, remaining DMX APIs and game integration remain open. No DLLs were deployed.


### DMX structure array transfer prerequisites � 2026-11-08

Implemented private SetArrayCount/GetArrayBase helpers with typed vector access and SetArrayValue for the eleven numeric/math array types supported by structure transfer. Input uses an explicit stride, clamps copied element width to native storage width and zero-fills widened elements, matching archive behavior. Type changes construct storage rather than treating raw arena bytes as a vector. Raw transfers of owning string/binary arrays and element-pointer arrays are rejected; their typed APIs remain available.

All 18 DMX tests pass. A test-only member-pointer access harness preserves native private-method symbol names and compares 330 cases/89,760 bytes against the historical archive: eleven types, five counts, three input widths and two stride layouts, plus shrinking to zero. The oracle corpus constructs vectors before transfer; it does not establish compatibility for archive uninitialized allocation or overlapping inputs. Six fresh artifacts and report hashes are in evidence/dmx-array-transfer-source-validation.json. Array extraction/defaults, untyped scalar transfer and the public structure-conversion methods remain unfinished. No game integration or deployment occurred.


### DMX structure array extraction � 2026-11-08

Implemented GetArrayValue for numeric/math arrays, including packed narrow fields, clamped native element widths and filling missing entries from a scalar default string. Without a default, missing entries retain the destination bytes. Unlike the archive helper, the source bounds copied elements by the requested destination count: disassembly shows the archive copies every available element even when the destination count is smaller.

All 18 DMX tests pass. The expanded differential corpus compares 330 input transfers plus 5,940 extraction cases (2,560,800 exact bytes) across eleven types, width choices, absent/empty/numeric defaults and missing entries. Prefix/tail sentinel checks verify write boundaries; 330 additional source-only short-destination checks exercise the intentional overrun correction. Six fresh artifacts and report hashes are in evidence/dmx-array-extract-source-validation.json. Owning/raw pointer arrays, aliasing/resource failures, untyped scalar transfer and public structure conversion remain gaps. No game integration or DLL deployment occurred.


### DMX untyped scalar transfer � 2026-11-08

Implemented the private scalar SetValue(type, source, length) used by structure conversion. It clamps input bytes to the native value width, preserves existing tail bytes and storage on partial same-type updates, and releases previous owning storage on type changes. New partial assignments zero otherwise unspecified bytes; a preallocation input snapshot makes self-aliasing safe. Strings, binary blocks and arrays retain typed owning assignment paths rather than copying ownership metadata.

All 19 DMX tests pass. The scalar differential corpus matches 756 cases/54,432 bytes across eleven numeric/math types, four input patterns and every length from zero through native size plus three. Source-only checks cover self-copy, negative lengths and initialized new partial values. Six freshly rebuilt artifacts and report hashes are in evidence/dmx-scalar-transfer-source-validation.json. Element-pointer scalar coverage, allocation exhaustion, public structure conversion and game integration remain open. No DLL deployment occurred.


### Public DMX structure conversion � 2026-11-08

Implemented CDmxElement::UnpackIntoStructure and AddAttributesFromStructure using native declarations and source value helpers. Supports scalar fields, narrow integers, fixed/owning strings, numeric arrays/defaults, scalar/array four-lane float expansion and packed-field extraction/insertion. Existing scalar attributes are preserved while packing. Nested metadata currently follows observed archive behavior: packing creates child elements, whereas unpacking recursively reads the same element. That asymmetry needs explicit coverage before broader compatibility claims.

All 20 DMX tests pass. The first public structure differential corpus matches 24 cases/3,072 bytes: eight seeds each for populated fields, missing fields/defaults and type mismatches. It covers narrow integers, bool/float/vector values, strings, fixed int arrays with default tails, scalar four-lane float expansion, a signed five-bit field and preservation of existing attributes. Six fresh artifact hashes/timestamps and the report are in evidence/dmx-structure-source-validation.json. Other bit widths/storage types, nested metadata, float arrays, complete type coverage, diagnostics and malformed/resource-limit behavior remain to validate. Source DMX remains excluded from the game link; no DLLs were deployed.


### Nested DMX structure validation and retail encoding audit � 2026-11-08

Expanded the public structure corpus to 32 exact cases/3,584 bytes. Eight additional cases confirm archive-compatible nested behavior (packing creates a typed child, unpacking reads parent fields recursively despite a conflicting child) and two-element four-lane float arrays in both directions. Sixteen source-only short/absent array cases verify default lane filling instead of the archive's unchecked reads. All 20 DMX tests pass. Four fresh test artifacts and the reused source-library hash are recorded in evidence/dmx-nested-source-validation.json; no source-library rebuild or game deployment occurred.

A read-only audit of 78 PCF entries in retail base, DLC1, DLC2 and update VPKs found 47 binary-5, 19 binary-2 and 12 binary-3 files (format pcf 1 or 2). Entry-level results are in evidence/dmx-retail-pcf-headers.json. This establishes binary-2/3 readers as a concrete prerequisite for replacing the game's legacy DMX dependency, not merely optional historical compatibility. Loose files and full particle graph parsing were not audited by this header scan.


### Binary DMX2/3 retail particle compatibility � 2026-11-08

Generalized binary reading across versions 2-5: dictionary counts use 16 bits before version 4, dictionary indices use 16 bits before version 5, and element names/scalar strings are inline before version 4. Array counts remain 32-bit in every version. Reader preflight still checks the entire payload before graph allocation. The internal API is now ReadDMXBinary; writers continue emitting version 5.

All 21 DMX tests pass. The new retail test loads all 78 PCF entries audited from base/DLC/update VPKs with both source and historical loaders: 19 binary-2, 12 binary-3 and 47 binary-5 files. Canonical reachable-graph records match exactly, covering IDs, types, names, scalar/array bytes and shared/indexed element links; each reader consumes the full file. Workspace-only fixture copies are hash-checked before testing. Fresh library/test artifact hashes, source asset bindings and canonical comparison hashes are in evidence/dmx-legacy-binary-source-validation.json. The retail test explicitly skips when local fixture preparation is absent.

Version 4 has an implementation based on archive layout but lacks a fixture in this corpus. Versions 0/1, malformed/truncated version-2/3 inputs, disconnected-node/resource behavior and live game/particle integration remain open. No original VPKs were modified and no DLLs were deployed.


### Source DMX game-link integration started � 2026-11-08

Added PORTAL2_EXPERIMENTAL_SOURCE_DMX (default OFF). When enabled, client/server link portal2_dmx and reject implicit fallback with /NODEFAULTLIB:dmxloader.lib. Outputs go to build/cmake/windows-x86/dmx-integration, separate from prior bitmap-integration artifacts and the test mod. The current Win32 configuration has this option enabled alongside the existing source math/bitmap options. The game rebuild is in progress; no successful link, fresh DLL verification or deployment is claimed yet.

Added tools/tests/prepare_dmx_retail.py to regenerate local workspace-only PCF fixtures from a retail installation. Running it reproduced all 78 asset hashes in the prior retail-validation evidence. Original VPKs remain read-only.

### SOA particle snapshot serialization

Implemented the two missing DMX snapshot functions directly against typed CSOAContainer fields, preserving its public link signatures and object layout. Version 1 stores dimensions, attribute types, field mask, thread mode, and packed data/constant float arrays. The serializer includes separately allocated fields; the reader checks payload sizes before allocation. Forty candidate/reference cases pass, along with all 22 DMX tests. Evidence: `evidence/dmx-soa-source-validation.json`. Only Win32 is validated; raw pointer fields are not a portable interchange format. Game DLL integration and deployment remain pending.

### Source DMX game integration validated at startup

Client and server linked successfully with experimental source DMX enabled. Both fresh DLL/PDB pairs are recorded in `evidence/dmx-game-build.json`; their link maps show zero legacy dmxloader contributions and 2,626/2,678 source-DMX contributions. Backed up and deployed only to the isolated mod, with matching SHA-256 hashes. Triple Laser loaded both DLLs and reached map startup during a 60-second debugger observation without a recorded exception (`evidence/dmx-runtime-smoke.json`). The debugger detached, leaving the game running. Movement/effects confirmation, broader campaign regressions, remaining DMX format/resource gaps and the complete source-only SDK remain outstanding. An earlier deployment precheck failed before any files were copied; that previous-build launch is excluded from validation.

### VTF source library and shared native declarations

Added the incremental `portal2_vtf` source target and `VTFFileHeaderSize`. All 143 tested version pairs match the legacy archive exactly (572 bytes), including defaults, unsupported versions and the legacy 360 header read-size. This does not validate console execution. Migrated common flags/options/enums to the exact supplied `vtf_declarations.h`; compile-time checks cover Win32 processing-option size/offsets, native flags and resource entry size. Removed the redundant IMAGE_FORMAT_DEFAULT macro in favor of the existing native image-format enum. Six fresh library/test artifacts and test-report hash are in `evidence/vtf-header-source-validation.json`; snapshot binding is in `evidence/vtf-native-declarations-binding.json`.

The supplied IVTFTexture adds a virtual destructor, which shifts the current legacy interface calls. That interface must be migrated together with a source implementation; it has deliberately not been silently substituted over the old archive. Texture object/factory, image/resource serialization, processing, cubemaps and console helpers remain outstanding. No VTF library replacement is claimed, and no game DLL was rebuilt or deployed for this change.

### VTF owned image storage

Added internal CVTFImageStorage to portal2_vtf, using source bitmap sizing and owned memory rather than an engine ABI wrapper. Implements initialization, dimensions, flags, mip/face/frame sizes and image addressing. Reference behavior includes six cubemap faces, default RGBA8888 conversion, procedural+NOMIP handling, frame/face-major in-memory layout, volume/compressed sizes and allocation reuse preserving bytes. Checked products reject oversized allocations before the 32-bit bitmap API.

Both VTF tests pass. The storage differential test compares 1,980 cases and 1,013,760 exact output bytes across eleven format choices, six dimension sets, five flag combinations, two frame counts and three mip settings, including all valid frame/face/mip pointer offsets and reinitialization byte preservation. Source-only checks cover invalid indices and oversized initialization preserving valid state. Six fresh artifact hashes and the report hash are in `evidence/vtf-storage-source-validation.json`. This is an internal storage component awaiting use by the full native texture object; the factory/interface, low-resolution image/resources, file serialization, texture processing and native ABI migration remain outstanding. Forced mip counts above 31 and invalid dimensions are deliberately rejected; broader resource-failure and platform coverage remain unverified. No game DLLs were rebuilt or deployed.

### VTF resource dictionary

Added internal CVTFResources to portal2_vtf. It owns sorted metadata entries, supports inline four-byte and variable-size payloads, copies aliased input before mutation, strips flags on get/set, preserves null-input bytes when reusing allocated storage, enumerates bare resource IDs and removes zero-sized entries. The presence query retains the native bare-ID contract.

All three VTF tests pass. Resource comparisons cover 1,152 operations across 32 seeds, with 294,912 exact output bytes for insertion order, payloads, replacement, deletion, flag handling and bounded enumeration. Separate oracle checks reproduce the legacy inline-to-block stale-flag bug; source checks verify the correction, aliased updates and oversized-input rejection. Six fresh artifacts/report hash are in `evidence/vtf-resources-source-validation.json`. The legacy freed-block cache is not reproduced; newly allocated null-input bytes remain unspecified. This is an internal component, pending full texture-object integration, stock-image entries, resource file serialization, broad resource/failure validation and platform ABI work. Game VTF remains legacy; no DLLs were rebuilt or deployed.

### VTF PC 7.5 file writer

Implemented internal WriteVTFFile over the new image/resource storage and explicit file metadata. It writes little-endian fields without host struct padding, sorts the resource dictionary, places thumbnails before metadata chunks, embeds four-byte resource values, and writes image data mip-major from smallest to largest. Prefix-aware resource offsets match the legacy writer. Input dimensions/counts, thumbnail length and resource counts/sizes are checked before output.

All four VTF tests pass. The differential writer corpus compares 288 complete files (329,103 bytes including lengths and prefixes) across four formats, four shapes including volumes/cubemaps, two frame counts, three thumbnail modes and three resource configurations. All 96 zero-prefix cases also roundtrip through the reference reader with identical image bytes. Source invalid-thumbnail checks preserve the existing output. Six fresh artifacts and report hash: `evidence/vtf-writer-source-validation.json`. This remains an internal writer awaiting the native texture object; the source reader, historical versions, header-only/mip skipping, low-res allocation/processing and full texture operations are unfinished. No game DLL rebuild or deployment occurred.

### VTF full PC 7.5 reader

Added internal ReadVTFFile with explicit little-endian decoding, header/resource-span preflight and transactional output replacement. CVTFImageStorage can now calculate a layout without allocating image bytes, allowing the reader to validate the complete input before allocation. It loads thumbnails, inline/chunk metadata and mip-major image bytes into frame/face-major owned storage.

All five VTF tests pass. The reader comparison covers all 288 writer fixtures, including prefixes, and compares 370,671 bytes of metadata, cursor positions and complete decoded payloads. Source-only checks reject 1,440 truncations and 2,592 malformed-header/offset variants while preserving the input cursor and prior valid image. Six fresh artifacts and report hash are recorded in `evidence/vtf-reader-source-validation.json`. Reader scope is full PC 7.5 only; historical formats, legacy seven-face cubemaps, partial/header-only loading, real retail VTF fixtures, unknown resource flags and the native texture object/processing APIs remain outstanding. The game continues to use the legacy VTF archive; no game DLLs were rebuilt or deployed.


### Historical PC VTF reader formats

A read-only audit of 3,770 retail VPK texture entries found 2,953 version-7.5, 203 version-7.4, 287 version-7.3, 109 version-7.2 and 218 version-7.1 entries (mounted duplicates included). Entry metadata is recorded in `evidence/vtf-retail-headers.json`. This establishes historical format support as necessary for the library replacement.

Extended the source reader to PC 7.0-7.5. Pre-7.2 headers imply depth one; pre-7.3 files use sequential thumbnail/image data instead of a resource dictionary. Versions through 7.3 apply the archive's historical flag mask. Old cubemaps discard the optional seventh sphere-map face, with the archive-compatible six-face fallback when the larger layout does not fit. All input spans are still checked before image allocation.

All five VTF tests pass. The expanded reader corpus compares 1,296 decoded files and 2,004,222 bytes exactly against the historical library: versions 7.0-7.5, compressed/uncompressed/float images, volumes where supported, frames, thumbnails, resources, prefixed buffers and six/seven-face cubemaps. Each layout also rejects an incomplete minimum image payload without advancing the input cursor. Existing 7.5 truncation/malformed checks remain. Six fresh library/test artifacts, timestamps, hashes and the report binding are in `evidence/vtf-historical-source-validation.json`.

The corpus uses explicit historical transformations of previously byte-verified 7.5 writer fixtures; real retail asset decoding is still unvalidated. Partial mip chains, header-only/mip-skipping APIs, full native texture object/processing and other platform ABIs remain incomplete. Game VTF still links the legacy archive; no game DLLs were rebuilt or deployed.


### Retail VTF corpus and partial mip chains

Added `prepare_vtf_retail.py` to copy texture fixtures from read-only retail VPKs into the workspace build folder, with SHA-256 source bindings. Added a candidate/reference retail test covering all 3,770 base/DLC/update entries (1,814,198,908 encoded bytes, including mounted duplicates). Fixtures remain local build artifacts, not SDK content. Missing fixtures explicitly skip the retail test.

The first comparison found exactly 18 mismatching tool/UI textures: those files store one mip level, while the historical reader exposes a full natural mip chain. Corrected source allocation to preserve that full layout while reading only stored levels. Missing levels are zero-initialized rather than reproducing historical uninitialized memory. The test compares every stored frame/face/mip payload, thumbnail and custom resource using MD5 digests, plus exact dimensions, format, flags, mip/frame/face counts, total size, reflectivity, bump scale, low-resolution fields and final read cursor. It separately verifies that every absent source mip byte is zero; absent historical mip bytes are excluded from digest comparison because they are unspecified.

All six VTF tests pass after this correction. Retail output contains 704,296 canonical metadata/digest bytes. This validates actual installed texture reading, not the native IVTFTexture ABI or game integration. Header-only and skipped-mip loading, broader partial-chain combinations, malformed/resource limits, processing APIs and other platforms remain gaps. No game DLLs were rebuilt or deployed.

Fresh library/test timestamps and hashes, retail fixture/result bindings and both validation reports are recorded in `evidence/vtf-retail-source-validation.json`. The corpus rerun also validates exact manifest/binding agreement and complete output record counts.


### VTF skipped-mip loading

Added a skip-count argument to the internal reader. It reduces output dimensions, allocates the corresponding natural mip chain, and reads only retained levels from the small-to-large file payload. The complete discarded high-resolution tail need not be present in the supplied buffer. Thumbnail/resource spans remain checked before allocation. Negative counts retain native no-skip behavior; counts that remove the full natural chain are rejected without modifying destinations or the input cursor.

The new corpus exercises 7,776 loads across PC versions 7.0-7.5, skip counts 0-2, full and prefix-only buffers, compressed/uncompressed/float images, volumes, frames, thumbnails, custom resources, prefixes and cubemaps. Of these, 7,392 cases match 6,264,276 decoded bytes exactly against the historical archive. Another 384 cases expose an archive bug: skipped loading from full older six-face cubemaps incorrectly consumes a seventh face because a smaller seven-face prefix fits in the full file. A standalone oracle probe reproduces it. The source recognizes the exact full six-face footprint; separate assertions verify original expected pixels in the source and incorrect pixels in the archive. These cases are deliberately excluded from the exact-compatible output comparison, not silently accepted as matching.

All seven VTF tests pass, including all 3,770 retail fixtures and prior full-reader cases. Each new case also verifies rejection of incomplete minimum payloads and invalid skip counts. Fresh source-library/test timestamps and hashes, validation report and oracle probe binding are in `evidence/vtf-mipskip-source-validation.json`. Header-only loading, combined partial-chain/skipped loads, broader resource/failure cases and native texture object/processing integration remain outstanding. No game DLLs were rebuilt or deployed.


### VTF header-only parsing shared with full loading

Added ReadVTFFileHeader and owned file-header/resource records. It decodes metadata, exposes the natural image layout without allocating image pixels, retains inline resource bytes and unloaded payload offsets, and synthesizes legacy thumbnail/image records when no dictionary is stored. Header-only reads stop after the header/resource table; payload offsets may exceed the supplied header-only buffer. Full and skipped-mip loading now reuse this parser before checking and reading payload spans. Missing thumbnail dimensions normalize together to zero, matching the historical reader.

All eight VTF tests pass, including retail and skipped-mip regression tests. The new differential corpus covers 5,184 header loads (1,327,104 exact metadata bytes), versions 7.0-7.5, full/header-only input buffers, six/seven-face cubemaps, volumes, formats, thumbnails, resources and prefixes. It confirms that the native header-only path ignores the supplied mip-skip request, retains dimensions, allocates no image pixels and exposes matching thumbnail/first-image offsets and resource IDs. Another 20,736 source truncation checks preserve the input cursor and prior valid layout. Fresh artifact timestamps/hashes and the complete report are bound in `evidence/vtf-headerload-source-validation.json`.

This is internal infrastructure for the native texture object, not a completed IVTFTexture replacement. General file-offset/size queries, object reuse behavior, factory/ABI migration, processing APIs, combined partial/skipped loads and other platforms remain unfinished. No game DLL rebuild or deployment occurred.


### Native VTF file-offset and size helpers

Added internal VTFLowResFileInfo, VTFImageFileInfo and VTFFileSize helpers over owned header records and the current image layout. Queries use mip-major file ordering, frame/face offsets and the native VTF-7.0 sphere-face alias. Invalid indices, missing records and signed-range overflow return empty results instead of unchecked arithmetic. Output pointers may be null.

The differential corpus matches 5,184 cases, 88,704 frame/face/mip queries and 2,182,656 exact bytes, covering versions 7.0-7.5, volumes/cubemaps, formats, multiple frames, resources, prefixes and header-only buffers. Every modern 7.5 image query is independently checked against the actual encoded image bytes; file size with zero skipped mips matches the complete modern file. Tests also cover skipped-size counts through the full chain, the 7.0 face alias and source-only invalid/overflow cases. All eight selected VTF tests pass. Retail was not repeated because the reader implementation is unchanged; the previous complete retail corpus remains validated. Fresh artifacts and report bindings are in `evidence/vtf-fileinfo-source-validation.json`.

These helpers intentionally preserve the native logical six-face/natural-mip query contract. Legacy seventh-face physical payload handling remains in the reader; the native query results must not be interpreted as corrected physical offsets for those historical files. Queries after partial/skipped loads and object integration need further coverage. The public native texture factory/ABI, processing operations and other platforms remain unfinished. No game DLL rebuild or deployment occurred.


### VTF alpha processing and mip rectangles

Added mip subrectangle calculation, reciprocal mip alpha, mip-fraction alpha scaling and alpha-flag computation to owned image storage. The alpha operations support RGBA8888 as required by the native processing contract. Scaling respects the full-alpha mip setting and minimum alpha. Classification preserves the historical per-image binary-alpha rule and forced eight-bit flag; non-RGBA classification clears alpha flags and the alpha-test processing option. Subrectangles use native float scaling/truncation and rounded-up far edges, with copied input for safe in-place use and bounded invalid-input handling.

All nine selected VTF tests pass. The new corpus compares 2,304 alpha cases and 8,100 rectangles (1,886,544 exact bytes) against the archive. It covers single pixels, volume textures, cubemaps, multiple frames/mips, alpha distributions including separate transparent/opaque images, six fade/minimum settings, initial flags, forced alpha options and four formats. Source-only checks cover in-place rectangles, invalid levels and no modification when unsupported formats are passed to RGBA-only operations. Six fresh artifacts and the report are recorded in `evidence/vtf-alpha-source-validation.json`. Retail loading was not repeated because reader behavior is unchanged.

Format conversion, mip generation, reflectivity, low-resolution construction, cubemap processing, the full native object/factory and ABI integration remain unfinished. No game DLL rebuild or deployment occurred.


### VTF staged format conversion

Added owned-storage format conversion across every frame, face, mip and depth slice using the source bitmap library. Supports ordinary conversions, DXT1/DXT5 decoding through bitmap dispatch, selected float outputs and the three RGBA-to-DUDV targets. Conversion stages output and updates format/storage/alpha flags only after success; unsupported bitmap operations or invalid requests leave the original texture intact. Same-format requests retain native no-op behavior. DXT5-GA encoding and general compressed output remain explicitly unsupported until source bitmap compressors exist; no legacy fallback was added.

All ten selected VTF tests pass. The new corpus covers 5,952 complete-texture conversions: 361 ordinary format pairs, three DUDV targets, four DXT decode pairs, selected floating outputs/default-format requests, volumes, cubemaps, multiple frames/mips and initial alpha flags. Comparison covers 4,551,504 canonical bytes. Initial raw differences were confined to unspecified BGRX padding: generic BGRX encoders leave X unwritten in archive scratch memory. Tests normalize only those X bytes, assert deterministic zero-fill in the source, and still compare defined X bytes in direct BGRA copies and BGRX identity conversions. All colour channels, formats, flags and other payload bytes match exactly. Source-only checks reject unsupported compression/normal/invalid-format requests while preserving the original image.

Fresh library and rebuilt test artifacts, their respective build-start timestamps, hashes and the report are bound in `evidence/vtf-convert-source-validation.json`. Retail loading was not repeated because reader implementation is unchanged. Remaining bitmap conversions/encoding, mip generation, reflectivity, low-res/cubemap processing and native object/factory integration are open. No game DLL rebuild or deployment occurred.


### VTF reflectivity and gamma normalization

Added reflectivity calculation over the largest RGBA mip, averaging linearized RGB per frame/face and across all depth slices. Alpha and lower mip levels do not contribute. Non-RGBA formats retain the native 0.2 fallback; missing RGBA image memory fails without changing the supplied result.

Testing exposed fast-math gamma-table rounding: the prior source build could map byte 255 slightly above 1.0. Compiled color_conversion.cpp with strict floating-point/SSE2 semantics and made native float-reciprocal normalization explicit before gamma conversion. This preserves exact 0/1 endpoints while matching historical table rounding, rather than widening comparison tolerances.

All fourteen selected tests pass: eleven VTF tests plus bitmap gamma and two HDR regressions. The new test compares 768 reflectivity cases and 1,024 gamma-table values (13,312 bytes) bit-for-bit, covering four texture gammas, formats, volumes, cubemaps, multiple frames and colour patterns. It checks monotonic bounded tables, a linear-gamma analytic case, unchanged input images/flags, and invariance under changes to alpha and lower mips. Artifact timestamps/hashes and the report are in `evidence/vtf-reflectivity-source-validation.json`. The unchanged VTF archive from the initial reflectivity build is explicitly recorded as reused; the math archive and affected test binaries were rebuilt with verified timestamps.

Broader colour API coverage, mip generation, low-res/cubemap processing, compression and native object/factory integration remain unfinished. The shared math change has not been deployed to the game: no game DLLs were rebuilt or replaced.


### VTF cubemap face orientation

Added source-owned cubemap orientation for all six faces, frames and mip levels. Each face follows the reference rotation/flip sequence, confirmed from the archive disassembly and its jump-table relocations. Non-cubemaps remain unchanged. Compressed or header-only cubemaps return failure before mutation; orientation belongs before compression. Existing bitmap orientation routines preserve historical odd-dimension behavior.

All twelve selected VTF tests pass. The new corpus contains 504 cases across six pixel sizes, seven dimensions (including odd sizes), one/three frames, cube/non-cube images, three input patterns and two successive passes. All 2,981,664 output bytes match the reference exactly. Tests also check unchanged flags, non-cube/constant-image invariance, and source rejection without modifying unsupported compressed storage. Fresh archive/PDB and candidate/reference EXE/PDB timestamps and hashes are recorded in `evidence/vtf-cubemap-source-validation.json`, together with the test report hash.

The retail reader corpus was not repeated because loading code did not change. No game DLL rebuild or deployment occurred. Mip generation, low-resolution construction, sphere/hemisphere maps, border processing, compression and the full native texture object/factory are still open; this library is not yet substituted into the game.


### VTF mipmap generation

Added transactional source mipmap generation using source bitmap resamplers, including texture clamp flags, nice filtering, normal/DUDV processing, alpha-test thresholds, per-channel linear/exponential decay and color premultiplication by mip level. The input level is max(0, destinationMip-4), matching the archive's bounded reduction chain. Normal textures normalize generated RGBA normals; top-level data remains unchanged. Successful PC processing clears PWL_CORRECTED while preserving SRGB. Failed resampling leaves all original bytes and flags intact.

All thirteen selected VTF tests pass. The new 160-case corpus compares 7,586,400 bytes exactly against the reference for RGBA8888, RGB323232F and RGBA32323232F; flat/cube/volume layouts; one/three frames; and eight processing modes (normal modes limited to RGBA). Long chains exercise filtering from an earlier generated mip. Float filtering retains the reference's two-dimensional behavior, including unchanged remaining depth slices; this is not a claim of improved volume HDR filtering. Tests also check top-mip preservation, flag updates and rejection of unsupported requests. Fresh archive/PDB and both test EXE/PDB timestamps/hashes are recorded in `evidence/vtf-mipmap-source-validation.json` with the report hash.

Console gamma conversion remains explicitly unsupported. The helper accepts a precomputed LOD mip offset, but automatic resource binding and nonzero-offset behavior still need validation. Additional option combinations, thumbnails, sphere/hemisphere maps, edge blending, compression and the complete native object/factory remain unfinished. No game DLL rebuild or deployment occurred, and the unchanged retail reader corpus was not repeated.


### Resource-aware VTF mipmap generation

Added GenerateVTFMipmaps to bind owned LOD resources to the source processing implementation. It reads the four-byte LOD record, uses the smaller PC/console X exponent for both dimensions as the reference does, and calculates the decay mip offset without signed shifts or overflow. Missing records use zero offset; undersized records and selected exponents above 30 fail before mutation. This replaces caller-supplied offsets for the resource-aware path without modifying the public engine ABI.

All fourteen selected VTF tests pass. The additional 432-case corpus compares 21,848,832 bytes exactly, covering absent/present resources, nonzero offsets, differing PC/console X and Y values, linear/exponential decay and mip premultiplication across three formats, flat/cube/volume images and one/three frames. Source-only checks verify malformed-resource failure preserves image bytes and flags. Fresh library and test artifact timestamps/hashes and the report are recorded in `evidence/vtf-lodmipmap-source-validation.json`.

Native texture object integration remains pending, as do console gamma conversion, thumbnail construction, sphere/hemisphere processing, edge blending and compression. No game DLLs were rebuilt/deployed. The unchanged retail reader corpus was not repeated.


### VTF console gamma preprocessing

Added OPT_SRGB_PC_TO_360 preprocessing for RGBA8888 using the source SrgbGammaTo360Gamma routine and a per-call 256-byte conversion table. RGB channels of the largest mip's first 2D slice are converted before generating lower levels; alpha and other top-mip depth slices remain unchanged, matching the reference. RGB323232F bypasses conversion as in the reference. Successful console-gamma processing sets PWL_CORRECTED; ordinary processing still clears that flag. Output remains transactional on resampling failure.

All fifteen selected VTF tests pass. The new 112-case corpus matches 3,944,928 output bytes exactly across the supported formats, frames, cubes, volumes and existing mip processing modes. Alpha preservation, untouched volume slices and flag behavior are checked. Fresh archive/PDB and candidate/reference EXE/PDB timestamps and hashes are in `evidence/vtf-consolegamma-source-validation.json` with the report hash.

The RGBA32323232F/console-gamma combination remains explicitly unsupported: the archive applies byte conversion to float memory, and intended native HDR semantics need further verification. This Windows x86 texture-processing test does not establish console platform support. Thumbnail construction, sphere/hemisphere processing, edge blending, compression and complete native texture object integration remain open. No game DLLs were rebuilt or deployed; the unchanged retail reader corpus was not repeated.


### VTF thumbnail construction

Added ConstructVTFLowResImage using source nice-filter RGBA resampling at gamma 2.2, followed by source format conversion. It samples frame zero, face zero and the first top-mip depth slice, matching native behavior. Non-RGBA inputs retain the existing thumbnail unchanged. Invalid dimensions, rejected resampling or unsupported conversion preserve the previous output; success replaces it atomically.

All sixteen selected VTF tests pass. The new 200-case corpus compares 11,904 bytes exactly across RGBA8888, BGRA8888, RGB888, BGR888 and BGR565 output, five image shapes, one/three frames and four patterns. Each generated thumbnail is also serialized and read back with byte and metadata checks. Tests verify the main image and flags remain unchanged. Initial RGB565 cases failed in both candidate and reference (reference failure recorded in build/logs/vtf-thumbnail-rgb565-reference.log); tests now use supported BGR565 and retain RGB565 rejection checks. No tolerance was loosened.

`evidence/vtf-thumbnail-source-validation.json` binds artifact hashes, timestamps and the passing report. Library timestamps are checked against the initial source build; test executables/PDBs against the later test correction build. Compressed thumbnail output still needs the source compressor. Native texture object integration, sphere/hemisphere processing, edge blending and remaining processing combinations are unfinished. No game DLL rebuild or deployment occurred; the unchanged retail reader corpus was not repeated.


### Compression source investigation

The supplied reference snapshot contains ATI's public compression header but no codec implementation. Symbol inspection confirms the legacy bitmap archive embeds ATI codec objects. Downloaded AMD GPUOpen Compressonator V4.5.52 at commit 9da0bc2be8d095adfab04ba9262e94842b48dac2 into build/compressonator-reference for evaluation; upstream source retains MIT-style ATI/AMD copyright and license notices. Nothing is vendored into the SDK or linked into the game yet.

Built the upstream scalar compressonatorxcodec.cpp as an isolated Windows x86 probe with a small build-only dependency header. Its modern optional core API path is not enabled. The probe compares CompBlock1X against the embedded legacy implementation over 256 alpha blocks: 128 six-point and 128 eight-point cases. All endpoints match; all eight-point records match exactly. Eighty six-point cases differ in indices and error because the newer implementation selects fixed zero/full alpha entries that the legacy corpus does not select. Independent integer-alpha reconstruction shows the candidate is never worse and improves 79 cases (one index difference is an equal-error choice). This is a documented behavioral difference, not an exact-compatible replacement claim.

Source identities, artifact hashes, comparison totals and reconstructed errors are recorded in evidence/compressonator-alpha-probe.json. Initial probe misuse enabled fixed ramp endpoints in eight-point mode; corrected to the upstream caller convention (six-point only) before recording results. The reference test link emits a static/dynamic CRT conflict warning that needs resolution before permanent test integration. Next: verify actual packed block encoding/decoding, RGB endpoint fitting, source/runtime configuration and a representative texture quality corpus; then vendor the minimal licensed code and integrate a source compressor. No game DLL or SDK library deployment occurred.


### Compression RGB fitting and packed-block comparison

Extended the isolated AMD codec probe to compare RGB endpoint fitting in three/four-point modes with refinement on/off, over 512 constant/random color blocks. Changed the probe targets to the static MSVC runtime used by the legacy codec archive. The rebuilt probe emits no warnings; the prior static/dynamic CRT conflict is resolved. Alpha regression was rerun and retained the previous results.

The RGB endpoints differ in 191 cases and indices in 98. Added tools/tests/analyze_compressonator_probe.py to independently pack these results into BC1 blocks, decode endpoint/interpolation colors and measure integer RGB squared error. Candidate quality improves in 129 cases, is equal in 354 and worsens in 29; aggregate error is 59,919,688 versus legacy 60,121,554. The largest individual increase is 1,120 squared-error units. Aggregate improvement does not establish acceptance: representative texture tests, quality settings, transparent blocks and actual production conversion options remain to be checked. Packed blocks and probe outputs are retained under build/compressonator-probe.

Evidence/compressonator-rgb-probe.json records the result, source commit, warning-free build, and verified fresh timestamps/hashes for the codec archive/PDB and all four probe EXE/PDB pairs. No code has been integrated into the production SDK or deployed to the game. Next steps remain full-image codec validation and a documented source compressor selection, followed by source bitmap/VTF integration.


### Actual image compression dispatch and reference corpus

Disassembly of legacy colorconversion.obj establishes that ConvertToDXT calls S3TCencode, while ConvertToATIxN calls ATI_TC_ConvertTexture. The earlier AMD scalar block probes therefore do not establish DXT compatibility; they evaluate a potential replacement algorithm and remain useful for ATI-format work. S3TC channel weighting constants are recorded with exact decoded float values in evidence/bitmap-compression-dispatch.json. No compression library has been accepted for SDK integration.

Added bitmap_compression_reference, an excluded-from-default-build CMake executable that exercises the actual ImageLoader::ConvertImageFormat API. Its 96-case corpus covers four sizes (4,8,16,32), six patterns (black/white/gradient/noise/binary-alpha/varying-alpha) and four requested formats. DXT1, DXT3 and DXT5 each succeed in 24 cases; RGBA-to-DXT1_ONEBITALPHA is rejected in all 24. Every call is repeated for determinism, the source is checked unchanged, a 64-byte output suffix is checked for overruns, and rejected output is checked unchanged. The binary corpus contains inputs and outputs for subsequent replacement comparisons.

The evidence records the corpus/record hashes, dispatch object/archive hashes and fresh oracle EXE/PDB timestamps. This is historical library behavior, not a claim that the retail game invokes an encoder at runtime. Next compare packed candidate output against this correct public-API corpus and representative texture inputs, including channel weighting and alpha semantics, before integrating source compression. No game files or original source directories changed.


### Source codec versus actual DXT1 image conversion

Added an evaluation-only image encoder using pinned AMD scalar RGB fitting, legacy S3TC channel weights, three/four-point trials and one-step 3D refinement. It packs real BC1 blocks for the 24 successful DXT1 cases in the public-API reference corpus. Added independent corpus parsing, BC1 decoding and weighted RGB error comparison, including a check that ordinary DXT1 output does not manufacture transparency.

Only one image is byte-identical. Nine have equal weighted error and fifteen are worse; none improve. Candidate weighted error totals 9,455,419.17 versus legacy 8,267,893.33 (about 14.36% higher). This configuration is rejected for SDK integration. Earlier ATI block-level comparisons cannot override this end-to-end regression against the correct S3TC path. The result does not establish that all AMD configurations are unsuitable; it identifies a failing configuration with reproducible input/output evidence.

Evidence/compressonator-dxt1-image-probe.json binds configuration, corpus hashes, per-image metrics, source hashes and fresh image-probe EXE/PDB timestamps. The unchanged codec archive is explicitly reused. No production source compressor or game deployment was added. Further work must evaluate improved fit selection/configuration or another source encoder against this baseline, then use representative texture inputs and DXT3/DXT5/alpha coverage before integration.


### Decoded-error selection experiment

Verified scalar codec channel-weight ordering from the pinned source: weights 0/1/2 multiply R/G/B respectively, so the DXT1 regression is not a channel swap. Expanded the evaluation-only image probe to sixteen endpoint fits per block (three/four points, two refinement modes, steps zero through three). Each fit is quantized and decoded with integer BC1 interpolation; indices are reassigned to the nearest palette color and the lowest independently computed weighted error is chosen. Selection reads no legacy output.

The same 24-image S3TC baseline still has fifteen regressions and nine equal-error cases; one image remains byte-identical. Total candidate error changes only from 9,455,419.17 to 9,454,261.29 versus reference 8,267,893.33. Thus codec-reported error selection is not the main cause. This expanded scalar configuration also remains rejected for integration. The original probe source is retained in build/compressonator-probe/image-probe-original.cpp.

Evidence/compressonator-dxt1-selection-probe.json records parameters, timings, source identities and fresh probe EXE/PDB timestamps/hashes. Inspected the pinned release's newer CMP_Core BC1 path and build dependencies; it is the next candidate to evaluate. This does not prove any additional platform support, replace any SDK archive or change deployed game DLLs.


### New CMP_Core BC1 evaluation

Built the pinned release's newer header-based CPU BC1 encoder with the required CPU detection and SIMD translation units. The probe explicitly selects EXTENSION_NONE (scalar), maximum quality 1.0, no alpha and no adaptive weighting; AVX implementations are linked but not selected. Original supplied source folders remain untouched. AMD CPU math source dependencies were fetched only into the pinned build reference checkout.

The unmodified high-quality CPU path hard-codes equal RGB weights despite the requested weighting options. Its 24-image corpus gives weighted error 11,911,925.01 versus the S3TC baseline 8,267,893.33, with fifteen regressions. A test-only copied header changes that one initialization to the requested weights; error falls to 10,060,680.10 but still has fifteen regressions. Both configurations remain rejected for integration. This is not proof that every CMP_Core configuration fails, and does not justify lowering the acceptance bar.

The upstream file is unchanged; the exact local probe diff is stored in build/compressonator-probe/weighted-probe.patch. Evidence/compressonator-core-image-probe.json binds both result sets, source/patch hashes and fresh probe EXE/PDB timestamps. No production SDK library or game DLL was replaced. Next work must evaluate another source encoder or reproduce the legacy S3TC fitting behavior, with actual texture and alpha coverage before adoption.


### ICBC source compression evaluation

The pinned AMD release does not contain the alternative external encoder headers mentioned during exploration; checked the actual git tree before proceeding. Fetched MIT-licensed ICBC v1.05 at commit f06e053377feaaa1fe6d433459f625622f8081d9 into build/icbc-reference, keeping it isolated from production. Added tools/tests/icbc_image_probe.cpp for the existing public-API DXT1 corpus. Windows x86 scalar mode, D3D10 decoder, and square roots of S3TC weights match ICBC's squared-distance weighting convention.

Unmodified maximum quality emitted transparent indices in four blocks despite disabled transparent-black mode, and the independent checker rejected that result. Level8 avoids this but has sixteen image quality regressions. Selecting among all ten quality levels and both three-color settings using independently decoded integer palettes, with opaque-only index reassignment, reduces this to nine regressions. Adding strict-decrease coordinate descent over the six quantized endpoint channels reduces it to two regressions, with nine improvements and thirteen equal-error cases. Total weighted error is 8,230,891.80 versus legacy 8,267,893.33, about 0.45% lower. Selection/refinement never consult legacy output; upstream source is unchanged.

Evidence/icbc-dxt1-image-probe.json records source/configuration hashes, intermediate results, a deterministic repeated run, and fresh EXE/PDB timestamps and hashes. Aggregate improvement does not establish acceptance: two synthetic cases still regress, and representative textures, alpha formats, performance, and production integration remain unchecked. This provides a substantially closer source candidate for the next comparison. No SDK library or game DLL was replaced and no additional platform support is claimed.


### Retail texture compression comparison

Extended the legacy public-API oracle with bounded corpus-input mode, retaining source immutability, duplicate-encode determinism and output-suffix guard checks. Generalized the candidate and independent comparison runner to explicit expected corpus sizes and rejected truncated candidate headers. Added prepare_compression_retail.py: it verifies source asset hashes and extracts block-aligned 64x64 center crops from restricted complete single-frame 2D VTFs, choosing 48 evenly spaced unique files in entry-name order. Compressed and uncompressed source formats are separate corpora; original asset folders are read-only and fixtures already reside in the workspace.

Of 48 DXT1 recompression samples selected from 1,554 eligible assets, 37 improve, six regress and five tie. Weighted total error is 3,877.70 versus 14,061.25. Because already-compressed inputs can favor endpoint recovery, also tested 48 uncompressed BGR888/BGRA8888 samples selected from 142 assets: 37 improve, one regresses and ten tie, with weighted error 931,109.17 versus 966,895.60. Alpha is deliberately ignored for these opaque BC1 tests. The manifests bind each crop to its source texture and decoded input hash, and the evidence identifies every regressing texture and per-pixel increase.

Evidence/icbc-retail-compression-probe.json binds both result sets, tool/source hashes, build logs via retained workspace files, and freshly linked reference/candidate EXE/PDB timestamps. Re-running the original synthetic corpus preserves both the reference and candidate outputs byte-for-byte. These are 96 crops, not full asset quality certification; uncompressed assets are primarily UI textures. DXT3/DXT5 and alpha handling, API integration, production build configuration, full textures and platform validation remain unfinished. No game DLL deployment occurred. The source candidate now has useful retail-quality evidence for an explicit integration decision rather than relying only on synthetic totals.


### Source DXT3/DXT5 alpha block encoder

ICBC v1.05's public compress_bc3 implementation returns a placeholder result without encoding. Added independent source alpha encoders in src/bitmap/image_block_alpha.cpp, compiled into portal2_bitmap with a private engine-independent header. DXT3 selects the nearest decoded four-bit alpha. DXT5 exhaustively considers every endpoint pair and selects minimum squared error against the integer-decoded alpha palette, with repeated-value grouping and incumbent pruning. Both produce explicit little-endian bytes, have deterministic tie handling, stage output for overlapping buffers, and use no legacy codec or engine interfaces.

The new bitmap_block_alpha CTest passes 288 native cases: all 256 constants and 32 known representable BC3 blocks, including exact BC3 reconstruction, unchanged input, guarded output, aliasing and repeated-output checks. Independent Python decoding of 1,020 blocks from the actual legacy ImageLoader conversion corpus shows DXT3 is byte-identical for all 510 blocks (squared error 32,416 each). DXT5 improves 71 blocks, worsens none, and ties the rest, with total squared alpha error 56,419 versus 62,487. Only fourteen DXT5 blocks are byte-identical; different equally accurate endpoints are an intentional source-codec difference, not an exact-output claim.

Evidence/bitmap-block-alpha-source-validation.json binds tests, comparison data, source identities and fresh source bitmap LIB/PDB plus test EXE/PDB timestamps/hashes. Added the test to bitmap-validation-build. The encoder is not wired to public image conversion yet: BC2/BC3 four-color block construction, image-level contracts, alpha asset coverage, performance and platform validation remain. Existing game DLLs were neither rebuilt nor deployed.


### Source image compression integration

Vendored the unmodified MIT-licensed ICBC v1.05 header/license at the tested commit, with SHA-256 provenance and distribution notices. Added a private color-block implementation using the validated endpoint proposals, integer-decoded index selection and quantized endpoint refinement. Four-color palettes are explicitly used for BC2/BC3, independent of endpoint ordering. Initialization uses std::call_once. Combined it with the source alpha implementation in image_encode_dxt.cpp and connected RGBA8888 conversion to DXT1/DXT3/DXT5 through the existing public ImageLoader entry point. Encoding stages the complete result before committing, supports overlapping buffers, checks arithmetic and rejects unsupported dimensions/strides without output mutation.

The source bitmap target now builds as C++17 under VS2022. Initial builds exposed the old math-header clamp macro against standard algorithms in PSD and TGA code; corrected standard-header order in those two source files. Existing header macro redefinition/typedef warnings remain and are not reported as resolved. Eight targeted CTests pass: alpha blocks, row conversion, PSD, TGA rectangles, VTF conversion, thumbnails, compression contracts and full compression comparison. The contract test covers 48 rectangular/invalid dimension cases plus concurrent first use, null pointers, explicit stride rejection, guarded output and overlapping buffers. Updated the former unsupported-DXT1-thumbnail assertion to test actual black thumbnail compression/decoding, while retaining unsupported one-bit-alpha rejection.

The 96-case actual-API corpus includes 72 successful DXT1/3/5 images and 24 one-bit-alpha rejections. Each format has nine color improvements, two small regressions and thirteen equal-error images. Aggregate color error is lower for each format; DXT3 alpha error matches and DXT5 alpha error improves. The comparison gate enforces aggregate color nonregression and per-image alpha nonregression while retaining individual deltas. Both 48-image retail corpora produce byte-identical output to the previously validated isolated candidate after integration. Compression output is not claimed byte-identical to legacy.

Evidence/bitmap-compression-source-integration.json binds the passing report, provenance, source/build logs and fresh source bitmap LIB/PDB and compression EXE/PDB files. This adds working source compression, but positive multiple-of-four RGBA input is the verified scope: other input formats, tiny mip levels/partial edges, ATI encoders, DXT5-GA, full native VTF objects and platform validation remain open. No original source/Steam files or deployed game DLLs changed.


### Tiny mip levels and BGRA/BGRX compression

Characterized 336 legacy layout cases across seven source formats, three DXT formats and 1/2/4/8-pixel dimensions. RGBA8888, RGB888, BGRA8888 and BGRX8888 are accepted; ABGR8888, BGR888 and A8 are rejected. RGB888 DXT3/DXT5 output changes when only bytes beyond the nominal source image change, so this legacy behavior is not reproduced in the source implementation. Support for that format remains explicitly deferred. No observed legacy destination write exceeds its reported compressed size for this corpus.

For tiny RGBA mips, the original writes a full block. Comparing valid decoded texels shows the same result as repeating the source image through a 4x4 block; clamping a 2-pixel edge does not match. Differences in unused color indices and alpha values explain why full block byte comparisons initially failed. Added tiled 1/2-pixel dimensions to the source encoder, retaining rejection of three-pixel and larger partial-block dimensions until sizing semantics are characterized. Added BGRA input swizzling and opaque BGRX alpha, with unchanged explicit-stride rejection.

All four targeted CTests pass. Compression contracts now cover 90 dimension/layout cases, plus BGRA equivalence, BGRX alpha independence, guards, aliasing and concurrent initialization. A separate 336-case source layout probe confirms all 144 supported combinations succeed without padding dependence, input mutation or output-size overrun. VTF conversion now accepts full 8x8-to-1x1 mip chains: 56 bytes for DXT1 and 112 for DXT3/5; DXT1/5 color and alpha are decoded at each level. DXT3 chain size is checked, but its public decode path remains unavailable. Existing canonical VTF conversion and thumbnail results still pass.

Evidence/bitmap-tiny-mips-source-validation.json records the original and source layout payloads, source/build hashes, four passing tests and fresh bitmap LIB/PDB plus four test EXE/PDB pairs. This closes the tiny-mip blocker for the verified source formats. RGB888 safe semantics, arbitrary partial edges, ATI formats, DXT5-GA, full native VTF interfaces and platform validation remain. No deployed game DLLs changed.


### DXT5-GA normal-map encoding

Implemented the existing public ConvertNormalMapARGB8888ToDXT5GA entry point using source code, plus an internal failure-reporting entry for transactional VTF conversion. Disassembly and decoded oracle samples verify the ATI word-layout convention: raw source byte 1 goes to green, byte 2 to alpha, and red/blue become zero. This is deliberately documented rather than inferred from the misleading byte-order spelling. Added exact search over the six-bit green endpoint grid, combined with the source alpha search, and enabled normalToDXT5GA for DXT5 output from supported four-byte source formats. Other destination formats remain rejected without modifying the texture.

The initial strict repeat check exposed nondeterministic legacy output on tiny input. The diagnostic now records both oracle outputs and continues to enforce unchanged source and output guards; the source result must repeat exactly. Across 64 image cases (1/2/4/8 sizes, sixteen patterns), source green and alpha errors are each no higher than either reference run. Three targeted CTests pass, including normal comparison, general compression contracts and VTF conversion through 1x1 mips. Distinct constant channel values verify packing at every mip, rather than merely checking a uniform gray image.

The VTF decode test initially caught a compatibility detail: the historical SDK DXT5 decoder follows DXT1 endpoint-order rules for color. Source BC2/BC3 color now uses canonical descending endpoints; this is valid standard encoding and also selects the SDK decoder's four-color path. The legacy decoder implementation remains unchanged. Reference and source normal outputs need not be byte-identical.

Evidence/dxt5ga-source-validation.json binds the actual final comparison report, sources, build logs, fresh bitmap LIB/PDB and three test EXE/PDB pairs. VTF LIB/PDB freshness is bound to its earlier source-conversion build, before the color-only relink. Public void calls retain their ABI; VTF uses explicit failure reporting and staged commit. A representative retail normal-map corpus, remaining VTF APIs, other pixel formats and platform validation remain open. No game DLLs or original source folders changed.


### Source ATI1N/ATI2N encoding

Characterized the actual ImageLoader encoder with 128 cases covering ATI1N/ATI2N, 1/2/4/8 square dimensions and sixteen input patterns. Native ARGB8888 is a word-layout input: ATI1N stores raw input byte 2; ATI2N stores byte 1 in the first block and byte 2 in the second. This differs from simply guessing the order from the decoder. The source implementation preserves the encoder's emitted order and the independently validated decoder remains unchanged.

Added image_encode_ati.cpp, using the source scalar endpoint search, tiled tiny mip blocks, checked dimensions and staged output commit. Connected ARGB8888-to-ATI1N/ATI2N conversion to the public dispatch with native zero-stride requirements. Four targeted CTests pass, including the unchanged ATI decoder oracle corpus. The new 128-image comparison independently decodes both scalar channels and requires the source's error in each channel to be no higher than either reference invocation. Source output repeats exactly; tiny legacy ATI1N cases sometimes differ between calls and both results are retained.

Added 32 ATI layout contract cases covering channel values, zero unused decoded channels, source immutability, output guards, in-place encoding, ignored input bytes, unsupported source formats and explicit stride rejection. VTF converts full 8x8-to-1x1 ATI mip chains, checks 56/112-byte sizes, clears alpha flags and verifies per-level channel values. This uses the existing VTF conversion path; the VTF archive itself was unchanged.

Evidence/ati-encode-source-validation.json binds the final comparison, passing test report, source/build hashes and fresh source bitmap LIB/PDB plus four test EXE/PDB pairs. Compression bytes are not claimed identical to legacy. More source formats, arbitrary partial blocks, representative retail ATI assets, native VTF interface completion and platform validation remain. No original source or game installation files were modified and no game DLLs were deployed.

### Source VTF base-mip normal normalization

Added CVTFImageStorage::NormalizeTopMipLevel using the source bitmap normalizer. The legacy PostProcess call sequence and NormalizeTopMipLevel disassembly show this step precedes mip generation, visits every frame/face and includes all volume slices in mip zero. Non-normal textures are unchanged. The source explicitly rejects missing image storage and unsupported normal-map formats; it does not reproduce unsafe four-byte processing of other layouts.

A new reference comparison invokes legacy PostProcess with mip generation, cubemap reorientation and sphere generation disabled, isolating normalization while leaving its other read-only/image-independent processing active. All 128 cases match exactly across 1,048,576 canonical bytes. Coverage includes two-dimensional, volume and six-face cube images, one/three frames, normal flag on/off and eight patterns including zero vectors, extremes and random channels. Both executables verify lower mip levels and alpha bytes remain unchanged. Source-only checks cover missing pixels and unsupported format rejection.

Evidence/vtf-normalize-source-validation.json binds source/build/report hashes and freshly linked VTF LIB/PDB and both test EXE/PDB pairs. The targeted vtf_normalize CTest passes. This closes one processing operation; complete PostProcess, sphere/hemisphere generation, border matching and the native texture object/API remain unfinished. No deployed game DLLs or original installations changed, and no additional platform support is claimed.

### Combined VTF post-processing — validation still failing

Added PostProcessVTF to combine cubemap orientation, base normal normalization, resource-aware mip generation, alpha operations, reflectivity and alpha-flag computation in archive order. Pixels/options/reflectivity commit together after success; invalid LOD processing is tested after preliminary mutations and leaves the original intact. GenerateSpheremap preserves the observed PC archive behavior: no seventh-face generation or pixel mutation. Hemisphere output remains a separate missing operation. The supplied Portal 2 declarations also identify the seventh sphere face as obsolete, but this does not prove every native implementation is equivalent.

The first 768-case differential run exposed 146 mismatches. Disassembly confirms that the old alpha operations blindly write every fourth byte for width*height*depth texels even on float images, altering float component bytes. The processing API documents default-format input. The source now rejects these unsupported float-alpha combinations before mutation; 144 such combinations have explicit source rejection checks and are not counted as reference matches. Initial failing outputs remain in the test-results directory.

Of the remaining 624 combinations, 622 match exactly and two remain mismatched. Cases 196 and 197 are 4x4x4 RGBA volumes, three frames, nice filtering, mip generation enabled. Each differs at one byte in its final mip: 110 versus 108 (blue), and 117 versus 116 (alpha), respectively. Flags and reflectivity match. Both differences reproduce in isolated processes. The optional case selector dumps the 4/4/4 filter kernel: 7,208 of 13,824 weights differ, and double-summed weights are 0.9899803773 (source) versus 0.9896986075 (archive). This localizes a previously uncovered numerical discrepancy; it does not yet establish the precise cause or justify accepting the output difference. The strict comparison remains failing.

Evidence/vtf-postprocess-source-progress.json binds exact mismatches, isolated kernel outputs, source/build/report hashes and six fresh VTF/test LIB/EXE/PDB artifacts. The newer test-only probe relink is newer than the recorded library rebuild start. No game DLLs were rebuilt/deployed. Next work is to resolve the kernel discrepancy (including arithmetic and math-library rounding), then rerun combined processing before integrating the native texture object. No completion or additional-platform claim is made.

### VTF post-processing filter discrepancy resolved

Compared the actual source-object disassembly with the archive: the source x86 compiler used an x87 register for two consecutive window-weight multiplications after the CRT sine return. The archive rounds each multiplication to single precision with SSE. Added an explicit volatile float intermediate between reciprocal multiplication and scaling by three. This specifies the intended rounding in source without importing an old runtime routine, an assembly shim or fixture-specific constants.

The two previously failing volume cases now match. All 624 supported PostProcess combinations compare byte-for-byte; 144 unsupported float-alpha combinations remain explicit rejection tests, not reference matches. Expanded the direct kernel corpus from 54 to 72 cases to include depth ratio four and its 24x24x24 kernel. All 7,963,776 canonical kernel bytes match exactly. Removed the former relative-tolerance exception from the comparison runner rather than relaxing it. RGBA resampling and VTF mipmap regression comparisons also pass; four targeted CTests pass in total.

Evidence/vtf-filter-rounding-source-validation.json binds final output hashes, the compiler evidence, build/report/source hashes and twelve verified fresh source bitmap and test LIB/EXE/PDB artifacts across the two builds. The VTF archive and unchanged reference executables were reused and are not claimed freshly linked. This supersedes the numerical blocker recorded in vtf-postprocess-source-progress.json. Hemisphere generation, cubemap borders, native VTF object/public API migration and the broader SDK goal remain incomplete. No game DLL deployment or additional-platform claim occurred.

### Source hemisphere-map generation

Added GenerateHemisphereMap on owned VTF storage, with all six look-direction transforms, dominant-axis face selection and tie ordering, signed projection and half-texel rounding. Four samples at the native quarter-pixel offsets are averaged as integer RGBA bytes. Outside the disc, the archive samples the horizon using the original x/y coordinates; it does not use the temporary normalized vector. The source implements the observed sampling directly and stages the complete output before writing, allowing in-place output.

All 432 cases compare byte-for-byte across 3,538,944 canonical bytes. Coverage spans face sizes 1/2/4/8/16/32, six directions, three selected frames and four patterns (constant, face/frame identifiers, coordinate ramps and random RGBA). Both sides check source/flags preservation and output guards; source checks additionally cover aliasing and invalid dimensions, direction, frame and null output.

A bounded reference probe confirms the PC archive ignores targetWidth/targetHeight and writes the source face dimensions. The probe allocates enough space for the actual write. The source rejects mismatched dimensions before touching output instead of risking overflow. Arbitrary resized hemisphere output is not claimed supported. The operation is limited to RGBA8888 cubemaps; public native object/factory integration and cubemap border matching remain pending.

Evidence/vtf-hemisphere-source-validation.json binds source/report/build/output hashes and six fresh VTF LIB/PDB and candidate/reference EXE/PDB artifacts. The targeted vtf_hemisphere CTest passes. No game DLL was rebuilt or deployed, original installations remain untouched, and no additional platform support is claimed.

### Source cubemap border matching

Added MatchCubeMapBorders using the archive's cubemap/skybox vertex layouts. Matching edge interiors are averaged in RGBA pairs; shared corners are averaged across three faces in vertex order. That order is significant for the 1x1 mip, where the same face pixel participates in multiple corner groups. The implementation operates on every mip and frame.

A separate reference probe extracts both face-vertex layouts and characterizes source-format/stage/final-format rules. The observed PC entry point immediately returns for non-RGBA source formats, including already-compressed images. With RGBA input, stage 1 blends for final formats other than DXT1/DXT5, while other stages blend only for DXT1/DXT5. Stage-1 DXT archive work stores an internal snapshot without changing public pixels; no private snapshot is needed for the observed public pixel behavior implemented here. This is not a claim to have validated all multi-stage compression workflows or independently rebuilt the unreachable palette helpers.

All 960 cases match exactly across 31,457,280 canonical bytes: five source formats, four sizes, three stages, four final formats, two orientations and one/three frames. Ninety-six cases modify image bytes; the remaining 864 preserve them. Texture flags remain unchanged. The independent probe and reference-test outputs also match each other exactly. The vtf_borders CTest passes.

Evidence/vtf-borders-source-validation.json binds source/probe/build/report/output hashes and eight fresh VTF/test/probe LIB/EXE/PDB artifacts, each checked against its appropriate build start. Native VTF object/factory, public declaration migration and integration remain incomplete. No game DLL was rebuilt/deployed; original files are untouched and no additional-platform support is claimed.

### Native VTF interface migration gate

Compiled separate Windows x86 probes against the current declaration and the supplied Portal 2 declaration using MSVC's actual class-layout report. Static assertions cover pointer/interface size, the 36-byte processing options structure, destructor behavior and representative method signatures. The native interface has a virtual destructor in slot zero and 55 methods at slots 1 through 55; the old interface has those same methods at slots 0 through 54.

Added verify_vtf_interface_layout.py to compare all compiler-reported slots and both existing generated engine-call mappings. All 110 mapped client/server calls agree with the supplied native declaration. This is a declaration/mapping check, not fresh engine-runtime verification or proof of a source factory. The compiler probes contain representative dispatches but do not instantiate a fake engine object.

The switch must include the public declaration, source-built CreateVTFTexture/DestroyVTFTexture object, removal of IVTFTexture adaptation on both sides and isolated legacy headers for the archive-oracle tests. Simply adding the destructor to the current public header while retaining vtf.lib would dispatch through incorrect slots. camomaterialproxy.cpp is in the client target and its CCamoTextureRegen::RegenerateTextureBits callback receives engine-owned IVTFTexture; this is a concrete regression boundary for the native switch. The old template/HL2/Swarm menu loaders found in the source tree are not evidence that those files are in the active Portal 2 target.

Evidence/vtf-interface-layout-comparison.json records both complete slot maps and the coordinated switch requirements. Evidence/vtf-interface-layout-validation.json binds source/header/build hashes and four fresh probe OBJ/LIB files. The source object/factory remains to be implemented and validated; production headers, adapters and deployed game DLLs have not changed in this step. No additional platform support is claimed.

### Native texture object initial integration

Built an isolated portal2_vtf_native source library against the supplied Portal 2 IVTFTexture declaration, including its virtual destructor. All VTF translation units in this target see the same native header. Added the source factory/object that delegates storage, file operations and processing to the source components. Production public headers, legacy game linking and adapters remain unchanged pending broader validation.

The initial native-object CTest passes nine RGBA texture round trips spanning 2D, volume and cubemap images with one/two/three frames. It checks every frame/face/mip against serialized offsets and loaded pixels, thumbnail data, inline custom resource, bump/reflectivity metadata, header-only reads, factory destruction and deletion through the native virtual interface. This is a self-round-trip integration test, not independent proof of all native behavior. Resource lifecycle, file-query behavior after mutations, wider processing dispatch, malformed input and engine-owned texture callbacks need further validation before deployment.

Evidence/vtf-native-object-initial-validation.json binds source/build/report hashes and four freshly linked native LIB/PDB and test EXE/PDB artifacts. Their timestamps were checked against the recorded build start. Existing header macro/typedef warnings remain. No game DLL was rebuilt/deployed, no original installation changed, and no additional platform is claimed.

### Native VTF resource lifecycle corrections

Compared the new native object with a separately linked legacy object across initialization, custom resource insertion, thumbnail initialization, serialization, full loading, resource deletion and reinitialization. The first comparison exposed real integration errors: the new wrapper synthesized future file offsets before serialization, dropped stock entries when resources changed, accepted flags in HasResourceEntry, and retained old thumbnail dimensions on Init.

Corrected the wrapper to keep resource/file-layout state independent of pixel mutations. Init creates the stock image entry with offset zero when absent, preserves existing resource offsets, resets thumbnail dimensions, and retains custom resources and bump/reflectivity metadata. Thumbnail initialization creates/removes its stock entry. Resource edits update owned custom records without recomputing saved offsets. Presence queries require a bare resource ID. These choices are supported by both observed oracle output and Init/InitLowResImage/FileSize disassembly.

All seven lifecycle snapshots now match exactly, including stock/custom enumeration, flag-query behavior, resource data presence and size, saved file sizes/thumbnail offsets and retained metadata. The initial nine native-object round trips still pass. Added a reproducible comparison runner and CTest registration. Evidence/vtf-lifecycle-source-validation.json binds the comparison, source/build/report hashes and eight fresh LIB/EXE/PDB artifacts against their appropriate build starts.

This validates the exercised sequence, not all resource edge cases, retained allocation pointers, malformed input, processing dispatch or engine-owned callback behavior. Native production interface/adapter removal remains pending. No game DLLs were deployed and original folders remain untouched.

### Native object differential dispatch coverage

Connected ten existing comparison corpora to the complete source IVTFTexture factory through the supplied native declaration: storage, resources, writer, reader, header-only loading, file-info queries, mip skipping, combined post-processing, cubemap borders and hemisphere generation. Each native executable links the source object; the independent oracle still links the legacy archive against its legacy declaration. No game adapter is used in these candidate calls.

All ten groups now pass, totaling 60,995,169 exact canonical comparison bytes. The first run passed seven groups; three failed because their reference-side branches intentionally assert known legacy bugs. Added VTF_NATIVE_OBJECT_TEST branches to run the existing source-correction expectations for inline-resource resizing/aliasing, ambiguous six-face historical cubemap loading and safe hemisphere dimension rejection. Canonical comparisons were unchanged. Added native public-method checks that rejected float-alpha post-processing leaves image bytes and flags intact. The registered object-lifecycle CTest also passes.

Evidence/vtf-native-dispatch-validation.json binds the final successful output pairs and logs, source/report hashes and twenty fresh native-test EXE/PDB artifacts against the two appropriate build starts. Unchanged source library and reference binaries were reused, not claimed freshly built. Initial failing reports are retained alongside later passing reports. These tests materially broaden object-level validation but do not prove engine-owned callbacks or production header/adapter migration. No game DLL was rebuilt/deployed and no new platform support is claimed.

### Production VTF migration in progress

Replaced the production public VTF header with the supplied native Portal 2 declaration and switched the client library dependency to portal2_vtf_native, with /NODEFAULTLIB:vtf.lib to prevent implicit fallback. Saved the old declaration under tools/tests/legacy_include/vtf/vtf.h and added include precedence for archive-reference test targets and the legacy layout probe. Inspection of generated Visual Studio projects confirms the client links only portal2_vtf_native for VTF and the selected reference probes resolve the legacy include first.

The initial bootstrap game build stopped in the nested JPEG build. A direct serial JPEG build passed; changed its ExternalProject build to one worker with node reuse disabled. The retried client/server bootstrap build is still running (build/logs/vtf-production-bootstrap-retry.log). This build is deliberately not deployable yet: existing generated VTF adapters must be regenerated using fresh compiler PDB layouts, followed by another link and runtime validation. No new game DLLs have been staged.

Added tools/tests/vtf_runtime_test.cpp for an opt-in source-factory and engine-owned procedural-texture callback check. It is not yet included in the client target or compiled/tested; wire it into the post-regeneration build. The full SDK goal remains active.

### Native VTF integration audit prepared

Added tools/tests/verify_vtf_native_integration.py to gate the final switch on matching native production headers, isolated legacy oracle declarations, absence of generated IVTFTexture adapters/traits, source factory/destructor contributions in the client link map, no old vtf archive contributions, and DLL/PDB/map timestamps newer than the final build start. The audit explicitly does not claim engine-runtime success. Python syntax validation passed; the integration audit itself has not passed yet because the bootstrap build and adapter regeneration are unfinished.

Confirmed procedural texture creation already owns one reference using the existing CTextureReference helper. The supplied engine implementation converts procedural textures according to alpha flags; updated the opt-in runtime test to request BGRA8888 with EIGHTBITALPHA so its four-byte layout expectation is intentional. The test remains unwired/uncompiled until the post-regeneration build. Bootstrap session remains live and compiling client sources without a recorded compiler error at this checkpoint. No deployment occurred.

### Native VTF production switch and engine callback validated

Completed the coordinated Windows x86 switch: production VTF declarations now match the supplied Portal 2 header, the game links portal2_vtf_native with fallback to vtf.lib disabled, and regeneration from fresh compiler PDBs removes IVTFTexture adaptation on both sides. The three texture-regeneration pointer conversions were removed automatically. Adapter counts are now 26 client and 11 server; other adapters remain. Reference test targets retain the isolated legacy header. Native/legacy compiler probes and the rebuilt writer oracle compile successfully; native writer, object round-trip and lifecycle CTests pass.

Both game DLLs linked. The integration audit verifies source factory/destructor contributions, no old VTF archive contributions, no VTF adapter classes/traits or callback pointer conversions, and fresh DLL/PDB/map timestamps. A later client-only test correction is checked against its own build start while the unchanged server is checked against its original final build start. Existing KeyValues import and compiler warnings remain unresolved. The nested JPEG build initially failed under its parallel command; a serial build passed and its ExternalProject command now uses one worker with node reuse disabled.

Backed up the prior isolated-mod DLL/PDB files and hash-verified the backup. Staged only the mod's client/server DLL/PDB files, checking hashes against audited build artifacts. Windows required elevated process/Steam IPC access for the test restart. A transient file lock during process exit prevented one copy; launch was gated on successful copying and hash verification. Original Steam and supplied source folders were not edited by this migration.

The first engine run loaded Triple Laser and passed the engine-owned procedural texture callback. Its source-factory assertion incorrectly expected one mip from NOMIP|NOLOD without procedural or forced-mip selection. Corrected the test, not library behavior, to verify the natural 84-byte/three-mip chain and explicitly forced 64-byte/single-mip layout. The final run reports `[p2sdk-vtf-test] PASS: source=1 natural-mips=1 engine-callbacks=1 engine-layout=1`. The debugger detached after 60 seconds without a recorded exception, leaving the game running. This does not establish fresh manual movement/portal testing or a complete campaign regression.

Evidence/vtf-native-production-validation.json binds final build/deployment/runtime reports and source hashes. The dependency audit now lists four baseline legacy archives; bitmap/mathlib/dmx source candidates are selected in this integration configuration, but their wider API gaps remain. VTF is source-built with remaining authoring/format and wider engine-use validation gaps, not declared feature-complete on every platform. Full SDK and remaining adapter migration work remains active.


### Source bitmap texture packer (2026-11-08)

Restored `public/bitmap/texturepacker.h` from the supplied verified Portal 2
reference snapshot (normalized the include path and removed a duplicate macro).
Added `bitmap/texturepacker.cpp` to `portal2_bitmap`. The implementation retains
the native class layout and original split selection, child allocation order,
left-first traversal, one-level coalescing, and free-list reuse behavior.

`bitmap_texturepacker` passed 16,384 operations across 64 page/gap combinations:
524,288 canonical bytes matched the original bitmap archive exactly. Independent
checks verify packed bounds, dimensions, and absence of overlap among live
rectangles. Both binaries assert the 36-byte Windows x86 class layout. All
original non-template CTexturePacker decorated symbols are present in the source
archive. Fresh archive and candidate/reference EXE/PDB timestamps and hashes are
recorded in `evidence/bitmap-texturepacker-validation.json`.

Source-only checks cover safe root removal and rejection of invalid public int
indices and zero-width rectangles. The legacy root-removal path dereferences an
invalid parent; that undefined behavior is deliberately not reproduced. Negative
gaps/nonpositive rectangle sizes and overflowing splits are rejected. Large-tree
capacity limits, explicit subtree insertion and other platform ABIs still need
coverage. This API addition does not complete bitmap migration (including CSheet
and float-image gaps), remove another adapter, or claim a gameplay regression
pass. No game DLLs were rebuilt/deployed for this addition; the existing test
mod remains unchanged.


### Native particle sheet reader candidate (2026-11-08)

Added `src/bitmap/psheet.cpp` and isolated `portal2_bitmap_sheet_native` for the
Portal 2 `CSheet` constructors, destructor and sequence lookup. The candidate
uses an exact copied header from the verified reference snapshot. That header
specifies **512 samples**, whereas the current production header and legacy
bitmap archive use **1024**. Development client constructor disassembly confirms
the 512 allocation/range and records native ownership and sparse-sequence alias
behavior (`evidence/sheet-dev-native-disassembly.json`). Its standalone lookup
symbol was unavailable; lookup currently follows the characterized legacy
algorithm with the native sample count, pending independent retail validation.

`bitmap_sheet` passes all 1,114,624 canonical bytes across eight fixtures covering
both disk versions, flags 0..7, 1/3/7 frames, and sparse indices through 65.
Comparison uses equivalent phases (native sample i, legacy sample 2*i), not a
claim that differently sized arrays are interchangeable. Bounds, 24/12/68-byte
class/record sizes, buffer consumption, sequence aliases, looping and clamping
are checked. Source-only checks cover empty sheets, invalid sequence access and
truncated input. Fresh archive and both test EXE/PDB timestamps/hashes, input
source hashes, exact output hashes and CTest evidence are recorded in
`evidence/bitmap-sheet-native-validation.json`.

The source consumes all four on-disk images but retains the native two images
per frame without the original reader's fixed stack-array writes. It preserves
the native truncation of the stored normalization span and leaves aliased frame
spans at zero. The source rejects malformed sizes/durations and limits sequence
count/indices to 65536 and frame count to 32767; broader malformed, fractional,
zero-duration, duplicate-index, text and endian behavior is not yet validated.

The initial oracle link failed on its unused material preview `materials` global;
a test-only null global satisfies that archive dependency without invoking any
material-system functions. The corrected fresh build and comparison passed.
No game DLLs were rebuilt or deployed. Production header/particle consumers
must migrate together before this candidate can replace the old path.
`CSheetExtended` remains outstanding, as do current-retail and platform ABI
checks. The full SDK migration remains incomplete.


### Sheet preview query component (2026-11-08)

Added seven CSheetExtended query methods in `src/bitmap/psheet_queries.cpp`:
validity, sequence count/order, sample lookup, time span and alpha/color flags.
They build into the isolated native sheet candidate using the supplied native
header. No material/texture vtable calls or rendering adapters were introduced.

The differential query test uses 32 controlled 16-entry sheets with aliases,
flags 0..7, sequence ordinal boundary checks and single-frame sample forwarding,
plus missing-sheet defaults. All 44,120 canonical bytes match the original
archive. The first comparison exposed exactly one float mismatch: the fallback
blend factor is 1, not 0. After correcting the implementation, both the query
test and the existing 1,114,624-byte reader comparison passed. The 8-byte Windows
x86 preview class size is asserted. Fresh archive, query EXE/PDB timestamps and
hashes and exact test-output evidence are recorded in
`evidence/bitmap-sheet-queries-validation.json`.

The query candidate harness supplies only a null-material fixture lifecycle and
exposes private sheet storage in its test translation unit. These helpers are
not included in the SDK archive and do not constitute production constructors
or material-loading implementations. Production CSheetExtended lifecycle,
material loading/classification and DrawSheet remain outstanding, alongside
native material interface migration. These query results do not establish
current retail rendering compatibility. No game DLLs were changed/deployed.


### Native texture declaration gate (2026-11-08)

Added native/legacy ITexture and ITextureRegenerator compiler probes and the
repeatable `tools/tests/verify_texture_interface_layout.py` gate. Fresh MSVC
Windows x86 object/PDB files validate **32 ITexture methods and 4 regenerator
methods** against both supplied development client and server PDBs. Return
types, parameter types, offsets, constness, varargs and pure/default status are
compared, with only redundant class qualification normalized in method names.
The legacy declarations have 29 and 2 methods respectively. Evidence:
`evidence/texture-native-interface-validation.json`.

The native declaration adds the Download flags argument, IsDefaultPool, two
subtarget operations, and two scratch-texture regenerator operations. The old
Download adapter currently supplies the extra flags argument itself. These
signatures cannot be switched while old compiled callers still use the prior
contract. No production declarations or adapters were removed in this step.

Read-only RTTI comparison of development and current retail materialsystem.dll
finds CTexture tables of 57 versus 58 slots. All of the first 32 public slots
have matching normalized instruction fingerprints except Download (slot 13);
both inspected Download paths end in `ret 8`, consistent with two x86 arguments.
The four-entry ITextureRegenerator table fingerprints match. Recorded module
hashes, public fingerprints and Download disassembly are in
`evidence/texture-retail-public-prefix.json`; full table comparison is in
`evidence/texture-retail-vtable-comparison.json`. Fingerprints mask addresses and
immediates and are supporting evidence, not a proof of identical semantics.
No internal CTexture layout compatibility is claimed.

Before production adoption, migrate callers in remaining legacy archives,
replace the header, regenerate/remove affected adapters and their Download
special case together, then test engine-owned texture pointers and both
regenerator callback directions in the isolated mod. Other platforms remain
unvalidated. No game DLLs were rebuilt/deployed for this declaration gate.


### Legacy caller boundary audit (2026-11-08)

Added repeatable `tools/audit_texture_library_boundary.py` to inspect named COFF
references in the four remaining legacy archives and hash-check unchanged inputs.
`evidence/texture-legacy-library-boundary.json` records 10 matching particle
references and 3 bitmap references. The particle archive directly calls the
CSheet buffer constructor/destructor, CMaterialReference lifecycle/Init/Shutdown,
and material-context beam drawing. Bitmap references material-reference helpers.
No matching named references were found in mathlib/dmxloader; indirect virtual
calls are not represented by named externals, so this does **not** clear either
archive of all interface use.

This is a concrete caller-side reason not to substitute the 512-sample CSheet
or native texture/material declarations into the remaining old particle binary.
Particle sample consumers, sheet ownership, material references and indirect
virtual callers must migrate together before removing their adapters. Reference
source directories were checked read-only; no bitmap/particle replacement
archives were present in the supplied `lib/public` location. No source snapshot,
original installation or game DLL was modified by this audit.


### Floating-point bitmap storage (2026-11-08)

Restored the byte-identical supplied `public/bitmap/floatbitmap.h` and added
`bitmap/floatbitmap_storage.cpp` to `portal2_bitmap`. The source implements
sized/copy constructors, Shutdown, Clear, SetChannel and LoadFromFloatBitmap,
using source CSOAContainer and the supplied inline pixel/attribute accessors.
The bitmap target now declares its tier1 dependency rather than relying on
consumers to add it manually.

The 128-fixture comparison passes all 458,752 recorded bytes across all 16
channel masks, widths 1..8, heights 1..3 and depths 1..2, including copied pixel
values, clearing, channel fills, attribute enumeration and shutdown. Wrapped
and clamped pixel lookups are independently checked. A further 16 source-only
cases verify constant-channel expansion into fully allocated copies. The old
bulk-copy path can read a full destination image from a four-float source
constant allocation; the source safely fills the destination with that value.
This is documented as a correction, not a bitwise legacy match for undefined
memory reads.

Both FloatBitMap_t and CSOAContainer sizes (804 bytes), all fields and all bases
in the new candidate PDB match the supplied Portal 2 development client PDB.
`evidence/bitmap-float-storage-validation.json` binds exact supplied-header
content, source hashes, fresh archive and candidate/reference EXE/PDB files,
canonical outputs and passing CTest evidence. After moving tier1 to the bitmap
target's dependency list, the consumer rebuilt and the comparison passed again.

The restored header exposes additional APIs still awaiting source implementation:
file/buffer conversion, filtering, transforms, resize/crop, shading and other
image operations. Invalid dimensions/allocation failure, concurrency and other
platforms remain unvalidated. This storage addition does not complete bitmap
migration or change the existing game DLLs; no deployment occurred.


### Floating-point bitmap interpolation (2026-11-08)

Added both FloatBitMap_t::InterpolatedPixel overloads in
`bitmap/floatbitmap_sampling.cpp` to the source bitmap target. They implement
bilinear sampling of slice zero and trilinear volume sampling, with neighboring
indices clamped at the last pixel. Portable float lerps replace the archive's
mixed SSE/x87 intermediate calculations; this is a numerical compatibility
implementation, not a claim of identical machine instructions.

The differential test covers 64 fixtures, all 16 channel masks, widths 1..8,
heights 1..5, depths 1..3 and 128 sample points per fixture. All 65,536 compared
values passed the tolerance fixed before testing (1e-5 absolute plus 1e-6 scaled).
Only one value differed numerically, by 9.5367431640625e-7. Both executables also
check each sample against an independent double-precision weighted-corner
equation within 1e-5 absolute error for fixture pixel values in [-32,32].
Source-only tests verify zero results for empty images, invalid channels,
out-of-range coordinates, NaN and infinity coordinates, avoiding legacy
unchecked memory accesses.

`evidence/bitmap-float-sampling-validation.json` records source hashes, fresh
archive and both EXE/PDB pairs, output hashes, measured error and CTest evidence.
Broader dynamic ranges, special pixel values, other platforms and in-game uses
remain unvalidated. Filtering and the rest of the floating-point bitmap API
remain incomplete. No game DLLs were rebuilt or deployed for this addition.


### Floating-point bitmap resize investigation (2026-11-08)

Added a source ReSize implementation that samples slice zero into an RGBA
temporary and transfers pixels into separately owned destination storage.
The 32-fixture source test passes an independent double-precision four-corner
interpolation check, dimensions/channel-mask checks, allocation reuse checks
and invalid-size no-op checks. Fresh test EXE/PDB timestamps and hashes are
recorded in `evidence/bitmap-float-resize-investigation.json`.

The differential CTest remains failing: the legacy archive returns 0.25 instead
of 0.125 for fixture 6, pixel (0,0), green channel, resizing 7x2 to 7x1 with
channel mask 6. The same discrepancy persists after replacing the expected-value
calculation with the independent equation. Disassembly contains shallow copies
of owning objects and subsequent destruction, but storage lifetime has not yet
been proven to cause this discrepancy. Do not treat this as a passed legacy
comparison or a verified production replacement. Next resolve the reference
behavior against Portal 2 development symbols/implementation and isolate the
ownership issue. No game DLLs were rebuilt or deployed; the legacy dependency
count is unchanged.


### Resize ownership defect resolved (2026-11-08)

The focused ownership probe confirms the legacy ReSize lifetime defect: after
resizing a 7x2 image to 7x1, the very next unrelated 7x1 image receives the same
pixel address. Clearing that unrelated image changes the resized image's first
pixel from 0.25 to -100. The source implementation passes the identical probe.
The earlier pixel discrepancy is therefore not a reliable reference-output
gate: the archive returns storage already available for reuse.

`validate_float_resize.py` now validates all 32 source resize fixtures against
an independent double-precision weighted-corner equation and separately checks
source ownership and the observed legacy ownership defect. The generic bitmap
test helper accepts an explicit validator for this non-parity case; it is labeled
independent, not reference parity. The original failed comparison evidence is
retained. This corrects invalid ownership rather than reproducing freed-memory
contents. The resize, interpolation and storage tests all pass together.

`evidence/bitmap-float-resize-validation.json` records current source/archive
hashes, freshly rebuilt test EXE/PDB timestamps, output, the exact ownership
probe results and CTest evidence. Development symbol lookup found no ReSize in
the three inspected modules (client, materialsystem, studiorender); no claim of
native runtime coverage follows from this test. No game DLLs were rebuilt or
deployed. Bitmap remains incomplete and the legacy dependency count remains four.


### Floating-point bitmap color statistics (2026-11-08)

Added source AverageColor and BrightestColor implementations. Both operate on
slice zero, matching the original library even when the bitmap has more slices.
AverageColor accumulates RGB and scales by the pixel-count reciprocal;
BrightestColor selects the largest RGB vector magnitude. An empty source bitmap
returns zero instead of dividing by zero in AverageColor.

The 256-fixture comparison passes all 4,096 output bytes exactly against the
legacy archive. Both executables also validate results against independent
double-precision sums/magnitudes within 1e-5. Fixtures cover all 16 attribute
masks, dimensions up to 13x9x3, negative/HDR finite RGB, constant channels, and
large values in later slices to detect incorrect volume aggregation. Every
pixel is checked unchanged after the queries. Source-only empty queries pass.

`evidence/bitmap-float-statistics-validation.json` records source hashes, fresh
archive and EXE/PDB timestamps, reference-function disassembly, exact output
hashes and passing CTest evidence. NaN/infinite/extreme RGB, huge dimensions,
other platforms and runtime uses remain unvalidated. No game DLLs were rebuilt
or deployed. Bitmap is still incomplete; four legacy libraries remain.


### Floating-point bitmap buffer conversion (2026-11-08)

Added source LoadFromBuffer and WriteToBuffer dispatch for the nine formats
supported by the old archive: RGBA8888, ABGR8888, BGRA8888, RGB888, BGR888,
BGRX8888, UV88, UVWQ8888 and UVLX8888. Conversion uses the unmodified supplied
Portal 2 header templates. Local gamma tables avoid the original shared mutable
cache. Size/overflow checks precede buffer access; import restores channels
configured as constants.

All 432 fixtures pass: nine formats, all 16 channel masks, three gamma values
(1, 2.2, 0.5), with 3x2x2 images. Imported pixels and non-alpha encoded bytes
match exactly. The archive's RGBA-family writer incorrectly uses blue to produce
alpha; the supplied Portal 2 template uses the actual alpha channel. The test
checks both channel formulas explicitly, accounting for 1,721 differing alpha
bytes out of 103,680 bytes. No differing values are silently excluded. Constant
channels, output-tail canaries and undersized-buffer no-op checks also pass.

`evidence/bitmap-float-buffer-validation.json` binds current source/header hashes,
fresh archive and EXE/PDB timestamps, exact test output and the original function
disassembly demonstrating the alpha defect. Floating-point/other formats are
not accepted by this dispatch; extreme gamma, nonfinite pixel encoding, large
images, other platforms and runtime uses remain unvalidated. No game DLLs were
rebuilt or deployed; the legacy dependency count remains four.


### Current game link inputs and refreshed bitmap trial (2026-11-08)

Corrected the stale link-trial utility assumption that the recorded client
command still names bitmap.lib. The integration configuration already selects
portal2_bitmap, portal2_mathlib and portal2_dmx and excludes their legacy default
libraries. The utility now recognizes that source configuration, rejects any
unrecognized explicit legacy bitmap archive, and replays the command into the
separate bitmap-link-trial directory. The link succeeds with the current source
bitmap archive. Fresh client DLL/PDB/map timestamps and hashes are recorded in
`evidence/bitmap-game-link-trial.json`. No deployment or runtime test occurred.
The link retains existing KeyValuesSystem import/local-definition warnings;
this success does not clear those interface issues.

Added repeatable `tools/audit_game_library_inputs.py`. It records hashes and
paths of explicit project libraries in both authoritative client/server link
commands, including default-library exclusions. Both currently list particles.lib
as the only explicit legacy implementation archive; steam_api.lib remains the
external Steam import library. Results are in `evidence/game-library-inputs.json`.
This distinguishes current game link selection from full SDK API completion:
bitmap, mathlib and dmxloader still have unfinished API/verification work. Prior
statements that four legacy dependencies remain should be read as four unfinished
library migrations, not four legacy archive inputs in this integration build.
The audit does not resolve implicit directives or prove every archive's source
provenance. Library-wide completeness and adapter removal are still outstanding.


### Native particle declaration boundary (2026-11-08)

Added isolated modern-MSVC particle header probes and a repeatable PDB verifier.
The native probe includes the supplied imesh.h before particles.h because the
new particle batch cache needs ICachedPerFrameMeshData, absent from the current
production mesh header. No reference snapshot or production header was changed.

Seven types match Windows x86 sizes, bases, instance fields and virtual calling
signatures/slots in both client and server development PDBs: IParticleSystemQuery
(4 bytes), CParticleSnapshot (1032), CParticleCollection (912), CParticleSystemMgr
(348), IAppSystem (4), ICachedPerFrameMeshData (4), CCachedParticleBatches (40).
The query interface has 29 own virtual methods versus 26 in the legacy header;
inherited IAppSystem methods are checked separately. Attribute meanings and
callback signatures also differ; equal object size is not sufficient to swap
these headers around the old particle archive.

The supplied IAppSystem header marks GetDependencies, GetTier and Reconnect pure
virtual, while both development PDBs mark them non-pure. Calling signatures and
slots match, but exact source declaration parity is NOT claimed for this base.
The verifier records the distinction explicitly instead of hiding it. Other
method/signature/layout differences still fail validation.

`evidence/particle-native-interface-validation.json` records both development
PDB hashes, fresh native/legacy probe OBJ/PDB hashes, source headers, attribute
declarations and legacy differences. `tools/tests/verify_particle_interface_layout.py`
repeats this gate. This is preparation for source particle implementation, not
a replacement particle library: particles.lib, existing game callbacks, old
sheet/mesh consumers and adapters remain. Retail runtime behavior and additional
platforms are unvalidated. No game DLLs were rebuilt or deployed in this step.


### Source particle snapshot storage (2026-11-08)

Added isolated portal2_particles_snapshot with Purge, vector/varargs Init and
InitExternal, and attribute mapping/type validation. Native particle, mesh and
mesh-reader headers are copied byte-for-byte into a target-specific include
root; no global header switch occurred. The implementation uses the supplied
immutable attribute schema without requiring a live particle manager instance.
All 24 schema types match the development InitAttributeTable instructions,
including SCRATCH_FLOAT and PITCH's declared vector storage. Native Purge and
validation behavior were inspected; the legacy snapshot object supplies further
initialization/mapping characterization.

The source test passes all 24 schema cases, widths 1..9 with 2x3 row/slice data,
integer/scalar/vector mapping, remapping, duplicate idempotence and conflicts,
invalid index/dimension cases, empty maps, and borrowed storage lifecycle.
Wrong-type/unallocated fields are rejected; Purge never frees borrowed storage.
Invalid dimensions/empty maps leave an existing snapshot intact. Invalid mapping
conflicts purge it. Null containers and self-borrowing are rejected safely.
The final test PDB's snapshot size, fields and bases match both development PDBs.

`evidence/particle-snapshot-storage-validation.json` records fresh source archive
and test EXE/PDB timestamps/hashes, test result, native disassembly/schema and
remaining limits. Snapshot file serialization, particle simulation, operators,
rendering and other library services are still missing. Huge allocations/failure
paths and other platforms are unvalidated. This component is not linked into
game DLLs; particles.lib and all existing game behavior remain in place.

### Particle snapshot file serialization and float precision

Implemented native-declaration CParticleSnapshot file save/load using source DMX and version-1 SOA containers. Owned and borrowed inputs load into independent owned storage; malformed mappings reject and purge. The fixed-decimal tier1 writer erased integer IDs encoded as tiny float bits. It now retains existing formatting when lossless and uses nine significant digits otherwise. Existing bitwise DMX comparison gates remain unchanged.

All 24 DMX/snapshot tests pass, including 65285 finite raw-float bit-pattern roundtrips. Artifact timestamps and hashes, scope and source provenance are recorded in evidence/particle-snapshot-file-validation.json. Native runtime file interoperability and NaN-payload text preservation remain unverified; this is an isolated component, not removal of the game particles.lib dependency or a new deployed game build.

### Native particle snapshot DMX descriptor

Added the missing DmxElementUnpackInit<CParticleSnapshot> specialization and s_pParticleSnapshotUnpack descriptor using the native fixed-array macros. Snapshot file output uses the shared schema instead of separately constructing its mapping arrays. Three relevant tests pass, including generic structure unpack/repack, file roundtrips and storage tests; fresh archive/test hashes are in evidence/particle-snapshot-descriptor-validation.json.

Current archive symbol and client/server map audits are in evidence/particle-source-symbol-coverage.json and evidence/particle-game-link-coverage.json. They identify remaining legacy contributions from particles.obj, particle operators/initializers/renderers and related components. These include internal/template names and must not be treated as an API count or completion percentage. No game DLL was replaced in this step.

### Native sheet material lifecycle

Added CSheetExtended construction/destruction, buffer and material resource loading, and dual-sequence/separate-alpha-color classification. Uses native material, material-variable and texture declarations in the isolated sheet target. Removed test-only lifecycle definitions from the query test. Three sheet tests pass, including typed-interface resource/ownership tests and unchanged oracle comparisons. Clean source-library PDB declarations match both development PDBs for IMaterial, IMaterialVar, ITexture and CSheetExtended. Evidence: evidence/bitmap-sheet-material-validation.json and evidence/bitmap-sheet-material-interface-validation.json.

An initial incremental object retained the legacy material-variable layout after the include overlay changed. All isolated sheet objects and compiler PDB were rebuilt before validation. DrawSheet, live rendering validation and native particle-consumer integration remain unfinished. No game DLL deployment occurred.

### Native sheet drawing

Implemented CSheetExtended::DrawSheet regular textured quads and sprite-card shader input packing, including dual-sequence secondary animation at one tenth of primary age and the override flag. All CSheetExtended function names found in the legacy archive now exist in the isolated source candidate; this is symbol coverage, not a complete rendering migration.

Four sheet tests pass. The new captured-mesh test covers 16 combinations, geometry, white color, generated triangle indices, eight shader input channels and invalid sequence rejection. Nine mesh/builder/descriptor types match both development PDBs in sizes, bases, instance fields and virtual declarations. Fresh artifact hashes and limits are in evidence/bitmap-sheet-draw-validation.json. Development client lookup did not find the sheet drawing bodies, so behavior evidence remains legacy disassembly plus native declarations and independent output expectations. Live GPU/material validation and native particle-consumer integration are still required. No game DLL was built or deployed.

### Native particle attribute copying

Added portal2_particles_core and source CParticleAttributeAddressTable::CopyParticleAttributes. Scalar stride 4 and vector stride 12 use native four-particle block layout; constant and unsupported strides remain untouched. Uses bitwise copies to preserve integer attributes instead of interpreting their bits through x87. Negative indices/null storage are guarded.

All three particle component tests pass. The new test compares 2048 copy cases across all 24 fields with independently packed expectations and an isolated copy of the native development function. The oracle is test-only, extracted from a hash-verified local development module after checking its instructions are self-contained; no oracle code ships in the source library. Raw integer/NaN bit preservation is tested separately from finite-value native parity. The table size and fields match both development PDBs. Evidence: evidence/particle-attribute-copy-validation.json. The wider collection/manager/simulation/rendering migration and game integration remain incomplete; no DLL deployment occurred.

### Native particle operator dispatch and allocation

Implemented CParticleOperatorInstance::InitNewParticles plus normal/file-line aligned new/delete overloads in portal2_particles_core. Preserves native scalar dispatch for counts below 16, scalar alignment head, four-particle block dispatch and remaining scalar tail. Allocation uses the engine allocator helpers with 16-byte alignment. Invalid negative/overflow ranges are guarded.

Four particle tests pass. Operator test compares 4352 callback sequences against the hash-verified local development function, verifies exact particle coverage and pointer/mask forwarding, and exercises 512 aligned allocation/release lifecycles. Base class size 88, fields, bases and virtual methods match both development PDBs. Fresh artifacts and scope are recorded in evidence/particle-operator-validation.json. Native oracle instructions are test-only; no binary implementation is shipped. Other operator helpers, built-ins and full simulation remain incomplete. No game DLL was built or deployed.

### Operator constant-strength fast-path eligibility

Implemented CParticleOperatorInstance::CheckForFastPath. The source reproduces the reference checks for fade start/end-out, time offsets, time/strength scales and end-cap state. End-fade-in, oscillation period and seeds do not independently disable the reference shortcut; tests preserve that behavior explicitly.

1101 settings produce byte-identical results to the legacy archive, including exceptional floats and end-cap combinations. Native initialization-dispatch regression also passes. Fresh core and test EXE/PDB hashes are recorded in evidence/particle-operator-fastpath-validation.json. The development PDB did not expose this function body, so this is legacy behavior parity on an already verified native class layout, not a native runtime parity claim. No game DLL was built or deployed; the wider simulation migration remains incomplete.

### Native particle collection lifecycle

Implemented CParticleCollection constructor/destructor and normal/debug aligned allocation in the isolated portal2_particles_core target. Initialization is per-member (no memset over C++ reference/list objects). Defaults and cleanup were recovered from the development client implementation; the definition counter at +0xa4 is m_nFallbackCurrentCount. Native sheet declarations are included for correct reference destruction.

Validation: six focused particle tests pass, including 256 constructor-default checks and 2304 recursive collection lifecycles with allocated control-point/hitbox/operator/collision caches. Compiler PDB sizes, fields and bases match both development PDBs for CParticleCollection, CParticleSystemDefinition, CSheet, CParticleCPInfo and CCachedParticleBatches. Fresh library/compiler-PDB and test EXE/PDB timestamps and hashes are recorded in evidence/particle-collection-validation.json.

This does not complete particles.lib replacement. Populated definition-list unlinking, cached mesh callbacks, private storage cleanup/leak accounting, simulation, and game integration remain to be validated. No game DLLs rebuilt or deployed in this step.

### Particle attribute history

Implemented CParticleCollection::CopyParticleAttributesToPreviousAttributes from the native development function at RVA 0x593020. Copies destination-stride times padded group count for each of 24 attributes, skipping zero history strides. Preserves raw integer and floating-point bits. The isolated test checks 408 combinations of group counts and mixed scalar/vector/constant attributes, source preservation and destination guards; collection lifecycle regression also passes. Fresh library, compiler PDB, test EXE/PDB timestamps and hashes are recorded in evidence/particle-history-validation.json. This test uses the disassembled native contract and independent expected ranges, not execution of the native function. Game integration remains pending.

### Native particle batch cache ownership

Implemented GetCachedParticleBatches following the development function at RVA 0x591f70: lazy construction and stable reuse. Extended collection lifecycle tests validate native cache defaults, retained state, all eight occupied batch slots and recursive destruction with both cached and uncached children. All 2560 expected mesh Free callbacks occur across 2304 collection lifecycles. Collection and history tests pass; fresh artifacts and hashes are recorded in evidence/particle-cache-validation.json. GPU rendering remains untested.

Additional native evidence in particle-collection-bookkeeping-development-disassembly.json shows GetCurrentParticleDefCount traverses fallback definitions and performs lazy manager lookup. This requires definition-manager support; a simple count getter would be incomplete. LinkIntoDefList was not found as a separate development symbol. Neither function was replaced with a stub. Legacy game particle linkage remains pending.

### Native particle control-point time queries

Implemented UpdatePrevControlPoints, GetHighestControlPoint, GetControlPointAtPrevTime, GetControlPointAtTime and GetControlPointOrientationAtTime from development disassembly. Position interpolation uses m_flDt (not m_flPreviousDt), clamps only the lower time bound, and returns current position for zero dt. Orientation uses current vectors without time interpolation. History update records previous dt and sets the initialized flag without recursively updating children. Existing supplied inline setters retain recursive propagation.

Three focused tests pass, including 18720 interpolation/orientation cases across 64 control-point hierarchy fixtures plus an empty-history case. Collection/cache and history regression tests pass. Fresh library/test artifact timestamps and hashes are in evidence/particle-control-points-validation.json. This is source behavior testing against the disassembled contract, not execution of the native function; exceptional floating-point inputs and full storage initialization/simulation remain unvalidated. No game DLL deployment.

### Native particle attribute storage

Implemented InitStorage from development disassembly (RVA 0x591fd0): cap at the platform particle limit, round up and add a four-particle group, allocate 16-byte-aligned constants/current/initial buffers, retain native vector padding, zero current/initial storage, and construct all 24 address/stride mappings including constant and initial-value aliases. Uses the native vec3 mask rather than snapshot datatype declarations. Constant values are initialized later by full Init, not by InitStorage.

Implemented definition UnlinkAllCollections (RVA 0x594cf0) for definition destruction; the reference-list destructor then invalidates surviving collection references. Tests cover 128 storage configurations, limits/padding, all initialized/updated/read combinations, memory alignment, zeroed bytes and exact table layout, plus populated definition destruction. Four focused tests pass, including control-point, history and cache lifecycle regressions. Fresh artifacts and hashes are in evidence/particle-storage-validation.json. Allocation-failure behavior, leak instrumentation, full collection initialization/simulation, native executable comparison and game integration remain pending. No game DLLs deployed.

### Particle initial-attribute preservation

Implemented CopyInitialAttributeValues from the native development routine at RVA 0x592b50. Uses the read-initial mask, independent current/initial strides and four-lane vector packing; copies only the requested particle range. Raw copies preserve integer ID representations, intentionally avoiding native x87 NaN quieting for NaN-shaped integer values. This is not a blanket exceptional-float bitwise parity claim.

Extended all 128 storage fixtures with zero-length and partial ranges at every lane offset, exact copied/untouched slot checks, scalar/vector fields, raw integer IDs and padding guards. Four focused particle tests pass. Fresh library and test EXE/PDB timestamps/hashes are in evidence/particle-initial-values-validation.json. Full operator initialization, simulation, native execution comparison and game integration remain pending; no game DLL deployment.

### Native default particle attribute initialization

Implemented InitParticleAttributes from development function RVA 0x5926e0. The function fills selected scalar/vector attributes from constants, assigns creation time from current collection time, and generates raw integer particle IDs using seed plus unique counter masked to 4095. It does not schedule initializer operators. Tests cover 1200 combinations of masks, first-lane positions, counts and seeds including ID wraparound, untouched fields and zero-count behavior. Existing 128 storage/2464 initial-copy checks and control-point/history/cache tests remain passing. Four focused CTest targets pass. Fresh artifact timestamps and hashes are in evidence/particle-defaults-validation.json. Full initialization/operator scheduling/simulation and game integration remain unfinished; no game DLL deployment.

### Native particle initializer scheduling

Implemented InitializeNewParticles following development RVA 0x594dc0: ordinary initializers claim remaining attributes in list order, override initializers run in a second pass, ShouldRun filters both passes, per-operator context offsets are honored, and unwritten defaults plus initial attribute copying run afterward. Scrubbable collections use per-particle scalar callbacks for operators that are not scrub-safe; this branch still needs direct test coverage. Native profiling calls are not integrated yet.

Twelve integrated scheduler fixtures pass, covering preinitialized masks, overlap suppression, override ordering, parent-kill filtering, context identity, zero/one/17-particle dispatch and resulting current/initial values. All five focused CTest targets pass. Fresh artifacts and hashes are in evidence/particle-initializers-validation.json. Additional native evidence shows EmitAndInit depends on complete CheckIfOperatorShouldRun (fade/random-strength/time behavior); these remain unfinished alongside full Init/simulation/game integration. No game DLL deployment.

### Source-built fixed particle random table

Recovered s_pRandomFloats as 4096 explicit hexadecimal float constants in particle_random_values.inc, compiled by particle_random.cpp. Development client/server tables match byte-for-byte (SHA256 355816ca0d97ac2d71ab5e710ad7b508a87c564a6f8772af460a6ea3ee5987c1); provenance is in evidence/particle-random-table-reference.json. There is no runtime binary lookup or legacy implementation dependency. The test independently revalidates both module hashes and table bytes and compares all compiled entries, then checks 40960 seeded float/int sample cases using native inline declarations. Fresh outputs and hashes are in evidence/particle-random-validation.json.

Manager Init disassembly seeds SIMD randomness separately with 12345678; it does not generate this fixed table. Operator timing evidence now records native constants 0.0001 and 1.0. CheckIfOperatorShouldRun, emission, full simulation and game integration remain pending. No game DLLs deployed.

### Native particle operator timing and strength

Implemented CheckIfOperatorShouldRun from development RVA 0x592370: ShouldRun and end-cap gates, fast path, seeded time offsets/scales with native 0.0001 minimum divisor, original-time oscillation via fmod, monotonic fade boundaries, and seeded strength scaling. Preserves the native second strength multiplication instead of substituting a conventional linear scale. Gate rejection leaves the output value unchanged.

6390 timing fixtures plus a minimum-scale guard pass; initializer and fixed-random-table tests also pass. Covers fade boundaries, seeded offsets, fixed scale ranges, end-cap modes, parent gate, oscillation and squared fade scaling. Fresh build timestamps/hashes are in evidence/particle-timing-validation.json. Native execution comparison, exact rounding for non-dyadic/exceptional floats, emission scheduling and full collection/game integration remain pending. No game DLL deployment.

### Native emitter execution and initializer connection

Implemented EmitAndInit from development RVA 0x595230. Applies the collection parent-kill opt-in, evaluates operator timing/strength, passes the per-emitter context, and initializes exactly the newly appended range using the returned attribute mask. Integrated tests cover existing particle preservation, multiple emitters, a rejected emitter, an emitter adding no particles, strength/context delivery, emitter-written values, initializer-produced values and initial-attribute copies. Twelve emitter fixtures plus twelve initializer fixtures and timing regressions pass. Fresh artifacts/hashes are recorded in evidence/particle-emission-validation.json.

Builtin emitter classes, full collection Init and simulation loop remain unfinished. Parent-kill opt-in true and scrubbable mode still require direct coverage; native execution comparison and game/platform integration remain pending. No game DLLs deployed.


### Native definition linking and collection completion

Implemented LinkIntoDefList using the linked-list insertion and fallback-count update in native full Init (RVA 0x598ef0). Storage tests now use the real insertion routine, exercise all six removal orders of three collections, verify surviving forward/backward links and reference-list cleanup, and destroy a definition before its collections. Initializer/emitter fixtures also use the production insertion method.

Implemented IsFinished from development RVA 0x595470: missing definitions finish immediately; first-frame, active-particle and dormant states prevent completion; emitters receive their own context offsets and may keep the effect alive; ordinary children must finish, while end-cap children matter only during end-cap playback. Preserves the native repeated completion queries for end-cap children. Forty-eight fixtures cover lifecycle gates, emitter ordering/context/short-circuit behavior and child/end-cap combinations.

Both focused CTest targets pass, including prior storage/attribute-copy/default/initializer/emission coverage. Library/compiler PDB and both test EXE/PDB timestamps are newer than the build start, with hashes in evidence/particle-completion-validation.json. Tests use the disassembled development contract, not execution of the native routine. Full Init, manager, built-in operators, simulation/rendering and game integration remain pending. No game DLLs rebuilt or deployed.


### Native renderer batching and ordering properties

Implemented ComputeIsBatchable and ComputeIsOrderImportant from development RVAs 0x595880 and 0x5958f0. Batching requires all renderers and all cached child properties to permit batching; ordering is required by any renderer or cached child property. Both preserve renderer short-circuit order and null-definition behavior.

The focused initializer test passes 170 renderer-property configurations with zero to three renderers, all property combinations, callback counts, and default child caches, plus existing completion/initializer/emission cases. Cached-true child states still need full initialization coverage. Fresh core library/compiler PDB and test EXE/PDB timestamps and hashes are in evidence/particle-render-properties-validation.json. This is disassembled-contract testing, not native execution comparison. No game DLL build or deployment.

Resolved remaining full-Init helper calls: RVA 0x5941e0 is ContainsOpaqueCollections and 0x594160 is LabelTextureUsage. ComputeIsTwoPass/ComputeIsTranslucent were not found as standalone symbols. Full collection initialization and runtime integration remain unfinished.


### Native framebuffer usage queries

Implemented SystemContainsParticlesWithBoolSet from development RVA 0x5922f0. Requires active particles and the requested boolean on the same collection, then searches descendants. Implemented UsesPowerOfTwoFrameBufferTexture and UsesFullFrameBufferTexture using the cached aggregate gate and optional current-frame recursive check. IsTranslucent and IsTwoPass return their native cached flags.

The focused initializer suite passes 4096 four-collection hierarchy configurations, including grandchildren, independent texture requirements and empty collections, alongside prior renderer/completion/emission coverage. Public queries are validated only with constructor-default aggregate flags; enabled aggregate/translucency/two-pass states require full initialization coverage. Fresh library/compiler PDB and test EXE/PDB timestamps/hashes are recorded in evidence/particle-texture-usage-validation.json. No native execution comparison or game deployment is claimed.

Captured native ContainsOpaqueCollections and LabelTextureUsage bodies for the next initialization step. The texture-label helper checks g_pMaterialSystem at module RVA 0xe52a50; it must not be confused with the separate materials global used by material-reference helpers. Material labeling and full initialization remain pending.


### Native material opacity and framebuffer labeling

Added particle_material.cpp with ContainsOpaqueCollections and LabelTextureUsage, following development RVAs 0x5941e0 and 0x594160. Opacity checks require a valid definition and precached material, then recursively search children; a missing definition stops opacity traversal. Texture labeling checks the native g_pMaterialSystem presence, queries each material with this-frame filtering disabled, and visits children even when the parent lacks a definition. Unbound collections retain their local texture labels.

The isolated particle include overlay now supplies native IMaterial, IMaterialVar and ITexture declarations. A clean rebuild removed stale legacy type records from compiler PDBs. Compiled IMaterial/ITexture sizes, method slots and signatures match both development client/server PDBs. The definition precache-bit test fixture matches offset 602, bit 0, definition size 608 in both PDBs; only the Windows x86 test uses the binary fixture, while production code accesses named members.

Eight particle CTest targets pass after clean rebuild, including 768 material fixtures covering precache/material gates, opaque-child traversal, query parameters, missing material-system behavior, unbound parents and balanced material references. Earlier lifecycle/storage/history/control-point/initializer/timing/random checks also pass. Both libraries/compiler PDBs and all eight test EXE/PDB pairs are newer than build start; hashes are in evidence/particle-material-validation.json. No native executable comparison, GPU runtime validation or game deployment is claimed. Full collection Init, manager, simulation/operators/rendering and SDK-wide integration remain pending.


### Native aggregate rendering properties

Implemented ComputeIsTranslucent, ComputeIsTwoPass, ComputeUsesPowerOfTwoFrameBufferTexture and ComputeUsesFullFrameBufferTexture using their inlined bodies in native full Init. A missing definition returns false. Translucency requires either a precached translucent material or a cached translucent child; two-pass additionally requires an opaque collection. Framebuffer aggregation queries local material requirements with this-frame filtering disabled, then checks cached child aggregate flags, independently of precache state.

8192 aggregate fixtures pass, each with four parent/child active-particle combinations. Tests cover enabled and disabled public framebuffer/translucency/two-pass queries, material/precache/service gates, mixed opaque/translucent trees and cached child batching/order flags. This fills the previous enabled-cache coverage gap using test-only x86 ABI fixtures; their bitfields match both development PDBs and the compiler PDB. It does not complete production initialization of those flags. The two focused CTest targets also retain earlier material and initializer regressions. Fresh core library/compiler PDB and test EXE/PDB timestamps/hashes are in evidence/particle-render-aggregate-validation.json. Full Init, manager, simulation, GPU rendering and game integration remain pending; no game DLL deployment.


### Full native collection initialization body

Implemented CParticleCollection::Init(definition, delay, seed) in particle_initialization.cpp from development RVA 0x598ef0. Connects definition linking/storage, manager sheet lookup, scrubbable/random seed setup, native scalar/vector constants, delayed time, aligned operator context, sleep deadline, child creation and mask propagation, end-cap delay, material/rendering flags, control-point allocation and six ordered operator context lists. Computes the parent-kill opt-in from emitter ShouldRun(true). Child seed increments use explicit unsigned wraparound. Control-point/hitbox state is initialized by fields rather than clearing constructed owners with memset.

Forty full-initialization fixtures pass with controlled manager dependencies: five control-point masks including bits 62/63, four seeds including zero/negative/INT_MAX, and child creation on/off with a failed middle child. Validate constant lanes, control-point bases/zero state, context order/offsets/alignment, seed progression, child delays/parent links/end-cap state, definition linkage and sleep/current time. Material and initializer suites also pass. Fresh core library/compiler PDB and three test EXE/PDB pairs are recorded in evidence/particle-full-init-validation.json.

Production Init retains real manager API calls. Test-only manager definitions are compiled only in particle_initialization_test; they are not SDK substitutes. Actual manager construction, sheet lookup and child factories remain to be migrated, along with the Init selection/fallback overloads, simulation and rendering. Sheet-present, empty-context and live-material full-Init cases need additional coverage; the zero-seed clock path runs without asserting its exact value. No native execution comparison, game DLL rebuild or deployment is claimed.


### Native particle selection and fallback chains

Implemented the Init(name) and Init(definition) selection overloads, GetCurrentParticleDefCount and lazy GetFallbackReplacementDefinition in particle_selection.cpp. Quality gates precede initialization. Counts include the fallback chain; selection subtracts each replaced definition's count and applies the native base/multiplier threshold plus simulation-duration adjustment in milliseconds. Cached fallback references use manager lookup and the existing reference lifecycle. Missing names warn and reject.

Deliberate invalid-data robustness difference: a missing fallback ends counting instead of dereferencing null; selection uses the named error definition when available and otherwise rejects safely. Null definition input rejects. This is not claimed as crash-for-crash parity with malformed native assets. Cyclic chains and exceptional floating-point inputs remain unvalidated.

The initialization test passes 83 selection fixtures plus the previous 40 full-Init fixtures. Coverage includes exact threshold transitions, multi-level selection, cached lookups, quality rejection, slow-frame adjustment, missing definitions/error recovery and empty operator-context initialization. Compiled manager/definition sizes and consumed field offsets match both development PDBs. Fresh library/compiler PDB and test EXE/PDB timestamps/hashes are recorded in evidence/particle-selection-validation.json. Manager services still use test-only controlled definitions; real dictionary/manager, simulation, rendering and game integration remain pending. No game DLL rebuild or deployment.


### Native particle manager timing and fallback state

Added particle_manager_state.cpp implementing simulation time/duration setters/getters, fallback parameter configuration/getters and CPU/GPU level setters/getters. Native setters store values without clamping or unit conversion; milliseconds conversion remains in fallback selection. Development disassembly directly confirms setters and GetLastSimulationTime; other simple getters use the verified fields also read inline by native selection.

Removed the fake test GetLastSimulationTime. Selection fixtures now configure manager parameters through source-built APIs rather than private-field writes, and full collection initialization reads real manager clock state. The initialization suite passes 128 manager-state fixtures plus 83 selection and 40 initialization fixtures. Fresh library/compiler PDB and test EXE/PDB timestamps/hashes are recorded in evidence/particle-manager-state-validation.json. Manager construction, dictionary lookup, sheets and child factories remain test-only controlled dependencies; production services, simulation/rendering and game integration remain pending. No game DLL deployment.


### Native particle name dictionary

Added the internal CParticleSystemDictionary with native name-map and ID-vector layout (96 bytes, fields at 0 and 76). Added manager FindParticleSystem(name), FindOrAddParticleSystemIndex, GetParticleSystemNameFromIndex and GetParticleSystemCount from development disassembly. New names reserve null definition slots; existing names retain definitions. Name-from-handle returns the definition display name, or native Unknown for absent/invalid entries. Negative handles additionally return Unknown safely.

The isolated particle overlay now uses the supplied native CUtlStringMap declaration, including its 32-element vector growth setting. Native manager Init confirms case-insensitive symbol-table construction and that growth setting. The test manager still constructs/destroys its dictionary as a controlled dependency, but its fake FindParticleSystem registry is removed. Selection now resolves real name-map entries; cached fallback references are tested by temporarily clearing dictionary entries while checking retained counts.

Three focused suites pass. Dictionary checks cover 160 entries across growth boundaries, mixed-case lookup, placeholders, preservation, display-name queries, invalid handles and purge. Existing 128 manager-state, 83 selection, 40 full-initialization and material/initializer tests pass. Compiled dictionary size/field offsets match both development PDBs. Fresh snapshot/core library/compiler PDBs and three test EXE/PDB pairs are recorded in evidence/particle-dictionary-validation.json. ID lookup, definition loading/ownership, production manager lifecycle, sheet/child services, simulation/rendering and game integration remain pending. No game DLL deployment.


### Native handle/ID lookup and child factories

Implemented manager FindParticleSystem(handle), FindParticleSystem(ID), and both corresponding CreateParticleCollection overloads in particle_dictionary.cpp. ID lookup follows the native ordered ID vector and full UniqueId equality. Factories reject invalid inputs and directly initialize the requested definition with delay/seed, bypassing the quality/fallback selection overload as native code does. Invalid handles/unknown IDs retain native warnings; negative handles and null ID-vector entries additionally reject/skip safely.

Removed both fake child factories from the initialization harness. The existing full-Init fixtures now create real named-handle and ID children, including an unresolved middle child, propagated control-point masks, delayed time, seed progression and end-cap state. Sixteen additional ID/handle factory fixtures verify full-width IDs, nonmatching IDs, definition identity, explicit seeds/delays, quality-gate bypass, reference/count cleanup and invalid inputs. The complete initialization suite passes, retaining 160 dictionary entries, 128 manager-state, 83 selection and 40 full-initialization fixtures. Fresh core library/compiler PDB and test EXE/PDB timestamps/hashes are in evidence/particle-child-factory-validation.json.

Manager constructor/destructor and sheet lookup remain controlled dependencies in tests. Named factory overload, production manager lifecycle, definition loading/ownership, simulation/rendering and game integration remain pending. No game DLL rebuild or deployment.


### Native particle sheet loading and caching

Implemented FindOrLoadSheet, ShouldLoadSheets, FlushAllSheets and definition sheet-symbol accessors in particle_sheets.cpp. Matches native load-disable and precache gates, cached misses, fast basetexture lookup, material/texture validation, texture-name sharing, explicit reload, parsed VTF sheet resources and cache-symbol propagation. Flush deletes current cached sheets (invalidating references) and clears cached flags in both dictionary lists. Oversized byte counts are rejected before signed conversion; null dictionary slots are skipped safely.

Removed the last fake loading service from the initialization harness. Production manager constructor/destructor are still test-controlled. The particle initialization and native bitmap material suites pass, including nine loader gate/resource modes, cached misses, shared texture reuse, reload, live references, flush invalidation, reload-after-flush and balanced material references. Existing real dictionary/factory/selection/initialization coverage remains passing. Fresh core library/compiler PDB and initialization EXE/PDB hashes are recorded in evidence/particle-sheets-validation.json; reused bitmap library/test outputs are recorded separately without claiming freshness.

Important unfinished ownership detail: native explicit reload replaces the cache pointer without deleting its previous sheet, preserving old collection references. The implementation currently follows that behavior. The test proves old references survive and explicitly deletes the retired sheet; production retirement cleanup remains unresolved and must be completed before SDK ownership is considered finished. Definition loading, manager lifecycle, simulation/rendering and game integration also remain pending. No game DLL rebuild or deployment.


### Native manager attribute table and operator registration

Implemented InitAttributeTable, GetParticleAttributeName, GetParticleAttributeDataType and AddParticleOperator in particle_manager_state.cpp. Development disassembly confirms all 24 names/types, invalid-name fallback, and append-only registration without deduplication. The supplied native constants agree with the binary, including vector types for SCRATCH_FLOAT and PITCH. Valid indices remain a precondition for data-type lookup. Captured manager destructor disassembly for the next lifecycle work; it flushes sheets before destroying its dictionary.

The initialization suite passes with three table initialization passes, all 24 names/types, invalid name indices, and seven independent lists of 160 factory tokens exercising growth, registration order, repeated pointers and null entries. Existing dictionary/factory/selection/sheet/full-initialization fixtures also pass. Fresh core library/compiler PDB and test EXE/PDB timestamps and hashes are in evidence/particle-registration-validation.json. Manager lifecycle remains test-controlled; effect loading, ownership, simulation/rendering and game integration are unfinished. No game DLL rebuild or deployment.


### Native manager and dictionary destruction

Implemented CParticleSystemMgr destructor and CParticleSystemDictionary destructor from development RVAs 0x59aa80 and 0x5971a0. Manager flushes current sheets before deleting its dictionary. The dictionary deletes only ID-vector definitions; name-map entries are non-owning aliases. Corrected the internal ownership comment. Captured the definition destructor at 0x5969f0, consistent with the supplied inline unlink/operator cleanup implementation. Removed the test-only manager destructor; only its constructor remains controlled.

The initialization suite passes with 0, 1, 16 and 160 owned definitions, duplicate name aliases, a non-owned name-only definition, null ID slots, null dictionary, surviving collections and sheet references. Destructor probes verify sheet invalidation precedes operator deletion; surviving collection references/list links clear and can be safely destroyed afterward. Fresh library/compiler PDB and test EXE/PDB hashes/timestamps are in evidence/particle-shutdown-validation.json. Startup, definition loading, retired-sheet ownership, simulation/rendering and game integration remain pending. No game DLL build or deployment.


### Production manager constructor and default query

Added particle_manager_lifecycle.cpp with the native default particle query and manager constructor. Extracted all 37 default-query vtable slots from development client; fallback behaviors preserve untouched outputs, including trace fields, optional random-hitbox outputs and ray hit IDs. Constructor installs the shared default service, initializes flags, clocks, native sheet-map growth and the attribute table. It also deterministically zeros fields left unspecified by the native constructor (visualization, shadow material, quality and fallback settings). This additional initialization is intentional, not a claim of identical uninitialized bytes.

Removed the last test-only constructor definition. Tests now use production construction/destruction and explicitly install/populate dictionaries until production Init and file loading are implemented. Linked the existing source-built interfaces library for default-query reconnect; test material globals now come from that library. Initialization suite passes including default query lifecycle, lighting, trace preservation, 18 point-count cases, optional hitbox outputs, ray-result preservation, and previous initialization/shutdown fixtures. Compiled IParticleSystemQuery slots/signatures and CBaseTrace/RayTracingResult sizes/fields match both client/server development PDBs. Fresh outputs are recorded in evidence/particle-startup-validation.json. No game DLL build or deployment; Init, asset loading, retired-sheet cleanup, simulation/rendering and game integration remain pending.


### Production manager Init and child schema

Implemented CParticleSystemMgr::Init from development RVA 0x5975e0: material interface-version guard, one-time query adoption, dictionary allocation, child-factory registration, DepthWrite material parameters, SIMD RNG seed 12345678 and precache policy. Child factory/schema follow native vtable and unpack initializer: delay float defaults to 0.0, end cap effect bool defaults to 0; this editor-only factory intentionally has null name/instance, generic ID and zero filter. Tests no longer allocate manager dictionaries manually.

ABI validation found the supplied IMaterialSystem header missing IsRenderThreadSafe at slot 15, shifting later calls. Added a maintained native header at src/public/native/materialsystem/imaterialsystem.h and selected it only in the native particle overlay; the supplied snapshot remains unchanged. All compiled IMaterialSystem method slots/signatures now match both development PDBs. Child-info and unpack-structure sizes/fields also match.

The initialization suite passes repeated Init/dictionary retention, query-adoption flags, precache policy, single child registration, 32 real DMX unpack cases and prior regressions. Fresh outputs are recorded in evidence/particle-manager-init-validation.json. Material-present version rejection and depth-material creation still require runtime coverage; no graphical validation or RNG-output equivalence is claimed. Definition-file loading, retired-sheet cleanup, simulation/rendering and game integration remain pending. No game DLL build or deployment.


### Material-present particle initialization coverage

Added a typed native IMaterialSystem test double that aborts unexpected calls and tests production Init through real virtual dispatch. Tests pass version failure before state mutation, compatible retry, DepthWrite material name/parameters and KeyValues ownership transfer, nonnull/null returned materials, repeated version checks, policy updates without duplicate creation and headless-first behavior. This is source execution with a test service, not GPU or retail runtime validation. Test EXE/PDB freshness and reused core artifacts are separately recorded in evidence/particle-material-init-validation.json.

Captured native ReadParticleDefinitions (0x59ad30), dictionary AddParticleSystem (0x59a560), definition Read (0x598130) and file-loading entry (0x59aeb0) in evidence/particle-definition-loading-development-disassembly.json to drive the remaining asset-loader implementation. No production loading implementation is claimed yet. No game DLL build or deployment.


### Dictionary replacement before effect loading

Implemented CParticleSystemDictionary::DestroyExistingElement from development RVA 0x597af0. Named lookup is the default for absent, false or wrong-type preventNameBasedLookup; replacement deletes the old definition but preserves the name symbol with a null value. ID-only replacement finds the full ID, fast-removes its vector slot and deletes the definition. Null inputs and null ID entries are defensively skipped.

Four DMX-input modes pass with live collection/reference invalidation, case-insensitive name matching, stable symbol slots, ID swap-removal, repeated removal and unknown names. Fresh artifacts are in evidence/particle-replacement-validation.json. The newly traced AddParticleSystem confirms named and ID-only definitions occupy separate paths. This corrects the earlier broad non-owning-name-map comment: named replacement owns/deletes its prior definition. Native dictionary destruction still only purges ID entries; final named-definition cleanup must be investigated before ownership is considered complete. Full definition parsing/insertion/file loading remains unimplemented. No game DLL build or deployment.


### Native effect-definition DMX schema

Added particle_definition_schema.cpp implementing GetParticleSystemDefinitionUnpackStructure through existing DMX unpack macros and named CParticleSystemDefinition members. All 39 native attributes, defaults and editor metadata were recovered from constant assignments in development DmxElementUnpackInit<CParticleSystemDefinition> at 0x591250. No fixed member offsets or binary reads are used by production code. The independent test fixture retains native offsets for Windows x86 validation.

Tests pass metadata comparison for every field, empty-input defaults and 16 complete typed DMX unpack/pack round trips. Compiled offsets/types for all 39 consumed members match both client/server development PDBs. Fresh core library/compiler PDB and initialization EXE/PDB hashes/timestamps are in evidence/particle-definition-schema-validation.json. Full definition Read, operator parsing, dictionary insertion and file loading remain pending; this schema alone does not load working effects. No game DLL build or deployment.


### Native operator parsing

Implemented ParseOperators from development RVA 0x597290 in particle_operator_parsing.cpp. Handles typed element arrays, all 53 native operator aliases, case-insensitive first-factory lookup, instance creation with DMX ID, optional unpack schema, InitParams, strength fast-path recomputation and native attribute/control-point mask accumulation. Initializer/emitter writes are initialization masks; renderer/operator/force/constraint writes are update masks. Reading particle ID forces its initial allocation/initialization. Alias normalization retains the native containing-element functionName mutation. Null entries, factories or returned instances are skipped defensively.

New operator parsing test passes 113 fixtures: 60 category/mode/ID-mask combinations and all 53 aliases, including parameter ordering, duplicate-factory precedence, unknown names, missing schemas, failed factories, invalid array types, 64-bit control-point masks and cleanup. Initialization regressions also pass. Six fresh library/test artifacts are recorded in evidence/particle-operator-parsing-validation.json. Built-in operators, full definition Read/child parsing/file loading, remaining ownership and game integration are unfinished. No game DLL build or deployment.


### Native operator context layout

Implemented SetupContextData from development RVA 0x596bc0. Walks operators, renderers, initializers, emitters, force generators and constraints in native order; appends each current offset and rounds the accumulated context allocation to 16 bytes. As native code does, it resets total size but appends offset entries, so callers must use it on newly parsed definitions with empty offset lists. No class layout changes.

896 layout cases pass across all populated-list combinations and 14 sizes around alignment boundaries, including zero-byte contexts and empty definitions. Forty existing full-Init fixtures now use real SetupContextData instead of manually supplying the 96-byte allocation and offsets; context initialization order, alignment and written payload checks remain passing. Operator parsing regressions also pass. Fresh/reused artifacts are distinguished in evidence/particle-context-layout-validation.json. Full definition Read/children/file loading, built-in operators and game integration remain pending; exceptional oversized context requests are unvalidated. No game DLL build or deployment.


### Native definition reading and child insertion

Implemented CParticleSystemDefinition::Read, ParseChildren and dictionary AddParticleSystem, composing native schema unpacking, six operator categories, recursive child definitions and context allocation. Preserves native initial/max count clamps, multiplier and 5000 cap; positive cull-radius control-point mask; child lookup mode, delay and end cap; named/ID replacement. GetName exposes the stored definition name. Child records are zero initialized and out-of-range cull indices are guarded. Cyclic child graphs and final named-definition ownership remain unresolved.

A missing GetName implementation initially prevented linking; after implementing it both test targets build and pass. Coverage includes 96 integrated definition/replacement cases, existing 113 operator parsing fixtures and initialization regressions. All six library/test artifacts are newer than the build start; hashes and test evidence are recorded in evidence/particle-definition-read-validation.json. File loading/precache, built-in operators, simulation/rendering, retired-sheet cleanup and game integration remain unfinished. No game DLL rebuild or deployment.


### Native definition precache lifecycle

Implemented Precache and Uncache from development RVAs 0x59a690/0x59a850, including state-first recursion guards, material lookup/error fallback, sheet loading, material modulation, fallback definitions, renderer-only callbacks and children resolved by name or ID. Material lookup uses the verified native IMaterialSystem declaration directly and attaches the returned material reference. Added cache-state and always-precache accessors.

Both particle suites pass. The 96 definition cases additionally cover repeated cache/uncache, renderer-only callback counts/state ordering and child back references through both lookup modes. Material-present execution and fallback recursion remain untested in this new lifecycle; this is not GPU/game validation. Evidence and fresh/reused artifact hashes/timestamps are in evidence/particle-precache-validation.json. File loading and manager-wide precache operations are still pending, alongside built-in operators, simulation/rendering, ownership gaps and game integration. No game DLL build or deployment.


### Native particle definition buffer loading

Implemented ReadParticleDefinitions from development RVA 0x59ad30 using source-built DMX deserialization. Handles single-definition roots or typed particleSystemDefinitions arrays, inserts definitions, records always-precache independently of allow-precache, invokes native precache when permitted, cleans parsed graphs and closes temporary DMX contexts on success/rejection. Caller must initialize the manager first, matching the native lifecycle.

Both test suites pass, including 80 text/binary buffer combinations covering cache policy, decommit flags, five root shapes and malformed input. Six output timestamps/hashes are recorded with fresh/reused classification in evidence/particle-buffer-validation.json. Filename/public buffer configuration entry points, material runtime validation, built-in operators, simulation/rendering, ownership gaps and game integration remain pending. No game DLL rebuild or deployment.


### Public particle configuration entry points

Implemented both ReadParticleConfigFile overloads from development RVAs 0x59ae90 and 0x59aeb0. Buffer overload forwards all arguments; filename overload strips the native ! forced-precache prefix, reads a binary buffer through the GAME filesystem path and passes the stripped name to the definition reader. Null filename/missing filesystem are defensively rejected. Reference source trees remain untouched.

Both suites pass. The 80 buffer cases now exercise the public overload; 16 filename combinations and failure cases verify dispatch through a typed in-memory filesystem service. Evidence, timestamps and hashes are in evidence/particle-config-validation.json. Mounted retail asset execution, material-present lifecycle, manager-wide cache operations, built-in operators, simulation/rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Manager-wide particle uncache

Implemented UncacheAllParticleSystems from development RVA 0x59aca0. Clears server/client precache lookup vectors while retaining storage, uncaches ID and named definitions, then flushes sheets. Confirmed the final native tail call resolves to FlushAllSheets at 0x597110. Null dictionary/definition slots are skipped defensively.

Both particle suites pass; the 96 definition fixtures now run manager-wide cleanup twice, check both lookup lists, parent/child sheet invalidation, cache flags and single renderer callbacks despite cyclic/shared traversal. Cleanup before Init also passes. Fresh/reused artifact classification and hashes are in evidence/particle-uncache-all-validation.json. Material runtime coverage, cache registration, built-in operators, simulation/rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Native precache index registration and lookup

Implemented PrecacheParticleSystem and FindPrecachedParticleSystem from development RVAs 0x59ab50/0x596420. Nonnegative indices select the server table; negative indices map to client slots using -1-index. Sparse growth fills invalid symbols. Missing names fall back to the existing error symbol; reserved null slots do not. Explicit registration invokes Precache independently of the file-loading allow-precache flag.

Both suites pass with ten signed indices through slot 127, sparse holes, boundaries, null/empty names, fallback absence/presence, reserved symbols, stable-index replacement and manager cleanup. Extremely large engine-provided registration indices/allocation failure are unvalidated. Fresh/reused artifacts and hashes are recorded in evidence/particle-precache-index-validation.json. Material runtime, built-in operators, simulation/rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Material-present definition precache validation

Added typed material-system/material services to execute production Precache/Uncache through real virtual dispatch. Four valid/error material and sheet-policy combinations each run three repeated cache/uncache cycles, checking FindMaterial arguments, debug/particleerror fallback, material modulation, cached sheet behavior and balanced references. Isolated the fixture manager after the initial run revealed its retained name symbol violated a later empty-dictionary test precondition.

Both suites now pass. New initialization EXE/PDB and reused library/operator-test artifacts are distinguished in evidence/particle-precache-material-validation.json. This validates service calls, not GPU or retail asset rendering. Fallback-definition recursion, built-in operators, simulation/rendering, ownership gaps and game integration remain unfinished. No production changes or game DLL rebuild/deployment in this step.


### First-frame particle simulation

Implemented SimulateFirstFrame from development RVA 0x595110. Sets previous-simulation sentinel 1e23, zero timestep/drawn frames, initializes previous control points when needed, runs eligible before-emitter operators with native context offsets and 17-sample random increments, updates history after each executed operator and initializes the capacity-clamped initial count. Native constants and consumed field offsets were checked against the development binary/PDB.

Both suites pass after a successful fresh rebuild; 80 new cases cover gating, context, random offsets, history and initial/padded counts. First-frame fixtures have zero attribute masks; existing initializer fixtures separately exercise attribute initialization. Fresh/reused hashes/timestamps are in evidence/particle-first-frame-validation.json. Full Simulate, ApplyKillList, built-in operators, rendering, ownership gaps and game integration remain unfinished. The supplied reference snapshot has particle headers but no particle operator implementation directory. No game DLL build or deployment.


### Native particle kill-list application

Implemented ApplyKillList from development RVA 0x595600: trim stale tail indices, notify child emission before mutation, preserve order when required or fill holes from surviving tail particles, copy current/initial/previous attribute tables and update active/padded counts. Preserves native sorted-unique-index and spare-sentinel-capacity preconditions.

Both suites pass with 512 exhaustive eight-particle removal subsets across ordered/unordered modes, scalar attribute correspondence, stale tails and repeated calls. Child emission timing is implemented but needs dedicated coverage; vector copying has separate existing attribute tests. Evidence and fresh/reused output hashes/timestamps are in evidence/particle-kill-validation.json. Full Simulate, built-in operators, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Parent death emission and kill-list accessor

Implemented CParticleOperatorInstance::GetParentKillList from development RVA 0x592600, including null-parent count reset. Added an integrated parent/two-child fixture that executes production ApplyKillList and EmitAndInit. The eligible emitter observes trimmed indices, original flags and untouched parent scalar attributes before compaction, adds a child particle and completes initialization; the opted-out child remains empty. Repeated empty application does not emit.

Both suites pass; the prior 512 compaction cases continue passing. Fresh/reused outputs and hashes are in evidence/particle-parent-kill-validation.json. Fixture emitter uses no written attributes; full Simulate, built-in operators, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Simulation kill-list pool and modern-header allocator consistency

Implemented AttachKillList/DetachKillList from development RVAs 0x5939e0/0x5939a0: sixteen lazy buffers of MAX_PARTICLES_IN_A_SYSTEM entries, exclusive borrowing, yield when saturated and pointer-based release. Uses standard C++ atomics rather than Windows interlocked calls. Buffers are freed at module shutdown after users have stopped. Attach/detach pairing and no double attachment remain caller preconditions; allocation failure recovery is untested.

The initial test timed out; debugger evidence found an earlier tier0 allocator crash during manager destruction. Modern standard headers include crtdbg.h, which caused the old memdbgon.h gate to skip allocation wrappers in release builds depending on include order. Removed that gate, preserving explicit STEAM/NO_MALLOC_OVERRIDE opt-outs. Rebuilt dependent source libraries. Both particle suites now pass, including 16 distinct buffers and 2048 leases across 32 threads. All eight rebuilt tier1 candidate/reference regression suites pass. Evidence and artifact hashes/timestamps are in evidence/particle-kill-pool-validation.json.

Legacy memoverride.cpp still emits recursive __p__crtDbgFlag/__p__crtBreakAlloc warnings during reference builds; these need separate modernization work. Full Simulate, built-in operators, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Particle bounds recomputation

Implemented RecomputeBounds/GetBounds from development RVAs 0x594240/0x593670 and the previously traced BloatBoundsUsingControlPoint. Computes positional/trail extents, native box expansion and center; preserves empty extrema, zero-timestep behavior and the native distinction between clamped four-particle normalization and scalar remainder normalization. Child merge includes active child bounds and propagates validity. Portable scalar arithmetic replaces native SSE reciprocal refinement; bit-exact floating-point equivalence and performance are not claimed.

Both suites pass with 320 cases spanning counts 0..9, enabled/disabled tails, zero/nonzero timestep, stationary/tiny/ordinary/large displacements and capped trail lengths, using 1e-4 numerical checks. Child merge and nonfinite/extreme-coordinate behavior require further tests. Evidence and artifact hashes/timestamps are in evidence/particle-bounds-validation.json. Full Simulate, built-in operators, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Main particle simulation loop

Implemented Simulate from development RVA 0x595b30, composing first-frame setup, delay/timestep guards, maximum/minimum time policies, interpolation storage, operator/emitter/renderer ordering, kill application, child simulation with borrowed kill storage, history/bounds updates and freeze threshold. Native VProf instrumentation is not implemented.

Both suites pass with six integrated scenarios covering delayed/zero/negative steps, exact event ordering, subdivision/input cap, interpolation copies and skipped work, initial simulation-time/frame limits, freeze and pool release. Fixture field names/defaults were corrected to the native DMX schema and manager state isolated. Full-loop child/kill interactions and bounds aggregation still need dedicated integrated tests; nonfinite inputs/allocation failures are unvalidated. Evidence and fresh output hashes/timestamps are in evidence/particle-simulate-validation.json. Built-in operators, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Integrated simulation child emission and bounds

Added a production Simulate fixture combining parent particle removal, death-triggered child emission, compaction, child operator dispatch with borrowed parent kill storage, clock advancement, released storage and child bounds merged into the parent. Initial failures exposed uninitialized timing fields in the fixture; loading the native DMX defaults corrected the setup without changing production behavior.

Both particle suites pass. Fresh initialization EXE/PDB and reused library/operator artifacts are distinguished with hashes and timestamps in evidence/particle-simulation-children-validation.json. Controlled operators validate simulation integration, not built-in operators or retail GPU behavior. Built-in operators, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Built-in lifespan and minimum-radius decay operators

Added source C_OP_Decay and C_OP_RadiusDecay with native factories, parameter schemas, read masks and life-duration editor filter. Development functions at RVAs 0x5fc3c0/0x5fc820 establish inclusive lifetime/age and radius tests, strength-independent removal, zero flags, sorted kills and visitation of padded four-particle groups. The radius default is 1. Portable scalar loops preserve those decisions; native SSE performance/bit-exact exceptional arithmetic is not claimed. A separate registration group contains these two operators; the complete built-in registration is still unfinished.

Both particle suites pass including 60 new parsed-definition cases covering lifetime boundaries, radius default/override, NaN/infinity, constant/variable attributes, padded tails and kill compaction. Compiled class sizes and radius field layout match development PDB evidence. All six library/test artifacts are freshly built, with timestamps/hashes in evidence/particle-decay-validation.json. Remaining built-ins, rendering, ownership gaps and game integration remain unfinished. No game DLL build or deployment.


### Built-in alpha and velocity decay operators

Added C_OP_AlphaDecay and C_OP_VelocityDecay to the source decay registration group. Development RVAs 0x5fc6b0 and 0x5fc520 verify product alpha <= clamped minimum + float epsilon, and length(current-previous) times approximate reciprocal dt <= minimum velocity. Preserves padded four-lane processing, zero kill flags, native read/editor masks and schemas (minimum alpha 0; minimum velocity 1). Uses existing SIMD abstractions to retain x86 arithmetic order and reciprocal estimate rather than changing threshold behavior through exact division.

Both suites pass, including 220 new parsed-definition cases for defaults/overrides, negative-alpha clamping, product alpha/tolerance, speed reciprocal boundary, zero/negative dt, NaN/infinity, padded/constant attributes and compaction. Compiled sizes/member offsets match development PDBs. All six library/test artifacts are fresh with hashes/timestamps in evidence/particle-alpha-velocity-validation.json. Tests do not execute native function bodies; non-Windows SIMD behavior is unvalidated. Remaining built-ins, rendering, ownership and game integration remain unfinished. No game DLL build or deployment.


### Built-in maintain-count lifespan decay

Added C_OP_DecayMaintainCount from development RVA 0x5fc940, with native four-byte pending-count context, schema defaults (count 100, delay 0, scale CP -1, field 0), CP/field clamping and maximum-count scaling cap. Preserves strict age > lifetime expiry, pending-count decrement, excess calculation and native absolute-deadline comparison before storing deadline minus creation time. Native conversion failure is expressed as INT_MIN rather than undefined float-to-int conversion. The registration group now includes five decay operators; other built-in groups remain incomplete.

Both particle suites pass with 96 new parsed-definition cases covering defaults, control-point/field clamps, scaling/cap, delay, nonzero creation times, existing deaths, repeated scheduling and exact expiry boundaries. Compiled class size/member layout matches development PDB evidence. Six fresh library/test outputs are hashed and timestamped in evidence/particle-count-decay-validation.json. Nonfinite scale and invalid integer-context cases remain untested; no native function execution parity or additional platform support is claimed. Rendering, remaining operators, ownership and game integration are unfinished. No game DLL build or deployment.


### Random lifetime, radius and alpha initializers

Added source C_INIT_RandomLifeTime, C_INIT_RandomRadius and C_INIT_RandomAlpha, native schemas/factory IDs, alpha integer-to-normalized conversion and scalar/block random attribute helpers. Development disassembly confirms scalar sequential collection samples with powf, versus leased SIMD streams and direct truncated exponent passed to the quarter-unit fixed-point helper for non-linear block initialization. Preserved the distinct paths, optional block sign inversion and strength-scaled ranges. Complete built-in registration is still pending.

Both suites pass with 648 parsed-initializer fixtures spanning defaults/overrides, strength, exponents 1/2/4.5, zero/small/block/mixed counts, alignment heads/tails, scalar query consumption and untouched output ranges. Initial test failure came from the existing fast-path predicate ignoring fade-in end time alone; setting both fade-in start/end correctly exercised strength scaling. Expected block values use existing random/power APIs, so this checks integration rather than independently proving those APIs. Compiled class sizes/member layouts match development PDBs. Six fresh outputs are hashed/timestamped in evidence/particle-random-initializer-validation.json. Optional inversion, nonfinite exponents and exceptional ranges remain untested. Remaining built-ins, rendering, ownership and game integration are unfinished. No game DLL build or deployment.


### Trail length, rotation and rotation-speed random initializers

Added C_INIT_RandomTrailLength and CGeneralRandomRotation with C_INIT_RandomRotation/C_INIT_RandomRotationSpeed, native schemas/factory IDs, double-precision degrees-to-radians conversion and direction flips. Native scalar rotation adds the constant angle without strength scaling, while its block path omits the constant and uses the strength-scaled helper; these distinct behaviors are preserved. The previously untested random-inversion helper path is now exercised by rotation block fixtures. Yaw is not yet registered: its schema omits the direction-flip flag and initialization requires further verification.

Both suites pass. Expanded initializer coverage from 648 to 1728 cases (1080 new), covering trail defaults/overrides, angular conversion, constant angles, strength, both directions, random consumption and mixed scalar/block boundaries. Compiled class sizes/member layouts and the introduced rotation attribute virtual slot (148) match development PDB evidence. Six fresh outputs are hashed/timestamped in evidence/particle-trail-rotation-validation.json. Expected random block values use existing math APIs rather than independently executing native code. Nonfinite/excessive exponents, other built-ins, rendering, ownership and game integration remain unfinished. No game DLL build or deployment.


### Random yaw-flip initializer

Added C_INIT_RandomYawFlip from development RVA 0x5bde30: native default Flip Percentage .5, strict probability comparison, one scalar sample per particle, and fmod(yaw, promoted float pi) + double pi with final float conversion. Both yaw read/write masks and InitMultipleOverride=true are preserved, so the operator runs after another initializer has supplied yaw. The separate C_INIT_RandomYaw is still not registered: its development factory and schema do not establish the inherited direction-flip member, and a deterministic default needs further compatibility evidence.

Both suites pass with 576 new cases covering defaults/overrides, exact probability equality/next float, random sample wrap, zero/mixed batches, signed angles, NaN/infinity and the already-initialized override pipeline. A missing explicit cmath include in the test was corrected before the successful build. Compiled size/member layout matches development PDBs; six fresh outputs are hashed/timestamped in evidence/particle-yaw-flip-validation.json. Native executable parity, remaining operators/rendering/ownership and game integration remain unfinished. No game DLL build or deployment.


### Primary and secondary sequence initializers

Added C_INIT_RandomSequence and C_INIT_RandomSecondSequence from development RVAs 0x5d0150/0x5d08c0. Primary supports inclusive random selection, linear cycling and shuffled cycles with the native 260-byte context (cursor plus 64 sequence entries). Initialization shuffles the configured range; later wraps reshuffle the existing permutation. Shuffle takes precedence when both mode flags are set. Secondary uses independent random selection. Native schemas and generic factory IDs are preserved. Ordered modes retain the native valid-range precondition 0 <= min <= max < 64.

Both suites pass with 500 new cases covering all modes, default/singleton/nonzero/full ranges, sample wrap, exact query consumption, cycle uniqueness, a fixed three-cycle shuffle vector and split-versus-whole emission. Compiled sizes/member layouts match development PDBs; six fresh outputs are hashed/timestamped in evidence/particle-sequence-validation.json. The shuffle vector is reconstructed from disassembly and fixed random data, not native-function execution. Other built-ins, rendering, ownership and game integration remain unfinished. No game DLL build or deployment.


### Basic per-frame particle rotation

Implemented CSpinUpdateBase and C_OP_SpinUpdate (Rotation Basic, legacy alias rotation_movement) from development RVA 0x5fceb0. Updates angle by min(dt, current time - creation time) * strength * angular speed in native SIMD order, including padded groups and constant input strides. Preserves negative-age behavior, unordered MINPS operand selection and unwrapped angles. Native read/write masks, rotation editor filter and the two virtual attribute selectors are retained. Other spin operators remain pending.

Both particle suites pass with 640 new cases covering partial-frame ages, signed/zero time and strength, NaN, independent constant inputs, padded tails and repeated updates. Compiled 88-byte class sizes and introduced virtual slots 148/152 match development PDB evidence. Six library/test artifacts are freshly built with timestamps and hashes recorded in evidence/particle-spin-update-validation.json. Tests compare reconstructed semantics rather than executing native functions. Remaining built-ins, rendering, ownership, game integration and additional platform validation are unfinished. No game DLL build or deployment.


### Spin roll and yaw operators

Implemented CGeneralSpin, C_OP_Spin and C_OP_SpinYaw from development RVA 0x5fcc10 with native parameter names/defaults and degree conversion. Preserves the additional 2*pi rate factor, minimum-step signed comparison, lifetime-relative slowdown, zero-rate early exit, fmod when stop time is zero, one-turn angle correction and suppression of correction during interpolated rendering. Both operators join the partial source rotation registry.

Both particle suites pass with 1728 new parsed-definition cases spanning roll/yaw, zero/default/positive/negative rates, stop fractions, minimum rates, signed/zero timestep, interpolated/noninterpolated rendering, constant input strides and padded tails. Compiled 108-byte classes, member offsets and virtual slot 148 match development PDB evidence. Six freshly built library/test artifacts have timestamps/hashes in evidence/particle-general-spin-validation.json. Expected values are reconstructed from disassembly rather than native execution; nonfinite parameters and extreme magnitudes remain untested. Remaining built-ins, rendering, ownership and game integration remain unfinished. No game DLL build or deployment.

### Engine interfaces moved to Portal 2 declarations (2026-11-10)

`IVEngineServer` is native (no adapter): Portal 2 has no engine-held
achievement manager (`GetAchievementMgr()` is now a game-side accessor in
`achievementmgr`, registered by `CAchievementMgr::Init`), `HasPaintmap`,
`SpherePaintSurface`/`SphereTracePaintSurface`, `RemoveAllPaint`,
`PaintAllSurfaces`, `RemovePaint`, `SetNoClipEnabled`, the paintmap RLE calls,
`GetLatencyForChoreoSounds` and `GetClientCrossPlayPlatform` follow the Portal 2
order. The Alien Swarm colour-paint calls and the `NativeRemoveModelPaint`
server helper are gone. Server adapted types: 11 -> 10.

Header-only Portal 2 declarations (they stay adapted only because they pass
`IMaterial`/`ITexture`, which the legacy particles archive still uses):
`IVModelInfo`/`IVModelInfoClient` (preload flag on `GetAnimBlock`,
`HasAnimBlockBeenPreloaded`, dynamic models, `GetModelKeyValues`),
`IShadowMgr` (no `EndFlashlightRenderState`; scissor-bound and drop-shadow
calls), `IStudioRender` (`GatherRenderedFaceInfo`), `IBik` (movie precache),
`IVRenderView` and `IVModelRender`. The render interfaces take the render
context explicitly, as in Portal 2: every caller now passes its
`CMatRenderContextPtr pRenderContext`, fog lookups pass the portal's
`VisOverrideData_t`, and `GetWorldListIndicesInfo` replaces
`GetNumIndicesForWorldLists`. The hand-written adapter bodies that injected a
render context are removed. All of these match the Portal 2 PDB slot for slot
(`tools/vtable_align.py`). The `src/third_party/portal2-reference` files were
used only to compare against; our headers were edited, not replaced.

Staged (backup `build/stage-backup-render`); 90-second save-load smoke run
`build/logs/run-20261110-193948.txt` had no exception. Evidence:
`evidence/native-ivengineserver.json`.

### IVEngineClient and IBaseClientDLL Portal 2 declarations (2026-11-10)

`IVEngineClient` now has Portal 2's 205 slots: `CopyLocalFile`,
`Key_BindingForKey` by value, `GetDemoHeaderInfo`, `GetMostRecentSaveGame(
bEnsureExists )`, auto-save and save-dir queries, mix-group calls,
`Key_CodeForBinding`, the Portal 2 paintmap calls (`HasPaintmap`, sphere
paint, `PaintAllSurfaces`, `RemovePaint`) and the trailing save/memory/
opvar calls; `IsReplay` and `SetMouseWindowLock` are gone (callers use
`false`, as the adapter did). `HASPAINTMAP` uses `engine->HasPaintmap()` on
both sides and the `NativeRemoveModelPaint` helper is deleted.

`IBaseClientDLL` (implemented by `CHLClient`) now has Portal 2's 87 slots:
`Disconnect`, `ShouldDrawDropdownConsole`, the (empty) replay calls, screen
size, the five-argument `WriteSaveGameScreenshotOfSize`,
`GetSoundSpatialization`, `Hud_SaveStarted`, `ShutdownMovies` and the puzzle
maker queries (`PuzzleMakerRequestQuitGame` returns true, which the engine's
quit command requires). These used to be reverse-adapter bodies; they are now
ordinary `CHLClient` methods with the same behaviour.

Both match the Portal 2 PDB. They, like every remaining adapted type, stay
adapted only through `IMaterial`/`ITexture` (and `IFileSystem`), which the
legacy particles archive still calls: disassembly shows it uses IFileSystem
slot 27, which Portal 2's `FindFileAbsoluteList` shifts, so IFileSystem
cannot change until particles is built from source. Smoke run
`build/logs/run-20261110-200553.txt`: no exception. Backup
`build/stage-backup-engineclient`.


### Instantaneous particle emitter

Implemented C_OP_InstantaneousEmitter with the native emit_instantaneously factory, parameter schema, 24-byte context and 120-byte class. Development Emit at RVA 0x5a64f0 and lifecycle helpers establish randomized initial count/start time, one-time count resolution, snapshot column-count precedence over control-point scaling, per-frame quota consumption before capacity clipping, scheduled creation timestamps and stop/start/skip/restart rules. Scale queries use configured start time plus the previous restart offset; Restart resolves count before changing that offset and randomizes start time without rerandomizing count. Added the emitter to its own partial registration group.

Both particle suites pass with 162 parsed-emitter cases and a full simulation scenario using the source burst emitter, lifetime/radius initializers and lifespan decay. Checks cover defaults/range swapping, random time, scale/negative scale, snapshot/null snapshot precedence, capacity loss, frame quotas, strict skip boundary, restart and no repeated emission after expiry. Compiled class size/member offsets match development PDB evidence. Six outputs are fresh relative to the initial build, with timestamps/hashes and compiled layouts in evidence/particle-burst-validation.json. Native-function parity, moving control-point interpolation and nonfinite/extreme inputs remain unvalidated. Remaining emitters/built-ins, rendering, ownership and game integration are unfinished. No game DLL build or deployment.


### Maintain-count particle emitter

Implemented C_OP_MaintainEmitter with the native emit to maintain count factory, schema, 12-byte context and 108-byte class. Development Emit at RVA 0x5a7cb0 and lifecycle helpers verify per-call target resolution, snapshot precedence, control-point scaling/interpolation, capacity limits, creation times distributed from max(previous simulation time, configured start + restart offset) to the current time, and stop/start/restart semantics. Both control-point masks include snapshot and scale inputs. The zero-capacity path retains the native creation-time return mask while omitting its unused floating-point division; floating-point exception flag equivalence is not claimed.

Both particle suites pass with 120 new parsed-definition cases covering default/zero/negative/changed targets, moving control-point interpolation, negative scales, snapshot/null-snapshot precedence, per-field clamping, existing particles/full capacity, timestamp distribution and lifecycle controls. Compiled size/member offsets match development PDB evidence. Six outputs are freshly built with hashes/timestamps in evidence/particle-maintain-emitter-validation.json. Native-function execution parity, nonfinite/extreme inputs and full simulation with this emitter remain unvalidated. Continuous/noise emitters, remaining built-ins, rendering, ownership and game integration are unfinished. No game DLL build or deployment.


### Continuous particle emitter

Implemented C_OP_ContinuousEmitter with the native emit_continuously factory/schema, 20-byte context and 120-byte class. Development Emit RVA 0x5a7f10 and SkipToTime RVA 0x5a8bd0 establish cumulative fractional accounting, quota loss on capacity clipping, finite/infinite start-window differences, control-point and parent-count scaling, parent-death emission, stop/start and finite-only restart semantics. Catch-up retains the four-second window cap, resets accounting, distributes creation times and optionally runs simulation in 0.1-second steps. Restored the native g_bDontMakeSkipToTimeTakeForever switch; rate initialization uses the existing g_nParticle_Multiplier.

Both particle suites pass with 144 parsed-emitter fixtures and two catch-up scenarios, including native-style resimulation. Checks cover fractional counts, strength, finite duration/start boundaries, negative scale suppression, parent counts/deaths, capacity loss, creation times, stop/restart state and start-triggered catch-up. Corrected fixture declaration order so parent definition outlives its collection. Compiled size/member offsets match development PDB evidence. Six fresh library/test outputs have hashes/timestamps in evidence/particle-continuous-validation.json. Portable floor replaces the native SIMD rounding sequence; exceptional values, alternate rounding modes, global multiplier overrides, the four-second cap boundary and additional platforms remain unvalidated. Noise emitter, remaining built-ins, rendering, ownership and game integration are unfinished. No game DLL build or deployment.


### Noise-driven particle emitter and emitter registry

Implemented C_OP_NoiseEmitter with native emit noise schema, 20-byte context and 144-byte class from development Emit RVA 0x5a82e0. Preserves the initial one-particle quota, temporal NoiseSIMD coordinates, three independent Plat_MSTime samples, optional absolute/inverted sample mapping, clamped output then strength/control-point scaling, fractional accounting/capacity loss, creation timestamps and stop/start/skip/finite-restart behavior. Spatial offset members remain present for ABI layout but are unused by the native method. Added RegisterParticleEmitters to register all four source emitter types; the complete built-in simulation registry remains pending.

Both particle suites pass with 256 new parsed-noise-emitter cases covering defaults, constant/negative/variable output ranges, absolute/inverted samples, scaling, timing, capacity and lifecycle. Initial failure exposed an unallocated control point in the fixture; allocated CP2 and asserted its availability in noise and continuous fixtures. Compiled size/member offsets match development PDB evidence. Six outputs are freshly built with timestamps/hashes in evidence/particle-noise-emitter-validation.json. Expected samples use the source noise API, so independent native noise parity is not claimed. Nonzero wall-clock scaling, extreme values and additional platforms remain untested. Remaining initializers/operators, rendering, ownership and game integration are unfinished. No game DLL build or deployment.


### Native particle builtin inventory and emitter list API

Added tools/audit_particle_builtins.py to decode both manager builtin-registration entry points, verify dispatch to six native registration groups, decode every AddParticleOperator call and compare factory names/categories against maintained source/CMake entries. The development DLL registers 170 factories: 87 operators, 59 initializers, 4 emitters, 7 force generators, 6 constraints and 7 renderers. Current source coverage is 8 operators, 9 initializers and all 4 emitters (21 total); 149 registrations still lack maintained source. This is a development-binary coverage count, not a percentage for full SDK completion or proof of retail parity. Per-factory gaps are in evidence/particle-builtins-audit.json.

Matched aggregate emitter registration order to native: continuous, instantaneous, noise, maintain. A runtime list assertion exposed the missing GetAvailableParticleOperatorList linker symbol; implemented the supplied-header API as a reference to the existing per-category factory vector. No standalone native body was found for that getter, so native executable parity is not claimed. Both particle suites pass, including the four-entry order assertion. All six library/test outputs are fresh and hashed in evidence/particle-registry-validation.json. Remaining builtins, rendering, ownership and game integration remain unfinished. No game DLL build or deployment.


### Basic particle movement, force dispatch and constraint passes

Implemented C_OP_BasicMovement from development RVA 0x605de0: native gravity/drag/max-pass schema, 108-byte layout, exp(log(1-max(0,drag)) * 29.999998092651367 * dt) velocity decay with timestep ratio, dt-squared acceleration, padded SIMD position integration into the previous buffer and pointer swap. Force generators receive native context offsets and independently gated strengths. Constraints receive per-frame setup even when gated off; changed nonfinal constraints invalidate all other solved states, and final constraints run after the configured passes. Preserves passing active particle count to the constraint API. Empty collections return safely instead of violating the native nonempty-block precondition; constraint flags use fixed-growable storage instead of the native fixed stack limit.

Both particle suites pass with 960 integration cases and six constraint-dispatch scenarios covering defaults, negative/positive/unit drag, gravity, differing current/previous timesteps, disabled/enabled force generators, strength independence, padded lanes, buffer identity/history and repeated/final constraint ordering. Compiled size/member offsets match development PDB evidence. Six outputs are fresh and hashed in evidence/particle-basic-movement-validation.json. CRT exp/log bit parity, exceptional inputs, zero previous timestep, constant position strides, large constraint counts and real collision implementations remain untested. Inventory now records 22 of 170 native registrations with source implementations (148 missing). Remaining builtins, rendering, ownership and game integration are unfinished. No game DLL build or deployment.


### Random and time-varying particle forces

Implemented C_OP_RandomForce (112 bytes) and C_OP_TimeVaryingForce (120 bytes), their native factory names, parameter schemas and partial force registration. Development AddForces RVAs 0x5a1ec0 and 0x5a5690 establish independent SIMD random samples per axis/block, strength scaling before range subtraction, additive accumulation, and per-particle age interpolation with the native clamp operand order. Time-varying force reads creation time and preserves the double reciprocal of the float transition duration. The source file uses /fp:precise to preserve floating-point operations.

Both particle suites pass with 480 parsed-force cases covering defaults, variable/constant forces, zero/negative/positive strength, empty/partial/multiple blocks, reversed/equal/ordinary transition times, padded lanes and untouched blocks. Initial failure came from the fixture writing per-particle creation times into a shared constant attribute; explicit allocation fixed the fixture. The initially suspected compiler issue was not established. Compiled sizes and member offsets match development PDB layouts. Six library/test outputs have fresh timestamps and recorded hashes in evidence/particle-basic-forces-validation.json. Inventory now records 24 of 170 native builtins with maintained source (146 missing).

Expected random samples use the existing source SIMD random API; this is not independent native execution parity. Full movement integration using these forces, constant creation-time stride coverage, broader exceptional inputs, retail gameplay and additional platforms remain unvalidated. No game DLL rebuild or deployment. Remaining builtins, rendering, ownership, legacy-library replacement and adapter removal remain unfinished.


### Plane-distance particle force

Implemented C_OP_ForceBasedOnDistanceToPlane with native factory/schema, 140-byte layout and control-point read mask. Development AddForces RVA 0x5a53f0 uses the current control-point position, unnormalized plane normal, signed distance, zero-range reciprocal fallback, clamped interpolation and fixed-point exponent (float exponent multiplied by four and truncated). Native metadata reports no read attributes despite consuming XYZ; movement supplies that storage. The force ignores operator strength and adds to existing acceleration. No new adapter or legacy library dependency was introduced.

Both particle suites pass with 1728 new parsed-plane-force cases, each exercising direct force evaluation and the actual movement operator's force dispatch. Cases cover defaults, nonzero control points, zero/unit/unnormalized normals, reversed/equal/ordinary ranges, four exponents, strength independence, empty/partial/multiple blocks and untouched storage. Compiled class size and member offsets match the development PDB. Six library/test artifacts have fresh timestamps and SHA256 hashes in evidence/particle-plane-force-validation.json. Inventory now records 25 of 170 maintained source builtins (145 missing).

Expected power samples use the source fixed-point SIMD power API, so independent native math parity is not claimed. Constant position stride, invalid control-point inputs, nonfinite values, full retail effect simulation and additional platforms remain unvalidated. No game DLL rebuild/deployment. Remaining force generators, other builtins, rendering, ownership, legacy library replacement and adapter removal remain unfinished.


### Turbulence particle force

Implemented C_OP_TurbulenceForce with native turbulent force factory/schema, four coordinate scales, four vector amounts, 152-byte layout and XYZ read mask. Development AddForces RVA 0x5a5820 calls DNoiseSIMD (RVA 0x6db560) for all four scaled position layers and accumulates each component in native order, including layers with zero scales. Native ignores operator strength; source preserves that behavior. Position strides support both per-particle and shared constant data.

Both particle suites pass with 432 parsed turbulence cases, including 216 actual movement-dispatch integrations. Checks cover schema defaults, each noise layer alone and all together, negative coordinate scales, signed per-axis amounts, strength independence, three position regions, empty/partial/multiple blocks, zero position strides and untouched output blocks. Compiled class size/member offsets match the development PDB. Six fresh library/test outputs have timestamps and SHA256 hashes in evidence/particle-turbulence-force-validation.json. Inventory now records 26 of 170 source builtins (144 missing), including four of seven force generators.

Noise expectations use the source DNoiseSIMD API, so independent native noise execution parity is not claimed. Nonfinite inputs, full retail effect simulation, gameplay and additional platforms remain unvalidated. No game DLL rebuild/deployment. Remaining forces, other builtins, rendering, ownership, library replacement and adapter removal remain unfinished.


### Control-point attraction force

Implemented C_OP_AttractToControlPoint with native Pull towards control point factory/schema, 100-byte layout and control-point read mask. Development AddForces RVA 0x5a3830 queries the control point at current simulation time, computes displacement length, uses the saturating refined reciprocal for direction and fixed-point distance falloff (power multiplied by -4 and truncated), then masks distances <= FLT_EPSILON after the arithmetic. Strength scales force amount. Native metadata omits XYZ even though the force consumes positions; movement supplies that storage.

Both particle suites pass with 1280 parsed-attraction cases, including 640 movement-dispatch integrations. Checks cover default/positive/negative/zero amounts and strengths, five falloff powers, selected control points, zero/half-epsilon/epsilon/twice-epsilon distances, near/far signed positions, constant/per-particle position strides, padded lanes and untouched output blocks. Compiled class size/member offsets match the development PDB. Six library/test outputs have fresh timestamps and SHA256 hashes in evidence/particle-attraction-force-validation.json. Inventory now records 27 of 170 maintained source builtins (143 missing), including five of seven force generators.

Expected reciprocal/power values use existing source SIMD APIs, so independent native execution parity is not claimed. Moving control-point history, invalid indices, nonfinite values, full retail effects/gameplay and additional platforms remain unvalidated. No game DLL rebuild/deployment. Remaining two forces, other builtins, rendering, ownership, library replacement and adapter removal remain unfinished.


### Axis-twist particle force

Implemented C_OP_TwistAroundAxis with native twist around axis factory/schema, 108-byte layout, XYZ read mask and inherited zero control-point mask. Development AddForces RVA 0x5a2fa0 uses TransformAxis with control point zero, normalizes the axis, samples the point at simulation time, normalizes displacement and subtracts each direction component multiplied by its dot product with the axis. Preserves that unusual native calculation instead of substituting axis projection. Renormalizes the adjusted direction, crosses it with the axis and scales by force/strength; masks using original and adjusted squared lengths > FLT_EPSILON.

Both particle suites pass with 1152 parsed-twist cases, including 576 movement-dispatch integrations. Cases cover defaults, unit/scaled/mixed/zero axes, local/world coordinates, two control-point orientations/positions, zero/near/parallel/antiparallel/oblique displacements, signed amounts, strengths, constant/per-particle strides, partial blocks and untouched output. Compiled class size/member offsets match the development PDB. Six fresh library/test artifacts have timestamps/hashes in evidence/particle-twist-force-validation.json. Inventory now records 28 of 170 source builtins (142 missing), including six of seven force generators.

Expected normalization uses existing SIMD reciprocal-square-root code; independent native execution parity is not claimed. Moving control-point history, nonfinite/extreme inputs, full retail effects/gameplay and additional platforms remain unvalidated. No game DLL rebuild/deployment. Parent vortices, remaining builtins, rendering, ownership, legacy-library replacement and adapter removal remain unfinished.


### Parent vortex force and complete force registration

Implemented C_OP_ParentVortices with native factory/schema and 108-byte layout. Development AddForces RVA 0x5a2570 skips absent/empty parents, caches each active parent's XYZ/radius/alpha and optional yaw, normalizes the twist axis, computes the same component-wise direction adjustment as axis twist, applies max(0, 1 - squaredDistance / (radius + 1e-5)^2), and accumulates all parent contributions before adding them to existing forces. Radius reciprocal uses double precision before conversion to float. Preserves the native yaw behavior: yaw >= double pi negates the vortex center despite the parameter's axis-flip name. Source uses aligned heap scratch instead of parent-count-dependent stack allocation, with one shared normalized axis.

Renamed the partial force registration helper to RegisterParticleForces and assembled all seven factories in native order: random, twist, parent vortices, attraction, time-varying, turbulence, plane-distance. Runtime tests verify names and order. Both particle suites pass with 3456 new parent-vortex cases, including 1728 movement-dispatch integrations. Checks cover no/empty/one/five parent particles, constant/per-particle parent and child strides, varied radius/alpha/yaw, yaw threshold sides, normal/mixed/zero axes, signed force and strength, degenerate/in-range/out-of-range positions, padded lanes and untouched blocks. Compiled size/member offsets match the development PDB. Six fresh library/test outputs are hashed in evidence/particle-parent-vortices-validation.json.

Inventory now records 29 of 170 maintained source builtins (141 missing): all seven force generators and all four emitters have implementations. This does not complete particles or the SDK. Native function execution parity, full parent/child effect simulation, large parent counts, scratch allocation/performance parity, exceptional values, retail gameplay and additional platforms remain unvalidated. No game DLL rebuild/deployment. Remaining operators, initializers, constraints, renderers, ownership, library replacement and adapter removal remain unfinished.


### Planar particle constraint

Implemented C_OP_PlanarConstraint with native Prevent passing through a plane factory/schema, 120-byte layout, XYZ write mask, XYZ/radius read mask and selected control-point mask. Development EnforceConstraint RVA 0x59f150 independently transforms the normal and plane point according to global flags, normalizes the normal, and projects positions when signed distance minus radius is negative. Preserves padded-lane processing, first-block indexing, constant radius stride, unchanged position history and the any-change return value. Empty block ranges safely return false instead of violating the native do/while nonempty precondition.

Both particle suites pass with 768 parsed-planar-constraint cases, each also exercising actual movement constraint dispatch. Checks cover defaults, control points, local/global geometry, two orientations, default/scaled/mixed/zero normals, constant/varying radii, zero and nonzero starting block ranges, partial blocks, untouched lanes, change reporting and previous-position preservation. Compiled class size/member offsets match development PDB evidence. Six freshly built library/test artifacts have timestamps and hashes in evidence/particle-planar-constraint-validation.json. Inventory now records 30 of 170 source builtins (140 missing), including one of six constraints.

Expected normalization uses source SIMD code; native function execution parity is not claimed. Moving control-point history, mixed NaN lanes, exceptional/extreme values, full retail effects/gameplay and additional platforms remain unvalidated. No game DLL rebuild/deployment. Remaining constraints/operators/initializers/renderers, ownership, library replacement and adapter removal remain unfinished.


### Box particle constraint and combined constraint movement

Implemented C_OP_BoxConstraint with native Constrain particles to a box factory/schema, 112-byte layout and XYZ read/write masks. Development EnforceConstraint RVA 0x59e4f0 clamps each coordinate with max(position, minimum) then min(result, maximum), preserving operand order for reversed bounds, NaNs and signed zeros. Processes complete requested blocks regardless of last-chunk count and returns whether any coordinate compares unequal after clamping. Leaves previous-position data untouched. Empty ranges return false instead of violating the native nonempty-loop precondition.

Both particle suites pass with 324 parsed box cases covering default/ordinary/reversed/equal/nonfinite/signed-zero bounds, three position profiles, first-block offsets, empty/one/two block ranges and differing last-chunk arguments. Bit checks verify finite values and signed zeros; NaNs are checked by classification. Added 48 movement cases combining box and plane constraints in both orders, with compatible/conflicting limits and zero/one/three passes. These exercise real constraint change reporting and repeat-pass dispatch. Compiled size/member offsets match the development PDB. Six fresh library/test artifacts are hashed in evidence/particle-box-constraint-validation.json. Inventory now records 31 of 170 source builtins (139 missing), including two of six constraints.

Native execution parity, signaling-NaN payloads/exception flags, full retail effects/gameplay and additional platforms remain unverified. No game DLL rebuild/deployment. Remaining constraints/operators/initializers/renderers, ownership, library replacement and adapter removal remain unfinished.


### Distance-to-control-point particle constraint

Implemented C_OP_ConstrainDistance with native factory/schema, 116-byte layout, XYZ read/write masks and selected control-point read mask. Development EnforceConstraint RVA 0x59c0c0 supports global center offsets or control-point position plus locally transformed offset, compares squared distances, and selects minimum/maximum-radius projections with minimum taking precedence if both masks apply. Preserves signed/reversed bounds, strict boundary comparisons, padded blocks and change reporting. Zero distance substitutes epsilon only for the reciprocal-square-root estimate, with the original distance used during refinement; a particle at center therefore remains there despite a positive minimum while reporting correction. Empty ranges safely return false.

Both particle suites pass with 336 parsed-distance cases, each also checked through movement. Cases cover defaults, seven limit pairs (ordinary/reversed/equal/negative/zero), exact and zero distances, selected control points, center offsets, local/global settings, orientations, nonzero first blocks, empty ranges, padded lanes and unchanged previous positions. Compiled class size/member offsets match the development PDB. Six fresh library/test artifacts are hashed in evidence/particle-distance-constraint-validation.json. Inventory now records 32 of 170 source builtins (138 missing), including three of six constraints.

Expected normalization uses the source estimate API; independent native execution parity is not claimed. Moving control-point history, exceptional/extreme inputs, full retail effects/gameplay and additional platforms remain unvalidated. No game DLL rebuild/deployment. Remaining path/world constraints, other builtins, rendering, ownership, library replacement and adapter removal remain unfinished.


### Shared particle path calculations

Implemented CParticleCollection::CalculatePathValues in particle_paths.cpp from development RVA 0x593a70. Samples endpoint control points at the requested time, constructs the configured fractional midpoint, and adds either deterministic random XYZ bulge (fixed seed sample IDs 0/1/2 without advancing random queries) or a bulge using the selected endpoint's current forward vector. Nonzero controls other than 2 select the start point. Directional bulge uses path length, 1 - abs(dot(forward, normalized path direction)), normalized forward scaling and native double 1e-6 threshold comparisons. Preserves unnormalized forward vectors in the alignment term and supports midpoint fractions outside [0,1].

Both particle suites pass with 2592 path-value cases and two independent geometric examples. Cases cover wrapped seeds, fixed/repeated queries, current/interpolated/extrapolated endpoints, coincident and near-threshold path lengths, zero/unit/scaled forward vectors, signed bulge, midpoint fractions and both endpoint controls. Repeated calls leave the random query count unchanged. The 20-byte CPathParameters size/member offsets match the development PDB. Six fresh library/test artifacts are hashed in evidence/particle-path-values-validation.json.

This adds a shared API needed by path constraints and initializers, not another registered builtin; source factory coverage stays 32/170. C_OP_ConstrainDistanceToPath evidence was collected but its implementation remains pending. Independent native function execution parity, exceptional/extreme/invalid inputs, retail effects/gameplay and additional platforms remain unverified. No game DLL rebuild/deployment.


### Path-distance particle constraint

Implemented C_OP_ConstrainDistanceToPath with native factory/schema, nested CPathParameters, 128-byte layout, XYZ/creation-time reads and XYZ writes. Development EnforceConstraint RVA 0x59ebd0 samples the current quadratic path, derives age/travel-time progress with an upper-only clamp and double 0.001 minimum travel time, and enforces minimum/maximum radius around that point. Negative middle/end limits inherit earlier limits. Preserves native whole-block radius interpolation gating and the per-lane radius retained across blocks when interpolation is bypassed. Minimum correction takes precedence over maximum; unlike the simple distance constraint, zero distance has no saturation before normalization.

Both particle suites pass with 1152 parsed-path cases, each checked through movement, plus a fixed regression showing the radius vector [3.0625, 2.25, 1.5625, 1] carried into a later out-of-range block. Cases cover defaults, constant/varying/inherited/signed limits, minimum constraints, travel-time clamping, negative/future ages, endpoint clamping, curved/straight/zero-length paths, constant/per-particle creation times, first-block offsets, empty ranges, padded lanes and unchanged position history. Positive minimum at exact center follows native NaN behavior. Compiled class size/member offsets match the development PDB. Six fresh library/test artifacts are hashed in evidence/particle-path-constraint-validation.json. Inventory now records 33 of 170 source builtins (137 missing), including four of six constraints.

Tests reconstruct development behavior and are not independent native execution parity. The block-radius behavior still needs retail runtime comparison. Moving control points, NaN parameters, extreme values, full retail effects/gameplay and additional platforms remain unvalidated. Empty ranges safely return false instead of violating the native nonempty precondition. No game DLL rebuild/deployment. World collision/trace constraints, other builtins, rendering, ownership, library replacement and adapter removal remain unfinished.


### Shared world collision cache

Implemented CWorldCollideContextData from development SetBaseTrace and CalculatePlanes disassembly. Preserves 41-plane storage, trace mask/group and query slot, hit point interpolation, distinct miss policies, movement tolerance gate, mode-2 reuse and mode-1 double trace pass. Compiled size and every member type/offset match the development PDB (7952 bytes).

Both particle suites pass, including ten mode/fraction fixtures and focused hit/miss/cache regressions. Six fresh library/test artifacts are hashed in evidence/particle-world-cache-validation.json. This is shared infrastructure, not another registered builtin; coverage remains 33/170. World collision operators, native execution parity, cache ownership/integration, retail gameplay and additional platform validation remain unfinished. No game DLL rebuild/deployment.


### Static world particle constraint

Implemented C_OP_WorldCollideConstraint with native factory name, 88-byte class layout, 7952-byte cache, XYZ writes, XYZ/radius reads and CP0 mask. Setup uses mode-1 cache traces; enforcement projects sequentially against counted planes, ignores per-plane active flags and preserves previous positions. Both particle suites pass with 48 fixtures covering plane counts, zero normals, block ranges, radius strides and miss-only movement integration. Six fresh artifacts and matching PDB layout are recorded in evidence/particle-world-constraint-validation.json. Inventory is now 34/170 source builtins, 136 missing (five of six constraints).

Explicit deviation: source zeroes initial cache storage; native inherited initializer is a no-op. A failing movement test exposed that aggregate value initialization does not zero FourVectors lanes; explicit clearing fixes the resulting NaNs. Empty ranges safely return false. Native execution parity, unpack-schema independent verification, world-trace constraint, cache ownership, retail gameplay and other platforms remain pending. No game DLL rebuild/deployment.


### Shared world trace intersection

Implemented ParticleWorldIntersect from development WorldIntersectT RVA 0x5a0160. Supports cached-plane crossings and per-lane engine queries, preserving initial fractions, active-lane semantics, startsolid remaining fraction, strictly nearer selection and first-plane tie behavior. Captured WorldIntersectTNew and shared helper disassembly in evidence/particle-world-trace-helpers-development.json for the remaining trace constraint.

Both particle suites pass with 96 direct-query and 128 cached-plane cases. Fresh library/test timestamps and hashes are recorded in evidence/particle-world-intersection-validation.json. Tests cover all lane masks, zero/partial/full trace fractions, startsolid, no planes, directional crossings, zero-distance starts, competing planes and tie order. They reconstruct development behavior, not independent native execution. The alternate helper, full world-trace constraint and runtime integration remain pending; coverage remains 34/170. No game DLL rebuild/deployment.


### Alternate trace helper investigation

Mapped WorldIntersectTNew argument order, cache segment proximity metric, selected-plane intersection and fallback trace extension (max(5,300/(length+0.01))). The helper updates local plane candidates, not shared cache storage. Verified an anomalous distance-selection bit expression directly against 33 development DLL instruction bytes. tools/audit_particle_trace_selection.py reproduces seven scalar bit cases and writes strict JSON; evidence/particle-world-trace-selection-development.json records the bytes and outcomes. This is not native function execution parity.

A conventional minimum-distance implementation would differ from the development binary; retail comparison remains needed. Alternate helper implementation, local uninitialized-lane handling, call-site tolerance transformation and bounce/slide response remain pending. Full analysis is in evidence/particle-world-trace-alternate-analysis.json. No production changes, rebuild or deployment this turn.


### Alternate world intersection implementation and retail check

Located the matching Windows retail helper at RVA 0x5a7ac0. All 449 instruction texts match development after absolute-address normalization, and the 33-byte anomalous selection sequence is identical. This resolves the earlier concern that the selection expression might be development-only; it does not prove execution parity. Evidence is in particle-world-trace-alternate-retail.json.

Implemented ParticleWorldIntersectCached with endpoint-to-cache-segment distance, native bit-selection expression, active-plane filtering, extended fallback traces, lane masks and selected-plane intersection. Local candidate vectors are explicitly zeroed instead of reading unspecified native stack lanes. Both particle suites pass with 288 cases; six fresh artifacts are hashed in particle-world-alternate-validation.json. Multiple-plane/degenerate/nonfinite coverage, full bounce/slide/kill operator integration and runtime validation remain pending. Builtin count stays 34/170. No game DLL rebuild/deployment.


### World collision bounce/slide response

Implemented ParticleWorldCollisionResponse from EnforceConstraintInternal<0,0> response instructions. Preserves direction-based bounce, displacement-based slide, sequential remaining-fraction contributions, conditional previous-position rewriting and lane masks. Both particle suites pass with 768 parameter cases plus a fixed head-on bounce regression. Six fresh library/test artifacts are hashed in particle-world-response-validation.json.

Recorded trace preparation, cache ownership/time checks, confirmation and minimum-speed lifetime behavior in particle-world-trace-response-analysis.json. Full operator assembly, native DMX schema, alternate-mode response verification, exceptional inputs and gameplay validation remain unfinished. Coverage stays 34/170; no game DLL rebuild/deployment.


### Verified world-trace operator settings

Decoded both world constraint unpack initializer tables from development instructions. C_OP_WorldCollideConstraint has no extra fields, resolving its outstanding schema check. C_OP_WorldTraceConstraint has twelve fields, recorded with names/defaults/types/offsets/sizes in particle-world-constraints-schema-development.json. Defaults include collision mode 0, bounce/slide 0, radius scale 1, collision group NONE, CP offset zero, movement tolerance 5, minimum kill speed -1, trace tolerance 24, and all flags false.

Confirmed new shared cache last-update time is -1.0 and alternate trace tolerance is squared before dispatch. Updated particle-world-trace-response-analysis.json with this evidence and remaining integration requirements. No operator registration added: coverage remains 34/170. Full trace operator assembly, integration tests and gameplay validation remain pending. No game DLL rebuild/deployment.


### World-trace particle constraint assembled

Implemented C_OP_WorldTraceConstraint with all twelve native settings, query collision-group resolution, direct/cached modes, parent cache selection, once-per-time update, radius extension, confirmation, lifetime changes, bounce/slide helper and final-constraint classification. Its compiled 268-byte class and every member type/offset match the development PDB. New caches are explicitly zeroed, unlike native partially initialized storage.

Both suites pass with 64 parsed direct-mode fixtures covering kill/confirm/solid/brush flags, minimum speed, hit/miss, stationary lanes, empty ranges, collision group, return-before-confirm semantics and position/lifetime preservation. Six fresh artifacts are hashed in particle-world-trace-validation.json. Factory inventory is 35/170 (135 missing), including all six constraints. Source presence does not establish full behavior: cached-mode/parent-lifetime integration, bounce/slide final dispatch, partial blocks, exceptional inputs, runtime/gameplay and other platforms still require validation. No game DLL rebuild/deployment.


### Cached world-trace ownership and constraint registration

Added RegisterParticleConstraints in native order: distance, plane, static world, world trace, path, box. Both particle suites pass with six new parsed cached-mode scenarios covering self/parent cache ownership, repeated timestamps, movement tolerance, mode-2 cache persistence, child destruction and sibling reuse. The test verifies all six factory names and ordering. Fresh artifact timestamps/hashes are in particle-cache-ownership-validation.json.

Ownership fixtures use miss-only geometry and normal scope teardown; they are not a leak-detector result or proof of full child-list ownership. Cached hit response, bounce/slide final dispatch, partial blocks, gameplay and other-platform validation remain pending. Source builtin inventory stays 35/170. No game DLL rebuild/deployment.


### Parsed cached-hit integration

Both suites pass with 48 new parsed cached-hit cases for all three cache modes, bounce/slide, kill-on-contact, starting blocks and partial final blocks. Verifies current/previous positions, lifetime, final-constraint classification and the native distinction that modes 1/2 process padded lanes while mode 3 filters them. Geometry is injected into a current cache; no query calls are expected. Full movement final-dispatch and engine-generated geometry/gameplay remain pending.

This turn changes tests only. The initialization test EXE/PDB are fresh; unchanged library/parser artifacts are hash-checked against the previous validated build instead of claiming a new link. Evidence is particle-cached-hits-validation.json. Inventory stays 35/170; no game DLL rebuild/deployment.


### Control-point matrix for position initializers

Captured C_INIT_PositionOffset methods/layout for the next initializer. Its local-coordinate path calls the previously missing GetControlPointTransformAtTime(matrix3x4_t*) and VectorRotate. Implemented that collection overload from development RVA 0x593460: matrix columns are current forward, negative right, up and position sampled at requested time. This differs from TransformAxis and must not be substituted with it.

Both suites pass with 90 transform cases covering CP clamping, time interpolation/extrapolation, zero timestep and non-normalized orientations. Six fresh artifacts are hashed in particle-cp-matrix-validation.json. Position-offset initializer, other transform overloads, native execution parity and retail gameplay remain pending. Inventory stays 35/170; no game DLL rebuild/deployment.


### Position offset initializer simulation

Implemented C_INIT_PositionOffset simulation, native five-field schema, CP clamp, multiple-initializer override and attribute masks. Scales bounds by radius before three random vector samples, optionally rotates using the CP transform at creation time, then applies the same offset to current/previous positions. Compiled 124-byte size and field types/offsets match the development PDB. Both suites pass with 144 parsed cases; six fresh artifacts are hashed in particle-position-offset-validation.json.

Inventory now records 36/170 source builtins, 134 missing, including 10/59 initializers. Native editor Render preview remains unported; default/constant-stride exceptional cases, independent native execution and retail gameplay remain pending. Source presence is not full behavior parity. No game DLL rebuild/deployment.


### Native render utilities compile boundary

Position-offset editor preview calls RenderWireframeBox. Existing tier2 renderutils is source-built but uses the general public headers; the particle library uses the verified native material overlay. Added an isolated EXCLUDE_FROM_ALL portal2_renderutils_native target compiling existing renderutils.cpp against native materialsystem/imaterial/imesh declarations, without replacing the production tier2 target. It compiles successfully. Generated project include precedence and copied native headers were verified; fresh LIB/PDB timestamps/hashes are in renderutils-native-build-validation.json.

This is a compile boundary only: no external-symbol link test, drawing test or runtime ABI validation yet. The target is not connected to particle core or game, and the initializer preview remains pending. Next checks should use controlled material/render-context/mesh fixtures before integration. No game DLL rebuild/deployment; builtin inventory unchanged.


### Native render utilities link and material lifecycle

Added source meshutils and interfaces dependencies exposed by the native renderutils link test. Test uses real SDK native virtual interfaces and controlled material objects; no legacy archive fallback or stubbed drawing symbols. Native utility initialization creates the expected four names/shaders and vertexcolor/vertexalpha/ignorez flags. Three repeated init/shutdown cycles verify idempotence and reference counts. renderutils_native CTest passes; fresh LIB/PDB and test EXE/PDB hashes/timestamps are recorded in renderutils-native-test-validation.json.

Mesh drawing, call queues, full link reachability and actual retail renderer execution remain unverified. This isolated target is not connected to the particle core/game; position initializer editor preview remains pending. No game DLL rebuild/deployment.


### Native render utility wireframe mesh validation

Extended renderutils_native with controlled native render-context and 48-vertex mesh fixtures. Four draws validate translated and quarter-turn rotated corners, twelve edges each emitted twice, sequential indices, Windows BGRA colors, depth material selection and balanced render/mesh calls. The test initially expected RGBA storage; corrected the expectation after inspecting native CVertexBuilder::Color4ub. Production utility code unchanged. CTest passes. Fresh test EXE/PDB timestamps and hashes, plus unchanged validated library hashes, are in renderutils-wireframe-validation.json.

Call queues, actual renderer execution and particle preview integration remain pending. No game DLL rebuild/deployment; particle inventory remains 36/170.


### Position-offset editor preview integrated

Implemented C_INIT_PositionOffset::Render from development RVA 0x5c8ec0 and connected particle core to source-built native renderutils. World mode uses the current CP position; local mode rotates only the two bounds and leaves origin zero. Preview ignores proportional radius and draws the native yellow wireframe without depth. Shared native draw fixtures validate 144 parsed cases, all 48 vertices/corner multiplicities, color, material and lifecycle. Three CTest suites pass. The initializer remains 124 bytes with unchanged verified fields.

Affected test links explicitly place native renderutils before general tier2; the initialization linker map confirms RenderWireframeBox comes from portal2_renderutils_native. Fresh core/test artifact timestamps and hashes are in particle-position-preview-validation.json. Actual engine/queued rendering and broader consumer migration remain pending. Inventory stays 36/170; no game DLL rebuild/deployment.


### Random yaw initializer

Implemented C_INIT_RandomYaw through the existing general rotation initializer, native attribute 12, factory Rotation Yaw Random (ID 5), and four verified yaw fields/defaults. Development methods, factory allocation and schema evidence are recorded in particle-random-yaw-development.json. Source explicitly initializes the inherited direction-flip flag false: the native factory/schema leave that byte unspecified. This deliberate deterministic initialization is documented rather than claimed as parity with arbitrary heap bytes.

Both particle suites pass. Added 216 yaw cases to the existing random initializer matrix (1944 total), covering defaults/overrides, radians, exponents, fading, scalar/block random streams, alignment, empty/untouched ranges, and ignoring the unknown flip field. Compiled yaw/base layouts match development PDBs; all six library/test artifacts have fresh verified timestamps and hashes in particle-random-yaw-validation.json. Inventory now 37/170 source builtins, 133 missing (48 initializers). Native execution comparison, gameplay and other platforms remain pending. No game DLL rebuild/deployment.


### Simple alpha fade operators

Implemented C_OP_FadeInSimple and C_OP_FadeOutSimple from development Operate instructions, native schema strings/defaults and masks. Preserves reciprocal-estimate age, cubic smoothing, fade-in age clamp, strict interval masks, fade-out minimum with current alpha, initial-alpha reads and ignored strength. Empty collections safely return instead of the native nonempty-loop assumption. Both compiled 92-byte layouts match native fields and bases.

Both particle suites pass with 144 parsed cases covering default/override durations (including zero/negative), strengths, empty/partial/multiple blocks, varied ages/lifetimes and initial/current alpha. Six fresh artifacts are verified in particle-simple-fade-validation.json. Inventory rises to 39/170 source builtins, 131 missing. Exceptional lifetimes/nonfinite values, constant strides, multi-operator integration, independent native execution and gameplay remain unverified. No game DLL rebuild/deployment.


### Simple fade composition and exceptional inputs

Added 192 parsed scenarios exercising both fade orders over four successive times, eight constant/per-particle input-stride combinations, partial blocks, and zero/negative/infinite/NaN lifetime or duration. Scalar expectations preserve native SSE min/max operand behavior. Tests check each operator result, untouched tails, immutable inputs and use of replicated current time. Both particle suites pass without production changes.

Fresh initialization test EXE/PDB timestamps/hashes and unchanged library/parser hashes are recorded in particle-fade-composition-validation.json. These are direct sequential operator calls with reconstructed expectations, not independent native execution or full simulation/gameplay evidence. NaN payloads, signed-zero bits, denormals and other platforms remain unverified. Inventory stays 39/170. No game DLL rebuild/deployment.


### Scalar and vector clamp operators

Implemented C_OP_ClampScalar and C_OP_ClampVector from native Operate instructions, decoded three-field schemas and masks. Ordered comparisons preserve reversed-bound and NaN behavior; strength blends toward the selected bound without saturation. Only active particles are modified. Native scalar/vector field layouts and sizes match compiled PDBs.

Both particle suites pass with 400 parsed cases across five output attributes, defaults/custom/reversed/nonfinite bounds, strength -1 through 2, exceptional inputs, empty/partial/full blocks and untouched padding. Six fresh artifacts are verified in particle-clamp-validation.json. Inventory now 41/170 source builtins, 129 missing. Independent native execution, full collection pipeline, invalid configurations, NaN payload/signed-zero bit parity, retail gameplay and other platforms remain unverified. No game DLL rebuild/deployment.


### Vector normalization operator

Implemented C_OP_NormalizeVector with verified field/scale schema, 96-byte layout and native masks. Preserves squared-length addition order, unsaturated reciprocal-square-root estimate, one Newton step, scale after normalization, ignored strength and padded-block behavior. Zero vectors therefore produce NaNs. Empty collections safely no-op rather than the native nonempty-loop assumption.

Both particle suites pass with 216 parsed cases across three vector fields, six scales, three strengths and four active counts. Tests include zero/nonfinite/extreme magnitudes and a fixed 3-4-5 geometric check. Fresh artifacts and layout evidence are in particle-normalize-validation.json. Inventory is 42/170 source builtins, 128 missing. Independent native execution, gameplay, invalid configuration handling and other platforms remain unverified. No game DLL rebuild/deployment.


### Scalar remapping operator

Implemented C_OP_RemapScalar from verified native instructions, six-field schema and filter/masks. Preserves ordered unit clamp, equal-input-bound threshold behavior, alpha/alpha2 bound limiting before remapping, same-attribute reads and unclamped strength blending. Compiled size 112 and every field/base match development PDB.

Both particle suites pass with 640 parsed cases across four outputs, same/separate inputs, default/reversed/equal/NaN ranges, five strengths and four counts. Fresh library/test artifacts are verified in particle-remap-scalar-validation.json. Inventory now 43/170 source builtins, 127 missing. Constant input strides, exceptional output ranges, full simulation/gameplay, independent native execution and other platforms remain unverified. No game DLL rebuild/deployment.


### Velocity-to-vector remapping

Implemented C_OP_RemapVelocityToVector, native three-field schema and 100-byte layout. Ordinary velocity divides scale by double-precision max(previous timestep,1e-20), converts once to float and multiplies position delta. Normalized mode shares the verified unsaturated normalization helper, ignores timestep, and retains zero-vector NaNs. Both ignore operator strength. Native declared read mask 3 is preserved despite the actual current/previous XYZ reads; full pipeline storage behavior remains an explicit gap.

Both particle suites pass with 756 new parsed cases covering normalized/ordinary velocity, three aliased or separate outputs, scales, ignored strength, seven timestep categories, empty/partial/multiple blocks and input preservation. Prior normalization tests pass after helper extraction. Fresh artifacts and native layout comparisons are in particle-remap-velocity-validation.json. Inventory now 44/170 source builtins, 126 missing. Constant strides, nonfinite displacement, full pipeline/gameplay, independent native execution and additional platforms remain unverified. No game DLL rebuild/deployment.


### Maximum particle velocity

Implemented C_OP_MaxVelocity from native instructions, three-field schema and 100-byte layout. Uses current timestep, optional current CP component override, native component clamp and shift-helper mask semantics. Preserves separate length/normalization arithmetic, epsilon in squared normalization length, ignored strength and current-position rewrite with unchanged previous position.

Both particle suites pass with 1440 parsed cases for default/negative/zero/positive limits, CP and component selection/clamping, negative/zero/positive timestep, zero motion, partial counts and ignored strength. Captured shift helper exposed low-byte shift semantics, now tested at negative and oversized CP indices. Six fresh artifacts and PDB layout evidence are in particle-max-velocity-validation.json. Inventory now 45/170 source builtins, 125 missing. Nonfinite inputs, constant strides, full movement/gameplay, independent native execution and other platforms remain unverified. No game DLL rebuild/deployment.


### Plane culling operator

Implemented C_OP_PlaneCull from native instructions, three-field schema, filter and masks. Normalizes direction with native unsaturated Newton refinement, offsets plane point opposite that direction, and queues kills from distance sign bits rather than ordered comparison. Processes padded lanes and ignores strength. Compiled 108-byte layout matches native.

Both particle suites pass with 288 parsed scenarios covering CP upper clamp, default/inverted/diagonal/zero normals, offsets, ignored strength and empty/partial/multiple blocks. Tests verify kill order/flags, unchanged attributes and active survivor count after ApplyKillList. Fresh artifacts and layout evidence are in particle-plane-cull-validation.json. Inventory is 46/170 source builtins, 124 missing. Independent native execution, additional exceptional/constant-stride cases, full effects/gameplay and other platforms remain pending. No game DLL rebuild/deployment.


### Sphere culling and editor preview

Implemented C_OP_DistanceCull simulation and Render from development instructions and four-field schema. Center is current CP plus world offset. Strict inside/outside distance comparisons preserve boundary and unordered survivors; padded indices queue in order. Native preview helper resolved to RenderWireframeSphere: 16 theta, 8 phi, white, no depth. Compiled 112-byte layout matches native.

Three suites pass: 576 parsed cull cases and 48 controlled previews validate boundary/nonfinite behavior, kill compaction, sphere geometry, poles, colors, line indices and lifecycle. Extended mesh fixture capacity retains prior box-preview regression coverage. Initialization linker map confirms native source renderutils selection; eight fresh artifacts are verified in particle-distance-cull-validation.json. Inventory now 47/170 source builtins, 123 missing. Queued/actual renderer execution, constant strides, invalid inputs, full gameplay and other platforms remain pending. No game DLL rebuild/deployment.

Particle model hitbox history: source-built CParticleCollection::UpdateHitBoxInfo now follows development RVA 0x594bf0, including time gating, two 256-entry buffers, count history and native timestamp assignment order. Initialization and operator-parsing suites pass; six library/test artifacts have fresh timestamps and recorded hashes. The query is mocked; model-cull registration and in-game validation remain pending. No game DLL deployment. Evidence: evidence/particle-hitbox-history-validation.json.

Model-relative particle culling: added C_OP_ModelCull using native object/history gates, active-only queries, inside/outside selection, bounding-box flag, CP clamp and hitbox-set schema. 128 parsed cases and both particle suites pass; PDB size/fields/bases match development (224 bytes). Six freshly rebuilt artifacts have recorded timestamps/hashes. Inventory now 48/170 source builtins, 122 missing; this does not establish full behavior parity or production integration. Engine model geometry remains untested. Evidence: evidence/particle-model-cull-validation.json.

Model-culling initializer: C_INIT_ModelCull now implements native history gating and lifetime=-1 rejection for selected new particles, without the simulation operator object-pointer gate. Native DMX schema, read/write metadata (both XYZ despite actual lifetime write), CP mask and 228-byte layout preserved. 128 cases and both particle suites pass; six fresh artifacts verified. Inventory 49/170 source builtins, 121 missing. Full initialization allocation parity and actual engine hitboxes remain unverified; no game DLL deployment. Evidence: evidence/particle-model-cull-initializer-validation.json.

Model-cull initialization composition: 240 real pipeline cases pass with lifetime initialization before override culling in either list order, preinitialized lifetime, zero/unaligned/block ranges, and scrub/non-scrub dispatch. No forced allocation masks: parsed lifetime initializer allocates the required per-particle storage. Both particle suites pass; fresh test executable/PDB checked and library/parser hashes unchanged. Constant lifetime storage with no lifetime initializer and actual engine geometry remain unverified. Evidence: evidence/particle-model-cull-pipeline-validation.json.

Initial scalar remapping: C_INIT_RemapScalar source implementation preserves native schema, time-window sentinels, range gating, alpha bounds, initial-range scaling, and raw-integer input / integer-to-float output conversion. 2304 parsed scalar/block cases and both particle suites pass; PDB size/fields/bases verified and six fresh artifacts recorded. Inventory 50/170 source builtins, 120 missing. Constant strides, aliases, extreme conversion bounds and full initialization composition remain pending; no game DLL deployment. Evidence: evidence/particle-initial-remap-validation.json.

Initial scalar remap edge validation: 168 additional cases cover aliased integer/float input-output, zero attribute strides with repeated lane writes, constant creation times, NaN time bounds, signed zero and signed-integer conversion boundaries/overflow/infinity/NaN. Both particle suites pass; fresh test artifacts and unchanged core/parser hashes verified. Full initialization composition and direct native execution comparison remain pending. Evidence: evidence/particle-remap-alias-validation.json.

Initial scalar remap composition: 144 cases exercise actual initialization with radius/alpha random initializers and two order-sensitive remaps. Both normal and scrub dispatch, preinitialized masks, ordinary-after-override list order and empty/unaligned/block-sized ranges pass without forced allocation. Both particle suites pass; fresh test timestamps and unchanged library/parser hashes verified. Native live execution and gameplay integration remain pending. Evidence: evidence/particle-remap-pipeline-validation.json.

Scalar-to-vector initialization: C_INIT_RemapScalarToVector implements native schema, time gate, per-axis remapping, local VectorTransform/world offset, and distinct local/world position-history scaling. 576 parsed cases and both particle suites pass; PDB size/fields/bases match native and six fresh artifacts verified. Inventory 51/170 source builtins, 119 missing. Nonfinite/constant-stride cases, control-point time interpolation and full pipeline composition remain pending; no game DLL deployment. Evidence: evidence/particle-vector-remap-validation.json.

Scalar-to-vector motion/pipeline validation: matrix expanded to 3456 cases with fixed/moving control points, zero timestep, creation-time interpolation/clamping/future extrapolation, and actual InitializeNewParticles override dispatch. Both particle suites pass; fresh test artifacts and unchanged core/parser hashes verified. Pipeline uses preinitialized attributes; nonfinite and constant-stride cases remain pending, as does live engine validation. Evidence: evidence/particle-vector-motion-validation.json.

Projected renderer investigation: captured development C_OP_RenderProjected methods/layout in evidence/particle-render-projected-development.json. Runtime uses first-particle projected-texture query; editor uses flashlight state and preview quad. Implementation remains pending (0/7 renderers). Added native CParticleSystemDefinition::GetMaterial precache gate; material presence/precache states and reference balance validated. Both particle suites pass; six fresh artifacts verified. Evidence: evidence/particle-material-getter-validation.json. No game DLL deployment.

Projected renderer source implementation: C_OP_RenderProjected now implements first-particle projected-texture updates, handle lifecycle, editor flashlight state and modulated preview quad. 12 parsed runtime/editor cases plus all three affected suites pass; native 140-byte layout matches and eight fresh artifacts verified. Inventory 52/170 source builtins, 118 missing, renderers 1/7. Editor matrix is explicitly identity instead of native uninitialized storage (documented deviation, no undefined-input visual parity claim). GPU/editor material consumption, complete renderer registry and game integration remain pending. Evidence: evidence/particle-projected-validation.json. No game DLL deployment.

Renderer accessors: implemented native GetRenderer/GetRendererContext null-definition behavior and definition/offset lookup. Projected renderer tests now use actual collection-owned initialized context. All three suites pass; six fresh artifacts verified. Captured screen-velocity renderer, render-list dispatch, sorted/culled generator wrappers and visibility setup for subsequent implementation. No registry count change or game DLL deployment. Evidence: evidence/particle-render-accessors-validation.json.

Shared render-data generation: implemented native padded four-lane records, distance keys, unused unsorted key carry, visibility scaling, packed alpha and camera-facing alpha mask. 64 cases including zero strides and empty collections pass; both particle suites pass and six fresh artifacts verified. Sorting wrappers/GetRenderList and nonfinite/rounding validation remain pending. No renderer count change or game DLL deployment. Evidence: evidence/particle-render-data-validation.json.

Render-list API: implemented GenerateSortedIndexList, GenerateCulledSortedIndexList and GetRenderList, including definition sort gate, inclusive camera bounds, camera-vector culling, signed key-bit sorting and shared one-past-end return. 64 cases with permuted distances pass; both particle suites pass and six fresh artifact timestamps/hashes verified. Equal-key ordering against native legacy STL, non-default rounding and live rendering remain unverified. No builtin count change or game DLL deployment. Evidence: evidence/particle-render-list-validation.json.

Shared renderer visibility: implemented SetupParticleVisibility pixel-query/proxy-radius remap, current-time direction fading, distance fading, screen-space matrix restoration and FOV radius scaling. Captured native SIMD transform and normalization evidence. 192 cases pass for control-point gates/clamping, all input combinations, reversed/equal ranges, screen-space calls and FOV enabled/disabled; both particle suites pass and six fresh artifact timestamps/hashes verified. Nonfinite inputs, arbitrary FOV/transcendental last-bit parity and live rendering remain unverified. No builtin count change or game DLL deployment. Evidence: evidence/particle-visibility-validation.json.

Screen-velocity renderer: implemented C_OP_RenderScreenVelocityRotate with native schema, masks, context initialization, visibility/render-list integration and view-space motion angles. 216 parsed cases pass including camera rotation, custom forward angles, unused rotate-rate independence and native nonfinite-coordinate behavior; both particle suites pass. Native 148-byte class fields/bases match; six fresh artifact timestamps/hashes verified. Inventory 53/170 source builtins, 117 missing; renderers 2/7. Constant strides, large control-point mask cases, transcendental last-bit parity and live rendering remain unverified. No game DLL deployment. Evidence: evidence/particle-screen-velocity-validation.json.

Model renderer: implemented C_OP_RenderModels native schema/layout, model/activity precache, orientation/rotation matrices, reverse render-list traversal and engine model-query batches with skin, animation and tint/alpha. 144 parsed cases and both particle suites pass; native 676-byte class fields/bases match and six fresh artifacts verified. Fixture explicitly allocates sequence 2, which native metadata omits despite Render reading it. Arbitrary/degenerate axes, nonzero pitch/roll, constant strides and live rendering remain unverified. Inventory 54/170 source builtins, 116 missing; renderers 3/7. No game DLL deployment. Evidence: evidence/particle-model-renderer-validation.json.

Model renderer orientation validation: expanded parsed cases from 144 to 840 with slanted/negative/scaled/zero normals, pitch/roll/yaw quarter-turns and combined Euler rotations. Independent double-precision geometry and uniform-scale checks pass, as do both particle suites. Fresh test executable/PDB verified; core library and parser artifacts retain prior verified hashes. Nonfinite/near-zero normals, constant strides and live GPU behavior remain pending. No registry count change or game DLL deployment. Evidence: evidence/particle-model-orientation-validation.json.

Blob renderer: implemented C_OP_RenderBlobs with native schema/context, visibility/material/render-list integration, bounds-center lighting and unit-scale Blobulator particle handoff with native view-dependent scale. 108 parsed boundary tests and both particle suites pass; native 152-byte class fields/bases match and six fresh artifacts verified. Tests capture RenderBlob rather than running GPU meshing. Existing source Blobulator remains separately compiled in client; full replacement linkage, constant strides and live rendering remain pending. Inventory 55/170 source builtins, 115 missing; renderers 4/7. No game DLL deployment. Evidence: evidence/particle-blob-renderer-validation.json.

Mesh-renderer prerequisites: captured native sprite/trail/rope layouts and drawing methods in evidence/particle-mesh-renderers-development.json. Implemented shared ShouldCullParticleSystem control-point up-vector/view-depth rule with screen-space bypass and native normalization epsilon. 630 cases and both particle suites pass; native cull-data layout matches and six fresh artifacts verified. Exact angular-threshold rounding, nonunit up vectors and full mesh renderer implementations remain pending. No builtin count change or game DLL deployment. Evidence: evidence/particle-render-cull-validation.json.

Mesh batch planning: implemented shared quad and rope batch-size calculations from native GetParticlesToRender methods. 27 golden cases and 16 successive-batch scenarios pass, including subdivision limits, offsets, single-particle-tail avoidance and native insufficient-capacity outputs. Both particle suites pass; six fresh artifact timestamps/hashes verified. Helpers await integration with full sprite/trail/rope implementations; invalid zero subdivisions, overflow and GPU validation are not covered. No builtin count change or game DLL deployment. Evidence: evidence/particle-mesh-batches-validation.json.

Rope segment attributes: implemented native RopeRenderInfo_t Init/GenerateSeg with cached attribute strides, positions, radius and unclamped packed RGB/combined alpha. 384 byte-level cases cover all independent constant/per-particle stride combinations across three blocks, including untouched texture/padding fields. Both particle suites pass; native RopeRenderInfo_t/BeamSeg_t layouts match and six fresh artifacts verified. Subdivision/interpolation, beam mesh emission, nonfinite/rounding and live GPU validation remain pending. No builtin count change or game DLL deployment. Evidence: evidence/particle-rope-segments-validation.json.

Rope subdivision: implemented curved Catmull-Rom segments with endpoint duplication, running texture distance, width interpolation and iterative packed-color interpolation from native RenderUnsorted. 72 cases pass for straight/curved geometry, partial ranges, subdivisions and distance reset/carry, with independent double-precision position checks and tail canaries. Color tolerance is one byte (constant channels exact); exact intermediate rounding remains unproven. Both particle suites pass and six fresh artifacts verified. Complete rope renderer, mesh emission, shader-card path and GPU validation remain pending. No builtin count change or game DLL deployment. Evidence: evidence/particle-rope-subdivision-validation.json.

Native beam mesh integration: portal2_renderutils_native now builds tier2/beamsegdraw.cpp against the native material interface overlay. Six new mesh tests cover two drawing modes and 2/3/8 segments: positions, widths, BGRA colors, two UV channels, tangents, indices, camera queries and draw ownership. renderutils_native, particle_initialization and particle_operator_parsing passed. Eight library/test binary and PDB timestamps were fresh and SHA-256 hashes recorded in evidence/particle-beam-mesh-validation.json. Full rope renderer, curved joins/SIMD validation and runtime integration remain incomplete. No game DLL deployment.

Rope mesh path: RenderRopeMesh connects native-style subdivision to beam mesh drawing, retaining control-point texture scaling, offset-before-scroll order and sprite-card early return. Verified 48 straight/curved mesh cases, 48 texture flag/control-point cases and one early-return case. Three relevant CTest suites passed; six fresh core library/test EXE/PDB artifacts hashed in evidence/particle-rope-mesh-validation.json. Temporary segment storage differs from native streaming; full renderer registration and sprite-card implementation remain pending. No game DLL deployment.

Rope spline-card vertex contract: added native 112/136/144-byte stream declarations, verified compiled test PDB sizes/fields/bases against the development PDB. POSITION contains spline t/texture v/side; TEXCOORD0..3 carry control points and diameters, 4 the texture rectangle, 5 endpoint color, and optional 6/7 endpoint normals. Verified the supplied spritecard.cpp/splinecard_vsxx.fxc hashes against the original import manifest. Three regression suites pass and six fresh artifacts are hashed in evidence/particle-rope-vertex-validation.json. This validates the Windows x86 data contract only; emission/cache/dispatch/full registration and GPU validation remain unfinished. No game DLL deployment.

Spline-card vertex emission: added WriteRopeCardPair for 112/136/144-byte streams. Forty-eight full-byte cases cover shader inputs, packed color, normals, untouched padding and trailing canary. Three regression suites passed; core PDB layouts still match native and six fresh artifacts are recorded in evidence/particle-rope-packing-validation.json. Span sampling, cache/batch dispatch and full renderer registration remain unfinished. No game deployment.

Spline-card particle sampling: SampleRopeCardSpan reads xyz/diameter control points, native BGRA starting color, floating endpoint RGBA and optional raw normals. Preserves native endpoint extrapolation (including the separate two-particle arithmetic order). Thirty interval cases across 2/3/5/9 particles pass, including cross-block reads and connection to vertex packing. Three regression suites passed; six fresh artifacts are in evidence/particle-rope-sampling-validation.json. Constant-stride/nonfinite sampling, texture progression, batching/cache, full registration and GPU/game validation remain pending. No game DLL deployment.

Spline-card texture progression: InitializeRopeCardTexture and RopeCardTextureStep preserve native card-path scrolling, distance scaling and the distinct raw/width-scaled offset contributions. 288 cases cover all flags, zero/nonzero control-point distance, disabled/clamped CPs, time and subdivisions; three regression suites pass. Six fresh artifacts are in evidence/particle-rope-card-texture-validation.json. Full emission loop, batching/cache, renderer registration and runtime validation remain pending; no game DLL deployment.

Complete unbatched spline-card stream: GenerateRopeCardStream composes particle sampling, pair packing, subdivision t and accumulated texture progression for all three native vertex formats, emitting connected triangle indices and the final endpoint pair. Thirty-six stream cases (2/3/5/9 particles, 1/3/8 subdivisions, three formats) and three regression suites pass. Six fresh artifacts are in evidence/particle-rope-stream-validation.json. Mesh-budget batching/cache, full renderer registration and GPU/game validation remain unfinished. No game DLL deployment.

Spline-card mesh budgets: ParticleRopeCardBatchCapacity implements the native whole-interval budget with the final vertex-pair reservation, separately from ordinary rope particle batching. Independent enumeration validates maximal fitting capacity and successive coverage in 2640 budget cases. Three regression suites pass; six fresh artifacts recorded in evidence/particle-rope-card-batches-validation.json. Defensive empty/tiny-budget guards are explicit deviations; dynamic-mesh splitting/cache/full renderer integration remain unfinished. No game DLL deployment.

Spline-card single-mesh draw: DrawRopeCardSingleBatch binds material, checks native budgets, selects the actual 112/136/144-byte vertex stream, fills dynamic mesh storage, applies mesh index offset and forwards modulation to DrawModulated. Thirty-six upload/draw cases and thirty-six budget rejection checks pass alongside three regression suites; six fresh artifacts are in evidence/particle-rope-draw-validation.json. Validation uses a mock native context/mesh; multiple batches, caching, full renderer registration and real GPU/game validation remain pending. No game DLL deployment.

Native cache lifecycle: implemented CParticleCollection::ResetParticleCache from development RVA 0x591f00 in a separate translation unit. No allocated cache means no frame query; same-frame draws retain cache; frame changes clear eight slots/render-list count and update frame marker. Forty-eight reset/ownership cases and three regression suites pass. Eight fresh artifacts are in evidence/particle-cache-reset-validation.json. Renderer cache acquisition/reconstruction and game integration remain pending. No game DLL deployment.

Single-batch spline-card cache: optional cache argument captures mesh data after unlock, reconstructs on subsequent draws and forwards current modulation without vertex regeneration. Thirty-six capture/reuse/clear/regenerate lifecycles pass, with one Free per capture; three regression suites pass. Six fresh artifacts in evidence/particle-rope-cache-validation.json. Caller frame invalidation/eligibility, multiple-batch handling, full renderer registration and real-engine validation remain pending. No game DLL deployment.

Rope cache eligibility: SelectRopeCardCache follows the native queued-mode/unsorted gate and reset-before-allocation order. Twelve cases validate material mode, sorting, existing/absent caches, frame queries and ownership. Three regression suites pass; eight fresh artifacts recorded in evidence/particle-rope-cache-gate-validation.json. Full renderer registration, multi-batch output and engine runtime validation remain pending. No game DLL deployment.

Rope setup helpers: NormalizeRopeSettings and InitializeRopeContext implement native normalization, double-reciprocal t step, context distance/fraction entries and material-width texture scale. Fifty setup cases and both rebuilt particle suites pass; six fresh artifacts recorded in evidence/particle-rope-context-validation.json. These helpers still need full native class/schema/registration integration and multi-batch drawing. No game DLL deployment.

Rope schema evidence: recovered all 27 native DMX rows from DmxElementUnpackInit<C_OP_RenderRope>, including 16 inherited rows and 11 rope-specific settings. Reproducible extraction tool validates the development DLL hash and matches evidence/particle-rope-schema-development.json exactly. Defaults include subdivision_count=3 and texel_size=4.0f; CP indices/cull fields default to -1. No native class/schema registration implemented yet and no new game binaries produced in this evidence-only step.

Rope control-point dependencies: shared scaling gate and native dependency mask implement GetReadControlPointMask semantics, including low-byte shift counts verified against the native 64-bit shift helper. 1152 flag/index combinations and both rebuilt regression suites pass; six fresh artifacts in evidence/particle-rope-mask-validation.json. Full class/schema registration, multi-batch rendering and runtime validation remain pending. No game DLL deployment.

Ordinary rope multi-mesh draw: DrawRopeMesh follows native particle-count batching, binds material, allocates dynamic meshes, preserves context texture distance and submits modulated draws. Twenty-four count/subdivision/budget combinations and both regression suites pass; actual written indices are validated separately from reservations. Six fresh artifacts recorded in evidence/particle-rope-mesh-batches-validation.json. Spline-card multi-batch seam behavior remains uncertain and unimplemented; full renderer class/registration and real-engine checks remain pending. No game DLL deployment.

Targeted spline-card reference analysis: tools/TargetRva.java successfully decompiled development RVAs 0x6154b0 and 0x61a530 with whole-program analysis disabled; input SHA256 matches prior evidence. The loop advances span controls before restarting a batch, seeds the restart with the previous accumulated t, and unconditionally appends a final pair/quad. A separate static count model records 36 scenarios and identifies a two-vertex/six-index reservation overrun when a restarted final batch is full. This is decompilation-derived evidence, not live native execution or retail confirmation. Evidence: evidence/particle-rope-card-decompile.txt and particle-rope-card-native-counts.json. Next step is retail/variant comparison before selecting a safe production batching policy; no production behavior, builtin count or game DLL deployment changed.

Bounded spline-card batching: DrawRopeCardBatches streams all three native vertex formats using shared endpoint pairs, preserving the separately validated unbatched stream through arbitrary mesh splits. Deliberately avoids native split-loop geometry/overrun behavior. Static development/retail comparison matched all 1049 internal-loop instructions after address normalization; outer cached-path prefix also matches (uncached suffix not covered). 144 draw cases cover three strides, four particle counts, three subdivision counts and four budgets, including within-span splits; byte output, indices, padding, guards, modulation and coverage pass. Both particle regression suites pass; six fresh library/test binary/PDB artifacts hashed in evidence/particle-rope-safe-batches-validation.json. Multi-batch caching, native renderer class/registration and GPU/game integration remain pending. No game DLL deployment.

Bounded rope cache integration: DrawRopeCardBatches now accepts an eligible frame-valid native cache, reconstructs only a complete matching batch set, clears partial sets before regeneration and skips caching ropes beyond eight slots. Expanded 144 split scenarios with capture/reuse and ownership checks (117 cacheable, 27 oversized); missing-slot regeneration, modulation, no regeneration on reuse and exactly-once Free pass. Both particle regression suites pass; six fresh artifacts hashed in evidence/particle-rope-batch-cache-validation.json. Caller must preserve frame/material/particle/settings/budget cache validity. Full renderer class/schema registration and real GPU/game validation remain pending; no game DLL deployment.

Rope renderer integration: added C_OP_RenderRope with native 132-byte layout, 11 rope schema fields, context initialization, dependency masks, native mesh-count interface, ordinary RenderUnsorted and ordinary/card Render dispatch. Card path uses bounded batching/cache and native material context lifetime; null material is a defensive no-draw deviation. Twelve parsed renderer cases and both particle suites pass; compiled PDB fields/types/offsets/base match native. Six fresh library/test artifacts hashed in evidence/particle-rope-renderer-validation.json. Inventory refreshed to 56/170 builtins (114 missing), 5/7 renderers (sprites and trails missing). Complete global registry, production replacement linkage and real GPU/game verification remain pending. No game DLL deployment.

Trail renderer groundwork: captured targeted development decompilation for ordinary/card drawing and dispatch, and extracted all 38 native schema rows. Implemented ordinary scalar quad geometry with native fade-in, distance scaling, length bounds, radius constraint and camera-facing winding. Independent double-precision expected corners validate 576 parameter combinations including rejected lengths and reversed limits; both particle suites pass and six fresh artifacts hashed in evidence/particle-trail-geometry-validation.json. Card normalization differs from scalar and is intentionally not conflated. Mesh/texture-sheet emission, card path and full trail registration remain pending; no builtin count change or game DLL deployment.

Ordinary trail mesh output: AppendParticleTrailQuad samples particle attributes, skips invisible/nonpositive trails, writes four positions/native BGRA colors/selected rectangle UVs and emits correctly based triangle indices. Thirty-six cross-block/alpha/length/atlas combinations validate compact output and untouched tails; both particle suites pass. Six fresh artifacts recorded in evidence/particle-trail-mesh-validation.json. Sheet frame selection, sprite-card path and complete trail renderer integration remain pending; no builtin count change or game DLL deployment.

Particle sheet selection: GetParticleSheetSample follows the renderer-specific 512-sample wrap/clamp, single-frame bypass and low-dword signed-64-bit truncation behavior at native RVA 0x60eba0. Native FISTP invalid-conversion low word is represented without undefined C++ casts. 144 cases cover negative/fractional/large/nonfinite ages, rates, clamp/loop and one/multiple frames, plus null/invalid-sequence guards (defensive deviation). Both particle suites pass; six fresh artifacts hashed in evidence/particle-sheet-sampling-validation.json. General bitmap API remains separate. Full trail integration/card path and production game replacement remain pending; no game DLL deployment.

Animated ordinary trail integration: AppendAnimatedParticleTrailQuad connects particle age/sequence, renderer sheet sampling, native animation-rate multiplier 512, absent-sheet unit rectangle and current timestep reciprocal (zero/ignore fallback 1) to mesh output. Seventy-two end-to-end boundary cases across particle blocks validate UV selection and tail lengths; both particle suites pass. Six fresh artifacts recorded in evidence/particle-trail-animation-validation.json. Invalid sequence is a defensive skip. Sprite-card rendering, complete trail registration and game linkage remain pending; no builtin count change or game DLL deployment.

Trail sprite-card geometry: GenerateParticleTrailCard emits four native 112-byte spline-card vertices with extrapolated control points, approximate reciprocal-square-root normalization, card-specific fade rule, length/radius constraints, packed head color, tail color/alpha scale and atlas rectangle. 432 cases and both particle suites pass; independent geometry checks allow native estimate tolerance. Six fresh artifacts recorded in evidence/particle-trail-card-validation.json. Upload/sampling integration, complete trail registration and GPU/game checks remain pending; no builtin count change or game DLL deployment.

Trail sprite-card mesh integration: AppendAnimatedParticleTrailCard joins particle/sheet sampling and timestep handling with native card geometry, all six shader texture channels and triangle indices. Shared texture selection removes duplicate ordinary/card rules. Seventy-two cases compare both packed and general-layout outputs, cross-block sampling, independent index bases and rejected-trail memory guards. Both particle suites pass; six fresh artifacts recorded in evidence/particle-trail-card-mesh-validation.json. Attribute writers replace the native specialized raw-memory fast path without changing verified output. Renderer-level batching/cache/visibility, full class registration and GPU/game validation remain pending; no builtin count change or game DLL deployment.

Trail batching: DrawParticleTrailBatches binds material, dispatches ordinary/card mesh generation, traverses the one-past-end render list backwards and reserves batches by visited-record budget while compacting visible output. Seventy-two cases cover permuted lists, both material paths, three budgets, empty/mixed/fully invisible output, based indices and modulation; both particle suites pass. Six fresh artifacts recorded in evidence/particle-trail-batches-validation.json. Renderer-level render-list/visibility setup, cache, complete class registration and GPU/game validation remain pending; no builtin count change or game DLL deployment.

Trail cache support: SelectParticleTrailCache enforces native queued/unsorted/card/no-visibility eligibility; draw loop captures eight slots, reconstructs available batches and regenerates missing/overflow slots. Cursor advances by visited records rather than visible cached index count, avoiding native mixed-cache skips when trails are invisible. Twenty-seven capture/reuse/missing-slot/destruction lifecycles and 24 gate combinations pass alongside both particle suites. Six fresh artifacts recorded in evidence/particle-trail-cache-validation.json. Caller still supplies render list on cache reuse and must preserve frame/material/settings/budget validity. Complete renderer class/visibility integration and GPU/game validation remain pending; no builtin count change or game DLL deployment.

Trail renderer integration: C_OP_RenderSpritesTrail now connects native schema/context, visibility/culling, render-list generation, ordinary/card batching/cache, bounds tail-length update, quad budget API and unsorted subrange drawing. Sixteen parsed integration cases (including eight ordinary RenderUnsorted calls) and both particle suites pass. Compiled 184-byte PDB layout matches native fields/types/offsets/base; six fresh artifacts hashed in evidence/particle-trail-renderer-validation.json. RenderUnsorted uses indexed temporary records rather than native scratch-pointer reuse. Inventory refreshed to 57/170 builtins (113 missing), 6/7 renderers (sprites missing). Complete global registry, production linkage and GPU/game validation remain pending; no game DLL deployment.

Sprite renderer attribute view: source-built SpriteRenderInfo_t matches the native 76-byte x86 layout. All 128 constant/varying attribute combinations pass, including both animation sequences. Evidence: evidence/particle-sprite-data-validation.json. Particle initialization and parsing suites pass; fresh library/test timestamps and hashes recorded. Sprite factory/render paths remain incomplete; no game DLL deployment or additional platform claim.

Ordinary oriented sprite emission implemented from development RVA 610630. Verified radius/2 camera rejection, signed rotation, atlas selection, native corner UV order, BGRA and compact index offsets in 108 cases. Both particle suites pass; fresh library/test timestamps and hashes in evidence/particle-sprite-oriented-validation.json. Orientation basis selection and remaining sprite renderer paths are not yet integrated; no game DLL deployment.

Oriented sprite batching: native default XY/control-point forward-right basis, backwards render list traversal, compact indices and per-mesh offset reset implemented. 108 cases plus zero-budget rejection pass. Fresh library/test timestamps and hashes recorded in evidence/particle-sprite-batches-validation.json. Other sprite paths and renderer factory remain incomplete; no game DLL deployment.

Z-aligned sprite mode implemented from native RVA 60fd50/6102e0, preserving world-camera facing, Z degeneracy, rotation and distinct UV order. Native normalization epsilon verified. Shared ordinary sprite implementation passes 108 new mesh and 108 new batch cases plus prior oriented-mode regressions and zero-budget checks. Both particle suites pass; fresh library/test artifacts in evidence/particle-sprite-z-validation.json. Camera-facing/card paths and factory integration remain incomplete; no game DLL deployment.

Camera-facing sprite emission implemented from native extended render entries (RVA 60f5e0), including view transforms, positive rotation and FPS/frame-span sheet sampling. 324 cases plus two rejection cases pass; both particle suites remain green. Fresh library/test artifacts verified in evidence/particle-sprite-camera-validation.json. Extended list generation, draw-state batching, shader sprite-card paths and factory remain incomplete. No game DLL deployment.

Camera-facing sprite batching and view/clip state lifecycle implemented from RVA 60f5e0. 72 cases plus zero-budget rejection pass, including transformed views, reverse extended pointer lists, compact indices and view restoration. Both particle suites pass; fresh library/test artifacts in evidence/particle-sprite-camera-batches-validation.json. Extended list generation, shader sprite-card paths and factory/game integration remain incomplete.

Full-view extended particle list generation implemented, including current/interpolated paths, native four-lane layout, creation masking, sequence packing and sorting. Public GetExtendedRenderList wrapper implements the definition sorting gate and one-past-end scratch contract. 80 data cases and 160 wrapper calls pass; both particle suites pass. Fresh artifacts: evidence/particle-extended-list-validation.json. Outline/normal variants, sprite-card paths and factory/game integration remain incomplete.

Sprite-card emission implemented for ordinary, outline, normal and dual-sequence variants, including native corner IDs, dual-frame coordinates, frame blending, independent sequence rates/FPS and default sheet data. All shader input fields verified across 144 cases; both particle suites pass. Fresh artifacts: evidence/particle-sprite-card-validation.json. Outline/normal list generation, card batching and renderer/game integration remain incomplete; no GPU or game deployment claim.

Outline and normal extended lists implemented with shared full-view generation. Native interpolation verified: glow RGB interpolates, glow alpha and normals remain current. 80 cases and 480 wrapper calls pass across full/outline/normal variants; both particle suites pass. Fresh artifacts: evidence/particle-extended-variants-validation.json. Sprite dispatch analysis captured; card batching/cache and factory/game integration remain incomplete.

All four sprite-card variants now consume native extended lists in bounded mesh batches, write the native bounds matrix and support eight per-frame cached batches. 144 cases including 108 cache lifecycles pass (reuse, missing middle entries, transparent records and uncached overflow). Both particle suites pass; fresh artifacts: evidence/particle-sprite-card-batches-validation.json. Renderer factory/dispatch and game integration remain incomplete; no GPU/game deployment claim.

Lifetime-fitted camera-facing sprite geometry now uses current particle attributes, scalar simulation age, integer sequence IDs and the native positive-lifetime 512/lifetime sampling scale (development Client.dll RVA 60ec30). Both particle tests passed, including 90 focused lifetime cases. Fresh library and test binary/PDB timestamps and SHA-256 hashes are recorded in evidence/particle-sprite-lifetime-validation.json. Lifetime batching, sprite factory registration and game integration remain pending; builtin inventory remains 57/170. No game DLL was rebuilt or deployed.

Lifetime camera-facing sprites now have an ordinary-record batch draw path. Camera-facing modes share view/clip state management while retaining separate current-attribute versus extended-list sampling. Both particle tests passed with 144 camera batch cases plus two zero-budget checks; six freshly built library/test artifacts are hashed in evidence/particle-sprite-lifetime-batches-validation.json. Sprite factory registration, unsorted rendering and game integration remain unfinished; builtin inventory is unchanged at 57/170. No game DLL deployment.

Unsorted sprite-card emission now follows development RVA 611010: explicit particle index for current attributes, ordinary record alpha/radius, scalar simulation age and integer sequence IDs. Shared vertex emission preserves ordinary card channels without applying outline/normal/dual-sequence extensions. Both particle tests passed, with 180 sprite-card cases including 36 unsorted cases. Six fresh library/test binary and PDB artifacts are recorded in evidence/particle-sprite-unsorted-validation.json. Renderer dispatch, factory registration and game integration remain pending; inventory stays 57/170. No game DLL deployment.

Animated sprite renderer factory and dispatch now build from source. Initial renderer tests cover 16 material/orientation/lifetime combinations and unsorted subranges. Both particle suites pass. The renderer size (168 bytes) and all field offsets match the native PDB. Native current control-point transform overloads were added from RVAs 5932c0/593390. Fresh library/test artifact hashes and explicit coverage gaps are in evidence/particle-sprite-renderer-validation.json. Source inventory is now 58/170, including all seven renderer factories; 112 operators/initializers remain missing. Material-variable, visibility/cache combination tests and global/game integration remain pending. No game DLL deployment or additional platform claim.

Sprite renderer material dispatch has 40 additional passing cases: orientation clamping, identity/control-point matrices, native context initialization, and outline/normal/dual mode precedence. Both particle suites pass. The initialization-test EXE/PDB are freshly linked; unchanged library and parsing-test artifacts match their previous hashes, as expected for this test-only edit. Evidence: evidence/particle-sprite-material-validation.json. Visibility/cache combinations and global/game integration remain pending. No game DLL deployment; inventory remains 58/170.

Sprite renderer visibility/cache integration now passes 32 combinations (128 draws), covering four card modes, render threading, sorting, dynamic pixel-visibility alpha, same-frame cache reuse, new-frame regeneration, modulation and exactly-once cache cleanup. Both particle suites pass. Fresh initialization-test EXE/PDB and unchanged dependency hashes are verified in evidence/particle-sprite-visibility-cache-validation.json. Global registry and game integration remain pending; 112 operators/initializers still lack source implementations. No game DLL deployment.

Normal Lock to Control Point is source implemented from verified native schema, layout and method evidence. It preserves relative transform rotation, creation-age weighting, previous-transform context, CP clamping and native zero-timestep behavior. Both particle suites pass, including 72 normal-lock fixtures. The 92-byte class and field offset match the native PDB. Six fresh library/test artifacts are hashed in evidence/particle-normal-lock-validation.json. Builtin inventory is 59/170 (111 missing); global registry and game integration remain pending. No game DLL deployment.

Normal Align to CP is now source implemented from native schema/layout/kernel evidence. It copies the CP forward vector without normalization, retains the native unused offset-vector fields, and preserves scalar write-mask behavior. Both particle suites pass, including 72 normal-align fixtures. The 120-byte class and all field offsets match the native PDB. Six fresh library/test artifacts are hashed in evidence/particle-normal-align-validation.json. Builtin inventory is 60/170 (110 missing); global registry and game integration remain pending. No game DLL deployment.

Normal Modify Offset Random is source implemented using verified native schema/layout/kernel evidence: three random components, optional local rotation, addition to existing normal, optional epsilon normalization. Native metadata and unchanged creation times are retained. Both particle suites pass, including 96 fixtures. The 124-byte class and all field offsets match the native PDB. Six fresh library/test artifacts are hashed in evidence/particle-normal-offset-validation.json. Builtin inventory is 61/170 (109 missing); global registry and game integration remain pending. No game DLL deployment.

Scalar Random, Vector Random and Vector Component Random are source implemented from native schema/layout/kernel evidence. Scalar delegates to the verified strength/exponent scalar and SIMD helpers; vector and component preserve their distinct random streams. Both particle suites pass, including 216 new scalar cases and 72 vector/component cases. All three class sizes and field offsets match the native PDB. Six fresh library/test artifacts are hashed in evidence/particle-random-fields-validation.json. Builtin inventory is 64/170 (106 missing); global registry and game integration remain pending. No game DLL deployment.

Sequence From Control Point investigation captured its schema, PDB layout, kernel disassembly/decompilation, factory construction and numeric constants. It decodes packed decimal digits from Z/Y/X, applies centered optional radius-scaled spacing, and expires excess particles. Native hazards require resolution before source integration: an uninitialized/unexposed kill flag affects the declared mask; exhaustion writes lifetime despite that mask and can read before the component array. Details: evidence/particle-sequence-cp-investigation.json. No source implementation or inventory increment claimed (64/170); no game DLL deployment.

Sequence From Control Point: implemented and validated with 160 cases; both particle test suites pass. Fixed four-float vector component indexing after regression caught neighboring-lane writes. Native x86 size (112 bytes) and member offsets match. Lifetime writable flag is initialized explicitly and exhausted digit scans are bounded, correcting native undefined behavior. All six library/test artifacts have fresh timestamps and recorded hashes. See evidence/particle-sequence-cp-validation.json. Inventory: 65/170 builtins, 105 missing. Log10 parity near decimal boundaries remains limited; global registration/game integration remain pending. No game DLL deployed.

CP velocity initializer investigation: recovered native class layouts, DMX schemas and kernels for Velocity Inherit from Control Point and Velocity Set from Control Point. Inherit uses frame-to-frame CP displacement without another dt factor; Set uses the configured vector/difference, optional local rotation and normalization, then frame scaling. See evidence/particle-cp-velocity-investigation.json. Source implementations and tests remain pending; inventory unchanged at 65/170.

CP velocity initializers implemented: Velocity Inherit from Control Point and Velocity Set from Control Point. Set uses m_flPreviousDt, verified at native offset 0x38, rather than current dt. Both particle test suites pass with 864 parameter combinations covering scale, timing, CP comparison, local rotation, normalization and partial-range lane preservation. Native sizes (100/112) and member offsets match. Six build artifacts have verified fresh timestamps and SHA-256 hashes in evidence/particle-cp-velocity-validation.json. Inventory: 67/170, 103 missing. Global builtin registry/game integration and invalid-input coverage remain incomplete. No game DLL deployment or additional platform claim.

Position Within Box Random initializer implemented from native evidence: 124-byte layout matches, both particle test suites pass with 96 new combinations. World coordinates interpolate CP positions; local coordinates rotate without translation, matching native behavior. Previous-position writes honor the initialization mask. Six fresh library/test artifacts verified and hashed in evidence/particle-box-initializer-validation.json. Editor preview is implemented but not separately exercised here. Inventory 68/170; 102 missing. Global registry/game integration remain pending; no game DLL deployment.

Lifetime From Sequence implemented and validated: native 96-byte layout matches, both particle test suites pass with 48 new cases. Missing sheets and zero FPS preserve lifetime; zero span yields one second; remaining spans divide by FPS. Fractional sequence truncation and indices above 255 covered. Six fresh artifacts hashed in evidence/particle-sequence-lifetime-validation.json. Inventory 69/170; 101 missing. Invalid sequence indices, global registration and game integration remain unfinished. No game DLL deployment.

Random Color investigation: captured native 156-byte layout, exact DMX schema, scalar/SIMD kernels and five-mode blend helper. Scalar channels share one random interpolation factor. Tint has collection/parent lighting caches, movement-threshold refresh, byte clamps, amplification and upper-only RGB saturation. See evidence/particle-random-color-investigation.json. SIMD stepping, context initialization and query/cache behavior need validation before implementation; inventory unchanged at 69/170.

Color Random initializer implemented with native 156-byte layout and zero-vector context. Both particle suites pass with 120 new cases covering scalar/SIMD streams, all five blend modes, parent lighting reuse, clamp/amplification, output fields and lane preservation. Six fresh artifacts verified in evidence/particle-random-color-validation.json. Direct query-cache refresh/threshold tests and exceptional-value parity remain pending. Inventory 70/170, 100 missing. No game DLL deployment; global registry/game integration remain unfinished.

Random Color cache validation completed: four scalar/SIMD and tinted/untinted scenarios, eight steps each (32 transitions), cover initial refresh, below/exact movement threshold, matching/mismatching parent caches, explicit invalidation and zero-particle calls. Both particle suites pass. Test executable/PDB are fresh; unchanged core/parsing artifacts hash-match prior validation. See evidence/particle-color-cache-validation.json. Inventory remains 70/170; no game DLL deployment.

Color Fade implemented: native 120-byte layout matches; both particle suites pass with 72 new cases. Covers linear/eased original-color interpolation, lifetime timing, reversed/equal fade ranges, nonpositive lifetimes, padded groups, output fields and strength independence. Uses division rather than approximate reciprocal. Fixture now uses Vector Random initialization to allocate distinct original colors. Six fresh artifacts recorded in evidence/particle-color-fade-validation.json. Inventory 71/170; 99 missing. Nonfinite/constant-stride coverage and game integration remain pending. No game DLL deployed.

Color Fade coverage expanded from 72 to 288 cases: shared initial-color strides, NaN creation times, NaN/infinite lifetimes and prior finite cases all pass. No production source changes needed. Both particle suites pass; fresh test executable/PDB and unchanged core/parsing hashes verified in evidence/particle-color-fade-edge-validation.json. Inventory remains 71/170. Global registry/game integration and overall SDK migration remain incomplete.

Radius Scale investigation captured native class (128 bytes), schema and kernel. Unlike Color Fade it preserves output outside [start,end), uses estimated reciprocal for lifetime age, and supports easing or precomputed bias. Zero bias becomes 0.5; easing takes priority. See evidence/particle-radius-scale-investigation.json. Implementation/testing pending; inventory unchanged at 71/170.

Radius Scale implemented: native 128-byte layout and aligned bias field match. Both particle suites pass with 360 cases covering easing/bias, zero bias fallback, interval gating, initial storage strides, exceptional lifetimes, padded groups and strength independence. Six fresh artifacts verified in evidence/particle-radius-scale-validation.json. Inventory 72/170; 98 missing. Global registry/game integration and remaining SDK migration are incomplete. No game DLL deployed.

Initial scalar/vector interpolation investigation recovered native layouts (104/112), exact schemas and lifetime epsilon (FLT_EPSILON). Both endpoints inclusive and active particles only. Scalar strength blends from current value after initial-to-target interpolation; vector strength scales the initial-to-target interpolation directly. Zero strength therefore preserves current scalar but restores initial vector inside the interval. See evidence/particle-initial-lerp-investigation.json. Implementations/tests pending; inventory unchanged at 72/170.

Lerp Initial Scalar/Vector implemented with distinct native strength semantics. Native 104/112-byte layouts match. Both suites pass with 288 combinations and two updates per case, including defaults, inclusive/equal/reversed intervals, scalar current time, lifetime epsilon, exceptional lifetimes, initial storage strides and active-only writes. Six fresh artifacts verified in evidence/particle-initial-lerp-validation.json. Inventory 74/170; 96 missing. Global registry/game integration and wider SDK work remain incomplete. No game DLL deployed.

End-cap scalar/vector interpolation investigation: recovered native 100/108-byte classes, schemas, four-byte -FLT_MAX context and transition behavior. Assembly confirms vector entry snapshots X only, preserving prior initial Y/Z. Scalar clamps negative elapsed fractions; vector extrapolates. Both stop writing after elapsed fraction exceeds one. See evidence/particle-endcap-lerp-investigation.json. Implementations/tests pending; inventory unchanged at 74/170.

End-cap scalar/vector interpolation implemented. Native 100/108-byte layouts match; four-byte contexts use -FLT_MAX. Both suites pass with 96 seven-step scenarios covering transitions, zero-time entry, context retention, signed durations, negative elapsed time, distinct strength semantics and native X-only vector snapshot. Six fresh artifacts recorded in evidence/particle-endcap-lerp-validation.json. Inventory 76/170; 94 missing. Shared storage/new arrivals, nonfinite cases and game integration remain incomplete. No game DLL deployed.

End-cap interpolation coverage expanded to 160 seven-step scenarios, including particles arriving after empty end-cap entry and NaN/infinite durations. Both particle suites pass without production changes. Fresh test executable/PDB and unchanged core/parsing hashes verified in evidence/particle-endcap-arrivals-validation.json. Shared initial storage and nonfinite context coverage remain pending. Inventory unchanged at 76/170; no game DLL deployment.

Simple scalar ramp investigation captured both native 160-byte layouts, schemas and kernels. Rates accumulate using current dt and strength, with attribute-specific clamping (alpha0..1, radius/trail nonnegative, others finite float range). Spline uses epsilon interval normalization and optional midpoint fold for ease-out. See evidence/particle-simple-ramp-investigation.json. Implementations/tests pending; inventory unchanged at76/170.

Simple linear/spline scalar ramps implemented with shared native behavior helper. Both native 160-byte layouts match. Both particle suites pass with 2430 combinations and repeated updates, covering clamp classes, signed rates/current dt, strength, easing, interval gates, exceptional values and padded lanes. Six fresh artifacts recorded in evidence/particle-simple-ramp-validation.json. Inventory78/170;92 missing. Global registry/game integration and overall migration remain incomplete. No game DLL deployed.

Random linear scalar ramp implemented from native schema/kernel/layout evidence. Both particle suites pass with 1620 combinations and two updates per case. Tests cover stable per-particle random rate/timing, default timing bypass, absolute/proportional age, signed dt/rates, clamps, exceptional lifetimes and padded lanes. Native 160-byte layout matches. Registration audit corrected the factory name to Ramp Scalar Linear Random. Six freshly linked artifacts verified in evidence/particle-random-linear-validation.json. Inventory79/170;91 missing. Random spline, explicit nonzero operator-offset/query-count assertions and global/game integration remain pending. No game DLL deployment.

Random spline scalar ramp implemented from native schema/kernel/layout evidence, including refined reciprocal bias and midpoint ease-out without an additional cubic smoothstep. Unlike the linear random ramp it always gates the randomized time interval. Both suites pass: 16200 spline combinations plus 1620 linear combinations, three updates each. Both now explicitly validate nonzero operator random offsets, table wraparound and unchanged random-query counters. Native 176-byte layout matches, factory audit passes, and six fresh artifacts are hashed in evidence/particle-random-spline-validation.json. Inventory80/170;90 missing. Additional fractional/nonfinite parameter coverage and global/game integration remain pending. No game DLL deployment or additional platform support claimed.

Random alpha fade investigation captured native classes (104/144 bytes), exact schemas, fade-in power-call assembly and all eight fade-out kernels. Assembly confirms quantized exponent output is used (the decompiler loses the SIMD return). Fade-out bias dispatch appears unusual and requires direct assembly verification before implementation. Evidence: evidence/particle-random-fades-investigation.json. No source implementation counted; inventory remains80/170. No game DLL deployment.

Random alpha fade-in implemented from native kernel/schema/layout evidence. Both suites pass with384 cases, three updates each, including quantized exponent, fixed/random/reversed durations, absolute/proportional age, exceptional lifetimes, shared/per-particle initial alpha and stable random offsets. Native104-byte layout matches; six fresh artifacts hashed in evidence/particle-random-fadein-validation.json. Fade-out dispatch assembly confirms ordered stored-bias equality to0.5 selects the low index bit; implementation remains pending. Inventory81/170;89 missing. Global registry/game integration and wider SDK migration incomplete. No game DLL deployment.

Random alpha fade-out implemented with all eight native dispatch variants, ordered bias equality selection, zero-min randomized epsilon correction, quantized random exponent and signed initial-alpha behavior. Both particle suites pass with 4800 three-update cases. Native 144-byte layout (including member-function pointer) matches; six fresh artifacts hashed in evidence/particle-random-fadeout-validation.json. Inventory 82/170; 88 missing. Nonfinite duration/exponent coverage, global registration and game integration remain pending. No game DLL deployment or additional platform claim.

Combined Alpha Fade and Decay implemented with native interval normalization, fade-out precedence on overlap, unchanged alpha outside intervals and lifetime-based ordered kill records. Both suites pass with 288 three-update cases. Native 112-byte layout matches; six fresh artifacts verified in evidence/particle-fade-decay-validation.json. Tracer variant schema/layout/kernel captured but implementation pending. Inventory 83/170; 87 missing. Global registry/game integration remain pending. No game DLL deployment.

Tracer Alpha Fade and Decay implemented. Native lifetime crossing adjusts endpoint/trail, postponing removal until the previous frame has expired. Assembly confirms position/previous/trail base pointers are reloaded every block, so those writes target the first four lanes; source documents and preserves this behavior. Both suites pass with 864 three-update cases. Native 112-byte layout matches; six fresh artifacts verified in evidence/particle-tracer-decay-validation.json. Inventory 84/170; 86 missing. Global registry/game integration and wider SDK migration remain incomplete. No game DLL deployment.

Direction and control-point-relative 2D orientation operators implemented with native XY normalization, radians conversion, half-turn offset, spin interpolation and strength independence. Both suites pass with 288 three-update cases. Native 100/104-byte layouts match; six fresh artifacts verified in evidence/particle-orientation-validation.json. Inventory 86/170; 84 missing. Nonfinite/overflow inputs, exact cross-platform CRT atan2 parity and global/game integration remain unverified. No game DLL deployment.

Simple scalar/vector oscillation operators implemented using native period-two approximate sine, SIMD time, timestep/strength accumulation and attribute-specific clamps. Both suites pass with 486 two-update cases. Native 144/124-byte layouts match; six fresh artifacts verified in evidence/particle-simple-oscillation-validation.json. Inventory 88/170; 82 missing. Randomized oscillation, nonfinite/large phase coverage and global/game integration remain pending. No game DLL deployment.

Random scalar/vector oscillation investigation captured native layouts (136/168), schemas and kernels. Separate proportional phase/window flags, scalar frequency/rate sample offsets0/1, vector offsets8/12/15 and3/7/9, window offsets11/12 and alpha-only scalar clamp are identified. Vector accelerator byte is absent from schema and not observed in kernel; assembly verification remains. See evidence/particle-random-oscillation-investigation.json. Implementations not counted; inventory remains88/170. No game DLL deployment.

Random scalar oscillation implemented with separate proportional phase/window settings, native sample offsets, alpha-only clamps and approximate sine accumulation. Both suites pass with 3240 three-update cases. Native 136-byte layout matches; six fresh artifacts verified in evidence/particle-random-scalar-oscillation-validation.json. Inventory 89/170; 81 missing. Random vector oscillation and global/game integration remain pending. No game DLL deployment.

Random vector oscillation implemented with native per-axis sample offsets, separate phase/window settings and tint-only clamp verified at assembly105f9fdf. Accelerator byte retained for layout, absent from schema/kernel accesses. Both suites pass with 2592 three-update cases. Native168-byte layout matches; six fresh artifacts verified in evidence/particle-random-vector-oscillation-validation.json. Inventory90/170;80 missing. Global registration/game integration remain pending. No game DLL deployment.

Control-point movement damping implemented from native schema/layout/kernel and powf call assembly. Uses distance/range power to blend current toward previous position, then operator strength; previous position unchanged. Both suites pass with576 two-update cases. Native100-byte layout matches; six fresh artifacts verified in evidence/particle-dampen-cp-validation.json. Inventory91/170;79 missing. Fractional/negative/nonfinite parameters and global/game integration remain pending. No game DLL deployment.

CP damping edge coverage expanded to1440 two-update cases: fractional/negative exponents, NaN/infinite ranges and nonfinite resulting positions. Fixed mask query to native low-byte semantics before initialization, removing invalid-shift risk. Both suites pass; native layout remains matched; six fresh artifacts verified in evidence/particle-dampen-cp-edge-validation.json. Inventory unchanged91/170. No game DLL deployment.

Position-lock research: captured native C_OP_PositionLock layout (136 bytes), context (60 bytes), complete PDB-sized Operate assembly and DMX schema. Evidence: evidence/particle-position-lock-investigation.json. Rotation and translation paths retain previous transform/position; native fade timing uses the SIMD random context, not stable particle-ID sampling. Implementation and behavior tests remain pending. Inventory remains 91/170. No game binaries rebuilt or deployed.

Position-lock implementation update: C_OP_PositionLock now source-built with native 136-byte field layout and 60-byte history context, native schema, translation/rotation branches, birth weighting, SIMD random fade timing and distance bias. Initial 72-case/three-update matrix passes alongside particle parsing. Six library/test outputs verified newer than build start and SHA-256 recorded in evidence/particle-position-lock-validation.json. Layout checked against native PDB. Inventory now 92/170 source registrations; this is not full behavior parity. Changing rotation, randomized fade ranges, nonfinite/stride edges and game integration remain unverified. No game DLLs built or deployed.

Position-lock extended validation: 576 cases, three moving updates and three stationary rechecks per case now pass, covering actual 90-degree control-point rotation, fixed/random fade timing, exponent 1/2, distance/strength combinations and padded lanes. Independent scalar random stream validates exact sample consumption including stationary early returns. Fresh test EXE/PDB verified; library and parsing binaries match prior verified hashes. Evidence: evidence/particle-position-lock-extended-validation.json. Origin sentinel transitions, nonfinite/stride edge cases and game integration remain. No game DLL rebuild/deployment.

Position-lock origin/stride validation: 24 cases with eight successive updates pass for origin resets, entering/leaving zero-position history, stationary nonzero frames and shared creation/lifetime arrays (strides verified zero). Both particle suites pass; fresh test EXE/PDB and unchanged library/parsing hashes verified. Evidence: evidence/particle-position-lock-origin-validation.json. Nonfinite/degenerate values and global integration remain; inventory 92/170.

Bone-lock implementation: native C_OP_LockToBone (228 bytes) now source-built with hitbox history motion, native schema, birth weighting and conditional strength/fade behavior. Native PDB layout matches. 243 cases with two updates each pass, plus particle parsing; six fresh library/test artifacts timestamped and hashed in evidence/particle-bone-lock-validation.json. Captured native schema/decompile/assembly under particle-bone-lock evidence. Custom hitbox-set query dispatch, nonfinite cases and global integration remain. No game DLL changes.

CP-distance native research captured for scalar output (260 bytes) and CP output (264 bytes): PDB layouts, full assembly, decompilation and schemas. Both shortened LOS traces normalize the absolute destination vector (confirmed assembly), not endpoint minus start; preserve this native behavior. CP output runs before emitters and ignores strength. Implementation pending; evidence/particle-cp-distance-investigation.json records requirements. Inventory remains 93/170.

CP-distance operators implemented: scalar (260 bytes) and CP output (264 bytes), with native schemas and shortened LOS endpoint behavior. Both native layouts match. 1296 cases/two updates pass plus parsing suite, including trace arguments, alpha output clamps, initial/current multiplication, component preservation and strength behavior. Six fresh library/test outputs timestamped and hashed: evidence/particle-cp-distance-validation.json. Equal/reversed/nonfinite ranges, index clamps and custom collision-name dispatch remain to validate before global integration. No game DLL rebuild/deployment.

CP-distance range validation expanded to 9072 cases/two updates: reversed/equal input ranges, NaN lower bound, infinite upper bound and equal-infinite bounds pass across the LOS/scaling matrix. Native assembly confirms equal-range unordered comparisons select the lower output, while unequal-range NaNs propagate. Both suites pass; fresh test EXE/PDB and unchanged prior library/parsing hashes verified. Evidence: evidence/particle-cp-distance-ranges-validation.json. Other nonfinite inputs, CP clamps/custom group dispatch and integration remain. No game DLL changes.

CP-distance configuration validation: 512 cases pass for start/end/output point clamping, output component clamping, masks, aliasing and named collision-group dispatch. Fixture records names and allows a configurable return group; tests verify the exact name and returned -37 group reach the query. Both particle suites pass. Fresh test EXE/PDB and unchanged library/parsing hashes verified in evidence/particle-cp-distance-config-validation.json. No game DLL changes; inventory 95/170.

CP-percentage research captured: native scalar/vector layouts (120/136 bytes), schemas, decompilation and PDB-sized assembly. Scalar uses SIMD blocks, ignores strength, preserves radial two-division formula with FLT_EPSILON, and substitutes denominator 1 for equal input bounds. Nonradial helper resolves to FourVectors::CalcClosestPointOnLineSIMD. Vector-kernel review and implementation pending; evidence/particle-cp-percentage-investigation.json. Inventory remains 95/170; no game binary changes.

CP-percentage scalar/vector operators implemented with native layouts 120/136 bytes. Both modes preserve SIMD block writes, ignored strength, two radial divisions, equal-bound denominator 1 and inclusive active masks. 576 cases/two updates pass plus parsing suite. Native projection helper assembly confirms existing geometry ordering. Both PDB field layouts match; six fresh library/test outputs hashed in evidence/particle-cp-percentage-validation.json. Coincident/nonfinite/aliasing, alpha/clamp edges and integration remain. No game DLL changes.

CP-percentage edge validation expanded to 1728 cases/two updates: coincident CPs, NaN and signed-infinite particle positions, active masks and repeated initial/current scaling pass in scalar/vector radial/line modes. Both particle suites pass; fresh test EXE/PDB and unchanged library/parsing hashes verified in evidence/particle-cp-percentage-edge-validation.json. Output/position aliasing, alpha/CP clamp boundaries and nonfinite CP/bounds remain. Inventory 97/170; no game DLL changes.

CP-percentage alias/alpha validation: 144 cases/three updates pass for vector output to XYZ (input alias), dynamic radial/line recalculation and alpha/alpha2 endpoint clamps before initial/current scaling. Active gating, zero strength and padded writes included. Both suites pass; fresh test EXE/PDB and unchanged library/parsing hashes verified in evidence/particle-cp-percentage-alias-validation.json. CP clamps and nonfinite CP/bounds remain; inventory 97/170. No game DLL changes.

Distance-to-CP native research captured: C_OP_DistanceToCP layout (260 bytes), schema, full assembly and decompile. Active distance gate precedes LOS tracing; trace shortening normalizes absolute particle position. Initial/current scaling followed by strength blend, active-only writes and alpha output clamps confirmed. Implementation pending; evidence/particle-distance-to-cp-investigation.json. Inventory 97/170; no game DLL changes.

Distance-to-CP source implemented with native layout/schema, inclusive pre-trace range gating and native absolute-position shortened traces. 2592 cases/two updates pass plus parsing suite; trace counts/order/arguments, obstruction scaling, alpha clamp, initial/current scaling and strength checked. Native 260-byte PDB layout matches; six fresh outputs timestamped and hashed in evidence/particle-distance-to-cp-validation.json. Range/nonfinite/clamp/custom-group edges and integration remain. No game DLL changes.

Distance-to-CP range matrix expanded to 12960 cases/two updates, covering reversed/equal/NaN/infinite bounds across LOS/scaling/strength cases. Tests validate trace counts and pre-obstruction gating, including rejection by reversed/NaN active ranges. Both suites pass; fresh test EXE/PDB and unchanged library/parsing hashes verified in evidence/particle-distance-to-cp-ranges-validation.json. Nonfinite positions/settings, CP clamps/custom group dispatch and integration remain. Inventory 98/170; no game DLL changes.

CP placement operators implemented: Set Control Point To Player (108 bytes) and Set Control Point To Particles' Center (104 bytes). Native PDB field layouts match. Tests cover 192 cases with three updates each: CP index clamps, empty/nonempty systems, ignored strength, offsets, changed bounds/player position, eye orientation and near-up flattening exception. Fixture explicitly allocates destination CP storage via a consuming read declaration. Both particle suites pass; six freshly linked library/test artifacts timestamped and hashed in evidence/particle-cp-placement-validation.json. Inventory 100/170; 70 missing. Degenerate/nonfinite eyes, global registry and game integration remain pending. No game DLL deployment or additional platform claim.

Bounds-volume operator implemented: C_OP_RemapBoundingVolumetoCP (108 bytes) matches native schema/layout, ordered volume multiplication, float-rounded one-third exponent, negative-output disable and strength-independent output. 360 cases with two updates pass, including reversed/zero/negative/nonfinite bounds, equal/reversed/nonfinite ranges and empty systems. Both particle suites pass; six fresh artifacts timestamped/hashed in evidence/particle-volume-cp-validation.json. Inventory 101/170; 69 missing. Model-volume investigation found by-value OBBox query and uninitialized local reads in development binary; preserved evidence and documented unresolved behavior in particle-volume-cp-investigation.json rather than implementing undefined reads. Global registry/game integration remain pending; no game DLL deployment.

Average-scalar-to-CP operator implemented: native 112-byte layout/schema matches, sequential active-particle float sum, zero-count NaN behavior, shared/per-particle strides and strength-independent output. 576 cases with three updates pass, including CP 0/1/63, scalar fields 3/7/16, partial blocks, empty systems and equal/reversed/NaN ranges. Both particle suites pass; six freshly linked artifacts timestamped and hashed in evidence/particle-average-cp-validation.json. Inventory 102/170; 68 missing. Nonfinite attribute values, explicit child propagation, global registry and game integration remain pending. No game DLL deployment.

CP-direction-to-vector operator implemented: native 100-byte layout/schema matches; forward direction times scale copied into padded vector blocks, ignoring strength and without normalization. 432 cases with three updates pass, covering CP 0/1/63, vector fields XYZ/tint/normal, signed/zero scale, changing orientation, partial blocks and empty-system safety. Both particle suites pass; six fresh artifacts timestamped and hashed in evidence/particle-cp-direction-validation.json. Inventory 103/170; 67 missing. Nonfinite scale, global registry and game integration remain pending. No game DLL deployment.

CP-to-scalar implemented from native schema/layout/assembly: 128-byte layout matches, clamped input component, creation-time gating with unordered comparisons and -1 bypass, alpha endpoint clamp, initial/current multiplication and native integer truncation. 1536 cases with three updates pass (including NaN creation and per-particle initial ID storage). Both particle suites pass; six fresh artifacts timestamped/hashed in evidence/particle-cp-remap-validation.json. Native CP-to-vector evidence captured, but implementation remains pending pending positional/acceleration review. Inventory 104/170; 66 missing. Scalar range extremes/nonfinite mapped conversion, global registry and game integration remain pending. No game DLL deployment.

CP-to-vector implemented: native 164-byte layout/schema matches. Assembly confirms local output limits use VectorRotate (not translation), current X scales all components, mask0xc100c0 clamps to unit range, and positional/acceleration branches update previous position with native ordering. 3456 cases with two updates pass across initial/current/offset/acceleration combinations, local rotation, creation gates, XYZ/PREV_XYZ/tint, aliasing, signed/zero dt, empty systems and ignored strength. Both particle suites pass; six fresh artifacts timestamped/hashed in evidence/particle-cp-vector-validation.json. Inventory 105/170; 65 missing. Equal/reversed input ranges, nonfinite values, global registry and game integration remain pending. No game DLL deployment.

CP-velocity-to-vector implemented: native 104-byte layout/schema matches; current-minus-previous CP, optional normalization, double-precision scale/previous-dt with 1e-20 floor and unordered NaN preservation, padded output and ignored strength. 864 cases with three updates pass for CP0/63, XYZ/tint, signed/zero scale, zero/negative/tiny/normal/infinite/NaN previous dt, stationary and moving CPs. Both particle suites pass; six fresh artifacts timestamped/hashed in evidence/particle-cp-velocity-vector-validation.json. Inventory 106/170; 64 missing. Nonfinite position/scale, global registry and game integration remain pending. No game DLL deployment.

CP-speed-to-CP implemented: native 116-byte layout/schema matches; ordered distance length divided directly by previous dt, component preservation, negative-output and input/output-alias disable, ignored strength. 720 cases with three updates pass across all output axes, equal/reversed/normal ranges, empty systems and negative/zero/normal/infinite/NaN previous dt. Both particle suites pass; six fresh artifacts timestamped/hashed in evidence/particle-cp-speed-validation.json. Native particle-speed SIMD operator research captured under particle-speed-remap; implementation pending. Inventory 107/170; 63 missing. Nonfinite CP/range/output values, global registry and game integration remain pending. No game DLL deployment.

Particle-speed-to-scalar implemented: native 112-byte layout/schema matches; input limits floor at .001 preserving NaN, ordered SIMD length/current dt, equal-range denominator1, native min/max NaN behavior, alpha endpoint clamp, initial/current scaling and strength blend. 2304 cases with two updates pass across shared/per-particle position storage, padded lanes, empty systems, reversed/equal/NaN ranges and signed/zero/NaN dt. Both particle suites pass; six fresh artifacts timestamped/hashed in evidence/particle-speed-validation.json. Inventory 108/170; 62 missing. Nonfinite positions/outputs, global registry and game integration remain pending. No game DLL deployment.

Direction-to-CP vector operator implemented with native 120-byte layout/schema. Dev Windows, dev Linux and RTTI-resolved retail Windows confirm an uninitialized stack accumulator in the non-normalized branch. Intentional repair: independent particle-minus-CP direction per block rather than undefined stack reads/cross-block accumulation; not a bitwise parity claim. Native normalized SIMD math, axis rotation, scaling, padded writes and ignored strength preserved. 576 cases with two updates pass, including XYZ aliasing, signed rotation/scale and coincident-point NaNs. Both suites pass; six fresh artifacts timestamped/hashed in evidence/particle-direction-to-cp-validation.json. Evidence and deviation in particle-direction-to-cp-investigation.json. Inventory 109/170; 61 missing. Non-unit axes/nonfinite input coverage, global registry and gameplay integration remain pending. No game DLL deployment.

Dot-product-to-scalar implemented: native 120-byte layout/schema matches; CP forward dot, optional epsilon/refined-rsqrt particle velocity eligibility, inclusive active range, alpha endpoint clamp, initial/current scaling and integer truncation. Assembly confirms velocity affects eligibility only; saved CP dot is still remapped. 3456 cases with two updates pass across velocity/CP gating, equal/reversed ranges, three CP directions, empty/active systems and ignored strength. Both suites pass; six fresh artifacts timestamped/hashed in evidence/particle-dot-remap-validation.json. Inventory 110/170; 60 missing. Nonfinite/boundary precision coverage, global registry and gameplay integration remain pending. No game DLL deployment.

Sequential-vector-difference remap implemented: native 116-byte layout/schema matches; vec3_invalid sentinel, retained anchor across active-range rejection, alpha output clamp, current-output scaling despite initial-range label, optional multiplicative previous-particle update and ignored strength. 1152 cases with two updates pass across shared/per-particle vectors, sentinel resets, empty/one/multiple particles, reversed/equal ranges and repeated previous writes. Both suites pass; six fresh artifacts timestamped/hashed in evidence/particle-sequential-difference-validation.json. Inventory 111/170; 59 missing. Aliased input/output and nonfinite cases, global registry and gameplay integration remain pending. No game DLL deployment.

CP orientation native research captured for C_OP_SetCPOrientationToDirection (96 bytes) and C_OP_SetControlPointRotation (112 bytes): PDB layouts, DMX schema, assembly and targeted decompilation. Direction uses normalized current-minus-previous CP motion and VectorVectors. Rotation normalizes axis, optionally rotates it by local CP, concatenates destination transform then axis rotation, and round-trips through quaternion before assigning orientation. Scheduling and CP masks captured. Source implementation/tests pending; collection offset 0x34 time-field mapping must be confirmed. Inventory remains 111/170; no game DLL changes. Evidence: particle-cp-orientation-investigation.json.

CP orientation pair implemented: native 96/112-byte layouts and all field offsets match. PDB confirms rotation time is m_flDt at 0x34. Preserves movement-derived basis, normalized axis, local VectorRotate, destination-first concatenation and quaternion round-trip. 128 cases with three updates pass, including empty systems, CP0/63, ignored strength, stationary/directional motion, local axes and signed/zero time and rates. Both particle suites pass; six fresh library/test artifacts timestamped and hashed in particle-cp-orientation-validation.json. Inventory 113/170; 57 missing. Nonfinite/malformed axes, arbitrary initial orientation, local/destination alias and global/game integration remain pending. No game DLL deployment.

CP rotation composition validation expanded: 324 cases with four updates pass against an independent double-precision Rodrigues/matrix oracle. Covers compound initial orientation, all three normalized axes, separate/absent/aliased local CP, signed/zero rate and dt, empty systems, ignored strength and unchanged position. Both particle suites pass; fresh initialization EXE/PDB timestamps/hashes verified, library/parsing artifacts unchanged. Evidence: particle-cp-rotation-composition-validation.json. Inventory remains 113/170. Nonfinite/malformed axes and global/game integration remain pending. No game DLL deployment.

CP offset-to-percentage implemented: native 136-byte layout/schema matches. Preserves radial double division with FLT_EPSILON, line projection, optional distance-scaled offset, remap/bias, CP clamps and native omission of input CP in read mask. 288 cases with four updates pass across radial/line modes, offset scaling, bias, equal/reversed ranges, output/offset alias, empty systems and ignored strength. Both suites pass; six fresh library/test artifacts timestamped/hashed in particle-cp-offset-validation.json. Inventory 114/170; 56 missing. Coincident/nonfinite values, CP clamp/storage edge and global/game integration remain pending. No game DLL deployment.

Duration stop/restart research captured: native layouts 104/112, schemas, method assembly/decompilation and lifecycle dependencies. PDB confirms guard is m_bEmissionStopped at 0x55 (not end-cap flag). Stop uses strict time threshold and StopEmission(false,destroy,true,endCap); restart uses 8-byte randomized context and optional direct-child group selection. Collection StopEmission/Restart source definitions are missing; captured their native child/end-cap/emitter/initializer dispatch and field offsets before integration. Next implement lifecycle dependencies, resolving pending-restart/StartEmission helpers and wake-time constant. Inventory unchanged 114/170; no game DLL changes. Evidence: particle-duration-investigation.json.

Collection StartEmission/StopEmission implemented from native lifecycle evidence. Preserves emitter contexts/flags, dormant/emission state, optional particle removal, 10-second wake extension, definition sleep deadlines, ordinary-child recursion and designated end-cap start at time zero. 32 parent/two-child cases plus no-definition no-op pass; both particle suites pass. Six fresh library/test artifacts timestamped/hashed in particle-emission-lifecycle-validation.json. Restart/RunRestartedEmitters and duration operators remain pending, alongside nested/multiple-emitter edge validation and game integration. Built-in inventory unchanged 114/170; no game DLL deployment.

Modern project entry point: tools/build.py now uses the windows-x86 CMake preset, replacing its VPC /2013 generation and direct legacy MSBuild path. Preserves target/configuration selection, optional SDK/toolset, fast-dev and rebuild; records DLL/PDB timestamps/hashes and rejects stale rebuild outputs. Deployment is separate. Generate-only succeeded and generated project toolsets were audited as v143 in modern-project-regeneration.json. Historical src projects remain pending final cleanup; editor opening and full rebuild were not performed in this step. User-requested final source cleanup must remove redundant migration commentary while retaining useful code explanations and source notices.
