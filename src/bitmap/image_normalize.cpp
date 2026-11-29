#include "bitmap/imageformat.h"
#include "mathlib/vector.h"
#include <climits>
#include <cmath>

namespace ImageLoader
{
void ConvertIA88ImageToNormalMapRGBA8888(const unsigned char *src, int width,
                                       int height, unsigned char *dst, float bumpScale)
{
    if (!src || !dst || width <= 0 || height <= 0 || width > INT_MAX / 4 / height ||
        !std::isfinite(bumpScale))
        return;
    const float scale = bumpScale * (1.0f / 255.0f);
    const float step = 1.0f / static_cast<float>(width > height ? width : height);
    for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x)
    {
        const int index = (y * width + x) * 2;
        const float current = static_cast<float>(src[index]);
        const float dx = (static_cast<float>(src[(y * width + (x + 1) % width) * 2]) - current) * scale;
        const float dy = (static_cast<float>(src[(((y + 1) % height) * width + x) * 2]) - current) * scale;
        // Cross the two forward surface tangents, wrapping at texture edges.
        Vector normal(dy * 0.0f - dx * step, dx * 0.0f - dy * step, step * step);
        VectorNormalize(normal);
        for (int channel = 0; channel < 3; ++channel)
            dst[channel] = static_cast<unsigned char>(static_cast<int>(normal[channel] * 127.0f + 128.0f));
        dst[3] = src[index + 1];
        dst += 4;
    }
}

void NormalizeNormalMapRGBA8888(unsigned char *pixels, int numTexels)
{
    if (!pixels || numTexels <= 0 || numTexels > INT_MAX / 4)
        return;
    for (int i = 0; i < numTexels; ++i, pixels += 4)
    {
        Vector normal((pixels[0] - 128.0f) * (1.0f / 127.0f),
                      (pixels[1] - 128.0f) * (1.0f / 127.0f),
                      (pixels[2] - 128.0f) * (1.0f / 127.0f));
        VectorNormalize(normal);
        for (int channel = 0; channel < 3; ++channel)
            pixels[channel] = static_cast<unsigned char>(static_cast<int>(normal[channel] * 127.0f + 128.0f));
    }
}
}
