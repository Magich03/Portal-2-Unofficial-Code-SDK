#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "bitmap/psheet.h"
#include "particles/particles.h"
#include "materialsystem/imaterialvar.h"
#include "sheet_material_test_interfaces.h"

// Presence tokens only: neither material helper invokes IMaterialSystem methods.
static int servicePresence;
IMaterialSystem *materials=reinterpret_cast<IMaterialSystem*>(&servicePresence);
IMaterialSystem *g_pMaterialSystem=nullptr;
template<class Tag, typename Tag::Type Member> struct MemberAccess
{ friend typename Tag::Type Access(Tag) { return Member; } };
struct Link { using Type=void (CParticleCollection::*)(); friend Type Access(Link); };
template struct MemberAccess<Link,&CParticleCollection::LinkIntoDefList>;
struct Opaque { using Type=bool (CParticleCollection::*)(); friend Type Access(Opaque); };
template struct MemberAccess<Opaque,&CParticleCollection::ContainsOpaqueCollections>;
struct Label { using Type=void (CParticleCollection::*)(); friend Type Access(Label); };
template struct MemberAccess<Label,&CParticleCollection::LabelTextureUsage>;
struct Material { using Type=CMaterialReference CParticleSystemDefinition::*; friend Type Access(Material); };
template struct MemberAccess<Material,&CParticleSystemDefinition::m_Material>;
struct Power { using Type=bool CParticleCollection::*; friend Type Access(Power); };
template struct MemberAccess<Power,&CParticleCollection::m_bUsesPowerOfTwoFrameBufferTexture>;
struct Full { using Type=bool CParticleCollection::*; friend Type Access(Full); };
template struct MemberAccess<Full,&CParticleCollection::m_bUsesFullFrameBufferTexture>;
class Collection:public CParticleCollection { public: Collection()=default; };
class MaterialProbe:public TestIMaterial
{
public:
    bool translucent=false,power=false,full=false;
    int opacityCalls=0,powerCalls=0,fullCalls=0;
    bool IsTranslucent() override { ++opacityCalls;return translucent; }
    bool NeedsPowerOfTwoFrameBufferTexture(bool frame) override
    { if(frame) std::abort();++powerCalls;return power; }
    bool NeedsFullFrameBufferTexture(bool frame) override
    { if(frame) std::abort();++fullCalls;return full; }
};
// Test-only x86 native ABI fixture. The private precache bit has no public setter.
// Offset/mask match both development PDB layouts and native material checks.
static void SetPrecachedFixture(CParticleSystemDefinition &definition,bool value)
{
    static_assert(sizeof(void*)==4 && sizeof(CParticleSystemDefinition)==608);
    auto *bytes=reinterpret_cast<unsigned char*>(&definition);
    bytes[0x25a]=static_cast<unsigned char>((bytes[0x25a]&~1u)|(value?1u:0u));
}
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"material line %d: %s\n",__LINE__,#x); return 1; } } while(0)
struct Translucent { using Type=bool (CParticleCollection::*)(); friend Type Access(Translucent); };
template struct MemberAccess<Translucent,&CParticleCollection::ComputeIsTranslucent>;
struct TwoPass { using Type=bool (CParticleCollection::*)(); friend Type Access(TwoPass); };
template struct MemberAccess<TwoPass,&CParticleCollection::ComputeIsTwoPass>;
struct AnyPower { using Type=bool (CParticleCollection::*)(); friend Type Access(AnyPower); };
template struct MemberAccess<AnyPower,&CParticleCollection::ComputeUsesPowerOfTwoFrameBufferTexture>;
struct AnyFull { using Type=bool (CParticleCollection::*)(); friend Type Access(AnyFull); };
template struct MemberAccess<AnyFull,&CParticleCollection::ComputeUsesFullFrameBufferTexture>;
struct Batch { using Type=bool (CParticleCollection::*)(); friend Type Access(Batch); };
template struct MemberAccess<Batch,&CParticleCollection::ComputeIsBatchable>;
struct Ordered { using Type=bool (CParticleCollection::*)(); friend Type Access(Ordered); };
template struct MemberAccess<Ordered,&CParticleCollection::ComputeIsOrderImportant>;
// Test-only cached-state fixture: compiled and both development layouts are
// recorded in particle-render-flags-fixture-layout.json. No production offsets.
static void SetRenderingFixture(CParticleCollection &c,unsigned flags)
{
    static_assert(sizeof(void*)==4 && sizeof(CParticleCollection)==912);
    auto *bytes=reinterpret_cast<unsigned char*>(&c);
    bytes[828]=static_cast<unsigned char>((bytes[828]&7)|((flags&31)<<3));
    bytes[829]=static_cast<unsigned char>((bytes[829]&~1u)|((flags>>5)&1));
}
int TestAggregates()
{
    unsigned cases=0;
    for(unsigned state=0;state<128;++state) for(unsigned flags=0;flags<64;++flags)
    {
        MaterialProbe material,childMaterial;
        {
            CParticleSystemDefinition definition,childDefinition;
            Collection root;auto *child=new Collection;root.m_Children.AddToTail(child);
            const bool bound=(state&1)!=0,present=(state&2)!=0,precache=(state&4)!=0;
            material.translucent=(state&8)!=0;material.power=(state&16)!=0;material.full=(state&32)!=0;
            g_pMaterialSystem=(state&64)?materials:nullptr;
            if(present) (definition.*Access(Material{})).Init(&material);
            SetPrecachedFixture(definition,precache);
            if(bound) { root.m_pDef.Set(&definition);(root.*Access(Link{}))(); }
            (childDefinition.*Access(Material{})).Init(&childMaterial);
            SetPrecachedFixture(childDefinition,true);
            child->m_pDef.Set(&childDefinition);(child->*Access(Link{}))();
            childMaterial.translucent=(flags&2)!=0;
            SetRenderingFixture(*child,flags);
            const bool trans=bound&&((present&&precache&&material.translucent)||(flags&1));
            const bool opaque=bound&&((present&&precache&&!material.translucent)||!childMaterial.translucent);
            const bool power=bound&&((g_pMaterialSystem&&present&&material.power)||(flags&4));
            const bool full=bound&&((g_pMaterialSystem&&present&&material.full)||(flags&8));
            CHECK((root.*Access(Translucent{}))()==trans);
            CHECK((root.*Access(TwoPass{}))()==(trans&&opaque));
            CHECK((root.*Access(AnyPower{}))()==power);
            CHECK((root.*Access(AnyFull{}))()==full);
            CHECK((root.*Access(Batch{}))()==((flags&16)!=0));
            CHECK((root.*Access(Ordered{}))()==((flags&32)!=0));
            SetRenderingFixture(root,(trans?1:0)|((trans&&opaque)?2:0)|(power?4:0)|(full?8:0));
            CHECK(root.IsTranslucent()==trans && root.IsTwoPass()==(trans&&opaque));
            CHECK(root.UsesPowerOfTwoFrameBufferTexture(false)==power);
            CHECK(root.UsesFullFrameBufferTexture(false)==full);
            // Cached aggregate and current-frame local flags are independent inputs.
            root.*Access(Power{})=material.power;root.*Access(Full{})=material.full;
            child->*Access(Power{})=(flags&4)!=0;child->*Access(Full{})=(flags&8)!=0;
            for(int active=0;active<4;++active)
            {
                root.m_nActiveParticles=(active&1)?1:0;child->m_nActiveParticles=(active&2)?1:0;
                CHECK(root.UsesPowerOfTwoFrameBufferTexture(true)==(power&&(((active&1)&&material.power)||((active&2)&&(flags&4)))));
                CHECK(root.UsesFullFrameBufferTexture(true)==(full&&(((active&1)&&material.full)||((active&2)&&(flags&8)))));
            }
        }
        CHECK(material.refs==0 && childMaterial.refs==0);
        ++cases;
    }
    printf("%u aggregate rendering fixtures passed, each with four current-frame particle states\n",cases);
    return 0;
}
int main()
{
    CHECK(TestAggregates()==0);
    unsigned cases=0;
    for(int precached=0;precached<8;++precached)
    for(int present=0;present<8;++present)
    for(int translucent=0;translucent<8;++translucent)
    {
        MaterialProbe material[3];
        {
            CParticleSystemDefinition definitions[3];
            Collection root;Collection *nodes[3]={&root,new Collection,new Collection};
            root.m_Children.AddToTail(nodes[1]);nodes[1]->m_Children.AddToTail(nodes[2]);
            for(int n=0;n<3;++n)
            {
                material[n].translucent=(translucent&(1<<n))!=0;
                if(present&(1<<n)) (definitions[n].*Access(Material{})).Init(&material[n]);
                SetPrecachedFixture(definitions[n],(precached&(1<<n))!=0);
                nodes[n]->m_pDef.Set(&definitions[n]);(nodes[n]->*Access(Link{}))();
            }
            CHECK((root.*Access(Opaque{}))()==((precached&present&~translucent)!=0));
            bool found=false;
            for(int n=0;n<3;++n)
            {
                const bool queried=!found&&(precached&(1<<n))&&(present&(1<<n));
                CHECK(material[n].opacityCalls==(queried?1:0));
                found|=queried&&!material[n].translucent;
            }
            // A missing root definition gates off the entire opacity traversal.
            Collection unbound;auto *child=new Collection;
            child->m_pDef.Set(&definitions[0]);(child->*Access(Link{}))();
            unbound.m_Children.AddToTail(child);
            CHECK(!(unbound.*Access(Opaque{}))());
        }
        for(auto &m:material) CHECK(m.refs==0);
        ++cases;
    }
    for(int state=0;state<256;++state)
    {
        MaterialProbe material[3];
        {
            CParticleSystemDefinition definitions[3];
            Collection root;Collection *nodes[3]={&root,new Collection,new Collection};
            root.m_Children.AddToTail(nodes[1]);nodes[1]->m_Children.AddToTail(nodes[2]);
            g_pMaterialSystem=(state&1)?materials:nullptr;
            for(int n=0;n<3;++n)
            {
                material[n].power=(state&(2<<n))!=0;material[n].full=(state&(16<<n))!=0;
                if(!(state&128)||n!=1) (definitions[n].*Access(Material{})).Init(&material[n]);
                if(n!=0 || !(state&128))
                { nodes[n]->m_pDef.Set(&definitions[n]);(nodes[n]->*Access(Link{}))(); }
                // Unbound nodes must retain previous local labels while still visiting children.
                nodes[n]->*Access(Power{})=true;nodes[n]->*Access(Full{})=true;
            }
            (root.*Access(Label{}))();
            for(int n=0;n<3;++n)
            {
                const bool bound=n!=0||!(state&128);
                const bool queried=bound&&g_pMaterialSystem&&(!(state&128)||n!=1);
                CHECK((nodes[n]->*Access(Power{}))==(!bound||(queried&&material[n].power)));
                CHECK((nodes[n]->*Access(Full{}))==(!bound||(queried&&material[n].full)));
                CHECK(material[n].powerCalls==(queried?1:0)&&material[n].fullCalls==(queried?1:0));
            }
        }
        for(auto &m:material) CHECK(m.refs==0);
        ++cases;
    }
    g_pMaterialSystem=nullptr;
    printf("%u material fixtures passed: precache gates, opacity traversal, texture queries and references\n",cases);
    return 0;
}
