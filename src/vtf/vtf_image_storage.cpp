#include "vtf_image_storage.h"
#include <climits>
#include <new>
#include <utility>

namespace
{
int MipDimension(int value, int mip)
{
    if (mip < 0) return 0;
    if (mip >= 31) return 1;
    const int result = value >> mip;
    return result > 0 ? result : 1;
}
}

bool CVTFImageStorage::Init(int width, int height, int depth, ImageFormat format, int flags, int frames, int forcedMips, bool allocateImage)
{
    if (depth == 0) depth = 1;
    if (width <= 0 || height <= 0 || depth <= 0 || frames < 0 || forcedMips < -1 || forcedMips > 31) return false;
    if (format == IMAGE_FORMAT_DEFAULT) format = IMAGE_FORMAT_RGBA8888;
    if (format < 0 || format >= NUM_IMAGE_FORMATS) return false;
    const bool cube = (flags & TEXTUREFLAGS_ENVMAP) != 0;
    if (cube && (width != height || depth != 1)) return false;
    if (format == IMAGE_FORMAT_DXT1 || format == IMAGE_FORMAT_DXT3 || format == IMAGE_FORMAT_DXT5)
        if ((width > 2 && width % 4) || (height > 2 && height % 4) || (depth > 2 && depth % 4)) return false;

    const int mipCount = (flags & (TEXTUREFLAGS_NOMIP | TEXTUREFLAGS_PROCEDURAL)) ==
        (TEXTUREFLAGS_NOMIP | TEXTUREFLAGS_PROCEDURAL) ? 1 :
        forcedMips == -1 ? ImageLoader::GetNumMipMapLevels(width, height, depth) : forcedMips;
    const int faces = cube ? 6 : 1;
    const ImageFormatInfo_t &info = ImageLoader::ImageFormatInfo(format);
    unsigned long long faceBytes = 0;
    std::vector<int> sizes;
    for (int mip = 0; mip < mipCount; ++mip)
    {
        const int w = MipDimension(width, mip), h = MipDimension(height, mip), d = MipDimension(depth, mip);
        // Check the full product before calling the historical 32-bit sizing API.
        unsigned long long bytes = 0;
        if (info.m_bIsCompressed)
        {
            const int blockBytes = format == IMAGE_FORMAT_DXT1 || format == IMAGE_FORMAT_ATI1N ? 8 :
                format == IMAGE_FORMAT_DXT3 || format == IMAGE_FORMAT_DXT5 || format == IMAGE_FORMAT_ATI2N ? 16 : 0;
            const unsigned long long plane = static_cast<unsigned long long>(w < 4 ? 1 : w / 4) * (h < 4 ? 1 : h / 4);
            const unsigned depthBlocks = d == 2 || d == 3 ? 4 : d;
            if (blockBytes && plane > INT_MAX / static_cast<unsigned>(blockBytes) / depthBlocks) return false;
            bytes = plane * depthBlocks * blockBytes;
        }
        else
        {
            const unsigned long long plane = static_cast<unsigned long long>(w) * h;
            if (info.m_nNumBytes && plane > INT_MAX / static_cast<unsigned>(info.m_nNumBytes) / static_cast<unsigned>(d)) return false;
            bytes = plane * d * info.m_nNumBytes;
        }
        if (bytes > INT_MAX || faceBytes + bytes > INT_MAX) return false;
        const int actual = ImageLoader::GetMemRequired(w, h, d, format, false);
        if (actual != bytes) return false;
        sizes.push_back(actual);
        faceBytes += bytes;
    }
    if (frames && faceBytes > INT_MAX / static_cast<unsigned>(faces) / static_cast<unsigned>(frames)) return false;
    const int totalSize = static_cast<int>(faceBytes * faces * frames);
    std::vector<uint8> bytes;
    try { if (allocateImage && totalSize > m_bytes.size()) bytes.resize(totalSize); }
    catch (const std::bad_alloc &) { return false; }
    m_width = width; m_height = height; m_depth = depth;
    m_faces = faces; m_frames = frames; m_flags = flags; m_format = format;
    m_mipSizes.swap(sizes);
    if (!bytes.empty()) m_bytes.swap(bytes);
    if (!allocateImage) m_bytes.clear();
    m_totalSize = totalSize;
    return true;
}

void CVTFImageStorage::ComputeMipLevelDimensions(int mip, int *width, int *height, int *depth) const
{
    if (width) *width = MipDimension(m_width, mip);
    if (height) *height = MipDimension(m_height, mip);
    if (depth) *depth = MipDimension(m_depth, mip);
}
int CVTFImageStorage::ComputeMipSize(int mip) const
{
    if (mip < 0 || mip > 31) return 0;
    return ImageLoader::GetMemRequired(MipDimension(m_width, mip), MipDimension(m_height, mip),
        MipDimension(m_depth, mip), m_format, false);
}
int CVTFImageStorage::ComputeFaceSize(int firstMip) const
{
    int bytes = 0;
    for (int mip = firstMip < 0 ? 0 : firstMip; mip < MipCount(); ++mip) bytes += m_mipSizes[mip];
    return bytes;
}
int CVTFImageStorage::RowSizeInBytes(int mip) const
{
    return MipDimension(m_width, mip) * ImageLoader::ImageFormatInfo(m_format).m_nNumBytes;
}
int CVTFImageStorage::FaceSizeInBytes(int mip) const
{
    return RowSizeInBytes(mip) * MipDimension(m_height, mip);
}
uint8 *CVTFImageStorage::ImageData(int frame, int face, int mip)
{
    if (frame < 0 || frame >= m_frames || face < 0 || face >= m_faces || mip < 0 || mip >= MipCount() || m_bytes.empty()) return nullptr;
    const int offset = (frame * m_faces + face) * ComputeFaceSize() + ComputeFaceSize() - ComputeFaceSize(mip);
    return m_bytes.data() + offset;
}
uint8 *CVTFImageStorage::ImageData(int frame, int face, int mip, int x, int y, int z)
{
    uint8 *base = ImageData(frame, face, mip);
    if (!base || x < 0 || x >= MipDimension(m_width, mip) || y < 0 || y >= MipDimension(m_height, mip) ||
        z < 0 || z >= MipDimension(m_depth, mip)) return nullptr;
    const int pixelBytes = ImageLoader::ImageFormatInfo(m_format).m_nNumBytes;
    return base + x * pixelBytes + y * RowSizeInBytes(mip) + z * FaceSizeInBytes(mip);
}
