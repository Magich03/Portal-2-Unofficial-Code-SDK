// Native Portal 2 bitmap ownership and image operations.
#include "bitmap/bitmap.h"
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>
#include <algorithm>

void Bitmap_t::Clear(){if(m_bOwnsBuffer)std::free(m_pBits);Reset();}
bool Bitmap_t::IsValid() const{return m_pBits && m_nWidth>0 && m_nHeight>0;}
void Bitmap_t::SetBuffer(int width,int height,ImageFormat format,unsigned char *bits,bool owns,int stride)
{
    Clear();m_nWidth=width;m_nHeight=height;m_ImageFormat=format;
    m_nPixelSize=ImageLoader::SizeInBytes(format);
    m_nStride=stride?stride:width*m_nPixelSize;m_pBits=bits;m_bOwnsBuffer=owns;
}
void Bitmap_t::Init(int width,int height,ImageFormat format,int stride)
{
    Clear();const int bytes=ImageLoader::SizeInBytes(format);
    if(width<=0 || height<=0 || bytes<=0 || width>std::numeric_limits<int>::max()/bytes)return;
    const int row=stride?stride:width*bytes;
    if(row<width*bytes || std::size_t(height)>std::numeric_limits<std::size_t>::max()/std::size_t(row))return;
    auto *bits=static_cast<unsigned char*>(std::malloc(std::size_t(row)*height));
    if(!bits)return;
    SetBuffer(width,height,format,bits,true,row);
}
void Bitmap_t::MakeLogicalCopyOf(Bitmap_t &src,bool transfer)
{
    if(this==&src)return;
    Clear();m_nWidth=src.m_nWidth;m_nHeight=src.m_nHeight;m_nPixelSize=src.m_nPixelSize;
    m_nStride=src.m_nStride;m_ImageFormat=src.m_ImageFormat;m_pBits=src.m_pBits;
    m_bOwnsBuffer=transfer && src.m_bOwnsBuffer;
    if(transfer)src.m_bOwnsBuffer=false;
}
Color Bitmap_t::GetColor(int x,int y) const
{
    unsigned char rgba[4]={};
    if(IsValid() && x>=0 && y>=0 && x<m_nWidth && y<m_nHeight)
        ImageLoader::ConvertImageFormat(GetPixel(x,y),m_ImageFormat,rgba,IMAGE_FORMAT_RGBA8888,1,1);
    return Color(rgba[0],rgba[1],rgba[2],rgba[3]);
}
void Bitmap_t::SetColor(int x,int y,Color color)
{
    if(!IsValid() || x<0 || y<0 || x>=m_nWidth || y>=m_nHeight)return;
    const unsigned char rgba[]={static_cast<unsigned char>(color.r()),static_cast<unsigned char>(color.g()),static_cast<unsigned char>(color.b()),static_cast<unsigned char>(color.a())};
    ImageLoader::ConvertImageFormat(rgba,IMAGE_FORMAT_RGBA8888,GetPixel(x,y),m_ImageFormat,1,1);
}
void Bitmap_t::SetPixelData(const Bitmap_t &src,int dx,int dy)
{ SetPixelData(src,0,0,src.Width(),src.Height(),dx,dy); }
void Bitmap_t::SetPixelData(const Bitmap_t &src,int sx,int sy,int width,int height,int dx,int dy)
{
    if(!IsValid() || !src.IsValid())return;
    // Clip corresponding source/destination rectangles in a wider type.
    long long x0=std::max({0LL,-static_cast<long long>(sx),-static_cast<long long>(dx)});
    long long y0=std::max({0LL,-static_cast<long long>(sy),-static_cast<long long>(dy)});
    long long x1=std::min({static_cast<long long>(width),static_cast<long long>(src.Width())-sx,static_cast<long long>(Width())-dx});
    long long y1=std::min({static_cast<long long>(height),static_cast<long long>(src.Height())-sy,static_cast<long long>(Height())-dy});
    if(x1<=x0 || y1<=y0)return;
    sx+=int(x0);sy+=int(y0);dx+=int(x0);dy+=int(y0);width=int(x1-x0);height=int(y1-y0);
    // Snapshot the source rectangle so overlapping views and self-blits work.
    const std::size_t row=std::size_t(width)*src.m_nPixelSize;
    std::vector<unsigned char> snapshot(row*height);
    for(int y=0;y<height;++y)std::memcpy(snapshot.data()+row*y,src.GetPixel(sx,sy+y),row);
    for(int y=0;y<height;++y)ImageLoader::ConvertImageFormat(snapshot.data()+row*y,src.Format(),GetPixel(dx,dy+y),Format(),width,1);
}
void Bitmap_t::Crop(int x,int y,int width,int height,const Bitmap_t *source)
{
    if(!source)source=this;
    const long long right=std::min(static_cast<long long>(source->Width()),static_cast<long long>(x)+width);
    const long long bottom=std::min(static_cast<long long>(source->Height()),static_cast<long long>(y)+height);
    x=std::max(x,0);y=std::max(y,0);
    if(right<=x || bottom<=y || !source->IsValid()){Clear();return;}
    Bitmap_t result;result.Init(int(right-x),int(bottom-y),source->Format());
    if(!result.IsValid())return;
    result.SetPixelData(*source,x,y,result.Width(),result.Height(),0,0);
    MakeLogicalCopyOf(result,true);
}
