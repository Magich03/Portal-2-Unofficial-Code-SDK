// Bounds-checked PSD image resources and IPTC file-info lookup.
#include "bitmap/psd.h"
#include "tier1/utlbuffer.h"
#include <cstdint>
#include <cstring>
namespace {
unsigned BE16(const unsigned char *p) { return (unsigned(p[0]) << 8) | p[1]; }
std::uint32_t BE32(const unsigned char *p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (unsigned(p[2]) << 8) | p[3];
}
}
PSDImageResources PSDGetImageResources(CUtlBuffer &buffer)
{
    if (!buffer.IsValid() || buffer.GetBytesRemaining() < 30) return PSDImageResources(0, nullptr);
    const auto *data = static_cast<const unsigned char *>(buffer.PeekGet());
    const unsigned available = unsigned(buffer.GetBytesRemaining());
    const unsigned colorSize = BE32(data + 26);
    if (colorSize > available - 30 || available - 30 - colorSize < 4) return PSDImageResources(0, nullptr);
    const unsigned offset = 34 + colorSize, size = BE32(data + 30 + colorSize);
    if (size > available - offset) return PSDImageResources(0, nullptr);
    return PSDImageResources(size, data + offset);
}
PSDImageResources::ResElement PSDImageResources::FindElement(Resource requested) const
{
    ResElement missing = {};
    if (!m_pvBuffer) return missing;
    unsigned offset = 0;
    while (m_numBytes - offset >= 7) {
        const auto *p = m_pvBuffer + offset;
        if (std::memcmp(p, "8BIM", 4)) return missing;
        const unsigned type = BE16(p + 4);
        const unsigned nameBytes = (unsigned(p[6]) + 2) & ~1u;
        if (nameBytes > m_numBytes - offset - 6) return missing;
        offset += 6 + nameBytes;
        if (m_numBytes - offset < 4) return missing;
        const unsigned size = BE32(m_pvBuffer + offset); offset += 4;
        if (size > m_numBytes - offset) return missing;
        if (type == unsigned(requested)) {
            // Public API cannot represent resource payloads larger than 64 KiB.
            if (size > 65535) return missing;
            ResElement result = {}; result.m_eType = requested;
            result.m_numBytes = static_cast<unsigned short>(size); result.m_pvData = m_pvBuffer + offset;
            return result;
        }
        offset += size;
        if (size & 1) { if (offset == m_numBytes) return missing; ++offset; }
    }
    return missing;
}
PSDResFileInfo::ResFileInfoElement PSDResFileInfo::FindElement(ResFileInfo requested) const
{
    ResFileInfoElement missing = {};
    if (!m_res.m_pvData) return missing;
    unsigned offset = 0;
    while (m_res.m_numBytes - offset >= 5) {
        const auto *p = m_res.m_pvData + offset;
        const unsigned size = BE16(p + 3); offset += 5;
        if (size > m_res.m_numBytes - offset) return missing;
        if (BE16(p) == 0x1c02 && p[2] == unsigned(requested)) {
            ResFileInfoElement result = {}; result.m_eType = requested;
            result.m_numBytes = static_cast<unsigned short>(size); result.m_pvData = m_res.m_pvData + offset;
            return result;
        }
        offset += size;
    }
    return missing;
}
