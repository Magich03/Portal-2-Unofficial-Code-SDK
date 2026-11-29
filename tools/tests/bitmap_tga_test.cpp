#include "bitmap/tgaloader.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
static void ColorFor(int index,unsigned char p[4]){p[0]=static_cast<unsigned char>(index*7);p[1]=static_cast<unsigned char>(index*13);p[2]=static_cast<unsigned char>(index*23);p[3]=static_cast<unsigned char>(index*31);}
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const int widths[]={1,2,7,16},heights[]={1,3,8};
#ifdef BITMAP_SOURCE_TEST
 const int passes=2;
#else
 const int passes=1;
#endif
 for(int cross=0;cross<passes;++cross)for(int mode=0;mode<11;++mode)for(int w:widths)for(int h:heights)for(int orient=0;orient<4;++orient)for(int prefix=0;prefix<2;++prefix){
 bool indexed=mode>=5,rle=mode==3 || mode==4 || (mode>=7 && mode!=9);int bytes=mode==0 || indexed?1:(mode==2 || mode==4?4:3),pb=mode>=9?1:(mode==6 || mode==8)?4:3;
 unsigned char header[18]={};header[0]=prefix?5:0;header[1]=indexed?1:0;header[2]=mode==0?3:indexed?(rle?9:1):(rle?10:2);header[5]=indexed?16:0;header[7]=indexed?pb*8:0;header[12]=w;header[14]=h;header[16]=bytes*8;header[17]=orient*16;
 CUtlBuffer b(0,0,0);unsigned char zeros[7]={};if(prefix)b.Put(zeros,7);b.Put(header,18);b.Put(zeros,header[0]);
 if(indexed)for(int i=0;i<16;++i){unsigned char p[4];ColorFor(i,p);b.Put(p,pb);}
 for(int start=0;start<w*h;){int count=w*h-start;if(count>3-start%3)count=3-start%3;if(!cross && count>w-start%w)count=w-start%w;bool repeat=rle && (start/3)%2==0;if(rle){unsigned char packet=static_cast<unsigned char>((count-1)|(repeat?128:0));b.Put(&packet,1);}
 for(int j=0;j<(repeat?1:count);++j){unsigned char p[4];int index=(start+j)/3;if(indexed || mode==0){p[0]=index%16;}else ColorFor(index,p);b.Put(p,bytes);}start+=count;}
 b.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);int iw=-1,ih=-1;ImageFormat fmt=IMAGE_FORMAT_UNKNOWN;float gamma=0;
 if(TGALoader::TGAHeaderSize()!=18 || !TGALoader::GetInfo(b,&iw,&ih,&fmt,&gamma) || iw!=w || ih!=h || gamma!=2.2f || b.TellGet()!=(prefix?25:18))return 4;
 ImageFormat expectedFormat=mode==0 || indexed?IMAGE_FORMAT_I8:bytes==4?IMAGE_FORMAT_ABGR8888:IMAGE_FORMAT_BGR888;if(fmt!=expectedFormat)return 5;
 b.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);CUtlMemory<unsigned char> image;int ow=-1,oh=-1;
 if(!TGALoader::LoadRGBA8888(b,image,ow,oh) || ow!=w || oh!=h)return 6;
 for(int i=0;i<w*h;++i){int y=i/w;if(!(orient&2))y=h-1-y;const unsigned char *d=image.Base()+(y*w+i%w)*4;unsigned char c[4];int index=i/3;
 if(mode==0){c[0]=c[1]=c[2]=index%16;c[3]=255;}else {unsigned char p[4];ColorFor(indexed?index%16:index,p);c[0]=p[2];c[1]=p[1];c[2]=p[0];c[3]=(indexed?pb:bytes)==4?p[3]:255;if(indexed && pb==1){c[0]=c[1]=c[2]=p[0];c[3]=255;}if(indexed && pb==4){c[0]=p[3];c[1]=p[2];c[2]=p[1];c[3]=p[0];}}
 if(memcmp(d,c,4)){printf("mode=%d w=%d h=%d orientation=%d prefix=%d pixel=%d actual=%u,%u,%u,%u expected=%u,%u,%u,%u\n",mode,w,h,orient,prefix,i,d[0],d[1],d[2],d[3],c[0],c[1],c[2],c[3]);return 7;}}
#ifdef BITMAP_SOURCE_TEST
 if(!cross && w<=2 && h<=3)for(int cut=prefix?7:0;cut<b.TellPut();++cut){
  CUtlBuffer truncated(0,0,0);truncated.Put(b.Base(),cut);truncated.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);
  CUtlMemory<unsigned char> preserved;preserved.EnsureCapacity(16);memset(preserved.Base(),0xA7,16);int tw=-7,th=-9;
  if(TGALoader::LoadRGBA8888(truncated,preserved,tw,th) || tw!=-7 || th!=-9)return 10;
  for(int k=0;k<16;++k)if(preserved[k]!=0xA7)return 11;
 }
#endif
 unsigned char record[1024]={};memcpy(record,image.Base(),w*h*4);if(!cross && fwrite(record,sizeof(record),1,out)!=1)return 8;
 }
 if(fclose(out))return 9;puts("TGA: 1056 raw/RLE truecolor, grayscale and palette images; header cursor, ID fields, orientations; source additionally checks cross-row packets.");
}
