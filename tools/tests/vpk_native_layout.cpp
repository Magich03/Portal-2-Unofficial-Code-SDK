// Compile the native declaration independently of game headers and adapters.
#include <stdio.h>
#include "vpklib/packedstore.h"

static_assert(sizeof(CPackedStore) == 10948, "Portal 2 Win32 packed-store layout");
static_assert(sizeof(CPackedStoreFileHandle) == 36, "Portal 2 Win32 file handle");
static_assert(sizeof(FileHandleTracker_t) == 20, "Portal 2 Win32 file tracker");

// Keep complete types in the compiler PDB for member-by-member DIA validation.
CPackedStore *Portal2PackedStoreLayout(CPackedStore *store) { return store; }
CPackedStoreFileHandle *Portal2PackedHandleLayout(CPackedStoreFileHandle *file) { return file; }
FileHandleTracker_t *Portal2PackedTrackerLayout(FileHandleTracker_t *tracker) { return tracker; }
