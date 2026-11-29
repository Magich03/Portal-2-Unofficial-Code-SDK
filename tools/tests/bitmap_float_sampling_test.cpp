#include "bitmap/floatbitmap.h"
#include <cstdio>
#include <cmath>
#include <limits>

static unsigned state = 0x192746ab;
static unsigned Next() { state = state * 1664525u + 1013904223u; return state; }

// Independent weighted-corner equation in double precision. The implementation
// uses successive float lerps; the archive also mixes SSE and x87 intermediates.
static double Expected(const FloatBitMap_t &image, float x, float y, float z, int component)
{
    const int ix = int(x), iy = int(y), iz = int(z);
    const double fx = double(x) - ix, fy = double(y) - iy, fz = double(z) - iz;
    double sum = 0;
    for (int dz = 0; dz < 2; ++dz)
        for (int dy = 0; dy < 2; ++dy)
            for (int dx = 0; dx < 2; ++dx)
                sum += image.Pixel(MIN(ix + dx, image.NumCols() - 1), MIN(iy + dy, image.NumRows() - 1),
                    MIN(iz + dz, image.NumSlices() - 1), component) *
                    (dx ? fx : 1 - fx) * (dy ? fy : 1 - fy) * (dz ? fz : 1 - fz);
    return sum;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    for (int test = 0; test < 64; ++test)
    {
        FloatBitMap_t image(1 + test / 8, 1 + test % 5, 1 + test % 3, test % 16);
        image.Clear(0.25f, -0.5f, 0.75f, 1.0f);
        for (int z = 0; z < image.NumSlices(); ++z)
            for (int y = 0; y < image.NumRows(); ++y)
                for (int x = 0; x < image.NumCols(); ++x)
                    for (int c = 0; c < 4; ++c)
                        if (image.HasAttributeData(static_cast<FBMAttribute_t>(c)))
                            image.Pixel(x, y, z, c) = (int(Next() % 8192) - 4096) / 128.0f;
        for (int sample = 0; sample < 128; ++sample)
        {
            const float x = (Next() % (image.NumCols() * 64)) / 64.0f;
            const float y = (Next() % (image.NumRows() * 64)) / 64.0f;
            const float z = (Next() % (image.NumSlices() * 64)) / 64.0f;
            float values[8];
            for (int c = 0; c < 4; ++c)
            {
                values[c * 2] = image.InterpolatedPixel(x, y, c);
                values[c * 2 + 1] = image.InterpolatedPixel(x, y, z, c);
                if (std::fabs(values[c * 2] - Expected(image, x, y, 0, c)) > 1e-5 ||
                    std::fabs(values[c * 2 + 1] - Expected(image, x, y, z, c)) > 1e-5) return 4;
            }
            if (fwrite(values, sizeof(values), 1, out) != 1) return 5;
        }
    }
#ifdef BITMAP_SOURCE_TEST
    FloatBitMap_t empty;
    if (empty.InterpolatedPixel(0, 0, 0) != 0) return 6;
    FloatBitMap_t image(2, 2, 2); image.Clear(1, 1, 1, 1);
    if (image.InterpolatedPixel(-1, 0, 0) != 0 || image.InterpolatedPixel(2, 0, 0) != 0 ||
        image.InterpolatedPixel(0, 0, 4) != 0 || image.InterpolatedPixel(0, 0, 2.0f, 0) != 0 ||
        image.InterpolatedPixel(std::numeric_limits<float>::quiet_NaN(), 0, 0) != 0 ||
        image.InterpolatedPixel(0, std::numeric_limits<float>::infinity(), 0) != 0) return 7;
#endif
    return fclose(out) ? 8 : 0;
}
