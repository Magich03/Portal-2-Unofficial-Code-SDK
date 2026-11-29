#include "bitmap/floatbitmap.h"
#include <cmath>
#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb");
    if (!out) return 3;
    for (int fixture = 0; fixture < 256; ++fixture)
    {
        const int w = 1 + fixture % 13, h = 1 + fixture % 9, d = 1 + fixture % 3;
        FloatBitMap_t image(w, h, d, fixture % 16);
        image.Clear(0.25f, -0.5f, 0.75f, 1.0f);
        float before[1404] = {};
        int at = 0;
        double sums[3] = {}, maximumSquared = 0;
        for (int z = 0; z < d; ++z)
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    double squared = 0;
                    for (int c = 0; c < 4; ++c)
                    {
                        if (image.HasAttributeData(static_cast<FBMAttribute_t>(c)))
                            image.Pixel(x, y, z, c) = z ? 1000.0f : float((x * 31 + y * 17 + c * 101 + fixture * 7) % 1025 - 512) / 16.0f;
                        const float value = image.Pixel(x, y, z, c);
                        before[at++] = value;
                        if (z == 0 && c < 3) { sums[c] += value; squared += double(value) * value; }
                    }
                    if (z == 0 && squared > maximumSquared) maximumSquared = squared;
                }
        const Vector mean = image.AverageColor();
        float actual[4] = {mean.x, mean.y, mean.z, image.BrightestColor()};
        for (int c = 0; c < 4; ++c)
        {
            const double expected = c < 3 ? sums[c] / (w * h) : std::sqrt(maximumSquared);
            if (!std::isfinite(actual[c]) || std::fabs(actual[c] - expected) > 1e-5)
            {
                fprintf(stderr, "fixture=%d channel=%d actual=%.9g expected=%.17g\n", fixture, c, actual[c], expected);
                return 4;
            }
        }
        at = 0;
        for (int z = 0; z < d; ++z)
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    for (int c = 0; c < 4; ++c, ++at)
                        if (std::memcmp(&before[at], &image.Pixel(x, y, z, c), sizeof(float))) return 5;
        if (fwrite(actual, sizeof(actual), 1, out) != 1) return 6;
    }
#ifdef BITMAP_SOURCE_TEST
    FloatBitMap_t empty;
    const Vector mean = empty.AverageColor();
    if (mean.x || mean.y || mean.z || empty.BrightestColor()) return 7;
#endif
    return fclose(out) ? 8 : 0;
}
