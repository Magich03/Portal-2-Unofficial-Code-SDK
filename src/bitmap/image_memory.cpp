// Image storage sizing and mip offsets for the SDK bitmap library.
#include "bitmap/imageformat.h"
#include <cstdint>
#include <cstring>

namespace
{
int SignedSize(std::uint32_t size)
{
    // The engine ABI returns the low 32 bits even for oversized images.
    int result;
    static_assert(sizeof(result) == sizeof(size), "32-bit image size ABI");
    std::memcpy(&result, &size, sizeof(result));
    return result;
}
int NextDimension(int value) { return value > 1 ? value / 2 : 1; }
int BlockDimension(int value)
{
    if (value > 0 && value < 4) return 1;
    return value / 4 - (value < 0 && value % 4 != 0);
}
}

int ImageLoader::GetMemRequired(int width, int height, int depth, ImageFormat format,
    bool mipmap, int *adjustedHeight)
{
    return GetMemRequired(width, height, depth, mipmap ? 0 : 1, format, adjustedHeight);
}

int ImageLoader::GetMemRequired(int width, int height, int depth, int mipCount,
    ImageFormat format, int *adjustedHeight)
{
    if (depth < 1) depth = 1;
    if (mipCount == 1)
    {
        const ImageFormatInfo_t &info = ImageFormatInfo(format);
        std::uint32_t bytes;
        if (info.m_bIsCompressed)
        {
            width = BlockDimension(width);
            height = BlockDimension(height);
            if (depth == 2 || depth == 3) depth = 4;
            unsigned blockBytes = 0;
            switch (format)
            {
            case IMAGE_FORMAT_DXT1: case IMAGE_FORMAT_ATI1N: blockBytes = 8; break;
            case IMAGE_FORMAT_DXT3: case IMAGE_FORMAT_DXT5:
            case IMAGE_FORMAT_ATI2N: blockBytes = 16; break;
            default: break; // Reference sizing leaves other compressed formats at zero.
            }
            bytes = std::uint32_t(width) * std::uint32_t(height) * std::uint32_t(depth) * blockBytes;
        }
        else
            bytes = std::uint32_t(width) * std::uint32_t(height) * std::uint32_t(depth) * info.m_nNumBytes;
        if (adjustedHeight) *adjustedHeight = height;
        return SignedSize(bytes);
    }
    if (adjustedHeight) *adjustedHeight = 0;
    std::uint32_t total = 0;
    for (;;)
    {
        total += std::uint32_t(GetMemRequired(width, height, depth, 1, format));
        if (width == 1 && height == 1 && depth == 1) break;
        width = NextDimension(width); height = NextDimension(height); depth = NextDimension(depth);
        if (mipCount > 0 && --mipCount == 0) break;
    }
    return SignedSize(total);
}

int ImageLoader::GetMipMapLevelByteOffset(int width, int height, ImageFormat format,
    int skipMipLevels, int depth)
{
    std::uint32_t total = 0;
    while (skipMipLevels > 0)
    {
        total += std::uint32_t(GetMemRequired(width, height, depth, 1, format));
        if (width == 1 && height == 1 && depth == 1) break;
        width = NextDimension(width); height = NextDimension(height); depth = NextDimension(depth);
        --skipMipLevels;
    }
    return SignedSize(total);
}

int ImageLoader::GetMipMapLevelByteOffsetReverse(int width, int height, int depth,
    int totalMipCount, ImageFormat format, int mipLevel)
{
    if (totalMipCount == 1) return 0;
    std::uint32_t total = 0;
    for (int level = 0; level < totalMipCount; ++level)
    {
        if (level > mipLevel)
            total += std::uint32_t(GetMemRequired(width, height, depth, 1, format));
        if (width == 1 && height == 1 && depth == 1) break;
        width = NextDimension(width); height = NextDimension(height); depth = NextDimension(depth);
    }
    return SignedSize(total);
}
