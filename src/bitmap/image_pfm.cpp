// Portal 2 PFM buffer entry points using native Bitmap_t storage.
#include "bitmap/bitmap.h"
#include "tier1/utlbuffer.h"
#include <cstdint>
#include <cstring>
#include <limits>
namespace {
int ReadUnsigned(CUtlBuffer &b){std::uint32_t value=0;while(b.GetBytesRemaining()>0){unsigned char c=*static_cast<const unsigned char*>(b.PeekGet());if(c<'0'||c>'9')break;b.GetUnsignedChar();value=value*10+(c-'0');}int result;std::memcpy(&result,&value,4);return result;}
bool EndLine(CUtlBuffer &b){while(b.GetBytesRemaining()>0)if(b.GetUnsignedChar()=='\n')return true;return false;}
bool ReadPFM(CUtlBuffer &b,Bitmap_t &bitmap,float scale,int channels,ImageFormat output)
{
    int width=0,height=0;ImageFormat input=IMAGE_FORMAT_UNKNOWN;
    if(!PFMGetInfo_AndAdvanceToTextureBits(b,width,height,input) || width<=0 || height<=0)return false;
    // The reference entry points consume RGB triples even for R32F output.
    const std::uint64_t required=std::uint64_t(width)*height*12;
    if(required>static_cast<unsigned>(b.GetBytesRemaining()))return false;
    Bitmap_t result;result.Init(width,height,output);if(!result.IsValid())return false;
    for(int y=height-1;y>=0;--y)for(int x=0;x<width;++x){
        float rgb[3];b.Get(rgb,sizeof(rgb));
        auto *pixel=result.GetPixel(x,y);
        for(int c=0;c<(channels==1?1:3);++c){float value=rgb[c]*scale;std::memcpy(pixel+4*c,&value,4);}
        if(channels==4){const float alpha=1.0f;std::memcpy(pixel+12,&alpha,4);}
    }
    bitmap.MakeLogicalCopyOf(result,true);return b.IsValid();
}
}
bool PFMGetInfo_AndAdvanceToTextureBits(CUtlBuffer &b,int &width,int &height,ImageFormat &format)
{
    b.SeekGet(CUtlBuffer::SEEK_HEAD,0);
    if(b.GetBytesRemaining()<3 || b.GetUnsignedChar()!='P')return false;
    unsigned char type=b.GetUnsignedChar();if(type!='F' && type!='f')return false;
    format=type=='F'?IMAGE_FORMAT_RGB323232F:IMAGE_FORMAT_R32F;
    if(b.GetUnsignedChar()!='\n')return false;
    width=ReadUnsigned(b);
    while(b.GetBytesRemaining()>0){unsigned char c=*static_cast<const unsigned char*>(b.PeekGet());if(c!=' ' && c!='\t' && c!='\n')break;b.GetUnsignedChar();}
    height=ReadUnsigned(b);if(!EndLine(b))return false;
    int endian=ReadUnsigned(b);if(!EndLine(b))return false;
    if(endian>0)b.SetBigEndian(true);
    return true;
}
bool PFMReadFileR32F(CUtlBuffer &b,Bitmap_t &image,float scale){return ReadPFM(b,image,scale,1,IMAGE_FORMAT_R32F);}
bool PFMReadFileRGB323232F(CUtlBuffer &b,Bitmap_t &image,float scale){return ReadPFM(b,image,scale,3,IMAGE_FORMAT_RGB323232F);}
bool PFMReadFileRGBA32323232F(CUtlBuffer &b,Bitmap_t &image,float scale){return ReadPFM(b,image,scale,4,IMAGE_FORMAT_RGBA32323232F);}
