#include "particles/particles.h"
#include <cstdio>
#include <cstring>
#include <array>

// Test-only pointer-to-member access, without changing native declarations or layout.
// Explicit instantiation permits naming private members (C++ [temp.explicit]).
template<class Tag, typename Tag::Type Member> struct MemberAccess
{
    friend typename Tag::Type Access(Tag) { return Member; }
};
struct CurrentTable { using Type=CParticleAttributeAddressTable CParticleCollection::*; friend Type Access(CurrentTable); };
struct PreviousTable { using Type=CParticleAttributeAddressTable CParticleCollection::*; friend Type Access(PreviousTable); };
struct CopyHistory { using Type=void (CParticleCollection::*)() const; friend Type Access(CopyHistory); };
template struct MemberAccess<CurrentTable, &CParticleCollection::m_ParticleAttributes>;
template struct MemberAccess<PreviousTable, &CParticleCollection::m_PreviousFrameAttributes>;
template struct MemberAccess<CopyHistory, &CParticleCollection::CopyParticleAttributesToPreviousAttributes>;
class Collection : public CParticleCollection { public: Collection() = default; };
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"history line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main()
{
    constexpr unsigned capacity=16*12+8;
    using Storage=std::array<std::array<unsigned,capacity>,MAX_PARTICLE_ATTRIBUTES>;
    Storage current{},previous{},original{};
    Collection collection;
    auto &src=collection.*Access(CurrentTable{});
    auto &dst=collection.*Access(PreviousTable{});
    unsigned cases=0;
    for(int groups=0;groups<=16;++groups)
    for(int pattern=0;pattern<24;++pattern)
    {
        collection.m_nPaddedActiveParticles=groups;
        for(int a=0;a<MAX_PARTICLE_ATTRIBUTES;++a)
        {
            for(unsigned n=0;n<capacity;++n)
            {
                // Includes integer IDs, signed zero, NaN payloads and infinities.
                const unsigned bits[]={0x80000000u,0x7f800000u,0x7f800001u,0xffc01234u,1u,0xffffffffu};
                current[a][n]=n<6?bits[n]:0x1234567u*(n+1)+a;
                previous[a][n]=0xdeadbeefu;
            }
            const unsigned stride=((a+pattern)%3)==0?0:((a+pattern)%3)==1?4:12;
            dst.m_nFloatStrides[a]=stride;
            // History uses the destination stride, not the current table stride.
            src.m_nFloatStrides[a]=stride==12?4:12;
            src.m_pAttributes[a]=stride?reinterpret_cast<float*>(current[a].data()+4):nullptr;
            dst.m_pAttributes[a]=stride?reinterpret_cast<float*>(previous[a].data()+4):nullptr;
        }
        original=current;
        (collection.*Access(CopyHistory{}))();
        for(int a=0;a<MAX_PARTICLE_ATTRIBUTES;++a)
        for(unsigned n=0;n<capacity;++n)
        {
            const unsigned count=groups*dst.m_nFloatStrides[a];
            CHECK(previous[a][n]==(n>=4 && n<4+count ? current[a][n] : 0xdeadbeefu));
        }
        CHECK(current==original);
        ++cases;
    }
    printf("%u history-copy cases: 24 mixed attributes, exact bits, source preservation and guards passed\n",cases);
    return 0;
}
