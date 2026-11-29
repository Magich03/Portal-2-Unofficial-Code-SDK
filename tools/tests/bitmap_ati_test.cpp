#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
static unsigned Scalar(const unsigned char *src,int index){
 unsigned first=src[0],second=src[1];
 if(index==0)return first;if(index==1)return second;
 if(first>second)return ((8-index)*first+(index-1)*second)/7;
 if(index==6)return 0;if(index==7)return 255;
 return ((6-index)*first+(index-1)*second)/5;
}
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int dims[][2]={{1,1},{2,3},{3,2},{4,4},{8,4},{4,8},{8,12},{12,8}};
 unsigned seed=2187;
 for(int channels=1;channels<=2;++channels)for(auto &dim:dims)for(int trial=0;trial<256;++trial)for(int offset=16;offset<20;++offset){
 unsigned char src[512],saved[512],dst[1600];
 for(auto &v:src){seed=seed*1664525u+1013904223u;v=static_cast<unsigned char>(seed>>24);}
 const int w=dim[0],h=dim[1],columns=(w+3)/4,blocks=columns*((h+3)/4);
 for(int b=0;b<blocks;++b)for(int c=0;c<channels;++c){
  unsigned char *s=src+offset+(b*channels+c)*8;
  s[0]=static_cast<unsigned char>(trial);s[1]=static_cast<unsigned char>(trial%3==0?trial:255-trial);
  if(trial<4){std::uint64_t bits=0;for(int i=0;i<16;++i)bits|=std::uint64_t(i%8)<<(3*i);for(int i=0;i<6;++i)s[2+i]=static_cast<unsigned char>(bits>>(8*i));}
 }
 memcpy(saved,src,sizeof(src));memset(dst,0xA7,sizeof(dst));
 if(!ImageLoader::ConvertImageFormat(src+offset,channels==1?IMAGE_FORMAT_ATI1N:IMAGE_FORMAT_ATI2N,dst+offset,IMAGE_FORMAT_BGRA8888,w,h))return 4;
 if(memcmp(saved,src,sizeof(src)))return 5;
 for(int i=0;i<1600;++i)if((i<offset || i>=offset+w*h*4) && dst[i]!=0xA7)return 6;
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  const unsigned char *d=dst+offset+4*(y*w+x);
  if(d[0] || d[3] || (channels==1 && d[1]))return 7;
  for(int c=0;c<channels;++c){
   const unsigned char *s=src+offset+(((y/4)*columns+x/4)*channels+c)*8;
   const int bit=((y%4)*4+x%4)*3;
   unsigned selector=0;for(int j=0;j<3;++j)selector|=((s[2+(bit+j)/8]>>((bit+j)%8))&1)<<j;
   if(d[c==0?2:1]!=Scalar(s,selector))return 8;
  }
 }
 if(fwrite(dst,sizeof(dst),1,out)!=1)return 9;
 }
 if(fclose(out))return 10;
 puts("ATI1N/ATI2N: 16384 images; scalar modes, all endpoint values, channel layout, small mips/multiple blocks, four alignments, guards/source passed.");
}
