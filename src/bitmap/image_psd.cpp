// PSD composite-image decoding into native Portal 2 Bitmap_t storage.
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
#include <limits>
#include "bitmap/bitmap.h"
#include "bitmap/psd.h"
#include "tier1/utlbuffer.h"
namespace {
unsigned BE16(const unsigned char *p) { return (unsigned(p[0]) << 8) | p[1]; }
std::uint32_t BE32(const unsigned char *p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (unsigned(p[2]) << 8) | p[3];
}
bool Read(CUtlBuffer &b, void *out, int count) {
    if (!b.IsValid() || count < 0 || b.GetBytesRemaining() < count) return false;
    b.Get(out, count); return b.IsValid();
}
bool Section(CUtlBuffer &b, const unsigned char *&data, unsigned &size) {
    unsigned char length[4]; if (!Read(b, length, 4)) return false;
    size = BE32(length);
    if (size > unsigned(b.GetBytesRemaining())) return false;
    data = static_cast<const unsigned char *>(b.PeekGet());
    b.SeekGet(CUtlBuffer::SEEK_CURRENT, int(size)); return true;
}
}
bool PSDReadFileRGBA8888(CUtlBuffer &b, Bitmap_t &bitmap)
{
    unsigned char header[26];
    if (!Read(b, header, 26) || std::memcmp(header, "8BPS", 4) || BE16(header + 4) != 1 || BE16(header + 22) != 8) return false;
    const unsigned channels = BE16(header + 12), mode = BE16(header + 24);
    const unsigned width = BE32(header + 18), height = BE32(header + 14);
    if ((mode == 1 || mode == 2) ? (channels != 1 && channels != 2) :
        mode == 3 ? channels < 3 : mode == 4 ? channels < 4 : true) return false;
    const std::uint64_t pixels = std::uint64_t(width) * height;
    if (!width || !height || pixels > std::numeric_limits<int>::max() / 4) return false;
    const unsigned char *palette, *ignored; unsigned paletteSize, ignoredSize;
    if (!Section(b, palette, paletteSize) || !Section(b, ignored, ignoredSize) || !Section(b, ignored, ignoredSize)) return false;
    if (mode == 2 && paletteSize < 768) return false;
    unsigned char compressionBytes[2]; if (!Read(b, compressionBytes, 2)) return false;
    const unsigned compression = BE16(compressionBytes);
    if (compression > 1) return false;
    // The reference consumes four color planes at most, plus CMYK transparency.
    const unsigned usedChannels = mode == 4 && channels > 4 ? 5 : (std::min)(channels, 4u);
    std::vector<unsigned> rowSizes;
    if (compression) {
        const std::uint64_t count = std::uint64_t(channels) * height;
        if (count * 2 > unsigned(b.GetBytesRemaining())) return false;
        rowSizes.resize(usedChannels * height);
        for (std::uint64_t i = 0; i < count; ++i) {
            unsigned char bytes[2]; if (!Read(b, bytes, 2)) return false;
            if (i < rowSizes.size()) rowSizes[size_t(i)] = BE16(bytes);
        }
        std::uint64_t required = 0; for (auto size : rowSizes) required += size;
        if (required > unsigned(b.GetBytesRemaining())) return false;
    } else if (pixels * usedChannels > unsigned(b.GetBytesRemaining())) return false;
    std::vector<unsigned char> planes(size_t(pixels) * usedChannels);
    for (unsigned c = 0; c < usedChannels; ++c) for (unsigned y = 0; y < height; ++y) {
        auto *row = planes.data() + (size_t(c) * height + y) * width;
        if (!compression) { if (!Read(b, row, int(width))) return false; continue; }
        const unsigned length = rowSizes[c * height + y];
        const auto *encoded = static_cast<const unsigned char *>(b.PeekGet());
        unsigned input = 0, output = 0;
        while (input < length) {
            unsigned control = encoded[input++];
            if (control == 128) continue; // PackBits no-op; old decoder mishandled it.
            const unsigned count = control < 128 ? control + 1 : 257 - control;
            if (count > width - output) return false;
            if (control < 128) {
                if (count > length - input) return false;
                std::memcpy(row + output, encoded + input, count); input += count;
            } else {
                if (input == length) return false;
                std::memset(row + output, encoded[input++], count);
            }
            output += count;
        }
        if (output != width) return false;
        b.SeekGet(CUtlBuffer::SEEK_CURRENT, int(length));
    }
    Bitmap_t result; result.Init(int(width), int(height), IMAGE_FORMAT_RGBA8888);
    if (!result.IsValid()) return false;
    for (size_t i = 0; i < pixels; ++i) {
        auto *p = result.GetBits() + i * 4;
        if (mode == 1 || mode == 2) {
            for (unsigned c = 0; c < 3; ++c) p[c] = mode == 1 ? planes[i] : palette[c * (paletteSize / 3) + planes[i]];
            p[3] = channels == 2 ? planes[size_t(pixels) + i] : 255;
        } else {
            for (unsigned c = 0; c < 3; ++c) {
                int value = planes[size_t(c * pixels) + i];
                if (mode == 4) value = (std::max)(0, value + planes[size_t(3 * pixels) + i] - 255);
                p[c] = static_cast<unsigned char>(value);
            }
            p[3] = mode == 4 ? (channels > 4 ? planes[size_t(4 * pixels) + i] : 255) : (channels > 3 ? planes[size_t(3 * pixels) + i] : 255);
        }
    }
    bitmap.MakeLogicalCopyOf(result, true); return true;
}
