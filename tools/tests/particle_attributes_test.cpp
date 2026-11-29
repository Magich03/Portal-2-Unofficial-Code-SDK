#include "particles/particles.h"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"attribute copy line %d: %s\n",__LINE__,#x); return 1; } } while(0)
using NativeCopy = void (__thiscall *)(const CParticleAttributeAddressTable *, int, int);

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    FILE *file=fopen(argv[1],"rb");CHECK(file);
    unsigned char code[736];CHECK(fread(code,1,sizeof(code),file)==sizeof(code));CHECK(fgetc(file)==EOF);fclose(file);
    void *executable=VirtualAlloc(nullptr,sizeof(code),MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);CHECK(executable);
    memcpy(executable,code,sizeof(code));DWORD previous;
    CHECK(VirtualProtect(executable,sizeof(code),PAGE_EXECUTE_READ,&previous));
    CHECK(FlushInstructionCache(GetCurrentProcess(),executable,sizeof(code)));
    auto native=reinterpret_cast<NativeCopy>(executable);
    unsigned random=0x72415a3;
    int cases=0;
    for(int pattern=0;pattern<8;++pattern)for(int source=0;source<16;++source)for(int destination=0;destination<16;++destination)
    {
        uint32_t logical[24][16][3];
        float actual[24][64], reference[24][64], expected[24][64];
        CParticleAttributeAddressTable candidate{}, oracle{};
        memset(actual,0xa5,sizeof(actual));
        for(int attribute=0;attribute<24;++attribute)
        {
            const size_t strides[]={0,4,12,8};const size_t stride=strides[(attribute+pattern)%4];
            candidate.m_nFloatStrides[attribute]=oracle.m_nFloatStrides[attribute]=stride;
            candidate.m_pAttributes[attribute]=actual[attribute]+4;
            oracle.m_pAttributes[attribute]=reference[attribute]+4;
            for(int p=0;p<16;++p)for(int c=0;c<3;++c)
            {
                random=random*1664525u+1013904223u;
                uint32_t bits=random;
                // Native x87 loads can quiet signaling NaNs. Compare finite
                // values here; raw integer bit preservation is checked below.
                if((bits&0x7f800000u)==0x7f800000u)bits^=0x00800000u;
                logical[attribute][p][c]=bits;
            }
            int at=4;
            for(int group=0;group<4;++group)for(int c=0;c<(stride==12?3:1);++c)for(int lane=0;lane<4;++lane)
                memcpy(&actual[attribute][at++],&logical[attribute][4*group+lane][c],4);
        }
        memcpy(reference,actual,sizeof(actual));memcpy(expected,actual,sizeof(actual));
        for(int attribute=0;attribute<24;++attribute)
        {
            const size_t stride=candidate.m_nFloatStrides[attribute];
            if(stride!=4 && stride!=12)continue;
            for(int c=0;c<3;++c)logical[attribute][destination][c]=logical[attribute][source][c];
            int at=4;
            for(int group=0;group<4;++group)for(int c=0;c<(stride==12?3:1);++c)for(int lane=0;lane<4;++lane)
                memcpy(&expected[attribute][at++],&logical[attribute][4*group+lane][c],4);
        }
        candidate.CopyParticleAttributes(source,destination);
        native(&oracle,source,destination);
        CHECK(!memcmp(actual,expected,sizeof(actual)));
        CHECK(!memcmp(actual,reference,sizeof(actual)));
        ++cases;
    }
    CParticleAttributeAddressTable table{};
    float storage[16]{};
    table.m_pAttributes[0]=storage;table.m_nFloatStrides[0]=4;
    const uint32_t integers[]={0xffffffffu,0x7f800001u,0xff800001u,0x80000000u,0x7fffffffu};
    for(uint32_t bits:integers)
    {
        memcpy(storage,&bits,4);table.CopyParticleAttributes(0,7);
        CHECK(!memcmp(storage,storage+7,4));
    }
    float before[16];memcpy(before,storage,sizeof(storage));
    table.CopyParticleAttributes(-1,3);table.CopyParticleAttributes(0,-1);
    CHECK(!memcmp(before,storage,sizeof(storage)));
    table.m_pAttributes[0]=nullptr;table.CopyParticleAttributes(0,3);
    CHECK(VirtualFree(executable,0,MEM_RELEASE));
    printf("PASS: %d native-oracle copies across 24 attributes, guards, integer bit preservation and invalid-input guards\n",cases);
}
