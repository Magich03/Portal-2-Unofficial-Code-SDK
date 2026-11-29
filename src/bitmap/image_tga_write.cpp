// TGA buffer serialization. File-system wrappers remain separate work.
#include "bitmap/tgawriter.h"
#include "tier1/utlbuffer.h"
#include <vector>
#include <limits>
bool TGAWriter::WriteToBuffer(unsigned char *pixels,CUtlBuffer &buffer,int width,int height,ImageFormat source,ImageFormat target)
{
    if(target==IMAGE_FORMAT_RGBA8888)target=IMAGE_FORMAT_BGRA8888;
    if(target==IMAGE_FORMAT_RGB888)target=IMAGE_FORMAT_BGR888;
    if(target!=IMAGE_FORMAT_BGRA8888 && target!=IMAGE_FORMAT_BGR888 && target!=IMAGE_FORMAT_I8)return false;
    const int bytes=ImageLoader::SizeInBytes(target);
    if(width<0 || height<0 || (height && std::size_t(width)>std::size_t(std::numeric_limits<int>::max())/height/bytes))return false;
    unsigned char header[18]={};header[2]=target==IMAGE_FORMAT_I8?1:2;
    header[12]=static_cast<unsigned char>(width);header[13]=static_cast<unsigned char>(unsigned(width)>>8);
    header[14]=static_cast<unsigned char>(height);header[15]=static_cast<unsigned char>(unsigned(height)>>8);
    header[16]=static_cast<unsigned char>(bytes*8);header[17]=32;
    buffer.Put(header,18);
    std::vector<unsigned char> converted(std::size_t(width)*height*bytes);
    if(!ImageLoader::ConvertImageFormat(pixels,source,converted.data(),target,width,height))return false;
    if(!converted.empty())buffer.Put(converted.data(),int(converted.size()));
    return buffer.IsValid();
}
