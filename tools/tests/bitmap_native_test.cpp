#include "bitmap/bitmap.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
static bool Check(bool v,int line){if(!v)std::printf("FAIL line %d\n",line);return v;}
#define CHECK(v) do {if(!Check((v),__LINE__))return 1;}while(0)
static int Field(const Bitmap_t &b,int offset){int result;std::memcpy(&result,reinterpret_cast<const unsigned char*>(&b)+offset,4);return result;}
int main(){
 static_assert(sizeof(Bitmap_t)==28,"Portal 2 Win32 Bitmap_t size from PDB");
 Bitmap_t b;CHECK(!b.IsValid() && b.GetBits()==nullptr && b.Format()==IMAGE_FORMAT_UNKNOWN);
 unsigned char external[128];std::memset(external,0xA7,sizeof(external));
 b.SetBuffer(5,4,IMAGE_FORMAT_RGBA8888,external,false,32);
 CHECK(b.IsValid() && b.Width()==5 && b.Height()==4 && b.Stride()==32 && !b.GetOwnsBuffer());
 CHECK(Field(b,0)==5 && Field(b,4)==4 && Field(b,8)==4 && Field(b,12)==32 && Field(b,20)==IMAGE_FORMAT_RGBA8888);
 unsigned char *pointer;std::memcpy(&pointer,reinterpret_cast<const unsigned char*>(&b)+24,4);CHECK(pointer==external);
 CHECK(reinterpret_cast<const unsigned char*>(&b)[16]==0);
 const Bitmap_t &cb=b;CHECK(b.GetPixel(3,2)==external+76 && cb.GetPixel(3,2)==external+76);
 for(int y=0;y<4;++y)for(int x=0;x<5;++x)b.SetColor(x,y,Color(x+10,y+20,x+y+30,255));
 for(int y=0;y<4;++y){for(int i=20;i<32;++i)CHECK(external[y*32+i]==0xA7);for(int x=0;x<5;++x){Color c=b.GetColor(x,y);CHECK(c.r()==x+10 && c.g()==y+20 && c.b()==x+y+30 && c.a()==255);}}
 Bitmap_t view;view.MakeLogicalCopyOf(b);CHECK(view.GetBits()==external && !view.GetOwnsBuffer());view.Clear();CHECK(b.GetColor(0,0).r()==10);
 Bitmap_t owned;owned.Init(5,4,IMAGE_FORMAT_BGRA8888,24);CHECK(owned.IsValid() && owned.GetOwnsBuffer());std::memset(owned.GetBits(),0xC3,96);
 owned.SetPixelData(b);CHECK(owned.GetColor(4,3).b()==37);for(int y=0;y<4;++y)for(int i=20;i<24;++i)CHECK(owned.GetBits()[y*24+i]==0xC3);
 Bitmap_t transfer;auto *old=owned.GetBits();transfer.MakeLogicalCopyOf(owned,true);CHECK(transfer.GetOwnsBuffer() && !owned.GetOwnsBuffer() && transfer.GetBits()==old);owned.Clear();CHECK(transfer.IsValid());
 // Overlapping self-blit must read the original source rectangle.
 transfer.SetPixelData(transfer,0,0,4,3,1,1);CHECK(transfer.GetColor(4,3).r()==13 && transfer.GetColor(4,3).g()==22);
 Bitmap_t clipped;clipped.Init(3,3,IMAGE_FORMAT_RGBA8888);std::memset(clipped.GetBits(),0,36);clipped.SetPixelData(b,-2,-1);CHECK(clipped.GetColor(0,0).r()==12 && clipped.GetColor(2,2).g()==23);
 b.Crop(1,1,3,2);CHECK(b.GetOwnsBuffer() && b.Width()==3 && b.Height()==2 && b.Stride()==12 && b.GetColor(0,0).r()==11 && b.GetColor(2,1).g()==22);
 CHECK(external[0]==10); // Cropping a borrowed buffer must not free/write it.
 Bitmap_t separate;separate.Crop(1,0,2,2,&b);CHECK(separate.Width()==2 && separate.GetColor(0,0).r()==12 && b.Width()==3);
 separate.Clear();separate.Clear();CHECK(!separate.IsValid() && separate.Stride()==0);
 for(int i=0;i<2000;++i){separate.Init(7,3,IMAGE_FORMAT_RGBA8888,32);CHECK(separate.IsValid());separate.SetColor(6,2,Color(1,2,3,4));CHECK(separate.GetColor(6,2).a()==4);}
 separate.Init(-1,2,IMAGE_FORMAT_RGBA8888);CHECK(!separate.IsValid());
 puts("Native Bitmap_t: PDB layout, borrowed/owned lifetime, transfer, strides, color conversion, clipped/self blits and crops passed.");
}
