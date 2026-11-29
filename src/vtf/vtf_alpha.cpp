#include "vtf_image_storage.h"
#include <algorithm>
#include <cmath>
#include <climits>

void CVTFImageStorage::ComputeMipLevelSubRect(Rect_t *source, int mip, Rect_t *result) const
{
    if (!source || !result) return;
    const Rect_t rect = *source;
    if (mip == 0) { *result = rect; return; }
    const long long right = static_cast<long long>(rect.x) + rect.width;
    const long long bottom = static_cast<long long>(rect.y) + rect.height;
    if (mip < 0 || mip > 30 || right < INT_MIN || right > INT_MAX || bottom < INT_MIN || bottom > INT_MAX)
    { *result = {}; return; }
    const float scale = std::ldexp(1.0f, -mip);
    result->x = static_cast<int>(static_cast<float>(rect.x) * scale);
    result->y = static_cast<int>(static_cast<float>(rect.y) * scale);
    result->width = static_cast<int>(std::ceil(static_cast<float>(right) * scale)) - result->x;
    result->height = static_cast<int>(std::ceil(static_cast<float>(bottom) * scale)) - result->y;
}

void CVTFImageStorage::PutOneOverMipLevelInAlpha()
{
    if (m_format != IMAGE_FORMAT_RGBA8888 || !ImageData()) return;
    for (int mip=0; mip<MipCount(); ++mip)
    {
        const uint8 alpha = static_cast<uint8>(std::ldexp(255.0f, -mip));
        for (int frame=0; frame<m_frames; ++frame) for (int face=0; face<m_faces; ++face)
        {
            uint8 *pixels = ImageData(frame, face, mip);
            for (int offset=3; offset<ComputeMipSize(mip); offset+=4) pixels[offset] = alpha;
        }
    }
}

void CVTFImageStorage::PremultAlphaWithMipFraction(const VtfProcessingOptions &options)
{
    if (m_format != IMAGE_FORMAT_RGBA8888 || !ImageData()) return;
    const int fullMip = std::max(1, std::min(MipCount(), static_cast<int>(options.fullAlphaAtMipLevel)));
    for (int mip=0; mip<MipCount(); ++mip)
    {
        const float fraction = std::min(1.0f, static_cast<float>(mip) / fullMip);
        for (int frame=0; frame<m_frames; ++frame) for (int face=0; face<m_faces; ++face)
        {
            uint8 *pixels = ImageData(frame, face, mip);
            for (int offset=3; offset<ComputeMipSize(mip); offset+=4)
                pixels[offset] = std::max(options.minAlpha, static_cast<uint8>(pixels[offset] * fraction));
        }
    }
}

void CVTFImageStorage::ComputeAlphaFlags(VtfProcessingOptions &options)
{
    if (m_format == IMAGE_FORMAT_RGBA8888 && !ImageData()) return;
    m_flags &= ~(TEXTUREFLAGS_ONEBITALPHA | TEXTUREFLAGS_EIGHTBITALPHA);
    if (m_format != IMAGE_FORMAT_RGBA8888)
    { options.flags0 &= ~VtfProcessingOptions::OPT_MIP_ALPHATEST; return; }
    if (options.flags0 & VtfProcessingOptions::OPT_SET_ALPHA_ONEOVERMIP)
    { m_flags |= TEXTUREFLAGS_EIGHTBITALPHA; return; }
    for (int frame=0; frame<m_frames; ++frame) for (int face=0; face<m_faces; ++face)
        for (int mip=0; mip<MipCount(); ++mip)
        {
            const uint8 *pixels = ImageData(frame, face, mip);
            bool transparent = false, opaque = false;
            for (int offset=3; offset<ComputeMipSize(mip); offset+=4)
            {
                const uint8 alpha = pixels[offset];
                if (!alpha) transparent = true;
                else if (alpha == 255) opaque = true;
                else
                {
                    m_flags = (m_flags & ~TEXTUREFLAGS_ONEBITALPHA) | TEXTUREFLAGS_EIGHTBITALPHA;
                    return;
                }
            }
            if (transparent && opaque) m_flags |= TEXTUREFLAGS_ONEBITALPHA;
        }
}
