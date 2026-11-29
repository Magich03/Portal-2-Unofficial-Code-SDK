#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int widths[]={1,2,4,8,16},heights[]={1,2,4,8},depths[]={1,2,4};
 const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_I8,IMAGE_FORMAT_BGR565};
 const float gammas[]={1.0f,2.2f,0.5f,2.2f,2.2f};
 for(int w:widths)for(int h:heights)for(int depth:depths)for(auto format:formats)for(int g=0;g<5;++g)for(int count=0;count<3;++count){
 if(g>=3 && format!=IMAGE_FORMAT_RGB888)continue;float gamma=gammas[g],target=g==3?1.0f:g==4?0.5f:gamma;
 unsigned char src[2048],saved[2048],dst[4096];for(int i=0;i<2048;++i)src[i]=static_cast<unsigned char>(i*37+w*11+h*7);memcpy(saved,src,sizeof(src));memset(dst,0xA7,sizeof(dst));
 ImageLoader::GenerateMipmapLevels(src,dst,w,h,depth,format,gamma,target,count);
 if(memcmp(src,saved,sizeof(src)))return 4;
 int levels=count?count:ImageLoader::GetNumMipMapLevels(w,h,depth),bytes=0,lw=w,lh=h,ld=depth;
 for(int i=0;i<levels;++i){bytes+=ImageLoader::GetMemRequired(lw,lh,ld,format,false);lw=lw>1?lw/2:1;lh=lh>1?lh/2:1;ld=ld>1?ld/2:1;}
 for(int i=bytes;i<4096;++i)if(dst[i]!=0xA7)return 5;
 if(fwrite(dst,sizeof(dst),1,out)!=1)return 6;
 }
 if(fclose(out))return 7;puts("Mipmaps: 3060 chains, volume depths, five output formats, equal and unequal gamma, full/one/two levels and guards passed.");
}
