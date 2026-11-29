#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv){
if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_I8,IMAGE_FORMAT_IA88,IMAGE_FORMAT_A8,IMAGE_FORMAT_RGB888_BLUESCREEN,IMAGE_FORMAT_BGR888_BLUESCREEN,IMAGE_FORMAT_BGR565,IMAGE_FORMAT_BGRX5551,IMAGE_FORMAT_BGRA5551,IMAGE_FORMAT_BGRA4444,IMAGE_FORMAT_ABGR8888,IMAGE_FORMAT_ARGB8888,IMAGE_FORMAT_BGRX8888,IMAGE_FORMAT_UV88,IMAGE_FORMAT_UVWQ8888,IMAGE_FORMAT_UVLX8888};
const int widths[]={0,1,2,7,16,31};
unsigned seed=1234567;
for(auto sf:formats)for(auto df:formats)for(int width:widths)for(int mode=0;mode<4;++mode){
unsigned char src[2048],saved[2048],dst[2048];
for(auto &v:src){seed=seed*1664525u+1013904223u;v=static_cast<unsigned char>(seed>>24);}
memcpy(saved,src,sizeof(src));memset(dst,0xA7,sizeof(dst));
int sb=ImageLoader::SizeInBytes(sf),db=ImageLoader::SizeInBytes(df);
int ss=width*sb+(mode&1?13:0),ds=width*db+(mode&2?11:0),offset=16+mode;
bool ok=ImageLoader::ConvertImageFormat(src+offset,sf,dst+offset,df,width,3,mode&1?ss:0,mode&2?ds:0);
if(!ok || memcmp(saved,src,sizeof(src)))return 4;
for(int i=0;i<2048;++i){bool pixel=false;for(int y=0;y<3;++y)if(i>=offset+y*ds && i<offset+y*ds+width*db)pixel=true;if(!pixel && dst[i]!=0xA7)return 5;}
if(sf==df || (sf==IMAGE_FORMAT_BGRA8888 && df==IMAGE_FORMAT_BGRX8888))for(int y=0;y<3;++y)if(memcmp(src+offset+y*ss,dst+offset+y*ds,width*sb))return 6;
if(fwrite(dst,sizeof(dst),1,out)!=1)return 7;
}
if(fclose(out))return 8;
puts("Dispatch: 8664 three-row images, 361 format pairs, four stride/alignment combinations; source/padding/guards preserved.");
}
