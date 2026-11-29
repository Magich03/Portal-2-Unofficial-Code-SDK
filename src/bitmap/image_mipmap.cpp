// Gamma-aware box-filtered mip chains. Every level samples the original image.
#include "bitmap/imageformat.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>
namespace {
bool PowerOfTwo(int value) { return value > 0 && (value & (value - 1)) == 0; }

}
void ImageLoader::GenerateMipmapLevels(unsigned char *source, unsigned char *dest, int width,
    int height, int depth, ImageFormat format, float sourceGamma, float targetGamma, int levels)
{
    if (!source || !dest || width <= 0 || height <= 0 || depth <= 0 || levels < 0 ||
        !std::isfinite(sourceGamma) || !std::isfinite(targetGamma) || sourceGamma <= 0 || targetGamma <= 0) return;
    const std::uint64_t pixels = std::uint64_t(width) * height * depth;
    if (pixels > std::numeric_limits<int>::max() / 4) return;
    if (levels != 1 && (!PowerOfTwo(width) || !PowerOfTwo(height) || !PowerOfTwo(depth))) return;
    std::vector<unsigned char> original(source, source + size_t(pixels) * 4);
    std::vector<unsigned char> filtered(size_t(pixels) * 4);
    int w = width, h = height, d = depth;
    int count = levels ? levels : GetNumMipMapLevels(width, height, depth);
    for (int level = 0; level < count; ++level) {
        ResampleInfo_t info;
        info.m_pSrc = original.data(); info.m_pDest = filtered.data();
        info.m_nSrcWidth = width; info.m_nSrcHeight = height; info.m_nSrcDepth = depth;
        info.m_nDestWidth = w; info.m_nDestHeight = h; info.m_nDestDepth = d;
        info.m_flSrcGamma = sourceGamma; info.m_flDestGamma = targetGamma;
        // Equal-size gamma correction leaves alpha unchanged; initialize it.
        if (w == width && h == height && d == depth)
            std::memcpy(filtered.data(), original.data(), original.size());
        if (!ResampleRGBA8888(info)) return;
        // The reference conversion call covers width*height; depth determines
        // sampling and destination mip offsets but is not folded into height.
        if (!ConvertImageFormat(filtered.data(), IMAGE_FORMAT_RGBA8888, dest, format, w, h)) return;
        dest += GetMemRequired(w, h, d, format, false);
        w = (std::max)(1, w / 2); h = (std::max)(1, h / 2); d = (std::max)(1, d / 2);
    }
}
