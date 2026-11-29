#include "bitmap/tgawriter.h"
#include "bitmap/tgaloader.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const ImageFormat sources[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_I8,IMAGE_FORMAT_BGRA8888};
 const ImageFormat targets[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_I8,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_A8};
 const int widths[]={1,2,7,16},heights[]={1,3,8};
 for(auto source:sources)for(auto target:targets)for(int w:widths)for(int h:heights)for(int prefix=0;prefix<2;++prefix){
 unsigned char pixels[2048],saved[2048];for(int i=0;i<2048;++i)pixels[i]=static_cast<unsigned char>(i*37+11);memcpy(saved,pixels,sizeof(pixels));
 CUtlBuffer b(0,0,0);unsigned char marker[7]={1,2,3,4,5,6,7};if(prefix)b.Put(marker,7);
 int ok=TGAWriter::WriteToBuffer(pixels,b,w,h,source,target),length=b.TellPut();
 if(memcmp(saved,pixels,sizeof(pixels)))return 4;
 if(target==IMAGE_FORMAT_A8){if(ok || length!=(prefix?7:0))return 5;}
 else {
  int bytes=target==IMAGE_FORMAT_I8?1:target==IMAGE_FORMAT_RGBA8888 || target==IMAGE_FORMAT_BGRA8888?4:3;
  if(!ok || length!=(prefix?7:0)+18+w*h*bytes)return 6;
  auto *header=static_cast<const unsigned char*>(b.Base())+(prefix?7:0);
  if(header[2]!=(bytes==1?1:2) || header[12]!=w || header[14]!=h || header[16]!=bytes*8 || header[17]!=32)return 7;
  if(prefix && memcmp(b.Base(),marker,7))return 8;
  b.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);CUtlMemory<unsigned char> decoded;int dw,dh;
  if(!TGALoader::LoadRGBA8888(b,decoded,dw,dh) || dw!=w || dh!=h)return 9;
  if(target!=IMAGE_FORMAT_I8){unsigned char expected[2048];if(!ImageLoader::ConvertImageFormat(pixels,source,expected,IMAGE_FORMAT_RGBA8888,w,h))return 10;
   for(int i=0;i<w*h;++i){if(memcmp(decoded.Base()+4*i,expected+4*i,3))return 11;if(decoded[4*i+3]!=(bytes==3?255:expected[4*i+3]))return 12;}}
 }
 unsigned char record[2048]={};memcpy(record,b.Base(),length);
 if(fwrite(&ok,4,1,out)!=1 || fwrite(&length,4,1,out)!=1 || fwrite(record,sizeof(record),1,out)!=1)return 13;
 }
 if(fclose(out))return 14;puts("TGA writer: 720 cases; five sources, five supported destinations and rejection, headers/prefix, exact bytes and color round trips passed.");
}
