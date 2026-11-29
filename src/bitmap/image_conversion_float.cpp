// Byte RGBA to floating-point channels. Unaligned stores use memcpy.
#include "image_conversion_rows.h"
#include <cstring>
#include <cstdint>
namespace
{
template<int Channels>
void ToFloatChannels(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=4,dst+=Channels*sizeof(float))
        for(int c=0;c<Channels;++c)
        {
            const float value=float(src[c])*(1.0f/255.0f);
            std::memcpy(dst+c*sizeof(float),&value,sizeof(value));
        }
}
}
void ImageLoader::RGBA8888ToR32F(const unsigned char *src,unsigned char *dst,int pixels)
{ ToFloatChannels<1>(src,dst,pixels); }
void ImageLoader::RGBA8888ToRGB323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ ToFloatChannels<3>(src,dst,pixels); }
void ImageLoader::RGBA8888ToRGBA32323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ ToFloatChannels<4>(src,dst,pixels); }

void ImageLoader::RGBA8888ToRGBA16161616F(const unsigned char *src,unsigned char *dst,int pixels)
{
    // Portal 2 float16 truncates the mantissa (rather than round-to-nearest).
    // Byte/255 input is zero or a positive normal half, so other float16
    // branches (subnormals, overflow, NaN) cannot occur on this row path.
    for(int i=0;i<pixels;++i,src+=4,dst+=8)
        for(int c=0;c<4;++c)
        {
            const float value=float(src[c])*(1.0f/255.0f);
            std::uint32_t bits;std::memcpy(&bits,&value,sizeof(bits));
            const unsigned half=src[c]?((((bits>>23)-127+15)<<10)|((bits&0x7fffff)>>13)):0;
            dst[2*c]=static_cast<unsigned char>(half);
            dst[2*c+1]=static_cast<unsigned char>(half>>8);
        }
}

namespace
{
float DecodePortal2Half(unsigned value)
{
    const unsigned sign=value&32768, exponent=(value>>10)&31, mantissa=value&1023;
    // Supplied Portal 2 float16 behavior: infinity saturates, NaN becomes +0.
    if(exponent==31)return mantissa?0.0f:(sign?-65504.0f:65504.0f);
    if(exponent==0 && mantissa)
        return (sign?-1.0f:1.0f)*float(mantissa)*(1.0f/16777216.0f);
    const std::uint32_t bits=(std::uint32_t(sign)<<16) |
        (exponent?std::uint32_t(exponent+112)<<23:0) | (std::uint32_t(mantissa)<<13);
    float result;std::memcpy(&result,&bits,sizeof(result));return result;
}
template<int Channels>
void HalfToFloatChannels(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=8,dst+=Channels*sizeof(float))
        for(int c=0;c<Channels;++c)
        {
            const unsigned half=unsigned(src[2*c])|(unsigned(src[2*c+1])<<8);
            const float value=DecodePortal2Half(half);
            std::memcpy(dst+c*sizeof(float),&value,sizeof(value));
        }
}
}
void ImageLoader::RGBA16161616FToRGB323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ HalfToFloatChannels<3>(src,dst,pixels); }
void ImageLoader::RGBA16161616FToRGBA32323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ HalfToFloatChannels<4>(src,dst,pixels); }

namespace
{
unsigned EncodePortal2Half(std::uint32_t bits)
{
    const unsigned sign=(bits>>16)&32768, exponent=(bits>>23)&255, mantissa=bits&0x7fffff;
    if(exponent==255)return sign|(mantissa?0:0x7bff);
    if(exponent==0)return sign;
    const int unbiased=int(exponent)-127;
    if(unbiased < -24)return sign;
    if(unbiased < -14)
    {
        const unsigned shift=unsigned(-14-unbiased);
        return sign|(1u<<(10-shift))|(mantissa>>(13+shift));
    }
    if(unbiased>15)return sign|0x7bff;
    return sign|(unsigned(unbiased+15)<<10)|(mantissa>>13);
}
}
void ImageLoader::RGB323232FToRGBA16161616F(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=12,dst+=8)
        for(int c=0;c<3;++c)
        {
            std::uint32_t bits;std::memcpy(&bits,src+4*c,sizeof(bits));
            const unsigned half=EncodePortal2Half(bits);
            dst[2*c]=static_cast<unsigned char>(half);dst[2*c+1]=static_cast<unsigned char>(half>>8);
        }
    // The reference leaves the destination alpha half unchanged.
}

void ImageLoader::RGBA16161616ToRGB323232F(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=8,dst+=12)for(int c=0;c<3;++c)
    {
        const unsigned value=unsigned(src[2*c])|(unsigned(src[2*c+1])<<8);
        const float output=float(value)*(1.0f/4096.0f);
        std::memcpy(dst+4*c,&output,sizeof(output));
    }
}
void ImageLoader::RGBA16161616ToRGBA16161616F(const unsigned char *src,unsigned char *dst,int pixels)
{
    // This reference path uses normalized integer scaling, unlike the HDR
    // integer-to-RGB-float path above. Preserve that API-visible distinction.
    for(int i=0;i<pixels;++i,src+=8,dst+=8)for(int c=0;c<4;++c)
    {
        const unsigned value=unsigned(src[2*c])|(unsigned(src[2*c+1])<<8);
        const float normalized=float(value)*(1.0f/65536.0f);
        std::uint32_t bits;std::memcpy(&bits,&normalized,sizeof(bits));
        const unsigned output=EncodePortal2Half(bits);
        dst[2*c]=static_cast<unsigned char>(output);dst[2*c+1]=static_cast<unsigned char>(output>>8);
    }
}
void ImageLoader::RGBA16161616FToRGBA16161616(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=8,dst+=8)for(int c=0;c<4;++c)
    {
        const unsigned half=unsigned(src[2*c])|(unsigned(src[2*c+1])<<8);
        const float scaled=DecodePortal2Half(half)*4096.0f;
        const unsigned output=scaled<=0.0f?0:scaled>=65535.0f?65535:unsigned(scaled);
        dst[2*c]=static_cast<unsigned char>(output);dst[2*c+1]=static_cast<unsigned char>(output>>8);
    }
}

void ImageLoader::RGB323232FToRGBA16161616(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=12,dst+=8)
    {
        for(int c=0;c<3;++c)
        {
            float value;std::memcpy(&value,src+4*c,sizeof(value));
            float scaled=value*4096.0f;
            if(scaled>65535.0f)scaled=65535.0f;
            // The reference truncates to signed int32, then keeps its low word.
            // Make its invalid-conversion result explicit (NaN/negative overflow)
            // instead of casting out-of-range floating-point values in C++.
            const std::int32_t integer=(scaled>=-2147483648.0f && scaled<=65535.0f)
                ?static_cast<std::int32_t>(scaled):INT32_MIN;
            const unsigned word=static_cast<std::uint32_t>(integer)&65535;
            dst[2*c]=static_cast<unsigned char>(word);
            dst[2*c+1]=static_cast<unsigned char>(word>>8);
        }
        dst[6]=dst[7]=255;
    }
}
