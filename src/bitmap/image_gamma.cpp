// Gamma lookup construction and RGB correction for RGBA images.
#include "bitmap/imageformat.h"
#include <cmath>
#include <cstring>
#include <cstddef>

void ImageLoader::ConstructGammaTable(unsigned char *table, float srcGamma, float dstGamma)
{
    const float exponent = srcGamma / dstGamma;
    for (int i = 0; i < 256; ++i)
    {
        const float input = float(i) * (1.0f / 255.0f);
        const float corrected = float(std::pow(double(input), double(exponent)));
        const double scaled = double(corrected) * 255.0 + 0.5;
        // Match the reference's invalid/overflow integer conversion without
        // invoking undefined C++ conversion behavior for NaN or infinity.
        const int value = (!std::isfinite(scaled) || scaled >= 2147483648.0 || scaled < -2147483648.0)
            ? 0 : int(scaled);
        table[i] = static_cast<unsigned char>(value < 0 ? 0 : value > 255 ? 255 : value);
    }
}

void ImageLoader::GammaCorrectRGBA8888(unsigned char *src, unsigned char *dst,
    int width, int height, int depth, unsigned char *table)
{
    if (width <= 0 || height <= 0 || depth <= 0) return;
    const std::size_t count = std::size_t(width) * height * depth;
    for (std::size_t i = 0; i < count; ++i)
    {
        dst[4*i] = table[src[4*i]];
        dst[4*i+1] = table[src[4*i+1]];
        dst[4*i+2] = table[src[4*i+2]];
        // Alpha belongs to the destination; this operation only changes RGB.
    }
}

void ImageLoader::GammaCorrectRGBA8888(unsigned char *src, unsigned char *dst,
    int width, int height, int depth, float srcGamma, float dstGamma)
{
    if (srcGamma == dstGamma)
    {
        if (src != dst && width > 0 && height > 0)
            std::memcpy(dst, src, std::size_t(width) * height * (depth > 0 ? depth : 1) * 4);
        return;
    }
    // Per-call storage avoids the reference's shared mutable gamma cache.
    unsigned char table[256];
    ConstructGammaTable(table, srcGamma, dstGamma);
    GammaCorrectRGBA8888(src, dst, width, height, depth, table);
}
