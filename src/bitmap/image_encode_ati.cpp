#include "bitmap/imageformat.h"
#include "image_block_alpha.h"
#include "image_encode_dxt.h"
#include <cstring>
#include <limits>
#include <new>
#include <vector>

bool ImageLoader::EncodeATIxN(const unsigned char *source, unsigned char *destination,
    int width, int height, bool twoChannels)
{
    if (!source || !destination || width <= 0 || height <= 0 ||
        width > std::numeric_limits<int>::max() / 4 / height ||
        (width != 1 && width != 2 && width % 4) || (height != 1 && height != 2 && height % 4))
        return false;
    const unsigned columns = width < 4 ? 1 : width / 4;
    const unsigned rows = height < 4 ? 1 : height / 4;
    const unsigned blockBytes = twoChannels ? 16 : 8;
    try
    {
        std::vector<unsigned char> encoded(std::size_t(columns) * rows * blockBytes);
        for (unsigned by=0; by<rows; ++by) for (unsigned bx=0; bx<columns; ++bx)
        {
            unsigned char first[16], second[16];
            for (unsigned i=0; i<16; ++i)
            {
                const unsigned x=(bx*4+i%4)%width, y=(by*4+i/4)%height;
                const unsigned char *pixel=source+(std::size_t(y)*width+x)*4;
                // Native ATI2N writes G then R; ATI1N writes R alone.
                first[i]=pixel[twoChannels ? 1 : 2];second[i]=pixel[2];
            }
            unsigned char *block=encoded.data()+(std::size_t(by)*columns+bx)*blockBytes;
            Portal2TextureCodec::EncodeDXT5Alpha(first,block);
            if(twoChannels)Portal2TextureCodec::EncodeDXT5Alpha(second,block+8);
        }
        std::memcpy(destination,encoded.data(),encoded.size());
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
