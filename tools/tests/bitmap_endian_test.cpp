#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 int cases=0;
 for(int operation=0;operation<3;++operation)for(int format=-1;format<NUM_IMAGE_FORMATS;++format)
 for(int shape=0;shape<5;++shape)for(int pattern=0;pattern<2;++pattern) {
  unsigned char data[1056],saved[1056];for(int i=0;i<1056;++i)data[i]=static_cast<unsigned char>(pattern?i*37+11:i);memcpy(saved,data,sizeof(data));
  int size=shape==0?0:shape==1?63:shape==2?256:shape==3?144:149;
  int width=shape>=3?5:0,stride=shape>=3?36:0;
  auto fn=operation==0?ImageLoader::PreConvertSwapImageData:operation==1?ImageLoader::PostConvertSwapImageData:ImageLoader::ByteSwapImageData;
  fn(data+16,size,ImageFormat(format),width,stride);
  if(memcmp(data,saved,16) || memcmp(data+16+size,saved+16+size,1040-size))return 4;
  if(fwrite(data,1,sizeof(data),out)!=sizeof(data))return 5;
  fn(data+16,size,ImageFormat(format),width,stride);
  if(memcmp(data,saved,sizeof(data)))return 6;
  ++cases;
 }
 if(fclose(out))return 7;printf("Endian image API: %d cases; guards, row padding and double-swap restoration passed.\n",cases);
}
