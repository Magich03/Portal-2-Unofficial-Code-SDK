#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
int main(int argc,char **argv){
if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_BGRX8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_BGR565,IMAGE_FORMAT_BGRX5551,IMAGE_FORMAT_BGRA5551,IMAGE_FORMAT_BGRA4444};
const int dims[][2]={{1,1},{2,3},{3,2},{4,4},{8,4},{4,8},{8,12},{12,8}};
unsigned seed=3721;
for(auto f:formats)for(auto &dim:dims)for(int trial=0;trial<128;++trial)for(int offset=16;offset<18;++offset){
unsigned char src[512],saved[512],dst[1600];
for(auto &v:src){seed=seed*1664525u+1013904223u;v=static_cast<unsigned char>(seed>>24);}
int w=dim[0],h=dim[1],blocks=((w+3)/4)*((h+3)/4),bytes=ImageLoader::SizeInBytes(f);
for(int b=0;b<blocks;++b){unsigned char *s=src+offset+b*16+8;
 if(trial%4==0){s[2]=s[0];s[3]=s[1];}
 if(trial%4==1){s[0]=s[1]=255;s[2]=s[3]=0;}
 if(trial%4==2){s[0]=s[1]=0;s[2]=s[3]=255;}
 if(trial<4)for(int y=0;y<4;++y)s[4+y]=0xe4;
 unsigned char *a=s-8;
 if(trial%4==0)a[1]=a[0];
 if(trial%4==1){a[0]=255;a[1]=0;}
 if(trial%4==2){a[0]=0;a[1]=255;}
 if(trial<4){std::uint64_t bits=0;for(int i=0;i<16;++i)bits|=std::uint64_t(i%8)<<(3*i);for(int i=0;i<6;++i)a[2+i]=static_cast<unsigned char>(bits>>(8*i));}
}
memcpy(saved,src,sizeof(src));memset(dst,0xA7,sizeof(dst));
if(!ImageLoader::ConvertImageFormat(src+offset,IMAGE_FORMAT_DXT5,dst+offset,f,w,h))return 4;
if(memcmp(saved,src,sizeof(src)))return 5;
for(int i=0;i<1600;++i)if((i<offset || i>=offset+w*h*bytes) && dst[i]!=0xA7)return 6;
// Hand-calculated white/black palette tests, including reference cyan at alpha 0.
if(f==IMAGE_FORMAT_RGBA8888 && (trial==1 || trial==2))for(int y=0;y<h;++y)for(int x=0;x<w;++x){
 unsigned char expected[4]={0,0,0,255};int index=x%4;
 if(trial==1){unsigned char v=index==0?255:index==1?0:index==2?170:85;expected[0]=expected[1]=expected[2]=v;}
 else if(index==3){expected[1]=expected[2]=255;expected[3]=0;}
 else {unsigned char v=index==0?0:index==1?255:127;expected[0]=expected[1]=expected[2]=v;}
 int ai=((y%4)*4+x%4)%8;
 const unsigned alphaHigh[]={255,0,218,182,145,109,72,36};
 const unsigned alphaLow[]={0,255,51,102,153,204,0,255};
 expected[3]=static_cast<unsigned char>(trial==1?alphaHigh[ai]:alphaLow[ai]);
 if(memcmp(dst+offset+4*(y*w+x),expected,4))return 7;
}
if(fwrite(dst,sizeof(dst),1,out)!=1)return 8;
}
if(fclose(out))return 9;
puts("DXT5: 18432 images, nine output formats, small mips and multi-block layouts, both palette modes/equal endpoints, guards/source preserved.");
}
