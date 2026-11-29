#include "bitmap/floatbitmap.h"
#include <cmath>
#include <climits>

namespace
{
int PixelBytes(ImageFormat format)
{
    switch (format)
    {
    case IMAGE_FORMAT_RGB888: case IMAGE_FORMAT_BGR888: return 3;
    case IMAGE_FORMAT_UV88: return 2;
    case IMAGE_FORMAT_RGBA8888: case IMAGE_FORMAT_ABGR8888:
    case IMAGE_FORMAT_BGRA8888: case IMAGE_FORMAT_BGRX8888:
    case IMAGE_FORMAT_UVWQ8888: case IMAGE_FORMAT_UVLX8888: return 4;
    default: return 0;
    }
}

int BufferPixelCount(const FloatBitMap_t &image, size_t bytes, ImageFormat format)
{
    const int stride = PixelBytes(format);
    if (!stride || image.NumCols() <= 0 || image.NumRows() <= 0 || image.NumSlices() <= 0)
        return 0;
    size_t count = image.NumCols();
    if (count > size_t(INT_MAX) / image.NumRows()) return 0;
    count *= image.NumRows();
    if (count > size_t(INT_MAX) / image.NumSlices()) return 0;
    count *= image.NumSlices();
    if (count > size_t(INT_MAX) / stride || count * stride != bytes) return 0;
    return static_cast<int>(count);
}

bool UsesGamma(ImageFormat format)
{
    return format != IMAGE_FORMAT_UV88 && format != IMAGE_FORMAT_UVWQ8888 && format != IMAGE_FORMAT_UVLX8888;
}
}

void FloatBitMap_t::LoadFromBuffer(const void *buffer, size_t bytes, ImageFormat format, float gamma)
{
    if (!buffer || !bytes) return;
    const int count = BufferPixelCount(*this, bytes, format);
    if (!count) { Warning("FloatBitMap_t::LoadFromBuffer: unsupported format or incorrect buffer size\n"); return; }
    float table[1024];
    if (UsesGamma(format))
    {
        if (!std::isfinite(gamma) || gamma <= 0) return;
        for (int i = 0; i < 1024; ++i)
            table[i] = static_cast<float>(std::pow(static_cast<double>(i * (1.0f / 1023.0f)), static_cast<double>(gamma)));
    }
    const int mask = GetAttributeMask();
    float constants[4] = {};
    for (int c = 0; c < 4; ++c)
        if (!(mask & (1 << c))) constants[c] = ConstantValue(c);
    switch (format)
    {
    case IMAGE_FORMAT_RGBA8888: LoadFromBufferRGBA(static_cast<const RGBA8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_ABGR8888: LoadFromBufferRGBA(static_cast<const ABGR8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_BGRA8888: LoadFromBufferRGBA(static_cast<const BGRA8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_RGB888: LoadFromBufferRGB(static_cast<const RGB888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_BGR888: LoadFromBufferRGB(static_cast<const BGR888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_BGRX8888: LoadFromBufferRGB(static_cast<const BGRX8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_UV88: LoadFromBufferUV(static_cast<const UV88_t *>(buffer), count); break;
    case IMAGE_FORMAT_UVWQ8888: LoadFromBufferUVWQ(static_cast<const UVWQ8888_t *>(buffer), count); break;
    case IMAGE_FORMAT_UVLX8888: LoadFromBufferUVLX(static_cast<const UVLX8888_t *>(buffer), count); break;
    default: break;
    }
    // Importing pixels must not change channels configured as constants.
    for (int c = 0; c < 4; ++c)
        if (!(mask & (1 << c))) FillAttr(c, constants[c]);
}

void FloatBitMap_t::WriteToBuffer(void *buffer, size_t bytes, ImageFormat format, float gamma) const
{
    if (!buffer || !bytes) return;
    const int count = BufferPixelCount(*this, bytes, format);
    if (!count) { Warning("FloatBitMap_t::WriteToBuffer: unsupported format or incorrect buffer size\n"); return; }
    uint16 table[1024];
    if (UsesGamma(format))
    {
        if (!std::isfinite(gamma) || gamma <= 0) return;
        const float inverse = 1.0f / gamma;
        for (int i = 0; i < 1024; ++i)
        {
            const float value = static_cast<float>(std::pow(static_cast<double>(i * (1.0f / 1023.0f)), static_cast<double>(inverse)));
            table[i] = static_cast<uint16>(value * 1023.0f + 0.5f);
        }
    }
    switch (format)
    {
    case IMAGE_FORMAT_RGBA8888: WriteToBufferRGBA(static_cast<RGBA8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_ABGR8888: WriteToBufferRGBA(static_cast<ABGR8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_BGRA8888: WriteToBufferRGBA(static_cast<BGRA8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_RGB888: WriteToBufferRGB(static_cast<RGB888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_BGR888: WriteToBufferRGB(static_cast<BGR888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_BGRX8888: WriteToBufferRGB(static_cast<BGRX8888_t *>(buffer), count, table); break;
    case IMAGE_FORMAT_UV88: WriteToBufferUV(static_cast<UV88_t *>(buffer), count); break;
    case IMAGE_FORMAT_UVWQ8888: WriteToBufferUVWQ(static_cast<UVWQ8888_t *>(buffer), count); break;
    case IMAGE_FORMAT_UVLX8888: WriteToBufferUVLX(static_cast<UVLX8888_t *>(buffer), count); break;
    default: break;
    }
}
