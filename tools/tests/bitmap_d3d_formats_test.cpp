#include <windows.h>
#include <d3d9types.h>
#include "bitmap/imageformat.h"
#include <cstdio>
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 int count=0;
 for(int i=-1;i<NUM_IMAGE_FORMATS;++i) {
  int record[4]={0,i,int(ImageLoader::ImageFormatToD3DFormat(ImageFormat(i))),ImageLoader::IsFormatValidForConversion(ImageFormat(i))?1:0};
  if(fwrite(record,sizeof(record),1,out)!=1)return 4;++count;
 }
 const unsigned extras[]={MAKEFOURCC('A','T','I','1'),MAKEFOURCC('A','T','I','2'),D3DFMT_DXT1,D3DFMT_DXT2,D3DFMT_DXT3,D3DFMT_DXT4,D3DFMT_DXT5,MAKEFOURCC('N','U','L','L'),0xffffffff};
 for(int i=0;i<265;++i) {
  unsigned value=i<256?unsigned(i):extras[i-256];
  int record[4]={1,int(value),int(ImageLoader::D3DFormatToImageFormat(D3DFORMAT(value))),0};
  if(fwrite(record,sizeof(record),1,out)!=1)return 5;++count;
 }
 if(ImageLoader::D3DFormatToImageFormat(D3DFMT_A8R8G8B8)!=IMAGE_FORMAT_BGRA8888 ||
    ImageLoader::ImageFormatToD3DFormat(IMAGE_FORMAT_RGBA8888)!=D3DFMT_A8B8G8R8 ||
    ImageLoader::D3DFormatToImageFormat(D3DFMT_DXT1)!=IMAGE_FORMAT_DXT1)return 7;
#ifdef BITMAP_SOURCE_TEST
 if(ImageLoader::ImageFormatToD3DFormat(ImageFormat(-2))!=D3DFMT_UNKNOWN ||
    ImageLoader::ImageFormatToD3DFormat(ImageFormat(NUM_IMAGE_FORMATS))!=D3DFMT_UNKNOWN)return 8;
#endif
 if(fclose(out))return 6;printf("D3D format boundary: %d records.\n",count);
}
