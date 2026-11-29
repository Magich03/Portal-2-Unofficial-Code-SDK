#include "bitmap/imageformat.h"
#include <climits>

namespace
{
// The public API uses int dimensions and four-byte input pixels.
int TexelCount(const unsigned char *src, int width, int height, unsigned char *dst)
{
    if (!src || !dst || width <= 0 || height <= 0 || width > INT_MAX / 4 / height)
        return 0;
    return width * height;
}
}

namespace ImageLoader
{
void ConvertNormalMapRGBA8888ToDUDVMapUVWQ8888(const unsigned char *src, int width, int height, unsigned char *dst)
{
    const int count = TexelCount(src, width, height, dst);
    for (int i = 0; i < count; ++i, src += 4, dst += 4)
        for (int c = 0; c < 4; ++c)
            dst[c] = static_cast<unsigned char>(src[c] - 127);
}

void ConvertNormalMapRGBA8888ToDUDVMapUVLX8888(const unsigned char *src, int width, int height, unsigned char *dst)
{
    const int count = TexelCount(src, width, height, dst);
    for (int i = 0; i < count; ++i, src += 4, dst += 4)
    {
        dst[0] = static_cast<unsigned char>(src[0] - 127);
        dst[1] = static_cast<unsigned char>(src[1] - 127);
        dst[2] = src[3];
        dst[3] = 255;
    }
}

void ConvertNormalMapRGBA8888ToDUDVMapUV88(const unsigned char *src, int width, int height, unsigned char *dst)
{
    const int count = TexelCount(src, width, height, dst);
    for (int i = 0; i < count; ++i, src += 4, dst += 2)
    {
        dst[0] = static_cast<unsigned char>(src[0] - 127);
        dst[1] = static_cast<unsigned char>(src[1] - 127);
    }
}
}
