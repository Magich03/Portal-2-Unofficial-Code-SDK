#include "bitmap/floatbitmap.h"
#include <cmath>

namespace
{
bool ValidCoordinate(float value, int size)
{
    return std::isfinite(value) && value >= 0.0f && value < size;
}

float Blend(float first, float second, float fraction)
{
    return first + (second - first) * fraction;
}

float SamplePlane(const FloatBitMap_t &image, int x0, int x1, int y0, int y1,
                  int z, int component, float fx, float fy)
{
    const float top = Blend(image.Pixel(x0, y0, z, component), image.Pixel(x1, y0, z, component), fx);
    const float bottom = Blend(image.Pixel(x0, y1, z, component), image.Pixel(x1, y1, z, component), fx);
    return Blend(top, bottom, fy);
}
}

float FloatBitMap_t::InterpolatedPixel(float x, float y, int component) const
{
    if (component < 0 || component >= FBM_ATTR_COUNT || NumSlices() <= 0 ||
        !ValidCoordinate(x, NumCols()) || !ValidCoordinate(y, NumRows()))
        return 0.0f;
    const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
    const int x1 = MIN(x0 + 1, NumCols() - 1), y1 = MIN(y0 + 1, NumRows() - 1);
    return SamplePlane(*this, x0, x1, y0, y1, 0, component, x - x0, y - y0);
}

float FloatBitMap_t::InterpolatedPixel(float x, float y, float z, int component) const
{
    if (component < 0 || component >= FBM_ATTR_COUNT || !ValidCoordinate(x, NumCols()) ||
        !ValidCoordinate(y, NumRows()) || !ValidCoordinate(z, NumSlices()))
        return 0.0f;
    const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y)), z0 = static_cast<int>(std::floor(z));
    const int x1 = MIN(x0 + 1, NumCols() - 1), y1 = MIN(y0 + 1, NumRows() - 1), z1 = MIN(z0 + 1, NumSlices() - 1);
    const float front = SamplePlane(*this, x0, x1, y0, y1, z0, component, x - x0, y - y0);
    const float back = SamplePlane(*this, x0, x1, y0, y1, z1, component, x - x0, y - y0);
    return Blend(front, back, z - z0);
}
