// Texture-format metadata for the Portal 2 SDK bitmap library.
// Field values verified against the Win32 reference bitmap library.
#include "bitmap/imageformat.h"

namespace
{
// ABI-visible historical values are intentional: ATI names follow the reference
// table, and R16F does not set the table float flag. IsFloatFormat is separate.
const ImageFormatInfo_t kImageFormats[] =
{
    { "UNKNOWN", 0, 0, 0, 0, 0, 0, 0, false, false, false }, // -1
    { "RGBA8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 0
    { "ABGR8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 1
    { "RGB888", 3, 8, 8, 8, 0, 0, 0, false, false, false }, // 2
    { "BGR888", 3, 8, 8, 8, 0, 0, 0, false, false, false }, // 3
    { "RGB565", 2, 5, 6, 5, 0, 0, 0, false, false, false }, // 4
    { "I8", 1, 0, 0, 0, 0, 0, 0, false, false, false }, // 5
    { "IA88", 2, 0, 0, 0, 8, 0, 0, false, false, false }, // 6
    { "P8", 1, 0, 0, 0, 0, 0, 0, false, false, false }, // 7
    { "A8", 1, 0, 0, 0, 8, 0, 0, false, false, false }, // 8
    { "RGB888_BLUESCREEN", 3, 8, 8, 8, 0, 0, 0, false, false, false }, // 9
    { "BGR888_BLUESCREEN", 3, 8, 8, 8, 0, 0, 0, false, false, false }, // 10
    { "ARGB8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 11
    { "BGRA8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 12
    { "DXT1", 0, 0, 0, 0, 0, 0, 0, true, false, false }, // 13
    { "DXT3", 0, 0, 0, 0, 8, 0, 0, true, false, false }, // 14
    { "DXT5", 0, 0, 0, 0, 8, 0, 0, true, false, false }, // 15
    { "BGRX8888", 4, 8, 8, 8, 0, 0, 0, false, false, false }, // 16
    { "BGR565", 2, 5, 6, 5, 0, 0, 0, false, false, false }, // 17
    { "BGRX5551", 2, 5, 5, 5, 0, 0, 0, false, false, false }, // 18
    { "BGRA4444", 2, 4, 4, 4, 4, 0, 0, false, false, false }, // 19
    { "DXT1_ONEBITALPHA", 0, 0, 0, 0, 0, 0, 0, true, false, false }, // 20
    { "BGRA5551", 2, 5, 5, 5, 1, 0, 0, false, false, false }, // 21
    { "UV88", 2, 8, 8, 0, 0, 0, 0, false, false, false }, // 22
    { "UVWQ8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 23
    { "RGBA16161616F", 8, 16, 16, 16, 16, 0, 0, false, true, false }, // 24
    { "RGBA16161616", 8, 16, 16, 16, 16, 0, 0, false, false, false }, // 25
    { "UVLX8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 26
    { "R32F", 4, 32, 0, 0, 0, 0, 0, false, true, false }, // 27
    { "RGB323232F", 12, 32, 32, 32, 0, 0, 0, false, true, false }, // 28
    { "RGBA32323232F", 16, 32, 32, 32, 32, 0, 0, false, true, false }, // 29
    { "RG1616F", 4, 16, 16, 0, 0, 0, 0, false, true, false }, // 30
    { "RG3232F", 8, 32, 32, 0, 0, 0, 0, false, true, false }, // 31
    { "RGBX8888", 4, 8, 8, 8, 0, 0, 0, false, false, false }, // 32
    { "NV_NULL", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 33
    { "ATI1N", 0, 0, 0, 0, 0, 0, 0, true, false, false }, // 34
    { "ATI2N", 0, 0, 0, 0, 0, 0, 0, true, false, false }, // 35
    { "RGBA1010102", 4, 10, 10, 10, 2, 0, 0, false, false, false }, // 36
    { "BGRA1010102", 4, 10, 10, 10, 2, 0, 0, false, false, false }, // 37
    { "R16F", 2, 16, 0, 0, 0, 0, 0, false, false, false }, // 38
    { "D16", 2, 0, 0, 0, 0, 16, 0, false, false, true }, // 39
    { "D15S1", 2, 0, 0, 0, 0, 15, 1, false, false, true }, // 40
    { "D32", 4, 0, 0, 0, 0, 32, 0, false, false, true }, // 41
    { "D24S8", 4, 0, 0, 0, 0, 24, 8, false, false, true }, // 42
    { "LINEAR_D24S8", 4, 0, 0, 0, 0, 24, 8, false, false, true }, // 43
    { "D24X8", 4, 0, 0, 0, 0, 24, 0, false, false, true }, // 44
    { "D24X4S4", 4, 0, 0, 0, 0, 24, 4, false, false, true }, // 45
    { "D24FS8", 4, 0, 0, 0, 0, 24, 8, false, false, true }, // 46
    { "D16_SHADOW", 2, 0, 0, 0, 0, 16, 0, false, false, true }, // 47
    { "D24X8_SHADOW", 4, 0, 0, 0, 0, 24, 0, false, false, true }, // 48
    { "LINEAR_BGRX8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 49
    { "LINEAR_RGBA8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 50
    { "LINEAR_ABGR8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 51
    { "LINEAR_ARGB8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 52
    { "LINEAR_BGRA8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 53
    { "LINEAR_RGB888", 3, 8, 8, 8, 0, 0, 0, false, false, false }, // 54
    { "LINEAR_BGR888", 3, 8, 8, 8, 0, 0, 0, false, false, false }, // 55
    { "LINEAR_BGRX5551", 2, 5, 5, 5, 0, 0, 0, false, false, false }, // 56
    { "LINEAR_I8", 1, 0, 0, 0, 0, 0, 0, false, false, false }, // 57
    { "LINEAR_RGBA16161616", 8, 16, 16, 16, 16, 0, 0, false, false, false }, // 58
    { "LE_BGRX8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 59
    { "LE_BGRA8888", 4, 8, 8, 8, 8, 0, 0, false, false, false }, // 60
};
static_assert(sizeof(kImageFormats) / sizeof(kImageFormats[0]) == NUM_IMAGE_FORMATS + 1,
    "Every image format, including UNKNOWN, requires metadata");
}

const ImageFormatInfo_t &ImageLoader::ImageFormatInfo(ImageFormat format)
{
    // DEFAULT is a tool-selection sentinel, not a concrete pixel layout.
    const int index = static_cast<int>(format);
    if (index < IMAGE_FORMAT_UNKNOWN || index >= NUM_IMAGE_FORMATS) return kImageFormats[0];
    return kImageFormats[index + 1];
}

// Historical conversion predicate; not a promise that every conversion is implemented.
bool ImageLoader::IsFormatValidForConversion(ImageFormat format) {
    switch (format) {
    case IMAGE_FORMAT_RGBA8888:
    case IMAGE_FORMAT_ABGR8888:
    case IMAGE_FORMAT_RGB888:
    case IMAGE_FORMAT_BGR888:
    case IMAGE_FORMAT_ARGB8888:
    case IMAGE_FORMAT_BGRA8888:
    case IMAGE_FORMAT_DXT1:
    case IMAGE_FORMAT_DXT3:
    case IMAGE_FORMAT_DXT5:
    case IMAGE_FORMAT_BGRX8888:
    case IMAGE_FORMAT_DXT1_ONEBITALPHA:
    case IMAGE_FORMAT_UV88:
    case IMAGE_FORMAT_UVWQ8888:
    case IMAGE_FORMAT_RGBA16161616F:
    case IMAGE_FORMAT_RGBA16161616:
    case IMAGE_FORMAT_UVLX8888:
        return true;
    default: return false;
    }
}
