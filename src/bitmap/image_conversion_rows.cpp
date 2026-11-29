// Byte-channel row conversions; no alignment or host-endian assumptions.
#include "image_conversion_rows.h"

namespace
{
template<int SrcBytes, int DstBytes, int C0, int C1, int C2, int C3 = -2>
void ConvertRow(const unsigned char *src, unsigned char *dst, int pixels)
{
    constexpr int channels[] = {C0, C1, C2, C3};
    for (int i = 0; i < pixels; ++i, src += SrcBytes, dst += DstBytes)
        for (int channel = 0; channel < DstBytes; ++channel)
        {
            const int index = channels[channel];
            if (index >= 0) dst[channel] = src[index];
            else if (index == -1) dst[channel] = 255;
            else if (index == -3) dst[channel] = 0;
            // -2 denotes unused destination storage, which stays unchanged.
        }
}
}

void ImageLoader::RGBA8888ToABGR8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 4, 3, 2, 1, 0> (src, dst, pixels);
}

void ImageLoader::RGBA8888ToRGB888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 3, 0, 1, 2> (src, dst, pixels);
}

void ImageLoader::RGBA8888ToBGR888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 3, 2, 1, 0> (src, dst, pixels);
}

void ImageLoader::RGBA8888ToARGB8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 4, 3, 0, 1, 2> (src, dst, pixels);
}

void ImageLoader::RGBA8888ToBGRA8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 4, 2, 1, 0, 3> (src, dst, pixels);
}

void ImageLoader::RGBA8888ToBGRX8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 4, 2, 1, 0, -2> (src, dst, pixels);
}

void ImageLoader::RGB888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<3, 4, 0, 1, 2, -1> (src, dst, pixels);
}

void ImageLoader::BGR888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<3, 4, 2, 1, 0, -1> (src, dst, pixels);
}

void ImageLoader::BGRA8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels)
{
    ConvertRow<4, 4, 2, 1, 0, 3> (src, dst, pixels);
}


namespace
{
inline unsigned char Intensity(const unsigned char *src)
{
    // Preserve the reference's single-precision order and truncation.
    return static_cast<unsigned char>((float(src[2]) * 0.114f + float(src[1]) * 0.587f) + float(src[0]) * 0.299f);
}
template<bool BGR>
void ToBluescreen(const unsigned char *src, unsigned char *dst, int pixels)
{
    for (int i=0;i<pixels;++i,src+=4,dst+=3)
    {
        dst[BGR?2:0]=src[3]?src[0]:0;
        dst[1]=src[3]?src[1]:0;
        dst[BGR?0:2]=src[3]?src[2]:255;
    }
}
template<bool BGR>
void FromBluescreen(const unsigned char *src, unsigned char *dst, int pixels)
{
    for(int i=0;i<pixels;++i,src+=3,dst+=4)
    {
        const unsigned char r=src[BGR?2:0],g=src[1],b=src[BGR?0:2];
        const bool transparent=r==0 && g==0 && b==255;
        dst[0]=transparent?0:r;dst[1]=transparent?0:g;
        dst[2]=transparent?0:b;dst[3]=transparent?0:255;
    }
}
}
void ImageLoader::RGBA8888ToI8(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=4,++dst)*dst=Intensity(src);
}
void ImageLoader::RGBA8888ToIA88(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=4,dst+=2){dst[0]=Intensity(src);dst[1]=src[3];}
}
void ImageLoader::RGBA8888ToA8(const unsigned char *src,unsigned char *dst,int pixels)
{
    ConvertRow<4,1,3,-2,-2>(src,dst,pixels);
}
void ImageLoader::I8ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    ConvertRow<1,4,0,0,0,-1>(src,dst,pixels);
}
void ImageLoader::IA88ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    ConvertRow<2,4,0,0,0,1>(src,dst,pixels);
}
void ImageLoader::A8ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    ConvertRow<1,4,0,0,0,0>(src,dst,pixels);
}
void ImageLoader::RGBA8888ToRGB888_BLUESCREEN(const unsigned char *src,unsigned char *dst,int pixels)
{ ToBluescreen<false>(src,dst,pixels); }
void ImageLoader::RGBA8888ToBGR888_BLUESCREEN(const unsigned char *src,unsigned char *dst,int pixels)
{ ToBluescreen<true>(src,dst,pixels); }
void ImageLoader::RGB888_BLUESCREENToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ FromBluescreen<false>(src,dst,pixels); }
void ImageLoader::BGR888_BLUESCREENToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ FromBluescreen<true>(src,dst,pixels); }

void ImageLoader::ABGR8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,3,2,1,0>(src,dst,pixels); }

void ImageLoader::ARGB8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,1,2,3,0>(src,dst,pixels); }

void ImageLoader::BGRX8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,2,1,0,-1>(src,dst,pixels); }

void ImageLoader::RGBA8888ToUV88(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,2,0,1,-2,-2>(src,dst,pixels); }

void ImageLoader::UV88ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<2,4,0,1,-3,-3>(src,dst,pixels); }

void ImageLoader::RGBA8888ToUVWQ8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,0,1,2,3>(src,dst,pixels); }

void ImageLoader::UVWQ8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,0,1,2,3>(src,dst,pixels); }

void ImageLoader::RGBA8888ToUVLX8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,0,1,2,3>(src,dst,pixels); }

void ImageLoader::UVLX8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ ConvertRow<4,4,0,1,2,3>(src,dst,pixels); }
