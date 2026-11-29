#ifdef BITMAP_SOURCE_TEST
#include "bitmap/bitmap.h"
static_assert(sizeof(Bitmap_t) == 28, "Native Portal 2 bitmap ABI");
#else
#include "legacy_bitmap/bitmap.h"
static_assert(sizeof(Bitmap_t) == 16, "Legacy test oracle bitmap ABI");
#endif
#include "bitmap/psd.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
static void Put16(CUtlBuffer &b,unsigned n){unsigned char p[2]={static_cast<unsigned char>(n>>8),static_cast<unsigned char>(n)};b.Put(p,2);}
static void Put32(CUtlBuffer &b,unsigned n){Put16(b,n>>16);Put16(b,n);}
static unsigned char Value(int c,int x,int y){return static_cast<unsigned char>(c*53+(x/3)*17+y*31);}
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int sizes[]={1,2,7,16,129},heights[]={1,2,3,7};
 const int modes[]={1,1,2,2,3,3,3,4,4},counts[]={1,2,1,2,3,4,5,4,5};
 for(int kind=0;kind<9;++kind)for(int w:sizes)for(int h:heights)for(int encoding=0;encoding<3;++encoding)for(int prefix=0;prefix<2;++prefix){
 int mode=modes[kind],channels=counts[kind];CUtlBuffer b(0,0,0);unsigned char zeros[7]={};b.Put(zeros,prefix?7:0);
 b.Put("8BPS",4);Put16(b,1);b.Put(zeros,6);Put16(b,channels);Put32(b,h);Put32(b,w);Put16(b,8);Put16(b,mode);
 Put32(b,mode==2?768:0);if(mode==2)for(int c=0;c<3;++c)for(int i=0;i<256;++i){unsigned char v=static_cast<unsigned char>(i*(c+1)+c*19);b.Put(&v,1);}
 Put32(b,5);b.Put(zeros,5);Put32(b,3);b.Put(zeros,3);Put16(b,encoding?1:0);
 std::vector<std::vector<unsigned char>> rows;
 for(int c=0;c<channels;++c)for(int y=0;y<h;++y){std::vector<unsigned char> row;
  for(int x=0;x<w;){int count=(std::min)(w-x,encoding==2?3-x%3:128);
   if(encoding==2 && count>1){row.push_back(static_cast<unsigned char>(257-count));row.push_back(Value(c,x,y));}
   else {if(encoding)row.push_back(static_cast<unsigned char>(count-1));for(int j=0;j<count;++j)row.push_back(Value(c,x+j,y));}
   x+=count;
  }rows.push_back(row);
 }
 if(encoding)for(const auto &row:rows)Put16(b,unsigned(row.size()));
 for(const auto &row:rows)b.Put(row.data(),int(row.size()));
 b.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);Bitmap_t image;
 if(!PSDReadFileRGBA8888(b,image))return 4;
#ifdef BITMAP_SOURCE_TEST
 const unsigned char *bits=image.GetBits();
#else
 const unsigned char *bits=image.m_pBits;
#endif
 for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int c=0;c<4;++c){int expected;
  if(c==3)expected=mode==4?(channels==5?Value(4,x,y):255):mode<=2?(channels==2?Value(1,x,y):255):(channels>3?Value(3,x,y):255);
  else if(mode==1)expected=Value(0,x,y);
  else if(mode==2)expected=static_cast<unsigned char>(Value(0,x,y)*(c+1)+c*19);
  else if(mode==4)expected=(std::max)(0,int(Value(c,x,y))+Value(3,x,y)-255);
  else expected=Value(c,x,y);
  if(bits[(y*w+x)*4+c]!=expected){printf("mismatch mode %d channels %d size %dx%d encoding %d pixel %d,%d channel %d actual %d expected %d\n",mode,channels,w,h,encoding,x,y,c,bits[(y*w+x)*4+c],expected);return 5;}
 }
 unsigned char record[4096]={};memcpy(record,bits,w*h*4);if(fwrite(record,sizeof(record),1,out)!=1)return 6;
#ifdef BITMAP_SOURCE_TEST
 if(w<=2 && h<=2)for(int length=0;length<b.TellPut();++length){
  CUtlBuffer shortFile(0,0,0);shortFile.Put(b.Base(),length);shortFile.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);
  Bitmap_t retained;retained.Init(1,1,IMAGE_FORMAT_RGBA8888);auto *before=retained.GetBits();memset(before,0xA7,4);
  // RGB extra channels are ignored by the reference and may be absent.
  int consumed=channels>4 && mode==3?int(rows.back().size())*h:0;
  if(length>=b.TellPut()-consumed)continue;
  if(PSDReadFileRGBA8888(shortFile,retained) || retained.GetBits()!=before || before[0]!=0xA7)return 7;
 }
#endif
 }

#ifdef BITMAP_SOURCE_TEST
 // Valid PackBits no-ops and malformed rows are tested without the unsafe oracle.
 for(int malformed=0;malformed<4;++malformed){
  CUtlBuffer b(0,0,0);unsigned char zeros[6]={};b.Put("8BPS",4);Put16(b,1);b.Put(zeros,6);
  Put16(b,1);Put32(b,1);Put32(b,1);Put16(b,8);Put16(b,1);
  Put32(b,0);Put32(b,0);Put32(b,0);Put16(b,1);
  unsigned char valid[]={128,0,42,128},overrun[]={1,42,43},missing[]={0},empty[]={128};
  auto *bytes=malformed==0?valid:malformed==1?overrun:malformed==2?missing:empty;
  int length=malformed==0?4:malformed==1?3:1;Put16(b,length);b.Put(bytes,length);
  Bitmap_t image;image.Init(1,1,IMAGE_FORMAT_RGBA8888);auto *before=image.GetBits();memset(before,0xA7,4);
  bool ok=PSDReadFileRGBA8888(b,image);
  if(!malformed){if(!ok || image.GetBits()[0]!=42 || image.GetBits()[1]!=42 || image.GetBits()[2]!=42 || image.GetBits()[3]!=255)return 10;}
  else if(ok || image.GetBits()!=before || before[0]!=0xA7)return 11;
 }
#endif
 if(fclose(out))return 8;puts("PSD: 1080 images, four color modes, raw/literal/repeated packets and alpha match independent expected pixels.");
}
