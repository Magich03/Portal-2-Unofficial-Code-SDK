#include "bitmap/imageformat.h"
#include <cmath>
#include <climits>
#include <cstdint>
#include <memory>

void ImageLoader::ComputeNiceFilterKernel(float wr, float hr, float dr, KernelInfo_t *out)
{
    if (!out) return;
    *out = KernelInfo_t{};
    const float ratios[] = {wr, hr, dr};
    int dims[3]; float start[3], step[3], volume = 1.0f;
    for (int axis = 0; axis < 3; ++axis)
    {
        const float ratio = ratios[axis];
        if (!std::isfinite(ratio) || ratio < 0 || ratio >= float(INT_MAX / 6)) return;
        dims[axis] = ratio > 1 ? static_cast<int>(6.0f * ratio) : 1;
        step[axis] = ratio > 1 ? 1.0f / ratio : 0.0f;
        start[axis] = ratio > 1 ? (6.0f - step[axis]) * -0.5f : 0.0f;
        if (ratio > 1) volume *= ratio;
    }
    size_t count = 1;
    for (int dimension : dims)
    {
        if (count > (INT_MAX / sizeof(float)) / static_cast<size_t>(dimension)) return;
        count *= static_cast<size_t>(dimension);
    }
    std::unique_ptr<float[]> kernel(new float[static_cast<size_t>(count)]);
    std::unique_ptr<float[]> inverse(new float[static_cast<size_t>(count)]);
    float sum = 0.0f, z = start[2]; size_t index = 0;
    for (int iz = 0; iz < dims[2]; ++iz, z += step[2])
    {
        float y = start[1];
        for (int iy = 0; iy < dims[1]; ++iy, y += step[1])
        {
            float x = start[0];
            for (int ix = 0; ix < dims[0]; ++ix, x += step[0], ++index)
            {
                const float radius = std::sqrt((x * x + z * z) + y * y);
                float weight = 0;
                if (radius <= 3.0f)
                {
                    const float angle = static_cast<float>(double(radius) * 3.14159265358979323846);
                    if (angle == 0) weight = 1.0f;
                    else
                    {
                        const float reciprocal = 1.0f / angle;
                        // Round the first product before scaling. On x86 a CRT sine
                        // return can otherwise keep this multiplication in an x87
                        // register, unlike the native single-precision sequence.
                        const volatile float windowProduct = static_cast<float>(std::sin(double(angle * (1.0f / 3.0f)))) * reciprocal;
                        const float window = windowProduct * 3.0f;
                        const float sinc = static_cast<float>(std::sin(double(angle))) * reciprocal;
                        weight = window * sinc;
                    }
                    sum += weight;
                }
                kernel[index] = weight;
            }
        }
    }
    const float normalization = sum != 0 ? 1.0f / sum : 1.0f;
    for (size_t i = 0; i < count; ++i)
    {
        kernel[i] *= normalization;
        inverse[i] = kernel[i] * volume;
    }
    // Each result owns its arrays; no global cache or cache-key aliasing.
    out->m_pKernel = kernel.release(); out->m_pInvKernel = inverse.release();
    out->m_nWidth = dims[0]; out->m_nHeight = dims[1]; out->m_nDepth = dims[2];
    out->m_nDiameter = 6;
}

void ImageLoader::CleanupNiceFilterKernel(KernelInfo_t *kernel)
{
    if (!kernel) return;
    delete[] kernel->m_pKernel;
    delete[] kernel->m_pInvKernel;
    *kernel = KernelInfo_t{};
}
