// Portal 2 PSD header queries. These functions preserve the input cursor.
#include "bitmap/psd.h"
#include "tier1/utlbuffer.h"
#include <cstdint>
#include <cstring>

namespace {
unsigned ReadBE16(const unsigned char *p)
{
    return (unsigned(p[0]) << 8) | p[1];
}
int ReadDimension(const unsigned char *p)
{
    const std::uint32_t value = (std::uint32_t(p[0]) << 24) |
        (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3];
    int result;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}
bool ReadHeader(CUtlBuffer &buffer, unsigned char (&header)[26])
{
    if (!buffer.IsValid() || buffer.GetBytesRemaining() < sizeof(header))
        return false;
    const int cursor = buffer.TellGet();
    buffer.Get(header, sizeof(header));
    buffer.SeekGet(CUtlBuffer::SEEK_HEAD, cursor);
    // Header queries validate signature, version and depth only. Image decoding
    // must separately validate dimensions, channel count and color mode.
    return std::memcmp(header, "8BPS", 4) == 0 &&
        ReadBE16(header + 4) == 1 && ReadBE16(header + 22) == 8;
}
}

bool IsPSDFile(CUtlBuffer &buffer)
{
    unsigned char header[26];
    return ReadHeader(buffer, header);
}

bool PSDGetInfo(CUtlBuffer &buffer, int *width, int *height,
    ImageFormat *format, float *gamma)
{
    unsigned char header[26];
    if (!ReadHeader(buffer, header))
        return false;
    *width = ReadDimension(header + 18);
    *height = ReadDimension(header + 14);
    *format = ReadBE16(header + 12) == 3 ? IMAGE_FORMAT_RGB888 : IMAGE_FORMAT_RGBA8888;
    *gamma = 2.2f;
    return true;
}
