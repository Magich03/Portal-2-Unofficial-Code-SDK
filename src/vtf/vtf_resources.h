#ifndef VTF_RESOURCES_H
#define VTF_RESOURCES_H
#include "vtf/vtf.h"
#include <vector>

// Sorted resource dictionary owned by the native texture implementation.
class CVTFResources
{
public:
    void *SetResourceData(uint32 type, const void *data, size_t size);
    void *GetResourceData(uint32 type, size_t *size) const;
    bool HasResourceEntry(uint32 type) const;
    unsigned GetResourceTypes(uint32 *types, int capacity) const;
    void Clear() { m_entries.clear(); }
private:
    struct Entry
    {
        uint32 type = 0;
        uint32 inlineData = 0;
        bool isInline = false;
        size_t size = 0;
        std::vector<uint8> bytes;
    };
    std::vector<Entry> m_entries;
};
#endif
