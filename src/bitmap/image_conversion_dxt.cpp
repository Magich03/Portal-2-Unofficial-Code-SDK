// DXT1/DXT5 decoder with Portal 2 endpoint expansion and transparent-color rules.
#include "bitmap/imageformat.h"
#include "image_conversion_rows.h"
#include <cstring>
#include <cstdint>
namespace {
void DecodeScalarBlock(const unsigned char *src,unsigned char values[16])
{
    unsigned palette[8]={src[0],src[1]};
    if(palette[0]>palette[1])for(int i=2;i<8;++i)palette[i]=((8-i)*palette[0]+(i-1)*palette[1])/7;
    else {for(int i=2;i<6;++i)palette[i]=((6-i)*palette[0]+(i-1)*palette[1])/5;palette[6]=0;palette[7]=255;}
    std::uint64_t bits=0;
    for(int i=0;i<6;++i)bits|=std::uint64_t(src[2+i])<<(8*i);
    for(int i=0;i<16;++i)values[i]=static_cast<unsigned char>(palette[(bits>>(3*i))&7]);
}
}
namespace ImageLoader {
bool DecodeDXT(const unsigned char *src,unsigned char *dst,ImageFormat format,int width,int height,bool alphaBlock)
{
    using Row=void(*)(const unsigned char*,unsigned char*,int);
    Row encode=nullptr;
    switch(format){
    case IMAGE_FORMAT_RGBA8888:break;
    case IMAGE_FORMAT_BGRA8888:case IMAGE_FORMAT_BGRX8888:encode=RGBA8888ToBGRA8888;break;
    case IMAGE_FORMAT_RGB888:encode=RGBA8888ToRGB888;break;
    case IMAGE_FORMAT_BGR888:encode=RGBA8888ToBGR888;break;
    case IMAGE_FORMAT_BGR565:encode=RGBA8888ToBGR565;break;
    case IMAGE_FORMAT_BGRX5551:case IMAGE_FORMAT_BGRA5551:encode=RGBA8888ToBGRA5551;break;
    case IMAGE_FORMAT_BGRA4444:encode=RGBA8888ToBGRA4444;break;
    default:return false;
    }
    if(width==0 || height==0)return true;
    const int bytes=SizeInBytes(format);
    // Reference decodes complete blocks. Small mip levels use a padded block
    // image and crop; other dimensions retain only their complete blocks.
    const bool small=width<4 || height<4;
    const int columns=small?(width+3)/4:width/4;
    const int rows=small?(height+3)/4:height/4;
    for(int by=0;by<rows;++by)for(int bx=0;bx<columns;++bx,src+=alphaBlock?16:8){
        const unsigned char *color=src+(alphaBlock?8:0);
        unsigned char alpha[16];
        if(alphaBlock)DecodeScalarBlock(src,alpha);
        unsigned endpoints[2]={unsigned(color[0])|(unsigned(color[1])<<8),unsigned(color[2])|(unsigned(color[3])<<8)};
        unsigned char colors[4][4];
        for(int i=0;i<2;++i){unsigned r=endpoints[i]>>11,g=(endpoints[i]>>5)&63,b=endpoints[i]&31;
            colors[i][0]=static_cast<unsigned char>((r<<3)|(r>>2));
            colors[i][1]=static_cast<unsigned char>((g<<2)|(g>>4));
            colors[i][2]=static_cast<unsigned char>((b<<3)|(b>>2));colors[i][3]=255;}
        for(int c=0;c<3;++c){
            colors[2][c]=static_cast<unsigned char>(endpoints[0]>endpoints[1]?(2*colors[0][c]+colors[1][c])/3:(colors[0][c]+colors[1][c])/2);
            colors[3][c]=static_cast<unsigned char>((colors[0][c]+2*colors[1][c])/3);
        }
        colors[2][3]=colors[3][3]=255;
        if(endpoints[0]<=endpoints[1]){colors[3][0]=0;colors[3][1]=colors[3][2]=255;colors[3][3]=0;}
        for(int y=0;y<4 && by*4+y<height;++y){
            unsigned char rgba[16],packed[16];
            for(int x=0;x<4;++x)std::memcpy(rgba+4*x,colors[(color[4+y]>>(2*x))&3],4);
            if(alphaBlock)for(int x=0;x<4;++x)rgba[4*x+3]=alpha[4*y+x];
            if(encode)encode(rgba,packed,4);else std::memcpy(packed,rgba,16);
            // DXT5 reference assigns alpha directly into packed bitfields,
            // retaining low bits rather than the high bits used by row packing.
            if(alphaBlock && (format==IMAGE_FORMAT_BGRX5551 || format==IMAGE_FORMAT_BGRA5551 || format==IMAGE_FORMAT_BGRA4444))
                for(int x=0;x<4;++x){
                    const unsigned alpha=rgba[4*x+3];
                    if(format==IMAGE_FORMAT_BGRA4444)packed[2*x+1]=static_cast<unsigned char>((packed[2*x+1]&15)|((alpha&15)<<4));
                    else packed[2*x+1]=static_cast<unsigned char>((packed[2*x+1]&127)|((alpha&1)<<7));
                }
            int count=width-bx*4;if(count>4)count=4;
            std::memcpy(dst+(std::size_t(by*4+y)*width+bx*4)*bytes,packed,count*bytes);
        }
    }
    return true;
}
}

namespace ImageLoader {
bool DecodeATIxN(const unsigned char *src,unsigned char *dst,int width,int height,bool twoChannels)
{
    if(width==0 || height==0)return true;
    const bool small=width<4 || height<4;
    const int columns=small?(width+3)/4:width/4;
    const int rows=small?(height+3)/4:height/4;
    for(int by=0;by<rows;++by)for(int bx=0;bx<columns;++bx,src+=twoChannels?16:8){
        unsigned char red[16],green[16]={};
        DecodeScalarBlock(src,red);
        if(twoChannels)DecodeScalarBlock(src+8,green);
        for(int y=0;y<4 && by*4+y<height;++y)for(int x=0;x<4 && bx*4+x<width;++x){
            unsigned char *pixel=dst+(std::size_t(by*4+y)*width+bx*4+x)*4;
            pixel[0]=0;pixel[1]=green[4*y+x];pixel[2]=red[4*y+x];pixel[3]=0;
        }
    }
    return true;
}
}
