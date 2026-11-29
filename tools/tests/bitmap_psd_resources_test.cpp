#include "bitmap/psd.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
static void U16(CUtlBuffer &b,unsigned n){unsigned char p[2]={static_cast<unsigned char>(n>>8),static_cast<unsigned char>(n)};b.Put(p,2);}
static void U32(CUtlBuffer &b,unsigned n){U16(b,n>>16);U16(b,n);}
static void Resource(CUtlBuffer &b,unsigned type,const void *data,int size){b.Put("8BIM",4);U16(b,type);U16(b,0);U32(b,size);b.Put(data,size);if(size&1)b.PutChar(0);}
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 for(int length=0;length<32;++length)for(int prefix=0;prefix<2;++prefix)for(int present=0;present<2;++present)for(int duplicate=0;duplicate<2;++duplicate){
 unsigned char payload[32];for(int i=0;i<32;++i)payload[i]=static_cast<unsigned char>(i*23+length);
 CUtlBuffer info(0,0,0);U16(info,0x1c01);info.PutChar(5);U16(info,3);info.Put("bad",3);
 U16(info,0x1c02);info.PutChar(0x50);U16(info,2);info.Put("AB",2);
 if(present){U16(info,0x1c02);info.PutChar(5);U16(info,length);info.Put(payload,length);}
 if(duplicate && present){U16(info,0x1c02);info.PutChar(5);U16(info,1);info.PutChar(99);}
 CUtlBuffer resources(0,0,0);Resource(resources,0x400,payload,length);
 Resource(resources,0x404,info.Base(),info.TellPut());Resource(resources,0x405,payload,3);
 CUtlBuffer b(0,0,0);unsigned char zero[26]={};if(prefix)b.Put(zero,7);b.Put(zero,26);U32(b,length);b.Put(payload,length);U32(b,resources.TellPut());b.Put(resources.Base(),resources.TellPut());
 b.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);
 auto res=PSDGetImageResources(b).FindElement(PSDImageResources::eResFileInfo);
 if(b.TellGet()!=(prefix?7:0) || res.m_eType!=0x404 || res.m_numBytes!=info.TellPut() || memcmp(res.m_pvData,info.Base(),info.TellPut()))return 4;
 auto title=PSDResFileInfo(res).FindElement(PSDResFileInfo::eTitle);
 if(present){if(title.m_eType!=5 || title.m_numBytes!=length || !title.m_pvData || memcmp(title.m_pvData,payload,length))return 5;}
 else if(title.m_pvData || title.m_numBytes || title.m_eType)return 6;
 auto absent=PSDGetImageResources(b).FindElement(static_cast<PSDImageResources::Resource>(0x777));if(absent.m_pvData || absent.m_numBytes || absent.m_eType)return 7;
 unsigned char record[256]={};int values[6]={res.m_eType,res.m_numBytes,int(res.m_pvData-static_cast<const unsigned char*>(b.Base())),title.m_eType,title.m_numBytes,title.m_pvData?int(title.m_pvData-res.m_pvData):-1};memcpy(record,values,sizeof(values));memcpy(record+32,res.m_pvData,res.m_numBytes);
 if(fwrite(record,sizeof(record),1,out)!=1)return 8;
#ifdef BITMAP_SOURCE_TEST
 for(int cut=0;cut<resources.TellPut();++cut){auto item=PSDImageResources(cut,static_cast<const unsigned char*>(resources.Base())).FindElement(PSDImageResources::eResFileInfo);if(item.m_pvData && item.m_pvData+item.m_numBytes>static_cast<const unsigned char*>(resources.Base())+cut)return 9;}
 for(int cut=0;cut<info.TellPut();++cut){auto partial=res;partial.m_numBytes=static_cast<unsigned short>(cut);auto item=PSDResFileInfo(partial).FindElement(PSDResFileInfo::eTitle);if(item.m_pvData && item.m_pvData+item.m_numBytes>partial.m_pvData+cut)return 10;}
 for(int cut=0;cut<b.TellPut();++cut){CUtlBuffer partial(0,0,0);partial.Put(b.Base(),cut);partial.SeekGet(CUtlBuffer::SEEK_HEAD,prefix?7:0);auto item=PSDGetImageResources(partial).FindElement(PSDImageResources::eResFileInfo);if(item.m_pvData)return 11;}
#endif
 }

#ifdef BITMAP_SOURCE_TEST
 // The old reader assumes empty names. Native parsing handles Pascal-name padding.
 for(int length=0;length<256;++length){
  CUtlBuffer named(0,0,0);named.Put("8BIM",4);U16(named,0x404);named.PutUnsignedChar(static_cast<unsigned char>(length));
  for(int i=0;i<length;++i)named.PutChar('N');if((length+1)&1)named.PutChar(0);
  U32(named,3);named.Put("xyz",3);named.PutChar(0);
  auto found=PSDImageResources(named.TellPut(),static_cast<const unsigned char*>(named.Base())).FindElement(PSDImageResources::eResFileInfo);
  if(found.m_numBytes!=3 || !found.m_pvData || memcmp(found.m_pvData,"xyz",3))return 13;
 }
 CUtlBuffer oversized(0,0,0);oversized.Put("8BIM",4);U16(oversized,0x404);U16(oversized,0);U32(oversized,65536);
 for(int i=0;i<65536;++i)oversized.PutChar(0);
 if(PSDImageResources(oversized.TellPut(),static_cast<const unsigned char*>(oversized.Base())).FindElement(PSDImageResources::eResFileInfo).m_pvData)return 14;
#endif
 if(fclose(out))return 12;puts("PSD resources: 256 reference fixtures, metadata bytes/offsets, first-match and missing-element semantics passed.");
}
