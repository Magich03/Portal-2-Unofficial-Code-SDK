// Texture endian operations; element counts follow the public image API.
#include "bitmap/imageformat.h"
#include <algorithm>
namespace {
void SwapElements(unsigned char *data, int size, int width, int stride, int element) {
    if (!data || size <= 0 || !element || width < 0 || stride < 0) return;
    const int rows = stride ? size / stride : 1;
    const int count = stride ? width : size / element;
    if (stride && count > stride / element) return;
    for (int row = 0; row < rows; ++row) {
        auto *start = data + row * stride;
        for (int i = 0; i < count; ++i)
            std::reverse(start + i * element, start + (i + 1) * element);
    }
}
}
void ImageLoader::PreConvertSwapImageData(unsigned char *, int, ImageFormat, int, int) {
    // The reference performs no pre-conversion endian transform on this API.
}
void ImageLoader::PostConvertSwapImageData(unsigned char *data, int size, ImageFormat format, int width, int stride) {
    int element = 0;
    switch (format) {
    case IMAGE_FORMAT_DXT1:
    case IMAGE_FORMAT_DXT3:
    case IMAGE_FORMAT_DXT5:
    case IMAGE_FORMAT_DXT1_ONEBITALPHA:
    case IMAGE_FORMAT_UV88:
    case IMAGE_FORMAT_RGBA16161616:
    case IMAGE_FORMAT_ATI2N:
    case IMAGE_FORMAT_ATI1N:
        element = 2; break;
    case IMAGE_FORMAT_BGRA8888:
    case IMAGE_FORMAT_BGRX8888:
    case IMAGE_FORMAT_UVWQ8888:
    case IMAGE_FORMAT_UVLX8888:
        element = 4; break;
    default: return;
    }
    SwapElements(data, size, width, stride, element);
}
void ImageLoader::ByteSwapImageData(unsigned char *data, int size, ImageFormat format, int width, int stride) {
    int element = 0;
    switch (format) {
    case IMAGE_FORMAT_IA88:
    case IMAGE_FORMAT_DXT1:
    case IMAGE_FORMAT_DXT3:
    case IMAGE_FORMAT_DXT5:
    case IMAGE_FORMAT_BGR565:
    case IMAGE_FORMAT_BGRX5551:
    case IMAGE_FORMAT_BGRA4444:
    case IMAGE_FORMAT_DXT1_ONEBITALPHA:
    case IMAGE_FORMAT_BGRA5551:
    case IMAGE_FORMAT_UV88:
    case IMAGE_FORMAT_RGBA16161616F:
    case IMAGE_FORMAT_RGBA16161616:
    case IMAGE_FORMAT_ATI2N:
    case IMAGE_FORMAT_ATI1N:
        element = 2; break;
    case IMAGE_FORMAT_BGRA8888:
    case IMAGE_FORMAT_BGRX8888:
    case IMAGE_FORMAT_UVWQ8888:
    case IMAGE_FORMAT_UVLX8888:
    case IMAGE_FORMAT_R32F:
    case IMAGE_FORMAT_RGBA32323232F:
        element = 4; break;
    default: return;
    }
    SwapElements(data, size, width, stride, element);
}
