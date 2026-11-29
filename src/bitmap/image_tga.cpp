// Buffer-based TGA loading; packet and palette state is local to each call.
#include "bitmap/tgaloader.h"
#include "tier1/utlbuffer.h"
#include <cstring>
#include <vector>
#include <limits>
#include <cmath>
#include <cstdint>
namespace {
unsigned Word(const unsigned char *p){return unsigned(p[0])|(unsigned(p[1])<<8);}
bool Read(CUtlBuffer &b,void *p,int bytes){if(bytes<0 || b.GetBytesRemaining()<bytes)return false;b.Get(p,bytes);return b.IsValid();}
}
int TGALoader::TGAHeaderSize(){return 18;}
bool TGALoader::GetInfo(CUtlBuffer &b,int *w,int *h,ImageFormat *format,float *gamma)
{
    unsigned char header[18];if(!Read(b,header,18))return false;
    if(header[2]==1 || header[2]==3 || header[2]==9)*format=IMAGE_FORMAT_I8;
    else if(header[2]==2 || header[2]==10){if(header[16]==32)*format=IMAGE_FORMAT_ABGR8888;else if(header[16]==24)*format=IMAGE_FORMAT_BGR888;else return false;}
    else return false;
    *w=Word(header+12);*h=Word(header+14);*gamma=2.2f;return true;
}
bool TGALoader::LoadRGBA8888(CUtlBuffer &b,CUtlMemory<unsigned char> &output,int &outWidth,int &outHeight)
{
    unsigned char header[18];if(!Read(b,header,18))return false;
    const int type=header[2],width=Word(header+12),height=Word(header+14),paletteCount=Word(header+5),paletteBytes=header[7]/8;
    const bool indexed=type==1 || type==9,gray=type==3,compressed=type==9 || type==10;
    if(!indexed && !gray && type!=2 && type!=10)return false;
    const int pixelBytes=indexed || gray?1:header[16]/8;
    if((!indexed && !gray && pixelBytes!=3 && pixelBytes!=4) || width<=0 || height<=0)return false;
    if(std::size_t(width)*height>std::size_t(std::numeric_limits<int>::max()/4))return false;
    if(b.GetBytesRemaining()<header[0])return false;b.SeekGet(CUtlBuffer::SEEK_CURRENT,header[0]);
    unsigned char palette[1024]={};
    if(paletteCount && (paletteBytes<1 || paletteCount*paletteBytes>1024 || !Read(b,palette,paletteCount*paletteBytes)))return false;
    if(indexed && paletteCount && paletteBytes!=1 && paletteBytes!=3 && paletteBytes!=4)return false;
    if(type==10 && paletteCount)return false;
    const std::size_t pixelCount=std::size_t(width)*height;
    const std::size_t minimumBytes=compressed?((pixelCount+127)/128)*(1+pixelBytes):pixelCount*pixelBytes;
    if(minimumBytes>static_cast<std::size_t>(b.GetBytesRemaining()))return false;
    std::vector<unsigned char> pixels(std::size_t(width)*height*4);
    int remaining=0;bool repeated=false;unsigned char sample[4]={};
    for(int i=0;i<width*height;++i){
        if(compressed && !remaining){unsigned char packet;if(!Read(b,&packet,1))return false;remaining=(packet&127)+1;repeated=(packet&128)!=0;if(repeated && !Read(b,sample,pixelBytes))return false;}
        if(!compressed || !repeated)if(!Read(b,sample,pixelBytes))return false;
        if(compressed)--remaining;
        int y=i/width;if(!(header[17]&32))y=height-1-y;
        unsigned char *dst=pixels.data()+(std::size_t(y)*width+i%width)*4;
        if((indexed || gray) && !paletteCount){dst[0]=dst[1]=dst[2]=sample[0];dst[3]=255;}
        else {
            const unsigned char *color=sample;int bytes=pixelBytes;
            if(indexed || gray){if(sample[0]>=paletteCount)return false;color=palette+sample[0]*paletteBytes;bytes=paletteBytes;}
            if((indexed || gray) && bytes==1){dst[0]=dst[1]=dst[2]=color[0];dst[3]=255;}
            else if((indexed || gray) && bytes==4){dst[0]=color[3];dst[1]=color[2];dst[2]=color[1];dst[3]=color[0];}
            else {dst[0]=color[2];dst[1]=color[1];dst[2]=color[0];dst[3]=bytes==4?color[3]:255;}
        }
    }
    output.EnsureCapacity(int(pixels.size()));if(output.NumAllocated()<int(pixels.size()))return false;
    std::memcpy(output.Base(),pixels.data(),pixels.size());outWidth=width;outHeight=height;return true;
}


bool TGALoader::Load(unsigned char *imageData, CUtlBuffer &buffer, int width, int height,
    ImageFormat format, float targetGamma, bool mipmap)
{
    if (!imageData || width < 0 || height < 0 || !std::isfinite(targetGamma) || targetGamma <= 0) return false;
    CUtlMemory<unsigned char> rgba;
    int sourceWidth, sourceHeight;
    if (!LoadRGBA8888(buffer, rgba, sourceWidth, sourceHeight)) return false;
    if (std::uint64_t(width) * height < std::uint64_t(sourceWidth) * sourceHeight) return false;
    if (mipmap && ((sourceWidth & (sourceWidth - 1)) || (sourceHeight & (sourceHeight - 1)))) return false;
    // Validate the output conversion before the void mip generator can write.
    unsigned char probe[16] = {};
    if (!ImageLoader::ConvertImageFormat(rgba.Base(), IMAGE_FORMAT_RGBA8888, probe, format, 1, 1)) return false;
    // Width/height express capacity, not resize dimensions, in this API.
    ImageLoader::GenerateMipmapLevels(rgba.Base(), imageData, sourceWidth, sourceHeight, 1,
        format, 2.2f, targetGamma, mipmap ? 0 : 1);
    return true;
}
