#include "bitmap/imageformat.h"
#include <climits>
#include <cstdint>

bool ImageLoader::ResampleRGBA16161616(const ResampleInfo_t &info)
{
    const int sw = info.m_nSrcWidth, sh = info.m_nSrcHeight;
    const int dw = info.m_nDestWidth, dh = info.m_nDestHeight;
    if (!info.m_pSrc || !info.m_pDest || dw <= 0 || dh <= 0 || sw < dw || sh < dh ||
        std::uint64_t(sw) * sh > INT_MAX / 8)
        return false;
    const int nx = sw / dw, ny = sh / dh, samples = nx * ny;
    const auto *src = reinterpret_cast<const std::uint16_t *>(info.m_pSrc);
    auto *dst = reinterpret_cast<std::uint16_t *>(info.m_pDest);
    // Like the floating-point variants, this API processes one 2D plane and
    // ignores gamma, depth, color adjustment and RGBA8888 filter flags.
    for (int y = 0; y < dh; ++y)
    for (int x = 0; x < dw; ++x)
    {
        std::uint32_t sum[4] = {};
        for (int dy = 0; dy < ny; ++dy)
        for (int dx = 0; dx < nx; ++dx)
        {
            const auto *p = src + ((y * ny + dy) * sw + x * nx + dx) * 4;
            for (int c = 0; c < 4; ++c) sum[c] += p[c];
        }
        for (int c = 0; c < 4; ++c)
        {
            // Preserve the reference's 32-bit wrapping accumulation and signed
            // division without invoking C++ signed-overflow behavior.
            const std::int64_t signedSum = sum[c] <= INT32_MAX ? std::int64_t(sum[c]) :
                std::int64_t(sum[c]) - (std::int64_t(1) << 32);
            const std::int64_t average = signedSum / samples;
            dst[(y * dw + x) * 4 + c] = static_cast<std::uint16_t>(
                average < 0 ? 0 : average > 65535 ? 65535 : average);
        }
    }
    return true;
}
