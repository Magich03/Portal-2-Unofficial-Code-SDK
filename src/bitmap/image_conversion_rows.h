// Internal row converters used by bitmap format dispatch. Pixel counts are
// nonnegative and source/destination ranges must not overlap.
#pragma once
namespace ImageLoader
{
void RGBA8888ToABGR8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToRGB888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGR888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToARGB8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGRA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGRX8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGB888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void BGR888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void BGRA8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToI8(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToIA88(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToA8(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToRGB888_BLUESCREEN(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGR888_BLUESCREEN(const unsigned char *src, unsigned char *dst, int pixels);
void I8ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void IA88ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void A8ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGB888_BLUESCREENToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void BGR888_BLUESCREENToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGR565(const unsigned char *src, unsigned char *dst, int pixels);
void BGR565ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGRX5551(const unsigned char *src, unsigned char *dst, int pixels);
void BGRX5551ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGRA5551(const unsigned char *src, unsigned char *dst, int pixels);
void BGRA5551ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToBGRA4444(const unsigned char *src, unsigned char *dst, int pixels);
void BGRA4444ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void ABGR8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void ARGB8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void BGRX8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToUV88(const unsigned char *src, unsigned char *dst, int pixels);
void UV88ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToUVWQ8888(const unsigned char *src, unsigned char *dst, int pixels);
void UVWQ8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToUVLX8888(const unsigned char *src, unsigned char *dst, int pixels);
void UVLX8888ToRGBA8888(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToR32F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToRGB323232F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToRGBA32323232F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA8888ToRGBA16161616F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA16161616FToRGB323232F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA16161616FToRGBA32323232F(const unsigned char *src, unsigned char *dst, int pixels);
void RGB323232FToRGBA16161616F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA16161616ToRGB323232F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA16161616ToRGBA16161616F(const unsigned char *src, unsigned char *dst, int pixels);
void RGBA16161616FToRGBA16161616(const unsigned char *src, unsigned char *dst, int pixels);
void RGB323232FToRGBA16161616(const unsigned char *src, unsigned char *dst, int pixels);
}
