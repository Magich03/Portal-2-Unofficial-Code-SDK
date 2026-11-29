#include "bitmap/imageformat.h"
#include <climits>
#include <cstdint>

namespace
{
template<int Channels>
bool ResampleFloat(const ImageLoader::ResampleInfo_t &info)
{
    const int sw = info.m_nSrcWidth, sh = info.m_nSrcHeight;
    const int dw = info.m_nDestWidth, dh = info.m_nDestHeight;
    if (!info.m_pSrc || !info.m_pDest || dw <= 0 || dh <= 0 || sw < dw || sh < dh ||
        std::uint64_t(sw) * sh > INT_MAX / (Channels * sizeof(float)))
        return false;
    const int nx = sw / dw, ny = sh / dh;
    const float weight = 1.0f / static_cast<float>(nx * ny);
    const float *src = reinterpret_cast<const float *>(info.m_pSrc);
    float *dst = reinterpret_cast<float *>(info.m_pDest);
    // These float APIs are two-dimensional box filters. The reference ignores
    // depth, gamma, color adjustment and flags (which belong to RGBA8888).
    for (int y = 0; y < dh; ++y)
    for (int x = 0; x < dw; ++x)
    {
        float sum[Channels] = {};
        for (int dy = 0; dy < ny; ++dy)
        for (int dx = 0; dx < nx; ++dx)
        {
            const float *pixel = src + ((y * ny + dy) * sw + x * nx + dx) * Channels;
            for (int c = 0; c < Channels; ++c) sum[c] = pixel[c] + sum[c];
        }
        for (int c = 0; c < Channels; ++c)
            dst[(y * dw + x) * Channels + c] = weight * sum[c];
    }
    return true;
}
}

bool ImageLoader::ResampleRGB323232F(const ResampleInfo_t &info)
{
    return ResampleFloat<3>(info);
}

bool ImageLoader::ResampleRGBA32323232F(const ResampleInfo_t &info)
{
    return ResampleFloat<4>(info);
}
