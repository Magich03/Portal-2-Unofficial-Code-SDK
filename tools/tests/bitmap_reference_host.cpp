// Test host for archive-only bitmap oracles. These tests exercise memory-only
// operations; linked but unused file-loading entry points require this global.
class IFileSystem;
IFileSystem *g_pFullFileSystem = nullptr;
