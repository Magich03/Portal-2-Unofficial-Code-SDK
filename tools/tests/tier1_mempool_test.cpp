
#include "tier1/mempool.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define check(x) do {if(!(x)){fprintf(stderr,"pool assertion %d\n",__LINE__);exit(2);}}while(0)
int main(int argc,char**argv){
 if(argc!=2)return 1;FILE*out=fopen(argv[1],"wb");if(!out)return 1;
 for(int mode=0;mode<3;++mode)for(int size=1;size<=64;++size)for(int count=1;count<=8;++count){
  CUtlMemoryPool pool(size,count,mode,"pool test",1);check(pool.Count()==0&&pool.PeakCount()==0);check(pool.BlockSize()==(size<4?4:size));
  check(pool.Alloc(pool.BlockSize()+1)==nullptr);check(pool.Count()==0);
  void* blocks[64]={};int live=0;
  for(int i=0;i<64;++i){
   void*p=pool.AllocZero();blocks[i]=p;
   if(mode==0&&i>=count){check(!p);}else{check(p);++live;for(int j=0;j<pool.BlockSize();++j)check(static_cast<unsigned char*>(p)[j]==0);check(pool.IsAllocationWithinPool(p));check(!pool.IsAllocationWithinPool(static_cast<char*>(p)+1));memset(p,i+1,pool.BlockSize());}
   check(pool.Count()==live&&pool.PeakCount()==live);
  }
  check(!pool.IsAllocationWithinPool(nullptr));int outside;check(!pool.IsAllocationWithinPool(&outside));
  for(int i=0;i<64;++i)if(blocks[i])for(int j=0;j<pool.BlockSize();++j)check(static_cast<unsigned char*>(blocks[i])[j]==i+1);
  int peak=pool.PeakCount(),capacity=pool.Size();
  for(int i=0;i<64;++i)if(blocks[i]){pool.Free(blocks[i]);--live;check(pool.Count()==live);void*p=pool.Alloc();check(p==blocks[i]);pool.Free(p);}
  pool.Free(nullptr);check(pool.Count()==0&&pool.PeakCount()==peak);
  pool.Clear();check(pool.Count()==0&&pool.Size()==0&&pool.PeakCount()==peak);
  void*p=pool.AllocZero();check(p!=nullptr);if(p)pool.Free(p);
  float result[]={float(pool.BlockSize()),float(peak),float(capacity),float(pool.Size()),float(pool.PeakCount())};check(fwrite(result,4,5,out)==5);
 }

 for(int mode=0;mode<3;++mode)for(int size=1;size<=64;++size)for(int alignment=1;alignment<=64;alignment*=2){
  CUtlMemoryPool pool(size,3,mode,"aligned pool",alignment);void* blocks[10]={};int count=0;
  int rounded=((size<4?4:size)+alignment-1)&~(alignment-1);check(pool.BlockSize()==rounded);
  for(int i=0;i<10;++i){blocks[i]=pool.AllocZero();if(blocks[i]){++count;check((reinterpret_cast<uintp>(blocks[i])&(alignment-1))==0);memset(blocks[i],i+1,rounded);}else check(mode==0&&i>=3);}
  for(int i=0;i<10;++i)if(blocks[i]){for(int j=0;j<rounded;++j)check(static_cast<unsigned char*>(blocks[i])[j]==i+1);pool.Free(blocks[i]);}
  check(count==(mode==0?3:10));check(pool.Count()==0);float result[]={float(pool.BlockSize()),float(pool.PeakCount()),float(pool.Size())};check(fwrite(result,4,3,out)==3);
 }
 fclose(out);return 0;
}
