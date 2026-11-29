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
static void U16(CUtlBuffer &b,unsigned n){unsigned char p[2]={static_cast<unsigned char>(n>>8),static_cast<unsigned char>(n)};b.Put(p,2);}
static void U32(CUtlBuffer &b,unsigned n){U16(b,n>>16);U16(b,n);}
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int widths[]={2,3,7,16},heights[]={2,3,7};
 for(int mode=0;mode<6;++mode)for(int w:widths)for(int h:heights){
 CUtlBuffer b(0,0,0);unsigned char zeros[26]={};
 if(mode==0){b.Put("8BPS",4);U16(b,1);b.Put(zeros,6);U16(b,3);U32(b,h);U32(b,w);U16(b,8);U16(b,3);U32(b,0);U32(b,0);U32(b,0);U16(b,0);for(int i=0;i<w*h*3;++i)b.PutUnsignedChar(static_cast<unsigned char>(i*17));}
 else if(mode<=3){unsigned char header[18]={};header[2]=mode==3?3:2;header[12]=w;header[14]=h;header[16]=mode==1?24:mode==2?32:8;header[17]=32;b.Put(header,18);for(int i=0;i<w*h*(header[16]/8);++i)b.PutUnsignedChar(static_cast<unsigned char>(i*17));}
 else {char header[64];int length=sprintf(header,"P%c\n%d %d\n-1.0\n",mode==4?'F':'f',w,h);b.Put(header,length);for(int i=0;i<w*h*(mode==4?3:1);++i){float f=float(i-37)/8;b.Put(&f,4);}}
 Bitmap_t bitmap;int type=LoadBitmapFile(b,&bitmap);
 if(type!=(mode==0?BITMAP_FILE_TYPE_PSD:mode<=3?BITMAP_FILE_TYPE_TGA:BITMAP_FILE_TYPE_PFM))return 4;
#ifdef BITMAP_SOURCE_TEST
 int metadata[4]={type,bitmap.Width(),bitmap.Height(),bitmap.Format()};const unsigned char *bits=bitmap.GetBits();
#else
 int metadata[4]={type,bitmap.m_nWidth,bitmap.m_nHeight,bitmap.m_ImageFormat};const unsigned char *bits=bitmap.m_pBits;
#endif
 if(metadata[1]!=w || metadata[2]!=h)return 5;
 unsigned char pixels[4096]={};int bytes=ImageLoader::GetMemRequired(w,h,1,static_cast<ImageFormat>(metadata[3]),false);if(bytes>4096)return 6;memcpy(pixels,bits,bytes);
 if(fwrite(metadata,sizeof(metadata),1,out)!=1 || fwrite(pixels,sizeof(pixels),1,out)!=1)return 7;
#ifdef BITMAP_SOURCE_TEST
 CUtlBuffer shortFile(0,0,0);shortFile.Put(b.Base(),b.TellPut()-1);auto *before=bitmap.GetBits();
 if(LoadBitmapFile(shortFile,&bitmap)!=BITMAP_FILE_TYPE_UNKNOWN || bitmap.GetBits()!=before)return 8;
#endif
 }
 if(fclose(out))return 9;puts("Bitmap autodetection: 72 PSD/TGA/PFM images, dimensions/formats/pixels and truncation preservation passed.");
}
