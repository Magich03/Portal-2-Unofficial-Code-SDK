#include "bitmap/imageformat.h"
#include "image_encode_dxt.h"
#include <limits>
#include <new>
#include <vector>

bool ImageLoader::EncodeNormalDXT5(const unsigned char *source, unsigned char *destination, int width, int height)
{
    if (!source || !destination || width <= 0 || height <= 0 ||
        width > std::numeric_limits<int>::max() / 4 / height)
        return false;
    try
    {
        std::vector<unsigned char> packed(std::size_t(width) * height * 4);
        for (std::size_t i=0; i<packed.size(); i+=4)
        {
            // Native ATI ARGB_8888 is a word layout: raw byte 1 is G and
            // raw byte 2 is R. The normal codec stores them in green/alpha.
            packed[i]=0; packed[i+1]=source[i+1]; packed[i+2]=0; packed[i+3]=source[i+2];
        }
        return ConvertImageFormat(packed.data(), IMAGE_FORMAT_RGBA8888, destination, IMAGE_FORMAT_DXT5, width, height);
    }
    catch (const std::bad_alloc &) { return false; }
}

void ImageLoader::ConvertNormalMapARGB8888ToDXT5GA(const unsigned char *source, unsigned char *destination, int width, int height)
{
    EncodeNormalDXT5(source, destination, width, height);
}
