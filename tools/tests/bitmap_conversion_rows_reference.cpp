// Archive row routines are private; exercise their public dispatcher instead.
#include "bitmap/imageformat.h"
#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdlib>
void ImageLoader::RGBA8888ToABGR8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_ABGR8888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToRGB888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_RGB888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToBGR888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGR888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToARGB8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_ARGB8888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToBGRA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGRA8888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToBGRX8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGRX8888,pixels,1))std::abort();
}
void ImageLoader::RGB888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGB888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::BGR888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_BGR888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::BGRA8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_BGRA8888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToI8(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_I8,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToIA88(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_IA88,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToA8(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_A8,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToRGB888_BLUESCREEN(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_RGB888_BLUESCREEN,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToBGR888_BLUESCREEN(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGR888_BLUESCREEN,pixels,1))std::abort();
}
void ImageLoader::I8ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_I8,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::IA88ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_IA88,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::A8ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_A8,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::RGB888_BLUESCREENToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_RGB888_BLUESCREEN,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::BGR888_BLUESCREENToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{
    if(!ConvertImageFormat(src,IMAGE_FORMAT_BGR888_BLUESCREEN,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort();
}
void ImageLoader::RGBA8888ToBGR565(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGR565,pixels,1))std::abort(); }
void ImageLoader::BGR565ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_BGR565,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }
void ImageLoader::RGBA8888ToBGRX5551(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGRX5551,pixels,1))std::abort(); }
void ImageLoader::BGRX5551ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_BGRX5551,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }
void ImageLoader::RGBA8888ToBGRA5551(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGRA5551,pixels,1))std::abort(); }
void ImageLoader::BGRA5551ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_BGRA5551,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }
void ImageLoader::RGBA8888ToBGRA4444(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_BGRA4444,pixels,1))std::abort(); }
void ImageLoader::BGRA4444ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_BGRA4444,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::ABGR8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_ABGR8888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::ARGB8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_ARGB8888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::BGRX8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_BGRX8888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToUV88(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_UV88,pixels,1))std::abort(); }

void ImageLoader::UV88ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_UV88,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToUVWQ8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_UVWQ8888,pixels,1))std::abort(); }

void ImageLoader::UVWQ8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_UVWQ8888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToUVLX8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_UVLX8888,pixels,1))std::abort(); }

void ImageLoader::UVLX8888ToRGBA8888(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_UVLX8888,dst,IMAGE_FORMAT_RGBA8888,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToR32F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_R32F,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToRGB323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_RGB323232F,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToRGBA32323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_RGBA32323232F,pixels,1))std::abort(); }

void ImageLoader::RGBA8888ToRGBA16161616F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA8888,dst,IMAGE_FORMAT_RGBA16161616F,pixels,1))std::abort(); }

void ImageLoader::RGBA16161616FToRGB323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA16161616F,dst,IMAGE_FORMAT_RGB323232F,pixels,1))std::abort(); }

void ImageLoader::RGBA16161616FToRGBA32323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA16161616F,dst,IMAGE_FORMAT_RGBA32323232F,pixels,1))std::abort(); }

void ImageLoader::RGB323232FToRGBA16161616F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGB323232F,dst,IMAGE_FORMAT_RGBA16161616F,pixels,1))std::abort(); }

void ImageLoader::RGBA16161616ToRGB323232F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA16161616,dst,IMAGE_FORMAT_RGB323232F,pixels,1))std::abort(); }

void ImageLoader::RGBA16161616ToRGBA16161616F(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA16161616,dst,IMAGE_FORMAT_RGBA16161616F,pixels,1))std::abort(); }

void ImageLoader::RGBA16161616FToRGBA16161616(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGBA16161616F,dst,IMAGE_FORMAT_RGBA16161616,pixels,1))std::abort(); }

void ImageLoader::RGB323232FToRGBA16161616(const unsigned char *src,unsigned char *dst,int pixels)
{ if(!ConvertImageFormat(src,IMAGE_FORMAT_RGB323232F,dst,IMAGE_FORMAT_RGBA16161616,pixels,1))std::abort(); }
