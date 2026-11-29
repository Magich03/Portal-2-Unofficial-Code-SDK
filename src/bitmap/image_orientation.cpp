// Uncompressed square-image orientation operations.
#include "bitmap/imageformat.h"
#include <cstddef>
#include <cstring>

bool ImageLoader::RotateImageLeft(const unsigned char *src, unsigned char *dst,
    int side, ImageFormat format)
{
    const ImageFormatInfo_t &info = ImageFormatInfo(format);
    if (info.m_bIsCompressed) return false;
    const std::size_t bytes = info.m_nNumBytes;
    // Match the reference quadrant operation, including its unchanged middle
    // row/column for odd dimensions. Read each cycle before writing for aliasing.
    for (int y = 0; y < side / 2; ++y)
    for (int x = 0; x < side / 2; ++x)
    {
        const std::size_t p[] = {
            (std::size_t(y) * side + x) * bytes,
            (std::size_t(side - 1 - x) * side + y) * bytes,
            (std::size_t(side - 1 - y) * side + side - 1 - x) * bytes,
            (std::size_t(x) * side + side - 1 - y) * bytes };
        unsigned char pixels[4][16];
        for (int i = 0; i < 4; ++i) std::memcpy(pixels[i], src + p[i], bytes);
        for (int i = 0; i < 4; ++i) std::memcpy(dst + p[i], pixels[(i + 3) % 4], bytes);
    }
    return true;
}

bool ImageLoader::RotateImage180(const unsigned char *src, unsigned char *dst,
    int side, ImageFormat format)
{
    return RotateImageLeft(src, dst, side, format) && RotateImageLeft(dst, dst, side, format);
}

bool ImageLoader::SwapAxes(unsigned char *src, int side, ImageFormat format)
{
    const ImageFormatInfo_t &info = ImageFormatInfo(format);
    if (info.m_bIsCompressed) return false;
    const std::size_t bytes = info.m_nNumBytes;
    for (int y = 0; y < side; ++y)
    for (int x = 0; x < y; ++x)
    {
        unsigned char pixel[16];
        unsigned char *a = src + (std::size_t(y) * side + x) * bytes;
        unsigned char *b = src + (std::size_t(x) * side + y) * bytes;
        std::memcpy(pixel, a, bytes);
        std::memcpy(a, b, bytes);
        std::memcpy(b, pixel, bytes);
    }
    return true;
}


bool ImageLoader::FlipImageVertically(void *source, void *destination,
    int width, int height, ImageFormat format, int dstStride)
{
    const ImageFormatInfo_t &info = ImageFormatInfo(format);
    if (info.m_bIsCompressed) return false;
    if (width <= 0 || height <= 0 || info.m_nNumBytes == 0) return true;
    const std::size_t rowBytes = std::size_t(width) * info.m_nNumBytes;
    const std::ptrdiff_t stride = dstStride ? dstStride : std::ptrdiff_t(rowBytes);
    auto *src = static_cast<unsigned char *>(source);
    auto *dst = static_cast<unsigned char *>(destination);
    for (int y = 0; y < (source == destination ? height / 2 : height); ++y)
    {
        unsigned char *a = src + std::size_t(y) * rowBytes;
        unsigned char *b = dst + std::ptrdiff_t(height - 1 - y) * stride;
        if (source != destination) std::memcpy(b, a, rowBytes);
        else for (std::size_t i = 0; i < rowBytes; ++i)
        {
            const unsigned char value = a[i]; a[i] = b[i]; b[i] = value;
        }
    }
    return true;
}

bool ImageLoader::FlipImageHorizontally(void *source, void *destination,
    int width, int height, ImageFormat format, int dstStride)
{
    const ImageFormatInfo_t &info = ImageFormatInfo(format);
    if (info.m_bIsCompressed) return false;
    if (width <= 0 || height <= 0 || info.m_nNumBytes == 0) return true;
    const std::size_t bytes = info.m_nNumBytes;
    const std::size_t rowBytes = std::size_t(width) * bytes;
    const std::ptrdiff_t stride = dstStride ? dstStride : std::ptrdiff_t(rowBytes);
    auto *src = static_cast<unsigned char *>(source);
    auto *dst = static_cast<unsigned char *>(destination);
    for (int y = 0; y < height; ++y)
    for (int x = 0; x < (source == destination ? width / 2 : width); ++x)
    {
        unsigned char *a = src + std::size_t(y) * rowBytes + std::size_t(x) * bytes;
        unsigned char *b = dst + std::ptrdiff_t(y) * stride + std::size_t(width - 1 - x) * bytes;
        if (source != destination) std::memcpy(b, a, bytes);
        else for (std::size_t i = 0; i < bytes; ++i)
        {
            const unsigned char value = a[i]; a[i] = b[i]; b[i] = value;
        }
    }
    return true;
}
