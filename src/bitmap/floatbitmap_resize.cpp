#include "bitmap/floatbitmap.h"

void FloatBitMap_t::ReSize(int width, int height)
{
    if (width <= 0 || height <= 0 || NumCols() <= 0 || NumRows() <= 0 || NumSlices() <= 0)
        return;

    // This API resizes slice zero into a two-dimensional RGBA image.
    FloatBitMap_t resized(width, height, 1, FBM_ATTR_RGBA_MASK);
    const float stepX = static_cast<float>(NumCols()) / width;
    const float stepY = static_cast<float>(NumRows()) / height;
    float sourceY = 0.0f;
    for (int y = 0; y < height; ++y, sourceY += stepY)
    {
        float sourceX = 0.0f;
        for (int x = 0; x < width; ++x, sourceX += stepX)
            for (int component = 0; component < FBM_ATTR_COUNT; ++component)
                resized.Pixel(x, y, 0, component) = InterpolatedPixel(sourceX, sourceY, component);
    }

    // FloatBitMap_t owns its CSOA allocations. An implicit struct copy/swap
    // would alias that storage and leave the image dangling after destruction.
    Init(width, height, 1, FBM_ATTR_RGBA_MASK);
    LoadFromFloatBitmap(&resized);
}
