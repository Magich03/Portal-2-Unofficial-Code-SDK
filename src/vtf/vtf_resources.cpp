#include "vtf_resources.h"
#include <algorithm>
#include <climits>
#include <cstring>
#include <new>

void *CVTFResources::SetResourceData(uint32 type, const void *data, size_t size)
{
    type &= ~RSRCF_MASK;
    auto it = std::lower_bound(m_entries.begin(), m_entries.end(), type,
        [](const Entry &entry, uint32 key) { return entry.type < key; });
    const bool exists = it != m_entries.end() && it->type == type;
    if (!size)
    {
        if (exists) m_entries.erase(it);
        return nullptr;
    }
    if (size > INT_MAX) return nullptr;
    try
    {
        // Input may refer to this dictionary, including an inline value moved
        // by insertion or a block that is being resized.
        std::vector<uint8> input;
        if (data) input.assign(static_cast<const uint8 *>(data), static_cast<const uint8 *>(data) + size);
        std::vector<uint8> allocation;
        if (size != 4 && (!exists || it->bytes.size() < size)) allocation.resize(size);
        if (!exists)
        {
            Entry entry;
            entry.type = type;
            it = m_entries.insert(it, std::move(entry));
        }
        it->isInline = size == 4;
        it->size = size;
        if (it->isInline)
        {
            if (data) memcpy(&it->inlineData, input.data(), 4);
            return &it->inlineData;
        }
        if (!allocation.empty()) it->bytes.swap(allocation);
        if (data) memcpy(it->bytes.data(), input.data(), size);
        return it->bytes.data();
    }
    catch (const std::bad_alloc &) { return nullptr; }
}

void *CVTFResources::GetResourceData(uint32 type, size_t *size) const
{
    type &= ~RSRCF_MASK;
    const auto it = std::lower_bound(m_entries.begin(), m_entries.end(), type,
        [](const Entry &entry, uint32 key) { return entry.type < key; });
    if (it == m_entries.end() || it->type != type)
    {
        if (size) *size = 0;
        return nullptr;
    }
    if (size) *size = it->size;
    if (it->isInline) return const_cast<uint32 *>(&it->inlineData);
    return const_cast<uint8 *>(it->bytes.data());
}

bool CVTFResources::HasResourceEntry(uint32 type) const
{
    // Unlike Get/SetResourceData, the native presence query takes a bare ID.
    const auto it = std::lower_bound(m_entries.begin(), m_entries.end(), type,
        [](const Entry &entry, uint32 key) { return entry.type < key; });
    return it != m_entries.end() && it->type == type;
}

unsigned CVTFResources::GetResourceTypes(uint32 *types, int capacity) const
{
    if (types && capacity > 0)
        for (size_t i = 0; i < m_entries.size() && i < static_cast<unsigned>(capacity); ++i) types[i] = m_entries[i].type;
    return static_cast<unsigned>(m_entries.size());
}
