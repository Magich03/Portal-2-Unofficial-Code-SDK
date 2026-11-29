#include "vtf_image_storage.h"
#include "bitmap/imageformat.h"
#include "mathlib/mathlib.h"
#include <algorithm>
#include <cmath>
#include <new>

bool CVTFImageStorage::GenerateMipmaps(const VtfProcessingOptions &options,
    float alphaThreshold, float highFrequencyThreshold, int lodMipOffset)
{
    const bool rgba = m_format == IMAGE_FORMAT_RGBA8888;
    const bool consoleGamma = (options.flags0 & VtfProcessingOptions::OPT_SRGB_PC_TO_360) != 0;
    if ((!rgba && m_format != IMAGE_FORMAT_RGB323232F && m_format != IMAGE_FORMAT_RGBA32323232F) ||
        !ImageData() || lodMipOffset < 0 || lodMipOffset > 31) return false;
    // The archive applies byte conversion to RGBA float memory. Keep that
    // unsupported until the intended native HDR behavior is established.
    if (consoleGamma && m_format == IMAGE_FORMAT_RGBA32323232F) return false;
    if (!rgba && IsNormalMap()) return false;
    try
    {
        // Preserve all levels if a resampler rejects the requested dimensions.
        CVTFImageStorage staged = *this;
        if (consoleGamma && rgba)
        {
            uint8 conversion[256];
            for (int value = 0; value < 256; ++value)
            {
                const float gamma = (std::max)(0.0f, (std::min)(1.0f, SrgbGammaTo360Gamma(value * (1.0f / 255.0f))));
                conversion[value] = static_cast<uint8>((std::min)(255.0f, gamma * 255.0f + 0.5f));
            }
            // Native conversion operates on the top mip's first 2D slice.
            for (int frame = 0; frame < m_frames; ++frame) for (int face = 0; face < m_faces; ++face)
            {
                uint8 *pixels = staged.ImageData(frame, face, 0);
                for (int pixel = 0; pixel < m_width * m_height; ++pixel)
                    for (int channel = 0; channel < 3; ++channel)
                        pixels[pixel * 4 + channel] = conversion[pixels[pixel * 4 + channel]];
            }
        }
        ImageLoader::ResampleInfo_t info;
        info.m_flSrcGamma = info.m_flDestGamma = 2.2f;
        if (options.flags0 & VtfProcessingOptions::OPT_MIP_ALPHATEST)
        {
            info.m_nFlags |= ImageLoader::RESAMPLE_ALPHATEST;
            if (alphaThreshold >= 0) info.m_flAlphaThreshhold = alphaThreshold;
            if (highFrequencyThreshold >= 0) info.m_flAlphaHiFreqThreshhold = highFrequencyThreshold;
        }
        if (options.flags0 & VtfProcessingOptions::OPT_FILTER_NICE) info.m_nFlags |= ImageLoader::RESAMPLE_NICE_FILTER;
        if (m_flags & TEXTUREFLAGS_CLAMPS) info.m_nFlags |= ImageLoader::RESAMPLE_CLAMPS;
        if (m_flags & TEXTUREFLAGS_CLAMPT) info.m_nFlags |= ImageLoader::RESAMPLE_CLAMPT;
        if (m_flags & TEXTUREFLAGS_CLAMPU) info.m_nFlags |= ImageLoader::RESAMPLE_CLAMPU;
        for (int mip = 1; mip < MipCount(); ++mip)
        {
            ComputeMipLevelDimensions(mip, &info.m_nDestWidth, &info.m_nDestHeight, &info.m_nDestDepth);
            if (options.flags0 & VtfProcessingOptions::OPT_PREMULT_COLOR_ONEOVERMIP)
                for (int channel = 0; channel < 3; ++channel) info.m_flColorScale[channel] = std::ldexp(1.0f, -mip);
            for (int channel = 0; channel < 4; ++channel)
            {
                int first = options.numNotDecayMips[channel] + lodMipOffset;
                if (first > MipCount()) first = MipCount() - 1;
                const int intervals = (std::max)(1, MipCount() - first - 1);
                if ((mip == MipCount()-1 || mip > first) && (options.flags0 & (1u << channel)))
                {
                    info.m_flColorGoal[channel] = options.clrDecayGoal[channel];
                    float scale = 0.0f;
                    if (mip != MipCount()-1)
                    {
                        if (options.flags0 & (16u << channel))
                        {
                            int power = mip - first;
                            float base = options.fDecayExponentBase[channel];
                            scale = 1.0f;
                            while (power) { if (power & 1) scale *= base; power >>= 1; if (power) base *= base; }
                        }
                        else scale = 1.0f - float(mip-first) / float(intervals);
                    }
                    info.m_flColorScale[channel] = scale;
                }
            }
            if (IsNormalMap() || (options.flags0 & VtfProcessingOptions::OPT_NORMAL_DUDV))
            {
                info.m_nFlags |= ImageLoader::RESAMPLE_NORMALMAP;
                for (int channel = 0; channel < 3; ++channel) info.m_flColorGoal[channel] = 127.0f;
            }
            // Limit each filtering step to four levels of reduction. Later
            // levels sample an already-generated mip, matching VTF processing.
            const int sourceMip = (std::max)(0, mip - 4);
            ComputeMipLevelDimensions(sourceMip, &info.m_nSrcWidth, &info.m_nSrcHeight, &info.m_nSrcDepth);
            for (int frame = 0; frame < m_frames; ++frame) for (int face = 0; face < m_faces; ++face)
            {
                info.m_pSrc = staged.ImageData(frame, face, sourceMip);
                info.m_pDest = staged.ImageData(frame, face, mip);
                const bool ok = rgba ? ImageLoader::ResampleRGBA8888(info) :
                    m_format == IMAGE_FORMAT_RGB323232F ? ImageLoader::ResampleRGB323232F(info) : ImageLoader::ResampleRGBA32323232F(info);
                if (!ok) return false;
                if (IsNormalMap()) ImageLoader::NormalizeNormalMapRGBA8888(info.m_pDest, info.m_nDestWidth * info.m_nDestHeight * info.m_nDestDepth);
            }
        }
        m_bytes.swap(staged.m_bytes);
        if (consoleGamma) m_flags |= TEXTUREFLAGS_PWL_CORRECTED;
        else m_flags &= ~TEXTUREFLAGS_PWL_CORRECTED;
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
