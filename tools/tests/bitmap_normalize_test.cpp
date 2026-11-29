#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <climits>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb");
    if (!out) return 3;
    // Exhaust the RGB domain, including the zero vector and all signed axes.
    for (int r = 0; r < 256; ++r)
    for (int g = 0; g < 256; ++g)
    {
        unsigned char pixels[1056];
        memset(pixels, 0xAC, sizeof(pixels));
        for (int b = 0; b < 256; ++b)
        {
            unsigned char *p = pixels + 16 + b * 4;
            p[0] = r; p[1] = g; p[2] = b; p[3] = static_cast<unsigned char>(r + g + b);
        }
        ImageLoader::NormalizeNormalMapRGBA8888(pixels + 16, 256);
        for (int i = 0; i < 16; ++i)
            if (pixels[i] != 0xAC || pixels[1040+i] != 0xAC) return 4;
        for (int b = 0; b < 256; ++b)
            if (pixels[19+b*4] != static_cast<unsigned char>(r+g+b)) return 5;
        if (r == 128 && g == 128)
            for (int c = 0; c < 3; ++c) if (pixels[16+128*4+c] != 128) return 6;
        if (fwrite(pixels, sizeof(pixels), 1, out) != 1) return 7;
    }
    unsigned char data[16], before[16];
    memset(data, 0xBA, sizeof(data)); memcpy(before, data, sizeof(data));
    ImageLoader::NormalizeNormalMapRGBA8888(data, 0);
#ifdef BITMAP_SOURCE_TEST
    ImageLoader::NormalizeNormalMapRGBA8888(data, -1);
    ImageLoader::NormalizeNormalMapRGBA8888(data, INT_MAX);
    ImageLoader::NormalizeNormalMapRGBA8888(nullptr, 1);
#endif
    if (memcmp(data, before, sizeof(data))) return 8;
    if (fclose(out)) return 9;
    puts("All 16777216 RGB values normalized; alpha preservation, guards, neutral normal and zero-count checks passed.");
}
