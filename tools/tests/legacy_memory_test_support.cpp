#include <cstring>
#include <cassert>

// Standalone geometry test support only (reference and source polyhedron).
// CUtlVector helpers reference this tier1 entry point. Supply the real memory
// move operation without loading a mismatched legacy tier1/debug tier0 pair.
// This file supplies no geometry behavior and is not linked into SDK outputs.
void _V_memmove(void *destination, const void *source, int count)
{
    assert(count >= 0);
    std::memmove(destination, source, static_cast<size_t>(count));
}
