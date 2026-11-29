
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "tier1/memstack.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define check(x) do {if(!(x)){fprintf(stderr,"stack assertion %d\n",__LINE__);exit(2);}}while(0)
static unsigned roundUp(unsigned n,unsigned alignment){return (n+alignment-1)&~(alignment-1);}
static void record(FILE*out,CMemoryStack&stack){float values[]={float(stack.GetUsed()),float(stack.GetSize()),float(stack.GetMaxSize()),float(stack.GetCurrentAllocPoint())};check(fwrite(values,4,4,out)==4);}
int main(int argc,char**argv){
 if(argc!=2)return 1;FILE*out=fopen(argv[1],"wb");if(!out)return 1;SYSTEM_INFO sys;GetSystemInfo(&sys);check(sys.dwPageSize==4096);
 for(unsigned alignment=4;alignment<=64;alignment*=2)for(unsigned commit=4096;commit<=16384;commit*=2)for(unsigned initial=0;initial<=2;++initial)for(unsigned phase=0;phase<8;++phase){
  CMemoryStack stack;check(stack.Init(65536,commit,initial*commit,alignment));unsigned expectedUsed=0,expectedCommit=initial*commit;record(out,stack);
  for(unsigned i=0;i<32;++i){unsigned amount=(i*97+phase*37)%1200;unsigned rounded=amount?roundUp(amount,alignment):alignment;
   void*p=stack.Alloc(amount,true);check(p==static_cast<unsigned char*>(stack.GetBase())+expectedUsed);check((reinterpret_cast<uintp>(p)&(alignment-1))==0);
   for(unsigned j=0;j<rounded;++j)check(static_cast<unsigned char*>(p)[j]==0);memset(p,i+1,rounded);expectedUsed+=rounded;
   if(expectedUsed>expectedCommit)expectedCommit=roundUp(expectedUsed,commit);check(stack.GetUsed()==expectedUsed&&stack.GetSize()==expectedCommit);record(out,stack);
  }
  void*region=nullptr;unsigned bytes=0;stack.Access(&region,&bytes);check(region==stack.GetBase()&&bytes==expectedUsed);
  unsigned mark=roundUp(expectedUsed/2,alignment);stack.FreeToAllocPoint(mark,false);check(stack.GetUsed()==mark&&stack.GetSize()==expectedCommit);record(out,stack);
  mark=roundUp(mark/2,alignment);stack.FreeToAllocPoint(mark,true);unsigned floor=initial*commit;unsigned required=roundUp(mark,commit);if(required<floor)required=floor;check(stack.GetUsed()==mark&&stack.GetSize()==required);check(static_cast<unsigned char*>(stack.GetBase())[0]==1);record(out,stack);
  check(stack.CommitSize(0));check(stack.GetSize()==roundUp(mark,commit));record(out,stack);
  check(stack.CommitSize(65536));check(stack.GetSize()==65536);record(out,stack);
  check(!stack.Alloc(65536));check(stack.GetUsed()==mark);record(out,stack);
  stack.FreeAll(false);check(stack.GetUsed()==0&&stack.GetSize()==65536);record(out,stack);
  stack.FreeAll(true);check(stack.GetUsed()==0&&stack.GetSize()==0);record(out,stack);
  MEMORY_BASIC_INFORMATION state;check(VirtualQuery(stack.GetBase(),&state,sizeof(state))==sizeof(state));check(state.State==MEM_RESERVE);
  check(stack.Alloc(0,true)==stack.GetBase());check(stack.GetUsed()==alignment&&stack.GetSize()==commit);record(out,stack);
  stack.Term();check(stack.GetBase()==nullptr);
 }
 fclose(out);return 0;
}
