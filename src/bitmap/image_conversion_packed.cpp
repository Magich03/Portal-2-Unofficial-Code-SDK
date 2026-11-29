// Explicit little-endian packed pixels; safe with unaligned buffers.
#include "image_conversion_rows.h"
namespace
{
enum class PackedFormat { BGR565, BGRX5551, BGRA5551, BGRA4444 };
unsigned Expand5(unsigned value) { return (value << 3) | (value >> 2); }
unsigned Expand6(unsigned value) { return (value << 2) | (value >> 4); }
template<PackedFormat Format>
void Pack(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=4,dst+=2)
    {
        unsigned value;
        if constexpr(Format==PackedFormat::BGR565)
            value=((unsigned(src[0])>>3)<<11)|((unsigned(src[1])>>2)<<5)|(src[2]>>3);
        else if constexpr(Format==PackedFormat::BGRA4444)
            value=((unsigned(src[3])>>4)<<12)|((unsigned(src[0])>>4)<<8)|((unsigned(src[1])>>4)<<4)|(src[2]>>4);
        else {
            value=((unsigned(src[0])>>3)<<10)|((unsigned(src[1])>>3)<<5)|(src[2]>>3);
            if constexpr(Format==PackedFormat::BGRA5551)value|=(unsigned(src[3])>>7)<<15;
        }
        dst[0]=static_cast<unsigned char>(value);dst[1]=static_cast<unsigned char>(value>>8);
    }
}
template<PackedFormat Format>
void Unpack(const unsigned char *src,unsigned char *dst,int pixels)
{
    for(int i=0;i<pixels;++i,src+=2,dst+=4)
    {
        const unsigned value=unsigned(src[0])|(unsigned(src[1])<<8);
        if constexpr(Format==PackedFormat::BGRA4444) {
            // Reference expands four-bit channels by shifting only (max 240).
            dst[0]=static_cast<unsigned char>((value>>4)&240);
            dst[1]=static_cast<unsigned char>(value&240);
            dst[2]=static_cast<unsigned char>((value&15)<<4);
            dst[3]=static_cast<unsigned char>((value>>8)&240);
        } else {
            dst[0]=static_cast<unsigned char>(Expand5((value>>(Format==PackedFormat::BGR565?11:10))&31));
            dst[1]=static_cast<unsigned char>(Format==PackedFormat::BGR565?Expand6((value>>5)&63):Expand5((value>>5)&31));
            dst[2]=static_cast<unsigned char>(Expand5(value&31));
            dst[3]=Format==PackedFormat::BGRA5551?(value&32768?255:0):255;
        }
    }
}
}
void ImageLoader::RGBA8888ToBGR565(const unsigned char *src,unsigned char *dst,int pixels)
{ Pack<PackedFormat::BGR565>(src,dst,pixels); }
void ImageLoader::BGR565ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ Unpack<PackedFormat::BGR565>(src,dst,pixels); }
void ImageLoader::RGBA8888ToBGRX5551(const unsigned char *src,unsigned char *dst,int pixels)
{ Pack<PackedFormat::BGRX5551>(src,dst,pixels); }
void ImageLoader::BGRX5551ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ Unpack<PackedFormat::BGRX5551>(src,dst,pixels); }
void ImageLoader::RGBA8888ToBGRA5551(const unsigned char *src,unsigned char *dst,int pixels)
{ Pack<PackedFormat::BGRA5551>(src,dst,pixels); }
void ImageLoader::BGRA5551ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ Unpack<PackedFormat::BGRA5551>(src,dst,pixels); }
void ImageLoader::RGBA8888ToBGRA4444(const unsigned char *src,unsigned char *dst,int pixels)
{ Pack<PackedFormat::BGRA4444>(src,dst,pixels); }
void ImageLoader::BGRA4444ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ Unpack<PackedFormat::BGRA4444>(src,dst,pixels); }
