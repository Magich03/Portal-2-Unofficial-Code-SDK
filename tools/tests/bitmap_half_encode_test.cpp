#include "../../src/bitmap/image_conversion_rows.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <limits>
static float Input(unsigned index)
{
    unsigned half=(index/4)&65535,exponent=(half>>10)&31,mantissa=half&1023;
    float value;
    if(exponent==31){std::uint32_t bits=((half&32768)<<16)|0x7f800000|(mantissa<<13);memcpy(&value,&bits,4);}
    else {value=exponent?std::ldexp(1.0f+mantissa/1024.0f,int(exponent)-15):std::ldexp(float(mantissa),-24);if(half&32768)value=-value;}
    if(index%4==1)value=std::nextafter(value,-std::numeric_limits<float>::infinity());
    if(index%4==2)value=std::nextafter(value,std::numeric_limits<float>::infinity());
    if(index%4==3){std::uint32_t bits=index*1664525u+1013904223u;memcpy(&value,&bits,4);}
    return value;
}
static unsigned Expected(float value)
{
    unsigned sign=std::signbit(value)?32768:0;
    double mag=std::fabs(double(value));
    if(std::isnan(value))return sign;
    if(mag>=65504.0)return sign|0x7bff;
    if(mag<std::ldexp(1.0,-24))return sign;
    if(mag<std::ldexp(1.0,-14))return sign|unsigned(std::floor(std::ldexp(mag,24)));
    int exponent;double fraction=std::frexp(mag,&exponent);
    return sign|(unsigned(exponent+14)<<10)|(unsigned(std::floor(fraction*2048.0))-1024);
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int offset=16;offset<20;++offset)for(unsigned batch=0;batch<1024;++batch)
    {
        unsigned char src[3136],original[3136],dst[2112];
        memset(src,0xC3,sizeof(src));memset(dst,0xA7,sizeof(dst));
        for(unsigned p=0;p<256;++p)for(unsigned c=0;c<3;++c){float v=Input((batch*256+p+c*87137)&262143);memcpy(src+offset+12*p+4*c,&v,4);}
        memcpy(original,src,sizeof(src));ImageLoader::RGB323232FToRGBA16161616F(src+offset,dst+offset,0);
        for(unsigned char byte:dst)if(byte!=0xA7)return 4;
        ImageLoader::RGB323232FToRGBA16161616F(src+offset,dst+offset,256);
        if(memcmp(src,original,sizeof(src)))return 5;
        for(int i=0;i<2112;++i)if((i<offset || i>=offset+2048) && dst[i]!=0xA7)return 6;
        for(int p=0;p<256;++p){
            if(dst[offset+8*p+6]!=0xA7 || dst[offset+8*p+7]!=0xA7)return 7;
            for(int c=0;c<3;++c){float value;memcpy(&value,src+offset+12*p+4*c,4);
                unsigned actual=unsigned(dst[offset+8*p+2*c])|(unsigned(dst[offset+8*p+2*c+1])<<8);
                if(actual!=Expected(value))return 8;
            }
        }
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 9;
    }
    if(fclose(out))return 10;
    puts("Half encoding: 4096 rows; half boundaries and adjacent floats, random bit patterns, special values, preserved alpha/source/guards passed.");
}
