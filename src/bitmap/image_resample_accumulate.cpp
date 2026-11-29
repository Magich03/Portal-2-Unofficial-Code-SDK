#include "image_resample_internal.h"
#include <cstddef>
#include <cmath>

namespace ImageLoader { namespace detail {
namespace {
int Address(int coordinate, int size, bool clamp)
{
    if (!clamp) return coordinate & (size - 1);
    return coordinate < 0 ? 0 : coordinate >= size ? size - 1 : coordinate;
}
}
void AddAlpha(const KernelInfo_t &kernel, const ResampleInfo_t &info,
    int x, int y, int z, bool varyingWeights, float alpha, float *coverage)
{
    size_t weightIndex = 0;
    for (int dz = 0; dz < kernel.m_nDepth; ++dz)
    for (int dy = 0; dy < kernel.m_nHeight; ++dy)
    for (int dx = 0; dx < kernel.m_nWidth; ++dx, ++weightIndex)
    {
        const float weight = kernel.m_pInvKernel[varyingWeights ? weightIndex : 0];
        if (varyingWeights && weight == 0.0f) continue;
        const int sx = Address(x + dx, info.m_nSrcWidth, (info.m_nFlags & RESAMPLE_CLAMPS) != 0);
        const int sy = Address(y + dy, info.m_nSrcHeight, (info.m_nFlags & RESAMPLE_CLAMPT) != 0);
        const int sz = Address(z + dz, info.m_nSrcDepth, (info.m_nFlags & RESAMPLE_CLAMPU) != 0);
        const size_t index = (size_t(sz) * info.m_nSrcHeight + sy) * info.m_nSrcWidth + sx;
        coverage[index] = weight * alpha + coverage[index];
    }
}

void AdjustAlpha(const KernelInfo_t &kernel, const ResampleInfo_t &info,
    int widthRatio, int heightRatio, int depthRatio, float *coverage)
{
    const size_t count = size_t(info.m_nSrcWidth) * info.m_nSrcHeight * info.m_nSrcDepth;
    for (size_t i = 0; i < count; ++i)
        coverage[i] = std::fabs(coverage[i] - float(info.m_pSrc[i * 4 + 3]));
    const int xStart = widthRatio / 2 - (kernel.m_nDiameter * widthRatio) / 2;
    const int yStart = heightRatio / 2 - (kernel.m_nDiameter * heightRatio) / 2;
    const int zStart = depthRatio / 2 - (kernel.m_nDiameter * depthRatio) / 2;
    const float weight = 1.0f / float(widthRatio * heightRatio * (depthRatio ? depthRatio : 1));
    const float threshold = info.m_flAlphaHiFreqThreshhold >= 0 ? info.m_flAlphaHiFreqThreshhold * 255.0f : 102.0f;
    for (int z = 0; z < info.m_nDestDepth; ++z)
    for (int y = 0; y < info.m_nDestHeight; ++y)
    for (int x = 0; x < info.m_nDestWidth; ++x)
    {
        auto &alpha = info.m_pDest[((size_t(z) * info.m_nDestHeight + y) * info.m_nDestWidth + x) * 4 + 3];
        if (alpha == 255) continue;
        float error = 0;
        for (int dz = 0; dz < depthRatio; ++dz)
        for (int dy = 0; dy < heightRatio; ++dy)
        for (int dx = 0; dx < widthRatio; ++dx)
        {
            const int sx = Address(xStart + x * widthRatio + dx, info.m_nSrcWidth, (info.m_nFlags & RESAMPLE_CLAMPS) != 0);
            const int sy = Address(yStart + y * heightRatio + dy, info.m_nSrcHeight, (info.m_nFlags & RESAMPLE_CLAMPT) != 0);
            const int sz = Address(zStart + z * depthRatio + dz, info.m_nSrcDepth, (info.m_nFlags & RESAMPLE_CLAMPU) != 0);
            error = coverage[(size_t(sz) * info.m_nSrcHeight + sy) * info.m_nSrcWidth + sx] + error;
        }
        if (error * weight > threshold) alpha = 255;
    }
}

void AverageColor(const KernelInfo_t &kernel, const ResampleInfo_t &info,
    int x, int y, int z, SampleMode mode, bool varyingWeights,
    const float *gamma, float *result)
{
    for (int c = 0; c < 4; ++c) result[c] = 0.0f;
    size_t weightIndex = 0;
    for (int dz = 0; dz < kernel.m_nDepth; ++dz)
    for (int dy = 0; dy < kernel.m_nHeight; ++dy)
    for (int dx = 0; dx < kernel.m_nWidth; ++dx, ++weightIndex)
    {
        const float weight = kernel.m_pKernel[varyingWeights ? weightIndex : 0];
        if (varyingWeights && weight == 0.0f) continue;
        const int sx = Address(x + dx, info.m_nSrcWidth, (info.m_nFlags & RESAMPLE_CLAMPS) != 0);
        const int sy = Address(y + dy, info.m_nSrcHeight, (info.m_nFlags & RESAMPLE_CLAMPT) != 0);
        const int sz = Address(z + dz, info.m_nSrcDepth, (info.m_nFlags & RESAMPLE_CLAMPU) != 0);
        const auto *pixel = info.m_pSrc + ((size_t(sz) * info.m_nSrcHeight + sy) * info.m_nSrcWidth + sx) * 4;
        for (int c = 0; c < 3; ++c)
        {
            const float value = mode == SampleMode::Normal ? float(pixel[c]) : gamma[pixel[c]];
            result[c] = value * weight + result[c];
        }
        if (mode == SampleMode::AlphaTest)
        {
            if (pixel[3] > 192) result[3] = weight * 255.0f + result[3];
        }
        else result[3] = float(pixel[3]) * weight + result[3];
    }
}
} }
