#include "particles/particles.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <new>
#include <climits>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"operator line %d: %s\n",__LINE__,#x); return 1; } } while(0)
struct Invocation { int block, first, count, mask; CParticleCollection *particles; void *context; };
class ScalarProbe : public CParticleOperatorInstance
{
public:
    mutable Invocation calls[3]{};
    mutable int count=0;
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    void Record(int block, CParticleCollection *particles, int first, int n, int mask, void *context) const
    {
        if(count>=3)std::abort();
        calls[count++]={block,first,n,mask,particles,context};
    }
    void InitNewParticlesScalar(CParticleCollection *p, int first, int n, int mask, void *context) const override
    { Record(0,p,first,n,mask,context); }
};
class BlockProbe : public ScalarProbe
{
public:
    void InitNewParticlesBlock(CParticleCollection *p, int first, int n, int mask, void *context) const override
    { Record(1,p,first,n,mask,context); }
};
using NativeDispatch = void (__thiscall *)(const CParticleOperatorInstance *, CParticleCollection *, int, int, int, void *);

template<class Probe> int Exercise(NativeDispatch native)
{
    // The dispatcher forwards these pointers without accessing the collection
    // or context. Distinct tokens let us verify that forwarding independently.
    int collectionToken, contextToken;
    auto *particles=reinterpret_cast<CParticleCollection *>(&collectionToken);
    for(int first=0;first<32;++first)for(int n=0;n<=67;++n)
    {
        Probe source, reference;
        const int mask=(first&1)?0xabcdef:0;
        source.InitNewParticles(particles,first,n,mask,&contextToken);
        native(&reference,particles,first,n,mask,&contextToken);
        CHECK(source.count==reference.count);
        CHECK(!memcmp(source.calls,reference.calls,sizeof(source.calls)));
        int visited[100]={};
        for(int i=0;i<source.count;++i)
        {
            const auto &call=source.calls[i];
            CHECK(call.particles==particles && call.context==&contextToken && call.mask==mask);
            const int begin=call.first*(call.block?4:1), count=call.count*(call.block?4:1);
            CHECK(begin>=first && begin+count<=first+n && count>0);
            for(int j=begin;j<begin+count;++j)++visited[j];
            if(n<16)CHECK(!call.block && source.count==1 && count==n);
        }
        for(int i=0;i<100;++i)CHECK(visited[i]==int(i>=first && i<first+n));
    }
    return 0;
}

int main(int argc,char **argv)
{
    CHECK(argc==2);FILE *file=fopen(argv[1],"rb");CHECK(file);
    unsigned char code[213];CHECK(fread(code,1,sizeof(code),file)==sizeof(code));CHECK(fgetc(file)==EOF);fclose(file);
    void *memory=VirtualAlloc(nullptr,sizeof(code),MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);CHECK(memory);
    memcpy(memory,code,sizeof(code));DWORD previous;
    CHECK(VirtualProtect(memory,sizeof(code),PAGE_EXECUTE_READ,&previous));
    CHECK(FlushInstructionCache(GetCurrentProcess(),memory,sizeof(code)));
    auto native=reinterpret_cast<NativeDispatch>(memory);
    CHECK(Exercise<ScalarProbe>(native)==0);CHECK(Exercise<BlockProbe>(native)==0);
    for(int i=0;i<256;++i)
    {
        auto *probe=new BlockProbe;
        CHECK(probe && (reinterpret_cast<size_t>(probe)&15)==0);
        probe->InitNewParticles(nullptr,i%4,17,123,nullptr);
        CHECK(probe->count>0);delete probe;
        void *debugMemory=CParticleOperatorInstance::operator new(sizeof(BlockProbe),1,__FILE__,__LINE__);
        CHECK(debugMemory && (reinterpret_cast<size_t>(debugMemory)&15)==0);
        auto *debugProbe=::new(debugMemory) BlockProbe;
        debugProbe->~BlockProbe();
        CParticleOperatorInstance::operator delete(debugMemory,1,__FILE__,__LINE__);
    }
    CParticleOperatorInstance::operator delete(nullptr);
    CParticleOperatorInstance::operator delete(nullptr,1,__FILE__,__LINE__);
    BlockProbe invalid;
    invalid.InitNewParticles(nullptr,-1,2,0,nullptr);
    invalid.InitNewParticles(nullptr,0,-1,0,nullptr);
    invalid.InitNewParticles(nullptr,INT_MAX,2,0,nullptr);
    CHECK(invalid.count==0);
    CHECK(VirtualFree(memory,0,MEM_RELEASE));
    puts("PASS: 4352 native dispatcher comparisons, exact range coverage, 512 aligned allocation lifecycles");
}
