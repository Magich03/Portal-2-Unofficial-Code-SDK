#include "image_resample_internal.h"
#include <cmath>
#include <climits>
#include <vector>

namespace {
bool ImageSize(int w, int h, int d, size_t &count)
{
    if (w <= 0 || h <= 0 || d <= 0) return false;
    count = static_cast<size_t>(w);
    for (int dimension : {h, d})
    {
        if (count > (INT_MAX / 4) / static_cast<size_t>(dimension)) return false;
        count *= dimension;
    }
    return count <= INT_MAX / 4;
}
bool PowerOfTwo(int n) { return n > 0 && (n & (n - 1)) == 0; }
unsigned char EncodeByte(float value)
{
    const float rounded = value + 0.5f;
    if (!std::isfinite(rounded) || rounded >= 2147483648.0f || rounded < -2147483648.0f) return 0;
    const int integer = static_cast<int>(rounded);
    return static_cast<unsigned char>(integer < 0 ? 0 : integer > 255 ? 255 : integer);
}
struct OwnedKernel {
    KernelInfo_t value{};
    bool owned = false;
    ~OwnedKernel() { if (owned) ImageLoader::CleanupNiceFilterKernel(&value); }
};
}

bool ImageLoader::ResampleRGBA8888(const ResampleInfo_t &info)
{
    size_t sourceCount, destCount;
    if (!info.m_pSrc || !info.m_pDest ||
        !ImageSize(info.m_nSrcWidth, info.m_nSrcHeight, info.m_nSrcDepth, sourceCount) ||
        !ImageSize(info.m_nDestWidth, info.m_nDestHeight, info.m_nDestDepth, destCount) ||
        !std::isfinite(info.m_flSrcGamma) || !std::isfinite(info.m_flDestGamma) ||
        info.m_flSrcGamma <= 0 || info.m_flDestGamma <= 0) return false;
    if (info.m_nSrcWidth == info.m_nDestWidth && info.m_nSrcHeight == info.m_nDestHeight &&
        info.m_nSrcDepth == info.m_nDestDepth)
    {
        GammaCorrectRGBA8888(info.m_pSrc, info.m_pDest, info.m_nSrcWidth, info.m_nSrcHeight,
            info.m_nSrcDepth, info.m_flSrcGamma, info.m_flDestGamma);
        return true;
    }
    if (!PowerOfTwo(info.m_nSrcWidth) || !PowerOfTwo(info.m_nSrcHeight) || !PowerOfTwo(info.m_nSrcDepth) ||
        !PowerOfTwo(info.m_nDestWidth) || !PowerOfTwo(info.m_nDestHeight) || !PowerOfTwo(info.m_nDestDepth) ||
        info.m_nSrcWidth < info.m_nDestWidth || info.m_nSrcHeight < info.m_nDestHeight ||
        info.m_nSrcDepth < info.m_nDestDepth) return false;
    const int wr = info.m_nSrcWidth / info.m_nDestWidth;
    const int hr = info.m_nSrcHeight / info.m_nDestHeight;
    const int dr = info.m_nSrcDepth == info.m_nDestDepth ? 0 : info.m_nSrcDepth / info.m_nDestDepth;
    float gamma[256];
    for (int i = 0; i < 256; ++i)
    {
        const float input = float(i) * (1.0f / 255.0f);
        gamma[i] = float(double(float(std::pow(double(input), double(info.m_flSrcGamma)))) * 255.0);
    }
    const bool nice = (info.m_nFlags & RESAMPLE_NICE_FILTER) != 0;
    const auto mode = info.m_nFlags & RESAMPLE_NORMALMAP ? detail::SampleMode::Normal :
        info.m_nFlags & RESAMPLE_ALPHATEST ? detail::SampleMode::AlphaTest : detail::SampleMode::Color;
    OwnedKernel kernel;
    float boxWeight = 1.0f / float(wr * hr * (dr ? dr : 1)), inverseWeight = 1.0f;
    if (nice)
    {
        ComputeNiceFilterKernel(float(wr), float(hr), float(dr), &kernel.value);
        kernel.owned = true;
        if (!kernel.value.m_pKernel) return false;
    }
    else kernel.value = {&boxWeight, &inverseWeight, wr, hr, dr ? dr : 1, 1};
    std::vector<float> coverage;
    if (mode == detail::SampleMode::AlphaTest) coverage.resize(sourceCount, 0.0f);
    const int diameter = kernel.value.m_nDiameter;
    const int xStart = wr / 2 - (diameter * wr) / 2;
    const int yStart = hr / 2 - (diameter * hr) / 2;
    const int zStart = dr / 2 - (diameter * dr) / 2;
    const float inverseGamma = 1.0f / info.m_flDestGamma;
    const float threshold = info.m_flAlphaThreshhold >= 0 ? info.m_flAlphaThreshhold * 255.0f : 102.0f;
    for (int z = 0; z < info.m_nDestDepth; ++z)
    {
        for (int y = 0; y < info.m_nDestHeight; ++y)
        for (int x = 0; x < info.m_nDestWidth; ++x)
        {
            float color[4];
            const int sx = xStart + x * wr, sy = yStart + y * hr, sz = zStart + z * dr;
            detail::AverageColor(kernel.value, info, sx, sy, sz, mode, nice, gamma, color);
            auto *dest = info.m_pDest + ((size_t(z) * info.m_nDestHeight + y) * info.m_nDestWidth + x) * 4;
            for (int c = 0; c < 4; ++c)
            {
                if (c == 3 && mode == detail::SampleMode::AlphaTest)
                    dest[c] = color[3] >= threshold ? 255 : 0;
                else
                {
                    float value = color[c];
                    if (c < 3 && mode != detail::SampleMode::Normal && !(value > 0)) value = 0;
                    value = (value - info.m_flColorGoal[c]) * info.m_flColorScale[c] + info.m_flColorGoal[c];
                    if (c < 3 && mode != detail::SampleMode::Normal)
                        value = float(std::pow(double(value * (1.0f / 255.0f)), double(inverseGamma))) * 255.0f;
                    dest[c] = EncodeByte(value);
                }
            }
            if (mode == detail::SampleMode::AlphaTest)
                detail::AddAlpha(kernel.value, info, sx, sy, sz, nice, float(dest[3]), coverage.data());
        }
        if (mode == detail::SampleMode::AlphaTest)
            detail::AdjustAlpha(kernel.value, info, wr, hr, dr, coverage.data());
    }
    return true;
}
