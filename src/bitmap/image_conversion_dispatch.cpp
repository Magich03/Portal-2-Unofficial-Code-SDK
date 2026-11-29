// Native image conversion dispatch. Additional compression formats and HDR
// tone mapping remain pending; see the SDK modernization coverage report.
#include "bitmap/imageformat.h"
#include "image_conversion_rows.h"
#include "image_encode_dxt.h"
#include <cstring>
#include <vector>
#include <limits>
namespace ImageLoader { bool DecodeATIxN(const unsigned char*,unsigned char*,int,int,bool); bool DecodeDXT(const unsigned char*,unsigned char*,ImageFormat,int,int,bool); }
namespace ImageLoader { bool EncodeDXT(const unsigned char*,unsigned char*,ImageFormat,ImageFormat,int,int); }
namespace {
using Row = void(*)(const unsigned char*,unsigned char*,int);
void CopyRGBA(const unsigned char *s,unsigned char *d,int n){std::memcpy(d,s,std::size_t(n)*4);}
Row ToRGBA(ImageFormat f){using namespace ImageLoader;switch(f){
case IMAGE_FORMAT_RGBA8888:return CopyRGBA;
case IMAGE_FORMAT_RGB888:return RGB888ToRGBA8888;
case IMAGE_FORMAT_BGR888:return BGR888ToRGBA8888;
case IMAGE_FORMAT_BGRA8888:return BGRA8888ToRGBA8888;
case IMAGE_FORMAT_I8:return I8ToRGBA8888;
case IMAGE_FORMAT_IA88:return IA88ToRGBA8888;
case IMAGE_FORMAT_A8:return A8ToRGBA8888;
case IMAGE_FORMAT_RGB888_BLUESCREEN:return RGB888_BLUESCREENToRGBA8888;
case IMAGE_FORMAT_BGR888_BLUESCREEN:return BGR888_BLUESCREENToRGBA8888;
case IMAGE_FORMAT_BGR565:return BGR565ToRGBA8888;
case IMAGE_FORMAT_BGRX5551:return BGRX5551ToRGBA8888;
case IMAGE_FORMAT_BGRA5551:return BGRA5551ToRGBA8888;
case IMAGE_FORMAT_BGRA4444:return BGRA4444ToRGBA8888;
case IMAGE_FORMAT_ABGR8888:return ABGR8888ToRGBA8888;
case IMAGE_FORMAT_ARGB8888:return ARGB8888ToRGBA8888;
case IMAGE_FORMAT_BGRX8888:return BGRX8888ToRGBA8888;
case IMAGE_FORMAT_UV88:return UV88ToRGBA8888;
case IMAGE_FORMAT_UVWQ8888:return UVWQ8888ToRGBA8888;
case IMAGE_FORMAT_UVLX8888:return UVLX8888ToRGBA8888;
default:return nullptr;}}
Row FromRGBA(ImageFormat f){using namespace ImageLoader;switch(f){
case IMAGE_FORMAT_RGBA8888:return CopyRGBA;
case IMAGE_FORMAT_ABGR8888:return RGBA8888ToABGR8888;
case IMAGE_FORMAT_RGB888:return RGBA8888ToRGB888;
case IMAGE_FORMAT_BGR888:return RGBA8888ToBGR888;
case IMAGE_FORMAT_ARGB8888:return RGBA8888ToARGB8888;
case IMAGE_FORMAT_BGRA8888:return RGBA8888ToBGRA8888;
case IMAGE_FORMAT_BGRX8888:return RGBA8888ToBGRX8888;
case IMAGE_FORMAT_I8:return RGBA8888ToI8;
case IMAGE_FORMAT_IA88:return RGBA8888ToIA88;
case IMAGE_FORMAT_A8:return RGBA8888ToA8;
case IMAGE_FORMAT_RGB888_BLUESCREEN:return RGBA8888ToRGB888_BLUESCREEN;
case IMAGE_FORMAT_BGR888_BLUESCREEN:return RGBA8888ToBGR888_BLUESCREEN;
case IMAGE_FORMAT_BGR565:return RGBA8888ToBGR565;
case IMAGE_FORMAT_BGRX5551:return RGBA8888ToBGRX5551;
case IMAGE_FORMAT_BGRA5551:return RGBA8888ToBGRA5551;
case IMAGE_FORMAT_BGRA4444:return RGBA8888ToBGRA4444;
case IMAGE_FORMAT_UV88:return RGBA8888ToUV88;
case IMAGE_FORMAT_UVWQ8888:return RGBA8888ToUVWQ8888;
case IMAGE_FORMAT_UVLX8888:return RGBA8888ToUVLX8888;
case IMAGE_FORMAT_R32F:return RGBA8888ToR32F;
case IMAGE_FORMAT_RGB323232F:return RGBA8888ToRGB323232F;
case IMAGE_FORMAT_RGBA32323232F:return RGBA8888ToRGBA32323232F;
case IMAGE_FORMAT_RGBA16161616F:return RGBA8888ToRGBA16161616F;
default:return nullptr;}}
}
bool ImageLoader::ConvertImageFormat(const unsigned char *src,ImageFormat sf,unsigned char *dst,ImageFormat df,int width,int height,int srcStride,int dstStride)
{
    if(width<0 || height<0 || width>std::numeric_limits<int>::max()/16)return false;
    Row direct=nullptr;
    if(sf==IMAGE_FORMAT_RGBA16161616F && df==IMAGE_FORMAT_RGB323232F)direct=RGBA16161616FToRGB323232F;
    if(sf==IMAGE_FORMAT_RGBA16161616F && df==IMAGE_FORMAT_RGBA32323232F)direct=RGBA16161616FToRGBA32323232F;
    if(sf==IMAGE_FORMAT_RGB323232F && df==IMAGE_FORMAT_RGBA16161616F)direct=RGB323232FToRGBA16161616F;
    if(sf==IMAGE_FORMAT_RGBA16161616 && df==IMAGE_FORMAT_RGB323232F)direct=RGBA16161616ToRGB323232F;
    if(sf==IMAGE_FORMAT_RGBA16161616 && df==IMAGE_FORMAT_RGBA16161616F)direct=RGBA16161616ToRGBA16161616F;
    if(sf==IMAGE_FORMAT_RGBA16161616F && df==IMAGE_FORMAT_RGBA16161616)direct=RGBA16161616FToRGBA16161616;
    if(sf==IMAGE_FORMAT_RGB323232F && df==IMAGE_FORMAT_RGBA16161616)direct=RGB323232FToRGBA16161616;
    if(direct)
    {
        if(sf==IMAGE_FORMAT_RGBA16161616F && df==IMAGE_FORMAT_RGBA32323232F)
        {
            // This reference entry consumes source stride (rounded down to an
            // even byte count), including zero, but always packs destination.
            for(int y=0;y<height;++y){direct(src,dst,width);src+=srcStride & ~1;dst+=width*16;}
        }
        else
        {
            if(height && width>std::numeric_limits<int>::max()/height)return false;
            direct(src,dst,width*height); // Other HDR entries ignore both strides.
        }
        return true;
    }
    if((sf==IMAGE_FORMAT_DXT1 || sf==IMAGE_FORMAT_DXT5) && sf!=df)
        return srcStride==0 && dstStride==0 && DecodeDXT(src,dst,df,width,height,sf==IMAGE_FORMAT_DXT5);
    if((sf==IMAGE_FORMAT_ATI1N || sf==IMAGE_FORMAT_ATI2N) && df==IMAGE_FORMAT_BGRA8888)
        return srcStride==0 && dstStride==0 && DecodeATIxN(src,dst,width,height,sf==IMAGE_FORMAT_ATI2N);
    if((sf==IMAGE_FORMAT_RGBA8888 || sf==IMAGE_FORMAT_BGRA8888 || sf==IMAGE_FORMAT_BGRX8888) && (df==IMAGE_FORMAT_DXT1 || df==IMAGE_FORMAT_DXT3 || df==IMAGE_FORMAT_DXT5))
        return srcStride==0 && dstStride==0 && EncodeDXT(src,dst,sf,df,width,height);
    if(sf==IMAGE_FORMAT_ARGB8888 && (df==IMAGE_FORMAT_ATI1N || df==IMAGE_FORMAT_ATI2N))
        return srcStride==0 && dstStride==0 && EncodeATIxN(src,dst,width,height,df==IMAGE_FORMAT_ATI2N);
    if(IsCompressed(sf) || IsCompressed(df))
    {
        if(sf!=df)return false;
        // Reference treats identical DXT1_ONEBITALPHA as a zero-byte copy.
        if(sf==IMAGE_FORMAT_DXT1_ONEBITALPHA)return true;
        const int bytes=GetMemRequired(width,height,1,sf,false);
        if(bytes<0)return false;
        if(bytes && src!=dst)std::memcpy(dst,src,bytes);
        return true;
    }
    const int sb=SizeInBytes(sf),db=SizeInBytes(df);
    if(!srcStride)srcStride=width*sb;
    if(!dstStride)dstStride=width*db;
    if(sf==df || (sf==IMAGE_FORMAT_BGRA8888 && df==IMAGE_FORMAT_BGRX8888))
    {
        for(int y=0;y<height;++y){if(src!=dst && width*sb)std::memcpy(dst,src,width*sb);src+=srcStride;dst+=dstStride;}
        return true;
    }
    Row decode=ToRGBA(sf),encode=FromRGBA(df);
    if(!decode || !encode)return false;
    if(width==0 || height==0)return true;
    std::vector<unsigned char> rgba(std::size_t(width)*4);
    for(int y=0;y<height;++y){decode(src,rgba.data(),width);encode(rgba.data(),dst,width);src+=srcStride;dst+=dstStride;}
    return true;
}
