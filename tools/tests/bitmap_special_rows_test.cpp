#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    using Converter=void(*)(const unsigned char*,unsigned char*,int);
    const Converter functions[]={
        ImageLoader::RGBA8888ToI8,
        ImageLoader::RGBA8888ToIA88,
        ImageLoader::RGBA8888ToA8,
        ImageLoader::RGBA8888ToRGB888_BLUESCREEN,
        ImageLoader::RGBA8888ToBGR888_BLUESCREEN,
        ImageLoader::I8ToRGBA8888,
        ImageLoader::IA88ToRGBA8888,
        ImageLoader::A8ToRGBA8888,
        ImageLoader::RGB888_BLUESCREENToRGBA8888,
        ImageLoader::BGR888_BLUESCREENToRGBA8888,
    };
    const int sourceBytes[]={4,4,4,4,4,1,2,1,3,3};
    const int destBytes[]={1,2,1,3,3,4,4,4,4,4};
    for(int f=0;f<10;++f)for(int test=0;test<100;++test)
    {
        unsigned char src[1088],original[1088],dst[1088];
        for(int i=0;i<1088;++i)src[i]=static_cast<unsigned char>(i*37+i/11+test*13);
        const int offset=16+(test%2),pixels=test==0?0:256;
        for(int i=0;i<pixels;++i){
            unsigned char *p=src+offset+i*sourceBytes[f];
            if(i%8==0)memset(p,0,sourceBytes[f]);
            if(i%8==1)memset(p,255,sourceBytes[f]);
            if(sourceBytes[f]==3 && i%8==2){p[0]=f==9?255:0;p[1]=0;p[2]=f==9?0:255;}
            if(sourceBytes[f]==4 && i%8==2)p[3]=0;
            if(sourceBytes[f]==4 && i%8==3)p[3]=1;
        }
        memcpy(original,src,sizeof(src));memset(dst,0xA7,sizeof(dst));
        functions[f](src+offset,dst+offset,pixels);
        if(memcmp(src,original,sizeof(src)))return 4;
        for(int i=0;i<1088;++i)if((i<offset || i>=offset+pixels*destBytes[f]) && dst[i]!=0xA7)return 5;
        for(int i=0;i<pixels;++i){
            const unsigned char *s=original+offset+i*sourceBytes[f],*d=dst+offset+i*destBytes[f];
            if(f==1 && d[1]!=s[3])return 6;
            if(f==2 && d[0]!=s[3])return 7;
            if(f>=3 && f<=4){int r=f==3?0:2,b=2-r;
                if(d[r]!=(s[3]?s[0]:0) || d[1]!=(s[3]?s[1]:0) || d[b]!=(s[3]?s[2]:255))return 8;
            }
            if(f>=5 && f<=7){
                if(d[0]!=s[0] || d[1]!=s[0] || d[2]!=s[0] || d[3]!=(f==5?255:f==6?s[1]:s[0]))return 9;
            }
            if(f>=8){int r=f==8?0:2,b=2-r;bool transparent=s[r]==0 && s[1]==0 && s[b]==255;
                if(d[0]!=(transparent?0:s[r]) || d[1]!=(transparent?0:s[1]) || d[2]!=(transparent?0:s[b]) || d[3]!=(transparent?0:255))return 10;
            }
        }
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 11;
    }
    if(fclose(out))return 12;
    puts("Intensity/alpha/bluescreen: 1000 rows; alpha, key-color, source and guard checks passed.");
}
