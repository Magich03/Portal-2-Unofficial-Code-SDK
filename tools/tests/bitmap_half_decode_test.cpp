#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
#include <cmath>
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    using Converter=void(*)(const unsigned char*,unsigned char*,int);
    const Converter functions[]={ImageLoader::RGBA16161616FToRGB323232F,ImageLoader::RGBA16161616FToRGBA32323232F};
    for(int f=0;f<2;++f)for(int offset=16;offset<20;++offset)for(int batch=0;batch<256;++batch)
    {
        unsigned char src[2112],original[2112],dst[4160];
        memset(src,0xC3,sizeof(src));memset(dst,0xA7,sizeof(dst));
        for(int p=0;p<256;++p)for(int c=0;c<4;++c){
            unsigned value=(batch*256+p+c*12347)&65535;
            src[offset+8*p+2*c]=static_cast<unsigned char>(value);
            src[offset+8*p+2*c+1]=static_cast<unsigned char>(value>>8);
        }
        memcpy(original,src,sizeof(src));functions[f](src+offset,dst+offset,0);
        for(unsigned char byte:dst)if(byte!=0xA7)return 4;
        functions[f](src+offset,dst+offset,256);
        if(memcmp(original,src,sizeof(src)))return 5;
        const int channels=f+3;
        for(int i=0;i<4160;++i)if((i<offset || i>=offset+256*channels*4) && dst[i]!=0xA7)return 6;
        for(int p=0;p<256;++p)for(int c=0;c<channels;++c){
            unsigned bits=(batch*256+p+c*12347)&65535;
            int exponent=(bits>>10)&31,mantissa=bits&1023;
            double expected;
            if(exponent==31)expected=mantissa?0.0:(bits&32768?-65504.0:65504.0);
            else {expected=exponent?std::ldexp(1.0+mantissa/1024.0,exponent-15):std::ldexp(double(mantissa),-24);if(bits&32768)expected=-expected;}
            float actual;memcpy(&actual,dst+offset+(p*channels+c)*4,4);
            if(!std::isfinite(actual) || double(actual)!=expected || std::signbit(actual)!=std::signbit(expected))return 7;
        }
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 8;
    }
    if(fclose(out))return 9;
    puts("Half decode: all 65536 bit patterns per channel, RGB/RGBA outputs, four alignments; exact mathematical values, signed zero, special values and guards passed.");
}
