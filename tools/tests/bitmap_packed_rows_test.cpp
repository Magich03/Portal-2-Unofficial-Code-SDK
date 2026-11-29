#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    using Converter=void(*)(const unsigned char*,unsigned char*,int);
    const Converter pack[]={ImageLoader::RGBA8888ToBGR565,ImageLoader::RGBA8888ToBGRX5551,ImageLoader::RGBA8888ToBGRA5551,ImageLoader::RGBA8888ToBGRA4444};
    const Converter unpack[]={ImageLoader::BGR565ToRGBA8888,ImageLoader::BGRX5551ToRGBA8888,ImageLoader::BGRA5551ToRGBA8888,ImageLoader::BGRA4444ToRGBA8888};
    for(int f=0;f<4;++f)for(int offset=16;offset<18;++offset)
    for(int batch=0;batch<256;++batch)
    {
        unsigned char src[1088],dst[1088],original[1088],encoded[1088];
        memset(src,0xC3,sizeof(src));memset(dst,0xA7,sizeof(dst));memset(encoded,0xB4,sizeof(encoded));
        for(int i=0;i<256;++i){unsigned v=batch*256+i;src[offset+2*i]=static_cast<unsigned char>(v);src[offset+2*i+1]=static_cast<unsigned char>(v>>8);}
        memcpy(original,src,sizeof(src));unpack[f](src+offset,dst+offset,256);
        if(memcmp(src,original,sizeof(src)))return 4;
        for(int i=0;i<1088;++i)if((i<offset || i>=offset+1024) && dst[i]!=0xA7)return 5;
        pack[f](dst+offset,encoded+offset,256);
        for(int i=0;i<256;++i){unsigned v=batch*256+i;unsigned expected=f==1?v&32767:v;
            if(encoded[offset+2*i]!=(expected&255) || encoded[offset+2*i+1]!=(expected>>8))return 6;
        }
        if(fwrite(dst,sizeof(dst),1,out)!=1 || fwrite(encoded,sizeof(encoded),1,out)!=1)return 7;
        // Cover every low channel bit and the 127/128 alpha quantization boundary.
        for(int i=0;i<256;++i){src[offset+4*i]=static_cast<unsigned char>(i);src[offset+4*i+1]=static_cast<unsigned char>(batch);src[offset+4*i+2]=static_cast<unsigned char>(i^batch);src[offset+4*i+3]=static_cast<unsigned char>(i+batch);}
        memcpy(original,src,sizeof(src));memset(dst,0xA7,sizeof(dst));pack[f](src+offset,dst+offset,256);
        if(memcmp(src,original,sizeof(src)))return 8;
        for(int i=0;i<1088;++i)if((i<offset || i>=offset+512) && dst[i]!=0xA7)return 9;
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 10;
    }
    if(fclose(out))return 11;
    puts("Packed pixels: all 65536 words in four formats at two alignments, round trips and 524288 RGBA quantization cases passed.");
}
