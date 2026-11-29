#include "particles/particles.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>

// Headless host: these definitions never acquire a material.
IMaterialSystem *materials = nullptr;

template<class Tag, typename Tag::Type Member> struct MemberAccess
{ friend typename Tag::Type Access(Tag) { return Member; } };
struct Init { using Type=void (CParticleCollection::*)(CParticleSystemDefinition *); friend Type Access(Init); };
template struct MemberAccess<Init, &CParticleCollection::InitStorage>;
struct Current { using Type=CParticleAttributeAddressTable CParticleCollection::*; friend Type Access(Current); };
template struct MemberAccess<Current, &CParticleCollection::m_ParticleAttributes>;
struct Initial { using Type=CParticleAttributeAddressTable CParticleCollection::*; friend Type Access(Initial); };
template struct MemberAccess<Initial, &CParticleCollection::m_ParticleInitialAttributes>;
struct Constants { using Type=float * CParticleCollection::*; friend Type Access(Constants); };
template struct MemberAccess<Constants, &CParticleCollection::m_pConstantAttributes>;
struct Bytes { using Type=int CParticleCollection::*; friend Type Access(Bytes); };
template struct MemberAccess<Bytes, &CParticleCollection::m_nAttributeMemorySize>;
struct Buffer { using Type=unsigned char * CParticleCollection::*; friend Type Access(Buffer); };
template struct MemberAccess<Buffer, &CParticleCollection::m_pParticleMemory>;
struct InitialBuffer { using Type=unsigned char * CParticleCollection::*; friend Type Access(InitialBuffer); };
template struct MemberAccess<InitialBuffer, &CParticleCollection::m_pParticleInitialMemory>;
struct Next { using Type=CParticleCollection * CParticleCollection::*; friend Type Access(Next); };
template struct MemberAccess<Next, &CParticleCollection::m_pNextDef>;
struct Prev { using Type=CParticleCollection * CParticleCollection::*; friend Type Access(Prev); };
template struct MemberAccess<Prev, &CParticleCollection::m_pPrevDef>;
struct Max { using Type=int CParticleSystemDefinition::*; friend Type Access(Max); };
template struct MemberAccess<Max, &CParticleSystemDefinition::m_nMaxParticles>;
struct Initialized { using Type=int CParticleSystemDefinition::*; friend Type Access(Initialized); };
template struct MemberAccess<Initialized, &CParticleSystemDefinition::m_nPerParticleInitializedAttributeMask>;
struct Updated { using Type=int CParticleSystemDefinition::*; friend Type Access(Updated); };
template struct MemberAccess<Updated, &CParticleSystemDefinition::m_nPerParticleUpdatedAttributeMask>;
struct Read { using Type=int CParticleSystemDefinition::*; friend Type Access(Read); };
template struct MemberAccess<Read, &CParticleSystemDefinition::m_nInitialAttributeReadMask>;
struct Count { using Type=int CParticleSystemDefinition::*; friend Type Access(Count); };
template struct MemberAccess<Count, &CParticleSystemDefinition::m_nFallbackCurrentCount>;
struct First { using Type=CParticleCollection * CParticleSystemDefinition::*; friend Type Access(First); };
template struct MemberAccess<First, &CParticleSystemDefinition::m_pFirstCollection>;
struct CopyInitial { using Type=void (CParticleCollection::*)(int,int); friend Type Access(CopyInitial); };
template struct MemberAccess<CopyInitial, &CParticleCollection::CopyInitialAttributeValues>;
struct InitAttributes { using Type=void (CParticleCollection::*)(int,int,int); friend Type Access(InitAttributes); };
template struct MemberAccess<InitAttributes, &CParticleCollection::InitParticleAttributes>;
struct Seed { using Type=int CParticleCollection::*; friend Type Access(Seed); };
template struct MemberAccess<Seed, &CParticleCollection::m_nRandomSeed>;
struct UniqueID { using Type=int CParticleCollection::*; friend Type Access(UniqueID); };
template struct MemberAccess<UniqueID, &CParticleCollection::m_nUniqueParticleId>;
struct Link { using Type=void (CParticleCollection::*)(); friend Type Access(Link); };
template struct MemberAccess<Link, &CParticleCollection::LinkIntoDefList>;
struct References { using Type=CUtlReferenceList<CParticleSystemDefinition> CParticleSystemDefinition::*; friend Type Access(References); };
template struct MemberAccess<References, &CParticleSystemDefinition::m_References>;
class Collection : public CParticleCollection { public: Collection() = default; };
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"storage line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main()
{
    const int limits[]={0,1,3,4,5,4999,5000,6000};
    unsigned cases=0, copyCases=0;
    for(int limit:limits) for(int pattern=0;pattern<16;++pattern)
    {
        CParticleSystemDefinition definition;
        definition.*Access(Max{})=limit;
        unsigned initialized=0,updated=0,read=0;
        for(int a=0;a<24;++a)
        {
            const unsigned state=pattern<8?pattern:(a+pattern)%8;
            if(state&1) initialized|=1u<<a;
            if(state&2) updated|=1u<<a;
            if(state&4) read|=1u<<a;
        }
        definition.*Access(Initialized{})=initialized;
        definition.*Access(Updated{})=updated;
        definition.*Access(Read{})=read;
        Collection collection;
        (collection.*Access(Init{}))(&definition);
        const unsigned max=limit>5000?5000:limit;
        const unsigned allocated=((max+3)/4+1)*4;
        CHECK(collection.m_nMaxAllowedParticles==max && collection.m_nAllocatedParticles==allocated);
        auto &current=collection.*Access(Current{});
        auto &initial=collection.*Access(Initial{});
        auto *constants=collection.*Access(Constants{});
        auto *buffer=collection.*Access(Buffer{});
        auto *initialBuffer=collection.*Access(InitialBuffer{});
        CHECK((reinterpret_cast<uintp>(buffer)&15)==0 && (reinterpret_cast<uintp>(constants)&15)==0);
        unsigned currentOffset=0,initialOffset=0;
        for(int a=0;a<24;++a)
        {
            const unsigned bit=1u<<a;
            // Native SIMD vector channels; other channels occupy one float per particle.
            const unsigned components=(a==0||a==2||a==6||a==15||a==17||a==21||a==22)?3:1;
            const bool dynamic=(initialized|updated)&bit;
            CHECK(current.Stride(a)==(dynamic?4*components:0));
            CHECK(current.Address(a)==(dynamic?reinterpret_cast<float*>(buffer)+currentOffset:constants+12*a));
            if(dynamic) currentOffset+=allocated*components;
            if(!(read&bit)) CHECK(initial.Address(a)==nullptr && initial.Stride(a)==0);
            else if((initialized&updated)&bit)
            {
                CHECK(initial.Address(a)==reinterpret_cast<float*>(initialBuffer)+initialOffset);
                CHECK(initial.Stride(a)==4*components);
                initialOffset+=allocated*components;
            }
            else if(initialized&bit) CHECK(initial.Address(a)==current.Address(a) && initial.Stride(a)==current.Stride(a));
            else CHECK(initial.Address(a)==constants+12*a && initial.Stride(a)==0);
        }
        CHECK((collection.*Access(Bytes{}))==currentOffset*4+48);
        for(unsigned n=0;n<currentOffset*4+48;++n) CHECK(buffer[n]==0);
        if(initialOffset)
        {
            CHECK(initialBuffer && (reinterpret_cast<uintp>(initialBuffer)&15)==0);
            for(unsigned n=0;n<initialOffset*4+48;++n) CHECK(initialBuffer[n]==0);
        }
        else CHECK(initialBuffer==nullptr);
        for(int first=0;first<4;++first) for(int count=0;count<=4;++count)
        {
            if(first+count>static_cast<int>(allocated)) continue;
            // Keep finite patterns for floating channels; IDs include NaN-shaped raw bits.
            for(int a=0;a<24;++a)
            {
                if(!current.Stride(a)) continue;
                const unsigned components=current.Stride(a)/4;
                for(unsigned particle=0;particle<allocated;++particle)
                for(unsigned component=0;component<components;++component)
                {
                    const unsigned index=(particle/4)*components*4+(particle%4)+component*4;
                    const unsigned bits=(a==11||a==14)?0x7f800001u+particle:0x3f000000u+particle*17+a*103+component;
                    memcpy(current.Address(a)+index,&bits,4);
                }
            }
            if(initialOffset) memset(initialBuffer,0xa5,initialOffset*4+48);
            (collection.*Access(CopyInitial{}))(first,count);
            for(int a=0;a<24;++a)
            {
                if(!((initialized&updated&read)&(1u<<a))) continue;
                const unsigned components=initial.Stride(a)/4;
                for(unsigned particle=0;particle<allocated;++particle)
                for(unsigned component=0;component<components;++component)
                {
                    const unsigned index=(particle/4)*components*4+(particle%4)+component*4;
                    unsigned actual,source;
                    memcpy(&actual,initial.Address(a)+index,4);
                    memcpy(&source,current.Address(a)+index,4);
                    const bool copied=particle>=static_cast<unsigned>(first)&&particle<static_cast<unsigned>(first+count);
                    CHECK(actual==(copied?source:0xa5a5a5a5u));
                }
            }
            if(initialOffset) for(unsigned n=initialOffset*4;n<initialOffset*4+48;++n) CHECK(initialBuffer[n]==0xa5);
            ++copyCases;
        }
        ++cases;
    }
    unsigned defaultCases=0;
    for(int seed : {-1,0,4095,4096,1234567})
    for(int first=0;first<4;++first)
    for(int count=0;count<=9;++count)
    for(unsigned mask : {0u,0xffffffu,0x555555u,0xaaaaaau,1u<<8,1u<<11})
    {
        CParticleSystemDefinition definition;
        definition.*Access(Max{})=16;
        definition.*Access(Initialized{})=0xffffff;
        definition.*Access(Updated{})=0xffffff;
        definition.*Access(Read{})=0xffffff;
        Collection collection;
        (collection.*Access(Init{}))(&definition);
        collection.m_flCurTime=123.25f;
        collection.*Access(Seed{})=seed;
        collection.*Access(UniqueID{})=4093;
        auto &current=collection.*Access(Current{});
        auto *constants=collection.*Access(Constants{});
        for(int a=0;a<24;++a) for(int component=0;component<3;++component)
            for(int lane=0;lane<4;++lane) constants[a*12+component*4+lane]=a*10.0f+component+0.5f;
        memset(collection.*Access(Buffer{}),0xa5,collection.*Access(Bytes{}));
        (collection.*Access(InitAttributes{}))(first,count,mask);
        for(int a=0;a<24;++a)
        {
            const unsigned components=current.Stride(a)/4;
            for(int particle=0;particle<collection.m_nAllocatedParticles;++particle)
            for(unsigned component=0;component<components;++component)
            {
                const unsigned index=(particle/4)*components*4+particle%4+component*4;
                unsigned expected=0xa5a5a5a5u,actual;
                if((mask&(1u<<a)) && particle>=first && particle<first+count)
                {
                    if(a==11) expected=(static_cast<unsigned>(seed)+4093+particle-first)&4095;
                    else { const float value=a==8?123.25f:a*10.0f+component+0.5f; memcpy(&expected,&value,4); }
                }
                memcpy(&actual,current.Address(a)+index,4);
                CHECK(actual==expected);
            }
        }
        CHECK((collection.*Access(UniqueID{}))==4093+((mask&(1u<<11))?count:0));
        ++defaultCases;
    }
    printf("%u default-attribute initialization cases passed\n",defaultCases);
    // Exercise all six removal orders of a three-element definition list.
    const int orders[][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
    for(auto &order:orders)
    {
        CParticleSystemDefinition definition;
        Collection *collections[3]{};
        bool live[3]={true,true,true};
        for(int n=0;n<3;++n)
        {
            collections[n]=new Collection;
            collections[n]->m_pDef.Set(&definition);
            (collections[n]->*Access(Link{}))();
            CHECK((definition.*Access(Count{}))==n+1);
            CHECK((definition.*Access(First{}))==collections[n]);
        }
        for(int removed=0;removed<3;++removed)
        {
            live[order[removed]]=false;
            delete collections[order[removed]];
            CHECK((definition.*Access(Count{}))==2-removed);
            auto *cursor=definition.*Access(First{});
            CParticleCollection *previous=nullptr;
            for(int n=2;n>=0;--n) if(live[n])
            {
                CHECK(cursor==collections[n]);
                CHECK((cursor->*Access(Prev{}))==previous);
                CHECK(cursor->m_pDef.GetObject()==&definition);
                previous=cursor;cursor=cursor->*Access(Next{});
            }
            CHECK(!cursor);
        }
        CHECK((definition.*Access(References{})).Head()==nullptr);
    }
    // Destroy a definition while its collections still live; reference invalidation is automatic.
    auto *definition=new CParticleSystemDefinition;
    auto *first=new Collection;auto *second=new Collection;
    first->m_pDef.Set(definition);(first->*Access(Link{}))();
    second->m_pDef.Set(definition);(second->*Access(Link{}))();
    delete definition;
    CHECK(!first->m_pDef && !second->m_pDef);
    CHECK(!(first->*Access(Next{})) && !(first->*Access(Prev{})));
    CHECK(!(second->*Access(Next{})) && !(second->*Access(Prev{})));
    delete first;delete second;
    puts("All six definition-list deletion orders and definition-first destruction passed");
    printf("%u storage fixtures, %u initial-copy ranges and populated definition destruction passed\n",cases,copyCases);
    return 0;
}
