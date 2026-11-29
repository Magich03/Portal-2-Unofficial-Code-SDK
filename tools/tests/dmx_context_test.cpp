#include "tier0/platform.h"
#include "dmxloader/dmxloader.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
static void Check(bool value,int line) { if(!value){fprintf(stderr,"failed line %d\n",line);exit(10);} }
#define CHECK(x) Check(!!(x),__LINE__)
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 CHECK(!DMXAlloc(4));DecommitDMXMemory();EndDMXContext(true);
 const unsigned sizes[]={0,1,2,3,4,5,7,8,15,16,31,256,4095,4096,4097,65535};
 for(unsigned cycle=0;cycle<8;++cycle) {
  BeginDMXContext();unsigned used=0;unsigned char *base=nullptr;
  for(unsigned n:sizes) {
   auto *p=static_cast<unsigned char*>(DMXAlloc(n));CHECK(p);if(!base)base=p;
   unsigned rounded=n?((n+3)&~3u):4;
   CHECK(p==base+used && (reinterpret_cast<std::uintptr_t>(p)&3)==0);
   memset(p,int(cycle+1),rounded);unsigned rec[3]={unsigned(p-base),rounded,unsigned(p[rounded-1])};
   CHECK(fwrite(rec,sizeof(rec),1,out)==1);used+=rounded;
  }
  BeginDMXContext();auto *next=static_cast<unsigned char*>(DMXAlloc(0));CHECK(next==base+used);
  CHECK(base[0]==cycle+1);EndDMXContext(false);CHECK(!DMXAlloc(4));
  BeginDMXContext();auto *reused=static_cast<unsigned char*>(DMXAlloc(4));CHECK(reused==base && reused[0]==cycle+1);
  DecommitDMXMemory();auto *reset=static_cast<unsigned char*>(DMXAlloc(4));CHECK(reset==base);
  EndDMXContext(true);BeginDMXContext();auto *whole=static_cast<unsigned char*>(DMXAlloc(2u*1024u*1024u));CHECK(whole==base);
  whole[0]=1;whole[2u*1024u*1024u-1]=2;CHECK(!DMXAlloc(1));
  unsigned record[6]={used,unsigned(next-base),unsigned(reused==base),unsigned(reset==base),unsigned(whole==base),unsigned(whole[0]+whole[2u*1024u*1024u-1])};
  CHECK(fwrite(record,sizeof(record),1,out)==1);EndDMXContext(true);CHECK(!DMXAlloc(0));
 }
#ifdef DMX_SOURCE_TEST
 BeginDMXContext();CHECK(!DMXAlloc(size_t(-1)));CHECK(DMXAlloc(4));EndDMXContext(true);
#endif
 CHECK(fclose(out)==0);puts("DMX contexts: arena alignment/offsets, reuse, non-nested Begin, decommit, exhaustion and inactive allocation passed.");
}
