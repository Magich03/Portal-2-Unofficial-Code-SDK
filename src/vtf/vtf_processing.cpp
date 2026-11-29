#include "vtf_processing.h"
#include "vtf_file.h"
#include "mathlib/vector.h"
#include <new>
#include <utility>
#include "bitmap/imageformat.h"
#include <algorithm>
#include <cstdint>

bool GenerateVTFMipmaps(CVTFImageStorage &image, const CVTFResources &resources,
    const VtfProcessingOptions &options, float alphaThreshold, float highFrequencyThreshold)
{
    int offset = 0;
    size_t size = 0;
    const auto *lod = static_cast<const uint8 *>(resources.GetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS, &size));
    if (lod)
    {
        if (size < sizeof(TextureLODControlSettings_t)) return false;
        // VTF processing uses the smaller PC/360 X clamp for both dimensions.
        // Y clamps are runtime settings and do not change this decay offset.
        const int exponent = (std::min)(lod[0], lod[2]);
        if (exponent > 30) return false;
        std::uint64_t limit = std::uint64_t(1) << exponent;
        while (limit < static_cast<unsigned>(image.Width()) || limit < static_cast<unsigned>(image.Height()))
        {
            limit *= 2;
            ++offset;
        }
    }
    return image.GenerateMipmaps(options, alphaThreshold, highFrequencyThreshold, offset);
}

// PostProcess normalizes only the base mip, including all volume slices.
// Other formats are outside the native RGBA processing contract.
bool CVTFImageStorage::NormalizeTopMipLevel()
{
    if (!IsNormalMap()) return true;
    if (Format() != IMAGE_FORMAT_RGBA8888 || !ImageData()) return false;
    const int pixels = ComputeMipSize(0) / 4;
    if (!pixels) return false;
    for (int frame = 0; frame < FrameCount(); ++frame)
        for (int face = 0; face < FaceCount(); ++face)
            ImageLoader::NormalizeNormalMapRGBA8888(ImageData(frame, face, 0), pixels);
    return true;
}

void CVTFImageStorage::GenerateSpheremap(LookDir_t)
{
    // PC VTF stores six cube faces. Its public GenerateSpheremap operation
    // does not generate the obsolete seventh sphere face. Hemisphere output
    // is a separate operation and must not be substituted here.
}

bool PostProcessVTF(CVTFImageStorage &image, const CVTFResources &resources,
    VtfProcessingOptions &options, VTFFileMetadata &metadata,
    bool generateSpheremap, LookDir_t lookDir, bool allowFixCubemapOrientation,
    bool loadedMipLevels, float alphaThreshold, float highFrequencyThreshold)
{
    if (!image.ImageData()) return false;
    const uint32 byteAlphaOptions = VtfProcessingOptions::OPT_SET_ALPHA_ONEOVERMIP |
        VtfProcessingOptions::OPT_PREMULT_ALPHA_MIPFRACTION;
    // These operations address RGBA bytes, not floating-point components.
    if (image.Format() != IMAGE_FORMAT_RGBA8888 && (options.flags0 & byteAlphaOptions)) return false;
    try
    {
        CVTFImageStorage staged = image;
        VtfProcessingOptions stagedOptions = options;
        if (staged.IsCubeMap())
        {
            if (allowFixCubemapOrientation && !staged.FixCubemapFaceOrientation()) return false;
            if (generateSpheremap) staged.GenerateSpheremap(lookDir);
        }
        if (!staged.NormalizeTopMipLevel()) return false;
        if (!loadedMipLevels && !GenerateVTFMipmaps(staged, resources, stagedOptions,
            alphaThreshold, highFrequencyThreshold)) return false;
        if (stagedOptions.flags0 & VtfProcessingOptions::OPT_SET_ALPHA_ONEOVERMIP)
            staged.PutOneOverMipLevelInAlpha();
        if (stagedOptions.flags0 & VtfProcessingOptions::OPT_PREMULT_ALPHA_MIPFRACTION)
            staged.PremultAlphaWithMipFraction(stagedOptions);
        Vector reflectivity;
        if (!staged.ComputeReflectivity(reflectivity)) return false;
        staged.ComputeAlphaFlags(stagedOptions);
        image = std::move(staged);
        options = stagedOptions;
        for (int channel=0; channel<3; ++channel) metadata.reflectivity[channel] = reflectivity[channel];
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
