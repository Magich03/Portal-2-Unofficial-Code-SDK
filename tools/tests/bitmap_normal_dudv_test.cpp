#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <climits>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb");
    if (!out) return 3;
    using Convert = void (*)(const unsigned char *, int, int, unsigned char *);
    const Convert functions[] = {ImageLoader::ConvertNormalMapRGBA8888ToDUDVMapUVWQ8888,
        ImageLoader::ConvertNormalMapRGBA8888ToDUDVMapUVLX8888,
        ImageLoader::ConvertNormalMapRGBA8888ToDUDVMapUV88};
    const int widths[] = {0, 1, 7, 16, 256};
    const int heights[] = {0, 1, 3};
    for (int op = 0; op < 3; ++op)
    for (int width : widths)
    for (int height : heights)
    for (int alias = 0; alias < 2; ++alias)
    for (int seed = 0; seed < 16; ++seed)
    {
        unsigned char source[3104], original[3104], target[3104], expected[3104];
        for (int i = 0; i < 3104; ++i) source[i] = static_cast<unsigned char>(i * 37 + seed * 17 + i / 256);
        memcpy(original, source, sizeof(source));
        memset(target, 0xCD, sizeof(target));
        unsigned char *dst = alias ? source : target;
        memcpy(expected, dst, sizeof(expected));
        const int stride = op == 2 ? 2 : 4;
        for (int i = 0; i < width * height; ++i)
        {
            const unsigned char *s = original + 16 + i * 4;
            unsigned char *d = expected + 16 + i * stride;
            d[0] = static_cast<unsigned char>(s[0] - 127);
            d[1] = static_cast<unsigned char>(s[1] - 127);
            if (op == 0) { d[2] = static_cast<unsigned char>(s[2] - 127); d[3] = static_cast<unsigned char>(s[3] - 127); }
            if (op == 1) { d[2] = s[3]; d[3] = 255; }
        }
        functions[op](source + 16, width, height, dst + 16);
        if (memcmp(dst, expected, sizeof(expected))) return 4;
        if (!alias && memcmp(source, original, sizeof(source))) return 5;
        if (fwrite(dst, sizeof(expected), 1, out) != 1) return 6;
    }
#ifdef BITMAP_SOURCE_TEST
    for (Convert f : functions)
    {
        unsigned char data[16], before[16];
        memset(data, 0xBA, sizeof(data)); memcpy(before, data, sizeof(data));
        f(data, -1, -1, data); f(data, INT_MAX, 2, data);
        f(nullptr, 1, 1, data); f(data, 1, 1, nullptr);
        if (memcmp(data, before, sizeof(data))) return 7;
    }
#endif
    if (fclose(out)) return 8;
    puts("1440 DUDV cases: exact values, all byte values, in-place conversion, guards and source preservation.");
}
