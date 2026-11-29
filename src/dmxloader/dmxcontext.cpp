// DMX uses one process-local arena; Begin/End are not a nesting counter.
#include "tier0/platform.h"
#include "dmxloader/dmxloader.h"
#include "tier1/memstack.h"
namespace {
constexpr unsigned kArenaBytes = 2u * 1024u * 1024u;
CMemoryStack arena;
bool initialized = false;
bool active = false;
}
void BeginDMXContext() {
    if (!initialized) initialized = arena.Init(kArenaBytes, 0, 0, 4);
    active = initialized;
}
void EndDMXContext(bool decommit) {
    active = false;
    if (initialized) arena.FreeAll(decommit);
}
void DecommitDMXMemory() {
    if (initialized) arena.FreeAll(true);
}
void *DMXAlloc(size_t bytes) {
    // Reject oversized requests before alignment arithmetic can wrap.
    if (!active || bytes > kArenaBytes) return nullptr;
    return arena.Alloc(static_cast<unsigned>(bytes));
}
