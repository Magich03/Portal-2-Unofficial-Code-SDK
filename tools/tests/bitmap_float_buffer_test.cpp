#include "bitmap/floatbitmap.h"
#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    const ImageFormat formats[] = {IMAGE_FORMAT_RGBA8888, IMAGE_FORMAT_ABGR8888,
        IMAGE_FORMAT_BGRA8888, IMAGE_FORMAT_RGB888, IMAGE_FORMAT_BGR888,
        IMAGE_FORMAT_BGRX8888, IMAGE_FORMAT_UV88, IMAGE_FORMAT_UVWQ8888, IMAGE_FORMAT_UVLX8888};
    const int strides[] = {4,4,4,3,3,4,2,4,4};
    const float gammas[] = {1.0f, 2.2f, 0.5f};
    for (int f = 0; f < 9; ++f)
        for (int mask = 0; mask < 16; ++mask)
            for (int g = 0; g < 3; ++g)
            {
                unsigned char input[48], encoded[64];
                for (int i = 0; i < 48; ++i) input[i] = static_cast<unsigned char>(i * 31 + mask * 17 + g * 53);
                memset(encoded, 0xa5, sizeof(encoded));
                FloatBitMap_t image(3, 2, 2, mask);
                image.Clear(0.25f, 0.5f, 0.75f, 1.0f);
                image.LoadFromBuffer(input, 12 * strides[f], formats[f], gammas[g]);
                float values[48]; int at = 0;
                for (int z = 0; z < 2; ++z)
                    for (int y = 0; y < 2; ++y)
                        for (int x = 0; x < 3; ++x)
                            for (int c = 0; c < 4; ++c)
                            {
                                values[at++] = image.Pixel(x, y, z, c);
                                if (!(mask & (1 << c)) && image.Pixel(x, y, z, c) != (c + 1) * 0.25f) return 4;
                            }
                image.WriteToBuffer(encoded, 12 * strides[f], formats[f], gammas[g]);
                for (int i = 12 * strides[f]; i < 64; ++i) if (encoded[i] != 0xa5) return 5;
                if (fwrite(values, sizeof(values), 1, out) != 1 || fwrite(encoded, 48, 1, out) != 1) return 6;
#ifdef BITMAP_SOURCE_TEST
                unsigned char previous[64]; memcpy(previous, encoded, sizeof(encoded));
                image.WriteToBuffer(encoded, 12 * strides[f] - 1, formats[f], gammas[g]);
                if (memcmp(previous, encoded, sizeof(encoded))) return 7;
                image.LoadFromBuffer(input, 12 * strides[f] - 1, formats[f], gammas[g]);
                at = 0;
                for (int z = 0; z < 2; ++z)
                    for (int y = 0; y < 2; ++y)
                        for (int x = 0; x < 3; ++x)
                            for (int c = 0; c < 4; ++c)
                                if (values[at++] != image.Pixel(x,y,z,c)) return 8;
#endif
            }
    return fclose(out) ? 9 : 0;
}
