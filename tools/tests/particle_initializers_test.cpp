#include "particles/particles.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#include "tier0/memalloc.h"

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
struct Link { using Type=void (CParticleCollection::*)(); friend Type Access(Link); };
template struct MemberAccess<Link, &CParticleCollection::LinkIntoDefList>;
class Collection : public CParticleCollection { public: Collection() = default; };
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"storage line %d: %s\n",__LINE__,#x); return 1; } } while(0)
struct Operators { using Type=CUtlVector<CParticleOperatorInstance *> CParticleSystemDefinition::*; friend Type Access(Operators); };
template struct MemberAccess<Operators, &CParticleSystemDefinition::m_Initializers>;
struct Contexts { using Type=CUtlVector<size_t> CParticleSystemDefinition::*; friend Type Access(Contexts); };
template struct MemberAccess<Contexts, &CParticleSystemDefinition::m_nInitializersCtxOffsets>;
struct Call { int id,first,count; unsigned mask; void *context; };
struct Log { Call calls[128]{}; int count=0; };
class Probe : public CParticleOperatorInstance
{
public:
    Probe(Log &l,int id,unsigned bits,bool multiple,bool requiresParent):log(l),id(id),bits(bits),multiple(multiple),requiresParent(requiresParent) {}
    uint32 GetWrittenAttributes() const override { return bits; }
    uint32 GetReadAttributes() const override { return 0; }
    bool InitMultipleOverride() override { return multiple; }
    bool ShouldRun(bool parent) const override { return !requiresParent || parent; }
    void InitNewParticlesScalar(CParticleCollection *p,int first,int count,int mask,void *context) const override
    {
        if(log.count>=128) std::abort();
        log.calls[log.count++]={id,first,count,static_cast<unsigned>(mask),context};
        // Override operators deliberately replace values even when their mask is already claimed.
        for(int a=0;a<24;++a) if(bits&(1u<<a)) for(int n=first;n<first+count;++n)
            *p->GetFloatAttributePtrForWrite(a,n)=static_cast<float>(id);
    }
private:
    Log &log; int id; unsigned bits; bool multiple,requiresParent;
};
struct Emitters { using Type=CUtlVector<CParticleOperatorInstance *> CParticleSystemDefinition::*; friend Type Access(Emitters); };
template struct MemberAccess<Emitters, &CParticleSystemDefinition::m_Emitters>;
struct EmitterContexts { using Type=CUtlVector<size_t> CParticleSystemDefinition::*; friend Type Access(EmitterContexts); };
template struct MemberAccess<EmitterContexts, &CParticleSystemDefinition::m_nEmittersCtxOffsets>;
struct EmitAndInit { using Type=void (*)(CParticleCollection *,bool); friend Type Access(EmitAndInit); };
template struct MemberAccess<EmitAndInit, &CParticleCollection::EmitAndInit>;
class Emitter : public CParticleOperatorInstance
{
public:
    mutable int calls=0;
    mutable float strength=0;
    mutable void *context=nullptr;
    Emitter(int count,int attribute,float value,bool allowed,bool fade)
        : count(count),attribute(attribute),value(value),allowed(allowed)
    {
        m_bStrengthFastPath=!fade;m_nOpEndCapState=-1;
        m_flOpStartFadeInTime=2;m_flOpEndFadeInTime=4;
        m_flOpStartFadeOutTime=6;m_flOpEndFadeOutTime=8;
        m_flOpFadeOscillatePeriod=0;
        m_nOpTimeOffsetSeed=m_nOpTimeScaleSeed=m_nOpStrengthScaleSeed=0;
    }
    uint32 GetWrittenAttributes() const override { return 1u<<attribute; }
    uint32 GetReadAttributes() const override { return 0; }
    bool ShouldRun(bool) const override { return allowed; }
    uint32 Emit(CParticleCollection *p,float s,void *ctx) const override
    {
        ++calls;strength=s;context=ctx;
        const int first=p->m_nActiveParticles;
        p->SetNActiveParticles(first+count);
        for(int n=first;n<first+count;++n) *p->GetFloatAttributePtrForWrite(attribute,n)=value;
        return 1u<<attribute;
    }
private:
    int count,attribute;float value;bool allowed;
};
int TestEmission()
{
    constexpr unsigned radius=1u<<3,alpha=1u<<7,creation=1u<<8;
    for(int existing=0;existing<4;++existing) for(int emitted : {0,1,3})
    {
        CParticleSystemDefinition definition;
        definition.*Access(Max{})=32;
        definition.*Access(Initialized{})=radius|alpha|creation;
        definition.*Access(Updated{})=radius|alpha|creation;
        definition.*Access(Read{})=radius|alpha|creation;
        Log log;
        auto &ops=definition.*Access(Operators{});
        ops.AddToTail(new Probe(log,10,radius,false,false));
        ops.AddToTail(new Probe(log,40,alpha,false,false));
        auto &contexts=definition.*Access(Contexts{});contexts.AddToTail(0);contexts.AddToTail(16);
        auto &emitters=definition.*Access(Emitters{});
        auto *first=new Emitter(emitted,3,201,true,true);
        auto *disabled=new Emitter(4,3,202,false,false);
        auto *empty=new Emitter(0,3,203,true,false);
        auto *last=new Emitter(5,7,204,true,false);
        emitters.AddToTail(first);emitters.AddToTail(disabled);emitters.AddToTail(empty);emitters.AddToTail(last);
        auto &offsets=definition.*Access(EmitterContexts{});
        for(int n=0;n<4;++n)offsets.AddToTail(32+n*16);
        Collection collection;
        (collection.*Access(Init{}))(&definition);
        collection.m_pDef.Set(&definition);(collection.*Access(Link{}))();
        collection.m_pOperatorContextData=static_cast<uint8*>(MemAlloc_AllocAligned(96,16));
        collection.m_flCurTime=3;collection.SetNActiveParticles(existing);
        auto &current=collection.*Access(Current{});auto &initial=collection.*Access(Initial{});
        for(int attribute : {3,7,8}) for(int n=0;n<existing;++n)
        { current.Address(attribute)[n]=77;initial.Address(attribute)[n]=99; }
        // The collection has not opted into emission during its parent's kill-list pass.
        Access(EmitAndInit{})(&collection,true);
        CHECK(first->calls==0 && last->calls==0 && collection.m_nActiveParticles==existing);
        Access(EmitAndInit{})(&collection,false);
        CHECK(first->calls==1 && disabled->calls==0 && empty->calls==1 && last->calls==1);
        CHECK(first->strength==0.5f && last->strength==1);
        CHECK(first->context==collection.m_pOperatorContextData+32 && empty->context==collection.m_pOperatorContextData+64 && last->context==collection.m_pOperatorContextData+80);
        CHECK(collection.m_nActiveParticles==existing+emitted+5);
        CHECK(collection.m_nPaddedActiveParticles==(existing+emitted+8)/4);
        CHECK(log.count==(emitted?2:1));
        int call=0;
        if(emitted) { CHECK(log.calls[call].id==40 && log.calls[call].first==existing && log.calls[call].count==emitted);++call; }
        CHECK(log.calls[call].id==10 && log.calls[call].first==existing+emitted && log.calls[call].count==5);
        for(int n=0;n<collection.m_nAllocatedParticles;++n) for(int attribute : {3,7,8})
        {
            float value=0;
            if(n<existing) value=77;
            else if(n<existing+emitted) value=attribute==3?201:attribute==7?40:3;
            else if(n<existing+emitted+5) value=attribute==3?10:attribute==7?204:3;
            CHECK(current.Address(attribute)[n]==value);
            CHECK(initial.Address(attribute)[n]==(n<existing?99:value));
        }
    }
    puts("12 integrated emitter/initializer fixtures passed");
    return 0;
}
struct Flags { using Type=int CParticleCollection::*; friend Type Access(Flags); };
template struct MemberAccess<Flags, &CParticleCollection::m_nParticleFlags>;
struct ChildInfo { using Type=CUtlVector<ParticleChildrenInfo_t> CParticleSystemDefinition::*; friend Type Access(ChildInfo); };
template struct MemberAccess<ChildInfo, &CParticleSystemDefinition::m_Children>;
class CompletionEmitter : public CParticleOperatorInstance
{
public:
    bool more=false;
    mutable int calls=0;
    mutable void *context=nullptr;
    mutable const CParticleCollection *collection=nullptr;
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    bool MayCreateMoreParticles(const CParticleCollection *p,void *ctx) const override
    { ++calls;context=ctx;collection=p;return more; }
};
int TestCompletion()
{
    Collection unbound;
    CHECK(unbound.IsFinished()); // Missing definition takes precedence over the first-frame flag.
    unsigned cases=0;
    for(int state=0;state<32;++state)
    {
        CParticleSystemDefinition definition;
        auto *a=new CompletionEmitter;auto *b=new CompletionEmitter;
        (definition.*Access(Emitters{})).AddToTail(a);
        (definition.*Access(Emitters{})).AddToTail(b);
        (definition.*Access(EmitterContexts{})).AddToTail(16);
        (definition.*Access(EmitterContexts{})).AddToTail(48);
        Collection c;c.m_pDef.Set(&definition);(c.*Access(Link{}))();
        c.m_pOperatorContextData=static_cast<uint8*>(MemAlloc_AllocAligned(64,16));
        c.*Access(Flags{})=(state&1)?PCFLAGS_FIRST_FRAME:0;
        c.m_nActiveParticles=(state&2)?1:0;c.m_bDormant=(state&4)!=0;
        a->more=(state&8)!=0;b->more=(state&16)!=0;
        CHECK(c.IsFinished()==(state==0));
        const bool gate=(state&7)!=0;
        CHECK(a->calls==(gate?0:1));
        CHECK(b->calls==((gate||a->more)?0:1));
        if(a->calls) CHECK(a->context==c.m_pOperatorContextData+16 && a->collection==&c);
        if(b->calls) CHECK(b->context==c.m_pOperatorContextData+48 && b->collection==&c);
        ++cases;
    }
    // Child completion, end-cap exclusion and recursive emitter queries.
    for(int state=0;state<16;++state)
    {
        CParticleSystemDefinition definition,childDefinition;
        ParticleChildrenInfo_t info{};info.m_bEndCap=(state&1)!=0;
        (definition.*Access(ChildInfo{})).AddToTail(info);
        auto *emitter=new CompletionEmitter;emitter->more=(state&4)!=0;
        (childDefinition.*Access(Emitters{})).AddToTail(emitter);
        (childDefinition.*Access(EmitterContexts{})).AddToTail(0);
        Collection c;c.m_pDef.Set(&definition);(c.*Access(Link{}))();
        c.*Access(Flags{})=0;c.m_bInEndCap=(state&2)!=0;
        auto *child=new Collection;child->m_pDef.Set(&childDefinition);(child->*Access(Link{}))();
        child->*Access(Flags{})=(state&8)?PCFLAGS_FIRST_FRAME:0;
        child->m_pOperatorContextData=static_cast<uint8*>(MemAlloc_AllocAligned(16,16));
        c.m_Children.AddToTail(child);
        const bool childUnfinished=(state&12)!=0;
        CHECK(c.IsFinished()==!(childUnfinished && (!info.m_bEndCap||c.m_bInEndCap)));
        CHECK(emitter->calls==((state&8)?0:(info.m_bEndCap?2:1)));
        ++cases;
    }
    printf("%u completion fixtures passed: lifecycle gates, emitter contexts, short circuit and end-cap children\n",cases);
    return 0;
}
struct Renderers { using Type=CUtlVector<CParticleOperatorInstance *> CParticleSystemDefinition::*; friend Type Access(Renderers); };
template struct MemberAccess<Renderers, &CParticleSystemDefinition::m_Renderers>;
struct Batchable { using Type=bool (CParticleCollection::*)(); friend Type Access(Batchable); };
template struct MemberAccess<Batchable, &CParticleCollection::ComputeIsBatchable>;
struct Ordered { using Type=bool (CParticleCollection::*)(); friend Type Access(Ordered); };
template struct MemberAccess<Ordered, &CParticleCollection::ComputeIsOrderImportant>;
class RendererProperties : public CParticleOperatorInstance
{
public:
    bool batchable=true,ordered=false;
    mutable int batchCalls=0,orderCalls=0;
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    bool IsBatchable() const override { ++batchCalls;return batchable; }
    bool IsOrderImportant() const override { ++orderCalls;return ordered; }
};
int TestRenderProperties()
{
    Collection unbound;
    CHECK((unbound.*Access(Batchable{}))());
    CHECK(!(unbound.*Access(Ordered{}))());
    unsigned cases=0;
    for(int count=0;count<=3;++count) for(int batches=0;batches<(1<<count);++batches)
    for(int orders=0;orders<(1<<count);++orders) for(int children=0;children<=1;++children)
    {
        CParticleSystemDefinition definition;
        Collection c;c.m_pDef.Set(&definition);(c.*Access(Link{}))();
        RendererProperties *renderers[3]{};
        for(int n=0;n<count;++n)
        {
            renderers[n]=new RendererProperties;
            renderers[n]->batchable=(batches&(1<<n))!=0;
            renderers[n]->ordered=(orders&(1<<n))!=0;
            (definition.*Access(Renderers{})).AddToTail(renderers[n]);
        }
        // Fresh children cache both properties as false, independently of the parent renderers.
        if(children) c.m_Children.AddToTail(new Collection);
        CHECK((c.*Access(Batchable{}))()==(batches==((1<<count)-1)&&!children));
        CHECK((c.*Access(Ordered{}))()==(orders!=0));
        bool batchStopped=false,orderStopped=false;
        for(int n=0;n<count;++n)
        {
            CHECK(renderers[n]->batchCalls==(batchStopped?0:1));
            CHECK(renderers[n]->orderCalls==(orderStopped?0:1));
            batchStopped|=!renderers[n]->batchable;orderStopped|=renderers[n]->ordered;
        }
        ++cases;
    }
    printf("%u renderer-property cases passed: conjunction, disjunction, short circuit and default child caches\n",cases);
    return 0;
}
struct HasParticlesUsing { using Type=bool (CParticleCollection::*)(bool CParticleCollection::*) const; friend Type Access(HasParticlesUsing); };
template struct MemberAccess<HasParticlesUsing, &CParticleCollection::SystemContainsParticlesWithBoolSet>;
struct UsesPowerOfTwo { using Type=bool CParticleCollection::*; friend Type Access(UsesPowerOfTwo); };
template struct MemberAccess<UsesPowerOfTwo, &CParticleCollection::m_bUsesPowerOfTwoFrameBufferTexture>;
struct UsesFull { using Type=bool CParticleCollection::*; friend Type Access(UsesFull); };
template struct MemberAccess<UsesFull, &CParticleCollection::m_bUsesFullFrameBufferTexture>;
int TestTextureUsage()
{
    unsigned cases=0;
    // Four collections, including a grandchild, distinguish local, sibling and recursive matches.
    for(int active=0;active<16;++active) for(int power=0;power<16;++power)
    for(int full=0;full<16;++full)
    {
        Collection root;
        Collection *nodes[4]={&root,new Collection,new Collection,new Collection};
        root.m_Children.AddToTail(nodes[1]);root.m_Children.AddToTail(nodes[2]);
        nodes[1]->m_Children.AddToTail(nodes[3]);
        for(int n=0;n<4;++n)
        {
            nodes[n]->m_nActiveParticles=(active&(1<<n))?3:0;
            nodes[n]->*Access(UsesPowerOfTwo{})=(power&(1<<n))!=0;
            nodes[n]->*Access(UsesFull{})=(full&(1<<n))!=0;
        }
        CHECK((root.*Access(HasParticlesUsing{}))(Access(UsesPowerOfTwo{}))==((active&power)!=0));
        CHECK((root.*Access(HasParticlesUsing{}))(Access(UsesFull{}))==((active&full)!=0));
        // Until full initialization computes aggregate flags, public queries remain gated off.
        CHECK(!root.UsesPowerOfTwoFrameBufferTexture(false));
        CHECK(!root.UsesPowerOfTwoFrameBufferTexture(true));
        CHECK(!root.UsesFullFrameBufferTexture(false));
        CHECK(!root.UsesFullFrameBufferTexture(true));
        CHECK(!root.IsTranslucent() && !root.IsTwoPass());
        ++cases;
    }
    printf("%u framebuffer-use hierarchies passed: active particles, independent fields, grandchildren and aggregate gates\n",cases);
    return 0;
}
int main()
{
    CHECK(TestTextureUsage()==0);
    CHECK(TestRenderProperties()==0);
    CHECK(TestCompletion()==0);
    CHECK(TestEmission()==0);
    constexpr unsigned radius=1u<<3,alpha=1u<<7,creation=1u<<8;
    unsigned fixtures=0;
    for(bool parent : {false,true}) for(bool preinitialized : {false,true}) for(int count : {0,1,17})
    {
        CParticleSystemDefinition definition;
        definition.*Access(Max{})=32;
        definition.*Access(Initialized{})=radius|alpha|creation;
        definition.*Access(Updated{})=radius|alpha|creation;
        definition.*Access(Read{})=radius|alpha|creation;
        Log log;
        // List order deliberately interleaves normal and override initializers.
        auto &ops=definition.*Access(Operators{});
        ops.AddToTail(new Probe(log,10,radius,false,false));
        ops.AddToTail(new Probe(log,20,radius,true,false));
        ops.AddToTail(new Probe(log,30,radius,false,false));
        ops.AddToTail(new Probe(log,40,alpha,false,true));
        auto &contexts=definition.*Access(Contexts{});
        for(int i=0;i<4;++i) contexts.AddToTail(i*16);
        Collection collection;
        (collection.*Access(Init{}))(&definition);
        collection.m_pDef.Set(&definition);
        (collection.*Access(Link{}))();
        collection.m_pOperatorContextData=static_cast<uint8*>(MemAlloc_AllocAligned(64,16));
        auto &current=collection.*Access(Current{});
        auto &initial=collection.*Access(Initial{});
        auto *constants=collection.*Access(Constants{});
        for(int n=0;n<24*12;++n) constants[n]=7.0f;
        collection.m_flCurTime=42.0f;
        collection.InitializeNewParticles(1,count,preinitialized?radius:0,parent);
        int expectedIDs[3],expectedOperators[3]; unsigned masks[3]; int expectedCount=0;
        unsigned remaining=radius|alpha|creation;
        if(preinitialized) remaining&=~radius;
        if(!preinitialized) { expectedIDs[expectedCount]=10;expectedOperators[expectedCount]=0;masks[expectedCount++]=remaining;remaining&=~radius; }
        if(parent) { expectedIDs[expectedCount]=40;expectedOperators[expectedCount]=3;masks[expectedCount++]=remaining;remaining&=~alpha; }
        expectedIDs[expectedCount]=20;expectedOperators[expectedCount]=1;masks[expectedCount++]=remaining;
        int call=0;
        if(count) for(int op=0;op<expectedCount;++op)
        {
            const int segments=count==17?3:1;
            for(int segment=0;segment<segments;++segment)
            {
                CHECK(call<log.count);
                const auto &c=log.calls[call++];
                CHECK(c.id==expectedIDs[op] && c.mask==masks[op]);
                CHECK(c.context==collection.m_pOperatorContextData+expectedOperators[op]*16);
                CHECK(c.first==(segments==1?1:segment==0?1:segment==1?4:16));
                CHECK(c.count==(segments==1?count:segment==0?3:segment==1?12:2));
            }
        }
        CHECK(call==log.count);
        for(int particle=0;particle<collection.m_nAllocatedParticles;++particle)
        for(int attribute : {3,7,8})
        {
            const bool created=particle>=1&&particle<1+count;
            const float value=created?(attribute==3?20.0f:attribute==7?(parent?40.0f:7.0f):42.0f):0.0f;
            CHECK(current.Address(attribute)[particle]==value);
            CHECK(initial.Address(attribute)[particle]==value);
        }
        ++fixtures;
    }
    printf("%u initializer scheduling fixtures passed: ordering, overrides, masks, contexts, parent filter, defaults and initial copies\n",fixtures);
    return 0;
}
