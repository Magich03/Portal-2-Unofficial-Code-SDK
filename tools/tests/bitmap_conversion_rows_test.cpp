#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
struct Conversion {void (*fn)(const unsigned char *,unsigned char *,int);int srcBytes,dstBytes;int channel[4];};
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const Conversion conversions[]={
        {ImageLoader::RGBA8888ToABGR8888,4,4,{3,2,1,0}},
        {ImageLoader::RGBA8888ToRGB888,4,3,{0,1,2,-2}},
        {ImageLoader::RGBA8888ToBGR888,4,3,{2,1,0,-2}},
        {ImageLoader::RGBA8888ToARGB8888,4,4,{3,0,1,2}},
        {ImageLoader::RGBA8888ToBGRA8888,4,4,{2,1,0,3}},
        {ImageLoader::RGBA8888ToBGRX8888,4,4,{2,1,0,-2}},
        {ImageLoader::RGB888ToRGBA8888,3,4,{0,1,2,-1}},
        {ImageLoader::BGR888ToRGBA8888,3,4,{2,1,0,-1}},
        {ImageLoader::BGRA8888ToRGBA8888,4,4,{2,1,0,3}},
        {ImageLoader::ABGR8888ToRGBA8888,4,4,{3,2,1,0}},
        {ImageLoader::ARGB8888ToRGBA8888,4,4,{1,2,3,0}},
        {ImageLoader::BGRX8888ToRGBA8888,4,4,{2,1,0,-1}},
        {ImageLoader::RGBA8888ToUV88,4,2,{0,1,-2,-2}},
        {ImageLoader::UV88ToRGBA8888,2,4,{0,1,-3,-3}},
        {ImageLoader::RGBA8888ToUVWQ8888,4,4,{0,1,2,3}},
        {ImageLoader::UVWQ8888ToRGBA8888,4,4,{0,1,2,3}},
        {ImageLoader::RGBA8888ToUVLX8888,4,4,{0,1,2,3}},
        {ImageLoader::UVLX8888ToRGBA8888,4,4,{0,1,2,3}},
    };
    for(const Conversion &conversion:conversions)
    for(int pixels=0;pixels<=256;++pixels)
    for(int unaligned=0;unaligned<2;++unaligned)
    {
        unsigned char src[1088],original[1088],dst[1088],expected[1088];
        for(int i=0;i<1088;++i)src[i]=static_cast<unsigned char>(i*37+i/11+pixels*13);
        memcpy(original,src,sizeof(src));memset(dst,0xA7,sizeof(dst));memcpy(expected,dst,sizeof(dst));
        const int offset=16+unaligned;
        conversion.fn(src+offset,dst+offset,pixels);
        for(int p=0;p<pixels;++p)for(int c=0;c<conversion.dstBytes;++c){
            const int channel=conversion.channel[c];
            if(channel>=0)expected[offset+p*conversion.dstBytes+c]=original[offset+p*conversion.srcBytes+channel];
            else if(channel==-1)expected[offset+p*conversion.dstBytes+c]=255;
            else if(channel==-3)expected[offset+p*conversion.dstBytes+c]=0;
        }
        if(memcmp(src,original,sizeof(src)))return 4;
        if(memcmp(dst,expected,sizeof(dst)))return 5;
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 6;
    }
    if(fclose(out))return 7;
    puts("Byte converters: 9252 rows; channel mappings, opaque alpha, unused byte preservation, source and guards passed.");
}
