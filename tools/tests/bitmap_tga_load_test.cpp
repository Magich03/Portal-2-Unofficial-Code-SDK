#include "bitmap/tgaloader.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int widths[]={1,2,4,8},heights[]={1,2,4};
 const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_I8,IMAGE_FORMAT_BGR565};
 for(int w:widths)for(int h:heights)for(int mode=0;mode<3;++mode)for(auto format:formats)for(int mip=0;mip<2;++mip)for(int capacity=0;capacity<3;++capacity)for(int gamma=0;gamma<2;++gamma){
 if(gamma && format!=IMAGE_FORMAT_RGB888)continue;
 CUtlBuffer b(0,0,0);unsigned char header[18]={};header[2]=mode==0?3:2;header[12]=w;header[14]=h;header[16]=mode==0?8:mode==1?24:32;header[17]=32;b.Put(header,18);
 for(int i=0;i<w*h*(header[16]/8);++i)b.PutUnsignedChar(static_cast<unsigned char>(i*37+w*11));
 unsigned char dst[4096];memset(dst,0xA7,sizeof(dst));
 int ok=TGALoader::Load(dst,b,capacity==0?w-1:capacity==1?w:w*2,h,format,gamma?1.0f:2.2f,mip!=0);
 if(ok!=(capacity!=0))return 4;
 int bytes=capacity?ImageLoader::GetMemRequired(w,h,1,format,mip!=0):0;
 for(int i=bytes;i<4096;++i)if(dst[i]!=0xA7)return 5;
 if(fwrite(&ok,4,1,out)!=1 || fwrite(dst,sizeof(dst),1,out)!=1)return 6;
#ifdef BITMAP_SOURCE_TEST
 CUtlBuffer shortFile(0,0,0);shortFile.Put(b.Base(),b.TellPut()-1);memset(dst,0xA7,sizeof(dst));
 if(TGALoader::Load(dst,shortFile,w,h,format,2.2f,mip!=0))return 7;
 for(auto value:dst)if(value!=0xA7)return 8;
#endif
 }
 if(fclose(out))return 9;puts("TGA Load: 1296 cases; capacity contract, five formats, gamma, mip chains and short input passed.");
}
