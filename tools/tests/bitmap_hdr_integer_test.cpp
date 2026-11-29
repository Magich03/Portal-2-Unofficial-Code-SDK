#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
#include <cmath>
static double Decode(unsigned bits)
{
    unsigned e=(bits>>10)&31,m=bits&1023;
    if(e==31)return m?0:(bits&32768?-65504.0:65504.0);
    double v=e?std::ldexp(1.0+m/1024.0,int(e)-15):std::ldexp(double(m),-24);
    return bits&32768?-v:v;
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    using Converter=void(*)(const unsigned char*,unsigned char*,int);
    const Converter functions[]={ImageLoader::RGBA16161616ToRGB323232F,ImageLoader::RGBA16161616ToRGBA16161616F,ImageLoader::RGBA16161616FToRGBA16161616};
    for(int f=0;f<3;++f)for(int offset=16;offset<20;++offset)for(unsigned batch=0;batch<256;++batch)
    {
        unsigned char src[2112],original[2112],dst[3136];
        memset(src,0xC3,sizeof(src));memset(dst,0xA7,sizeof(dst));
        for(unsigned p=0;p<256;++p)for(unsigned c=0;c<4;++c){unsigned v=(batch*256+p+c*12347)&65535;src[offset+8*p+2*c]=static_cast<unsigned char>(v);src[offset+8*p+2*c+1]=static_cast<unsigned char>(v>>8);}
        memcpy(original,src,sizeof(src));functions[f](src+offset,dst+offset,0);
        for(unsigned char byte:dst)if(byte!=0xA7)return 4;
        functions[f](src+offset,dst+offset,256);
        if(memcmp(src,original,sizeof(src)))return 5;
        int pixelBytes=f==0?12:8,channels=f==0?3:4;
        for(int i=0;i<3136;++i)if((i<offset || i>=offset+256*pixelBytes) && dst[i]!=0xA7)return 6;
        for(unsigned p=0;p<256;++p)for(int c=0;c<channels;++c){
            unsigned v=(batch*256+p+c*12347)&65535;
            const unsigned char *d=dst+offset+p*pixelBytes+c*(f==0?4:2);
            if(f==0){float actual;memcpy(&actual,d,4);if(double(actual)!=double(v)/4096.0)return 7;}
            else {
                unsigned actual=unsigned(d[0])|(unsigned(d[1])<<8),expected;
                if(f==1){double value=double(v)/65536.0;if(v<4)expected=v*256;else {int e;double fraction=std::frexp(value,&e);expected=(unsigned(e+14)<<10)|(unsigned(std::floor(fraction*2048))-1024);}}
                else {double value=Decode(v)*4096.0;expected=value<=0?0:value>=65535?65535:unsigned(value);}
                if(actual!=expected)return 8;
            }
        }
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 9;
    }
    if(fclose(out))return 10;
    puts("HDR integer: all 65536 words per channel in three conversions/four alignments; scale, truncation, clamp, special values and source/guards passed.");
}
