#include "bitmap/floatbitmap.h"
#include <cstdio>
#include <cmath>
#include <cstring>

static int CheckStorageOwnership()
{
    FloatBitMap_t image(7, 2, 1, FBM_ATTR_RGBA_MASK);
    image.Clear(0.25f, 0.5f, 0.75f, 1.0f);
    image.ReSize(7, 1);
    float before[28];
    for (int x = 0; x < 7; ++x)
        for (int c = 0; c < 4; ++c)
            before[4 * x + c] = image.Pixel(x, 0, 0, c);
    for (int allocation = 0; allocation < 16; ++allocation)
    {
        FloatBitMap_t unrelated(7, 1, 1, FBM_ATTR_RGBA_MASK);
        unrelated.Clear(-100.0f, -200.0f, -300.0f, -400.0f);
        for (int x = 0; x < 7; ++x)
            for (int c = 0; c < 4; ++c)
                if (image.Pixel(x, 0, 0, c) != before[4 * x + c])
                {
                    fprintf(stderr, "ownership failure allocation=%d pixel=(%d,%d) before=%.9g after=%.9g same_pixel_address=%d\n",
                        allocation, x, c, before[4 * x + c], image.Pixel(x, 0, 0, c),
                        &image.Pixel(x, 0, 0, c) == &unrelated.Pixel(x, 0, 0, c));
                    return 9;
                }
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !std::strcmp(argv[1], "--ownership")) return CheckStorageOwnership();
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    for (int test = 0; test < 32; ++test)
    {
        const int w = 1 + test % 7, h = 1 + test % 5;
        const int nw = 1 + test % 9, nh = 1 + test % 6;
        FloatBitMap_t image(w, h, 1 + test % 2, test % 16);
        image.Clear(0.25f, 0.5f, 0.75f, 1.0f);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int c = 0; c < 4; ++c)
                    if (image.HasAttributeData(static_cast<FBMAttribute_t>(c)))
                        image.Pixel(x, y, 0, c) = float(x + 3 * y + c) * 0.125f;
        double expected[216] = {};
        int at = 0;
        float sy = 0;
        for (int y = 0; y < nh; ++y, sy += float(h) / nh)
        {
            float sx = 0;
            for (int x = 0; x < nw; ++x, sx += float(w) / nw)
                for (int c = 0; c < 4; ++c)
                {
                    const int x0 = int(std::floor(sx)), y0 = int(std::floor(sy));
                    const double fx = double(sx) - x0, fy = double(sy) - y0;
                    double value = 0;
                    for (int dy = 0; dy < 2; ++dy)
                        for (int dx = 0; dx < 2; ++dx)
                            value += image.Pixel(MIN(x0 + dx, w - 1), MIN(y0 + dy, h - 1), 0, c)
                                * (dx ? fx : 1 - fx) * (dy ? fy : 1 - fy);
                    expected[at++] = value;
                }
        }
        image.ReSize(nw, nh);
        if (image.NumCols() != nw || image.NumRows() != nh || image.NumSlices() != 1 || image.GetAttributeMask() != 15) return 4;
#ifdef BITMAP_SOURCE_TEST
        // Reusing allocations must not alter the resized image's owned storage.
        for (int allocation = 0; allocation < 16; ++allocation)
        {
            FloatBitMap_t scratch(nw, nh, 1, FBM_ATTR_RGBA_MASK);
            scratch.Clear(-100.0f, -200.0f, -300.0f, -400.0f);
        }
        // Invalid requests leave an existing image intact.
        image.ReSize(0, nh);
        image.ReSize(nw, -1);
        if (image.NumCols() != nw || image.NumRows() != nh) return 8;
#endif
        float values[216] = {};
        at = 0;
        for (int y = 0; y < nh; ++y)
            for (int x = 0; x < nw; ++x)
                for (int c = 0; c < 4; ++c, ++at)
                {
                    values[at] = image.Pixel(x, y, 0, c);
                    if (!std::isfinite(values[at]) || std::fabs(values[at] - expected[at]) > 1e-5f)
                    {
                        fprintf(stderr, "resize fixture=%d input=%dx%d output=%dx%d mask=%d pixel=(%d,%d,%d) actual=%.9g expected=%.9g\n",
                            test, w, h, nw, nh, test % 16, x, y, c, values[at], expected[at]);
                        return 5;
                    }
                }
        if (fwrite(values, sizeof(values), 1, out) != 1) return 6;
    }
    return fclose(out) ? 7 : 0;
}
