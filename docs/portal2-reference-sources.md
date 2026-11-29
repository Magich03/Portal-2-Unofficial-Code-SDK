# User-supplied Portal 2 sources

The user authorized using these local trees on 2026-11-06:

- `D:\Stuff\source-sdk-portal2-private`
- `D:\Stuff\stdshaders_portal2\stdshaders`

`tools/import_portal2_reference.py` imports source files into
`src/third_party/portal2-reference`, preserving their original bytes and notices.
It records SHA-256 hashes and comparisons with working source files in
`evidence/user-portal2-source-import.json`. The originals are never edited.
Archives, binary libraries, executables, compiled shaders and other non-source
files are excluded. Supplied build scripts are reference material, not executed.
No upstream revision or separate license document was found during inspection;
this snapshot records local provenance, not a claim of an official SDK release.

All 468 files in the separate shader directory match the SDK's
`materialsystem/stdshaders` directory byte for byte. Only one source copy is
imported. The supplied `public/iprediction.h` also exactly matches our current
verified native header. Other important headers, including `cdll_int.h`,
`engine/ivmodelrender.h`, `materialsystem/imaterialsystem.h`, and
`shaderapi/ishaderdynamic.h`, differ and require individual ABI review.

This is reference input for the SDK migration, not an additional engine build.
The tree contains material-system implementation files, but no top-level tier1,
tier2, tier3, mathlib or vgui2 implementation directories. It therefore does not
by itself supply every remaining SDK library implementation.

Use these declarations and implementations in subsequent migrations, checking
compiled layouts against development symbols and retail differences before
removing each adapter. Merge game changes individually to preserve the campaign
fixes. Shader compilation needs its own build/toolchain validation; importing
shader source does not establish that a replacement shader DLL works.

The reference directory is not added to compiler include paths or game targets.
No working game sources, generated adapters, or installed DLLs are replaced by
the import. A later integration must build, validate fresh output timestamps and
hashes, and stage only into the isolated test mod.
