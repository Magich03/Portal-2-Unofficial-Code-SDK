#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
#include <cmath>
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    using Converter=void(*)(const unsigned char*,unsigned char*,int);
    const Converter functions[]={ImageLoader::RGBA8888ToR32F,ImageLoader::RGBA8888ToRGB323232F,ImageLoader::RGBA8888ToRGBA32323232F,ImageLoader::RGBA8888ToRGBA16161616F};
    const int channels[]={1,3,4,4};
    for(int f=0;f<4;++f)for(int pixels=0;pixels<=256;++pixels)for(int offset=16;offset<20;++offset)
    {
        unsigned char src[1088],original[1088],dst[4160];
        for(int i=0;i<1088;++i)src[i]=static_cast<unsigned char>(i*37+i/11+pixels);
        for(int p=0;p<pixels;++p)for(int c=0;c<4;++c)src[offset+4*p+c]=static_cast<unsigned char>(p+c*53);
        memcpy(original,src,sizeof(src));memset(dst,0xA7,sizeof(dst));
        const int componentBytes=f==3?2:4;
        functions[f](src+offset,dst+offset,pixels);
        if(memcmp(src,original,sizeof(src)))return 4;
        for(int i=0;i<4160;++i)if((i<offset || i>=offset+pixels*channels[f]*componentBytes) && dst[i]!=0xA7)return 5;
        for(int p=0;p<pixels;++p)for(int c=0;c<channels[f];++c){
            float value;
            const unsigned char *component=dst+offset+(p*channels[f]+c)*componentBytes;
            if(f==3){
                unsigned bits=unsigned(component[0])|(unsigned(component[1])<<8);
                value=bits?std::ldexp(1.0f+float(bits&1023)/1024.0f,int((bits>>10)&31)-15):0.0f;
            }else memcpy(&value,component,4);
            double expected=double(src[offset+p*4+c])/255.0;
            if(!std::isfinite(value) || value<0 || value>1 || std::fabs(double(value)-expected)>(f==3?0.0005:1e-7))return 6;
            if((src[offset+p*4+c]==0 && value!=0) || (src[offset+p*4+c]==255 && value!=1))return 7;
        }
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 8;
    }
    if(fclose(out))return 9;
    puts("Float rows: 4112 cases; all channel values, four alignment offsets, scaling/endpoints and source/guard preservation passed.");
}
