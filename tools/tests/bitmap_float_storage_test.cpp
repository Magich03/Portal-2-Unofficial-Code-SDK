#include "bitmap/floatbitmap.h"
#include <cstdio>

static bool Snapshot(FILE *out, const FloatBitMap_t &image)
{
    int metadata[8] = {image.NumCols(), image.NumRows(), image.NumSlices(), image.GetAttributeMask(), -1, -1, -1, -1};
    image.ComputeValidAttributeList(metadata + 4);
    float pixels[216] = {};
    int cursor = 0;
    for (int z = 0; z < image.NumSlices(); ++z)
        for (int y = 0; y < image.NumRows(); ++y)
            for (int x = 0; x < image.NumCols(); ++x)
                for (int channel = 0; channel < 4; ++channel)
                    pixels[cursor++] = image.Pixel(x, y, z, channel);
    return fwrite(metadata, sizeof(metadata), 1, out) == 1 && fwrite(pixels, sizeof(pixels), 1, out) == 1;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    static_assert(sizeof(FloatBitMap_t) == 804, "Windows x86 storage layout");
    for (int test = 0; test < 128; ++test)
    {
        const int mask = test % 16, width = 1 + test / 16, height = 1 + test % 3, depth = 1 + test % 2;
        FloatBitMap_t source(width, height, depth), dest(width, height, depth, mask);
        if (dest.GetAttributeMask() != mask) return 4;
        if (!(mask & FBM_ATTR_ALPHA_MASK) && dest.ConstantValue(FBM_ATTR_ALPHA) != 1.0f) return 5;
        for (int z = 0; z < depth; ++z)
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x)
                    for (int c = 0; c < 4; ++c)
                        source.WritePixel(x, y, z, c, float(test * 16 + z * 8 + y * 4 + x) + c * 0.125f);
        dest.LoadFromFloatBitmap(&source);
        if (!Snapshot(out, dest)) return 6;
        dest.SetChannel((test / 16) % 4, -float(test) * 0.25f);
        if (!Snapshot(out, dest)) return 7;
        dest.Clear(0.125f, -0.25f, 2.0f, 0.75f);
        if (!Snapshot(out, dest)) return 8;
        FloatBitMap_t copy(&source);
        if (!Snapshot(out, copy)) return 9;
        for (int c = 0; c < 4; ++c)
        {
            if (source.PixelWrapped(-1, -1, -1, c) != source.Pixel(width - 1, height - 1, depth - 1, c)) return 10;
            if (source.PixelClamped(width + 3, height + 2, depth + 1, c) != source.Pixel(width - 1, height - 1, depth - 1, c)) return 11;
        }
        copy.Shutdown();
        if (copy.NumCols() || copy.NumRows() || copy.NumSlices() || copy.GetAttributeMask()) return 12;
    }
#ifdef BITMAP_SOURCE_TEST
    // Legacy CopyAttrFrom blindly copies a full destination allocation from a
    // constant source allocation. Verify safe constant expansion separately.
    for (int mask = 0; mask < 16; ++mask)
    {
        FloatBitMap_t source(17, 3, 2, mask);
        source.Clear(0.25f, 0.5f, 0.75f, 1.0f);
        FloatBitMap_t copy(&source);
        if (copy.GetAttributeMask() != FBM_ATTR_RGBA_MASK) return 13;
        for (int z = 0; z < 2; ++z)
            for (int y = 0; y < 3; ++y)
                for (int x = 0; x < 17; ++x)
                    for (int c = 0; c < 4; ++c)
                        if (copy.Pixel(x, y, z, c) != (c + 1) * 0.25f) return 14;
    }
#endif
    return fclose(out) ? 15 : 0;
}
