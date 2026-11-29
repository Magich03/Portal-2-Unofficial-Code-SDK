#include "bitmap/floatbitmap.h"
#include <cmath>

Vector FloatBitMap_t::AverageColor()
{
    Vector result(0.0f, 0.0f, 0.0f);
    if (NumCols() <= 0 || NumRows() <= 0 || NumSlices() <= 0)
        return result;

    // These historical image queries operate on slice zero, even for volumes.
    for (int y = 0; y < NumRows(); ++y)
        for (int x = 0; x < NumCols(); ++x)
            for (int component = 0; component < 3; ++component)
                result[component] += Pixel(x, y, 0, component);

    const float reciprocal = static_cast<float>(1.0 / (static_cast<double>(NumCols()) * NumRows()));
    result *= reciprocal;
    return result;
}

float FloatBitMap_t::BrightestColor()
{
    float brightest = 0.0f;
    if (NumSlices() <= 0)
        return brightest;
    for (int y = 0; y < NumRows(); ++y)
        for (int x = 0; x < NumCols(); ++x)
        {
            const float r = Pixel(x, y, 0, FBM_ATTR_RED);
            const float g = Pixel(x, y, 0, FBM_ATTR_GREEN);
            const float b = Pixel(x, y, 0, FBM_ATTR_BLUE);
            const float magnitude = std::sqrt((b * b + g * g) + r * r);
            brightest = brightest > magnitude ? brightest : magnitude;
        }
    return brightest;
}
