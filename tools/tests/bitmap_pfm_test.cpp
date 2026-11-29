#ifdef BITMAP_SOURCE_TEST
#include "bitmap/bitmap.h"
static_assert(sizeof(Bitmap_t) == 28, "Native Portal 2 bitmap ABI");
#else
#include "legacy_bitmap/bitmap.h"
static_assert(sizeof(Bitmap_t) == 16, "Legacy test oracle bitmap ABI");
#endif
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int sizes[]={1,2,3,7,16};const float scales[]={0,0.5f,1,2,-1};
 for(int mode=0;mode<3;++mode)for(int w:sizes)for(int h:sizes)for(float scale:scales)for(int kind=0;kind<2;++kind){
 CUtlBuffer b(0,0,0);char header[128];int n=std::sprintf(header,"P%c\n%d %d\n-1.0\n",kind?'f':'F',w,h);b.Put(header,n);
 for(int i=0;i<w*h*3;++i){float value=float((i*13)%257-128)/8.0f;b.Put(&value,4);}
 b.SeekGet(CUtlBuffer::SEEK_HEAD,3);
 int iw=-1,ih=-1;ImageFormat fmt=IMAGE_FORMAT_UNKNOWN;
 if(!PFMGetInfo_AndAdvanceToTextureBits(b,iw,ih,fmt) || iw!=w || ih!=h || b.TellGet()!=n || fmt!=(kind?IMAGE_FORMAT_R32F:IMAGE_FORMAT_RGB323232F))return 4;
 Bitmap_t image;bool ok=mode==0?PFMReadFileR32F(b,image,scale):mode==1?PFMReadFileRGB323232F(b,image,scale):PFMReadFileRGBA32323232F(b,image,scale);
 if(!ok || b.TellGet()!=n+w*h*12)return 5;
#ifdef BITMAP_SOURCE_TEST
 const unsigned char *bits=image.GetBits();
#else
 const unsigned char *bits=image.m_pBits;
#endif
 int channels=mode==0?1:mode==1?3:4;unsigned char serialized[4096]={};
 std::memcpy(serialized,bits,w*h*channels*4);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int c=0;c<channels;++c){float actual;std::memcpy(&actual,bits+((y*w+x)*channels+c)*4,4);int i=((h-1-y)*w+x)*3+c;float expected=c==3?1.0f:float((i*13)%257-128)/8.0f*scale;if(actual!=expected)return 6;}
 if(fwrite(serialized,sizeof(serialized),1,out)!=1)return 7;
 }
#ifdef BITMAP_SOURCE_TEST
 // Truncated inputs are rejected without replacing the caller's image.
 CUtlBuffer shortFile(0,0,0);const char text[]="PF\n2 2\n-1.0\n";shortFile.Put(text,sizeof(text)-1);
 Bitmap_t retained;retained.Init(1,1,IMAGE_FORMAT_RGBA8888);auto *before=retained.GetBits();
 if(PFMReadFileRGB323232F(shortFile,retained,1) || retained.GetBits()!=before)return 8;
#endif
 if(fclose(out))return 9;puts("PFM: 750 images; header cursor/format, three output layouts, scales and bottom-up row order passed.");
}
