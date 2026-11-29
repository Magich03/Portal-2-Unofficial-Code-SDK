#include "vtf_processing.h"
#include "vtf_file.h"
#include "bitmap/imageformat.h"
#include <new>

bool ConstructVTFLowResImage(CVTFImageStorage &image, const VTFFileMetadata &metadata,
    std::vector<uint8> &lowResData)
{
    // The native processing pipeline constructs thumbnails before converting
    // the working RGBA image. Other formats leave the existing thumbnail alone.
    if (image.Format() != IMAGE_FORMAT_RGBA8888) return true;
    const int width = metadata.lowResWidth, height = metadata.lowResHeight;
    if (!width || !height || !image.ImageData(0, 0, 0) ||
        metadata.lowResFormat < 0 || metadata.lowResFormat >= NUM_IMAGE_FORMATS) return false;
    const int bytes = ImageLoader::GetMemRequired(width, height, 1, metadata.lowResFormat, false);
    if (bytes <= 0) return false;
    try
    {
        std::vector<uint8> rgba(width * height * 4), converted(bytes);
        ImageLoader::ResampleInfo_t info;
        info.m_pSrc = image.ImageData(0, 0, 0);
        info.m_pDest = rgba.data();
        info.m_nSrcWidth = image.Width(); info.m_nSrcHeight = image.Height();
        info.m_nDestWidth = width; info.m_nDestHeight = height;
        info.m_flSrcGamma = info.m_flDestGamma = 2.2f;
        info.m_nFlags = ImageLoader::RESAMPLE_NICE_FILTER;
        if (!ImageLoader::ResampleRGBA8888(info) ||
            !ImageLoader::ConvertImageFormat(rgba.data(), IMAGE_FORMAT_RGBA8888,
                converted.data(), metadata.lowResFormat, width, height)) return false;
        lowResData.swap(converted);
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
