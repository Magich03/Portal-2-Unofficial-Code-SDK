#include "vtf_image_storage.h"
#include "../bitmap/image_encode_dxt.h"
#include <new>
#include <utility>

bool CVTFImageStorage::ConvertImageFormat(ImageFormat format, bool normalToDUDV, bool normalToDXT5GA)
{
    if (!ImageData()) return false;
    if (format == IMAGE_FORMAT_DEFAULT) format = IMAGE_FORMAT_RGBA8888;
    if (format < 0 || format >= NUM_IMAGE_FORMATS) return false;
    if (normalToDUDV && format != IMAGE_FORMAT_UV88 && format != IMAGE_FORMAT_UVWQ8888 && format != IMAGE_FORMAT_UVLX8888) return false;
    if (format == m_format) return true;
    if (normalToDXT5GA && !normalToDUDV &&
        (format != IMAGE_FORMAT_DXT5 || (m_format != IMAGE_FORMAT_RGBA8888 &&
         m_format != IMAGE_FORMAT_BGRA8888 && m_format != IMAGE_FORMAT_ARGB8888 && m_format != IMAGE_FORMAT_BGRX8888))) return false;
    if (normalToDUDV && m_format != IMAGE_FORMAT_RGBA8888) return false;
    try
    {
        CVTFImageStorage converted;
        if (!converted.Init(m_width, m_height, m_depth, format, m_flags, m_frames, MipCount())) return false;
        for (int mip=0; mip<MipCount(); ++mip)
        {
            int width, height, depth;
            ComputeMipLevelDimensions(mip, &width, &height, &depth);
            const int sourcePlane = ImageLoader::GetMemRequired(width, height, 1, m_format, false);
            const int destinationPlane = ImageLoader::GetMemRequired(width, height, 1, format, false);
            if (sourcePlane <= 0 || destinationPlane <= 0) return false;
            for (int frame=0; frame<m_frames; ++frame) for (int face=0; face<m_faces; ++face)
            {
                const uint8 *source = ImageData(frame, face, mip);
                uint8 *destination = converted.ImageData(frame, face, mip);
                for (int slice=0; slice<depth; ++slice)
                {
                    if (normalToDUDV)
                    {
                        if (format == IMAGE_FORMAT_UV88) ImageLoader::ConvertNormalMapRGBA8888ToDUDVMapUV88(source, width, height, destination);
                        else if (format == IMAGE_FORMAT_UVWQ8888) ImageLoader::ConvertNormalMapRGBA8888ToDUDVMapUVWQ8888(source, width, height, destination);
                        else ImageLoader::ConvertNormalMapRGBA8888ToDUDVMapUVLX8888(source, width, height, destination);
                    }
                    else if (normalToDXT5GA)
                    {
                        if (!ImageLoader::EncodeNormalDXT5(source, destination, width, height)) return false;
                    }
                    else if (!ImageLoader::ConvertImageFormat(source, m_format, destination, format, width, height)) return false;
                    source += sourcePlane; destination += destinationPlane;
                }
            }
        }
        const auto &info = ImageLoader::ImageFormatInfo(format);
        if (!info.m_bIsCompressed)
        {
            if (info.m_nNumAlphaBits > 1) converted.m_flags = (converted.m_flags & ~TEXTUREFLAGS_ONEBITALPHA) | TEXTUREFLAGS_EIGHTBITALPHA;
            else
            {
                converted.m_flags &= ~TEXTUREFLAGS_EIGHTBITALPHA;
                if (!info.m_nNumAlphaBits) converted.m_flags &= ~TEXTUREFLAGS_ONEBITALPHA;
            }
        }
        else if (format == IMAGE_FORMAT_DXT1 || format == IMAGE_FORMAT_ATI1N || format == IMAGE_FORMAT_ATI2N)
            converted.m_flags &= ~(TEXTUREFLAGS_ONEBITALPHA | TEXTUREFLAGS_EIGHTBITALPHA);
        *this = std::move(converted);
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
