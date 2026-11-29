#include "vtf_image_storage.h"
#include "bitmap/imageformat.h"

bool CVTFImageStorage::FixCubemapFaceOrientation()
{
    if (!IsCubeMap()) return true;
    // Orientation is a preprocessing step on uncompressed faces. Reject before
    // touching any face so unsupported or header-only textures remain intact.
    const ImageFormatInfo_t &info = ImageLoader::ImageFormatInfo(m_format);
    if (info.m_bIsCompressed || !info.m_nNumBytes || !ImageData()) return false;
    for (int mip = 0; mip < MipCount(); ++mip)
    {
        int side, height, depth;
        ComputeMipLevelDimensions(mip, &side, &height, &depth);
        for (int frame = 0; frame < m_frames; ++frame)
        for (int face = 0; face < 6; ++face)
        {
            uint8 *pixels = ImageData(frame, face, mip);
            switch (face)
            {
            case 0:
            case 4:
                ImageLoader::RotateImageLeft(pixels, pixels, side, m_format);
                ImageLoader::FlipImageVertically(pixels, pixels, side, side, m_format);
                break;
            case 1:
                ImageLoader::RotateImageLeft(pixels, pixels, side, m_format);
                ImageLoader::FlipImageHorizontally(pixels, pixels, side, side, m_format);
                break;
            case 2:
                ImageLoader::RotateImage180(pixels, pixels, side, m_format);
                ImageLoader::FlipImageHorizontally(pixels, pixels, side, side, m_format);
                break;
            case 3:
                ImageLoader::FlipImageHorizontally(pixels, pixels, side, side, m_format);
                break;
            case 5:
                ImageLoader::FlipImageHorizontally(pixels, pixels, side, side, m_format);
                ImageLoader::RotateImageLeft(pixels, pixels, side, m_format);
                break;
            }
        }
    }
    return true;
}
