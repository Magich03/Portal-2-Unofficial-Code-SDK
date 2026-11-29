#pragma once
#include "bitmap/imageformat.h"

namespace ImageLoader { namespace detail {
// Shared accumulation stage for the RGBA8888 resampler. Source dimensions must
// be positive powers of two; gamma has 256 entries and result has four floats.
enum class SampleMode { Color, Normal, AlphaTest };
void AddAlpha(const KernelInfo_t &kernel, const ResampleInfo_t &info,
    int x, int y, int z, bool varyingWeights, float alpha, float *coverage);
void AdjustAlpha(const KernelInfo_t &kernel, const ResampleInfo_t &info,
    int widthRatio, int heightRatio, int depthRatio, float *coverage);
void AverageColor(const KernelInfo_t &kernel, const ResampleInfo_t &info,
    int x, int y, int z, SampleMode mode, bool varyingWeights,
    const float *gamma, float *result);
} }
