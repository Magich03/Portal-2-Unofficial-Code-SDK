#include <cmath>
#include "particle_builtin_operators.h"
#include "particle_render_data.h"
#include "mathlib/vmatrix.h"
#include "particle_rope_data.h"
#include "blobulator/iblob_renderer.h"
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cfloat>
#include <climits>
#include <atomic>
#include <thread>
#include <vector>
#include "bitmap/psheet.h"
#include "trace.h"
#include "raytrace.h"
#include "particle_world_collision_fixture.h"
#include "dmxloader/dmxelement.h"
#include "tier1/KeyValues.h"
#include "particle_material_system_test_interface.h"
#include "particle_definition_schema_fixture.h"
#include "particles/particles.h"
#include "particle_dictionary.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/utlbuffer.h"
#include "sheet_material_test_interfaces.h"
#include "renderutils_draw_fixture.h"
extern void ShutdownStandardMaterials();

extern IMaterialSystem *materials;
extern IMaterialSystem *g_pMaterialSystem;
template<class Tag, typename Tag::Type Member> struct MemberAccess
{ friend typename Tag::Type Access(Tag) { return Member; } };
// Explicit tags keep the production native class declaration unchanged.
struct Init { using Type=void (CParticleCollection::*)(CParticleSystemDefinition*,float,int); friend Type Access(Init); };
template struct MemberAccess<Init,static_cast<Init::Type>(&CParticleCollection::Init)>;
struct SetupContext { using Type=void (CParticleSystemDefinition::*)(); friend Type Access(SetupContext); };
template struct MemberAccess<SetupContext,&CParticleSystemDefinition::SetupContextData>;
struct DefRead { using Type=uint64 CParticleSystemDefinition::*; friend Type Access(DefRead); };
template struct MemberAccess<DefRead,&CParticleSystemDefinition::m_nControlPointReadMask>;
struct DefNonpos { using Type=uint64 CParticleSystemDefinition::*; friend Type Access(DefNonpos); };
template struct MemberAccess<DefNonpos,&CParticleSystemDefinition::m_nControlPointNonPositionalMask>;
struct Read { using Type=uint64 CParticleCollection::*; friend Type Access(Read); };
template struct MemberAccess<Read,&CParticleCollection::m_nControlPointReadMask>;
struct Nonpos { using Type=uint64 CParticleCollection::*; friend Type Access(Nonpos); };
template struct MemberAccess<Nonpos,&CParticleCollection::m_nControlPointNonPositionalMask>;
struct ContextSize { using Type=size_t CParticleSystemDefinition::*; friend Type Access(ContextSize); };
template struct MemberAccess<ContextSize,&CParticleSystemDefinition::m_nContextDataSize>;
struct ColorValue { using Type=Color CParticleSystemDefinition::*; friend Type Access(ColorValue); };
template struct MemberAccess<ColorValue,&CParticleSystemDefinition::m_ConstantColor>;
struct Normal { using Type=Vector CParticleSystemDefinition::*; friend Type Access(Normal); };
template struct MemberAccess<Normal,&CParticleSystemDefinition::m_ConstantNormal>;
struct Radius { using Type=float CParticleSystemDefinition::*; friend Type Access(Radius); };
template struct MemberAccess<Radius,&CParticleSystemDefinition::m_flConstantRadius>;
struct Rotation { using Type=float CParticleSystemDefinition::*; friend Type Access(Rotation); };
template struct MemberAccess<Rotation,&CParticleSystemDefinition::m_flConstantRotation>;
struct Speed { using Type=float CParticleSystemDefinition::*; friend Type Access(Speed); };
template struct MemberAccess<Speed,&CParticleSystemDefinition::m_flConstantRotationSpeed>;
struct Sequence { using Type=int CParticleSystemDefinition::*; friend Type Access(Sequence); };
template struct MemberAccess<Sequence,&CParticleSystemDefinition::m_nConstantSequenceNumber>;
struct Sequence1 { using Type=int CParticleSystemDefinition::*; friend Type Access(Sequence1); };
template struct MemberAccess<Sequence1,&CParticleSystemDefinition::m_nConstantSequenceNumber1>;
struct Constants { using Type=float* CParticleCollection::*; friend Type Access(Constants); };
template struct MemberAccess<Constants,&CParticleCollection::m_pConstantAttributes>;
struct Seed { using Type=int CParticleCollection::*; friend Type Access(Seed); };
template struct MemberAccess<Seed,&CParticleCollection::m_nRandomSeed>;
struct DefinitionId { using Type=DmObjectId_t CParticleSystemDefinition::*; friend Type Access(DefinitionId); };
template struct MemberAccess<DefinitionId,&CParticleSystemDefinition::m_Id>;
class Collection:public CParticleCollection {
public:
    Collection()=default;
    void SetTestBounds(const Vector &minimum,const Vector &maximum)
    { m_MinBounds=minimum;m_MaxBounds=maximum; }
};

// The manager uses its production constructor and destructor.
static CParticleSystemMgr manager;
CParticleSystemMgr *g_pParticleSystemMgr=&manager;
static int contextCalls;
class ContextProbe:public CParticleOperatorInstance
{
public:
    explicit ContextProbe(int id):id(id){}
    size_t GetRequiredContextBytes() const override { return 16; }
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    bool ShouldRun(bool parent) const override { return parent; }
    void InitializeContextData(CParticleCollection *c,void *context) const override
    {
        if(contextCalls++!=id || context!=c->m_pOperatorContextData+id*16 || !c->m_pCPInfo)
            std::abort();
        std::memset(context,id+1,16);
    }
private:int id;
};
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"initialization line %d: %s\n",__LINE__,#x); return 1; } } while(0)
struct MinCPU { using Type=int CParticleSystemDefinition::*; friend Type Access(MinCPU); };
template struct MemberAccess<MinCPU,&CParticleSystemDefinition::m_nMinCPULevel>;
struct MinGPU { using Type=int CParticleSystemDefinition::*; friend Type Access(MinGPU); };
template struct MemberAccess<MinGPU,&CParticleSystemDefinition::m_nMinGPULevel>;
struct Limit { using Type=int CParticleSystemDefinition::*; friend Type Access(Limit); };
template struct MemberAccess<Limit,&CParticleSystemDefinition::m_nFallbackMaxCount>;
struct Count { using Type=int CParticleSystemDefinition::*; friend Type Access(Count); };
template struct MemberAccess<Count,&CParticleSystemDefinition::m_nFallbackCurrentCount>;
struct FallbackName { using Type=CUtlString CParticleSystemDefinition::*; friend Type Access(FallbackName); };
template struct MemberAccess<FallbackName,&CParticleSystemDefinition::m_FallbackReplacementName>;
struct CPU { using Type=int CParticleSystemMgr::*; friend Type Access(CPU); };
template struct MemberAccess<CPU,&CParticleSystemMgr::m_nCPULevel>;
struct GPU { using Type=int CParticleSystemMgr::*; friend Type Access(GPU); };
template struct MemberAccess<GPU,&CParticleSystemMgr::m_nGPULevel>;
struct Base { using Type=float CParticleSystemMgr::*; friend Type Access(Base); };
template struct MemberAccess<Base,&CParticleSystemMgr::m_flFallbackBase>;
struct Multiplier { using Type=float CParticleSystemMgr::*; friend Type Access(Multiplier); };
template struct MemberAccess<Multiplier,&CParticleSystemMgr::m_flFallbackMultiplier>;
struct SimMultiplier { using Type=float CParticleSystemMgr::*; friend Type Access(SimMultiplier); };
template struct MemberAccess<SimMultiplier,&CParticleSystemMgr::m_flSimFallbackBaseMultiplier>;
struct Threshold { using Type=float CParticleSystemMgr::*; friend Type Access(Threshold); };
template struct MemberAccess<Threshold,&CParticleSystemMgr::m_flSimThresholdMs>;
struct Duration { using Type=float CParticleSystemMgr::*; friend Type Access(Duration); };
template struct MemberAccess<Duration,&CParticleSystemMgr::m_flLastSimulationDuration>;
struct StartName { using Type=bool (CParticleCollection::*)(const char*); friend Type Access(StartName); };
template struct MemberAccess<StartName,static_cast<StartName::Type>(&CParticleCollection::Init)>;
struct StartDefinition { using Type=bool (CParticleCollection::*)(CParticleSystemDefinition*); friend Type Access(StartDefinition); };
template struct MemberAccess<StartDefinition,static_cast<StartDefinition::Type>(&CParticleCollection::Init)>;
struct CountDefinitions { using Type=int (CParticleCollection::*)(CParticleSystemDefinition*); friend Type Access(CountDefinitions); };
template struct MemberAccess<CountDefinitions,&CParticleCollection::GetCurrentParticleDefCount>;
struct Dictionary { using Type=CParticleSystemDictionary* CParticleSystemMgr::*; friend Type Access(Dictionary); };
template struct MemberAccess<Dictionary,&CParticleSystemMgr::m_pParticleSystemDictionary>;
static CParticleSystemDefinition *&Registry(int index)
{
    const char *names[]={"root","fallback","last","error"};
    return (manager.*Access(Dictionary{}))->m_ParticleNameMap[names[index]];
}
static void ConfigureDefinition(CParticleSystemDefinition &d)
{
    d.m_nMaxParticles=4;d.*Access(ContextSize{})=0;
    d.*Access(MinCPU{})=0;d.*Access(MinGPU{})=0;d.*Access(Limit{})=0;
    d.*Access(ColorValue{})=Color(255,255,255,255);d.*Access(Normal{})=Vector(0,0,1);
    d.*Access(Radius{})=1;d.*Access(Rotation{})=0;d.*Access(Speed{})=0;
    d.*Access(Sequence{})=0;d.*Access(Sequence1{})=0;d.m_flNoDrawTimeToGoToSleep=1;
}
int TestSelection()
{
    manager.SetSystemLevel(2,2);
    unsigned cases=0;
    for(int base=0;base<=2;base+=2) for(int multiplier=0;multiplier<=2;++multiplier)
    for(int ms=0;ms<=20;ms+=10) for(int rootCount=0;rootCount<=2;rootCount+=2)
    for(int fallbackCount=0;fallbackCount<=3;fallbackCount+=3)
    {
        CParticleSystemDefinition definitions[3];
        for(int n=0;n<3;++n) { ConfigureDefinition(definitions[n]);Registry(n)=&definitions[n]; }
        Registry(3)=nullptr;
        definitions[0].*Access(Limit{})=4;definitions[1].*Access(Limit{})=6;
        (definitions[0].*Access(FallbackName{}))="fallback";(definitions[1].*Access(FallbackName{}))="last";
        definitions[0].*Access(Count{})=rootCount;definitions[1].*Access(Count{})=fallbackCount;definitions[2].*Access(Count{})=1;
        manager.SetFallbackParameters(float(base),float(multiplier),2,10);manager.SetLastSimulationDuration(ms/1000.0f);
        contextCalls=0;
        Collection c;
        CHECK((c.*Access(CountDefinitions{}))(&definitions[0])==rootCount+fallbackCount+1);
        Registry(1)=nullptr;Registry(2)=nullptr;
        CHECK((c.*Access(CountDefinitions{}))(&definitions[0])==rootCount+fallbackCount+1);
        Registry(1)=&definitions[1];Registry(2)=&definitions[2];
        const int costBase=base+(ms>10?(ms-10)*2:0);
        int expected=0;
        if((rootCount+fallbackCount+1)*multiplier+costBase>=4)
            expected=((fallbackCount+1)*multiplier+costBase>=6)?2:1;
        CHECK((c.*Access(StartName{}))("root"));
        CHECK(c.m_pDef.GetObject()==&definitions[expected]);
        CHECK(definitions[expected].IsSheetSymbolCached()&&contextCalls==0&&!c.m_pOperatorContextData);
        CHECK(c.m_flCurTime==0);
        ++cases;
    }
    // Quality gates reject before any full initialization or fallback lookup.
    for(int cpu=1;cpu<=3;++cpu) for(int gpu=1;gpu<=3;++gpu)
    {
        CParticleSystemDefinition d;ConfigureDefinition(d);
        d.*Access(MinCPU{})=cpu;d.*Access(MinGPU{})=gpu;
        manager.SetFallbackParameters(0,1,2,10);manager.SetLastSimulationDuration(0);
        Collection c;
        const bool allowed=cpu<=2&&gpu<=2;
        CHECK((c.*Access(StartDefinition{}))(&d)==allowed);
        CHECK(d.IsSheetSymbolCached()==allowed);
        CHECK(bool(c.m_pDef)==allowed);
        ++cases;
    }
    {
        Collection c;
        CHECK(!(c.*Access(StartName{}))(nullptr));
        CHECK(!(c.*Access(StartName{}))("missing"));
        CHECK(!(c.*Access(StartDefinition{}))(nullptr));
    }
    // A broken fallback chain selects the error definition if available, otherwise rejects safely.
    for(int errorPresent=0;errorPresent<2;++errorPresent)
    {
        CParticleSystemDefinition d,error;ConfigureDefinition(d);ConfigureDefinition(error);
        d.*Access(Limit{})=1;d.*Access(Count{})=1;(d.*Access(FallbackName{}))="missing";
        Registry(3)=errorPresent?&error:nullptr;Collection c;
        CHECK((c.*Access(StartDefinition{}))(&d)==bool(errorPresent));
        CHECK(c.m_pDef.GetObject()==(errorPresent?&error:nullptr));
        ++cases;
    }
    for(int n=0;n<4;++n) Registry(n)=nullptr;
    printf("%u selection fixtures passed: cached fallback counts, thresholds, quality gates and missing assets\n",cases);
    return 0;
}
struct SimulationTime { using Type=float CParticleSystemMgr::*; friend Type Access(SimulationTime); };
template struct MemberAccess<SimulationTime,&CParticleSystemMgr::m_flLastSimulationTime>;
int TestManagerState()
{
    for(int n=0;n<128;++n)
    {
        const float time=(n-64)*0.125f,duration=n*0.03125f;
        const float base=(n-32)*0.5f,multiplier=(n%8)*0.25f,sim=(n%5)*0.125f,threshold=(n%17)*1.5f;
        manager.SetLastSimulationTime(time);manager.SetLastSimulationDuration(duration);
        manager.SetFallbackParameters(base,multiplier,sim,threshold);manager.SetSystemLevel(n-64,64-n);
        CHECK(manager.GetLastSimulationTime()==time && manager.*Access(SimulationTime{})==time);
        CHECK(manager.GetLastSimulationDuration()==duration && manager.*Access(Duration{})==duration);
        CHECK(manager.GetFallbackBase()==base && manager.*Access(Base{})==base);
        CHECK(manager.GetFallbackMultiplier()==multiplier && manager.*Access(Multiplier{})==multiplier);
        CHECK(manager.GetSimFallbackBaseMultiplier()==sim && manager.*Access(SimMultiplier{})==sim);
        CHECK(manager.GetSimFallbackThresholdMs()==threshold && manager.*Access(Threshold{})==threshold);
        CHECK(manager.GetParticleCPULevel()==n-64 && manager.*Access(CPU{})==n-64);
        CHECK(manager.GetParticleGPULevel()==64-n && manager.*Access(GPU{})==64-n);
    }
    puts("128 native manager timing, fallback-parameter and quality-level state fixtures passed");
    return 0;
}
struct AttributeInit { using Type=void (CParticleSystemMgr::*)(); friend Type Access(AttributeInit); };
template struct MemberAccess<AttributeInit,&CParticleSystemMgr::InitAttributeTable>;
struct OperatorLists { using Type=CUtlVector<IParticleOperatorDefinition*> (CParticleSystemMgr::*)[PARTICLE_FUNCTION_COUNT]; friend Type Access(OperatorLists); };
template struct MemberAccess<OperatorLists,&CParticleSystemMgr::m_ParticleOperators>;
int TestManagerRegistration()
{
    const char *names[]={"XYZ","LIFE_DURATION","PREV_XYZ","RADIUS","ROTATION","ROTATION_SPEED","TINT_RGB","ALPHA","CREATION_TIME","SEQUENCE_NUMBER","TRAIL_LENGTH","PARTICLE_ID","YAW","SEQUENCE_NUMBER1","HITBOX_INDEX","HITBOX_RELATIVE_XYZ","ALPHA2","SCRATCH_VEC","SCRATCH_FLOAT","UNUSED","PITCH","NORMAL","GLOW_RGB","GLOW_ALPHA"};
    const int types[]={1,0,1,0,0,0,1,0,0,0,0,2,0,0,2,1,0,1,1,0,1,1,1,0};
    // Repeat initialization to exercise multiple manager lifetimes sharing the table.
    for(int pass=0;pass<3;++pass)
    {
        (manager.*Access(AttributeInit{}))();
        for(int i=0;i<24;++i)
        {
            CHECK(strcmp(manager.GetParticleAttributeName(i),names[i])==0);
            CHECK(int(manager.GetParticleAttributeDataType(i))==types[i]);
        }
        const int invalidIndices[]={-1, INT_MIN, 24, INT_MAX};
        for(int index : invalidIndices)
            CHECK(strcmp(manager.GetParticleAttributeName(index),"unknown")==0);
    }
    // Registration stores non-owning factory pointers, including duplicates/null.
    // Tokens are never dereferenced; factories are normally static registrations.
    int tokens[160]{};
    auto &lists=manager.*Access(OperatorLists{});
    for(int type=0;type<PARTICLE_FUNCTION_COUNT;++type)
    {
        const int initialCount=lists[type].Count();
        CHECK(initialCount==(type==FUNCTION_CHILDREN?1:0));
        for(int i=0;i<160;++i)
            manager.AddParticleOperator(static_cast<ParticleFunctionType_t>(type),
                i%7 ? reinterpret_cast<IParticleOperatorDefinition*>(&tokens[i%13]) : nullptr);
        CHECK(lists[type].Count()==initialCount+160);
        for(int i=0;i<160;++i)
            CHECK(lists[type][initialCount+i]==(i%7 ? reinterpret_cast<IParticleOperatorDefinition*>(&tokens[i%13]) : nullptr));
    }
    for(int type=0;type<PARTICLE_FUNCTION_COUNT;++type) lists[type].SetCount(type==FUNCTION_CHILDREN?1:0);
    puts("Native 24-attribute metadata and seven operator registration lists passed");
    return 0;
}
int TestDictionary()
{
    auto &names=(manager.*Access(Dictionary{}))->m_ParticleNameMap;
    CHECK(manager.GetParticleSystemCount()==0);
    CHECK(manager.FindOrAddParticleSystemIndex(nullptr)==UTL_INVAL_SYMBOL);
    CHECK(!manager.FindParticleSystem("absent")&&manager.GetParticleSystemCount()==0);
    CParticleSystemDefinition definition;ConfigureDefinition(definition);definition.m_Name="Display_Name";
    for(int n=0;n<160;++n)
    {
        char name[32],upper[32];std::sprintf(name,"effect_%03d",n);std::sprintf(upper,"EFFECT_%03d",n);
        const int index=manager.FindOrAddParticleSystemIndex(name);
        CHECK(index==n&&manager.GetParticleSystemCount()==n+1);
        CHECK(manager.FindParticleSystem(name)==nullptr);
        CHECK(!std::strcmp(manager.GetParticleSystemNameFromIndex(index),"Unknown"));
        names[static_cast<UtlSymId_t>(index)]=&definition;
        CHECK(manager.FindOrAddParticleSystemIndex(upper)==index);
        CHECK(manager.FindParticleSystem(upper)==&definition);
        CHECK(!std::strcmp(manager.GetParticleSystemNameFromIndex(index),"Display_Name"));
        CHECK(manager.GetParticleSystemCount()==n+1);
        names[static_cast<UtlSymId_t>(index)]=nullptr;
    }
    CHECK(!std::strcmp(manager.GetParticleSystemNameFromIndex(UTL_INVAL_SYMBOL),"Unknown"));
    CHECK(!std::strcmp(manager.GetParticleSystemNameFromIndex(160),"Unknown"));
    CHECK(!std::strcmp(manager.GetParticleSystemNameFromIndex(-1),"Unknown"));
    names.Purge();
    CHECK(manager.GetParticleSystemCount()==0&&!manager.FindParticleSystem("effect_000"));
    puts("160 native dictionary insertion/lookup fixtures passed, including case folding, growth, placeholders and invalid handles");
    return 0;
}
int TestIdFactories()
{
    auto *dictionary=manager.*Access(Dictionary{});
    CParticleSystemDefinition definitions[16];
    DmObjectId_t ids[16]{};
    dictionary->m_ParticleIdMap.RemoveAll();
    for(int n=0;n<16;++n)
    {
        ConfigureDefinition(definitions[n]);
        reinterpret_cast<unsigned char*>(&ids[n])[0]=static_cast<unsigned char>(n+1);
        reinterpret_cast<unsigned char*>(&ids[n])[15]=static_cast<unsigned char>(255-n);
        definitions[n].*Access(DefinitionId{})=ids[n];
        definitions[n].*Access(MinCPU{})=999; // Native factories bypass quality selection.
        dictionary->m_ParticleIdMap.AddToTail(&definitions[n]);
    }
    const int handle=manager.FindOrAddParticleSystemIndex("factory");
    for(int n=0;n<16;++n)
    {
        CHECK(manager.FindParticleSystem(ids[n])==&definitions[n]);
        DmObjectId_t missing=ids[n];reinterpret_cast<unsigned char*>(&missing)[7]=1;
        CHECK(!manager.FindParticleSystem(missing));
        dictionary->m_ParticleNameMap[static_cast<UtlSymId_t>(handle)]=&definitions[n];
        CHECK(manager.FindParticleSystem(handle)==&definitions[n]);
        auto *byId=manager.CreateParticleCollection(ids[n],2.25f,13+n);
        auto *byHandle=manager.CreateParticleCollection(handle,1.5f,31+n);
        CHECK(byId&&byHandle&&definitions[n].IsSheetSymbolCached());
        CHECK(byId->m_pDef.GetObject()==&definitions[n]&&byId->m_flCurTime==-2.25f&&(byId->*Access(Seed{}))==13+n);
        CHECK(byHandle->m_pDef.GetObject()==&definitions[n]&&byHandle->m_flCurTime==-1.5f&&(byHandle->*Access(Seed{}))==31+n);
        CHECK(definitions[n].*Access(Count{})==2);
        delete byId;delete byHandle;
        CHECK(definitions[n].*Access(Count{})==0&&!definitions[n].FirstCollection());
    }
    dictionary->m_ParticleNameMap[static_cast<UtlSymId_t>(handle)]=nullptr;
    DmObjectId_t invalid{};
    CHECK(!manager.CreateParticleCollection(invalid,0,0));
    CHECK(!manager.CreateParticleCollection(UTL_INVAL_SYMBOL,0,0));
    CHECK(!manager.CreateParticleCollection(handle,0,0));
    CHECK(!manager.CreateParticleCollection(-1,0,0));
    CHECK(!manager.FindParticleSystem(-1)&&!manager.FindParticleSystem(UTL_INVAL_SYMBOL));
    dictionary->m_ParticleIdMap.RemoveAll();
    CHECK(!manager.FindParticleSystem(ids[0]));
    puts("16 native ID lookup and child-factory fixtures passed, including full-width IDs, handles, quality bypass and cleanup");
    return 0;
}
struct MaterialReference { using Type=CMaterialReference CParticleSystemDefinition::*; friend Type Access(MaterialReference); };
template struct MemberAccess<MaterialReference,&CParticleSystemDefinition::m_Material>;
class SheetMaterial:public TestIMaterial
{
public:
    int finds=0;
    IMaterialVar *FindVarFast(const char *name,unsigned int *token) override
    { if(std::strcmp(name,"$basetexture")) std::abort();++finds;*token=19;return base; }
};
class SheetTexture:public TestITexture
{
public:
    const char *GetName() const override { return "test/sheet_shared"; }
};
static void PrecacheFixture(CParticleSystemDefinition &d,bool cached)
{
    // Test-only x86 bitfield fixture verified in particle-material-precache-fixture-layout.json.
    static_assert(sizeof(CParticleSystemDefinition)==608&&sizeof(void*)==4);
    auto *bytes=reinterpret_cast<unsigned char*>(&d);
    bytes[602]=static_cast<unsigned char>((bytes[602]&~1u)|(cached?1:0));
}
int TestSheetLoading()
{
    static int presence;
    materials=reinterpret_cast<IMaterialSystem*>(&presence);
    CUtlBuffer data;
    data.PutInt(0);data.PutInt(1);data.PutInt(0);data.PutInt(0);data.PutInt(1);data.PutFloat(2);
    data.PutFloat(2);data.PutFloat(0.125f);data.PutFloat(0.25f);data.PutFloat(0.75f);data.PutFloat(0.875f);
    SheetMaterial material;TestIMaterialVar variable;SheetTexture texture;
    for(int mode=0;mode<9;++mode)
    {
        manager.FlushAllSheets();
        CParticleSystemDefinition d;ConfigureDefinition(d);
        if(mode!=1) (d.*Access(MaterialReference{})).Init(&material);
        PrecacheFixture(d,mode!=0);
        material.base=mode==2?nullptr:&variable;material.finds=0;
        variable.defined=mode!=3;variable.texture=mode==4?nullptr:&texture;
        texture.error=mode==5;texture.reads=0;
        texture.data=mode==6?nullptr:data.Base();texture.bytes=mode==7?size_t(0x80000000u):data.TellPut();
        CSheet *sheet=manager.FindOrLoadSheet(&d,false);
        CHECK(bool(sheet)==(mode==8));
        CHECK(d.IsSheetSymbolCached());
        CHECK(texture.reads==(mode>=6?1:0));
        const int finds=material.finds,reads=texture.reads;
        CHECK(manager.FindOrLoadSheet(&d,false)==sheet&&material.finds==finds&&texture.reads==reads);
        if(sheet) CHECK(sheet->GetSampleForSequence(0,1,0,false)->m_TextureCoordData[0].m_fLeft_U0==0.125f);
    }
    manager.FlushAllSheets();
    CHECK(material.refs==0);
    {
        CParticleSystemDefinition a,b;ConfigureDefinition(a);ConfigureDefinition(b);
        auto *dictionary=manager.*Access(Dictionary{});
        dictionary->m_ParticleNameMap["sheet_a"]=&a;dictionary->m_ParticleIdMap.AddToTail(&b);
        (a.*Access(MaterialReference{})).Init(&material);(b.*Access(MaterialReference{})).Init(&material);
        material.base=&variable;variable.defined=true;variable.texture=&texture;
        texture.error=false;texture.data=data.Base();texture.bytes=data.TellPut();texture.reads=0;material.finds=0;
        PrecacheFixture(a,true);PrecacheFixture(b,true);
        manager.ShouldLoadSheets(false);
        CHECK(!manager.FindOrLoadSheet(&a,false)&&!a.IsSheetSymbolCached()&&material.finds==0);
        manager.ShouldLoadSheets(true);
        CSheet *oldSheet=manager.FindOrLoadSheet(&a,false);
        CHECK(oldSheet&&texture.reads==1);
        CHECK(manager.FindOrLoadSheet(&b,false)==oldSheet&&texture.reads==1);
        CUtlReference<CSheet> oldReference;oldReference.Set(oldSheet);
        CSheet *newSheet=manager.FindOrLoadSheet(&a,true);
        CHECK(newSheet&&newSheet!=oldSheet&&texture.reads==2&&oldReference.GetObject()==oldSheet);
        CHECK(manager.FindOrLoadSheet(&b,false)==newSheet);
        CUtlReference<CSheet> newReference;newReference.Set(newSheet);
        manager.FlushAllSheets();
        CHECK(!newReference&&!a.IsSheetSymbolCached()&&!b.IsSheetSymbolCached());
        CHECK(oldReference.GetObject()==oldSheet);
        // Native reload retains the previous allocation for existing references.
        // Explicit test cleanup; production ownership of retired sheets remains to be resolved.
        delete oldSheet;CHECK(!oldReference);
        CHECK(manager.FindOrLoadSheet(&a,false)&&texture.reads==3);
        manager.FlushAllSheets();
        dictionary->m_ParticleNameMap["sheet_a"]=nullptr;dictionary->m_ParticleIdMap.RemoveAll();
    }
    CHECK(material.refs==0);
    materials=nullptr;
    puts("Native sheet loading gates, miss caching, shared textures, reload and flush references passed");
    return 0;
}
struct Sheets { using Type=CUtlStringMap<CSheet*> CParticleSystemMgr::*; friend Type Access(Sheets); };
template struct MemberAccess<Sheets,&CParticleSystemMgr::m_SheetList>;
struct NextDef { using Type=CParticleCollection* CParticleCollection::*; friend Type Access(NextDef); };
template struct MemberAccess<NextDef,&CParticleCollection::m_pNextDef>;
struct PrevDef { using Type=CParticleCollection* CParticleCollection::*; friend Type Access(PrevDef); };
template struct MemberAccess<PrevDef,&CParticleCollection::m_pPrevDef>;
static int shutdownOperators;
static bool shutdownOrderValid;
class ShutdownProbe : public ContextProbe
{
public:
    explicit ShutdownProbe(CUtlReference<CSheet> &sheet):ContextProbe(0),sheet(sheet) {}
    ~ShutdownProbe() override { ++shutdownOperators; if(sheet) shutdownOrderValid=false; }
private:
    CUtlReference<CSheet> &sheet;
};
int TestManagerShutdown()
{
    const int counts[]={0,1,16,160};
    for(int count:counts)
    {
        CUtlReference<CSheet> sheet;
        CUtlReference<CParticleSystemDefinition> namedOnlyReference;
        CParticleSystemDefinition namedOnly;ConfigureDefinition(namedOnly);
        namedOnlyReference.Set(&namedOnly);
        CUtlVector<CParticleCollection*> liveCollections;
        shutdownOperators=0;shutdownOrderValid=true;
        {
            CParticleSystemMgr owner;
            CHECK(owner.Init(nullptr,true));
            auto *dictionary=owner.*Access(Dictionary{});
            (owner.*Access(Sheets{}))["shutdown_sheet"]=new CSheet;
            sheet.Set((owner.*Access(Sheets{}))["shutdown_sheet"]);
            dictionary->m_ParticleNameMap["non_owned"]=&namedOnly;
            dictionary->m_ParticleIdMap.AddToTail(nullptr);
            for(int i=0;i<count;++i)
            {
                auto *definition=new CParticleSystemDefinition;
                ConfigureDefinition(*definition);
                auto *collection=new Collection;
                (collection->*Access(Init{}))(definition,0,1);
                liveCollections.AddToTail(collection);
                definition->m_Operators.AddToTail(new ShutdownProbe(sheet));
                dictionary->m_ParticleIdMap.AddToTail(definition);
                char name[40];snprintf(name,sizeof(name),"owned_%d",i);
                dictionary->m_ParticleNameMap[name]=definition;
                snprintf(name,sizeof(name),"alias_%d",i);
                dictionary->m_ParticleNameMap[name]=definition;
            }
        }
        CHECK(!sheet&&shutdownOrderValid&&shutdownOperators==count);
        CHECK(namedOnlyReference.GetObject()==&namedOnly);
        for(int i=0;i<liveCollections.Count();++i)
        {
            CHECK(!liveCollections[i]->m_pDef);
            CHECK(!(liveCollections[i]->*Access(NextDef{}))&&!(liveCollections[i]->*Access(PrevDef{})));
            delete liveCollections[i];
        }
    }
    // A manager destroyed before dictionary initialization must also be safe.
    {
        CParticleSystemMgr owner;
        delete (owner.*Access(Dictionary{}));
        owner.*Access(Dictionary{})=nullptr;
    }
    puts("Manager shutdown: sheet-before-definition order, ID ownership, aliases and live collections passed");
    return 0;
}
struct DidInit { using Type=bool CParticleSystemMgr::*; friend Type Access(DidInit); };
template struct MemberAccess<DidInit,&CParticleSystemMgr::m_bDidInit>;
struct AllowPrecache { using Type=bool CParticleSystemMgr::*; friend Type Access(AllowPrecache); };
template struct MemberAccess<AllowPrecache,&CParticleSystemMgr::m_bAllowPrecache>;
struct DefaultQueryFlag { using Type=bool CParticleSystemMgr::*; friend Type Access(DefaultQueryFlag); };
template struct MemberAccess<DefaultQueryFlag,&CParticleSystemMgr::m_bUsingDefaultQuery>;
int TestManagerInit()
{
    CParticleSystemMgr owner;
    CHECK(!(owner.*Access(DidInit{}))&&(owner.*Access(DefaultQueryFlag{})));
    CHECK(owner.Init(nullptr,false));
    auto *dictionary=owner.*Access(Dictionary{});
    CHECK(dictionary&&(owner.*Access(DidInit{}))&&!(owner.*Access(AllowPrecache{})));
    auto &operators=owner.*Access(OperatorLists{});
    CHECK(operators[FUNCTION_CHILDREN].Count()==1);
    auto *child=operators[FUNCTION_CHILDREN][0];
    DmObjectId_t id{};
    CHECK(!child->GetName()&&!child->CreateInstance(id));
    CHECK(child->GetId()==OPERATOR_GENERIC&&!child->GetFilter()&&!child->IsObsolete());
    const auto *unpack=child->GetUnpackStructure();
    CHECK(strcmp(unpack[0].m_pAttributeName,"delay")==0&&unpack[0].m_nOffset==24);
    CHECK(strcmp(unpack[1].m_pAttributeName,"end cap effect")==0&&unpack[1].m_nOffset==28);
    CHECK(!unpack[2].m_pAttributeName);
    CHECK(owner.Init(owner.Query(),true));
    CHECK(!(owner.*Access(DefaultQueryFlag{}))&&(owner.*Access(AllowPrecache{})));
    CHECK((owner.*Access(Dictionary{}))==dictionary&&operators[FUNCTION_CHILDREN].Count()==1);
    CHECK(owner.Init(nullptr,false)&&!(owner.*Access(AllowPrecache{})));
    for(int i=0;i<32;++i)
    {
        BeginDMXContext();
        CDmxElement *element=CreateDmxElement("child");
        ParticleChildrenInfo_t info{};info.m_Name=123;info.m_bUseNameBasedLookup=true;
        if(i) {element->SetValue("delay",i*0.125f);element->SetValue("end cap effect",bool(i&1));}
        element->UnpackIntoStructure(&info,unpack);
        CHECK(info.m_flDelay==i*0.125f&&info.m_bEndCap==bool(i&1));
        CHECK(info.m_Name==123&&info.m_bUseNameBasedLookup);
        CleanupDMX(element);EndDMXContext(true);
    }
    puts("Production manager Init, repeat initialization and native child-effect unpacking passed");
    return 0;
}
struct ShadowMaterial { using Type=IMaterial* CParticleSystemMgr::*; friend Type Access(ShadowMaterial); };
template struct MemberAccess<ShadowMaterial,&CParticleSystemMgr::m_pShadowDepthMaterial>;
class InitMaterialSystem : public TestMaterialSystem
{
public:
    bool compatible=false,validParameters=true;
    int queries=0,creations=0;
    IMaterial *result=nullptr;
    void *QueryInterface(const char *version) override
    {
        ++queries;
        if(strcmp(version,"VMaterialSystem080")) validParameters=false;
        return compatible?this:nullptr;
    }
    IMaterial *CreateMaterial(const char *name,KeyValues *parameters) override
    {
        ++creations;
        validParameters=validParameters&&!strcmp(name,"__particlesDepthWrite")&&
            !strcmp(parameters->GetName(),"DepthWrite")&&
            parameters->GetInt("$no_fullbright",-1)==1&&
            parameters->GetInt("$model",-1)==0&&parameters->GetInt("$alphatest",-1)==0;
        parameters->deleteThis();
        return result;
    }
};
int TestMaterialManagerInit()
{
    for(int materialPresent=0;materialPresent<2;++materialPresent)
    {
        InitMaterialSystem service;TestIMaterial depthMaterial;
        service.result=materialPresent?&depthMaterial:nullptr;
        g_pMaterialSystem=&service;
        {
            CParticleSystemMgr owner;
            auto *originalQuery=owner.Query();
            CHECK(!owner.Init(originalQuery,false));
            CHECK(service.queries==1&&service.creations==0);
            CHECK(!(owner.*Access(Dictionary{}))&&!(owner.*Access(DidInit{})));
            CHECK((owner.*Access(DefaultQueryFlag{}))&&(owner.*Access(AllowPrecache{})));
            service.compatible=true;
            CHECK(owner.Init(originalQuery,false));
            auto *dictionary=owner.*Access(Dictionary{});
            CHECK(service.queries==2&&service.creations==1&&service.validParameters);
            CHECK((owner.*Access(ShadowMaterial{}))==service.result);
            CHECK(!(owner.*Access(DefaultQueryFlag{}))&&!(owner.*Access(AllowPrecache{})));
            service.compatible=false;
            CHECK(!owner.Init(nullptr,true));
            CHECK(service.queries==3&&service.creations==1&&!(owner.*Access(AllowPrecache{})));
            CHECK((owner.*Access(Dictionary{}))==dictionary);
            service.compatible=true;
            CHECK(owner.Init(nullptr,true));
            CHECK(service.queries==4&&service.creations==1&&(owner.*Access(AllowPrecache{})));
        }
        CHECK(depthMaterial.refs==0);
        g_pMaterialSystem=nullptr;
    }
    // Native Init does not create the shadow material retroactively if the first Init was headless.
    {
        CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
        InitMaterialSystem service;service.compatible=true;g_pMaterialSystem=&service;
        CHECK(owner.Init(nullptr,true)&&service.queries==1&&service.creations==0);
        CHECK(!(owner.*Access(ShadowMaterial{})));
        g_pMaterialSystem=nullptr;
    }
    puts("Material-present Init: version failure/retry, depth shader parameters, ownership and repeat calls passed");
    return 0;
}
struct CacheDefinition {using Type=void(CParticleSystemDefinition::*)();friend Type Access(CacheDefinition);};
template struct MemberAccess<CacheDefinition,&CParticleSystemDefinition::Precache>;
struct UncacheDefinition {using Type=void(CParticleSystemDefinition::*)();friend Type Access(UncacheDefinition);};
template struct MemberAccess<UncacheDefinition,&CParticleSystemDefinition::Uncache>;
struct Modulation {using Type=Vector4D CParticleSystemDefinition::*;friend Type Access(Modulation);};
template struct MemberAccess<Modulation,&CParticleSystemDefinition::m_vecMaterialModulation>;
class PrecacheMaterial:public SheetMaterial
{
public:
    bool error=false;int colors=0,alphas=0;
    const char *GetName() const override {return "fixture/material";}
    bool IsErrorMaterial() const override {return error;}
    void GetColorModulation(float *r,float *g,float *b) override {++colors;*r=0.25f;*g=0.5f;*b=0.75f;}
    float GetAlphaModulation() override {++alphas;return 0.125f;}
};
class PrecacheMaterialSystem:public TestMaterialSystem
{
public:
    PrecacheMaterial original,replacement;int finds=0;
    IMaterial *FindMaterial(const char *name,const char *group,bool complain,const char *prefix) override
    {
        if(strcmp(group,"Other textures")||!complain||prefix)std::abort();
        ++finds;
        if(!strcmp(name,"fixture/material"))return &original;
        if(!strcmp(name,"debug/particleerror"))return &replacement;
        std::abort();
    }
};
int TestDefinitionMaterialPrecache()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    CParticleSystemMgr &manager=owner;
    for(int error=0;error<2;++error)for(int sheets=0;sheets<2;++sheets)
    {
        PrecacheMaterialSystem service;service.original.error=bool(error);
        manager.ShouldLoadSheets(bool(sheets));g_pMaterialSystem=&service;materials=&service;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("material_precache");root->SetValue("material","fixture/material");
        auto *dictionary=manager.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        auto &chosen=error?service.replacement:service.original;
        for(int cycle=1;cycle<=3;++cycle)
        {
            (definition->*Access(CacheDefinition{}))();(definition->*Access(CacheDefinition{}))();
            CHECK(service.finds==cycle*(error?2:1));
            CHECK(chosen.refs==1&&chosen.colors==cycle&&chosen.alphas==cycle);
            CHECK(!error||service.original.refs==0);
            CHECK((definition->*Access(MaterialReference{}))==&chosen);
            const auto &mod=definition->*Access(Modulation{});
            CHECK(mod.x==0.25f&&mod.y==0.5f&&mod.z==0.75f&&mod.w==0.125f);
            // Cached invalid sheet symbols avoid repeated texture queries until flush.
            CHECK(chosen.finds==(sheets?1:0));
            (definition->*Access(UncacheDefinition{}))();(definition->*Access(UncacheDefinition{}))();
            CHECK(chosen.refs==0&&!(definition->*Access(MaterialReference{})));
        }
        manager.UncacheAllParticleSystems();
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
        CHECK(service.original.refs==0&&service.replacement.refs==0);
        materials=nullptr;g_pMaterialSystem=nullptr;
    }
    manager.ShouldLoadSheets(true);
    g_pParticleSystemMgr=previousManager;
    puts("Material precache: lookup, fallback, modulation, sheets and repeated reference cleanup passed");
    return 0;
}
int TestDefinitionReplacement()
{
    for(int mode=0;mode<4;++mode)
    {
        BeginDMXContext();auto *element=CreateDmxElement("DmeParticleSystemDefinition");
        element->SetName("ReplaceMe");
        if(mode==1)element->SetValue("preventNameBasedLookup",false);
        if(mode==2)element->SetValue("preventNameBasedLookup",123);
        if(mode==3)element->SetValue("preventNameBasedLookup",true);
        CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
        auto *dictionary=owner.*Access(Dictionary{});
        auto *definition=new CParticleSystemDefinition;ConfigureDefinition(*definition);
        definition->*Access(DefinitionId{})=element->GetId();
        Collection live;(live.*Access(Init{}))(definition,0,1);
        CUtlReference<CParticleSystemDefinition> reference;reference.Set(definition);
        auto *tail=new CParticleSystemDefinition;ConfigureDefinition(*tail);
        tail->*Access(DefinitionId{})=DmObjectId_t{};
        dictionary->m_ParticleIdMap.AddToTail(nullptr);
        if(mode==3)dictionary->m_ParticleIdMap.AddToTail(definition);
        else dictionary->m_ParticleNameMap["replaceme"]=definition;
        dictionary->m_ParticleIdMap.AddToTail(tail);
        const int nameCount=dictionary->m_ParticleNameMap.GetNumStrings();
        dictionary->DestroyExistingElement(element);
        CHECK(!reference&&!live.m_pDef);
        CHECK(dictionary->m_ParticleIdMap.Count()==2&&dictionary->m_ParticleIdMap[0]==nullptr&&dictionary->m_ParticleIdMap[1]==tail);
        CHECK(dictionary->m_ParticleNameMap.GetNumStrings()==nameCount);
        if(mode!=3)CHECK(dictionary->m_ParticleNameMap["ReplaceMe"]==nullptr);
        dictionary->DestroyExistingElement(element);
        CHECK(dictionary->m_ParticleIdMap.Count()==2);
        element->SetName("unregistered");dictionary->DestroyExistingElement(element);
        CHECK(dictionary->m_ParticleNameMap.GetNumStrings()==nameCount);
        CleanupDMX(element);EndDMXContext(true);
    }
    puts("Native definition replacement: name/ID selection, wrong-type default, stable name slots and fast ID removal passed");
    return 0;
}
int TestDefinitionSchema()
{
    const auto *definitionFields=manager.GetParticleSystemDefinitionUnpackStructure();
    CHECK(definitionFields);
    for(int i=0;i<39;++i)
    {
        const auto &expected=nativeDefinitionFields[i];const auto &actual=definitionFields[i];
        CHECK(!strcmp(actual.m_pAttributeName,expected.name)&&!strcmp(actual.m_pDefaultString,expected.value));
        CHECK(actual.m_AttributeType==expected.type&&actual.m_nOffset==expected.offset&&actual.m_nSize==expected.size);
        CHECK(actual.m_nBitOffset==-1&&actual.m_BitfieldType==BITFIELD_TYPE_NONE&&!actual.m_nArrayLength&&!actual.m_pSub&&!actual.m_pTypeName);
        CHECK(expected.editor ? actual.m_pUserData&&!strcmp(static_cast<const char*>(actual.m_pUserData),expected.editor) : !actual.m_pUserData);
    }
    CHECK(!definitionFields[39].m_pAttributeName);
    for(int pass=0;pass<17;++pass)
    {
        BeginDMXContext();auto *input=CreateDmxElement("DmeParticleSystemDefinition");
        if(pass)for(const auto &field:nativeDefinitionFields)
        {
            switch(field.type)
            {
            case AT_INT:input->SetValue(field.name,pass*7-23);break;
            case AT_FLOAT:input->SetValue(field.name,pass*0.125f);break;
            case AT_BOOL:input->SetValue(field.name,bool(pass&1));break;
            case AT_STRING:input->SetValue(field.name,"test/custom");break;
            case AT_VECTOR3:input->SetValue(field.name,Vector(pass,pass+1,pass+2));break;
            case AT_COLOR:input->SetValue(field.name,Color(pass,pass+1,pass+2,pass+3));break;
            default:CHECK(false);
            }
        }
        CParticleSystemDefinition definition;
        input->UnpackIntoStructure(&definition,definitionFields);
        auto *output=CreateDmxElement("packed");output->AddAttributesFromStructure(&definition,definitionFields);
        CHECK(output->AttributeCount()==39);
        for(const auto &field:nativeDefinitionFields)
        {
            switch(field.type)
            {
            case AT_INT:CHECK(output->GetValue<int>(field.name)==(pass?pass*7-23:atoi(field.value)));break;
            case AT_FLOAT:CHECK(output->GetValue<float>(field.name)==(pass?pass*0.125f:float(atof(field.value))));break;
            case AT_BOOL:CHECK(output->GetValue<bool>(field.name)==(pass?bool(pass&1):atoi(field.value)!=0));break;
            case AT_STRING:CHECK(!strcmp(output->GetValueString(field.name),pass?"test/custom":field.value));break;
            case AT_VECTOR3:{float x,y,z;CHECK(sscanf(field.value,"%f %f %f",&x,&y,&z)==3);CHECK(output->GetValue<Vector>(field.name)==(pass?Vector(pass,pass+1,pass+2):Vector(x,y,z)));break;}
            case AT_COLOR:{int r,g,b,a;CHECK(sscanf(field.value,"%d %d %d %d",&r,&g,&b,&a)==4);CHECK(output->GetValue<Color>(field.name)==(pass?Color(pass,pass+1,pass+2,pass+3):Color(r,g,b,a)));break;}
            }
        }
        CleanupDMX(input);CleanupDMX(output);EndDMXContext(true);
    }
    puts("Native 39-field definition definitionFields: metadata, defaults and 16 complete DMX round trips passed");
    return 0;
}
class SizedContextProbe : public CParticleOperatorInstance
{
public:
    explicit SizedContextProbe(size_t size):bytes(size) {}
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    size_t GetRequiredContextBytes() const override {return bytes;}
private:size_t bytes;
};
int TestContextLayout()
{
    const size_t sizes[]={0,1,15,16,17,31,32,33,63,64,65,255,256,257};
    unsigned cases=0;
    for(int populated=0;populated<64;++populated)for(int seed=0;seed<14;++seed)
    {
        CParticleSystemDefinition def;
        CUtlVector<CParticleOperatorInstance*> *lists[]={&def.m_Operators,&def.m_Renderers,&def.m_Initializers,&def.m_Emitters,&def.m_ForceGenerators,&def.m_Constraints};
        CUtlVector<size_t> *offsets[]={&def.m_nOperatorsCtxOffsets,&def.m_nRenderersCtxOffsets,&def.m_nInitializersCtxOffsets,&def.m_nEmittersCtxOffsets,&def.m_nForceGeneratorsCtxOffsets,&def.m_nConstraintsCtxOffsets};
        for(int list=0;list<6;++list)if(populated&(1<<list))
            for(int index=0;index<5;++index)lists[list]->AddToTail(new SizedContextProbe(sizes[(seed+list+index)%14]));
        (def.*Access(SetupContext{}))();
        size_t end=0;
        for(int list=0;list<6;++list)
        {
            CHECK(offsets[list]->Count()==lists[list]->Count());
            for(int index=0;index<lists[list]->Count();++index)
            {
                const size_t offset=(*offsets[list])[index],bytes=sizes[(seed+list+index)%14];
                CHECK(offset==end&&offset%16==0);
                end=((offset+bytes+15)/16)*16;
                CHECK(offset+bytes<=end);
            }
        }
        CHECK(def.*Access(ContextSize{})==end);++cases;
    }
    printf("%u context layouts passed across all six operator lists and alignment boundaries\n",cases);
    return 0;
}
int TestDefaultQuery()
{
    CParticleSystemMgr owner;
    CHECK(!(owner.*Access(Dictionary{})));
    CHECK(owner.GetLastSimulationTime()==0&&owner.GetLastSimulationDuration()==0);
    CHECK(strcmp(owner.GetParticleAttributeName(0),"XYZ")==0);
    IParticleSystemQuery *query=owner.Query();
    CHECK(query&&query==manager.Query()&&!query->IsEditor());
    CHECK(query->Connect(nullptr)&&query->Init()==INIT_OK);
    CHECK(!query->QueryInterface("missing")&&!query->GetDependencies());
    CHECK(query->GetTier()==APP_SYSTEM_TIER_OTHER);
    query->Reconnect(nullptr,"missing");
    Color tint(1,2,3,4);query->GetLightingAtPoint(Vector(1,2,3),tint);
    CHECK(tint==Color(255,255,255,255));
    CBaseTrace trace;trace.startpos.Init(1,2,3);trace.endpos.Init(4,5,6);
    trace.contents=123;trace.allsolid=true;trace.startsolid=true;trace.fraction=0;
    query->TraceLine(trace.startpos,trace.endpos,0,nullptr,0,&trace);
    CHECK(trace.fraction==1&&trace.contents==123&&trace.allsolid&&trace.startsolid);
    CHECK(trace.startpos==Vector(1,2,3)&&trace.endpos==Vector(4,5,6));
    CHECK(!query->IsPointInSolid(Vector(1,2,3),-1));
    CHECK(query->GetPixelVisibility(nullptr,Vector(1,2,3),1)==0);
    CHECK(query->GetCurrentViewOrigin()==vec3_origin&&query->GetLocalPlayerPos()==vec3_origin);
    CHECK(query->GetActivityCount()==0&&!query->GetActivityNameFromIndex(0));
    CHECK(query->GetActivityNumber(nullptr,"missing")==-1);
    Vector points[17],relative[17];int indices[17];
    for(int count=0;count<=17;++count)
    {
        for(int i=0;i<17;++i){points[i].Init(1,2,3);relative[i].Init(4,5,6);indices[i]=99;}
        query->GetRandomPointsOnControllingObjectHitBox(nullptr,0,count,1,1,points,vec3_origin,relative,indices);
        for(int i=0;i<17;++i)
        {
            CHECK(points[i]==(i<count?vec3_origin:Vector(1,2,3)));
            CHECK(relative[i]==Vector(4,5,6)&&indices[i]==99);
        }
        query->GetClosestControllingObjectHitBox(nullptr,0,count,1,points,relative,indices);
        for(int i=0;i<17;++i)
        {
            CHECK(relative[i]==(i<count?vec3_origin:Vector(4,5,6)));
            CHECK(indices[i]==(i<count?0:99));
        }
        query->GetClosestControllingObjectHitBox(nullptr,0,count,1,points,nullptr,nullptr);
    }
    query->GetRandomPointsOnControllingObjectHitBox(nullptr,0,-1,1,1,nullptr,vec3_origin);
    RayTracingResult raysResult;FourRays rays;
    for(int i=0;i<4;++i) raysResult.HitIds[i]=123+i;
    query->TraceAgainstRayTraceEnv(0,rays,ReplicateX4(0),ReplicateX4(9),&raysResult,-1);
    for(int i=0;i<4;++i)
    {
        CHECK(SubFloat(raysResult.HitDistance,i)==1&&raysResult.HitIds[i]==123+i);
        CHECK(SubFloat(raysResult.surface_normal.x,i)==0&&SubFloat(raysResult.surface_normal.y,i)==0&&SubFloat(raysResult.surface_normal.z,i)==0);
    }
    query->PreSimulate();query->PostSimulate();query->Shutdown();query->Disconnect();
    puts("Production manager construction and native default query fallback behavior passed");
    return 0;
}
struct FirstFrame {using Type=void(CParticleCollection::*)();friend Type Access(FirstFrame);};
template struct MemberAccess<FirstFrame,&CParticleCollection::SimulateFirstFrame>;
struct InitialParticles {using Type=int CParticleSystemDefinition::*;friend Type Access(InitialParticles);};
template struct MemberAccess<InitialParticles,&CParticleSystemDefinition::m_nInitialParticles>;
class FirstFrameOperator:public CParticleOperatorInstance
{
public:
    bool before,enabled;int index;mutable int calls=0;
    FirstFrameOperator(int i,bool b,bool e):before(b),enabled(e),index(i){m_bStrengthFastPath=true;}
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    size_t GetRequiredContextBytes()const override{return 16;}
    bool ShouldRunBeforeEmitters()const override{return before;}
    bool ShouldRun(bool parent)const override{return enabled&&!parent;}
    void Operate(CParticleCollection *c,float strength,void *context)const override
    {
        if(strength!=1||context!=c->m_pOperatorContextData+index*16||c->OperatorRandomSampleOffset()!=index*17)std::abort();
        c->SetControlPoint(0,Vector(float(index+1),2,3));++calls;
    }
};
int TestFirstFrame()
{
    const int initialCounts[]={0,1,3,4,7};
    for(int initial: initialCounts)for(int mask=0;mask<16;++mask)
    {
        CParticleSystemDefinition definition;ConfigureDefinition(definition);
        definition.*Access(InitialParticles{})=initial;
        FirstFrameOperator *ops[4];
        for(int i=0;i<4;++i){ops[i]=new FirstFrameOperator(i,bool(mask&(1<<i)),i!=1);definition.m_Operators.AddToTail(ops[i]);}
        (definition.*Access(SetupContext{}))();
        Collection c;(c.*Access(Init{}))(&definition,0,7);
        c.SetControlPoint(0,Vector(9,8,7));
        (c.*Access(FirstFrame{}))();
        CHECK(c.m_nActiveParticles==MIN(initial,4));
        CHECK(c.m_nPaddedActiveParticles==(MIN(initial,4)+3)/4);
        CHECK(c.m_flDt==0&&c.m_flPrevSimTime==1.0e23f);
        CHECK(c.OperatorRandomSampleOffset()==68);
        Vector expected(9,8,7);
        for(int i=0;i<4;++i){CHECK(ops[i]->calls==int(bool(mask&(1<<i))&&i!=1));if(ops[i]->calls)expected=Vector(float(i+1),2,3);}
        CHECK(c.m_pCPInfo[0].m_ControlPoint.m_PrevPosition==expected);
    }
    puts("80 first-frame simulation fixtures passed: operator gating/context, history and initial counts");
    return 0;
}
struct ApplyKills {using Type=void(CParticleCollection::*)();friend Type Access(ApplyKills);};
template struct MemberAccess<ApplyKills,&CParticleCollection::ApplyKillList>;
struct KillCount {using Type=int CParticleCollection::*;friend Type Access(KillCount);};
template struct MemberAccess<KillCount,&CParticleCollection::m_nNumParticlesToKill>;
struct KillItems {using Type=KillListItem_t* CParticleCollection::*;friend Type Access(KillItems);};
template struct MemberAccess<KillItems,&CParticleCollection::m_pParticleKillList>;
struct CurrentTable {using Type=CParticleAttributeAddressTable CParticleCollection::*;friend Type Access(CurrentTable);};
template struct MemberAccess<CurrentTable,&CParticleCollection::m_ParticleAttributes>;
struct InitialTable {using Type=CParticleAttributeAddressTable CParticleCollection::*;friend Type Access(InitialTable);};
template struct MemberAccess<InitialTable,&CParticleCollection::m_ParticleInitialAttributes>;
struct PreviousTable {using Type=CParticleAttributeAddressTable CParticleCollection::*;friend Type Access(PreviousTable);};
template struct MemberAccess<PreviousTable,&CParticleCollection::m_PreviousFrameAttributes>;
struct PreviousMemory {using Type=unsigned char* CParticleCollection::*;friend Type Access(PreviousMemory);};
template struct MemberAccess<PreviousMemory,&CParticleCollection::m_pPreviousAttributeMemory>;
class OrderedRenderer:public CParticleOperatorInstance
{
public:
    explicit OrderedRenderer(bool ordered):ordered(ordered){}
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    bool IsOrderImportant()const override{return ordered;}
    bool ordered;
};
int TestKillCompaction()
{
    for(int ordered=0;ordered<2;++ordered)for(unsigned mask=0;mask<256;++mask)
    {
        CParticleSystemDefinition definition;ConfigureDefinition(definition);definition.m_nMaxParticles=8;
        definition.m_Renderers.AddToTail(new OrderedRenderer(bool(ordered)));
        (definition.*Access(SetupContext{}))();
        Collection c;(c.*Access(Init{}))(&definition,0,1);c.SetNActiveParticles(8);
        float values[3][8];
        CParticleAttributeAddressTable *tables[]={&(c.*Access(CurrentTable{})),&(c.*Access(InitialTable{})),&(c.*Access(PreviousTable{}))};
        for(int t=0;t<3;++t)
        {
            *tables[t]={};tables[t]->m_pAttributes[3]=values[t];tables[t]->m_nFloatStrides[3]=4;
            for(int i=0;i<8;++i)values[t][i]=float(t*100+i);
        }
        // Previous storage presence enables copying of its independent address table.
        c.*Access(PreviousMemory{})=static_cast<unsigned char*>(MemAlloc_AllocAligned(16,16));
        KillListItem_t kills[10]{};int count=0;
        for(int i=0;i<8;++i)if(mask&(1u<<i)){kills[count].nIndex=i;kills[count++].nFlags=7;}
        kills[count++].nIndex=12; // stale tail after a prior active-count reduction
        c.*Access(KillItems{})=kills;c.*Access(KillCount{})=count;
        (c.*Access(ApplyKills{}))();
        int survivors=0;for(int i=0;i<8;++i)if(!(mask&(1u<<i)))++survivors;
        CHECK(c.m_nActiveParticles==survivors&&c.m_nPaddedActiveParticles==(survivors+3)/4);
        CHECK((c.*Access(KillCount{}))==0);
        unsigned seen=0;int previous=-1;
        for(int i=0;i<survivors;++i)
        {
            const int id=int(values[0][i]);CHECK(id>=0&&id<8&&!(mask&(1u<<id))&&!(seen&(1u<<id)));
            seen|=1u<<id;CHECK(values[1][i]==100+id&&values[2][i]==200+id);
            if(ordered)CHECK(id>previous);previous=id;
        }
        CHECK(seen==((~mask)&255u));
        (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==survivors);
        c.*Access(KillItems{})=nullptr;
    }
    puts("512 kill-list compaction cases passed for ordered/unordered current, initial and previous attributes");
    return 0;
}
class ParentDeathEmitter:public CParticleOperatorInstance
{
public:
    explicit ParentDeathEmitter(bool enabled):enabled(enabled){m_bStrengthFastPath=true;}
    bool enabled;mutable int calls=0;mutable bool valid=true;
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    bool ShouldRun(bool parent)const override{return parent&&enabled;}
    KillListItem_t *ReadParent(CParticleCollection *c,int &count)const{return GetParentKillList(c,count);}
    uint32 Emit(CParticleCollection *c,float strength,void*)const override
    {
        int count=-1;auto *list=GetParentKillList(c,count);++calls;
        valid=valid&&strength==1&&count==2&&list&&list[0].nIndex==1&&list[1].nIndex==3;
        valid=valid&&list[0].nFlags==5&&list[1].nFlags==9&&c->m_pParent->m_nActiveParticles==4;
        auto &table=c->m_pParent->*Access(CurrentTable{});
        for(int i=0;i<4;++i)valid=valid&&table.m_pAttributes[3][i]==float(10+i);
        c->SetNActiveParticles(c->m_nActiveParticles+1);
        return 0;
    }
};
int TestParentDeathEmission()
{
    CParticleSystemDefinition parentDefinition,childDefinitions[2];ConfigureDefinition(parentDefinition);
    ParentDeathEmitter *emitters[2];
    for(int i=0;i<2;++i)
    {
        ConfigureDefinition(childDefinitions[i]);emitters[i]=new ParentDeathEmitter(i==0);
        childDefinitions[i].m_Emitters.AddToTail(emitters[i]);(childDefinitions[i].*Access(SetupContext{}))();
    }
    Collection parent;(parent.*Access(Init{}))(&parentDefinition,0,1);parent.SetNActiveParticles(4);
    int absentCount=9;CHECK(!emitters[0]->ReadParent(&parent,absentCount)&&absentCount==0);
    float values[]={10,11,12,13};auto &table=parent.*Access(CurrentTable{});
    table={};table.m_pAttributes[3]=values;table.m_nFloatStrides[3]=4;
    for(int i=0;i<2;++i)
    {
        auto *child=new Collection;(child->*Access(Init{}))(&childDefinitions[i],0,1);
        child->m_pParent=&parent;parent.m_Children.AddToTail(child);
    }
    KillListItem_t kills[4]{};kills[0].nIndex=1;kills[0].nFlags=5;kills[1].nIndex=3;kills[1].nFlags=9;kills[2].nIndex=12;
    parent.*Access(KillItems{})=kills;parent.*Access(KillCount{})=3;
    (parent.*Access(ApplyKills{}))();
    CHECK(emitters[0]->calls==1&&emitters[0]->valid&&emitters[1]->calls==0);
    CHECK(parent.m_nActiveParticles==2&&values[0]==10&&values[1]==12);
    CHECK(parent.m_Children.m_pHead->m_nActiveParticles==1&&parent.m_Children.m_pHead->m_pNext->m_nActiveParticles==0);
    (parent.*Access(ApplyKills{}))();CHECK(emitters[0]->calls==1);
    parent.*Access(KillItems{})=nullptr;
    puts("Child emission observes trimmed parent kill list and unchanged particle data before compaction");
    return 0;
}
struct AttachKills {using Type=void(CParticleSystemMgr::*)(CParticleCollection*);friend Type Access(AttachKills);};
template struct MemberAccess<AttachKills,&CParticleSystemMgr::AttachKillList>;
struct DetachKills {using Type=void(CParticleSystemMgr::*)(CParticleCollection*);friend Type Access(DetachKills);};
template struct MemberAccess<DetachKills,&CParticleSystemMgr::DetachKillList>;
int TestKillListPool()
{
    Collection owners[16];KillListItem_t *buffers[16];
    for(int i=0;i<16;++i)
    {
        owners[i].*Access(KillCount{})=7;
        (manager.*Access(AttachKills{}))(&owners[i]);buffers[i]=owners[i].*Access(KillItems{});
        CHECK(buffers[i]&&(owners[i].*Access(KillCount{}))==7);
        for(int j=0;j<i;++j)CHECK(buffers[i]!=buffers[j]);
    }
    for(auto &owner:owners)(manager.*Access(DetachKills{}))(&owner);
    std::atomic<int> inUse[16]{};std::atomic<int> completed{0};std::vector<std::thread> threads;
    for(int worker=0;worker<32;++worker)threads.emplace_back([&,worker]
    {
        Collection c;
        for(int iteration=0;iteration<64;++iteration)
        {
            (manager.*Access(AttachKills{}))(&c);auto *buffer=c.*Access(KillItems{});
            int slot=0;while(slot<16&&buffers[slot]!=buffer)++slot;
            if(slot==16||inUse[slot].exchange(1)!=0)std::abort();
            buffer[0].nIndex=worker;buffer[MAX_PARTICLES_IN_A_SYSTEM-1].nIndex=iteration;
            std::this_thread::yield();
            if(buffer[0].nIndex!=unsigned(worker)||buffer[MAX_PARTICLES_IN_A_SYSTEM-1].nIndex!=unsigned(iteration))std::abort();
            inUse[slot].store(0);(manager.*Access(DetachKills{}))(&c);
            if(c.*Access(KillItems{}))std::abort();++completed;
        }
    });
    for(auto &thread:threads)thread.join();CHECK(completed==2048);
    Collection foreign;KillListItem_t external[1]{};foreign.*Access(KillItems{})=external;
    (manager.*Access(DetachKills{}))(&foreign);CHECK((foreign.*Access(KillItems{}))==external);
    foreign.*Access(KillItems{})=nullptr;(manager.*Access(DetachKills{}))(&foreign);
    puts("Kill-list pool: 16 unique buffers, 2048 concurrent leases, reuse and foreign-pointer handling passed");
    return 0;
}
struct TailLength {using Type=float CParticleSystemDefinition::*;friend Type Access(TailLength);};
template struct MemberAccess<TailLength,&CParticleSystemDefinition::m_flMaxTailLength>;
struct BoxMin {using Type=Vector CParticleSystemDefinition::*;friend Type Access(BoxMin);};
template struct MemberAccess<BoxMin,&CParticleSystemDefinition::m_BoundingBoxMin>;
struct BoxMax {using Type=Vector CParticleSystemDefinition::*;friend Type Access(BoxMax);};
template struct MemberAccess<BoxMax,&CParticleSystemDefinition::m_BoundingBoxMax>;
struct Center {using Type=Vector CParticleCollection::*;friend Type Access(Center);};
template struct MemberAccess<Center,&CParticleCollection::m_Center>;
struct BoundsValid {using Type=bool CParticleCollection::*;friend Type Access(BoundsValid);};
template struct MemberAccess<BoundsValid,&CParticleCollection::m_bBoundsValid>;
int TestParticleBounds()
{
    const float displacements[]={0,0.0002f,1,10};
    const float trails[]={0.5f,5};
    for(int count=0;count<=9;++count)for(int tails=0;tails<2;++tails)for(int zeroDt=0;zeroDt<2;++zeroDt)
    for(float displacement:displacements)for(float trailLength:trails)
    {
        CParticleSystemDefinition definition;ConfigureDefinition(definition);definition.m_nMaxParticles=12;
        definition.*Access(TailLength{})=tails?2.0f:0;
        definition.*Access(BoxMin{})=Vector(-1,-2,-3);definition.*Access(BoxMax{})=Vector(4,5,6);
        Collection c;(c.*Access(Init{}))(&definition,0,1);c.SetNActiveParticles(count);c.m_flDt=zeroDt?0:0.5f;
        float positions[36]{},previous[36]{},trail[12]{};
        auto &table=c.*Access(CurrentTable{});table={};
        table.m_pAttributes[0]=positions;table.m_nFloatStrides[0]=12;
        table.m_pAttributes[2]=previous;table.m_nFloatStrides[2]=12;
        table.m_pAttributes[10]=trail;table.m_nFloatStrides[10]=4;
        Vector expectedMin(FLT_MAX,FLT_MAX,FLT_MAX),expectedMax(-FLT_MAX,-FLT_MAX,-FLT_MAX),sum(0,0,0);
        for(int i=0;i<count;++i)
        {
            int offset=(i/4)*12+i%4;Vector point(float(i*3-10),float(2-i),float(i%3));
            for(int axis=0;axis<3;++axis)positions[offset+axis*4]=previous[offset+axis*4]=point[axis];
            previous[offset]+=displacement;trail[i]=trailLength;
            const float actual=previous[offset]-point.x;
            const float safe=MAX(0.001f,actual);
            const float direction=i<(count&~3)?actual/safe:(actual>0?1.0f:0.0f);
            const float distance=MIN(2.0f,safe*trailLength*(zeroDt?1.0f:2.0f));
            const Vector endpoint=point+Vector(tails?direction*distance:0,0,0);
            for(int axis=0;axis<3;++axis){expectedMin[axis]=MIN(expectedMin[axis],point[axis]);expectedMax[axis]=MAX(expectedMax[axis],endpoint[axis]);}
            sum+=point;if(tails)sum+=endpoint;
        }
        c.RecomputeBounds();Vector minimum,maximum;c.GetBounds(&minimum,&maximum);
        CHECK((c.*Access(BoundsValid{}))==bool(count));
        if(count)
        {
            expectedMin+=Vector(-1,-2,-3);expectedMax+=Vector(4,5,6);sum/=float(count*(tails?2:1));
            CHECK((minimum-expectedMin).Length()<0.0001f&&(maximum-expectedMax).Length()<0.0001f);
            CHECK(((c.*Access(Center{}))-sum).Length()<0.0001f);
        }
        else CHECK(minimum==expectedMin&&maximum==expectedMax&&(c.*Access(Center{}))==vec3_origin);
    }
    puts("320 particle bounds cases passed: empty, block/remainder counts, stationary/tiny/capped tails, zero dt, expansion and center");
    return 0;
}
struct SimUpdated {using Type=int CParticleSystemDefinition::*;friend Type Access(SimUpdated);};
template struct MemberAccess<SimUpdated,&CParticleSystemDefinition::m_nPerParticleUpdatedAttributeMask>;
class SimulationProbe:public CParticleOperatorInstance
{
public:
    char kind;std::vector<char> *events;
    SimulationProbe(char kind,std::vector<char> *events):kind(kind),events(events){m_bStrengthFastPath=true;}
    uint32 GetWrittenAttributes()const override{return 8;}
    uint32 GetReadAttributes()const override{return 8;}
    size_t GetRequiredContextBytes()const override{return 16;}
    bool ShouldRunBeforeEmitters()const override{return kind=='B';}
    void Operate(CParticleCollection *c,float strength,void*)const override
    {
        if(strength!=1||c->OperatorRandomSampleOffset()!=0)std::abort();
        events->push_back(kind);
        if(c->m_nActiveParticles)*c->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_RADIUS,0)+=1;
    }
    uint32 Emit(CParticleCollection*,float,void*)const override{events->push_back('E');return 0;}
    void PostSimulate(CParticleCollection*,void*)const override{events->push_back('R');}
};
// Exercise death emission through Simulate, including the shared parent/child
// kill buffer and bounds of particles emitted during the parent update.
class SimulationKillProbe:public CParticleOperatorInstance
{
public:
    mutable int calls=0;
    SimulationKillProbe(){m_bStrengthFastPath=true;}
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    void Operate(CParticleCollection *c,float,void*)const override
    {
        ++calls;
        auto *items=c->*Access(KillItems{});
        if(!items)std::abort();
        items[0].nIndex=1;items[0].nFlags=5;
        items[1].nIndex=3;items[1].nFlags=9;
        c->*Access(KillCount{})=2;
    }
};
class ChildSimulationProbe:public CParticleOperatorInstance
{
public:
    mutable int calls=0;mutable bool valid=true;
    ChildSimulationProbe(){m_bStrengthFastPath=true;}
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    void Operate(CParticleCollection *c,float,void*)const override
    {
        ++calls;
        valid=valid&&(c->*Access(KillItems{}))&&
            (c->*Access(KillItems{}))==(c->m_pParent->*Access(KillItems{}))&&
            (c->*Access(KillCount{}))==0&&c->m_pParent->m_nActiveParticles==2;
    }
};
int TestSimulationChildren()
{
    CParticleSystemDefinition parentDef,childDef;
    BeginDMXContext();auto *defaults=CreateDmxElement("DmeParticleSystemDefinition");
    const auto *fields=manager.GetParticleSystemDefinitionUnpackStructure();
    defaults->UnpackIntoStructure(&parentDef,fields);defaults->UnpackIntoStructure(&childDef,fields);
    CleanupDMX(defaults);EndDMXContext(true);
    ConfigureDefinition(parentDef);ConfigureDefinition(childDef);
    auto *kill=new SimulationKillProbe;
    auto *emitter=new ParentDeathEmitter(true);
    auto *childProbe=new ChildSimulationProbe;
    parentDef.m_Operators.AddToTail(kill);
    childDef.m_Emitters.AddToTail(emitter);childDef.m_Operators.AddToTail(childProbe);
    (parentDef.*Access(SetupContext{}))();(childDef.*Access(SetupContext{}))();
    Collection parent;(parent.*Access(Init{}))(&parentDef,0,1);
    parent.Simulate(0);parent.SetNActiveParticles(4);
    float radii[]={10,11,12,13};
    auto &table=parent.*Access(CurrentTable{});
    table.m_pAttributes[3]=radii;table.m_nFloatStrides[3]=4;
    auto *child=new Collection;(child->*Access(Init{}))(&childDef,0,1);
    child->Simulate(0);child->m_pParent=&parent;parent.m_Children.AddToTail(child);
    // Constant positions differ so omitting child bounds is observable.
    float *position=child->*Access(Constants{});
    for(int lane=0;lane<4;++lane){position[lane]=100;position[4+lane]=-50;position[8+lane]=25;}
    parent.Simulate(0.05f);
    CHECK(kill->calls==1&&emitter->calls==1&&emitter->valid);
    CHECK(parent.m_nActiveParticles==2&&radii[0]==10&&radii[1]==12);
    CHECK(child->m_nActiveParticles==1&&childProbe->calls==1&&childProbe->valid);
    CHECK(fabs(parent.m_flCurTime-0.05f)<1e-6f&&fabs(child->m_flCurTime-0.05f)<1e-6f);
    CHECK(!(parent.*Access(KillItems{}))&&!(child->*Access(KillItems{})));
    CHECK((parent.*Access(KillCount{}))==0&&(child->*Access(KillCount{}))==0);
    Vector parentMin,parentMax,childMin,childMax;
    parent.GetBounds(&parentMin,&parentMax);child->GetBounds(&childMin,&childMax);
    CHECK((parent.*Access(BoundsValid{}))&&(child->*Access(BoundsValid{})));
    for(int axis=0;axis<3;++axis)CHECK(parentMin[axis]<=childMin[axis]&&parentMax[axis]>=childMax[axis]);
    CHECK(parentMax.x>=100&&parentMin.y<=-50&&parentMax.z>=25);
    puts("Simulation integrates parent death emission, child update, shared kill storage and child bounds");
    return 0;
}
class MovementForceProbe : public CParticleOperatorInstance
{
public:
    explicit MovementForceProbe(bool enabled):enabled(enabled){m_bStrengthFastPath=true;}
    bool enabled;mutable int calls=0;mutable bool valid=true;
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    size_t GetRequiredContextBytes()const override{return 4;}
    bool ShouldRun(bool)const override{return enabled;}
    void AddForces(FourVectors *forces,CParticleCollection *c,int blocks,float strength,void *context)const override
    {
        ++calls;valid=valid&&blocks==c->m_nPaddedActiveParticles&&strength==1&&context==c->m_pOperatorContextData+c->m_pDef->m_nForceGeneratorsCtxOffsets[0];
        for(int i=0;i<blocks;++i){forces[i].x=AddSIMD(forces[i].x,ReplicateX4(2));forces[i].y=AddSIMD(forces[i].y,ReplicateX4(-3));forces[i].z=AddSIMD(forces[i].z,ReplicateX4(4));}
    }
};
class MovementConstraintProbe : public CParticleOperatorInstance
{
public:
    MovementConstraintProbe(int id,bool changes,std::vector<int> *events):id(id),changes(changes),events(events){m_bStrengthFastPath=true;}
    int id;bool changes;std::vector<int> *events;mutable bool valid=true;
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    size_t GetRequiredContextBytes()const override{return 4;}
    bool ShouldRun(bool)const override{return id!=2;}
    bool IsFinalConstaint()const override{return id==3;}
    void SetupConstraintPerFrameData(CParticleCollection *c,void *context)const override
    {events->push_back(10+id);valid=valid&&context==c->m_pOperatorContextData+c->m_pDef->m_nConstraintsCtxOffsets[id];}
    bool EnforceConstraint(int first,int blocks,CParticleCollection *c,void *context,int validParticles)const override
    {
        events->push_back(id);valid=valid&&first==0&&blocks==c->m_nPaddedActiveParticles&&validParticles==c->m_nActiveParticles&&context==c->m_pOperatorContextData+c->m_pDef->m_nConstraintsCtxOffsets[id];
        return changes;
    }
};










int TestPathConstraint()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticlePathConstraint(owner);RegisterParticleMovementOperator(owner);
    const float starts[]={100,2,4,4,4,-2},middles[]={-1,2,2,-1,4,-1},ends[]={-1,2,1,1,-1,-1};
    for(int mode=0;mode<6;++mode)for(float travel:{-1.0f,.5f,10.0f})for(float minimum:{0.0f,1.0f})
    for(int pattern=0;pattern<4;++pattern)for(int first:{0,1})for(int constant=0;constant<2;++constant)for(int curved=0;curved<2;++curved)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("path_constraint_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Constrain distance to path between two control points");
        if(mode){entry->SetValue("maximum distance",starts[mode]);entry->SetValue("maximum distance middle",middles[mode]);entry->SetValue("maximum distance end",ends[mode]);}
        if(travel!=10)entry->SetValue("travel time",travel);if(minimum)entry->SetValue("minimum distance",minimum);
        if(mode)entry->SetValue("end control point number",2);
        if(curved){entry->SetValue("random bulge",.5f);entry->SetValue("bulge control 0=random 1=orientation of start pnt 2=orientation of end point",1);}
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        if(!constant)definition->*Access(SimUpdated{})|=0x100;
        CHECK(definition->m_Constraints.Count()==1);auto *op=definition->m_Constraints[0];
        CHECK(op->GetWrittenAttributes()==1&&op->GetReadAttributes()==0x101&&op->GetReadControlPointMask()==uint64(mode?5:1));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(9);c.m_flDt=c.m_flPreviousDt=.125f;c.m_flCurTime=1;
            c.SetControlPoint(0,Vector(0,0,0));if(mode)c.SetControlPoint(2,Vector(8,0,0));
            c.m_pCPInfo[0].m_ControlPoint.m_ForwardVector=Vector(0,1,0);
            Vector p0(0,0,0),p1=mode?Vector(8,0,0):Vector(0,0,0),pm=(p1-p0)*.5f+p0;
            if(curved&&mode)pm.y=4;
            const float inverseTime=float(1.0/(double(travel)<=.001?.001:double(travel)));
            const float middle=middles[mode]>=0?middles[mode]:starts[mode],end=ends[mode]>=0?ends[mode]:middle;
            const bool fixed=middle==starts[mode]&&end==starts[mode];
            const float largest=MAX(starts[mode],MAX(middle,end));
            Vector original[16],center[16],expected[16];float t[16],squared[16];
            for(int i=0;i<16;++i)
            {
                const float ages[]={-.25f,0,.25f,.5f,.75f,1,2,.125f};
                float created=constant?.75f:1-ages[i%8];
                *c.GetFloatAttributePtrForWrite(8,i)=created;
                t[i]=MIN(1.0f,(1-created)*inverseTime);
                Vector a=(pm-p0)*t[i]+p0,b=(p1-pm)*t[i]+pm;center[i]=(b-a)*t[i]+a;
                float distance=pattern==0?fabs(largest)+2:(pattern==1?(i/4==1?fabs(largest)+2:fabs(largest)*.75f):
                    (pattern==2?(i/4==0?fabs(largest)+2:fabs(largest)*.5f):(i%4==0?0:.25f*float(i%4))));
                original[i]=center[i]+Vector(0,0,distance);
                for(int axis=0;axis<3;++axis){c.GetFloatAttributePtrForWrite(0,i)[axis*4]=original[i][axis];c.GetFloatAttributePtrForWrite(2,i)[axis*4]=original[i][axis];}
                Vector d=original[i]-center[i];squared[i]=(d.y*d.y+d.x*d.x)+d.z*d.z;
            }
            auto predict=[&](int begin,int blocks)
            {
                for(int i=0;i<16;++i)expected[i]=original[i];
                float radius[4]={largest,largest,largest,largest};bool changed=false;
                for(int block=begin;block<begin+blocks;++block)
                {
                    bool outside=false;for(int lane=0;lane<4;++lane)outside|=largest*largest<squared[block*4+lane];
                    bool interpolate=!fixed&&!outside;
                    for(int lane=0;lane<4;++lane)
                    {
                        int i=block*4+lane;
                        if(interpolate){float a=t[i]*(middle-starts[mode])+starts[mode],b=t[i]*(end-middle)+middle;radius[lane]=(b-a)*t[i]+a;}
                        bool far=(interpolate?radius[lane]*radius[lane]:largest*largest)<squared[i],near=squared[i]<minimum*minimum;
                        if(!far&&!near)continue;changed=true;
                        float inverse=SubFloat(ReciprocalSqrtSIMD(ReplicateX4(squared[i])),0);Vector d=original[i]-center[i];
                        for(int axis=0;axis<3;++axis)expected[i][axis]=(d[axis]*inverse)*(near?minimum:radius[lane])+center[i][axis];
                    }
                }
                return changed;
            };
            CHECK(!op->EnforceConstraint(first,0,&c,nullptr,1));
            const bool changed=predict(first,3-first);
            CHECK(op->EnforceConstraint(first,3-first,&c,nullptr,1)==changed);
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {
                float actual=c.GetFloatAttributePtr(0,i)[axis*4],value=expected[i][axis];
                CHECK((std::isnan(actual)&&std::isnan(value))||fabs(actual-value)<1e-4f*MAX(1.0f,fabs(value)));
                CHECK(c.GetFloatAttributePtr(2,i)[axis*4]==original[i][axis]);
                c.GetFloatAttributePtrForWrite(0,i)[axis*4]=original[i][axis];
            }
            predict(0,3);definition->m_Operators[0]->Operate(&c,1,nullptr);
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {
                float actual=c.GetFloatAttributePtr(0,i)[axis*4],value=expected[i][axis];
                CHECK((std::isnan(actual)&&std::isnan(value))||fabs(actual-value)<1e-4f*MAX(1.0f,fabs(value)));
                CHECK(c.GetFloatAttributePtr(2,i)[axis*4]==original[i][axis]);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    // A block that bypasses interpolation reuses the previous per-lane radius.
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("path_radius_carry");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Constrain distance to path between two control points");
        entry->SetValue("maximum distance",4.0f);entry->SetValue("maximum distance middle",2.0f);entry->SetValue("maximum distance end",1.0f);entry->SetValue("travel time",1.0f);
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->*Access(SimUpdated{})|=0x100;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(8);c.m_flCurTime=1;c.m_flDt=0;c.SetControlPoint(0,Vector(0,0,0));
            for(int i=0;i<8;++i){*c.GetFloatAttributePtrForWrite(8,i)=1-(i%4+1)*.25f;for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(0,i)[a*4]=a==2?(i<4?3.5f:10.0f):0;}
            CHECK(definition->m_Constraints[0]->EnforceConstraint(0,2,&c,nullptr,8));
            const float radius[]={3.0625f,2.25f,1.5625f,1.0f};
            for(int i=0;i<8;++i)CHECK(fabs(c.GetFloatAttributePtr(0,i)[8]-radius[i%4])<1e-5f);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("1152 path-constraint cases with movement and a fixed block-radius carry regression passed");return 0;
}

int TestDistanceConstraint()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleDistanceConstraint(owner);RegisterParticleMovementOperator(owner);
    const float minima[]={0,1,4,2,-2,0,-4},maxima[]={100,4,1,2,-4,0,2};
    for(int mode=0;mode<7;++mode)for(int cp:{0,2})for(int global=0;global<2;++global)
    for(int orientation=0;orientation<2;++orientation)for(int offsetMode=0;offsetMode<2;++offsetMode)for(int range=0;range<3;++range)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("distance_constraint_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Constrain distance to control point");
        const float minimum=minima[mode],maximum=maxima[mode];const Vector offset=offsetMode?Vector(1,-2,.5f):Vector(0,0,0);
        if(mode){entry->SetValue("minimum distance",minimum);entry->SetValue("maximum distance",maximum);}
        if(cp)entry->SetValue("control point number",cp);if(global)entry->SetValue("global center point",true);if(offsetMode)entry->SetValue("offset of center",offset);
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Constraints.Count()==1);
        auto *op=definition->m_Constraints[0];CHECK(op->GetWrittenAttributes()==1&&op->GetReadAttributes()==1&&op->GetReadControlPointMask()==(uint64(1)<<cp));
        CHECK(!op->IsFinalConstaint()&&op->GetRequiredContextBytes()==0);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(9);c.m_flDt=c.m_flPreviousDt=.125f;c.m_flCurTime=.5f;
            const Vector cpPosition(4,-3,2),right=orientation?Vector(0,1,0):Vector(1,0,0);
            const Vector forward=orientation?Vector(0,0,1):Vector(0,1,0),up=orientation?Vector(1,0,0):Vector(0,0,1);
            c.SetControlPoint(0,Vector(99,99,99));c.SetControlPoint(cp,cpPosition);c.SetControlPointOrientation(cp,forward,right,up);
            const Vector center=global?offset:((offset.x*right+offset.y*forward)+offset.z*up)+cpPosition;
            Vector deltas[]={Vector(0,0,0),Vector(1,0,0),Vector(0,2,0),Vector(0,0,4),Vector(-6,0,0),Vector(200,0,0),Vector(1,-2,3),Vector(.0001f,0,0)};
            Vector original[16],projected[16];bool corrected[16]={};
            for(int i=0;i<16;++i)
            {
                original[i]=projected[i]=center+deltas[i%8];
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=original[i][a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=original[i][a];}
                const Vector delta=original[i]-center;const float squared=(delta.y*delta.y+delta.x*delta.x)+delta.z*delta.z;
                const bool near=squared<minimum*minimum,far=maximum*maximum<squared;
                if(near||far)
                {
                    corrected[i]=true;
                    float estimate=SubFloat(ReciprocalSqrtEstSaturateSIMD(ReplicateX4(squared)),0);
                    float inverse=((3.0f-(estimate*estimate)*squared)*estimate)*.5f;
                    const float radius=near?minimum:maximum;
                    for(int a=0;a<3;++a)projected[i][a]=(delta[a]*inverse)*radius+center[a];
                }
            }
            const int first=range==2?1:0,blocks=range==0?0:(range==1?3:2);
            bool changed=false;for(int i=first*4;i<(first+blocks)*4;++i)changed|=corrected[i];
            CHECK(op->EnforceConstraint(first,blocks,&c,nullptr,1)==changed);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                const float expected=i>=first*4&&i<(first+blocks)*4?projected[i][a]:original[i][a];
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected)<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==original[i][a]);
                c.GetFloatAttributePtrForWrite(0,i)[a*4]=original[i][a];
            }
            definition->m_Operators[0]->Operate(&c,1,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-(i<12?projected[i][a]:original[i][a]))<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==original[i][a]);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("336 distance constraint cases passed: center transforms, signed/reversed/equal limits, exact/zero distance, block ranges and movement integration");return 0;
}

int TestBoxConstraint()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleBoxConstraint(owner);RegisterParticlePlaneConstraint(owner);RegisterParticleMovementOperator(owner);
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for(int mode=0;mode<6;++mode)for(int profile=0;profile<3;++profile)for(int first:{0,1})
    for(int blocks:{0,1,2})for(int valid:{1,4,9})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("box_constraint_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Constrain particles to a box");
        Vector low(0,0,0),high(0,0,0);
        if(mode==1){low=Vector(-2,-3,-4);high=Vector(2,3,4);}
        if(mode==2){low=Vector(3,2,1);high=Vector(-3,-2,-1);}
        if(mode==3){low=high=Vector(1,-2,3);}
        if(mode==4){low=Vector(-inf,nan,-1);high=Vector(inf,2,nan);}
        if(mode==5){low=Vector(-0.0f,0.0f,-0.0f);high=Vector(0.0f,-0.0f,-0.0f);}
        if(mode){entry->SetValue("min coords",low);entry->SetValue("max coords",high);}
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Constraints.Count()==1);
        auto *op=definition->m_Constraints[0];CHECK(op->GetWrittenAttributes()==1&&op->GetReadAttributes()==1&&op->GetReadControlPointMask()==0);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(9);
            Vector original[16],expected[16];bool changed=false;
            const float special[]={nan,inf,-inf,-0.0f,0.0f,1,-2,3};
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float value=profile==0?float(i-a*2)-4:(profile==1?0.0f:special[(i+a)%8]);
                original[i][a]=expected[i][a]=value;
                c.GetFloatAttributePtrForWrite(0,i)[a*4]=value;c.GetFloatAttributePtrForWrite(2,i)[a*4]=value;
                if(i>=first*4&&i<(first+blocks)*4)
                {
                    // Explicit comparisons preserve the native second-operand choice
                    // for unordered/equal comparisons, including signed zeros.
                    float result=value>low[a]?value:low[a];result=result<high[a]?result:high[a];
                    expected[i][a]=result;changed|=value!=result;
                }
            }
            CHECK(op->EnforceConstraint(first,blocks,&c,nullptr,valid)==changed);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float actual=c.GetFloatAttributePtr(0,i)[a*4];
                CHECK((std::isnan(actual)&&std::isnan(expected[i][a]))||memcmp(&actual,&expected[i][a],sizeof(float))==0);
                float previous=c.GetFloatAttributePtr(2,i)[a*4];
                CHECK(memcmp(&previous,&original[i][a],sizeof(float))==0);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    for(int count:{0,1,5,9})for(int passes:{0,1,3})for(int order=0;order<2;++order)for(int conflict=0;conflict<2;++conflict)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("box_plane_movement");root->SetValue("max_particles",16);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");movement->SetValue("max constraint passes",passes);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *box=CreateDmxElement("DmeParticleOperator");box->SetValue("functionName","Constrain particles to a box");
        box->SetValue("min coords",Vector(-2,-2,-2));box->SetValue("max coords",Vector(2,2,conflict?.5f:2.0f));
        auto *plane=CreateDmxElement("DmeParticleOperator");plane->SetValue("functionName","Prevent passing through a plane");
        plane->SetValue("global origin",true);plane->SetValue("global normal",true);
        auto &constraints=root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>();constraints.AddToTail(order?plane:box);constraints.AddToTail(order?box:plane);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=c.m_flPreviousDt=.125f;
            for(int i=0;i<16;++i){*c.GetFloatAttributePtrForWrite(3,i)=1;for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=a==2?-1.0f:3.0f;c.GetFloatAttributePtrForWrite(2,i)[a*4]=a==2?-1.0f:3.0f;}}
            definition->m_Operators[0]->Operate(&c,1,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                const float original=a==2?-1.0f:3.0f;
                const float corrected=a==2?(conflict&&order?.5f:1.0f):2.0f;
                const float expected=passes&&i<((count+3)/4)*4?corrected:original;
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected)<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==original);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("324 box cases and 48 combined box/plane movement cases passed: bounds, block ranges, NaNs/infinities/signed zero, change reporting and constraint passes");return 0;
}

int TestPlanarConstraint()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticlePlaneConstraint(owner);RegisterParticleMovementOperator(owner);
    for(int cp:{0,2})for(int normalMode=0;normalMode<4;++normalMode)for(int flags=0;flags<4;++flags)
    for(int orientation=0;orientation<2;++orientation)for(int radiusConstant=0;radiusConstant<2;++radiusConstant)
    for(int range=0;range<3;++range)for(int offsetMode=0;offsetMode<2;++offsetMode)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("plane_constraint_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Prevent passing through a plane");
        const Vector normal=normalMode==0?Vector(0,0,1):(normalMode==1?Vector(0,0,3):(normalMode==2?Vector(1,-2,3):Vector(0,0,0)));
        const Vector offset=offsetMode?Vector(1,-2,.5f):Vector(0,0,0);
        if(cp)entry->SetValue("control point number",cp);if(normalMode)entry->SetValue("plane normal",normal);
        if(offsetMode)entry->SetValue("plane point",offset);
        if(flags&1)entry->SetValue("global origin",true);if(flags&2)entry->SetValue("global normal",true);
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");movement->SetValue("max constraint passes",1);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        if(!radiusConstant)definition->*Access(SimUpdated{})|=8;
        CHECK(definition->m_Constraints.Count()==1);auto *op=definition->m_Constraints[0];
        CHECK(op->GetReadAttributes()==9&&op->GetWrittenAttributes()==1&&op->GetReadControlPointMask()==(uint64(1)<<cp));
        CHECK(op->GetRequiredContextBytes()==0&&!op->IsFinalConstaint());
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(9);c.m_flDt=c.m_flPreviousDt=.125f;c.m_flCurTime=.5f;
            const Vector center(4,-3,2),right=orientation?Vector(0,1,0):Vector(1,0,0);
            const Vector forward=orientation?Vector(0,0,1):Vector(0,1,0),up=orientation?Vector(1,0,0):Vector(0,0,1);
            c.SetControlPoint(0,Vector(99,99,99));c.SetControlPoint(cp,center);c.SetControlPointOrientation(cp,forward,right,up);
            Vector axis=(flags&2)?normal:(normal.x*right+normal.y*forward)+normal.z*up;
            const float length=(axis.y*axis.y+axis.x*axis.x)+axis.z*axis.z;
            if(length>0)axis*=SubFloat(ReciprocalSqrtSIMD(ReplicateX4(length)),0);
            const Vector point=(flags&1)?offset:center+((offset.x*right+offset.y*forward)+offset.z*up);
            Vector original[16],projected[16];float radii[16];bool shouldChange[16]={};
            for(int i=0;i<16;++i)
            {
                original[i]=point+Vector(float(i%4)-1,float(i%3)-1,float(i)-6);projected[i]=original[i];
                radii[i]=radiusConstant?1.0f:float(i%4)*.25f-.25f;
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=original[i][a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=original[i][a];}
                *c.GetFloatAttributePtrForWrite(3,i)=radii[i];
                if(length>0)
                {
                    Vector d=original[i]-point;float distance=((d.y*axis.y+d.x*axis.x)+d.z*axis.z)-radii[i];
                    if(distance<0){shouldChange[i]=true;projected[i]=original[i]-axis*distance;}
                }
            }
            const int first=range==2?1:0,blocks=range==0?0:(range==1?3:2);
            bool expectedChanged=false;for(int i=first*4;i<(first+blocks)*4;++i)expectedChanged|=shouldChange[i];
            CHECK(op->EnforceConstraint(first,blocks,&c,nullptr,1)==expectedChanged);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float expected=(i>=first*4&&i<(first+blocks)*4)?projected[i][a]:original[i][a];
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected)<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==original[i][a]);
                c.GetFloatAttributePtrForWrite(0,i)[a*4]=original[i][a];
            }
            definition->m_Operators[0]->Operate(&c,1,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-(i<12?projected[i][a]:original[i][a]))<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==original[i][a]);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("768 planar constraint cases passed: local/global geometry, normals, radius strides, block ranges, changed result and movement integration");return 0;
}

int TestParentVortices()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleForces(owner);RegisterParticleMovementOperator(owner);
    const char *names[]={"random force","twist around axis","Create vortices from parent particles","Pull towards control point","time varying force","turbulent force","Force based on distance from plane"};
    auto &factories=owner.GetAvailableParticleOperatorList(FUNCTION_FORCEGENERATOR);CHECK(factories.Count()==7);
    for(int i=0;i<7;++i)CHECK(strcmp(factories[i]->GetName(),names[i])==0);
    for(int parentCount:{-1,0,1,5})for(int count:{0,1,5,9})for(int flip=0;flip<2;++flip)
    for(int axisMode=0;axisMode<3;++axisMode)for(float amount:{0.0f,2.0f,-3.0f})
    for(float strength:{0.0f,.5f,1.0f})for(int parentConstant=0;parentConstant<2;++parentConstant)for(int constant=0;constant<2;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("parent_vortices_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Create vortices from parent particles");
        const Vector axis=axisMode==0?Vector(0,0,1):(axisMode==1?Vector(1,-2,3):Vector(0,0,0));
        if(amount!=0)entry->SetValue("amount of force",amount);if(axisMode)entry->SetValue("twist axis",axis);
        if(flip)entry->SetValue("flip twist axis with yaw",true);
        root->AddAttribute("forces")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant)
        {
            auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
            root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        }
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_ForceGenerators.Count()==1);auto *op=definition->m_ForceGenerators[0];
        CHECK(op->GetReadAttributes()==1&&op->GetWrittenAttributes()==0);
        {
            CParticleSystemDefinition parentDef;ConfigureDefinition(parentDef);parentDef.m_nMaxParticles=8;
            if(!parentConstant)parentDef.*Access(SimUpdated{})=1|8|128|4096;
            Collection parent;(parent.*Access(Init{}))(&parentDef,0,37);parent.SetNActiveParticles(MAX(parentCount,0));
            const float radii[5]={4,8,0,-2,16},alphas[5]={1,.5f,1,-.5f,2},yaws[5]={3.1415927f,3.1415925f,0,6.2831855f,-4};
            Vector centers[5];float invRadii[5],parentAlphas[5];
            for(int i=0;i<8;++i)
            {
                int index=parentConstant?0:i%5;Vector center(float(index+1),float(index%2)-1,float(index)*.5f);
                for(int a=0;a<3;++a)parent.GetFloatAttributePtrForWrite(0,i)[a*4]=center[a];
                *parent.GetFloatAttributePtrForWrite(3,i)=radii[index];*parent.GetFloatAttributePtrForWrite(7,i)=alphas[index];*parent.GetFloatAttributePtrForWrite(12,i)=yaws[index];
                if(i<5){centers[i]=(flip&&double(yaws[index])>=3.141592653589793)?-center:center;invRadii[i]=float(1.0/(double(radii[index])+.00001));parentAlphas[i]=alphas[index];}
            }
            Collection c;(c.*Access(Init{}))(definition,0,37);c.m_pParent=parentCount<0?nullptr:&parent;c.SetNActiveParticles(count);c.m_flDt=c.m_flPreviousDt=.125f;
            Vector positions[16];FourVectors forces[4];float acceleration[16][3]={},movementAcceleration[16][3]={};
            float axisLength=(axis.x*axis.x+axis.y*axis.y)+axis.z*axis.z;
            Vector normalized(0,0,0);if(axisLength>0)normalized=axis*SubFloat(ReciprocalSqrtSIMD(ReplicateX4(axisLength)),0);
            for(int i=0;i<16;++i)
            {
                int index=constant?4:i%8;
                positions[i]=index==0?centers[0]:(index==1?centers[0]+axis:(index==2?Vector(20,20,20):Vector(float(index)-3,float(index%3)-1,.25f*index)));
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=positions[i][a];if(!constant)c.GetFloatAttributePtrForWrite(2,i)[a*4]=positions[i][a];}
                if(i<((count+3)/4)*4&&axisLength>0)for(int j=0;j<parentCount;++j)
                {
                    Vector d=positions[i]-centers[j];float length=(d.x*d.x+d.y*d.y)+d.z*d.z;
                    if(length<=1.1920928955078125e-7f)continue;
                    d*=SubFloat(ReciprocalSqrtSIMD(ReplicateX4(length)),0);
                    float dot=(d.y*normalized.y+d.x*normalized.x)+d.z*normalized.z;
                    d=Vector(d.x-d.x*dot,d.y-d.y*dot,d.z-d.z*dot);
                    float adjusted=(d.x*d.x+d.y*d.y)+d.z*d.z;
                    if(adjusted<=1.1920928955078125e-7f)continue;
                    d*=SubFloat(ReciprocalSqrtSIMD(ReplicateX4(adjusted)),0);
                    Vector direction(d.y*normalized.z-d.z*normalized.y,d.z*normalized.x-d.x*normalized.z,d.x*normalized.y-d.y*normalized.x);
                    float attenuation=MAX(0.0f,1.0f-(invRadii[j]*invRadii[j])*length);
                    for(int a=0;a<3;++a)
                    {
                        acceleration[i][a]+=direction[a]*(attenuation*((amount*strength)*parentAlphas[j]));
                        movementAcceleration[i][a]+=direction[a]*(attenuation*(amount*parentAlphas[j]));
                    }
                }
            }
            for(int b=0;b<4;++b){forces[b].x=ReplicateX4(2);forces[b].y=ReplicateX4(-3);forces[b].z=ReplicateX4(4);}
            op->AddForces(forces,&c,(count+3)/4,strength,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float actual=SubFloat(a==0?forces[i/4].x:(a==1?forces[i/4].y:forces[i/4].z),i%4);
                CHECK(fabs(actual-((a==0?2.0f:(a==1?-3.0f:4.0f))+acceleration[i][a]))<1e-4f);
            }
            if(!constant)
            {
                definition->m_Operators[0]->Operate(&c,1,nullptr);
                for(int i=0;i<16;++i)for(int a=0;a<3;++a)
                    CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-(positions[i][a]+movementAcceleration[i][a]*.015625f))<1e-4f);
            }
            c.m_pParent=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("3456 parent-vortex cases passed: parent absence/count/attributes, yaw flip, radius falloff, constant strides and 1728 movement integrations; all seven forces registered in native order");return 0;
}

int TestTwistForce()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleForces(owner);RegisterParticleMovementOperator(owner);
    for(int count:{0,1,5,9})for(int axisMode=0;axisMode<4;++axisMode)for(int local=0;local<2;++local)
    for(int orientation=0;orientation<2;++orientation)for(float amount:{0.0f,2.0f,-3.0f})
    for(float strength:{0.0f,.5f,1.0f})for(int constant=0;constant<2;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("twist_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","twist around axis");
        const Vector axis=axisMode==0?Vector(0,0,1):(axisMode==1?Vector(0,0,3):(axisMode==2?Vector(1,-2,3):Vector(0,0,0)));
        if(amount!=0)entry->SetValue("amount of force",amount);if(axisMode)entry->SetValue("twist axis",axis);
        if(local)entry->SetValue("object local space axis 0/1",true);
        root->AddAttribute("forces")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant)
        {
            auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
            root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        }
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_ForceGenerators.Count()==1);auto *op=definition->m_ForceGenerators[0];
        CHECK(op->GetReadAttributes()==1&&op->GetWrittenAttributes()==0&&op->GetReadControlPointMask()==0);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=c.m_flPreviousDt=.125f;c.m_flCurTime=.5f;
            const Vector center=orientation?Vector(-3,2,4):Vector(0,0,0);
            const Vector right=orientation?Vector(0,1,0):Vector(1,0,0);
            const Vector forward=orientation?Vector(0,0,1):Vector(0,1,0);
            const Vector up=orientation?Vector(1,0,0):Vector(0,0,1);
            c.SetControlPoint(0,center);c.SetControlPointOrientation(0,forward,right,up);
            Vector transformed=local?(axis.x*right+axis.y*forward)+axis.z*up:axis;
            float axisLength=(transformed.y*transformed.y+transformed.x*transformed.x)+transformed.z*transformed.z;
            Vector normalized(0,0,0);if(axisLength>0)normalized=transformed*SubFloat(ReciprocalSqrtSIMD(ReplicateX4(axisLength)),0);
            Vector offsets[8]={Vector(0,0,0),Vector(.0001f,0,0),Vector(.001f,0,0),transformed*2,
                -transformed*2,Vector(1,2,-3),Vector(-2,3,1),Vector(2,-4,6.01f)};
            FourVectors forces[4];Vector positions[16],directions[16];
            for(int i=0;i<16;++i)
            {
                positions[i]=center+offsets[constant?5:i%8];directions[i].Init();
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=positions[i][a];if(!constant)c.GetFloatAttributePtrForWrite(2,i)[a*4]=positions[i][a];}
                Vector d=positions[i]-center;
                float length=d.z*d.z+(d.x*d.x+d.y*d.y);
                if(i<((count+3)/4)*4&&axisLength>0&&length>1.1920928955078125e-7f)
                {
                    d*=SubFloat(ReciprocalSqrtSIMD(ReplicateX4(length)),0);
                    float dot=(d.y*normalized.y+d.x*normalized.x)+d.z*normalized.z;
                    d=Vector(d.x-d.x*dot,d.y-d.y*dot,d.z-d.z*dot);
                    float adjusted=(d.x*d.x+d.y*d.y)+d.z*d.z;
                    if(adjusted>1.1920928955078125e-7f)
                    {
                        d*=SubFloat(ReciprocalSqrtSIMD(ReplicateX4(adjusted)),0);
                        directions[i]=Vector(d.y*normalized.z-d.z*normalized.y,d.z*normalized.x-normalized.z*d.x,normalized.y*d.x-d.y*normalized.x);
                    }
                }
            }
            size_t stride;c.Get4VAttributePtr(0,&stride);CHECK(stride==(constant?0:1));
            for(int b=0;b<4;++b){forces[b].x=ReplicateX4(2);forces[b].y=ReplicateX4(-3);forces[b].z=ReplicateX4(4);}
            op->AddForces(forces,&c,(count+3)/4,strength,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float actual=SubFloat(a==0?forces[i/4].x:(a==1?forces[i/4].y:forces[i/4].z),i%4);
                float expected=(a==0?2.0f:(a==1?-3.0f:4.0f))+directions[i][a]*(amount*strength);
                CHECK(fabs(actual-expected)<1e-4f);
            }
            if(!constant)
            {
                definition->m_Operators[0]->Operate(&c,1,nullptr);
                for(int i=0;i<16;++i)for(int a=0;a<3;++a)
                    CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-(positions[i][a]+directions[i][a]*amount*.015625f))<1e-4f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("1152 twist cases passed: local/world axes, orientation, degenerate directions, force/strength, constant strides and 576 movement integrations");return 0;
}

int TestAttractionForce()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleForces(owner);RegisterParticleMovementOperator(owner);
    for(int count:{0,1,5,9})for(int cp:{0,2})for(float amount:{0.0f,1.0f,-2.0f,8.0f})
    for(float strength:{0.0f,.5f,1.0f,-1.0f})for(float power:{-1.0f,0.0f,.5f,1.0f,2.0f})for(int constant=0;constant<2;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("attraction_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Pull towards control point");
        if(amount!=0)entry->SetValue("amount of force",amount);if(power!=2)entry->SetValue("falloff power",power);
        if(cp)entry->SetValue("control point number",cp);
        root->AddAttribute("forces")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant)
        {
            auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
            root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        }
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_ForceGenerators.Count()==1);auto *op=definition->m_ForceGenerators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0&&op->GetReadControlPointMask()==(uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=c.m_flPreviousDt=.125f;c.m_flCurTime=.5f;
            c.SetControlPoint(0,Vector(10,20,30));c.SetControlPoint(cp,Vector(0,0,0));
            const float epsilon=1.1920928955078125e-7f;
            Vector offsets[8]={Vector(0,0,0),Vector(epsilon*.5f,0,0),Vector(epsilon,0,0),Vector(epsilon*2,0,0),
                Vector(1,2,-3),Vector(-2,3,1),Vector(8,-16,24),Vector(-.25f,.5f,-.75f)};
            FourVectors forces[4];Vector positions[16];float acceleration[16][3]={},movementAcceleration[16][3]={};
            for(int i=0;i<16;++i)
            {
                positions[i]=offsets[constant?4:i%8];
                for(int axis=0;axis<3;++axis){c.GetFloatAttributePtrForWrite(0,i)[axis*4]=positions[i][axis];if(!constant)c.GetFloatAttributePtrForWrite(2,i)[axis*4]=positions[i][axis];}
                float distance=sqrtf((positions[i].y*positions[i].y+positions[i].x*positions[i].x)+positions[i].z*positions[i].z);
                if(i<((count+3)/4)*4&&distance>epsilon)
                {
                    const float reciprocal=SubFloat(ReciprocalSaturateSIMD(ReplicateX4(distance)),0);
                    const float falloff=SubFloat(Pow_FixedPoint_Exponent_SIMD(ReplicateX4(distance),int(power*-4)),0);
                    for(int axis=0;axis<3;++axis)
                    {
                        acceleration[i][axis]=(positions[i][axis]*(reciprocal*(-(amount*strength))))*falloff;
                        movementAcceleration[i][axis]=(positions[i][axis]*(reciprocal*(-amount)))*falloff;
                    }
                }
            }
            size_t stride;c.Get4VAttributePtr(0,&stride);CHECK(stride==(constant?0:1));
            for(int b=0;b<4;++b){forces[b].x=ReplicateX4(2);forces[b].y=ReplicateX4(-3);forces[b].z=ReplicateX4(4);}
            op->AddForces(forces,&c,(count+3)/4,strength,nullptr);
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {
                float actual=SubFloat(axis==0?forces[i/4].x:(axis==1?forces[i/4].y:forces[i/4].z),i%4);
                float expected=(axis==0?2.0f:(axis==1?-3.0f:4.0f))+acceleration[i][axis];
                CHECK(fabs(actual-expected)<=1e-5f*MAX(1.0f,fabs(expected)));
            }
            if(!constant)
            {
                definition->m_Operators[0]->Operate(&c,1,nullptr);
                for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
                {
                    const float expected=positions[i][axis]+movementAcceleration[i][axis]*.015625f;
                    CHECK(fabs(c.GetFloatAttributePtr(0,i)[axis*4]-expected)<=1e-5f*MAX(1.0f,fabs(expected)));
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("1280 attraction cases passed: force/strength/falloff, control points, epsilon boundaries, constant strides and 640 movement integrations");return 0;
}

int TestTurbulenceForce()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleForces(owner);RegisterParticleMovementOperator(owner);
    for(int mode=0;mode<6;++mode)for(int count:{0,1,5,9})for(float strength:{0.0f,0.5f,1.0f})
    for(int constant=0;constant<2;++constant)for(int location=0;location<3;++location)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("turbulence_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","turbulent force");
        float scales[4]={1,0,0,0};Vector amounts[4]={Vector(1,1,1),Vector(.5f,.5f,.5f),Vector(.25f,.25f,.25f),Vector(.125f,.125f,.125f)};
        if(mode)for(int octave=0;octave<4;++octave)
        {
            scales[octave]=octave%2?-0.125f*(octave+1):0.25f*(octave+1);
            amounts[octave]=(mode==5||mode==octave+1)?Vector(1+octave,-2-octave,.5f*octave):Vector(0,0,0);
            char key[40];snprintf(key,sizeof(key),"Noise scale %d",octave);entry->SetValue(key,scales[octave]);
            snprintf(key,sizeof(key),"Noise amount %d",octave);entry->SetValue(key,amounts[octave]);
        }
        root->AddAttribute("forces")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant)
        {
            auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
            root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        }
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_ForceGenerators.Count()==1);auto *op=definition->m_ForceGenerators[0];
        CHECK(op->GetReadAttributes()==1&&op->GetWrittenAttributes()==0);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=c.m_flPreviousDt=.125f;
            FourVectors forces[4];Vector positions[16];float accelerations[16][3]={};
            for(int i=0;i<16;++i)
            {
                const float index=constant?0.0f:float(i);
                positions[i]=location==0?Vector(index*.25f,index*.5f,-index*.125f):(location==1?Vector(-3.125f+index*.25f,4.25f-index*.5f,-7.75f+index):Vector(127.125f+index,255.75f-index,-63.25f+index*.5f));
                for(int axis=0;axis<3;++axis)
                {
                    c.GetFloatAttributePtrForWrite(0,i)[axis*4]=positions[i][axis];
                    if(!constant)c.GetFloatAttributePtrForWrite(2,i)[axis*4]=positions[i][axis];
                }
            }
            size_t stride;c.Get4VAttributePtr(0,&stride);CHECK(stride==(constant?0:1));
            for(int b=0;b<4;++b){forces[b].x=ReplicateX4(2);forces[b].y=ReplicateX4(-3);forces[b].z=ReplicateX4(4);}
            op->AddForces(forces,&c,(count+3)/4,strength,nullptr);
            for(int i=0;i<16;++i)
            {
                float expected[3]={2,-3,4};
                if(i<((count+3)/4)*4)for(int octave=0;octave<4;++octave)
                {
                    FourVectors coordinates;coordinates.DuplicateVector(positions[i]*scales[octave]);
                    const FourVectors noise=DNoiseSIMD(coordinates);
                    for(int axis=0;axis<3;++axis)
                    {
                        float addition=amounts[octave][axis]*SubFloat(axis==0?noise.x:(axis==1?noise.y:noise.z),0);
                        expected[axis]+=addition;accelerations[i][axis]+=addition;
                    }
                }
                for(int axis=0;axis<3;++axis)
                {
                    float actual=SubFloat(axis==0?forces[i/4].x:(axis==1?forces[i/4].y:forces[i/4].z),i%4);
                    CHECK(fabs(actual-expected[axis])<1e-5f);
                }
            }
            if(!constant)
            {
                definition->m_Operators[0]->Operate(&c,1,nullptr);
                for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
                    CHECK(fabs(c.GetFloatAttributePtr(0,i)[axis*4]-(positions[i][axis]+accelerations[i][axis]*.015625f))<1e-4f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("432 turbulence cases passed: four octaves, signed scales/amounts, constant strides, strength independence and 216 movement integrations");return 0;
}

int TestPlaneForce()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleForces(owner);RegisterParticleMovementOperator(owner);
    for(int custom=0;custom<2;++custom)for(int count:{0,1,5,9})for(int cp:{0,2})
    for(int normalMode=0;normalMode<3;++normalMode)for(float end:{-2.0f,1.0f,4.0f})
    for(float exponent:{0.0f,0.5f,1.0f,2.0f})for(float strength:{0.0f,0.5f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("plane_force_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Force based on distance from plane");
        Vector minimum(0,0,0),maximum(0,0,0),normal(0,0,1);float start=0,finish=1,power=1;
        if(custom)
        {
            minimum=Vector(-2,3,1);maximum=Vector(6,-1,5);start=1;finish=end;power=exponent;
            normal=normalMode==0?Vector(0,0,1):(normalMode==1?Vector(1,-2,3):Vector(0,0,0));
            entry->SetValue("Min distance from plane",start);entry->SetValue("Max Distance from plane",finish);
            entry->SetValue("Force at Min distance",minimum);entry->SetValue("Force at Max distance",maximum);
            entry->SetValue("Plane Normal",normal);entry->SetValue("Exponent",power);
        }
        entry->SetValue("Control point number",cp);root->AddAttribute("forces")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_ForceGenerators.Count()==1&&definition->m_Operators.Count()==1);
        auto *op=definition->m_ForceGenerators[0];CHECK(op->GetWrittenAttributes()==0&&op->GetReadAttributes()==0);
        CHECK(op->GetReadControlPointMask()==(uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=c.m_flPreviousDt=0.25f;
            Vector center(1,-2,3);c.SetControlPoint(cp,center);
            FourVectors forces[4];float acceleration[16][3];Vector position[16];
            for(int i=0;i<16;++i)
            {
                position[i]=Vector(float(i%4)-1,float(i%3)-1,float(i)-2);
                for(int axis=0;axis<3;++axis){c.GetFloatAttributePtrForWrite(0,i)[axis*4]=position[i][axis];c.GetFloatAttributePtrForWrite(2,i)[axis*4]=position[i][axis];}
                float distance=((position[i].y-center.y)*normal.y+(position[i].x-center.x)*normal.x)+(position[i].z-center.z)*normal.z;
                float fraction=(distance-start)*(finish!=start?float(1.0/double(finish-start)):0.0f);
                fraction=MAX(0.0f,MIN(1.0f,fraction));
                const float powered=SubFloat(Pow_FixedPoint_Exponent_SIMD(ReplicateX4(fraction),int(power*4)),0);
                for(int axis=0;axis<3;++axis)acceleration[i][axis]=(maximum[axis]-minimum[axis])*powered+minimum[axis];
            }
            for(int b=0;b<4;++b){forces[b].x=ReplicateX4(2);forces[b].y=ReplicateX4(-3);forces[b].z=ReplicateX4(4);}
            op->AddForces(forces,&c,(count+3)/4,strength,nullptr);
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {
                const float original=axis==0?2.0f:(axis==1?-3.0f:4.0f);
                float actual=SubFloat(axis==0?forces[i/4].x:(axis==1?forces[i/4].y:forces[i/4].z),i%4);
                CHECK(fabs(actual-(original+(i<((count+3)/4)*4?acceleration[i][axis]:0)))<1e-5f);
            }
            definition->m_Operators[0]->Operate(&c,1,nullptr);
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {
                float expected=position[i][axis]+(i<((count+3)/4)*4?acceleration[i][axis]*0.0625f:0);
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[axis*4]-expected)<1e-5f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("1728 plane-force cases passed, including native movement dispatch: defaults, CP selection, normals, distance/exponent, strength independence and padded lanes");return 0;
}

int TestBasicForces()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleForces(owner);
    for(int kind=0;kind<2;++kind)for(int mode=0;mode<3;++mode)
    for(float strength:{0.0f,0.5f,1.0f,-1.0f})for(int count:{0,1,5,9})
    for(float end:{-2.0f,0.0f,1.0f,2.0f,10.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("force_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",kind?"time varying force":"random force");
        Vector low(0,0,0),high(0,0,0);
        float start=0,finish=10;
        if(mode)
        {
            low=Vector(-2,3,4);high=mode==1?Vector(6,-1,8):low;
            entry->SetValue(kind?"starting force":"min force",low);entry->SetValue(kind?"ending force":"max force",high);
            if(kind){start=1;finish=end;entry->SetValue("time to start transition",start);entry->SetValue("time to end transition",finish);}
        }
        root->AddAttribute("forces")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_ForceGenerators.Count()==1);
        auto *op=definition->m_ForceGenerators[0];CHECK(op->GetWrittenAttributes()==0&&op->GetReadAttributes()==(kind?0x100:0));
        if(kind)definition->*Access(SimUpdated{})|=PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=3;c.m_fl4CurTime=ReplicateX4(3);
            if(kind)for(int i=0;i<16;++i)*c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME,i)=float(i)-3;
            FourVectors forces[4];float expected[4][3][4];
            for(int b=0;b<4;++b){forces[b].x=ReplicateX4(2);forces[b].y=ReplicateX4(-3);forces[b].z=ReplicateX4(4);}
            SeedRandSIMD(9876);op->AddForces(forces,&c,(count+3)/4,strength,nullptr);
            SeedRandSIMD(9876);int context=GetSIMDRandContext();
            for(int b=0;b<4;++b)for(int axis=0;axis<3;++axis)
            {
                fltx4 samples=Four_Zeros;if(!kind&&b<(count+3)/4)samples=RandSIMD(context);
                for(int lane=0;lane<4;++lane)
                {
                    const float original=axis==0?2.0f:(axis==1?-3.0f:4.0f);
                    float value=original;
                    if(b<(count+3)/4)
                    {
                        float fraction=SubFloat(samples,lane);
                        if(kind)
                        {
                            fraction=((6.0f-float(b*4+lane))-start)*float(1.0/double(finish-start));
                            if(!std::isnan(fraction))fraction=MAX(0.0f,MIN(1.0f,fraction));
                        }
                        const float first=low[axis]*strength,last=high[axis]*strength;
                        value=((last-first)*fraction+first)+original;
                    }
                    expected[b][axis][lane]=value;
                }
            }
            ReleaseSIMDRandContext(context);
            for(int b=0;b<4;++b)for(int axis=0;axis<3;++axis)for(int lane=0;lane<4;++lane)
            {
                const float actual=SubFloat(axis==0?forces[b].x:(axis==1?forces[b].y:forces[b].z),lane);
                const float value=expected[b][axis][lane];
                if(!((std::isnan(actual)&&std::isnan(value))||fabs(actual-value)<1e-5f)) fprintf(stderr,"force kind=%d mode=%d strength=%g count=%d end=%g block=%d axis=%d lane=%d actual=%g expected=%g\n",kind,mode,strength,count,end,b,axis,lane,actual,value);
                CHECK((std::isnan(actual)&&std::isnan(value))||fabs(actual-value)<1e-5f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("480 force-generator cases passed: parsed defaults, independent random axes, age transitions, strength, padded lanes and untouched blocks");return 0;
}

int TestBasicMovement()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleMovementOperator(owner);
    for(int count=0;count<=9;++count)for(float drag:{0.0f,-0.5f,0.1f,1.0f})for(float dt:{0.125f,0.25f})
    for(float previousDt:{0.125f,0.5f})for(int gravity=0;gravity<2;++gravity)for(int force=0;force<3;++force)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("movement_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Basic");
        if(drag!=0)entry->SetValue("drag",drag);if(gravity)entry->SetValue("gravity",Vector(1,-2,-8));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Operators.Count()==1);
        auto *op=definition->m_Operators[0];CHECK(op->GetWrittenAttributes()==5&&op->GetReadAttributes()==0);
        MovementForceProbe *probe=nullptr;if(force){probe=new MovementForceProbe(force==1);definition->m_ForceGenerators.AddToTail(probe);(definition->*Access(SetupContext{}))();}
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=dt;c.m_flPreviousDt=previousDt;
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {c.GetFloatAttributePtrForWrite(0,i)[axis*4]=float(i*3+axis);c.GetFloatAttributePtrForWrite(2,i)[axis*4]=float(i*3+axis)-(axis+1)*0.25f;}
            const float *original=c.GetFloatAttributePtr(0,0),*oldPrevious=c.GetFloatAttributePtr(2,0);
            op->Operate(&c,0,nullptr); // Movement's own strength does not scale integration.
            CHECK(c.GetFloatAttributePtr(0,0)==(count?oldPrevious:original));
            CHECK(c.GetFloatAttributePtr(2,0)==(count?original:oldPrevious));
            const float factor=std::exp((std::log(float(1.0-double(MAX(drag,0.0f))))*29.999998092651367f)*dt)*(dt/previousDt);
            for(int i=0;i<16;++i)for(int axis=0;axis<3;++axis)
            {
                const float position=float(i*3+axis),old=position-(axis+1)*0.25f;
                const float acceleration=(gravity?(axis==0?1.0f:(axis==1?-2.0f:-8.0f)):0)+(force==1?(axis==0?2.0f:(axis==1?-3.0f:4.0f)):0);
                const float expected=(i<((count+3)/4)*4)?((position-old)*factor+acceleration*(dt*dt))+position:(count?old:position);
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[axis*4]-expected)<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[axis*4]==(count?position:old));
            }
            if(probe)CHECK(probe->valid&&probe->calls==int(count>0&&force==1));
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    for(int passes:{0,1,3})for(int changes=0;changes<2;++changes)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("movement_constraints_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Basic");entry->SetValue("max constraint passes",passes);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        std::vector<int> events;MovementConstraintProbe *probes[4];
        for(int i=0;i<4;++i){probes[i]=new MovementConstraintProbe(i,bool(changes),&events);definition->m_Constraints.AddToTail(probes[i]);}
        (definition->*Access(SetupContext{}))();
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);c.m_flDt=c.m_flPreviousDt=0.125f;
            for(int i=0;i<8;++i)for(int axis=0;axis<3;++axis){c.GetFloatAttributePtrForWrite(0,i)[axis*4]=0;c.GetFloatAttributePtrForWrite(2,i)[axis*4]=0;}
            definition->m_Operators[0]->Operate(&c,1,nullptr);
            std::vector<int> expected={10,11,12,13};for(int pass=0;pass<(changes?passes:MIN(passes,1));++pass){expected.push_back(0);expected.push_back(1);}expected.push_back(3);
            CHECK(events==expected);for(auto *probe:probes)CHECK(probe->valid);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;puts("960 movement cases and six constraint-dispatch cases passed: drag, gravity, force gating, position swap, padded lanes and constraint passes");return 0;
}
int TestNoiseEmitter()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleEmitters(owner);
    const char *emitterNames[]={"emit_continuously","emit_instantaneously","emit noise","emit to maintain count"};
    auto &emitterFactories=owner.GetAvailableParticleOperatorList(FUNCTION_EMITTER);
    CHECK(emitterFactories.Count()==4);
    for(int i=0;i<4;++i)CHECK(strcmp(emitterFactories[i]->GetName(),emitterNames[i])==0);
    for(int mode=0;mode<4;++mode)for(int flags=0;flags<4;++flags)for(int scaled=0;scaled<2;++scaled)
    for(float duration:{0.0f,0.5f})for(int initial:{0,16})for(float strength:{0.0f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("noise_emitter_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","emit noise");
        entry->SetValue("emission_start_time",0.25f);entry->SetValue("emission_duration",duration);
        entry->SetValue("absolute value",bool(flags&1));entry->SetValue("invert absolute value",bool(flags&2));
        const float low=mode==1?8.0f:(mode==2?-4.0f:(mode==3?2.0f:0.0f));
        const float high=mode==1?8.0f:(mode==2?-4.0f:(mode==3?14.0f:100.0f));
        if(mode){entry->SetValue("emission minimum",low);entry->SetValue("emission maximum",high);}
        if(mode==3){entry->SetValue("time noise coordinate scale",0.75f);entry->SetValue("time coordinate offset",0.375f);}
        if(scaled)entry->SetValue("scale emission to used control points",0.75f);
        root->AddAttribute("emitters")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);
        CHECK(definition->m_Emitters.Count()==1);auto *op=definition->m_Emitters[0];
        CHECK(op->GetWrittenAttributes()==0x100&&op->GetReadAttributes()==0&&op->GetRequiredContextBytes()==20);
        CHECK(op->GetReadControlPointMask()==0&&op->GetNonPositionalControlPointMask()==0);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(initial);c.SetControlPoint(2,Vector(0,0,0));CHECK(c.GetHighestControlPoint()==2);
            void *context=c.m_pOperatorContextData+definition->m_nEmittersCtxOffsets[0];
            float total=1;int accounted=0;
            for(int frame=1;frame<=8;++frame)
            {
                const float now=float(frame)*0.125f;c.m_flCurTime=now;c.m_fl4CurTime=ReplicateX4(now);c.m_flDt=0.125f;
                const float coordinate=(now+(mode==3?0.375f:0.0f))*(mode==3?0.75f:0.1f);
                FourVectors coords;coords.x=coords.y=coords.z=ReplicateX4(coordinate);
                float sample=SubFloat(NoiseSIMD(coords),0);if(flags&1)sample=std::fabs(sample);if(flags&2)sample=1-sample;
                const float factor=(flags&1)?1.0f:0.5f;
                float rate=((high-low)*factor)*sample+((1-factor)*(high-low)+low);
                rate=MAX(rate,0.0f)*strength;if(scaled)rate*=1.5f;
                const int old=c.m_nActiveParticles;int requested=0;float begin=now-0.125f,end=now,span=0;
                if(now>=0.25f&&rate!=0&&(!duration||now-0.125f<=0.75f))
                {
                    if(duration){begin=MAX(begin,0.25f);end=MIN(end,0.75f);}
                    span=end-begin;total+=span*rate;requested=int(std::floor(total))-accounted;accounted+=requested;
                }
                const int emitted=MIN(requested,16-old);CHECK(op->Emit(&c,strength,context)==(emitted?0x100u:0u));if(c.m_nActiveParticles!=old+emitted){float actualTotal=0;memcpy(&actualTotal,context,4);fprintf(stderr,"noise mode=%d flags=%d scaled=%d duration=%g initial=%d strength=%g frame=%d sample=%g rate=%g total=%g actualTotal=%g expected=%d actual=%d\n",mode,flags,scaled,duration,initial,strength,frame,sample,rate,total,actualTotal,old+emitted,c.m_nActiveParticles);}CHECK(c.m_nActiveParticles==old+emitted);
                float stamp=begin+(emitted?span/emitted:0);
                for(int i=old;i<c.m_nActiveParticles;++i){stamp=MIN(stamp,end);CHECK(fabs(*c.GetFloatAttributePtr(8,i)-stamp)<1e-6f);stamp+=span/emitted;}
                c.SetNActiveParticles(0);
            }
            op->StopEmission(&c,context,true);CHECK(bool(static_cast<unsigned char*>(context)[16])==bool(duration));
            op->StopEmission(&c,context,false);CHECK(!op->MayCreateMoreParticles(&c,context));
            op->SkipToTime(2,&c,context);float quota=0;int used=-1;memcpy(&quota,context,4);memcpy(&used,static_cast<unsigned char*>(context)+4,4);
            CHECK(quota==1&&used==0&&c.m_nActiveParticles==0);
            op->StartEmission(&c,context,false);CHECK(static_cast<unsigned char*>(context)[16]);
            op->StopEmission(&c,context,false);c.m_flCurTime=10;op->Restart(&c,context);
            float restart=0;memcpy(&restart,static_cast<unsigned char*>(context)+12,4);CHECK(restart==(duration?10.0f:0.0f));
            CHECK(!static_cast<unsigned char*>(context)[16]);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("256 noise-emitter cases: default/constant/negative/variable output, absolute/inverted noise, scaling, fractional quota, timing, capacity and lifecycle");
    return 0;
}
extern bool g_bDontMakeSkipToTimeTakeForever;
int TestContinuousEmitter()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleContinuousEmitter(owner);
    for(int mode=0;mode<6;++mode)for(float strength:{0.0f,0.5f,1.0f})for(float duration:{0.0f,0.5f})
    for(float start:{0.0f,0.25f})for(int initial:{0,16})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("continuous_emitter_fixture");root->SetValue("max_particles",16);
        root->SetValue("freeze simulation after time",100.0f);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","emit_continuously");
        entry->SetValue("emission_rate",8.0f);entry->SetValue("emission_duration",duration);entry->SetValue("emission_start_time",start);
        if(mode==1||mode==2){entry->SetValue("emission count scale control point",0);entry->SetValue("emission count scale control point field",2);}
        if(mode==3||mode==4)entry->SetValue("scale emission to used control points",0.5f);
        if(mode==4)entry->SetValue("use parent particles for emission scaling",true);
        if(mode==5)entry->SetValue("emit particles for killed parent particles",true);
        root->AddAttribute("emitters")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);
        CHECK(definition->m_Emitters.Count()==1);auto *op=definition->m_Emitters[0];
        CHECK(op->GetWrittenAttributes()==0x100&&op->GetReadAttributes()==0&&op->GetRequiredContextBytes()==20);
        CHECK(op->ShouldRun(false)==(mode!=5)&&op->ShouldRun(true)==(mode==5));
        CHECK(op->GetReadControlPointMask()==uint64(mode==1||mode==2));
        {
            CParticleSystemDefinition parentDef;Collection parent;ConfigureDefinition(parentDef);(parent.*Access(Init{}))(&parentDef,0,37);parent.SetNActiveParticles(3);
            KillListItem_t kills[4]{};parent.*Access(KillItems{})=kills;parent.*Access(KillCount{})=2;
            Collection c;(c.*Access(Init{}))(definition,0,37);c.m_pParent=&parent;c.SetNActiveParticles(initial);
            c.SetControlPoint(0,Vector(1,1,mode==2?-1.0f:0.5f));c.SetControlPoint(2,Vector(0,0,0));CHECK(c.GetHighestControlPoint()==2);
            void *context=c.m_pOperatorContextData+definition->m_nEmittersCtxOffsets[0];
            float total=0;int accounted=0;
            for(int frame=1;frame<=8;++frame)
            {
                const float now=float(frame)*0.125f;c.m_flCurTime=now;c.m_fl4CurTime=ReplicateX4(now);c.m_flDt=0.125f;c.m_flPrevSimTime=now-0.125f;
                const int old=c.m_nActiveParticles;float begin=now-0.125f,end=now,span=0,amount=0;
                const float rate=8*strength*(mode==1?0.5f:(mode==2?0.0f:(mode==4?1.5f:1.0f)));
                if(now>=start)
                {
                    if(mode==5){amount=2;end=duration?MIN(now,start+duration):now;begin=end;}
                    else if(rate!=0&&(!duration||now-0.125f<=start+duration))
                    {
                        if(duration){begin=MAX(begin,start);end=MIN(end,start+duration);}
                        span=end-begin;amount=span*rate;
                    }
                }
                total+=amount;const int requested=int(std::floor(total))-accounted;accounted+=requested;
                const int emitted=MIN(requested,16-old);CHECK(op->Emit(&c,strength,context)==(emitted?0x100u:0u));
                CHECK(c.m_nActiveParticles==old+emitted);
                float stamp=begin+(emitted?span/emitted:0);
                for(int i=old;i<c.m_nActiveParticles;++i){stamp=MIN(stamp,end);CHECK(fabs(*c.GetFloatAttributePtr(8,i)-stamp)<1e-6f);stamp+=span/emitted;}
                c.SetNActiveParticles(0);
            }
            const bool finite=duration!=0;
            op->StopEmission(&c,context,true);
            // Inspect the native context flag: finite emitters ignore infinite-only stops.
            CHECK(bool(static_cast<unsigned char*>(context)[16])==finite);
            op->StopEmission(&c,context,false);CHECK(!op->MayCreateMoreParticles(&c,context));
            c.m_flCurTime=10;op->Restart(&c,context);CHECK(!static_cast<unsigned char*>(context)[16]);
            // Restart resets finite timing/accounting but never reenables emission.
            float restart=0;memcpy(&restart,static_cast<unsigned char*>(context)+12,4);CHECK(restart==(finite?10.0f:0.0f));
            parent.*Access(KillItems{})=nullptr;c.m_pParent=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    // Exercise catch-up emission separately, then its native simulation path.
    for(int simulate=0;simulate<2;++simulate)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("continuous_skip_fixture");root->SetValue("max_particles",16);
        root->SetValue("freeze simulation after time",100.0f);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","emit_continuously");entry->SetValue("emission_rate",8.0f);
        root->AddAttribute("emitters")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);auto *op=definition->m_Emitters[0];
            void *context=c.m_pOperatorContextData+definition->m_nEmittersCtxOffsets[0];c.Simulate(0);
            c.m_flCurTime=0.5f;c.m_fl4CurTime=ReplicateX4(0.5f);
            g_bDontMakeSkipToTimeTakeForever=!simulate;op->SkipToTime(0.5f,&c,context);
            if(!simulate)
            {
                CHECK(c.m_nActiveParticles==4);
                for(int i=0;i<4;++i)CHECK(*c.GetFloatAttributePtr(8,i)==float(i+1)*0.125f);
                c.SetNActiveParticles(0);op->StopEmission(&c,context,false);op->StartEmission(&c,context,true);
                CHECK(c.m_nActiveParticles==4&&op->MayCreateMoreParticles(&c,context));
            }
            else CHECK(c.m_nActiveParticles==12&&fabs(c.m_flCurTime-0.5f)<1e-6f);
            g_bDontMakeSkipToTimeTakeForever=false;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("144 continuous-emitter cases plus two catch-up scenarios: fractional counts, capacity, scale, parent deaths, finite timing and lifecycle");
    return 0;
}
int TestMaintainEmitter()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleMaintainEmitter(owner);
    for(int kind=0;kind<10;++kind)for(int initial:{0,1,8,16})for(float previous:{0.25f,0.75f,2.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("maintain_emitter_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","emit to maintain count");
        entry->SetValue("emission start time",0.5f);
        if(kind)entry->SetValue("count to maintain",kind==2?0:(kind==3?-3:4));
        if(kind>=4&&kind!=8){entry->SetValue("maintain count scale control point",0);entry->SetValue("maintain count scale control point field",9);}
        if(kind>=6&&kind<=8)entry->SetValue("control point with snapshot data",0);
        root->AddAttribute("emitters")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Emitters.Count()==1);auto *op=definition->m_Emitters[0];
        CHECK(op->GetWrittenAttributes()==0x100&&op->GetReadAttributes()==0&&op->GetRequiredContextBytes()==12);
        CHECK(op->GetReadControlPointMask()==uint64(kind>=4));CHECK(op->GetNonPositionalControlPointMask()==uint64(kind>=4));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(initial);
            c.SetControlPoint(0,Vector(99,99,kind==5?-2.0f:(kind==9?3.0f:2.0f)));
            c.m_pCPInfo[0].m_ControlPoint.m_PrevPosition=Vector(99,99,1);
            CParticleSnapshot snapshot;
            if(kind==6||kind==8){CHECK(snapshot.Init(5,1,1,0,PARTICLE_ATTRIBUTE_XYZ,-1));c.SetControlPointSnapshot(0,&snapshot);}
            ALIGN16 unsigned char context[16]{};op->InitializeContextData(&c,context);
            ALIGN16 float created[20];for(float &v:created)v=-99;
            auto &table=c.*Access(CurrentTable{});table.m_pAttributes[8]=created;table.m_nFloatStrides[8]=4;
            c.m_flCurTime=0.49f;CHECK(op->Emit(&c,1,context)==0&&c.m_nActiveParticles==initial);
            c.m_flCurTime=kind==9?0.75f:1;c.m_flPrevSimTime=previous;c.m_flDt=kind==9?0.5f:0;c.m_flPreviousDt=c.m_flDt;
            int target=kind==0?100:(kind==2||kind==3||kind==5?0:(kind==4||kind==9?8:(kind==6||kind==8?5:4)));
            const int count=MAX(0,MIN(target-initial,16-initial));
            CHECK(op->Emit(&c,0,context)==(target>initial?0x100u:0u));CHECK(c.m_nActiveParticles==initial+count);
            float when=MAX(previous,0.5f);const float interval=count?(c.m_flCurTime-when)/count:0;
            for(int i=0;i<20;++i)
            {
                if(i>=initial&&i<initial+count){when=MIN(when,c.m_flCurTime);CHECK(fabs(created[i]-when)<1e-6f);when+=interval;}
                else CHECK(created[i]==-99);
            }
            CHECK(op->MayCreateMoreParticles(&c,context)); // Also true for a zero target.
            op->StopEmission(&c,context,true);CHECK(!op->MayCreateMoreParticles(&c,context));CHECK(op->Emit(&c,1,context)==0);
            op->StartEmission(&c,context,true);CHECK(op->MayCreateMoreParticles(&c,context));
            // Target is reevaluated every call; snapshots take precedence even
            // when absent, while scale values can change after the first emit.
            c.SetNActiveParticles(0);c.SetControlPointSnapshot(0,nullptr);c.SetControlPoint(0,Vector(99,99,0.5f));
            c.m_flCurTime=3;c.m_flPrevSimTime=2.75f;c.m_flDt=0;c.m_flPreviousDt=0;
            const int nextTarget=kind==0?100:(kind==2||kind==3?0:((kind==4||kind==5||kind==9)?2:4));
            CHECK(op->Emit(&c,1,context)==(nextTarget?0x100u:0u));CHECK(c.m_nActiveParticles==MIN(nextTarget,16));
            c.SetNActiveParticles(0);op->StopEmission(&c,context,false);CHECK(!op->MayCreateMoreParticles(&c,context));
            c.m_flCurTime=10;op->Restart(&c,context);CHECK(op->MayCreateMoreParticles(&c,context));CHECK(op->Emit(&c,1,context)==0);
            c.m_flCurTime=10.5f;c.m_flPrevSimTime=10.25f;
            CHECK(op->Emit(&c,1,context)==(nextTarget?0x100u:0u));
            for(int i=0;i<c.m_nActiveParticles;++i)CHECK(created[i]==10.5f);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("120 maintain-emitter cases: dynamic target, scaling/interpolation, snapshot precedence, capacity, timestamps and lifecycle");
    return 0;
}
int TestBurstEmitter()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleBurstEmitter(owner);
    for(int kind=0;kind<9;++kind)for(int perFrame:{-1,0,3})for(int initial:{0,4,16})for(int randomTime=0;randomTime<2;++randomTime)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("burst_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","emit_instantaneously");
        entry->SetValue("emission_start_time",0.5f);
        if(randomTime)entry->SetValue("emission_start_time max",1.5f);
        if(kind)entry->SetValue("num_to_emit",kind==2?-3:(kind==4?2:7));
        if(kind==3||kind==4)entry->SetValue("num_to_emit_minimum",kind==4?7:2);
        if(perFrame>=0)entry->SetValue("maximum emission per frame",perFrame);
        if(kind>=5){entry->SetValue("emission count scale control point",0);entry->SetValue("emission count scale control point field",9);}
        if(kind>=7)entry->SetValue("control point with snapshot data",0);
        root->AddAttribute("emitters")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Emitters.Count()==1);auto *op=definition->m_Emitters[0];
        CHECK(op->GetWrittenAttributes()==0x100&&op->GetReadAttributes()==0&&op->GetRequiredContextBytes()==24);
        CHECK(op->GetReadControlPointMask()==uint64(kind>=5));
        CHECK(op->GetNonPositionalControlPointMask()==uint64(kind>=5));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(initial);
            c.SetControlPoint(0,Vector(99,99,kind==6?-2.0f:2.0f));
            CParticleSnapshot snapshot;
            if(kind==7){CHECK(snapshot.Init(5,1,1,0,PARTICLE_ATTRIBUTE_XYZ,-1));c.SetControlPointSnapshot(0,&snapshot);}
            ALIGN16 unsigned char context[32]{};op->InitializeContextData(&c,context);
            int requested=0;float when=0;memcpy(&requested,context+4,4);memcpy(&when,context+16,4);
            CHECK((kind==3||kind==4)?(requested>=2&&requested<=7):requested==(kind==0?100:(kind==2?-3:7)));
            CHECK(randomTime?(when>=0.5f&&when<=1.5f):when==0.5f);
            c.m_flCurTime=0.49f;CHECK(op->Emit(&c,0,context)==0);CHECK(c.m_nActiveParticles==initial);
            c.m_flCurTime=2;c.m_flDt=0;c.m_flPreviousDt=0;
            int remaining=kind==5?14:(kind==6?0:(kind==7?5:MAX(0,requested)));
            const int quota=perFrame<0?16:perFrame;
            for(int frame=0;frame<4;++frame)
            {
                const int old=c.m_nActiveParticles;
                const int consumed=MIN(remaining,quota),emitted=MIN(consumed,16-old);remaining-=consumed;
                CHECK(op->Emit(&c,0,context)==(emitted?0x100u:0u));
                CHECK(c.m_nActiveParticles==old+emitted&&c.m_nPaddedActiveParticles==(old+emitted+3)/4);
                for(int i=old;i<c.m_nActiveParticles;++i)CHECK(*c.GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i)==when);
                CHECK(op->MayCreateMoreParticles(&c,context)==(remaining>0));
                // Free capacity after an overflowing attempt: lost quota must
                // not return when space becomes available next frame.
                c.SetNActiveParticles(0);
            }
            op->StopEmission(&c,context,true);CHECK(op->MayCreateMoreParticles(&c,context)==(remaining>0));
            op->StopEmission(&c,context,false);CHECK(!op->MayCreateMoreParticles(&c,context));CHECK(op->Emit(&c,1,context)==0);
            op->StartEmission(&c,context,true);CHECK(!op->MayCreateMoreParticles(&c,context));
            op->StartEmission(&c,context,false);
            const bool positive=(kind!=2&&kind!=6);
            CHECK(op->MayCreateMoreParticles(&c,context)==positive);
            op->SkipToTime(2.5f,&c,context);CHECK(op->MayCreateMoreParticles(&c,context)==positive);
            op->SkipToTime(2.5001f,&c,context);CHECK(!op->MayCreateMoreParticles(&c,context));
            c.m_flCurTime=10;op->Restart(&c,context);CHECK(op->MayCreateMoreParticles(&c,context)==positive);
            CHECK(op->Emit(&c,1,context)==0);
            float newWhen=0;memcpy(&newWhen,context+16,4);newWhen+=10;c.m_flCurTime=newWhen;
            const uint32 result=op->Emit(&c,1,context);CHECK(result==((positive&&quota)?0x100u:0u));
            for(int i=0;i<c.m_nActiveParticles;++i)CHECK(*c.GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i)==newWhen);
            c.SetControlPointSnapshot(0,nullptr);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    RegisterParticleRandomInitializers(owner);
    RegisterParticleDecayOperators(owner);
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("burst_simulation_fixture");
    root->SetValue("max_particles",16);root->SetValue("initial_particles",0);
    root->SetValue("maximum time step",0.125f);root->SetValue("freeze simulation after time",100.0f);
    auto *emitter=CreateDmxElement("DmeParticleOperator");emitter->SetValue("functionName","emit_instantaneously");
    emitter->SetValue("num_to_emit",5);emitter->SetValue("emission_start_time",0.0625f);
    root->AddAttribute("emitters")->GetArrayForEdit<CDmxElement*>().AddToTail(emitter);
    auto *life=CreateDmxElement("DmeParticleOperator");life->SetValue("functionName","Lifetime Random");
    life->SetValue("lifetime_min",2.0f);life->SetValue("lifetime_max",2.0f);
    auto *radius=CreateDmxElement("DmeParticleOperator");radius->SetValue("functionName","Radius Random");
    radius->SetValue("radius_min",3.0f);radius->SetValue("radius_max",3.0f);
    auto &initializers=root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>();initializers.AddToTail(life);initializers.AddToTail(radius);
    auto *decay=CreateDmxElement("DmeParticleOperator");decay->SetValue("functionName","Lifespan Decay");
    root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(decay);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    CHECK(definition->m_Emitters.Count()==1&&definition->m_Initializers.Count()==2&&definition->m_Operators.Count()==1);
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.Simulate(0.125f);
        CHECK(c.m_nActiveParticles==5);
        for(int i=0;i<5;++i)
        {
            CHECK(*c.GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i)==0.0625f);
            CHECK(*c.GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)==2.0f);
            CHECK(*c.GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,i)==3.0f);
        }
        for(int frame=0;frame<15;++frame)c.Simulate(0.125f);
        CHECK(c.m_nActiveParticles==5);c.Simulate(0.125f);CHECK(c.m_nActiveParticles==0);
        c.Simulate(0.125f);CHECK(c.m_nActiveParticles==0);
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    g_pParticleSystemMgr=previousManager;
    puts("162 burst-emitter cases: defaults/randomization, scaling/snapshots, timing, quota/capacity, stop/start/skip/restart and creation timestamps");
    return 0;
}
int TestGeneralSpinOperators()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleRotationOperators(owner);
    const int rates[]={0,30,-30,720},counts[]={0,1,9};
    const float stops[]={0,0.5f,2},steps[]={0,0.125f,-0.125f};
    constexpr float turn=6.2831854820251465f;
    for(int yaw=0;yaw<2;++yaw)for(int rate:rates)for(float stop:stops)for(int minimum:{0,15})
    for(float dt:steps)for(int interpolate=0;interpolate<2;++interpolate)for(int count:counts)for(int constant=0;constant<2;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("general_spin_fixture");
        root->SetValue("max_particles",16);auto *entry=CreateDmxElement("DmeParticleOperator");
        entry->SetValue("functionName",yaw?"Rotation Spin Yaw":"Rotation Spin Roll");
        if(rate)entry->SetValue(yaw?"yaw_rate_degrees":"spin_rate_degrees",rate);
        if(stop)entry->SetValue(yaw?"yaw_stop_time":"spin_stop_time",stop);
        if(minimum)entry->SetValue(yaw?"yaw_rate_min":"spin_rate_min",minimum);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Operators.Count()==1);auto *op=definition->m_Operators[0];int attribute=yaw?12:4;
        CHECK(op->GetWrittenAttributes()==(rate?1u<<attribute:0)&&op->GetReadAttributes()==0x102);
        {
            Collection c;(c.*Access(Init{}))(definition,0,1);c.SetNActiveParticles(count);
            c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(1);c.m_flDt=dt;
            c.m_flPrevSimTime=0;c.m_flTargetDrawTime=interpolate?0.5f:1.0f;
            if(interpolate)c.*Access(PreviousMemory{})=static_cast<unsigned char*>(MemAlloc_AllocAligned(16,16));
            CHECK(c.IsUsingInterpolatedRendering()==bool(interpolate));
            ALIGN16 float angles[16],creation[16],life[16];float expected[16];
            for(int i=0;i<16;++i){angles[i]=expected[i]=float(i-5)*turn;creation[i]=float(i%4)*0.5f;life[i]=float(i%3+1);}
            auto &table=c.*Access(CurrentTable{});
            table.m_pAttributes[attribute]=angles;table.m_nFloatStrides[attribute]=4;
            table.m_pAttributes[1]=life;table.m_nFloatStrides[1]=constant?0:4;
            table.m_pAttributes[8]=creation;table.m_nFloatStrides[8]=constant?0:4;
            const float strength=0.5f;
            if(rate)
            {
                const float radians=float(double(float(rate))*0.017453292519943295)*strength;
                float increment=float(std::fabs(double(radians*2.0f)*3.141592653589793)*double(dt));
                if(stop==0)increment=float(std::fmod(double(increment),double(turn)));
                if(radians<0)increment=-increment;
                const float minRadians=float(double(float(minimum))*0.017453292519943295);
                const float minStep=float(std::fabs(double(minRadians*2.0f)*3.141592653589793)*double(dt));
                for(int i=0;i<((count+3)/4)*4;++i)
                {
                    const int input=constant?i%4:i;
                    const float inverse=stop==0?0:1.0f/(life[input]*stop);
                    const float fraction=1.0f-(1.0f-creation[input])*inverse;
                    float delta=(fraction>0?fraction:0)*increment;
                    if(delta<=minStep)delta=minStep;
                    float value=delta+angles[i];
                    if(!interpolate){const bool low=value<=-turn;if(value>=turn)value-=turn;if(low)value+=turn;}
                    expected[i]=value;
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)CHECK(std::fabs(expected[i]-angles[i])<0.00001f);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("1728 spin roll/yaw cases: defaults, slowdown, minimum rate, signed rates/time, interpolation, constant inputs and padded groups");
    return 0;
}
int TestSpinUpdateOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleRotationOperators(owner);
    const float nan=std::numeric_limits<float>::quiet_NaN();
    const float times[]={0.25f,0.0f,-0.25f,nan};
    const float strengths[]={0.0f,0.5f,1.0f,-1.0f};
    const float created[]={0,1,0.875f,1.25f,nan,0.75f,-10,0.5f};
    const float speeds[]={2,-4,0,8,1,-2,16,-8};
    for(int count=0;count<=9;++count)for(float dt:times)for(float strength:strengths)
    for(int constant=0;constant<4;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("spin_update_fixture");
        root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","rotation_movement");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Operators.Count()==1);auto *op=definition->m_Operators[0];
        CHECK(op->GetWrittenAttributes()==16&&op->GetReadAttributes()==0x130&&op->GetFilter()==16);
        CHECK(op->GetRequiredContextBytes()==0);
        {
            Collection c;(c.*Access(Init{}))(definition,0,1);c.SetNActiveParticles(count);
            c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(1);c.m_flDt=dt;
            ALIGN16 float angles[16],velocity[16],creation[16];float expected[16];
            for(int i=0;i<16;++i){angles[i]=expected[i]=float(i*4-20);velocity[i]=speeds[i%8];creation[i]=created[i%8];}
            auto &table=c.*Access(CurrentTable{});
            table.m_pAttributes[4]=angles;table.m_nFloatStrides[4]=4;
            table.m_pAttributes[5]=velocity;table.m_nFloatStrides[5]=(constant&1)?0:4;
            table.m_pAttributes[8]=creation;table.m_nFloatStrides[8]=(constant&2)?0:4;
            for(int step=0;step<2;++step)
            {
                for(int i=0;i<((count+3)/4)*4;++i)
                {
                    const float age=1-creation[(constant&2)?i%4:i];
                    // MINPS chooses its second operand for unordered/equal inputs.
                    const float elapsed=dt<age?dt:age;
                    const float scaled=elapsed*strength;
                    const float delta=scaled*velocity[(constant&1)?i%4:i];
                    expected[i]=delta+expected[i];
                }
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<16;++i)
                    CHECK((std::isnan(expected[i])&&std::isnan(angles[i]))||memcmp(&expected[i],&angles[i],4)==0);
            }
            for(int i=0;i<16;++i){CHECK(velocity[i]==speeds[i%8]);CHECK((std::isnan(creation[i])&&std::isnan(created[i%8]))||creation[i]==created[i%8]);}
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("640 rotation-update cases: age limits, signed/zero dt and strength, NaN, constant attributes, padded groups and repeated steps");
    return 0;
}
int TestBuiltinDecayOperators()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleDecayOperators(owner);
    const float inf=std::numeric_limits<float>::infinity(),nan=std::numeric_limits<float>::quiet_NaN();
    const float lifetimes[]={0,-1,1,1,2,nan,inf,1};
    const float creation[]={0,0,0,1,0,0,0,2};
    const float radii[]={0,-1,1,1.0001f,2,nan,inf,-inf};
    for(int kind=0;kind<3;++kind)for(int count=0;count<=9;++count)for(int constant=0;constant<2;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("builtin_decay_fixture");
        root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");
        entry->SetValue("functionName",kind?"Lifespan Minimum Radius Decay":"lifespan_decay");
        if(kind==2)entry->SetValue("minimum radius",2.0f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Operators.Count()==1);
        auto *op=definition->m_Operators[0];
        CHECK(op->GetWrittenAttributes()==0&&op->GetReadAttributes()==(kind?8u:0x102u)&&op->GetFilter()==4);
        {
            Collection c;(c.*Access(Init{}))(definition,0,1);c.SetNActiveParticles(count);
            c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(1);
            float lifetimeData[12],creationData[12],radiusData[12];
            for(int i=0;i<12;++i){lifetimeData[i]=lifetimes[i%8];creationData[i]=creation[i%8];radiusData[i]=radii[i%8];}
            auto &table=c.*Access(CurrentTable{});
            table.m_pAttributes[1]=lifetimeData;table.m_nFloatStrides[1]=constant?0:4;
            table.m_pAttributes[8]=creationData;table.m_nFloatStrides[8]=constant?0:4;
            table.m_pAttributes[3]=radiusData;table.m_nFloatStrides[3]=constant?0:4;
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            op->Operate(&c,0,nullptr); // Native decay ignores strength once scheduled.
            unsigned mask=kind==0?0x07u:(kind==1?0x87u:0x9fu);
            int expected=0,activeKilled=0;
            for(int i=0;i<c.m_nPaddedActiveParticles*4;++i)
            {
                const int lane=constant?i%4:i%8;
                if(mask&(1u<<lane))
                {
                    CHECK(kills[expected].nIndex==unsigned(i)&&kills[expected].nFlags==0);
                    ++expected;if(i<count)++activeKilled;
                }
            }
            CHECK((c.*Access(KillCount{}))==expected);
            (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==count-activeKilled);
            c.*Access(KillItems{})=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("60 built-in decay cases: parsed factories, defaults/override, lifetime boundary, radius, NaN/infinity, padded/constant attributes and compaction");
    return 0;
}
int TestAlphaVelocityDecayOperators()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleDecayOperators(owner);
    const float inf=std::numeric_limits<float>::infinity(),nan=std::numeric_limits<float>::quiet_NaN();
    struct Case {bool velocity,overrideValue;float threshold,dt;unsigned mask;};
    const Case cases[]={
        {false,false,0,0.5f,0x93}, {false,true,-1,0.5f,0x93},
        {false,true,0.25f,0.5f,0x9f}, {false,true,nan,0.5f,0},
        {false,true,inf,0.5f,0x9f},
        {true,false,1,0.5f,0x8f}, {true,false,1,0,0},
        {true,false,1,-0.5f,0xdf}, {true,true,2,0.5f,0x9f},
        {true,true,-1,0.5f,0}, {true,true,nan,0.5f,0},
    };
    const float alphaValues[]={0,0x1p-23f,0x1p-22f,0.5f,0.5f,nan,inf,-1};
    const float alpha2Values[]={1,1,1,0.5f,0,1,0,1};
    const float xValues[]={0,0.25f,0.5f,0.5001f,1,nan,inf,0};
    for(const auto &test:cases)for(int count=0;count<=9;++count)for(int constant=0;constant<2;++constant)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("alpha_velocity_decay_fixture");
        root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");
        entry->SetValue("functionName",test.velocity?"Lifespan Minimum Velocity Decay":"Lifespan Minimum Alpha Decay");
        if(test.overrideValue)entry->SetValue(test.velocity?"minimum velocity":"minimum alpha",test.threshold);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Operators.Count()==1);auto *op=definition->m_Operators[0];
        CHECK(op->GetWrittenAttributes()==0&&op->GetReadAttributes()==(test.velocity?5u:0x10080u)&&op->GetFilter()==4);
        {
            Collection c;(c.*Access(Init{}))(definition,0,1);c.SetNActiveParticles(count);c.m_flDt=test.dt;
            alignas(16) float alpha[12],alpha2[12],position[36]{},previous[36]{};
            for(int i=0;i<12;++i)
            {
                alpha[i]=alphaValues[i%8];alpha2[i]=alpha2Values[i%8];
                const int base=(i/4)*12+i%4;position[base]=xValues[i%8];
                if(i%8==7){position[base+4]=0.3f;position[base+8]=0.4f;}
            }
            auto &table=c.*Access(CurrentTable{});
            table.m_pAttributes[7]=alpha;table.m_nFloatStrides[7]=constant?0:4;
            table.m_pAttributes[16]=alpha2;table.m_nFloatStrides[16]=constant?0:4;
            table.m_pAttributes[0]=position;table.m_nFloatStrides[0]=constant?0:12;
            table.m_pAttributes[2]=previous;table.m_nFloatStrides[2]=constant?0:12;
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            op->Operate(&c,0,nullptr);
            int expected=0,activeKilled=0;
            for(int i=0;i<c.m_nPaddedActiveParticles*4;++i)
                if(test.mask&(1u<<(constant?i%4:i%8)))
                {
                    CHECK(kills[expected].nIndex==unsigned(i)&&kills[expected].nFlags==0);
                    ++expected;if(i<count)++activeKilled;
                }
            CHECK((c.*Access(KillCount{}))==expected);
            (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==count-activeKilled);
            c.*Access(KillItems{})=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("220 alpha/velocity decay cases: product alpha, epsilon, clamp, speed/reciprocal boundary, zero/negative dt, NaN/infinity, padded/constant attributes");
    return 0;
}
int TestMaintainCountDecayOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleDecayOperators(owner);
    struct Case {bool defaults;int cp,field;float scale;int target;};
    const Case cases[]={
        {true,-1,0,0,100}, {false,-1,0,0,2}, {false,-2,0,0,2},
        {false,0,0,0.5f,1}, {false,0,1,1.5f,3}, {false,0,2,2.5f,5},
        {false,64,2,1.5f,3}, {false,100,2,0.5f,1},
        {false,0,-10,0.5f,1}, {false,0,10,1.5f,3},
        {false,0,0,100,16}, {false,0,0,-1,-2}
    };
    for(const auto &test:cases)for(int delayed=0;delayed<2;++delayed)
    for(int nonzeroCreation=0;nonzeroCreation<2;++nonzeroCreation)for(int expired=0;expired<2;++expired)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("count_decay_fixture");
        root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Lifespan Maintain Count Decay");
        const float delay=delayed?2.0f:0.0f,created=nonzeroCreation?5.0f:0.0f;
        if(!test.defaults)
        {
            entry->SetValue("count to maintain",2);
            entry->SetValue("maintain count scale control point",test.cp);
            entry->SetValue("maintain count scale control point field",test.field);
        }
        entry->SetValue("decay delay",delay);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Operators.Count()==1);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x100&&op->GetWrittenAttributes()==2&&op->GetFilter()==4&&op->GetRequiredContextBytes()==4);
        {
            Collection c;(c.*Access(Init{}))(definition,0,1);c.SetNActiveParticles(4);c.m_flCurTime=10;
            for(int cp=0;cp<c.m_nNumControlPointsAllocated;++cp)
            {
                auto &point=c.m_pCPInfo[cp].m_ControlPoint.m_Position;point.Init(20,20,20);
                point[clamp(test.field,0,2)]=test.scale;
            }
            float lifetimes[4]={expired?0.0f:100.0f,100,100,100},creation[4]={created,created,created,created};
            auto &table=c.*Access(CurrentTable{});
            table.m_pAttributes[1]=lifetimes;table.m_nFloatStrides[1]=4;
            table.m_pAttributes[8]=creation;table.m_nFloatStrides[8]=4;
            int *scheduled=reinterpret_cast<int*>(c.m_pOperatorContextData+definition->m_nOperatorsCtxOffsets[0]);
            CHECK(*scheduled==0);
            KillListItem_t kills[8]{};c.*Access(KillItems{})=kills;
            const int shortened=clamp(4-test.target-expired,0,4-expired);
            op->Operate(&c,0,scheduled);
            CHECK((c.*Access(KillCount{}))==expired&&*scheduled==shortened);
            if(expired)CHECK(kills[0].nIndex==0&&kills[0].nFlags==0);
            for(int i=expired;i<4;++i)CHECK(lifetimes[i]==(i<expired+shortened?10+delay-created:100));
            (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==4-expired);
            // Repeated scheduling and the exact expiry boundary must not kill.
            op->Operate(&c,1,scheduled);CHECK((c.*Access(KillCount{}))==0&&*scheduled==shortened);
            c.m_flCurTime=10+delay;op->Operate(&c,1,scheduled);
            CHECK((c.*Access(KillCount{}))==0&&*scheduled==shortened);
            c.m_flCurTime+=0.01f;op->Operate(&c,1,scheduled);
            CHECK((c.*Access(KillCount{}))==shortened&&*scheduled==0);
            (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==4-expired-shortened);
            c.*Access(KillItems{})=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("96 maintain-count decay cases: defaults, CP/field clamps, scale/cap, delayed scheduling, strict expiry, nonzero creation time, existing deaths and repeated updates");
    return 0;
}
struct RandomQueries {using Type=int CParticleCollection::*;friend Type Access(RandomQueries);};
template struct MemberAccess<RandomQueries,&CParticleCollection::m_nRandomQueryCount>;
int TestRandomScalarInitializers()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleRandomInitializers(owner);
    const char *names[]={"Lifetime Random","Radius Random","Alpha Random","Trail Length Random","Rotation Random","Rotation Speed Random","Rotation Yaw Random","Scalar Random"};
    const char *minimumNames[]={"lifetime_min","radius_min","alpha_min","length_min","rotation_offset_min","rotation_speed_random_min","yaw_offset_min","min"};
    const char *maximumNames[]={"lifetime_max","radius_max","alpha_max","length_max","rotation_offset_max","rotation_speed_random_max","yaw_offset_max","max"};
    const char *exponentNames[]={"lifetime_random_exponent","radius_random_exponent","alpha_random_exponent","length_random_exponent","rotation_random_exponent","rotation_speed_random_exponent","yaw_random_exponent","exponent"};
    const int attributes[]={1,3,7,10,4,5,12,3},counts[]={0,1,15,16,17,20},starts[]={0,1,3};
    const float exponents[]={1,2,4.5f};
    int cases=0;
    for(int kind=0;kind<8;++kind)for(int flip=0;flip<(kind==4||kind==5?2:1);++flip)for(int custom=0;custom<2;++custom)for(int faded=0;faded<2;++faded)
    for(float exponent:exponents)for(int first:starts)for(int count:counts)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_initializer_fixture");
        root->SetValue("max_particles",48);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",names[kind]);
        if(custom)
        {
            if(kind==2){entry->SetValue(minimumNames[kind],64);entry->SetValue(maximumNames[kind],192);}
            else if(kind>=4&&kind<7)
            {
                entry->SetValue(minimumNames[kind],30.0f);entry->SetValue(maximumNames[kind],120.0f);
                entry->SetValue(kind==4?"rotation_initial":(kind==5?"rotation_speed_constant":"yaw_initial"),90.0f);
            }
            else {entry->SetValue(minimumNames[kind],2.0f);entry->SetValue(maximumNames[kind],7.0f);}
        }
        if(kind>=4&&kind<7)entry->SetValue("randomly_flip_direction",kind==6?true:flip!=0); // Unknown for yaw: must not enable inherited flip.
        entry->SetValue(exponentNames[kind],exponent);
        if(faded){entry->SetValue("operator start fadein",0.5f);entry->SetValue("operator end fadein",1.5f);}
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<attributes[kind]));
        CHECK(op->ShouldRun(true)&&op->ShouldRun(false));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(first+count);c.m_flCurTime=1;
            alignas(16) float output[48],expected[48];for(int i=0;i<48;++i)output[i]=expected[i]=-999;
            auto &table=c.*Access(CurrentTable{});table.m_pAttributes[attributes[kind]]=output;table.m_nFloatStrides[attributes[kind]]=4;
            CHECK((c.*Access(RandomQueries{}))==0);
            SeedRandSIMD(12345);
            op->InitNewParticles(&c,first,count,1<<attributes[kind],nullptr);
            float minimum=custom?(kind==2?64.0f*(1.0f/255):2.0f):((kind==0||kind==7)?0.0f:(kind==3?0.1f:1.0f));
            float maximum=custom?(kind==2?192.0f*(1.0f/255):7.0f):minimum;
            float constantAngle=0;
            if(kind>=4&&kind<7)
            {
                minimum=static_cast<float>((custom?30.0:0.0)*0.017453292519943295);
                maximum=static_cast<float>((custom?120.0:360.0)*0.017453292519943295);
                constantAngle=static_cast<float>((custom?90.0:0.0)*0.017453292519943295);
            }
            const float scalarMinimum=faded&&(kind<4||kind==7)?minimum*0.5f:minimum;
            const float scalarMaximum=faded&&(kind<4||kind==7)?maximum*0.5f:maximum;
            const float blockMinimum=faded?minimum*0.5f:minimum;
            const float blockMaximum=faded?maximum*0.5f:maximum;
            int scalarQueries=0;
            auto scalar=[&](int begin,int number)
            {
                for(int i=begin;i<begin+number;++i)
                {
                    float sample=s_pRandomFloats[(37+scalarQueries++)&RANDOM_FLOAT_MASK];
                    if(exponent!=1)sample=powf(sample,exponent);
                    expected[i]=scalarMinimum+sample*(scalarMaximum-scalarMinimum)+constantAngle;
                    if(flip&&s_pRandomFloats[(37+scalarQueries++)&RANDOM_FLOAT_MASK]<0.5f)expected[i]=-expected[i];
                }
            };
            SeedRandSIMD(12345);
            if(count<16)scalar(first,count);
            else
            {
                int position=first,remaining=count;
                if(first&3){int head=4-(first&3);scalar(position,head);position+=head;remaining-=head;}
                const int blocks=remaining/4;
                if(blocks)
                {
                    int context=GetSIMDRandContext();
                    for(int block=0;block<blocks;++block)
                    {
                        fltx4 samples=RandSIMD(context);
                        if(exponent!=1)samples=Pow_FixedPoint_Exponent_SIMD(samples,static_cast<int>(exponent));
                        fltx4 signs=flip?RandSIMD(context):Four_Ones;
                        for(int lane=0;lane<4;++lane)
                        {
                            float value=blockMinimum+SubFloat(samples,lane)*(blockMaximum-blockMinimum);
                            expected[position++]=SubFloat(signs,lane)<0.5f?-value:value;
                        }
                    }
                    ReleaseSIMDRandContext(context);
                }
                scalar(position,remaining%4);
            }
            CHECK((c.*Access(RandomQueries{}))==scalarQueries);
            for(int i=0;i<48;++i)
            {
                if(!(fabs(output[i]-expected[i])<0.00002f))fprintf(stderr,"random initializer kind=%d custom=%d faded=%d exponent=%g first=%d count=%d i=%d got=%g expected=%g\n",kind,custom,faded,exponent,first,count,i,output[i],expected[i]);
                CHECK(fabs(output[i]-expected[i])<0.00002f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==2160);
    g_pParticleSystemMgr=previousManager;
    puts("2160 scalar-field/lifetime/radius/alpha/trail/rotation/yaw initializer cases passed");
    return 0;
}







struct RampSampleOffset {using Type=int CParticleCollection::*;friend Type Access(RampSampleOffset);};
template struct MemberAccess<RampSampleOffset,&CParticleCollection::m_nOperatorRandomSampleOffset>;

int TestFadeAndDecay()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int range=0;range<4;++range)for(float startAlpha:{0.f,1.f,2.f})for(float endAlpha:{0.f,.3f})
    for(int count:{0,1,9})for(float strength:{0.f,1.f})for(bool constant:{false,true})
    {
        const float ranges[4][4]={{0,.5f,.5f,1},{0,.8f,.2f,.9f},{.8f,.2f,.4f,.1f},{.5f,.5f,.5f,.5f}};
        float times[4];for(int j=0;j<4;++j)times[j]=ranges[range][j];
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("fade_decay_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Alpha Fade and Decay");
        const char *names[]={"start_fade_in_time","end_fade_in_time","start_fade_out_time","end_fade_out_time"};
        if(range)for(int j=0;j<4;++j)entry->SetValue(names[j],times[j]);
        entry->SetValue("start_alpha",startAlpha);entry->SetValue("end_alpha",endAlpha);
        if(times[1]<times[0])times[1]=times[0];if(times[3]<times[2])times[3]=times[2];
        if(times[2]<times[0])std::swap(times[2],times[0]);if(times[3]<times[1])std::swap(times[3],times[1]);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName","Alpha Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x102&&op->GetWrittenAttributes()==0x80&&op->GetReadInitialAttributes()==0x80&&op->GetFilter()==0x44);
        definition->*Access(SimUpdated{})|=0x102;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;
            const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
            const float life[]={1,2,1,1,1,1,0,-1,nan,inf,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<(constant?4:12);++i)*c.GetInitialFloatAttributePtrForWrite(7,i)=float(i+1)*.1f;
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;expected[i]=.73f;*c.GetFloatAttributePtrForWrite(7,i)=expected[i];
            }
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(KillCount{})=0;op->Operate(&c,strength,nullptr);int killed=0;
                for(int i=0;i<12;++i)
                {
                    const float elapsed=1-creation[i];
                    const bool dead=life[i]<=elapsed;
                    const float age=elapsed*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0);
                    if(i<((count+3)/4)*4)
                    {
                        if(dead){CHECK(kills[killed].nIndex==i&&kills[killed].nFlags==0);++killed;}
                        else for(int fade=0;fade<2;++fade)
                        {
                            const float start=times[fade*2],end=times[fade*2+1];
                            if(!(start<=age&&age<end))continue;
                            float t=(age-start)*SubFloat(ReciprocalEstSIMD(ReplicateX4(end-start)),0);t=0>t?0:t;t=1<t?1:t;
                            const float initial=float((constant?i%4:i)+1)*.1f;
                            const float from=fade?initial:initial*startAlpha,to=fade?initial*endAlpha:initial;
                            expected[i]=(t*t*3-((t*2)*t)*t)*(to-from)+from;
                        }
                    }
                    const float actual=*c.GetFloatAttributePtr(7,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
                CHECK((c.*Access(KillCount{}))==killed);
            }
            c.*Access(KillItems{})=nullptr;c.*Access(KillCount{})=0;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==288);return 0;
}

int TestTracerFadeAndDecay()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(float dt:{0.f,.25f,2.f})
    for(int range=0;range<4;++range)for(float startAlpha:{0.f,1.f,2.f})for(float endAlpha:{0.f,.3f})
    for(int count:{0,1,9})for(float strength:{0.f,1.f})for(bool constant:{false,true})
    {
        const float ranges[4][4]={{0,.5f,.5f,1},{0,.8f,.2f,.9f},{.8f,.2f,.4f,.1f},{.5f,.5f,.5f,.5f}};
        float times[4];for(int j=0;j<4;++j)times[j]=ranges[range][j];
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("tracer_fade_decay_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Alpha Fade and Decay for Tracers");
        const char *names[]={"start_fade_in_time","end_fade_in_time","start_fade_out_time","end_fade_out_time"};
        if(range)for(int j=0;j<4;++j)entry->SetValue(names[j],times[j]);
        entry->SetValue("start_alpha",startAlpha);entry->SetValue("end_alpha",endAlpha);
        if(times[1]<times[0])times[1]=times[0];if(times[3]<times[2])times[3]=times[2];
        if(times[2]<times[0])std::swap(times[2],times[0]);if(times[3]<times[1])std::swap(times[3],times[1]);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName","Alpha Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x507&&op->GetWrittenAttributes()==0x481&&op->GetReadInitialAttributes()==0x80&&op->GetFilter()==0x44);
        definition->*Access(SimUpdated{})|=0x507;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=1;c.m_flDt=dt;
            const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
            const float life[]={1,2,1,1,1,1,0,-1,nan,inf,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<(constant?4:12);++i)*c.GetInitialFloatAttributePtrForWrite(7,i)=float(i+1)*.1f;
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;expected[i]=.73f;*c.GetFloatAttributePtrForWrite(7,i)=expected[i];
            }
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.m_flCurTime=1+repeat*dt;c.m_fl4CurTime=ReplicateX4(c.m_flCurTime);
                float positions[12][3],trails[12];
                for(int i=0;i<12;++i)
                {
                    trails[i]=i+1.f;*c.GetFloatAttributePtrForWrite(10,i)=trails[i];
                    for(int axis=0;axis<3;++axis)
                    {
                        positions[i][axis]=float(i*3+axis+10);
                        c.GetFloatAttributePtrForWrite(0,i)[axis*4]=positions[i][axis];
                        c.GetFloatAttributePtrForWrite(2,i)[axis*4]=float(i*3+axis);
                    }
                }
                c.*Access(KillCount{})=0;op->Operate(&c,strength,nullptr);int killed=0;
                for(int i=0;i<12;++i)
                {
                    const float elapsed=c.m_flCurTime-creation[i];
                    const bool dead=life[i]<=elapsed;
                    const float age=elapsed*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0);
                    if(i<((count+3)/4)*4)
                    {
                        if(dead)
                        {
                            const float previousAge=(c.m_flCurTime-dt)-creation[i];
                            if(life[i]<=previousAge){CHECK(kills[killed].nIndex==i&&kills[killed].nFlags==0);++killed;}
                            else if(previousAge<life[i])
                            {
                                const float fraction=(life[i]-previousAge)/dt;const int lane=i%4;
                                for(int axis=0;axis<3;++axis){const float previous=float(lane*3+axis);positions[lane][axis]=(positions[lane][axis]-previous)*fraction+previous;}
                                trails[lane]*=fraction;
                            }
                        }
                        else for(int fade=0;fade<2;++fade)
                        {
                            const float start=times[fade*2],end=times[fade*2+1];
                            if(!(start<=age&&age<end))continue;
                            float t=(age-start)*SubFloat(ReciprocalEstSIMD(ReplicateX4(end-start)),0);t=0>t?0:t;t=1<t?1:t;
                            const float initial=float((constant?i%4:i)+1)*.1f;
                            const float from=fade?initial:initial*startAlpha,to=fade?initial*endAlpha:initial;
                            expected[i]=(t*t*3-((t*2)*t)*t)*(to-from)+from;
                        }
                    }
                    const float actual=*c.GetFloatAttributePtr(7,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
                CHECK((c.*Access(KillCount{}))==killed);
                for(int i=0;i<12;++i)
                {
                    CHECK(std::fabs(*c.GetFloatAttributePtr(10,i)-trails[i])<.00001f);
                    for(int axis=0;axis<3;++axis)
                    {
                        CHECK(std::fabs(c.GetFloatAttributePtr(0,i)[axis*4]-positions[i][axis])<.00001f);
                        CHECK(c.GetFloatAttributePtr(2,i)[axis*4]==float(i*3+axis));
                    }
                }
            }
            c.*Access(KillItems{})=nullptr;c.*Access(KillCount{})=0;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==864);return 0;
}

int TestSimpleOscillation()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int field:{0,6,21,22,3,7,4,10,16})for(float time:{-2.f,0.f,1.25f})for(float dt:{-.25f,0.f,.5f})for(int count:{0,1,9})for(float strength:{0.f,1.f})
    {
        const bool vector=field==0||field==6||field==21||field==22;const int axes=vector?3:1;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("oscillation_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Oscillate Vector Simple":"Oscillate Scalar Simple");entry->SetValue("oscillation field",field);
        if(vector){entry->SetValue("oscillation rate",Vector(2,-3,4));entry->SetValue("oscillation frequency",Vector(1,-2,.5f));}
        else entry->SetValue("oscillation rate",2.f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<field)&&op->GetFilter()==(vector?0:8));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=99;c.m_flDt=dt;
            for(int lane=0;lane<4;++lane)SubFloat(c.m_fl4CurTime,lane)=time+float(lane)*.125f;
            float expected[12][3];for(int i=0;i<12;++i)for(int a=0;a<axes;++a){expected[i][a]=float(i+a)*.25f-1;c.GetFloatAttributePtrForWrite(field,i)[a*4]=expected[i][a];}
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)for(int a=0;a<axes;++a)
                {
                    if(i<((count+3)/4)*4)
                    {
                        const float rates[]={2,-3,4},frequencies[]={1,-2,.5f};
                        const float phase=((time+float(i%4)*.125f)*2+.5f)*frequencies[a];
                        float t=std::fmod(std::fabs(phase),2.f);const bool odd=t>=1;if(odd)t-=1;
                        float wave=t*(4-t*4);if((phase<0)!=odd)wave=-wave;
                        float value=expected[i][a]+(wave*rates[a])*(dt*strength);
                        if(vector){if((1u<<field)&0xc100c0u)value=clamp(value,0.f,1.f);}
                        else{const float minimum=field==4?-FLT_MAX:0,maximum=field==7||field==16?1:FLT_MAX;value=clamp(value,minimum,maximum);}
                        expected[i][a]=value;
                    }
                    CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected[i][a])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==486);return 0;
}


int TestPositionLock()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticlePositionLockOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool turn:{false,true})for(bool randomFade:{false,true})for(float exponent:{1.f,2.f})
    for(bool rotation:{false,true})for(bool fade:{false,true})for(float range:{0.f,20.f})
    for(float strength:{0.f,.5f,1.f})for(int count:{0,1,9})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("position_lock_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Lock to Control Point");
        entry->SetValue("lock rotation",rotation);entry->SetValue("distance fade range",range);
        if(fade){entry->SetValue("start_fadeout_min",.25f);entry->SetValue("start_fadeout_max",.25f);entry->SetValue("end_fadeout_min",.75f);entry->SetValue("end_fadeout_max",.75f);}
        if(fade&&randomFade){entry->SetValue("start_fadeout_min",.1f);entry->SetValue("start_fadeout_max",.4f);entry->SetValue("end_fadeout_min",.6f);entry->SetValue("end_fadeout_max",.9f);}
        entry->SetValue("start_fadeout_exponent",exponent);entry->SetValue("end_fadeout_exponent",exponent);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetRequiredContextBytes()==60&&op->GetWrittenAttributes()==5&&op->GetReadAttributes()==0x902);
        definition->*Access(SimUpdated{})|=0x102;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(0);c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(1);c.m_flDt=.5f;
            c.SetControlPoint(0,Vector(10,20,30));c.SetControlPointOrientation(0,Vector(1,0,0),Vector(0,-1,0),Vector(0,0,1));
            struct Context {Vector position;matrix3x4_t matrix;} context;
            op->InitializeContextData(&c,&context);CHECK(context.position==vec3_origin);
            op->Operate(&c,strength,&context);CHECK(context.position==Vector(10,20,30));
            c.SetNActiveParticles(count);
            float expected[12][3],oldExpected[12][3];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME,i)=i%3==0?.75f:0;
                *c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)=2.f;
                for(int a=0;a<3;++a){expected[i][a]=float((a+1)*10+i);oldExpected[i][a]=expected[i][a]-2;c.GetFloatAttributePtrForWrite(0,i)[a*4]=expected[i][a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=oldExpected[i][a];}
            }
            // Scalar lagged-additive stream, independent of the SIMD implementation.
            float randomRing[55][4];uint32 seed=27183;
            for(int k=0;k<55;++k)for(int lane=0;lane<4;++lane){randomRing[k][lane]=float(seed>>16)/65536.f;seed=(seed+1)*3141592621u;}
            int j=23,k=54;
            auto nextRandom=[&](float *out){for(int lane=0;lane<4;++lane){float v=randomRing[j][lane]+randomRing[k][lane];if(v>=1)v-=1;out[lane]=randomRing[k][lane]=v;}j=j?j-1:54;k=k?k-1:54;};
            SeedRandSIMD(27183);const int available=GetSIMDRandContext();CHECK(available==0);ReleaseSIMDRandContext(available);
            for(int step=1;step<=3;++step)
            {
                const Vector delta(2,-1,3),center=Vector(10,20,30)+delta*float(step);c.SetControlPoint(0,center);
                if(turn)
                {
                    const Vector directions[]={Vector(1,0,0),Vector(0,1,0),Vector(-1,0,0),Vector(0,-1,0)};
                    const Vector f=directions[step];c.SetControlPointOrientation(0,f,Vector(f.y,-f.x,0),Vector(0,0,1));
                }
                float weights[12]={};
                for(int block=0;block<(count+3)/4;++block)
                {
                    float starts[4]={},ends[4]={};if(fade){nextRandom(starts);nextRandom(ends);}
                    for(int lane=0;lane<4;++lane)
                    {
                        const int i=block*4+lane;const float elapsed=i%3==0?.25f:1.f;
                        const float age=elapsed*SubFloat(ReciprocalEstSIMD(ReplicateX4(2)),0);
                        const float sr=exponent==1?starts[lane]:starts[lane]*starts[lane],er=exponent==1?ends[lane]:ends[lane]*ends[lane];
                        const float start=randomFade?sr*(.4f-.1f)+.1f:.25f,end=randomFade?er*(.9f-.6f)+.6f:.75f;
                        weights[i]=fade?1-clamp((age-start)/(end-start),0.f,1.f):1;
                    }
                }
                op->Operate(&c,strength,&context);
                for(int i=0;i<12;++i)
                {
                    if(i<((count+3)&~3))
                    {
                        const float elapsed=i%3==0?.25f:1.f,birth=elapsed<.5f?elapsed/.5f:1;
                        const float age=elapsed*SubFloat(ReciprocalEstSIMD(ReplicateX4(2)),0);
                        const float fadeWeight=weights[i];
                        float move[3];for(int a=0;a<3;++a)move[a]=delta[a]*strength*birth*fadeWeight;
                        float distanceWeight=1,biasFraction=0;
                        if(range!=0)
                        {
                            float d[3];for(int a=0;a<3;++a)d[a]=expected[i][a]+move[a]-center[a];
                            const float fraction=std::min(1.f,std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2])/range);
                            biasFraction=fraction/((1-fraction)*3+1);distanceWeight=1-biasFraction;
                        }
                        float transformed[3],oldTransformed[3];
                        for(int a=0;a<3;++a){transformed[a]=expected[i][a]+delta[a];oldTransformed[a]=oldExpected[i][a]+delta[a];}
                        if(turn)
                        {
                            const Vector before=center-delta;
                            transformed[0]=center.x-(expected[i][1]-before.y);transformed[1]=center.y+(expected[i][0]-before.x);
                            oldTransformed[0]=center.x-(oldExpected[i][1]-before.y);oldTransformed[1]=center.y+(oldExpected[i][0]-before.x);
                        }
                        for(int a=0;a<3;++a)
                        {
                            const float rot=range?1-biasFraction*(fade?fadeWeight:strength):(fade?fadeWeight:strength);
                            const float change=rotation?(transformed[a]-expected[i][a])*rot*birth:move[a]*distanceWeight;
                            const float oldChange=rotation?(oldTransformed[a]-oldExpected[i][a])*rot*birth:move[a]*distanceWeight;
                            expected[i][a]+=change;oldExpected[i][a]+=oldChange;
                        }
                    }
                    for(int a=0;a<3;++a){if(!(std::fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected[i][a])<.0001f))fprintf(stderr,"lock rot=%d fade=%d range=%g strength=%g count=%d step=%d i=%d axis=%d actual=%g expected=%g\n",rotation,fade,range,strength,count,step,i,a,c.GetFloatAttributePtr(0,i)[a*4],expected[i][a]);CHECK(std::fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected[i][a])<.0001f);CHECK(std::fabs(c.GetFloatAttributePtr(2,i)[a*4]-oldExpected[i][a])<.0001f);}
                }
                CHECK(context.position==center);
                op->Operate(&c,strength,&context);
                for(int i=0;i<12;++i)for(int a=0;a<3;++a)CHECK(std::fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected[i][a])<.0001f);
            }
            float wantedRandom[4];nextRandom(wantedRandom);const fltx4 actualRandom=RandSIMD(0);
            for(int lane=0;lane<4;++lane)CHECK(SubFloat(actualRandom,lane)==wantedRandom[lane]);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==576);return 0;
}


int TestPositionLockOriginHistory()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticlePositionLockOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool rotation:{false,true})for(bool fade:{false,true})for(float strength:{.5f,1.f})for(int count:{0,1,9})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("position_lock_origin_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Lock to Control Point");entry->SetValue("lock rotation",rotation);
        if(fade){entry->SetValue("start_fadeout_min",0.f);entry->SetValue("start_fadeout_max",0.f);}
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(1);c.m_flDt=.5f;
            c.SetControlPoint(0,vec3_origin);c.SetControlPointOrientation(0,Vector(1,0,0),Vector(0,-1,0),Vector(0,0,1));
            struct Context {Vector position;matrix3x4_t matrix;} context;op->InitializeContextData(&c,&context);
            size_t creationStride,lifeStride;c.GetM128AttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,&creationStride);c.GetM128AttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,&lifeStride);
            CHECK(creationStride==0&&lifeStride==0);
            for(int lane=0;lane<4;++lane){*c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME,lane)=float(lane)*.25f;*c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION,lane)=2.f;}
            float expected[12][3];
            for(int i=0;i<12;++i)for(int a=0;a<3;++a){expected[i][a]=float(10*a+i);c.GetFloatAttributePtrForWrite(0,i)[a*4]=expected[i][a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=expected[i][a]-2;}
            const float centers[]={0,10,12,0,30,31,31,0};float previous=0;
            for(float center:centers)
            {
                c.SetControlPoint(0,Vector(center,0,0));op->Operate(&c,strength,&context);
                const float delta=previous==0?0:center-previous;
                for(int i=0;i<((count+3)&~3);++i)
                {
                    const float elapsed=1-float(i%4)*.25f,birth=std::min(1.f,elapsed/.5f);
                    const float weight=fade?1-elapsed*SubFloat(ReciprocalEstSIMD(ReplicateX4(2)),0):1;
                    expected[i][0]+=delta*birth*(rotation&&fade?weight:strength*weight);
                }
                for(int i=0;i<12;++i)for(int a=0;a<3;++a){CHECK(std::fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected[i][a])<.0001f);CHECK(std::fabs(c.GetFloatAttributePtr(2,i)[a*4]-(expected[i][a]-2))<.0001f);}
                CHECK(context.position==Vector(center,0,0));previous=center;
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==24);return 0;
}


int TestBoneLock()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleBoneLockOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(float start:{0.f,.5f,2.f})for(float end:{0.f,1.f,2.f})for(float strength:{0.f,.5f,1.f})for(int count:{0,1,9})for(int historyMode:{0,1,2})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("bone_lock_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Lock to Bone");entry->SetValue("lifetime fade start",start);entry->SetValue("lifetime fade end",end);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];CHECK(op->GetWrittenAttributes()==5&&op->GetReadAttributes()==0xc105);
        definition->*Access(SimUpdated{})|=0xc100;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=2;c.m_fl4CurTime=ReplicateX4(99);c.m_flDt=.5f;
            auto &info=c.ControlPointHitBox(0);info.m_flLastUpdateTime=2;info.m_nNumHitBoxes=historyMode?2:0;info.m_nNumPrevHitBoxes=historyMode==2?2:0;
            info.m_pHitBoxes=new ModelHitBoxInfo_t[2];info.m_pPrevBoxes=new ModelHitBoxInfo_t[2];
            for(int box=0;box<2;++box)
            {
                auto &old=info.m_pPrevBoxes[box];auto &now=info.m_pHitBoxes[box];
                old.m_vecBoxMins.Init(0,0,0);old.m_vecBoxMaxes.Init(2,4,6);SetIdentityMatrix(old.m_Transform);
                now.m_vecBoxMins.Init(1,2,3);now.m_vecBoxMaxes.Init(5,8,11);SetIdentityMatrix(now.m_Transform);
                now.m_Transform[0][0]=0;now.m_Transform[0][1]=-1;now.m_Transform[1][0]=1;now.m_Transform[1][1]=0;now.m_Transform[0][3]=float(10+box);
            }
            float expected[12][3];const float ages[]={-.25f,0,.25f,.5f,1.f,2.f};
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME,i)=2-ages[i%6];*c.GetIntAttributePtrForWrite(PARTICLE_ATTRIBUTE_HITBOX_INDEX,i)=i%4-1;
                for(int axis=0;axis<3;++axis){expected[i][axis]=float(i+axis);c.GetFloatAttributePtrForWrite(0,i)[axis*4]=expected[i][axis];c.GetFloatAttributePtrForWrite(2,i)[axis*4]=expected[i][axis]-3;c.GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ,i)[axis*4]=float(i+axis)*.1f;}
            }
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)
                {
                    const int box=i%4-1;const float age=ages[i%6];
                    if(i<count&&historyMode==2&&box>=0&&box<2&&age<(end<=0?1e20f:end))
                    {
                        const float x=float(i)*.1f,y=float(i+1)*.1f,z=float(i+2)*.1f;
                        const float movement[]={float(10+box)-(2+6*y)-2*x,(1+4*x)-4*y,3+8*z-6*z};
                        float weight=std::min(age,.5f)/.5f;
                        if(start<age)weight*=(1-(age-start)*(start<end?float(1.0/double(end-start)):0))*strength;
                        for(int axis=0;axis<3;++axis)expected[i][axis]+=movement[axis]*weight;
                    }
                    for(int axis=0;axis<3;++axis){CHECK(std::fabs(c.GetFloatAttributePtr(0,i)[axis*4]-expected[i][axis])<.0001f);CHECK(std::fabs(c.GetFloatAttributePtr(2,i)[axis*4]-(expected[i][axis]-3))<.0001f);}
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==243);return 0;
}


int TestCPDistance()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleCPDistanceOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int rangeCase:{0,1,2,3,4,5,6})for(bool cpOutput:{false,true})for(bool los:{false,true})for(float maximum:{-1.f,2.f,20.f})for(float fraction:{0.f,.25f,1.f})
    for(int flags:{0,1,2,3})for(int count:{0,1,9})for(float strength:{0.f,.5f,1.f})
    {
        const int field=(flags&1)?7:3,axis=flags%3;
        const float inf=std::numeric_limits<float>::infinity(),nan=std::numeric_limits<float>::quiet_NaN();
        const float lows[]={0,10,5,0,nan,0,inf},highs[]={10,0,5,0,10,inf,inf};
        const float inputLow=lows[rangeCase],inputHigh=highs[rangeCase];
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_distance_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",cpOutput?"Remap Distance Between Two Control Points to CP":"Remap Distance Between Two Control Points to Scalar");
        entry->SetValue("output field",field);entry->SetValue("output control point field",axis);entry->SetValue("distance minimum",inputLow);entry->SetValue("distance maximum",inputHigh);
        entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",3.f);entry->SetValue("ensure line of sight",los);entry->SetValue("Maximum Trace Length",maximum);
        entry->SetValue(cpOutput?"LOS Failure Scale":"LOS Failure Scalar",2.f);entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetFilter()==8&&op->GetReadControlPointMask()==(cpOutput?7u:3u));
        if(cpOutput)CHECK(op->ShouldRunBeforeEmitters());
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            const Vector start(10,20,30),end(10,23,34),initialCP(11,22,33);c.SetControlPoint(0,start);c.SetControlPoint(1,end);c.SetControlPoint(2,initialCP);
            float expected[12];
            if(!cpOutput)
            {
                for(int i=0;i<12;++i){expected[i]=float(i+1)*.25f;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];}
                for(int lane=0;lane<4;++lane)*c.GetInitialFloatAttributePtrForWrite(field,lane)=float(lane+2);
            }
            query.fraction=fraction;query.calls.clear();
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                CHECK(query.calls.size()==size_t(los?repeat+1:0));
                if(los)
                {
                    const auto &call=query.calls.back();CHECK(call.start==start&&call.mask==0x02004081&&call.ignore==nullptr&&call.group==17);
                    Vector expectedEnd=end;
                    if(maximum==2){const double norm=std::sqrt(10.0*10+23.0*23+34.0*34);for(int a=0;a<3;++a)expectedEnd[a]=start[a]+float(double(end[a])/norm)*2;}
                    for(int a=0;a<3;++a)CHECK(std::fabs(call.end[a]-expectedEnd[a])<.0001f);
                }
                const float distance=los&&fraction!=1?2*fraction*5:5;
                const float outLow=(!cpOutput&&field==7)?0.f:-2.f,outHigh=(!cpOutput&&field==7)?1.f:3.f;
                float value;
                if(inputLow==inputHigh)value=(distance-inputHigh)>=0?outHigh:outLow;
                else{float t=(distance-inputLow)/(inputHigh-inputLow);if(t<0)t=0;if(t>1)t=1;value=outLow+(outHigh-outLow)*t;}
                if(cpOutput)
                {
                    const Vector actual=c.GetControlPointAtCurrentTime(2);for(int a=0;a<3;++a)CHECK((a==axis&&std::isnan(value))?std::isnan(actual[a]):std::fabs(actual[a]-(a==axis?value:initialCP[a]))<.0001f);
                }
                else for(int i=0;i<12;++i)
                {
                    if(i<count){float mapped=value;if(flags&1)mapped*=float(i%4+2);if(flags&2)mapped*=expected[i];expected[i]+=(mapped-expected[i])*strength;}
                    CHECK(std::isnan(expected[i])?std::isnan(*c.GetFloatAttributePtr(field,i)):std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.0001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==9072);return 0;
}


int TestSequentialDifference()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSequentialDifferenceOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int field:{3,7})for(int flags=0;flags<8;++flags)for(int range=0;range<3;++range)for(int count:{0,1,9})for(bool shared:{false,true})for(bool sentinel:{false,true})for(float strength:{0.f,1.f})
    {
        const float low=range==0?1.f:range==1?5.f:2.f,high=range==0?5.f:range==1?1.f:2.f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sequential_difference_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Difference of Sequential Particle Vector to Scalar");entry->SetValue("input field",0);entry->SetValue("output field",field);
        entry->SetValue("difference minimum",low);entry->SetValue("difference maximum",high);entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",6.f);
        entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("only active within specified difference",bool(flags&2));entry->SetValue("also set ouput to previous particle",bool(flags&4));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];if(!shared)definition->*Access(SimUpdated{})|=1;
        CHECK(op->GetReadAttributes()==1&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==0&&op->GetFilter()==8);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);float expected[12];Vector positions[12];
            const float x[12]={1,2,20,4,6,9,50,10,13,14,15,16};
            for(int i=0;i<12;++i){expected[i]=float(i+1)*.125f;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];}
            for(int i=0;i<(shared?4:12);++i)
            {
                positions[i]=sentinel&&(i==0||i==4)?vec3_invalid:Vector(x[i],0,0);
                for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(0,i)[a*4]=positions[i][a];
            }
            if(shared)for(int i=4;i<12;++i)positions[i]=positions[i%4];
            for(int frame=0;frame<2;++frame)
            {
                int anchor=-1;
                for(int i=0;i<count;++i)
                {
                    if(anchor<0||positions[anchor]==vec3_invalid){anchor=i;continue;}
                    const Vector delta=positions[anchor]-positions[i];const float distance=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
                    if((flags&2)&&(low>distance||distance>high))continue;
                    float fraction=low==high?(distance-high>=0?1.f:0.f):(distance-low)/(high-low);fraction=std::max(0.f,std::min(1.f,fraction));
                    const float mapped=field==7?fraction:-2+8*fraction;
                    expected[i]=flags&1?expected[i]*mapped:mapped;if(flags&4)expected[anchor]*=mapped;anchor=i;
                }
                op->Operate(&c,strength,nullptr);for(int i=0;i<12;++i)CHECK(std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.0001f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==1152);return 0;
}

int TestDotRemap()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleDotRemapOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int field:{3,7,11})for(int flags=0;flags<8;++flags)for(bool velocity:{false,true})for(int geometry=0;geometry<3;++geometry)for(int range=0;range<4;++range)for(int count:{0,1,9})for(float strength:{0.f,1.f})
    {
        const float low=range==0?-1.f:range==1?.25f:range==2?1.f:0.f,high=range==0?1.f:range==1?.75f:range==2?-1.f:0.f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("dot_remap_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Dot Product to Scalar");entry->SetValue("first input control point",0);entry->SetValue("second input control point",1);entry->SetValue("output field",field);entry->SetValue("use particle velocity for first input",velocity);
        entry->SetValue("input minimum (-1 to 1)",low);entry->SetValue("input maximum (-1 to 1)",high);entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",6.f);
        entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));entry->SetValue("only active within specified input range",bool(flags&4));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=5;
        CHECK(op->GetReadAttributes()==5&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(flags&1?1u<<field:0)&&op->GetReadControlPointMask()==3&&op->GetFilter()==8);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            const Vector forward=geometry==0?Vector(0,1,0):geometry==1?Vector(.6f,.8f,0):Vector(-.6f,.8f,0);
            c.SetControlPointOrientation(0,Vector(1,0,0),Vector(0,-1,0),Vector(0,0,1));c.SetControlPointOrientation(1,forward,Vector(forward.y,-forward.x,0),Vector(0,0,1));
            float expected[12],eligibility[12];
            for(int i=0;i<12;++i)
            {
                const Vector motion=i%4==0?Vector(1,0,0):i%4==1?Vector(-1,0,0):i%4==2?Vector(0,1,0):vec3_origin;
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=motion[a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=0;}
                expected[i]=float(i+1)*.125f;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];
                if(flags&1)*c.GetInitialFloatAttributePtrForWrite(field,i)=float(i%4+1)*.5f;
                eligibility[i]=(forward.x*motion.x+forward.y*motion.y)/std::sqrt(motion.x*motion.x+motion.y*motion.y+FLT_EPSILON);
            }
            float fraction=low==high?(forward.x-high>=0?1.f:0.f):(forward.x-low)/(high-low);fraction=std::max(0.f,std::min(1.f,fraction));
            const float mapped=field==7?fraction:-2+8*fraction;
            for(int frame=0;frame<2;++frame)
            {
                for(int i=0;i<count;++i)
                {
                    const float gate=velocity?eligibility[i]:forward.x;if((flags&4)&&(low>gate||gate>high))continue;
                    float value=mapped;if(flags&1)value*=float(i%4+1)*.5f;if(flags&2)value*=expected[i];if(field==11)value=float(int(value));expected[i]=value;
                }
                op->Operate(&c,strength,nullptr);for(int i=0;i<12;++i)CHECK(std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.0001f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==3456);return 0;
}

int TestDirectionToCP()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleDirectionToCPOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int cp:{0,63})for(int field:{0,6})for(bool normalized:{false,true})for(float scale:{-2.f,0.f,3.f})for(int angle:{0,90,-90,180})for(int count:{0,1,9})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("direction_to_cp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Direction to CP to Vector");entry->SetValue("control point",cp);entry->SetValue("output field",field);entry->SetValue("scale factor",scale);entry->SetValue("normalize",normalized);entry->SetValue("offset axis",Vector(0,0,1));entry->SetValue("offset rotation",float(angle));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=1;
        CHECK(op->GetReadAttributes()==3&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadControlPointMask()==(uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=123;c.m_flPreviousDt=.5f;
            const Vector control(10,20,30);c.SetControlPoint(cp,control);Vector positions[12],expected[12];
            for(int i=0;i<12;++i)
            {
                positions[i]=control+Vector(float(3*i),float(4*i),0);expected[i]=field==0?positions[i]:Vector(9,8,7);
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=positions[i][a];c.GetFloatAttributePtrForWrite(field,i)[a*4]=expected[i][a];}
            }
            for(int frame=0;frame<2;++frame)
            {
                const int padded=(count+3)&~3;
                for(int i=0;i<padded;++i)
                {
                    const Vector d=positions[i]-control;
                    Vector rotated=angle==0?d:angle==90?Vector(-d.y,d.x,d.z):angle==-90?Vector(d.y,-d.x,d.z):Vector(-d.x,-d.y,d.z);
                    if(normalized)
                    {
                        const float length=std::sqrt((rotated.y*rotated.y+rotated.x*rotated.x)+rotated.z*rotated.z);
                        if(length==0)rotated.Init(std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::quiet_NaN());
                        else rotated/=length;
                    }
                    expected[i]=rotated*(normalized?scale:scale*2);
                }
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)for(int a=0;a<3;++a)
                {
                    const float actual=c.GetFloatAttributePtr(field,i)[a*4];
                    CHECK((std::isnan(expected[i][a])&&std::isnan(actual))||std::fabs(actual-expected[i][a])<.001f);
                    if(field==0)positions[i][a]=actual;
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==576);return 0;
}

int TestParticleSpeedRemap()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSpeedOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN();
    for(int field:{3,7})for(int flags=0;flags<4;++flags)for(int range=0;range<4;++range)for(float dt:{-.5f,0.f,.5f,nan})for(int count:{0,1,9})for(float strength:{0.f,.5f,1.f})for(bool shared:{false,true})
    {
        const float rawLow=range==0?-2.f:range==1?20.f:range==2?5.f:nan,rawHigh=range==0?20.f:range==1?-2.f:range==2?5.f:20.f;
        const float low=rawLow<.001?.001f:rawLow,high=rawHigh<.001?.001f:rawHigh;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("particle_speed_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Speed to Scalar");entry->SetValue("output field",field);
        entry->SetValue("input minimum",rawLow);entry->SetValue("input maximum",rawHigh);entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",6.f);
        entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];if(!shared)definition->*Access(SimUpdated{})|=5;
        CHECK(op->GetReadAttributes()==5&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(1u<<field)&&op->GetFilter()==8);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=dt;c.m_flPreviousDt=123;float expected[12];
            for(int i=0;i<12;++i)
            {
                expected[i]=float(i+1)*.125f;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];
                *c.GetInitialFloatAttributePtrForWrite(field,i)=float(i%4+1)*.5f;
            }
            for(int frame=0;frame<2;++frame)
            {
                for(int i=0;i<(shared?4:12);++i)
                {
                    float *pos=c.GetFloatAttributePtrForWrite(0,i),*prev=c.GetFloatAttributePtrForWrite(2,i);
                    pos[0]=float(3*(i+frame));pos[4]=float(4*(i+frame));pos[8]=0;prev[0]=prev[4]=prev[8]=0;
                }
                const int padded=(count+3)&~3;
                for(int i=0;i<padded;++i)
                {
                    const float speed=float(5*((shared?i%4:i)+frame))/dt;
                    float weight=(speed-low)/(low==high?1.f:high-low);
                    if(weight<0)weight=0;else if(weight>1)weight=1;
                    float value=field==7?weight:-2+8*weight;
                    if(flags&1)value*=float(i%4+1)*.5f;if(flags&2)value*=expected[i];expected[i]=(value-expected[i])*strength+expected[i];
                }
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i){const float actual=*c.GetFloatAttributePtr(field,i);CHECK((std::isnan(expected[i])&&std::isnan(actual))||std::fabs(actual-expected[i])<.0001f);}
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==2304);return 0;
}

int TestCPSpeedRemap()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPSpeedOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for(int output:{-1,0,1,63})for(int axis:{0,1,2})for(int range=0;range<3;++range)for(float dt:{-.5f,0.f,.5f,inf,nan})for(int count:{0,1})for(float strength:{0.f,1.f})
    {
        const float low=range==0?0.f:range==1?20.f:10.f,high=range==0?20.f:range==1?0.f:10.f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_speed_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap CP Speed to CP");entry->SetValue("input control point",0);entry->SetValue("output control point",output);entry->SetValue("Output field 0-2 X/Y/Z",axis);
        entry->SetValue("input minimum",low);entry->SetValue("input maximum",high);entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",6.f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0&&op->GetFilter()==0x400&&op->ShouldRunBeforeEmitters());
        CHECK(op->GetReadControlPointMask()==(uint64(1)|(output>0?uint64(1)<<output:0)));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=123;c.m_flPreviousDt=dt;
            for(int frame=0;frame<3;++frame)
            {
                const Vector previous(10,20,30),input=previous+Vector(float(3*frame),float(4*frame),0);
                const int target=output<0?0:output;
                c.SetControlPoint(target,Vector(7,8,9));c.SetControlPoint(0,input);c.m_pCPInfo[0].m_ControlPoint.m_PrevPosition=previous;
                Vector expected=c.GetControlPointAtCurrentTime(target);
                if(output>0)
                {
                    const float speed=float(5*frame)/dt;float mapped;
                    if(low==high)mapped=speed-high>=0?6.f:-2.f;
                    else{float weight=(speed-low)/(high-low);if(weight<0)weight=0;else if(weight>1)weight=1;mapped=-2+8*weight;}
                    expected[axis]=mapped;
                }
                op->Operate(&c,strength,nullptr);const Vector actual=c.GetControlPointAtCurrentTime(target);
                for(int a=0;a<3;++a)CHECK((std::isnan(expected[a])&&std::isnan(actual[a]))||actual[a]==expected[a]||std::fabs(actual[a]-expected[a])<.0001f);
                CHECK(c.GetControlPointAtCurrentTime(0)==input);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==720);return 0;
}

int TestCPVelocityVector()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPVelocityVectorOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for(int cp:{0,63})for(int field:{0,6})for(bool normalized:{false,true})for(float scale:{-2.f,0.f,3.f})for(float dt:{-.5f,0.f,1e-22f,.5f,inf,nan})for(int count:{0,1,9})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_velocity_vector_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap CP Velocity to Vector");entry->SetValue("control point",cp);entry->SetValue("output field",field);entry->SetValue("scale factor",scale);entry->SetValue("normalize",normalized);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadControlPointMask()==(uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=123;c.m_flPreviousDt=dt;
            for(int frame=0;frame<3;++frame)
            {
                const Vector previous(10,20,30),movement=frame==0?Vector(3,4,0):frame==1?Vector(-3,0,4):vec3_origin;
                c.SetControlPoint(cp,previous+movement);c.m_pCPInfo[cp].m_ControlPoint.m_PrevPosition=previous;
                for(int i=0;i<12;++i)for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(field,i)[a*4]=float(i+a+17);
                const double divisor=normalized?5.0:(1e-20>double(dt)?1e-20:double(dt));
                Vector wanted=movement;
                if(normalized){if(frame!=2)wanted*=.2f;wanted*=scale;}
                else wanted*=float(double(scale)/divisor);
                op->Operate(&c,strength,nullptr);const int padded=(count+3)&~3;
                for(int i=0;i<12;++i)for(int a=0;a<3;++a)
                {
                    const float expected=i<padded?wanted[a]:float(i+a+17),actual=c.GetFloatAttributePtr(field,i)[a*4];
                    CHECK((std::isnan(expected)&&std::isnan(actual))||actual==expected||std::fabs(actual-expected)<=std::max(1.f,std::fabs(expected))*.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==864);return 0;
}

int TestCPVectorRemap()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPVectorOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int field:{0,2,6})for(int flags=0;flags<16;++flags)for(bool local:{false,true})for(bool gate:{false,true})for(int count:{0,1,9})for(float strength:{0.f,1.f})for(float dt:{0.f,-.25f,.25f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_vector_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Control Point to Vector");entry->SetValue("input control point number",1);entry->SetValue("output field",field);entry->SetValue("local space CP",local?2:-1);
        entry->SetValue("input minimum",Vector(0,0,0));entry->SetValue("input maximum",Vector(2,4,6));entry->SetValue("output minimum",Vector(-2,.25f,1));entry->SetValue("output maximum",Vector(2,1.5f,3));
        entry->SetValue("emitter lifetime start time (seconds)",gate?.5f:-1.f);entry->SetValue("emitter lifetime end time (seconds)",1.f);
        entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));entry->SetValue("offset position",bool(flags&4));entry->SetValue("accelerate position",bool(flags&8));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=0x100;
        CHECK(op->GetReadAttributes()==0x100&&op->GetWrittenAttributes()==((1u<<field)|4)&&op->GetReadInitialAttributes()==(flags&1?1u<<field:0)&&op->GetReadControlPointMask()==(local?6:2));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=0;c.m_flDt=dt;
            float expected[12][3],previous[12][3];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(8,i)=float(i)*.25f;
                for(int a=0;a<3;++a)
                {
                    expected[i][a]=float(i+a+1)*.125f;previous[i][a]=field==2?expected[i][a]:float(i+a+9)*.125f;
                    c.GetFloatAttributePtrForWrite(field,i)[a*4]=expected[i][a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=previous[i][a];
                    if(flags&1)c.GetInitialFloatAttributePtrForWrite(field,i)[a*4]=float(i%4+a+1)*.25f;
                }
            }
            c.SetControlPoint(2,Vector(100,200,300));c.SetControlPointOrientation(2,Vector(0,1,0),Vector(1,0,0),Vector(0,0,1));
            for(int frame=0;frame<2;++frame)
            {
                const Vector input=frame?Vector(0,4,9):Vector(1,1,3);c.SetControlPoint(1,input);c.m_pCPInfo[1].m_ControlPoint.m_PrevPosition=input;
                const float lo[3]={local?-.25f:-2.f,local?-2.f:.25f,1.f},hi[3]={local?-1.5f:2.f,local?2.f:1.5f,3.f};
                const float fraction[3]={frame?0.f:.5f,frame?1.f:.25f,frame?1.f:.5f};
                for(int i=0;i<count;++i)
                {
                    if(gate&&(i*.25f<.5f||i*.25f>=1.f))continue;
                    float value[3];const float currentX=expected[i][0];
                    for(int a=0;a<3;++a)
                    {
                        value[a]=lo[a]+(hi[a]-lo[a])*fraction[a];
                        if(flags&1)value[a]*=float(i%4+a+1)*.25f;
                        if(flags&2)value[a]*=currentX;
                    }
                    for(int a=0;a<3;++a)
                    {
                        if(field==6){expected[i][a]=std::max(0.f,std::min(1.f,value[a]));continue;}
                        const float oldPrevious=previous[i][a];
                        if(flags&4)value[a]+=expected[i][a];
                        expected[i][a]=flags&8?(flags&4?dt*value[a]+value[a]:dt*value[a]):value[a];
                        if(!(flags&8)||(flags&4))previous[i][a]=flags&4?oldPrevious+value[a]:value[a];
                        else if(field==2)previous[i][a]=expected[i][a];
                        if(field==2)expected[i][a]=previous[i][a];
                    }
                }
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)for(int a=0;a<3;++a)
                {
                    CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected[i][a])<.0001f);
                    CHECK(std::fabs(c.GetFloatAttributePtr(2,i)[a*4]-previous[i][a])<.0001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==3456);return 0;
}

int TestCPScalarRemap()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPScalarOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int field:{3,7,11,14})for(int axis:{-1,0,1,5})for(int flags=0;flags<4;++flags)for(int gate=0;gate<4;++gate)for(int count:{0,1,9})for(float strength:{0.f,1.f})
    {
        const float start=gate==0?-1.f:gate==3?1.f:0.f,end=gate==1?-1.f:1.f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_scalar_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Control Point to Scalar");entry->SetValue("input control point number",1);entry->SetValue("output field",field);entry->SetValue("input field 0-2 X/Y/Z",axis);
        entry->SetValue("input minimum",0.f);entry->SetValue("input maximum",2.f);entry->SetValue("output minimum",-3.f);entry->SetValue("output maximum",5.f);
        entry->SetValue("emitter lifetime start time (seconds)",start);entry->SetValue("emitter lifetime end time (seconds)",end);
        entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=0x100;
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(flags&1?1u<<field:0)&&op->GetFilter()==8&&op->GetReadControlPointMask()==2);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=100;
            float expected[12],creation[12];
            for(int i=0;i<12;++i){expected[i]=float(i+1)*.25f;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];creation[i]=i%6==5?std::numeric_limits<float>::quiet_NaN():float(i%6-1)*.5f;*c.GetFloatAttributePtrForWrite(8,i)=creation[i];}
            if(flags&1)for(int i=0;i<12;++i)*c.GetInitialFloatAttributePtrForWrite(field,i)=float(i%4+1)*.5f;
            for(int frame=0;frame<3;++frame)
            {
                const Vector cp(float(frame-1),float(frame),float(frame+1));c.SetControlPoint(1,cp);
                const float input=cp[clamp(axis,0,2)],fraction=std::max(0.f,std::min(1.f,input/2));
                const float mapped=field==7?fraction:-3+8*fraction;
                for(int i=0;i<count;++i)
                {
                    if((start>creation[i]||creation[i]>=end)&&start!=-1&&end!=-1)continue;
                    float value=mapped;if(flags&1)value*=float(i%4+1)*.5f;if(flags&2)value*=expected[i];
                    if(field==11||field==14)value=float(int(value));expected[i]=value;
                }
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i){if(!(std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.0001f))fprintf(stderr,"CP scalar field=%d axis=%d flags=%d gate=%d count=%d frame=%d i=%d got=%g want=%g\n",field,axis,flags,gate,count,frame,i,*c.GetFloatAttributePtr(field,i),expected[i]);CHECK(std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.0001f);}
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==1536);return 0;
}

int TestCPDirectionVector()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPDirectionOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int cp:{0,1,63})for(int field:{0,6,21})for(float scale:{-2.f,0.f,.5f,3.f})for(int count:{0,1,5,9})for(float strength:{0.f,.25f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_direction_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Control Point Direction to Vector");entry->SetValue("control point number",cp);entry->SetValue("output field",field);entry->SetValue("scale factor",scale);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadControlPointMask()==(uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            for(int frame=0;frame<3;++frame)
            {
                const Vector forward=frame==0?Vector(1,0,0):frame==1?Vector(0,1,0):Vector(.6f,0,.8f);
                const Vector right=frame==1?Vector(1,0,0):Vector(0,-1,0),up=frame==1?Vector(0,0,1):Vector(-forward.z,0,forward.x);
                c.SetControlPoint(cp,Vector(100,-200,300));c.SetControlPointOrientation(cp,forward,right,up);
                for(int i=0;i<12;++i)for(int axis=0;axis<3;++axis)c.GetFloatAttributePtrForWrite(field,i)[axis*4]=float(i+axis+17);
                op->Operate(&c,strength,nullptr);
                const int padded=(count+3)&~3;
                for(int i=0;i<12;++i)for(int axis=0;axis<3;++axis)
                {
                    const float wanted=i<padded?forward[axis]*scale:float(i+axis+17);
                    CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[axis*4]-wanted)<.00001f);
                }
                CHECK(c.GetControlPointAtCurrentTime(cp)==Vector(100,-200,300));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==432);return 0;
}

int TestAverageScalar()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleAverageScalarOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int cp:{0,1,63})for(int field:{3,7,16})for(bool shared:{false,true})for(int range=0;range<4;++range)for(int count:{0,1,5,9})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("average_scalar_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Average Scalar Value to CP");entry->SetValue("output control point",cp);entry->SetValue("Scalar field",field);
        const float low=range==0?0:range==1?8:range==2?4:std::numeric_limits<float>::quiet_NaN(),high=range==0?8:range==1?0:range==2?4:8;
        entry->SetValue("input volume minimum",low);entry->SetValue("input volume maximum",high);entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",6.f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        if(!shared)definition->*Access(SimUpdated{})|=1u<<field;
        CHECK(op->GetReadAttributes()==(1u<<field)&&op->GetWrittenAttributes()==0&&op->GetFilter()==0x400&&op->ShouldRunBeforeEmitters());
        CHECK(op->GetReadControlPointMask()==(uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            for(int frame=0;frame<3;++frame)
            {
                c.SetControlPoint(cp,Vector(9,8,7));
                for(int i=0;i<(shared?4:12);++i)*c.GetFloatAttributePtrForWrite(field,i)=float(i+frame-2);
                // Inactive lanes must not affect the average, including the partial final block.
                if(!shared)for(int i=count;i<12;++i)*c.GetFloatAttributePtrForWrite(field,i)=99999.f;
                float sum=0;for(int i=0;i<count;++i)sum+=float((shared?i%4:i)+frame-2);
                const float average=sum/float(count);float wanted;
                if(low==high)wanted=average-high>=0?6.f:-2.f;
                else{float weight=(average-low)/(high-low);if(weight<0)weight=0;else if(weight>1)weight=1;wanted=-2+8*weight;}
                op->Operate(&c,strength,nullptr);const Vector actual=c.GetControlPointAtCurrentTime(cp);
                CHECK((std::isnan(wanted)&&std::isnan(actual.x))||std::fabs(actual.x-wanted)<.0001f);CHECK(actual.y==0&&actual.z==0);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==576);return 0;
}

int TestBoundsVolume()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleBoundsVolumeOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int cp:{-1,0,63})for(int shape=0;shape<6;++shape)for(int range=0;range<5;++range)for(int count:{0,1})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("bounds_volume_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Particle BBox Volume to CP");entry->SetValue("output control point",cp);
        const float low=range==0?0:range==1?12:range==2?4:range==3?0:std::numeric_limits<float>::quiet_NaN();
        const float high=range==0?12:range==1?0:range==2?4:range==3?0:12;
        entry->SetValue("input volume minimum in cubic units",low);entry->SetValue("input volume maximum in cubic units",high);
        entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",6.f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0&&op->GetFilter()==0x400&&op->ShouldRunBeforeEmitters());
        CHECK(op->GetReadControlPointMask()==(cp<0?0:uint64(1)<<cp));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);const int target=cp<0?0:cp;
            for(int frame=0;frame<2;++frame)
            {
                c.SetControlPoint(target,Vector(9,8,7));const float scale=frame?2.f:1.f;
                Vector extent(2*scale,4*scale,8*scale);
                if(shape==1)extent.x=0;
                if(shape==2)extent.x=-extent.x;
                if(shape==3){extent.x=-extent.x;extent.y=-extent.y;}
                if(shape==4)extent.x=std::numeric_limits<float>::infinity();
                if(shape==5)extent.x=std::numeric_limits<float>::quiet_NaN();
                const Vector origin(10,-20,30);c.SetTestBounds(origin,origin+extent);op->Operate(&c,strength,nullptr);
                const Vector actual=c.GetControlPointAtCurrentTime(target);
                if(cp<0){CHECK(actual==Vector(9,8,7));continue;}
                const float volume=(extent.y*extent.x)*extent.z;
                const float dimension=float(std::pow(double(volume),0.3333333432674407958984375));
                float wanted;
                if(low==high)wanted=dimension-high>=0?6.f:-2.f;
                else{float weight=(dimension-low)/(high-low);if(weight<0)weight=0;else if(weight>1)weight=1;wanted=-2+8*weight;}
                CHECK((std::isnan(wanted)&&std::isnan(actual.x))||std::fabs(actual.x-wanted)<.0001f);
                CHECK(actual.y==0&&actual.z==0);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==360);return 0;
}

int TestCPOrientation()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleCPOrientationOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool rotate:{false,true})for(int cp:{0,63})for(bool local:{false,true})for(int motion:{0,1,2,3})for(int count:{0,1})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_orientation_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",rotate?"Set Control Point Rotation":"Set CP Orientation to CP Direction");
        const float rate=motion==0?0.f:motion==1?90.f:motion==2?-90.f:180.f;
        entry->SetValue("Control Point",cp);entry->SetValue("Local Space Control Point",local?1:-1);
        entry->SetValue("Rotation Axis",Vector(0,0,5));entry->SetValue("Rotation Rate",rate);
        entry->SetValue("input control point",cp);entry->SetValue("output control point",local?1:cp);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0&&op->GetFilter()==0);
        CHECK(op->ShouldRunBeforeEmitters()==rotate);
        CHECK(op->GetReadControlPointMask()==((uint64(1)<<cp)|(local?2:0)));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            c.SetControlPoint(cp,Vector(10,20,30));c.SetControlPointOrientation(cp,Vector(1,0,0),Vector(0,-1,0),Vector(0,0,1));
            if(local){c.SetControlPoint(1,Vector(500,600,700));c.SetControlPointOrientation(1,Vector(0,0,-1),Vector(0,-1,0),Vector(1,0,0));}
            float totalAngle=0;
            for(int frame=0;frame<3;++frame)
            {
                c.m_flDt=frame==0?.25f:frame==1?-.5f:0.f;
                const Vector delta=motion==0?Vector(0,0,0):motion==1?Vector(3,0,0):motion==2?Vector(0,0,-4):Vector(3,4,0);
                c.m_pCPInfo[cp].m_ControlPoint.m_PrevPosition=c.GetControlPointAtCurrentTime(cp)-delta;
                op->Operate(&c,strength,nullptr);
                Vector forward,right,up;c.GetControlPointOrientationAtCurrentTime(rotate?cp:local?1:cp,&forward,&right,&up);
                Vector wantedForward,wantedRight,wantedUp;
                if(rotate)
                {
                    totalAngle+=rate*c.m_flDt;const float radians=totalAngle*float(M_PI/180.0);
                    const float cosine=cosf(radians),sine=sinf(radians);
                    wantedForward=local?Vector(1,0,0):Vector(cosine,sine,0);
                    wantedRight=local?Vector(0,-cosine,-sine):Vector(sine,-cosine,0);
                    wantedUp=local?Vector(0,-sine,cosine):Vector(0,0,1);
                }
                else
                {
                    wantedForward=delta;VectorNormalize(wantedForward);VectorVectors(wantedForward,wantedRight,wantedUp);
                }
                CHECK((forward-wantedForward).Length()<.0002f&&(right-wantedRight).Length()<.0002f&&(up-wantedUp).Length()<.0002f);
                CHECK(c.GetControlPointAtCurrentTime(cp)==Vector(10,20,30));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==128);return 0;
}

int TestCPRotationComposition()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleCPOrientationOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int local:{-1,0,1})for(int orientation:{0,1,2})for(int axisIndex:{0,1,2})for(float rate:{-90.f,0.f,135.f})for(int count:{0,1})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_rotation_composition");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Set Control Point Rotation");
        entry->SetValue("Control Point",0);entry->SetValue("Local Space Control Point",local);entry->SetValue("Rotation Rate",rate);
        Vector configuredAxis(0,0,0);configuredAxis[axisIndex]=7;entry->SetValue("Rotation Axis",configuredAxis);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            const double yaw=orientation==2?.37:0,pitch=orientation==0?0:orientation==1?1.5707963267948966:.61;
            const double cy=cos(yaw),sy=sin(yaw),cp=cos(pitch),sp=sin(pitch);
            double basis[3][3]={{cy*cp,-sy,cy*sp},{sy*cp,cy,sy*sp},{-sp,0,cp}};
            c.SetControlPoint(0,Vector(11,22,33));
            c.SetControlPointOrientation(0,Vector(float(basis[0][0]),float(basis[1][0]),float(basis[2][0])),Vector(float(-basis[0][1]),float(-basis[1][1]),float(-basis[2][1])),Vector(float(basis[0][2]),float(basis[1][2]),float(basis[2][2])));
            if(local==1){c.SetControlPoint(1,Vector(1000,2000,3000));c.SetControlPointOrientation(1,Vector(0,0,-1),Vector(0,-1,0),Vector(1,0,0));}
            for(int frame=0;frame<4;++frame)
            {
                c.m_flDt=frame==0?.25f:frame==1?-.5f:frame==2?0.f:.75f;
                double axis[3]={0,0,0};axis[axisIndex]=1;
                if(local==0)for(int row=0;row<3;++row)axis[row]=basis[row][axisIndex];
                if(local==1){const double localBasis[3][3]={{0,0,1},{0,1,0},{-1,0,0}};for(int row=0;row<3;++row)axis[row]=localBasis[row][axisIndex];}
                const double theta=double(rate)*c.m_flDt*3.14159265358979323846/180.,co=cos(theta),si=sin(theta);
                const double cross[3][3]={{0,-axis[2],axis[1]},{axis[2],0,-axis[0]},{-axis[1],axis[0],0}};
                double rotation[3][3],next[3][3]={};
                for(int row=0;row<3;++row)for(int col=0;col<3;++col)rotation[row][col]=(row==col?co:0)+(1-co)*axis[row]*axis[col]+si*cross[row][col];
                // Independent double-precision Rodrigues/matrix oracle, no production math helpers.
                for(int row=0;row<3;++row)for(int col=0;col<3;++col)for(int k=0;k<3;++k)next[row][col]+=basis[row][k]*rotation[k][col];
                for(int row=0;row<3;++row)for(int col=0;col<3;++col)basis[row][col]=next[row][col];
                op->Operate(&c,strength,nullptr);
                Vector forward,right,up;c.GetControlPointOrientationAtCurrentTime(0,&forward,&right,&up);
                for(int row=0;row<3;++row){CHECK(fabs(double(forward[row])-basis[row][0])<.0003);CHECK(fabs(double(right[row])+basis[row][1])<.0003);CHECK(fabs(double(up[row])-basis[row][2])<.0003);}
                CHECK(c.GetControlPointAtCurrentTime(0)==Vector(11,22,33));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==324);return 0;
}

int TestCPOffset()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleCPOffsetOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool radial:{false,true})for(bool scale:{false,true})for(int range:{0,1,2})for(float bias:{.25f,.5f,.75f})for(int output:{2,4})for(int count:{0,1})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_offset_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Set CP Offset to CP Percentage Between Two Control Points");
        entry->SetValue("treat distance between points as radius",radial);entry->SetValue("treat offset as scale of total distance",scale);
        const float low=range==0?0.f:range==1?1.f:.5f,high=range==0?1.f:range==1?0.f:.5f;
        entry->SetValue("percentage minimum",low);entry->SetValue("percentage maximum",high);entry->SetValue("percentage bias",bias);
        entry->SetValue("output control point",output);entry->SetValue("offset amount",Vector(2,-3,4));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0&&op->GetReadInitialAttributes()==0&&op->GetFilter()==8);
        CHECK(op->GetReadControlPointMask()==(output==2?7:23));CHECK(!op->ShouldRunBeforeEmitters());
        definition->MarkReadsControlPoint(3);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            c.SetControlPoint(0,Vector(0,0,0));c.SetControlPoint(1,Vector(10,0,0));c.SetControlPoint(2,Vector(20,30,40));
            for(int frame=0;frame<4;++frame)
            {
                const float x=frame==0?-3.f:frame==1?4.f:frame==2?5.f:15.f;
                c.SetControlPoint(3,Vector(x,3,0));const Vector origin=c.GetControlPointAtCurrentTime(2);
                float fraction=radial?1.f/(10.f/(sqrtf(9.f+x*x)+FLT_EPSILON)):x/10.f;
                fraction=low==high?(fraction>=high?1.f:0.f):clamp((fraction-low)/(high-low),0.f,1.f);
                const float exponent=float(log(double(bias))*double(-1.4427f));
                fraction=float(pow(double(fraction),double(exponent)));
                Vector wanted=origin+Vector(2,-3,4)*(scale?10.f:1.f)*fraction;
                op->Operate(&c,strength,nullptr);
                CHECK((c.GetControlPointAtCurrentTime(output)-wanted).Length()<.0002f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==288);return 0;
}

struct RestartFlags {using Type=int CParticleCollection::*;friend Type Access(RestartFlags);};
template struct MemberAccess<RestartFlags,&CParticleCollection::m_nParticleFlags>;
class RestartLifecycleProbe:public CParticleOperatorInstance
{
public:
    RestartLifecycleProbe(){m_bStrengthFastPath=true;}
    mutable int emissions=0;int restarts=0;mutable bool valid=true;
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    size_t GetRequiredContextBytes()const override{return 16;}
    void InitializeContextData(CParticleCollection*,void *ctx)const override{*static_cast<int*>(ctx)=4321;}
    void Restart(CParticleCollection*,void *ctx)override{++restarts;valid=valid&&*static_cast<int*>(ctx)==4321;}
    uint32 Emit(CParticleCollection *c,float strength,void *ctx)const override
    {++emissions;valid=valid&&strength==1&&*static_cast<int*>(ctx)==4321;c->SetNActiveParticles(c->m_nActiveParticles+1);return 0;}
};
int TestRestartLifecycle()
{
    int cases=0;
    for(bool parentPending:{false,true})for(bool childPending:{false,true})for(bool first:{false,true})for(bool stopped:{false,true})for(bool ensure:{false,true})
    {
        CParticleSystemDefinition defs[2];RestartLifecycleProbe *emitters[2],*initializers[2];
        for(int i=0;i<2;++i)
        {
            ConfigureDefinition(defs[i]);defs[i].*Access(InitialParticles{})=0;
            emitters[i]=new RestartLifecycleProbe;initializers[i]=new RestartLifecycleProbe;
            defs[i].m_Emitters.AddToTail(emitters[i]);defs[i].m_Initializers.AddToTail(initializers[i]);(defs[i].*Access(SetupContext{}))();
        }
        Collection parent;(parent.*Access(Init{}))(&defs[0],0,1);
        auto *child=new Collection;(child->*Access(Init{}))(&defs[1],0,1);child->m_pParent=&parent;parent.m_Children.AddToTail(child);
        Collection *all[]={&parent,child};
        for(auto *c:all){c->*Access(RestartFlags{})=first?PCFLAGS_FIRST_FRAME:PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED;c->m_bEmissionStopped=stopped;c->m_flCurTime=3;c->m_flPreviousDt=.125f;c->SetNActiveParticles(0);c->SetControlPoint(0,Vector(8,9,10));}
        parent.m_bPendingRestart=parentPending;child->m_bPendingRestart=childPending;
        parent.Restart(ensure?RESTART_RESET_AND_MAKE_SURE_EMITS_HAPPEN:RESTART_NORMAL);
        for(int i=0;i<2;++i)
        {
            const int emitted=i==0?int(parentPending):int(parentPending)+int(childPending);
            CHECK(emitters[i]->emissions==emitted&&emitters[i]->restarts==1&&emitters[i]->valid);
            CHECK(initializers[i]->restarts==1&&initializers[i]->emissions==0&&initializers[i]->valid);
            CHECK(all[i]->m_nActiveParticles==emitted&&all[i]->m_bPendingRestart==ensure);
            CHECK(all[i]->m_bEmissionStopped==stopped&&all[i]->m_flCurTime==3);
            if(emitted)CHECK(!(all[i]->*Access(RestartFlags{})&PCFLAGS_FIRST_FRAME));
            if(ensure)CHECK(!(all[i]->*Access(RestartFlags{})&PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED));
        }
        ++cases;
    }
    CHECK(cases==32);return 0;
}

class EmissionLifecycleProbe:public CParticleOperatorInstance
{
public:
    mutable int starts=0,stops=0;mutable bool valid=true;
    uint32 GetWrittenAttributes()const override{return 0;}
    uint32 GetReadAttributes()const override{return 0;}
    size_t GetRequiredContextBytes()const override{return 16;}
    void InitializeContextData(CParticleCollection*,void *context)const override{*static_cast<int*>(context)=1234;}
    void StartEmission(CParticleCollection *c,void *context,bool infinite)const override
    {++starts;valid=valid&&*static_cast<int*>(context)==1234&&!c->m_bEmissionStopped;lastInfinite=infinite;}
    void StopEmission(CParticleCollection *c,void *context,bool infinite)const override
    {++stops;valid=valid&&*static_cast<int*>(context)==1234&&c->m_bEmissionStopped;lastInfinite=infinite;}
    mutable bool lastInfinite=false;
};
int TestEmissionLifecycle()
{
    int cases=0;
    for(bool infinite:{false,true})for(bool remove:{false,true})for(bool wake:{false,true})for(bool endcap:{false,true})for(bool later:{false,true})
    {
        CParticleSystemDefinition defs[3];EmissionLifecycleProbe *probes[3];
        for(int i=0;i<3;++i){ConfigureDefinition(defs[i]);defs[i].m_flNoDrawTimeToGoToSleep=float(i+2);probes[i]=new EmissionLifecycleProbe;defs[i].m_Emitters.AddToTail(probes[i]);(defs[i].*Access(SetupContext{}))();}
        Collection parent;(parent.*Access(Init{}))(&defs[0],0,1);Collection *all[3]={&parent,nullptr,nullptr};
        for(int i=1;i<3;++i){all[i]=new Collection;(all[i]->*Access(Init{}))(&defs[i],0,1);all[i]->m_pParent=&parent;parent.m_Children.AddToTail(all[i]);ParticleChildrenInfo_t info{};info.m_bEndCap=i==2;defs[0].m_Children.AddToTail(info);}
        const float now=g_pParticleSystemMgr->GetLastSimulationTime(),oldWake=now+(later?50.f:1.f);
        for(auto *c:all){c->m_bDormant=true;c->m_bEmissionStopped=false;c->m_bInEndCap=false;c->SetNActiveParticles(3);c->m_flCurTime=7;c->m_flNextSleepTime=oldWake;}
        parent.StopEmission(infinite,remove,wake,endcap);
        for(int i=0;i<3;++i)
        {
            const bool started=endcap&&i==2;auto *c=all[i];
            CHECK(probes[i]->valid&&probes[i]->lastInfinite==infinite&&probes[i]->starts==int(started)&&probes[i]->stops==int(!started));
            CHECK(c->m_bEmissionStopped==!started&&c->m_bInEndCap==endcap);
            CHECK(c->m_bDormant==started&&c->m_nActiveParticles==(remove&&!started?0:3));
            CHECK(c->m_flCurTime==(started?0.f:7.f));
            const bool shouldWake=wake&&(i==0||endcap);
            const float expectedWake=started?now+float(i+2):shouldWake?(later?oldWake:now+10.f):oldWake;
            CHECK(c->m_flNextSleepTime==expectedWake);
        }
        parent.StartEmission(infinite);
        for(int i=0;i<3;++i)
        {
            CHECK(probes[i]->valid&&probes[i]->starts==(i==2?int(endcap):1));
            CHECK(all[i]->m_bEmissionStopped==(i==2&&!endcap));
            CHECK(all[i]->m_bInEndCap==endcap);
            if(i!=2)CHECK(all[i]->m_flNextSleepTime==now+float(i+2));
        }
        ++cases;
    }
    Collection absent;absent.m_bDormant=true;absent.m_bEmissionStopped=true;absent.m_flNextSleepTime=123;
    absent.StartEmission();absent.StopEmission(false,true,true,true);
    CHECK(absent.m_bDormant&&absent.m_bEmissionStopped&&absent.m_flNextSleepTime==123);
    CHECK(cases==32);return 0;
}

int TestCPPlacement()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleCPPlacementOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool player:{false,true})for(int cp:{-1,1,70})for(bool eyes:{false,true})for(int direction:{0,1,2,3})for(int count:{0,1})for(float strength:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_placement_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",player?"Set Control Point To Player":"Set Control Point To Particles' Center");
        entry->SetValue(player?"Control Point Number":"Control Point Number to Set",cp);
        const Vector offset(3,-5,7);entry->SetValue(player?"Control Point Offset":"Center Offset",offset);entry->SetValue("Use Eye Orientation",eyes);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0&&op->GetFilter()==0x400&&op->ShouldRunBeforeEmitters());
        // A consuming operator declares the destination CP read, allocating its storage.
        definition->MarkReadsControlPoint(clamp(cp,0,63));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);const int target=clamp(cp,0,63);
            c.SetControlPoint(target,Vector(100,200,300));c.SetControlPointOrientation(target,Vector(0,1,0),Vector(1,0,0),Vector(0,0,1));
            for(int frame=0;frame<3;++frame)
            {
                query.playerPosition=Vector(float(frame*10),20,30);query.playerPositionCalls=query.playerEyeCalls=0;
                // Native near-up exception retains the full eye basis; downward eyes flatten.
                query.playerForward=direction==0?Vector(.6f,0,.8f):direction==1?Vector(0,0,1):direction==2?Vector(.01f,0,.99995f):Vector(.6f,0,-.8f);
                query.playerRight=Vector(0,-1,0);query.playerUp=Vector(-query.playerForward.z,0,query.playerForward.x);
                const Vector minimum(-8+float(frame),-6,-4),maximum(20+float(frame),10,12);c.SetTestBounds(minimum,maximum);
                op->Operate(&c,strength,nullptr);
                CHECK(c.GetControlPointAtCurrentTime(target)==(player?query.playerPosition:Vector(6+float(frame),2,4))+offset);
                Vector forward,right,up;c.GetControlPointOrientationAtCurrentTime(target,&forward,&right,&up);
                const bool flattened=player&&!eyes&&(direction==0||direction==3);
                const Vector wantedForward=player?(flattened?Vector(1,0,0):query.playerForward):Vector(0,1,0);
                const Vector wantedRight=player?(flattened?Vector(0,-1,0):query.playerRight):Vector(1,0,0);
                const Vector wantedUp=player?(flattened?Vector(0,0,1):query.playerUp):Vector(0,0,1);
                CHECK((forward-wantedForward).Length()<.0001f&&(right-wantedRight).Length()<.0001f&&(up-wantedUp).Length()<.0001f);
                CHECK(query.playerPositionCalls==int(player)&&query.playerEyeCalls==int(player));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==192);return 0;
}

int TestCPDistanceConfiguration()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleCPDistanceOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool cpOutput:{false,true})for(int start:{-2,0,63,71})for(int end:{-2,0,63,71})for(int output:{-2,0,63,71})for(int axis:{-2,0,1,5})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_distance_configuration");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",cpOutput?"Remap Distance Between Two Control Points to CP":"Remap Distance Between Two Control Points to Scalar");
        entry->SetValue("starting control point",start);entry->SetValue("ending control point",end);entry->SetValue("output control point",output);entry->SetValue("output control point field",axis);
        entry->SetValue("LOS collision group","SDK_DISTANCE_TEST");entry->SetValue("ensure line of sight",true);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        query.collisionGroupNames.clear();query.collisionGroupResult=-37;query.fraction=1;
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        const int scp=clamp(start,0,63),ecp=clamp(end,0,63),ocp=clamp(output,0,63),component=clamp(axis,0,2);
        const uint64 wanted=(uint64(1)<<scp)|(uint64(1)<<ecp)|(cpOutput?(uint64(1)<<ocp):0);
        CHECK(op->GetReadControlPointMask()==wanted);CHECK(query.collisionGroupNames.size()==1&&query.collisionGroupNames[0]=="SDK_DISTANCE_TEST");
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(1);
            for(int cp=0;cp<64;++cp)c.SetControlPoint(cp,Vector(float(cp),float(cp*2),float(cp*3)));
            const Vector from=c.GetControlPointAtCurrentTime(scp),to=c.GetControlPointAtCurrentTime(ecp),old=c.GetControlPointAtCurrentTime(ocp);
            query.calls.clear();op->Operate(&c,1,nullptr);CHECK(query.calls.size()==1);
            CHECK(query.calls[0].start==from&&query.calls[0].end==to&&query.calls[0].group==-37&&query.calls[0].mask==0x02004081&&query.calls[0].ignore==nullptr);
            const float expected=std::min(1.f,float(std::abs(scp-ecp))*std::sqrt(14.f)/128.f);
            if(cpOutput)
            {
                const Vector actual=c.GetControlPointAtCurrentTime(ocp);
                for(int a=0;a<3;++a)CHECK(std::fabs(actual[a]-(a==component?expected:old[a]))<.0001f);
            }
            else CHECK(std::fabs(*c.GetFloatAttributePtr(3,0)-expected)<.0001f);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==512);return 0;
}


int TestCPPercentage()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPPercentageOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int geometry:{0,1,2})for(bool vector:{false,true})for(bool radial:{false,true})for(int flags=0;flags<8;++flags)for(int range:{0,1,2})for(int count:{0,1,9})for(float strength:{0.f,1.f})
    {
        const int field=vector?6:3,components=vector?3:1;const float low=range==0?0:range==1?.5f:1,high=range==0?1:range==1?.5f:0;
        const float outputLow[]={-2,-1,2},outputHigh[]={3,4,-1};
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_percentage_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Remap Percentage Between Two Control Points to Vector":"Remap Percentage Between Two Control Points to Scalar");
        entry->SetValue("output field",field);entry->SetValue("percentage minimum",low);entry->SetValue("percentage maximum",high);entry->SetValue("treat distance between points as radius",radial);
        entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));entry->SetValue("only active within input range",bool(flags&4));
        if(vector){entry->SetValue("output minimum",Vector(-2,-1,2));entry->SetValue("output maximum",Vector(3,4,-1));}
        else{entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",3.f);}
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=1;
        CHECK(op->GetReadAttributes()==1&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(1u<<field)&&op->GetReadControlPointMask()==3);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.SetControlPoint(0,Vector(10,20,30));c.SetControlPoint(1,Vector(geometry==1?10.f:14.f,20,30));float expected[12][3];const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
            for(int i=0;i<12;++i)
            {
                float *position=c.GetFloatAttributePtrForWrite(0,i);position[0]=10+float(i-2);position[4]=20+(i%2?3.f:0.f);position[8]=30;
                if(geometry==2&&i%4!=3)position[0]=i%4==0?nan:i%4==1?inf:-inf;
                for(int a=0;a<components;++a){expected[i][a]=float(i+a+1)*.25f;c.GetFloatAttributePtrForWrite(field,i)[a*4]=expected[i][a];}
            }
            for(int lane=0;lane<4;++lane)for(int a=0;a<components;++a)c.GetInitialFloatAttributePtrForWrite(field,lane)[a*4]=float(a+1)+float(lane)*.25f;
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)
                {
                    float x=float(i-2);const float y=i%2?3.f:0.f;
                    if(geometry==2&&i%4!=3)x=i%4==0?nan:i%4==1?inf:-inf;
                    const float distance=geometry==1?0.f:4.f;
                    const float percentage=radial?1.f/(distance/(std::sqrt(x*x+y*y)+FLT_EPSILON)):(geometry==1?nan:x/4.f);
                    if(i<((count+3)&~3)&&(!(flags&4)||(percentage>=low&&percentage<=high)))
                    {
                        const float t=clamp((percentage-low)/(low==high?1.f:high-low),0.f,1.f);
                        for(int a=0;a<components;++a){float value=(outputHigh[a]-outputLow[a])*t+outputLow[a];if(flags&1)value*=float(a+1)+float(i%4)*.25f;if(flags&2)value*=expected[i][a];expected[i][a]=value;}
                    }
                    for(int a=0;a<components;++a)CHECK(std::isnan(expected[i][a])?std::isnan(c.GetFloatAttributePtr(field,i)[a*4]):std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected[i][a])<.0002f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==1728);return 0;
}


int TestCPPercentageAliasing()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPPercentageOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int field:{0,7,16})for(bool radial:{false,true})for(int flags=0;flags<8;++flags)for(int count:{0,1,9})
    {
        const bool vector=field==0;const int components=vector?3:1;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_percentage_alias");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Remap Percentage Between Two Control Points to Vector":"Remap Percentage Between Two Control Points to Scalar");entry->SetValue("output field",field);
        entry->SetValue("treat distance between points as radius",radial);entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));entry->SetValue("only active within input range",bool(flags&4));
        if(vector){entry->SetValue("output minimum",Vector(1,2,3));entry->SetValue("output maximum",Vector(5,7,9));}
        else{entry->SetValue("output minimum",-3.f);entry->SetValue("output maximum",5.f);}
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=1;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.SetControlPoint(0,Vector(1,2,3));c.SetControlPoint(1,Vector(5,2,3));float expected[12][3],position[12][3];
            for(int i=0;i<12;++i)for(int a=0;a<3;++a)
            {
                position[i][a]=float(a+1)+(a==0?float(i-2):a==1?float(i%2):0.f);c.GetFloatAttributePtrForWrite(0,i)[a*4]=position[i][a];
                expected[i][a]=vector?position[i][a]:float(i+1)*.25f;
                if(!vector&&a==0)*c.GetFloatAttributePtrForWrite(field,i)=expected[i][a];
            }
            for(int lane=0;lane<4;++lane)for(int a=0;a<components;++a)c.GetInitialFloatAttributePtrForWrite(field,lane)[a*4]=float(lane+a+1)*.25f;
            for(int repeat=0;repeat<3;++repeat)
            {
                op->Operate(&c,0,nullptr);
                for(int i=0;i<12;++i)
                {
                    const float x=(vector?expected[i][0]:position[i][0])-1,y=(vector?expected[i][1]:position[i][1])-2,z=(vector?expected[i][2]:position[i][2])-3;
                    const float percentage=radial?1.f/(4.f/(std::sqrt((x*x+y*y)+z*z)+FLT_EPSILON)):x/4.f;
                    if(i<((count+3)&~3)&&(!(flags&4)||(percentage>=0&&percentage<=1)))
                    {
                        const float t=clamp(percentage,0.f,1.f);
                        for(int a=0;a<components;++a){float value=vector?float(a+1)+float(a+4)*t:t;if(flags&1)value*=float(i%4+a+1)*.25f;if(flags&2)value*=expected[i][a];expected[i][a]=value;}
                    }
                    for(int a=0;a<components;++a)CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected[i][a])<.0002f*(1+std::fabs(expected[i][a])));
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==144);return 0;
}


int TestDistanceToCP()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleDistanceToCPOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int rangeCase:{0,1,2,3,4})for(int field:{3,7})for(int flags=0;flags<8;++flags)for(bool los:{false,true})for(float fraction:{0.f,.25f,1.f})for(float maximum:{-1.f,2.f,30.f})for(int count:{0,1,9})for(float strength:{0.f,.5f,1.f})
    {
        const float lows[]={5,15,5,std::numeric_limits<float>::quiet_NaN(),0};const float highs[]={15,5,5,15,std::numeric_limits<float>::infinity()};const float low=lows[rangeCase],high=highs[rangeCase];
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("distance_to_cp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Distance to Control Point to Scalar");entry->SetValue("output field",field);entry->SetValue("distance minimum",low);entry->SetValue("distance maximum",high);entry->SetValue("output minimum",-2.f);entry->SetValue("output maximum",3.f);
        entry->SetValue("ensure line of sight",los);entry->SetValue("Maximum Trace Length",maximum);entry->SetValue("LOS Failure Scalar",2.f);entry->SetValue("output is scalar of initial random range",bool(flags&1));entry->SetValue("output is scalar of current value",bool(flags&2));entry->SetValue("only active within specified distance",bool(flags&4));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];definition->*Access(SimUpdated{})|=1;
        CHECK(op->GetReadAttributes()==1&&op->GetReadControlPointMask()==1&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(1u<<field));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);const Vector start(10,20,30);c.SetControlPoint(0,start);float expected[12];
            for(int i=0;i<12;++i){float *position=c.GetFloatAttributePtrForWrite(0,i);position[0]=10;position[4]=20+float(i)*3;position[8]=30+float(i)*4;expected[i]=float(i+1)*.25f;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];}
            for(int lane=0;lane<4;++lane)*c.GetInitialFloatAttributePtrForWrite(field,lane)=float(lane+2);
            query.fraction=fraction;
            for(int repeat=0;repeat<2;++repeat)
            {
                query.calls.clear();op->Operate(&c,strength,nullptr);size_t callIndex=0;
                for(int i=0;i<12;++i)
                {
                    const float fullDistance=float(i)*5;const bool eligible=i<count&&(!(flags&4)||(fullDistance>=low&&fullDistance<=high));
                    if(eligible)
                    {
                        if(los)
                        {
                            CHECK(callIndex<query.calls.size());const auto &call=query.calls[callIndex++];CHECK(call.start==start&&call.mask==0x02004081&&call.group==17&&call.ignore==nullptr);
                            Vector end(10,20+float(i)*3,30+float(i)*4);
                            if(maximum!=-1&&maximum<fullDistance){const double norm=std::sqrt(double(end.x)*end.x+double(end.y)*end.y+double(end.z)*end.z);for(int a=0;a<3;++a)end[a]=start[a]+float(double(end[a])/norm)*maximum;}
                            for(int a=0;a<3;++a)CHECK(std::fabs(call.end[a]-end[a])<.0001f);
                        }
                        const float distance=los&&fraction!=1?2*fraction*fullDistance:fullDistance;
                        const float t=low==high?((distance-high)>=0?1.f:0.f):clamp((distance-low)/(high-low),0.f,1.f);float value=field==7?t:-2+5*t;
                        if(flags&1)value*=float(i%4+2);if(flags&2)value*=expected[i];expected[i]+=(value-expected[i])*strength;
                    }
                    CHECK(std::isnan(expected[i])?std::isnan(*c.GetFloatAttributePtr(field,i)):std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.0001f);
                }
                CHECK(callIndex==query.calls.size());
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==12960);return 0;
}

int TestDampenToCP()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleDampenOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for(int cp:{-1,0,3,70})for(float range:{-1.f,0.f,5.f,100.f,nan,inf})for(float scale:{-1.f,0.f,.5f,1.f,2.f})for(float strength:{0.f,.5f,1.f,2.f})for(int count:{0,1,9})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("dampen_cp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Dampen Relative to Control Point");
        if(cp)entry->SetValue("control_point_number",cp);if(range!=100)entry->SetValue("falloff range",range);if(scale!=1)entry->SetValue("dampen scale",scale);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==5&&op->GetReadControlPointMask()==(uint64(1)<<clamp(cp,0,63)));
        // The native PDB places this integer at byte88; exercise the query before InitParams clamps it.
        for(int raw:{-1,64,255,256,259})
        {
            memcpy(reinterpret_cast<unsigned char*>(op)+88,&raw,sizeof(raw));
            const unsigned low=unsigned(raw)&255u;CHECK(op->GetReadControlPointMask()==(low<64?uint64(1)<<low:0));
        }
        memcpy(reinterpret_cast<unsigned char*>(op)+88,&cp,sizeof(cp));op->InitParams(definition);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=7;
            const Vector center(10,-20,30);c.SetControlPoint(clamp(cp,0,63),center);
            float expected[12][3],previous[12][3];
            for(int i=0;i<12;++i)for(int axis=0;axis<3;++axis)
            {
                const float offsets[]={0,3,4};expected[i][axis]=center[axis]+offsets[axis]*float(i);
                previous[i][axis]=expected[i][axis]-float(axis+1);
                c.GetFloatAttributePtrForWrite(0,i)[axis*4]=expected[i][axis];c.GetFloatAttributePtrForWrite(2,i)[axis*4]=previous[i][axis];
            }
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)
                {
                    if(i<count&&!(range<=0))
                    {
                        const float x=expected[i][0]-center.x,y=expected[i][1]-center.y,z=expected[i][2]-center.z;
                        const float distance=std::sqrt(y*y+z*z+x*x);
                        if(!(distance>range))
                        {
                            const float ratio=distance/range;const float fraction=scale==0?1:scale==1?ratio:scale==2?ratio*ratio:scale==.5f?std::sqrt(ratio):1.f/ratio;
                            for(int axis=0;axis<3;++axis)expected[i][axis]=(((expected[i][axis]-previous[i][axis])*fraction+previous[i][axis])-expected[i][axis])*strength+expected[i][axis];
                        }
                    }
                    for(int axis=0;axis<3;++axis)
                    {
                        const float actual=c.GetFloatAttributePtr(0,i)[axis*4],wanted=expected[i][axis];
                        CHECK(std::isnan(wanted)?std::isnan(actual):std::isinf(wanted)?actual==wanted:std::fabs(actual-wanted)<.00005f);
                        CHECK(c.GetFloatAttributePtr(2,i)[axis*4]==previous[i][axis]);
                    }
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==1440);return 0;
}

int TestDirectionOrientation()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleOrientationOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    const float directions[12][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1},{0,0},{3,4},{-4,3},{2,-5}};
    for(bool cp:{false,true})for(int field:{4,12})for(float offset:{0.f,90.f,-450.f})
    for(float spin:{0.f,.5f,1.f,2.f})for(float strength:{0.f,1.f})for(int count:{0,1,9})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("orientation_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",cp?"Rotation Orient Relative to CP":"Rotation Orient to 2D Direction");
        if(field!=4)entry->SetValue("rotation field",field);if(offset!=0)entry->SetValue("Rotation Offset",offset);if(spin!=1)entry->SetValue("Spin Strength",spin);
        if(cp)entry->SetValue("Control Point",3);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==(cp?1u:5u)&&op->GetWrittenAttributes()==(1u<<field));
        CHECK(op->GetReadControlPointMask()==(cp?8u:0u));definition->*Access(SimUpdated{})|=5;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);float expected[12];
            for(int i=0;i<12;++i){expected[i]=float(i)-3;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];}
            for(int step=0;step<3;++step)
            {
                const Vector origin(float(step*5),float(-step*3),99);if(cp)c.SetControlPoint(3,origin);
                for(int i=0;i<12;++i)
                {
                    float *current=c.GetFloatAttributePtrForWrite(0,i),*previous=c.GetFloatAttributePtrForWrite(2,i);
                    current[0]=origin.x+directions[i][0];current[4]=origin.y+directions[i][1];current[8]=1000;
                    previous[0]=origin.x;previous[4]=origin.y;previous[8]=-1000;
                }
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)
                {
                    if(i<count)
                    {
                        const float angle=float(double(float(std::atan2(double(directions[i][1]),double(directions[i][0]))))+3.14159265358979323846);
                        const float target=angle+float(double(offset)*0.017453292519943295);
                        expected[i]=(target-expected[i])*spin+expected[i];
                    }
                    CHECK(std::fabs(*c.GetFloatAttributePtr(field,i)-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==288);return 0;
}

int TestRandomFadeIn()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool proportional:{false,true})for(int range=0;range<4;++range)for(float exponent:{0.f,.3f,1.f,2.f})
    for(int count:{0,1,9})for(float strength:{0.f,1.f})for(bool constant:{false,true})
    {
        const float low=range==0?.25f:range==1?0.f:range==2?.1f:.9f;
        const float high=range<2?low:range==2?.9f:.1f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_fade_in_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Alpha Fade In Random");
        if(range){entry->SetValue("fade in time min",low);entry->SetValue("fade in time max",high);}
        if(exponent!=1)entry->SetValue("fade in time exponent",exponent);
        entry->SetValue("proportional 0/1",proportional);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName","Alpha Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==0x80&&op->GetReadInitialAttributes()==0x80);
        definition->*Access(SimUpdated{})|=0x902;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;
            const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
            const float life[]={1,2,1,1,1,1,0,-1,nan,inf,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<(constant?4:12);++i)*c.GetInitialFloatAttributePtrForWrite(7,i)=float(i+1)*.1f;
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;expected[i]=.73f;*c.GetFloatAttributePtrForWrite(7,i)=expected[i];
            }
            c.*Access(RandomQueries{})=23;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(RampSampleOffset{})=repeat==2?4093:0;
                op->Operate(&c,strength,nullptr);CHECK((c.*Access(RandomQueries{}))==23);
                for(int i=0;i<12;++i)
                {
                    const int id=4090+i*7+c.OperatorRandomSampleOffset();
                    float duration=low;
                    if(low!=high)duration=SubFloat(Pow_FixedPoint_Exponent_SIMD(ReplicateX4(s_pRandomFloats[(37+id)&4095]),int(exponent*4)),0)*(high-low)+low;
                    float age=1-creation[i];
                    if(proportional)
                    {
                        age*=SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0);
                        age=1<age?1:age;age=0>age?0:age;
                    }
                    if(i<((count+3)/4)*4&&age<duration)
                    {
                        float t=age*SubFloat(ReciprocalEstSIMD(ReplicateX4(duration)),0);
                        t=0>t?0:t;t=1<t?1:t;
                        const float initial=float((constant?i%4:i)+1)*.1f;
                        expected[i]=(t*t*3-((t*2)*t)*t)*initial+0.f;
                    }
                    const float actual=*c.GetFloatAttributePtr(7,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==384);return 0;
}

int TestRandomFadeOut()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool ease:{false,true})for(float bias:{0.f,.25f,.5f,.75f,1.f})
    for(bool proportional:{false,true})for(int range=0;range<5;++range)for(float exponent:{0.f,.3f,1.f,2.f})
    for(int count:{0,1,9})for(float strength:{0.f,1.f})for(bool constant:{false,true})
    {
        const float low=range==4?0.f:range==0?.25f:range==1?0.f:range==2?.1f:.9f;
        const float high=range==4?.8f:range<2?low:range==2?.9f:.1f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_fade_out_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Alpha Fade Out Random");
        if(range){entry->SetValue("fade out time min",low);entry->SetValue("fade out time max",high);}
        if(exponent!=1)entry->SetValue("fade out time exponent",exponent);
        entry->SetValue("proportional 0/1",proportional);entry->SetValue("ease in and out",ease);if(bias!=.5f)entry->SetValue("fade bias",bias);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName","Alpha Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==0x80&&op->GetReadInitialAttributes()==0x80);
        definition->*Access(SimUpdated{})|=0x902;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;
            const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
            const float life[]={1,2,1,1,1,1,0,-1,nan,inf,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<(constant?4:12);++i)*c.GetInitialFloatAttributePtrForWrite(7,i)=float(i-2)*.1f;
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;expected[i]=.73f;*c.GetFloatAttributePtrForWrite(7,i)=expected[i];
            }
            c.*Access(RandomQueries{})=23;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(RampSampleOffset{})=repeat==2?4093:0;
                op->Operate(&c,strength,nullptr);CHECK((c.*Access(RandomQueries{}))==23);
                for(int i=0;i<12;++i)
                {
                    const int id=4090+i*7+c.OperatorRandomSampleOffset();
                    const float effectiveLow=range==4?FLT_EPSILON:low,effectiveHigh=range==4?FLT_EPSILON:high;
                    float duration=effectiveLow;
                    if(low!=high)duration=SubFloat(Pow_FixedPoint_Exponent_SIMD(ReplicateX4(s_pRandomFloats[(37+id)&4095]),int(exponent*4)),0)*(effectiveHigh-effectiveLow)+effectiveLow;
                    float age=1-creation[i];
                    if(proportional)age*=SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0);
                    const float end=proportional?1:life[i],start=end-duration;
                    if(i<((count+3)/4)*4&&start<age)
                    {
                        float t=(age-start)*SubFloat(ReciprocalEstSIMD(ReplicateX4(end-start)),0);
                        t=0>t?0:t;t=1<t?1:t;
                        const float initial=float((constant?i%4:i)-2)*.1f;
                        if(ease)
                        {
                            float value=(t*t*3-((t*2)*t)*t)*(0-initial)+initial;
                            expected[i]=0>value?0:value;
                        }
                        else
                        {
                            if(bias==.5f)
                            {
                                const float r=SubFloat(ReciprocalEstSIMD(ReplicateX4(bias)),0);
                                const float biasParameter=((r+r)-(r*r)*bias)-2;
                                t=t/((1-t)*biasParameter+1);
                            }
                            expected[i]=(1-t)*initial;
                        }
                    }
                    const float actual=*c.GetFloatAttributePtr(7,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==4800);return 0;
}

int TestRandomSplineRamp()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool easeOut:{false,true})for(float bias:{0.f,.25f,.5f,.75f,1.f})
    for(bool proportional:{false,true})for(int field:{3,7,10,16,4})for(float rate:{-10.f,0.f,8.f})
    for(float dt:{0.f,.25f,-.5f})for(int count:{0,1,9})for(int range=0;range<3;++range)for(float strength:{0.f,1.f})
    {
        const float start=range==0?0:.75f,end=range==0?1:range==1?.75f:.25f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_spline_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Ramp Scalar Spline Random");
        if(field!=3)entry->SetValue("ramp field",field);entry->SetValue("ramp rate min",rate);entry->SetValue("ramp rate max",rate+5);entry->SetValue("start/end proportional",proportional);
        if(range){entry->SetValue("start time min",start);entry->SetValue("start time max",start+.1f);entry->SetValue("end time min",end);entry->SetValue("end time max",end+.1f);}
        entry->SetValue("ease out",easeOut);if(bias!=.5f)entry->SetValue("bias",bias);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==(1u<<field)&&op->GetFilter()==8);
        definition->*Access(SimUpdated{})|=0x902;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;c.m_flDt=dt;c.m_flPreviousDt=7;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float life[]={1,1,1,1,1,1,0,-1,nan,infinity,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;
                expected[i]=i==3?nan:float(i)*.5f-2;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];
            }
            c.*Access(RandomQueries{})=23;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(RampSampleOffset{})=repeat==2?4093:0;
                op->Operate(&c,strength,nullptr);
                CHECK((c.*Access(RandomQueries{}))==23);
                for(int i=0;i<12;++i)
                {
                    const int id=4090+i*7+c.OperatorRandomSampleOffset();
                    const float startValue=start+(range?s_pRandomFloats[(37+id+11)&4095]*.1f:0);
                    const float endValue=end+(range?s_pRandomFloats[(37+id+12)&4095]*.1f:0);
                    const float age=proportional?(1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0):1-creation[i];
                    if(i<((count+3)/4)*4&&life[i]>0&&(startValue<=age&&age<endValue))
                    {
                        float t=clamp((1.f/((endValue-startValue)+FLT_EPSILON))*(age-startValue),0.f,1.f);
                        if(easeOut)t=(t>.5f?1-t:t)*2;
                        const float reciprocal=SubFloat(ReciprocalEstSIMD(ReplicateX4(bias)),0);
                        const float biasParameter=((reciprocal+reciprocal)-(reciprocal*reciprocal)*bias)-2;
                        const float curve=t/((1-t)*biasParameter+1);
                        const float delta=(curve*(dt*strength))*(s_pRandomFloats[(37+id)&4095]*5+rate);
                        const float minimum=field==4?-FLT_MAX:0,maximum=field==7||field==16?1:FLT_MAX;
                        const float value=expected[i]+delta;
                        expected[i]=value<maximum?value:maximum;expected[i]=expected[i]>minimum?expected[i]:minimum;
                    }
                    const float actual=*c.GetFloatAttributePtr(field,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==16200);return 0;
}

int TestRandomLinearRamp()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool proportional:{false,true})for(int field:{3,7,10,16,4})for(float rate:{-10.f,0.f,8.f})
    for(float dt:{0.f,.25f,-.5f})for(int count:{0,1,9})for(int range=0;range<3;++range)for(float strength:{0.f,1.f})
    {
        const float start=range==0?0:.75f,end=range==0?1:range==1?.75f:.25f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_ramp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Ramp Scalar Linear Random");
        if(field!=3)entry->SetValue("ramp field",field);entry->SetValue("ramp rate min",rate);entry->SetValue("ramp rate max",rate+5);entry->SetValue("start/end proportional",proportional);
        if(range){entry->SetValue("start time min",start);entry->SetValue("start time max",start+.1f);entry->SetValue("end time min",end);entry->SetValue("end time max",end+.1f);}
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==(1u<<field)&&op->GetFilter()==8);
        definition->*Access(SimUpdated{})|=0x902;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;c.m_flDt=dt;c.m_flPreviousDt=7;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float life[]={1,1,1,1,1,1,0,-1,nan,infinity,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;
                expected[i]=i==3?nan:float(i)*.5f-2;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];
            }
            c.*Access(RandomQueries{})=23;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(RampSampleOffset{})=repeat==2?4093:0;
                op->Operate(&c,strength,nullptr);
                CHECK((c.*Access(RandomQueries{}))==23);
                for(int i=0;i<12;++i)
                {
                    const int id=4090+i*7+c.OperatorRandomSampleOffset();
                    const float startValue=start+(range?s_pRandomFloats[(37+id+11)&4095]*.1f:0);
                    const float endValue=end+(range?s_pRandomFloats[(37+id+12)&4095]*.1f:0);
                    const float age=proportional?(1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0):1-creation[i];
                    if(i<((count+3)/4)*4&&life[i]>0&&((range==0&&proportional)||(startValue<=age&&age<endValue)))
                    {
                        const float delta=(s_pRandomFloats[(37+id)&4095]*5+rate)*(dt*strength);
                        const float minimum=field==4?-FLT_MAX:0,maximum=field==7||field==16?1:FLT_MAX;
                        const float value=expected[i]+delta;
                        expected[i]=value<maximum?value:maximum;expected[i]=expected[i]>minimum?expected[i]:minimum;
                    }
                    const float actual=*c.GetFloatAttributePtr(field,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==1620);return 0;
}

int TestRandomScalarOscillation()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool proportionalPhase:{false,true})
    for(bool proportional:{false,true})for(int field:{3,7,10,16,4})for(float rate:{-10.f,0.f,8.f})
    for(float dt:{0.f,.25f,-.5f})for(int count:{0,1,9})for(int range=0;range<3;++range)for(float strength:{0.f,1.f})
    {
        const float start=range==0?0:.75f,end=range==0?1:range==1?.75f:.25f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_oscillation_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Oscillate Scalar");
        entry->SetValue("oscillation field",field);entry->SetValue("oscillation rate min",rate);entry->SetValue("oscillation rate max",rate+5);entry->SetValue("start/end proportional",proportional);
        if(range){entry->SetValue("start time min",start);entry->SetValue("start time max",start+.1f);entry->SetValue("end time min",end);entry->SetValue("end time max",end+.1f);}
        entry->SetValue("proportional 0/1",proportionalPhase);entry->SetValue("oscillation frequency min",-.5f);entry->SetValue("oscillation frequency max",2.f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==(1u<<field)&&op->GetFilter()==8);
        definition->*Access(SimUpdated{})|=0x902;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;c.m_flDt=dt;c.m_flPreviousDt=7;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float life[]={1,1,1,1,1,1,0,-1,nan,infinity,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;
                expected[i]=i==3?nan:float(i)*.5f-2;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];
            }
            c.*Access(RandomQueries{})=23;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(RampSampleOffset{})=repeat==2?4093:0;
                op->Operate(&c,strength,nullptr);
                CHECK((c.*Access(RandomQueries{}))==23);
                for(int i=0;i<12;++i)
                {
                    const int id=4090+i*7+c.OperatorRandomSampleOffset();
                    const float startValue=start+(range?s_pRandomFloats[(37+id+11)&4095]*.1f:0);
                    const float endValue=end+(range?s_pRandomFloats[(37+id+12)&4095]*.1f:0);
                    const float age=proportional?(1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0):1-creation[i];
                    if(i<((count+3)/4)*4&&life[i]>0&&(startValue<=age&&age<endValue))
                    {
                        const float frequency=s_pRandomFloats[(37+id)&4095]*2.5f-.5f;
                        const float phase=proportionalPhase?(((1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0))*frequency)*2+.5f:frequency*2.5f;
                        float t=std::fmod(std::fabs(phase),2.f);const bool odd=t>=1;if(odd)t-=1;
                        float wave=t*(4-t*4);if((phase<0)!=odd)wave=-wave;
                        const float delta=(wave*(s_pRandomFloats[(38+id)&4095]*5+rate))*(dt*strength);
                        const float minimum=field==4?-FLT_MAX:0,maximum=field==7||field==16?1:FLT_MAX;
                        const float value=expected[i]+delta;
                        expected[i]=value;
                        if(field==7||field==16){expected[i]=value<1?value:1;expected[i]=expected[i]>0?expected[i]:0;}
                    }
                    const float actual=*c.GetFloatAttributePtr(field,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==3240);return 0;
}

int TestRandomVectorOscillation()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool proportionalPhase:{false,true})
    for(bool proportional:{false,true})for(int field:{0,6,21,22})for(float rate:{-10.f,0.f,8.f})
    for(float dt:{0.f,.25f,-.5f})for(int count:{0,1,9})for(int range=0;range<3;++range)for(float strength:{0.f,1.f})
    {
        const float start=range==0?0:.75f,end=range==0?1:range==1?.75f:.25f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_vector_oscillation_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Oscillate Vector");
        entry->SetValue("oscillation field",field);entry->SetValue("oscillation rate min",Vector(rate,rate+1,rate-2));entry->SetValue("oscillation rate max",Vector(rate+5,rate-2,rate+4));entry->SetValue("start/end proportional",proportional);
        if(range){entry->SetValue("start time min",start);entry->SetValue("start time max",start+.1f);entry->SetValue("end time min",end);entry->SetValue("end time max",end+.1f);}
        entry->SetValue("proportional 0/1",proportionalPhase);entry->SetValue("oscillation frequency min",Vector(-.5f,1,2));entry->SetValue("oscillation frequency max",Vector(2,-1,3));
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x902&&op->GetWrittenAttributes()==(1u<<field)&&op->GetFilter()==8);
        definition->*Access(SimUpdated{})|=0x902;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;c.m_flDt=dt;c.m_flPreviousDt=7;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float life[]={1,1,1,1,1,1,0,-1,nan,infinity,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12][3];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetIntAttributePtrForWrite(11,i)=4090+i*7;
                for(int axis=0;axis<3;++axis){expected[i][axis]=i==3?nan:float(i+axis)*.5f-2;c.GetFloatAttributePtrForWrite(field,i)[axis*4]=expected[i][axis];}
            }
            c.*Access(RandomQueries{})=23;
            for(int repeat=0;repeat<3;++repeat)
            {
                c.*Access(RampSampleOffset{})=repeat==2?4093:0;
                op->Operate(&c,strength,nullptr);
                CHECK((c.*Access(RandomQueries{}))==23);
                for(int i=0;i<12;++i)for(int axis=0;axis<3;++axis)
                {
                    const int id=4090+i*7+c.OperatorRandomSampleOffset();
                    const float startValue=start+(range?s_pRandomFloats[(37+id+11)&4095]*.1f:0);
                    const float endValue=end+(range?s_pRandomFloats[(37+id+12)&4095]*.1f:0);
                    const float age=proportional?(1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0):1-creation[i];
                    if(i<((count+3)/4)*4&&life[i]>0&&(startValue<=age&&age<endValue))
                    {
                        const int frequencyOffsets[]={8,12,15},rateOffsets[]={3,7,9};
                        const float frequencyMin[]={-.5f,1,2},frequencySpan[]={2.5f,-2,1},rateMin[]={rate,rate+1,rate-2},rateSpan[]={5,-3,6};
                        const float frequency=frequencyMin[axis]+s_pRandomFloats[(37+id+frequencyOffsets[axis])&4095]*frequencySpan[axis];
                        const float phase=proportionalPhase?(((1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0))*frequency)*2+.5f:frequency*2.5f;
                        float t=std::fmod(std::fabs(phase),2.f);const bool odd=t>=1;if(odd)t-=1;
                        float wave=t*(4-t*4);if((phase<0)!=odd)wave=-wave;
                        const float delta=(wave*(rateMin[axis]+s_pRandomFloats[(37+id+rateOffsets[axis])&4095]*rateSpan[axis]))*(dt*strength);
                        const float value=expected[i][axis]+delta;
                        expected[i][axis]=value;
                        if(field==6){expected[i][axis]=value<1?value:1;expected[i][axis]=expected[i][axis]>0?expected[i][axis]:0;}
                    }
                    const float actual=c.GetFloatAttributePtr(field,i)[axis*4];
                    CHECK(std::isnan(expected[i][axis])?std::isnan(actual):std::fabs(actual-expected[i][axis])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==2592);return 0;
}

int TestSimpleScalarRamps()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int mode=0;mode<3;++mode)for(int field:{3,7,10,16,4})for(float rate:{-10.f,0.f,8.f})
    for(float dt:{0.f,.25f,-.5f})for(int count:{0,1,9})for(int range=0;range<3;++range)for(float strength:{0.f,1.f})
    {
        const float start=range==0?0:.75f,end=range==0?1:range==1?.75f:.25f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("simple_ramp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",mode?"Ramp Scalar Spline Simple":"Ramp Scalar Linear Simple");
        if(field!=3)entry->SetValue("ramp field",field);if(rate!=0)entry->SetValue("ramp rate",rate);
        if(range){entry->SetValue("start time",start);entry->SetValue("end time",end);}
        if(mode==2)entry->SetValue("ease out",true);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x102&&op->GetWrittenAttributes()==(1u<<field)&&op->GetFilter()==8);
        definition->*Access(SimUpdated{})|=0x102;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;c.m_flDt=dt;c.m_flPreviousDt=7;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float life[]={1,1,1,1,1,1,0,-1,nan,infinity,1,1};
            const float creation[]={1,.75f,.5f,.25f,0,-.01f,0,0,0,0,nan,1.1f};
            float expected[12];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                expected[i]=i==3?nan:float(i)*.5f-2;*c.GetFloatAttributePtrForWrite(field,i)=expected[i];
            }
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)
                {
                    const float age=(1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(life[i])),0);
                    if(i<((count+3)/4)*4&&life[i]>0&&start<=age&&age<end)
                    {
                        float delta=rate*(dt*strength);
                        if(mode)
                        {
                            float t=clamp((1.f/((end-start)+FLT_EPSILON))*(age-start),0.f,1.f);
                            if(mode==2)t=(t>.5f?1-t:t)*2;
                            delta=((t*t*3-((t*2)*t)*t)*(dt*strength))*rate;
                        }
                        const float minimum=field==4?-FLT_MAX:0,maximum=field==7||field==16?1:FLT_MAX;
                        const float value=expected[i]+delta;
                        expected[i]=value<maximum?value:maximum;expected[i]=expected[i]>minimum?expected[i]:minimum;
                    }
                    const float actual=*c.GetFloatAttributePtr(field,i);
                    CHECK(std::isnan(expected[i])?std::isnan(actual):std::fabs(actual-expected[i])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==2430);return 0;
}

int TestEndCapLerp()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool vector:{false,true})for(float strength:{0.f,.5f,1.f,2.f})for(float duration:{-1.f,0.f,1.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()})
    for(int count:{0,5})for(float entryTime:{0.f,2.f})
    {
        const int field=vector?0:3,components=vector?3:1;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("endcap_lerp_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Lerp EndCap Vector":"Lerp EndCap Scalar");
        if(duration!=1)entry->SetValue("lerp time",duration);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName",vector?"Vector Random":"Radius Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(1u<<field)&&op->GetFilter()==8&&op->GetRequiredContextBytes()==4);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(99);
            float context=99;op->InitializeContextData(&c,&context);CHECK(context==-FLT_MAX);
            float initial[8][3];
            for(int i=0;i<8;++i)for(int a=0;a<components;++a){initial[i][a]=float(i+a+10);c.GetInitialFloatAttributePtrForWrite(field,i)[a*4]=initial[i][a];}
            const float offsets[]={0,0,.5f,2,-.5f,1,1};
            for(int step=0;step<7;++step)
            {
                const int activeCount=count==0&&step>=2?5:count;c.SetNActiveParticles(activeCount);
                const bool active=step!=0&&step!=5;c.m_bInEndCap=active;c.m_flCurTime=entryTime+offsets[step];
                for(int i=0;i<8;++i)for(int a=0;a<components;++a)c.GetFloatAttributePtrForWrite(field,i)[a*4]=float(step+i+a+1);
                if(step==1)for(int i=0;i<count;++i)initial[i][0]=float(step+i+1);
                op->Operate(&c,strength,&context);CHECK(context==(step==0?-FLT_MAX:entryTime));
                for(int i=0;i<8;++i)for(int a=0;a<components;++a)
                {
                    float expected=float(step+i+a+1);const float fraction=offsets[step]/(duration+FLT_EPSILON);
                    if(active&&i<activeCount&&fraction<=1)
                    {
                        const float target=vector?0.f:1.f;
                        if(vector)expected=(target-initial[i][a])*(fraction*strength)+initial[i][a];
                        else {const float destination=(target-initial[i][a])*clamp(fraction,0.f,1.f)+initial[i][a];expected+=(destination-expected)*strength;}
                    }
                    CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected)<.00001f);
                    CHECK(c.GetInitialFloatAttributePtr(field,i)[a*4]==initial[i][a]);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==160);return 0;
}

int TestInitialLerp()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool vector:{false,true})for(int range=0;range<3;++range)for(float strength:{0.f,.5f,1.f,2.f})
    for(int count:{0,1,9})for(bool constant:{false,true})for(bool defaults:{false,true})
    {
        const int field=vector?0:3,components=vector?3:1;
        const float start=range==0?0:.5f,end=range==0?1:range==1?.5f:0;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("initial_lerp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Lerp Initial Vector":"Lerp Initial Scalar");
        if(range){entry->SetValue("start time",start);entry->SetValue("end time",end);}
        if(!defaults){if(vector)entry->SetValue("value to lerp to",Vector(5,-3,2));else entry->SetValue("value to lerp to",5.f);}
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName",vector?"Vector Random":"Radius Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x102&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(1u<<field)&&op->GetFilter()==8);
        definition->*Access(SimUpdated{})|=0x102;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(99);
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float life[]={1-FLT_EPSILON,1-FLT_EPSILON,1-FLT_EPSILON,1-FLT_EPSILON,0,-1,nan,infinity,1,1,1,1};
            const float creation[]={1,.5f,0,-.25f,1,1.5f,0,0,nan,1,1,1};
            float expected[12][3];
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=life[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                for(int a=0;a<components;++a){expected[i][a]=-7;c.GetFloatAttributePtrForWrite(field,i)[a*4]=-7;c.GetInitialFloatAttributePtrForWrite(field,i)[a*4]=float((constant?i%4:i)+a);}
            }
            for(int repeat=0;repeat<2;++repeat)
            {
                op->Operate(&c,strength,nullptr);
                for(int i=0;i<12;++i)for(int a=0;a<components;++a)
                {
                    const float age=(1-creation[i])/(life[i]+FLT_EPSILON);
                    if(i<count&&start<=age&&age<=end)
                    {
                        const float initial=float((constant?i%4:i)+a);
                        const float target=defaults?(vector?0.f:1.f):(a==0?5.f:a==1?-3.f:2.f);
                        const float t=start==end?1:clamp((age-start)/(end-start),0.f,1.f);
                        if(vector)expected[i][a]=initial+(target-initial)*(t*strength);
                        else {const float destination=start==end?target:initial+(target-initial)*t;expected[i][a]+=(destination-expected[i][a])*strength;}
                    }
                    CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected[i][a])<.00001f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==288);return 0;
}

int TestRadiusScale()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool ease:{false,true})for(float bias:{0.f,.25f,.5f,.75f,1.f})for(int range=0;range<3;++range)
    for(int count:{0,1,9})for(bool constant:{false,true})for(float strength:{0.f,1.f})
    {
        const float start=range==0?0.f:.75f,end=range==2?.75f:range==1?.25f:1.f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("radius_scale_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Radius Scale");
        entry->SetValue("start_time",start);entry->SetValue("end_time",end);entry->SetValue("scale_bias",bias);entry->SetValue("ease_in_and_out",ease);
        entry->SetValue("radius_start_scale",-2.f);entry->SetValue("radius_end_scale",3.f);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName","Radius Random");root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x102&&op->GetWrittenAttributes()==8&&op->GetReadInitialAttributes()==8);
        definition->*Access(SimUpdated{})|=0x102;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float lives[]={1,1,1,1,0,-1,nan,infinity,1,1,1,1};
            const float creation[]={1,0,-.01f,.5f,0,0,0,0,nan,1.1f,.75f,.25f};
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=lives[i];*c.GetFloatAttributePtrForWrite(8,i)=creation[i];
                *c.GetFloatAttributePtrForWrite(3,i)=-7;*c.GetInitialFloatAttributePtrForWrite(3,i)=float((constant?i%4:i)-1);
            }
            op->Operate(&c,strength,nullptr);
            const float adjusted=bias==0?.5f:bias;
            const float biasParam=SubFloat(ReciprocalSIMD(ReplicateX4(adjusted)),0)-2;
            const float inverse=start<end?SubFloat(ReciprocalSIMD(ReplicateX4(end-start)),0):0;
            for(int i=0;i<12;++i)
            {
                float expected=-7;
                const float age=(1-creation[i])*SubFloat(ReciprocalEstSIMD(ReplicateX4(lives[i])),0);
                if(i<((count+3)/4)*4&&lives[i]>0&&start<end&&age>=start&&age<end)
                {
                    float weight=(age-start)*inverse;
                    if(ease)weight=weight*weight*3-((weight*2)*weight)*weight;
                    else if(adjusted!=.5f)weight=weight/((1-weight)*biasParam+1);
                    expected=(weight*5-2)*float((constant?i%4:i)-1);
                }
                const float actual=*c.GetFloatAttributePtr(3,i);
                CHECK(std::isnan(expected)?std::isnan(actual):std::fabs(actual-expected)<.00001f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==360);return 0;
}

int TestColorFade()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSimpleFadeOperators(owner);RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    for(bool ease:{false,true})for(int field:{6,21})for(int range=0;range<3;++range)
    for(int count:{0,1,5})for(float strength:{0.f,1.f})for(bool constant:{false,true})for(bool special:{false,true})
    {
        const float start=range==0?0.f:.75f,end=range==2?.75f:range==1?.25f:1.f;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("color_fade_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Color Fade");
        entry->SetValue("color_fade",Color(255,128,0,13));entry->SetValue("output field",field);
        entry->SetValue("fade_start_time",start);entry->SetValue("fade_end_time",end);entry->SetValue("ease_in_and_out",ease);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        if(!constant){auto *init=CreateDmxElement("DmeParticleOperator");init->SetValue("functionName","Vector Random");init->SetValue("output field",field);root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(init);}
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Operators[0];
        CHECK(op->GetReadAttributes()==0x102&&op->GetWrittenAttributes()==(1u<<field)&&op->GetReadInitialAttributes()==(1u<<field));
        definition->*Access(SimUpdated{})|=0x102;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(1);c.m_flCurTime=99;
            const float nan=std::numeric_limits<float>::quiet_NaN(),infinity=std::numeric_limits<float>::infinity();
            const float lives[]={1,0,-1,2,1,1,special?nan:1,special?infinity:1};
            for(int i=0;i<8;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=lives[i];*c.GetFloatAttributePtrForWrite(8,i)=special&&i==4?nan:float(i-3)*.25f;
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(field,i)[a*4]=-7;c.GetInitialFloatAttributePtrForWrite(field,i)[a*4]=float((constant?i%4:i)+a)*.1f;}
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<8;++i)for(int a=0;a<3;++a)
            {
                float expected=-7;
                if(i<((count+3)/4)*4&&lives[i]>0&&start!=end)
                {
                    const float creation=special&&i==4?nan:float(i-3)*.25f;
                    float weight=((1-creation)/lives[i]-start)/(end-start);
                    if(!std::isnan(weight))weight=clamp(weight,0.f,1.f);
                    if(ease)weight=weight*weight*(3-2*weight);
                    const float target=a==0?1:a==1?128.f/255:0,initial=float((constant?i%4:i)+a)*.1f;
                    expected=initial+(target-initial)*weight;
                }
                if(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected)>=.00001f)std::fprintf(stderr,"fade ease=%d field=%d range=%d count=%d i=%d axis=%d actual=%g expected=%g initial=%g\n",ease,field,range,count,i,a,c.GetFloatAttributePtr(field,i)[a*4],expected,c.GetInitialFloatAttributePtr(field,i)[a*4]);
                const float actual=c.GetFloatAttributePtr(field,i)[a*4];
                CHECK(std::isnan(expected)?std::isnan(actual):std::fabs(actual-expected)<.00001f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;return 0;
}

int TestRandomColorLightingCache()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    for(bool block:{false,true})for(bool tinted:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("color_cache_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Color Random");
        if(tinted)entry->SetValue("tint_perc",1.f);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Initializers[0];
        {
            Collection c,parent;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(4);c.m_flDt=0;
            CHECK(c.m_LocalLightingCP==-1);
            Vector context(99,99,99);op->InitializeContextData(&c,&context);
            query.lightingQueries.clear();Color last(255,255,255,255);
            const float positions[]={0,31,32,100,100,131,132,132};
            const int calls[]={1,1,2,2,3,3,4,5};
            const float contextX[]={0,0,32,32,100,100,132,132};
            const bool refresh[]={true,false,true,false,true,false,true,true};
            for(int step=0;step<8;++step)
            {
                c.SetControlPoint(0,Vector(positions[step],0,0));
                query.lightingColor=Color(20+step*20,40+step*10,80+step*5,255);
                if(step==3||step==4)
                {c.m_pParent=&parent;parent.m_LocalLightingCP=step==3?0:1;parent.m_LocalLighting=Color(7,11,13,255);}
                else c.m_pParent=nullptr;
                if(step==7)c.m_LocalLightingCP=-1;
                const int count=(step==0||step==6)?0:4;
                for(int i=0;i<4;++i)for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(6,i)[a*4]=-9;
                if(block)op->InitNewParticlesBlock(&c,0,count/4,0,&context);
                else op->InitNewParticlesScalar(&c,0,count,0,&context);
                CHECK(query.lightingQueries.size()==size_t(tinted?calls[step]:0));
                CHECK(context==Vector(tinted?contextX[step]:0,0,0));
                if(tinted&&refresh[step])last=query.lightingColor;
                if(tinted)
                {
                    CHECK(c.m_LocalLightingCP==0);
                    CHECK(c.m_LocalLighting==last);
                    if(refresh[step])CHECK(query.lightingQueries.back()==Vector(positions[step],0,0));
                }
                else CHECK(c.m_LocalLightingCP==-1);
                Color output=step==3?parent.m_LocalLighting:last;
                for(int i=0;i<4;++i)for(int a=0;a<3;++a)
                {
                    const float expected=count==0?-9:tinted?float(output[a])/255:1;
                    CHECK(std::fabs(c.GetFloatAttributePtr(6,i)[a*4]-expected)<.00001f);
                }
            }
            c.m_pParent=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;return 0;
}

int TestRandomColorInitializer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool block:{false,true})for(int field:{6,21})for(int mode=0;mode<5;++mode)
    for(float percent:{0.f,.5f,1.5f})for(float amplification:{1.f,2.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("color_initializer_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Color Random");
        entry->SetValue("color1",Color(20,100,240,0));entry->SetValue("color2",Color(200,40,10,255));
        entry->SetValue("output field",field);entry->SetValue("tint_perc",percent);entry->SetValue("tint blend mode",mode);
        entry->SetValue("tint clamp min",Color(80,20,20,0));entry->SetValue("tint clamp max",Color(200,200,200,255));
        entry->SetValue("light amplification amount",amplification);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetWrittenAttributes()==(1u<<field)&&op->GetReadAttributes()==0&&op->GetRequiredContextBytes()==12);
        {
            Collection c,parent;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(12);
            parent.m_LocalLightingCP=0;parent.m_LocalLighting=Color(64,128,240,255);c.m_pParent=&parent;
            Vector context(99,99,99);op->InitializeContextData(&c,&context);CHECK(context==Vector(0,0,0));
            for(int i=0;i<12;++i)for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(field,i)[a*4]=-9;
            c.*Access(RandomQueries{})=17;
            float expectedSamples[8];
            SeedRandSIMD(9876);int random=GetSIMDRandContext();
            for(int b=0;b<2;++b){fltx4 samples=RandSIMD(random);for(int lane=0;lane<4;++lane)expectedSamples[b*4+lane]=SubFloat(samples,lane);}
            ReleaseSIMDRandContext(random);SeedRandSIMD(9876);
            if(block)op->InitNewParticlesBlock(&c,1,2,0,&context);else op->InitNewParticlesScalar(&c,2,5,0,&context);
            CHECK((c.*Access(RandomQueries{}))==17+(block?0:5));CHECK(context==Vector(0,0,0));
            const float low[]={20.f/255,100.f/255,240.f/255},high[]={200.f/255,40.f/255,10.f/255};
            const float lighting[]={80,128,200};
            for(int i=0;i<12;++i)for(int a=0;a<3;++a)
            {
                const int first=block?4:2,count=block?8:5;float expected=-9;
                if(i>=first&&i<first+count)
                {
                    const float sample=block?expectedSamples[i-first]:s_pRandomFloats[(37+17+i-first)&RANDOM_FLOAT_MASK];
                    const float base=low[a]+(high[a]-low[a])*sample;expected=base;
                    if(percent!=0)
                    {
                        const float tint=lighting[a]*amplification/255;float target=tint;
                        if(mode==1)target=tint<.5f?2*base*tint:1-2*(1-base)*(1-tint);
                        if(mode==2)target=MIN(base,tint);
                        if(mode==3)target=MAX(base,tint);
                        if(mode==4)target=base*tint;
                        expected=MIN(1.f,base+(target-base)*percent);
                    }
                }
                CHECK(std::fabs(c.GetFloatAttributePtr(field,i)[a*4]-expected)<.00001f);
            }
            c.m_pParent=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==120);return 0;
}

int TestRandomVectorFields()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleRandomInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int component:{-2,-1,0,1,2,3})for(int field:{0,21})for(int first:{0,2})for(int count:{0,1,5})
    {
        const bool vector=component==-2;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("random_vector_field_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Vector Random":"Vector Component Random");entry->SetValue("output field",field);
        if(vector){entry->SetValue("min",Vector(-1,2,-3));entry->SetValue("max",Vector(4,-2,6));}
        else {entry->SetValue("min",4.0f);entry->SetValue("max",-2.0f);entry->SetValue("component 0/1/2 X/Y/Z",component);}
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Initializers[0];
        CHECK(op->GetWrittenAttributes()==(1u<<field)&&op->GetReadAttributes()==(vector?0:1u<<field));
        definition->*Access(SimUpdated{})|=1u<<field;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(8);
            for(int i=0;i<8;++i){float *p=c.GetFloatAttributePtrForWrite(field,i);p[0]=11;p[4]=12;p[8]=13;}
            c.*Access(RandomQueries{})=17;op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            CHECK((c.*Access(RandomQueries{}))==17+(vector?3:1)*count);
            for(int i=0;i<8;++i)
            {
                Vector expected(11,12,13);
                if(i>=first&&i<first+count)
                {
                    if(vector){const Vector low(-1,2,-3),high(4,-2,6);for(int a=0;a<3;++a)expected[a]=low[a]+(high[a]-low[a])*s_pRandomFloats[(74+17+3*(i-first)+a)&RANDOM_FLOAT_MASK];}
                    else expected[MAX(0,MIN(2,component))]=4-6*s_pRandomFloats[(37+17+i-first)&RANDOM_FLOAT_MASK];
                }
                const float *p=c.GetFloatAttributePtr(field,i);for(int a=0;a<3;++a)CHECK(std::fabs(p[a*4]-expected[a])<1e-6f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==72);return 0;
}

int TestRandomYawFlip()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleRandomInitializers(owner);
    const int seeds[]={1,37,4095},starts[]={0,1,3},counts[]={0,1,16,19};
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    const float angles[]={-6.4f,-3.1415927410125732f,-0.25f,-0.0f,0,0.25f,3.1415927410125732f,6.4f,inf,nan};
    int cases=0;
    for(int seed:seeds)for(int mode=0;mode<8;++mode)for(int first:starts)for(int count:counts)for(int pipeline=0;pipeline<2;++pipeline)
    {
        const float percentages[]={0.5f,0,1,-1,2,nan,s_pRandomFloats[seed&RANDOM_FLOAT_MASK],
            std::nextafter(s_pRandomFloats[seed&RANDOM_FLOAT_MASK],inf)};
        const float percent=percentages[mode];
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("yaw_flip_fixture");root->SetValue("max_particles",32);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Randomly Flip Yaw");
        if(mode)entry->SetValue("Flip Percentage",percent);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetReadAttributes()==0x1000&&op->GetWrittenAttributes()==0x1000&&op->InitMultipleOverride());
        {
            Collection c;(c.*Access(Init{}))(definition,0,seed);c.SetNActiveParticles(first+count);
            alignas(16) float values[32];float expected[32];
            for(int i=0;i<32;++i)values[i]=expected[i]=angles[i%10];
            auto &table=c.*Access(CurrentTable{});table.m_pAttributes[12]=values;table.m_nFloatStrides[12]=4;
            for(int i=first;i<first+count;++i)
                if(percent>s_pRandomFloats[(seed+i-first)&RANDOM_FLOAT_MASK])
                    expected[i]=float(std::fmod(double(expected[i]),3.1415927410125732)+3.141592653589793);
            if(pipeline)c.InitializeNewParticles(first,count,0x1000,false);
            else op->InitNewParticles(&c,first,count,0x1000,nullptr);
            CHECK((c.*Access(RandomQueries{}))==count);
            for(int i=0;i<32;++i)
            {
                if(std::isnan(expected[i]))CHECK(std::isnan(values[i]));
                else CHECK(memcmp(&expected[i],&values[i],sizeof(float))==0);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==576);g_pParticleSystemMgr=previousManager;
    puts("576 yaw-flip cases: strict probability, default/override, sample wrap, signed angles, float/double pi, NaN/infinity and already-initialized override pipeline");
    return 0;
}

struct UpdatePreviousCPs {using Type=void (CParticleCollection::*)(float);friend Type Access(UpdatePreviousCPs);};
template struct MemberAccess<UpdatePreviousCPs,&CParticleCollection::UpdatePrevControlPoints>;
int TestCPVelocityInitializers()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleCPVelocityInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool inherit:{false,true})for(bool compare:{false,true})for(bool local:{false,true})
    for(bool normalized:{false,true})for(float scale:{-2.f,0.f,1.f})for(float dt:{0.f,.25f,2.f})
    for(int first:{0,2})for(int count:{0,1,5})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("cp_velocity_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",inherit?"Velocity Inherit from Control Point":"Velocity Set from Control Point");
        entry->SetValue("velocity scale",scale);
        if(!inherit)
        {
            if(compare)entry->SetValue("comparison control point number",1);
            if(local)entry->SetValue("local space control point number",2);
            entry->SetValue("direction only",normalized);
        }
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetReadAttributes()==4&&op->GetWrittenAttributes()==4&&op->InitMultipleOverride());
        CHECK(op->GetReadControlPointMask()==(inherit?1u:1u|(compare?2u:0u)|(local?4u:0u)));
        definition->*Access(SimUpdated{})|=1;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(8);
            c.SetControlPoint(0,Vector(1,2,3));(c.*Access(UpdatePreviousCPs{}))(dt);
            c.SetControlPoint(0,Vector(4,6,3));c.SetControlPoint(1,Vector(4,6,3));
            c.SetControlPoint(2,Vector(100,200,300));
            c.SetControlPointOrientation(2,Vector(0,1,0),Vector(1,0,0),Vector(0,0,1));
            c.m_flDt=7; // Deliberately different from previous dt.
            for(int i=0;i<8;++i)for(int axis=0;axis<3;++axis)
            {
                c.GetFloatAttributePtrForWrite(0,i)[axis*4]=float(10*i+axis);
                c.GetFloatAttributePtrForWrite(2,i)[axis*4]=float(10*i+axis)-2;
            }
            op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            Vector delta;
            if(inherit)delta=Vector(3,4,0)*scale;
            else
            {
                delta=compare?Vector(0,0,0):Vector(4,6,3);
                if(local)delta=Vector(-delta.y,delta.x,delta.z);
                if(normalized)
                {
                    const float length=std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
                    delta*=1.0f/(length+FLT_EPSILON);
                }
                delta*=scale*dt;
            }
            for(int i=0;i<8;++i)for(int axis=0;axis<3;++axis)
            {
                CHECK(c.GetFloatAttributePtr(0,i)[axis*4]==float(10*i+axis));
                const float expected=float(10*i+axis)-2-(i>=first&&i<first+count?delta[axis]:0);
                CHECK(std::fabs(c.GetFloatAttributePtr(2,i)[axis*4]-expected)<.0001f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==864);return 0;
}


int TestBoxInitializer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleBoxInitializer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool local:{false,true})for(bool custom:{false,true})for(bool previous:{false,true})
    for(int first:{0,2})for(int count:{0,1,5})for(float dt:{0.f,1.f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("box_initializer_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Position Within Box Random");
        entry->SetValue("use local space",local);
        const Vector low=custom?Vector(4,-2,3):Vector(0,0,0),high=custom?Vector(-1,7,3):Vector(0,0,0);
        if(custom){entry->SetValue("min",low);entry->SetValue("max",high);}
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetWrittenAttributes()==5&&op->GetReadAttributes()==0x100&&op->GetReadControlPointMask()==1);
        definition->*Access(SimUpdated{})|=0x100;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(8);
            c.SetControlPoint(0,Vector(10,20,30));(c.*Access(UpdatePreviousCPs{}))(dt);
            c.SetControlPoint(0,Vector(14,28,42));c.m_flCurTime=1;c.m_flDt=dt;
            c.SetControlPointOrientation(0,Vector(0,1,0),Vector(1,0,0),Vector(0,0,1));
            for(int i=0;i<8;++i)
            {
                *c.GetFloatAttributePtrForWrite(8,i)=float(i%4)*.5f;
                for(int axis=0;axis<3;++axis)
                {
                    c.GetFloatAttributePtrForWrite(0,i)[axis*4]=float(10*i+axis);
                    c.GetFloatAttributePtrForWrite(2,i)[axis*4]=float(10*i+axis)-2;
                }
            }
            c.*Access(RandomQueries{})=17;
            op->InitNewParticlesScalar(&c,first,count,previous?5:1,nullptr);
            CHECK((c.*Access(RandomQueries{}))==17+3*count);
            for(int i=0;i<8;++i)
            {
                const bool active=i>=first&&i<first+count;
                Vector value;
                if(active)
                {
                    for(int axis=0;axis<3;++axis)value[axis]=low[axis]+(high[axis]-low[axis])*s_pRandomFloats[(74+17+3*(i-first)+axis)&RANDOM_FLOAT_MASK];
                    if(local)value=Vector(-value.y,value.x,value.z);
                    else value+=dt==0?Vector(14,28,42):Vector(10,20,30)+Vector(4,8,12)*(float(i%4)*.5f);
                }
                for(int axis=0;axis<3;++axis)
                {
                    CHECK(std::fabs(c.GetFloatAttributePtr(0,i)[axis*4]-(active?value[axis]:float(10*i+axis)))<.0001f);
                    CHECK(std::fabs(c.GetFloatAttributePtr(2,i)[axis*4]-(active&&previous?value[axis]:float(10*i+axis)-2))<.0001f);
                }
                CHECK(*c.GetFloatAttributePtr(8,i)==float(i%4)*.5f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==96);return 0;
}


int TestSequenceLifetimeInitializer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSequenceInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool atlas:{false,true})for(float rate:{0.f,30.f,-2.f,4.f})
    for(int first:{0,2})for(int count:{0,1,5})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sequence_lifetime_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Lifetime From Sequence");
        if(rate!=30)entry->SetValue("Frames Per Second",rate);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetWrittenAttributes()==2&&op->GetReadAttributes()==0x200&&op->InitMultipleOverride());
        definition->*Access(SimUpdated{})|=0x200;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(8);
            CSheet sheet;sheet.m_SheetInfo.SetCount(258);
            for(int i=0;i<258;++i)sheet.m_SheetInfo[i]={};
            sheet.m_SheetInfo[0].m_flFrameSpan=0;
            sheet.m_SheetInfo[1].m_flFrameSpan=60;
            sheet.m_SheetInfo[257].m_flFrameSpan=-8;
            const float indices[]={0,1.9f,257.75f};
            c.m_Sheet=atlas?&sheet:nullptr;
            for(int i=0;i<8;++i)
            {*c.GetFloatAttributePtrForWrite(1,i)=99;*c.GetFloatAttributePtrForWrite(9,i)=indices[i%3];}
            op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            for(int i=0;i<8;++i)
            {
                float expected=99;
                if(atlas&&rate!=0&&i>=first&&i<first+count)
                {const float span=i%3==0?0:i%3==1?60:-8;expected=span==0?1:span/rate;}
                CHECK(*c.GetFloatAttributePtr(1,i)==expected);
                CHECK(*c.GetFloatAttributePtr(9,i)==indices[i%3]);
            }
            c.m_Sheet=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==48);return 0;
}

int TestSequenceFromControlPoint()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSequenceInitializers(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    struct Input {Vector packed;std::vector<float> sequence;};
    const Input inputs[]={
        {Vector(12,34,56),{26,25,14,13,2,1}},
        {Vector(0,0,100),{20,20,21}},
        {Vector(0,0,9.5f),{29.5f}},
        {Vector(0,-2,.5f),{}},
        {Vector(10,0,0),{0,1}}
    };
    for(const auto &input:inputs)for(int first:{0,2})for(int count:{0,1,5,8})for(bool spaced:{false,true})for(bool scaled:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sequence_cp_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Sequence From Control Point");
        if(spaced)entry->SetValue("per particle spatial offset",Vector(2,-4,6));entry->SetValue("offset propotional to radius",scaled);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Initializers.Count()==1);
        auto *op=definition->m_Initializers[0];CHECK(op->GetWrittenAttributes()==(spaced?0x207u:0x202u));
        CHECK(op->GetReadAttributes()==(spaced?0xcu:0u)&&op->GetReadControlPointMask()==2&&op->InitMultipleOverride());
        for(int attribute:{0,2,3})definition->*Access(SimUpdated{})|=1u<<attribute;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(12);c.SetControlPoint(1,input.packed);
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(1,i)=50;*c.GetFloatAttributePtrForWrite(9,i)=-99;
                *c.GetFloatAttributePtrForWrite(3,i)=float(i%3)-1;
                float *p=c.GetFloatAttributePtrForWrite(0,i),*q=c.GetFloatAttributePtrForWrite(2,i);
                for(int a=0;a<3;++a){p[4*a]=float(10*i+a);q[4*a]=float(10*i+a)-2;}
            }
            op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            CHECK(c.GetControlPointAtCurrentTime(1)==input.packed);
            const int populated=MIN(count,int(input.sequence.size()));
            for(int i=0;i<12;++i)
            {
                const bool active=i>=first&&i<first+count,valid=active&&i-first<populated;
                CHECK(*c.GetFloatAttributePtr(9,i)==(valid?input.sequence[i-first]:-99));
                CHECK(*c.GetFloatAttributePtr(1,i)==(active&&!valid?-1:50));
                const float scale=scaled?float(i%3)-1:1;
                const float rank=valid&&spaced?float(populated-1)*.5f-float(i-first):0;
                const Vector step(2,-4,6);
                const float *p=c.GetFloatAttributePtr(0,i),*q=c.GetFloatAttributePtr(2,i);
                for(int a=0;a<3;++a){CHECK(p[a*4]==float(10*i+a)+rank*step[a]*scale);CHECK(q[a*4]==float(10*i+a)-2+rank*step[a]*scale);}
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==160);return 0;
}

int TestSequenceInitializers()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleSequenceInitializers(owner);
    const int ranges[][2]={{0,0},{2,6},{63,63},{0,63},{60,63}};
    const int counts[]={0,1,16,67,135},starts[]={0,3},seeds[]={37,4095};
    const int golden[]={2,5,3,6,4,2,5,3,6,4,3,4,2,5,6};
    int cases=0;
    for(int mode=0;mode<5;++mode)for(const auto &range:ranges)for(int seed:seeds)for(int first:starts)for(int count:counts)
    {
        const bool second=mode==4,shuffle=mode==2||mode==3,ordered=mode>=1&&mode<=3;
        const int low=range[0],high=range[1],width=high-low+1,attribute=second?13:9;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sequence_initializer_fixture");root->SetValue("max_particles",192);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",second?"second_sequence_random":"sequence_random");
        if(low||high){entry->SetValue("sequence_min",low);entry->SetValue("sequence_max",high);}
        if(!second){entry->SetValue("shuffle",shuffle);entry->SetValue("linear",mode==1||mode==3);}
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Initializers.Count()==1);auto *op=definition->m_Initializers[0];
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==(1u<<attribute));
        CHECK(op->GetRequiredContextBytes()==(second?0u:260u));
        {
            Collection whole,split;(whole.*Access(Init{}))(definition,0,seed);(split.*Access(Init{}))(definition,0,seed);
            const int initialQueries=shuffle?width-1:0;
            CHECK((whole.*Access(RandomQueries{}))==initialQueries&&(split.*Access(RandomQueries{}))==initialQueries);
            whole.SetNActiveParticles(first+count);split.SetNActiveParticles(first+count);
            alignas(16) float a[192],b[192];for(int i=0;i<192;++i)a[i]=b[i]=-999;
            auto &at=whole.*Access(CurrentTable{});at.m_pAttributes[attribute]=a;at.m_nFloatStrides[attribute]=4;
            auto &bt=split.*Access(CurrentTable{});bt.m_pAttributes[attribute]=b;bt.m_nFloatStrides[attribute]=4;
            void *ac=whole.m_pOperatorContextData+definition->m_nInitializersCtxOffsets[0];
            void *bc=split.m_pOperatorContextData+definition->m_nInitializersCtxOffsets[0];
            op->InitNewParticles(&whole,first,count,1<<attribute,ac);
            for(int done=0;done<count;)
            {
                const int chunk=MIN(count-done,done%7+1);
                op->InitNewParticles(&split,first+done,chunk,1<<attribute,bc);done+=chunk;
            }
            CHECK(memcmp(a,b,sizeof(a))==0);
            const int cycles=count?(count-1)/width+1:1;
            const int expectedQueries=ordered?(shuffle?cycles*(width-1):0):count;
            CHECK((whole.*Access(RandomQueries{}))==expectedQueries&&(split.*Access(RandomQueries{}))==expectedQueries);
            for(int i=0;i<192;++i)
            {
                if(i<first||i>=first+count){CHECK(a[i]==-999);continue;}
                const int index=i-first;CHECK(a[i]>=low&&a[i]<=high&&a[i]==float(int(a[i])));
                if(!ordered)
                {
                    const float scaled=s_pRandomFloats[(seed+index)&RANDOM_FLOAT_MASK]*float(width);
                    CHECK(a[i]==float(low+int(scaled)));
                }
                else if(!shuffle)CHECK(a[i]==float(low+index%width));
                if(shuffle&&seed==37&&low==2&&high==6&&index<15)CHECK(a[i]==float(golden[index]));
            }
            if(ordered)for(int begin=0;begin+width<=count;begin+=width)
            {
                uint64 seen=0;for(int i=0;i<width;++i){uint64 bit=uint64(1)<<int(a[first+begin+i]);CHECK(!(seen&bit));seen|=bit;}
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==500);g_pParticleSystemMgr=previousManager;
    puts("500 primary/secondary sequence cases: random/linear/shuffle, persistent cycles, fixed shuffle vector, full 64-entry context, query counts and split batches");
    return 0;
}
int TestSimulationLoop()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));
    auto *previousManager=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    CParticleSystemMgr &manager=owner;
    for(int mode=0;mode<6;++mode)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("simulation_fixture");
        root->SetValue("initial_particles",1);root->SetValue("max_particles",8);root->SetValue("radius",1.0f);
        root->SetValue("maximum time step",0.1f);root->SetValue("minimum simulation time step",mode==1?0.1f:0.0f);
        root->SetValue("freeze simulation after time",mode==2?0.15f:100.0f);
        if(mode==5){root->SetValue("maximum sim tick rate",0.05f);root->SetValue("minimum sim tick rate",0.02f);root->SetValue("minimum rendered frames",0);}
        auto *dictionary=manager.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})=8;
        std::vector<char> events;
        definition->m_Operators.AddToTail(new SimulationProbe('B',&events));definition->m_Operators.AddToTail(new SimulationProbe('A',&events));
        definition->m_Emitters.AddToTail(new SimulationProbe('E',&events));definition->m_Renderers.AddToTail(new SimulationProbe('R',&events));
        (definition->*Access(SetupContext{}))();
        {
            Collection c;(c.*Access(Init{}))(definition,mode==3?0.5f:0.0f,7);
            c.Simulate(-1);CHECK(events.empty());
            if(mode==3)
            {
                c.Simulate(0.25f);CHECK(events.empty()&&c.m_flCurTime==-0.25f);
                c.Simulate(0.25f);CHECK(events.empty()&&c.m_flCurTime==0);
            }
            c.Simulate(0);CHECK(events.size()==1&&events[0]=='B'&&c.m_nActiveParticles==1);
            events.clear();
            if(mode==1)
            {
                c.Simulate(0.025f);CHECK(events==std::vector<char>({'B','E','A','R'}));
                CHECK(fabs(c.m_flCurTime-0.1f)<1e-6f&&(c.*Access(PreviousMemory{})));
                CHECK((c.*Access(PreviousTable{})).FloatAttributePtr(3,0)[0]==1.0f);
                events.clear();c.Simulate(0.025f);CHECK(events.empty()&&fabs(c.m_flCurTime-0.1f)<1e-6f);
            }
            else
            {
                c.Simulate(mode==4?5.0f:0.25f);
                const int steps=mode==4?10:(mode==5?1:3);
                CHECK(events.size()==steps*4);
                for(int i=0;i<steps;++i)CHECK(events[i*4]=='B'&&events[i*4+1]=='E'&&events[i*4+2]=='A'&&events[i*4+3]=='R');
                CHECK(fabs(c.m_flCurTime-(mode==4?1.0f:(mode==5?0.05f:0.25f)))<1e-5f);
                CHECK(*c.GetFloatAttributePtr(3,0)==1.0f+steps*2);
                if(mode==2){events.clear();c.Simulate(0.1f);CHECK(events.empty());}
                if(mode==5){events.clear();c.Simulate(0.25f);CHECK(events.size()==12&&fabs(c.m_flCurTime-0.3f)<1e-5f);}
            }
            CHECK(!(c.*Access(KillItems{})));
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=previousManager;
    puts("Simulation loop: startup/delay, before-emit-after-render ordering, substeps, interpolation, clamp and freeze passed");
    return 0;
}

int TestSimpleFadeOperators()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleSimpleFadeOperators(owner);int cases=0;
    for(bool out:{false,true})for(float duration:{-0.25f,0.0f,0.25f,0.5f,1.0f,2.0f})
    for(int count:{0,1,5,12})for(float strength:{0.0f,0.5f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("simple_fade_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",out?"Alpha Fade Out Simple":"Alpha Fade In Simple");
        // Leave .25 unset to exercise the native default.
        if(duration!=0.25f)entry->SetValue(out?"proportional fade out time":"proportional fade in time",duration);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->*Access(SimUpdated{})|=0x102;
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==0x102 && op->GetWrittenAttributes()==0x80 && op->GetReadInitialAttributes()==0x80);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_fl4CurTime=ReplicateX4(2);
            float expected[16];
            for(int i=0;i<16;++i)
            {
                const float creation=2.5f-float(i)*0.25f,life=1.0f+float(i%3)*0.5f;
                const float initial=0.2f+float(i%4)*0.3f,current=0.1f+float(i%5)*0.2f;
                *c.GetFloatAttributePtrForWrite(8,i)=creation;*c.GetFloatAttributePtrForWrite(1,i)=life;
                *c.GetFloatAttributePtrForWrite(7,i)=current;*c.GetInitialFloatAttributePtrForWrite(7,i)=initial;
                expected[i]=current;
                if(i<((count+3)&~3))
                {
                    float age=(2-creation)*SubFloat(ReciprocalEstSIMD(ReplicateX4(life)),0);
                    if(!out)age=std::max(0.0f,std::min(1.0f,age));
                    const float start=out?1-duration:0;
                    if(out?age>start:age<duration)
                    {
                        float fraction=(age-start)*SubFloat(ReciprocalEstSIMD(ReplicateX4(duration)),0);
                        fraction=std::min(1.0f,std::max(0.0f,fraction));
                        float squared=fraction*fraction,spline=squared*3-(fraction*2)*squared;
                        float result=(out?1-spline:spline)*initial;
                        expected[i]=out?std::min(result,current):result;
                    }
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)CHECK(fabs(*c.GetFloatAttributePtr(7,i)-expected[i])<1e-6f);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==144);g_pParticleSystemMgr=saved;puts("144 simple fade cases passed");return 0;
}

int TestSimpleFadeComposition()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleSimpleFadeOperators(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    const float fadeIns[]={0.75f,0.0f,-0.5f,inf,nan,0.25f};
    const float fadeOuts[]={0.5f,0.0f,2.0f,0.25f,0.25f,nan};
    // SSE min/max select the second operand for unordered/equal comparisons.
    auto minNative=[](float a,float b){return a<b?a:b;};
    auto maxNative=[](float a,float b){return a>b?a:b;};
    auto reciprocal=[](float value){return _mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(value)));};
    for(int order=0;order<2;++order)for(int constants=0;constants<8;++constants)
    for(int mode=0;mode<6;++mode)for(int count:{5,12})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("fade_composition_fixture");root->SetValue("max_particles",16);
        for(int step=0;step<2;++step)
        {
            const bool out=(step^order)!=0;auto *entry=CreateDmxElement("DmeParticleOperator");
            entry->SetValue("functionName",out?"Alpha Fade Out Simple":"Alpha Fade In Simple");
            entry->SetValue(out?"proportional fade out time":"proportional fade in time",out?fadeOuts[mode]:fadeIns[mode]);
            root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        }
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            alignas(16) float life[16],creation[16],initial[16],alpha[16],expected[16];
            const float lifeValues[]={1,0,-1,inf,nan,-0.0f,2,-inf};
            for(int i=0;i<16;++i)
            {
                life[i]=lifeValues[i%8];creation[i]=float(i%7)*0.25f;
                initial[i]=i==6?nan:(0.25f+float(i%4)*0.5f);
                alpha[i]=expected[i]=i==7?nan:(i==9?-0.0f:(0.1f+float(i%5)*0.2f));
            }
            auto &currentTable=c.*Access(CurrentTable{});auto &initialTable=c.*Access(InitialTable{});
            const auto oldCurrent=currentTable,oldInitial=initialTable;
            currentTable.m_pAttributes[1]=life;currentTable.m_nFloatStrides[1]=(constants&1)?0:4;
            currentTable.m_pAttributes[8]=creation;currentTable.m_nFloatStrides[8]=(constants&2)?0:4;
            currentTable.m_pAttributes[7]=alpha;currentTable.m_nFloatStrides[7]=4;
            initialTable.m_pAttributes[7]=initial;initialTable.m_nFloatStrides[7]=(constants&4)?0:4;
            float beforeLife[16],beforeCreation[16],beforeInitial[16];
            memcpy(beforeLife,life,sizeof life);memcpy(beforeCreation,creation,sizeof creation);memcpy(beforeInitial,initial,sizeof initial);
            for(float time:{-0.25f,0.5f,1.0f,2.0f})
            {
                c.m_flCurTime=99; // Native operators use the replicated time field.
                c.m_fl4CurTime=ReplicateX4(time);
                for(int step=0;step<2;++step)
                {
                    const bool out=(step^order)!=0;const float duration=out?fadeOuts[mode]:fadeIns[mode];
                    for(int i=0;i<((count+3)&~3);++i)
                    {
                        const int li=(constants&1)?i%4:i,ci=(constants&2)?i%4:i,ai=(constants&4)?i%4:i;
                        float age=(time-creation[ci])*reciprocal(life[li]);
                        if(!out)age=maxNative(0,minNative(1,age));
                        const float start=out?1-duration:0;
                        if(out?age>start:age<duration)
                        {
                            const float fraction=minNative(1,maxNative(0,(age-start)*reciprocal(duration)));
                            const float squared=fraction*fraction,spline=squared*3-(fraction*2)*squared;
                            float value=(out?1-spline:spline)*initial[ai];
                            expected[i]=out?minNative(value,expected[i]):value+0.0f;
                        }
                    }
                    definition->m_Operators[step]->Operate(&c,0.0f,nullptr);
                    for(int i=0;i<16;++i)
                    {
                        if(std::isnan(expected[i]))CHECK(std::isnan(alpha[i]));
                        else CHECK(alpha[i]==expected[i] || fabs(alpha[i]-expected[i])<1e-6f);
                    }
                }
            }
            CHECK(memcmp(life,beforeLife,sizeof life)==0 && memcmp(creation,beforeCreation,sizeof creation)==0 && memcmp(initial,beforeInitial,sizeof initial)==0);
            currentTable=oldCurrent;initialTable=oldInitial;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==192);g_pParticleSystemMgr=saved;puts("192 fade composition, constant-stride and exceptional-value cases passed");return 0;
}

int TestClampOperators()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleClampOperators(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    const float values[]={-2,-0.0f,0,0.5f,1,2,nan,inf,-inf};const int attributes[]={3,7,12,0,2};
    for(int kind=0;kind<5;++kind)for(int mode=0;mode<4;++mode)
    for(float strength:{-1.0f,0.0f,0.5f,1.0f,2.0f})for(int count:{0,1,5,12})
    {
        const bool vector=kind>=3;const int attribute=attributes[kind];
        Vector low=mode==0?Vector(0,0,0):(mode==1?Vector(-1,-2,-3):(mode==2?Vector(2,3,4):Vector(nan,-inf,0)));
        Vector high=mode==0?Vector(1,1,1):(mode==1?Vector(1,2,3):(mode==2?Vector(-2,-3,-4):Vector(1,inf,nan)));
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("clamp_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName",vector?"Clamp Vector":"Clamp Scalar");
        if(attribute!=(vector?0:3))entry->SetValue("output field",attribute);
        if(mode)
        {
            if(vector){entry->SetValue("output minimum",low);entry->SetValue("output maximum",high);}
            else {entry->SetValue("output minimum",low.x);entry->SetValue("output maximum",high.x);}
        }
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==0 && op->GetWrittenAttributes()==(1u<<attribute));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            float expected[16][3];
            for(int i=0;i<16;++i)for(int axis=0;axis<(vector?3:1);++axis)
            {
                float value=values[(i+axis)%9];c.GetFloatAttributePtrForWrite(attribute,i)[axis*4]=value;
                expected[i][axis]=value;
                if(i<count)
                {
                    float bounded=value;
                    if(value<low[axis])bounded=low[axis];else if(value>high[axis])bounded=high[axis];
                    expected[i][axis]=value+(bounded-value)*strength;
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)for(int axis=0;axis<(vector?3:1);++axis)
            {
                float actual=c.GetFloatAttributePtr(attribute,i)[axis*4],wanted=expected[i][axis];
                if(std::isnan(wanted))CHECK(std::isnan(actual));
                else CHECK(actual==wanted);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==400);g_pParticleSystemMgr=saved;puts("400 scalar/vector clamp cases passed");return 0;
}

int TestNormalizeVectorOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleNormalizeVectorOperator(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    const Vector inputs[]={Vector(3,4,0),Vector(0,0,0),Vector(-2,3,-6),Vector(1,0,0),
        Vector(inf,1,2),Vector(nan,2,3),Vector(1e30f,1e30f,1),Vector(1e-30f,0,0)};
    for(int attribute:{0,2,6})for(float scale:{-2.0f,0.0f,1.0f,2.0f,nan,inf})
    for(float strength:{0.0f,0.5f,1.0f})for(int count:{0,1,5,12})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("normalize_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Normalize Vector");
        if(attribute)entry->SetValue("output field",attribute);
        if(scale!=1)entry->SetValue("scale factor",scale);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==(1u<<attribute) && op->GetWrittenAttributes()==(1u<<attribute));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            Vector expected[16];
            for(int i=0;i<16;++i)
            {
                const Vector input=inputs[i%8];expected[i]=input;
                for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(attribute,i)[a*4]=input[a];
                if(i<((count+3)&~3))
                {
                    float squared=(input.y*input.y+input.x*input.x)+input.z*input.z;
                    float estimate=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(squared)));
                    float inverse=((3-(estimate*estimate)*squared)*estimate)*0.5f;
                    for(int a=0;a<3;++a)expected[i][a]=(input[a]*inverse)*scale;
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float actual=c.GetFloatAttributePtr(attribute,i)[a*4],wanted=expected[i][a];
                if(std::isnan(wanted))CHECK(std::isnan(actual));
                else CHECK(actual==wanted || fabs(actual-wanted)<1e-6f);
            }
            // Fixed geometric expectation independent of the reciprocal estimate.
            if(count>0 && std::isfinite(scale))
            {
                const float *v=c.GetFloatAttributePtr(attribute,0);
                CHECK(fabs(v[0]-0.6f*scale)<1e-5f && fabs(v[4]-0.8f*scale)<1e-5f && v[8]==0);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==216);g_pParticleSystemMgr=saved;puts("216 vector normalization cases passed");return 0;
}

int TestRemapScalarOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleRemapScalarOperator(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    const float inputs[]={-1,0,0.25f,0.5f,1,2,nan,inf,-inf};
    auto unit=[](float x){if(x<0)return 0.0f;if(x>1)return 1.0f;return x;};
    for(int output:{3,7,12,16})for(bool same:{false,true})for(int mode=0;mode<4;++mode)
    for(float strength:{-1.0f,0.0f,0.5f,1.0f,2.0f})for(int count:{0,1,5,12})
    {
        const int input=same?output:(output==7?3:7);
        const float inputLow=mode==0?0:(mode==1?1:(mode==2?0.5f:nan));
        const float inputHigh=mode==0?1:(mode==1?-1:(mode==2?0.5f:1));
        const float outputLow=mode==0?0:-2,outputHigh=mode==0?1:3;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("remap_scalar_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Scalar");
        if(input!=7)entry->SetValue("input field",input);
        if(output!=3)entry->SetValue("output field",output);
        if(mode){entry->SetValue("input minimum",inputLow);entry->SetValue("input maximum",inputHigh);entry->SetValue("output minimum",outputLow);entry->SetValue("output maximum",outputHigh);}
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->*Access(SimUpdated{})|=1u<<input;
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==(1u<<input) && op->GetWrittenAttributes()==(1u<<output) && op->GetFilter()==8);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);float expected[16];
            for(int i=0;i<16;++i)
            {
                const float in=inputs[i%9],old=same?in:0.25f;
                *c.GetFloatAttributePtrForWrite(input,i)=in;*c.GetFloatAttributePtrForWrite(output,i)=old;expected[i]=old;
                if(i<count)
                {
                    float low=(output==7||output==16)?unit(outputLow):outputLow;
                    float high=(output==7||output==16)?unit(outputHigh):outputHigh;
                    float mapped;
                    if(mode==2)mapped=(in-0.5f)>=0?high:low;
                    else mapped=low+(high-low)*unit((in-inputLow)/(inputHigh-inputLow));
                    expected[i]=old+(mapped-old)*strength;
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)
            {
                float actual=*c.GetFloatAttributePtr(output,i);
                if(std::isnan(expected[i]))CHECK(std::isnan(actual));else CHECK(actual==expected[i]);
                if(!same)
                {
                    float actualInput=*c.GetFloatAttributePtr(input,i);
                    if(std::isnan(inputs[i%9]))CHECK(std::isnan(actualInput));else CHECK(actualInput==inputs[i%9]);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==640);g_pParticleSystemMgr=saved;puts("640 scalar remapping cases passed");return 0;
}

int TestRemapVelocityOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleRemapVelocityOperator(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for(int output:{0,2,6})for(bool normalized:{false,true})for(float scale:{-2.0f,0.0f,1.0f})
    for(float dt:{-0.25f,0.0f,1e-22f,0.25f,2.0f,nan,inf})for(int count:{0,5,12})for(float strength:{0.0f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("remap_velocity_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Velocity to Vector");
        if(output)entry->SetValue("output field",output);
        if(normalized)entry->SetValue("normalize",true);
        if(scale!=1)entry->SetValue("scale factor",scale);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        // Match the native mask but supply actual simulation position storage.
        definition->*Access(SimUpdated{})|=5;
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==3 && op->GetWrittenAttributes()==(1u<<output));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flPreviousDt=dt;c.m_flDt=99;
            Vector expected[16],beforeCurrent[16],beforePrevious[16];
            for(int i=0;i<16;++i)
            {
                Vector current(10+float(i),20,30),delta=i%3?Vector(3,4,-12):Vector(0,0,0),previous=current-delta;
                beforeCurrent[i]=current;beforePrevious[i]=previous;
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=current[a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=previous[a];}
                if(output==6)for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(output,i)[a*4]=-9;
                expected[i]=output==0?current:(output==2?previous:Vector(-9,-9,-9));
                if(i<((count+3)&~3))
                {
                    if(normalized)
                    {
                        float squared=(delta.y*delta.y+delta.x*delta.x)+delta.z*delta.z;
                        float estimate=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(squared)));
                        float inverse=((3-(estimate*estimate)*squared)*estimate)*0.5f;
                        for(int a=0;a<3;++a)expected[i][a]=(delta[a]*inverse)*scale;
                    }
                    else
                    {
                        double timestep=double(dt);if(timestep<1e-20)timestep=1e-20;
                        float multiplier=float(double(scale)/timestep);
                        for(int a=0;a<3;++a)expected[i][a]=delta[a]*multiplier;
                    }
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                float actual=c.GetFloatAttributePtr(output,i)[a*4],wanted=expected[i][a];
                if(std::isnan(wanted))CHECK(std::isnan(actual));else CHECK(actual==wanted || fabs(actual-wanted)<1e-6f);
                if(output!=0)CHECK(c.GetFloatAttributePtr(0,i)[a*4]==beforeCurrent[i][a]);
                if(output!=2)CHECK(c.GetFloatAttributePtr(2,i)[a*4]==beforePrevious[i][a]);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==756);g_pParticleSystemMgr=saved;puts("756 velocity-to-vector remapping cases passed");return 0;
}

int TestMaxVelocityOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleMaxVelocityOperator(owner);int cases=0;
    for(int cp:{-1,2,90,256,-256})for(int field:{-2,1,5})for(float limit:{-2.0f,0.0f,4.0f,100.0f})
    for(float dt:{-0.25f,0.0f,0.25f})for(int count:{0,1,5,12})for(float strength:{0.0f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("max_velocity_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Movement Max Velocity");
        if(limit!=0)entry->SetValue("Maximum Velocity",limit);
        if(cp!=-1)entry->SetValue("Override Max Velocity from this CP",cp);
        entry->SetValue("Override CP field",field);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==5 && op->GetWrittenAttributes()==5);
        CHECK(op->GetReadControlPointMask()==(cp==2?uint64(4):((cp==256||cp==-256)?uint64(1):0)));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flDt=dt;c.m_flPreviousDt=99;
            for(int point=0;point<c.m_nNumControlPointsAllocated;++point)c.SetControlPoint(point,Vector(2+float(point),5+float(point),8+float(point)));
            const int selected=cp>=90?c.m_nNumControlPointsAllocated-1:cp;
            const float cpValues[]={2+float(selected),5+float(selected),8+float(selected)};
            const float speed=cp<0?limit:cpValues[clamp(field,0,2)];
            Vector expected[16],previousValues[16];
            for(int i=0;i<16;++i)
            {
                const Vector previous(float(i),-2,3),delta=i%3?Vector(3,4,-12):Vector(0,0,0);
                previousValues[i]=previous;expected[i]=previous+delta;
                for(int a=0;a<3;++a){c.GetFloatAttributePtrForWrite(0,i)[a*4]=expected[i][a];c.GetFloatAttributePtrForWrite(2,i)[a*4]=previous[a];}
                if(i<count)
                {
                    float length=sqrtf((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
                    float squared=((delta.x*delta.x+FLT_EPSILON)+delta.y*delta.y)+delta.z*delta.z;
                    float estimate=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(squared)));
                    float inverse=(3-(estimate*squared)*estimate)*(estimate*0.5f);
                    float maximum=speed*dt,distance=maximum>length?length:maximum;
                    for(int a=0;a<3;++a)expected[i][a]=previous[a]+(delta[a]*inverse)*distance;
                }
            }
            op->Operate(&c,strength,nullptr);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected[i][a])<1e-5f);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==previousValues[i][a]);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==1440);g_pParticleSystemMgr=saved;puts("1440 maximum velocity cases passed");return 0;
}

int TestPlaneCullOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticlePlaneCullOperator(owner);int cases=0;
    const Vector normals[]={Vector(0,0,1),Vector(0,0,-2),Vector(3,4,0),Vector(0,0,0)};
    for(int cp:{0,2,90})for(const Vector &normal:normals)for(float offset:{-2.0f,0.0f,3.0f})
    for(int count:{0,1,5,12})for(float strength:{0.0f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("plane_cull_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Cull when crossing plane");
        if(cp)entry->SetValue("Control Point for point on plane",cp);
        if(offset)entry->SetValue("Cull plane offset",offset);
        if(normal!=Vector(0,0,1))entry->SetValue("Plane Normal",normal);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);definition->*Access(SimUpdated{})|=1;
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==1 && op->GetWrittenAttributes()==0 && op->GetFilter()==4);
        CHECK(op->GetReadControlPointMask()==(cp<64?uint64(1)<<cp:0));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            for(int point=0;point<c.m_nNumControlPointsAllocated;++point)c.SetControlPoint(point,Vector(10+float(point),20,30));
            const int selected=cp==90?c.m_nNumControlPointsAllocated-1:cp;const Vector center(10+float(selected),20,30);
            float squared=(normal.y*normal.y+normal.x*normal.x)+normal.z*normal.z;
            float estimate=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(squared)));
            float inverse=((3-(estimate*estimate)*squared)*estimate)*0.5f;
            const Vector unit=normal*inverse,plane=center-unit*offset;
            Vector positions[16];int expected[16],expectedCount=0,activeKilled=0;
            for(int i=0;i<16;++i)
            {
                positions[i]=center+Vector(float(i)-5,float(i%3)-1,float(i)-4);
                for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(0,i)[a*4]=positions[i][a];
                const Vector delta=positions[i]-plane;
                float distance=(delta.y*unit.y+delta.x*unit.x)+delta.z*unit.z;
                if(i<((count+3)&~3) && std::signbit(distance))
                {expected[expectedCount++]=i;if(i<count)++activeKilled;}
            }
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            op->Operate(&c,strength,nullptr);CHECK((c.*Access(KillCount{}))==expectedCount);
            for(int i=0;i<expectedCount;++i)CHECK(kills[i].nIndex==unsigned(expected[i]) && kills[i].nFlags==0);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)CHECK(c.GetFloatAttributePtr(0,i)[a*4]==positions[i][a]);
            (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==count-activeKilled);
            c.*Access(KillItems{})=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==288);g_pParticleSystemMgr=saved;puts("288 plane-cull and kill-compaction cases passed");return 0;
}

int TestDistanceCullOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleDistanceCullOperator(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for(int cp:{0,2,90})for(bool inside:{false,true})for(float radius:{-1.0f,0.0f,2.0f,5.0f,nan,inf})
    for(bool offset:{false,true})for(int count:{0,1,5,12})for(float strength:{0.0f,1.0f})
    {
        const Vector shift=offset?Vector(2,-3,4):Vector(0,0,0);
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("distance_cull_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Cull when crossing sphere");
        if(cp)entry->SetValue("Control Point",cp);
        if(radius!=0)entry->SetValue("Cull Distance",radius);
        if(offset)entry->SetValue("Control Point offset",shift);
        if(inside)entry->SetValue("Cull inside instead of outside",true);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);definition->*Access(SimUpdated{})|=1;
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==1 && op->GetWrittenAttributes()==0 && op->GetFilter()==4);
        CHECK(op->GetReadControlPointMask()==(cp<64?uint64(1)<<cp:0));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            for(int point=0;point<c.m_nNumControlPointsAllocated;++point)c.SetControlPoint(point,Vector(10+float(point),20,30));
            const int selected=cp==90?c.m_nNumControlPointsAllocated-1:cp;
            const Vector center=Vector(10+float(selected),20,30)+shift;
            Vector positions[16];int expected[16],expectedCount=0,activeKilled=0;
            const Vector deltas[]={Vector(0,0,0),Vector(2,0,0),Vector(3,4,0),Vector(-6,0,0),Vector(nan,0,0),Vector(inf,0,0),Vector(0,1,0),Vector(0,0,-5)};
            for(int i=0;i<16;++i)
            {
                positions[i]=center+deltas[i%8];for(int a=0;a<3;++a)c.GetFloatAttributePtrForWrite(0,i)[a*4]=positions[i][a];
                const Vector d=positions[i]-center;float distance=sqrtf((d.y*d.y+d.x*d.x)+d.z*d.z);
                if(i<((count+3)&~3) && (inside?distance<radius:radius<distance))
                {expected[expectedCount++]=i;if(i<count)++activeKilled;}
            }
            if(count==0 && strength==0 && std::isfinite(radius))
            {
                MaterialService service;materials=g_pMaterialSystem=&service;
                service.context.mesh.expectedVertices=136;service.context.mesh.expectedIndices=448;
                op->Render(&c);auto &mesh=service.context.mesh;
                CHECK(mesh.draws==1 && mesh.unlocks==1 && mesh.primitive==MATERIAL_LINES && service.context.bound==&service.material[1]);
                CHECK(service.context.begins==1 && service.context.ends==1 && service.context.releases==1);
                for(int v=0;v<136;++v)
                {
                    const auto &vertex=mesh.vertices[v];Vector d(vertex.position[0]-center.x,vertex.position[1]-center.y,vertex.position[2]-center.z);
                    CHECK(fabs(d.Length()-fabs(radius))<0.0001f);
                    for(int a=0;a<4;++a)CHECK(vertex.color[a]==255);
                }
                CHECK(fabs(mesh.vertices[0].position[2]-(center.z+radius))<0.0001f);
                CHECK(fabs(mesh.vertices[135].position[2]-(center.z-radius))<0.0001f);
                for(int i=0;i<448;i+=2)
                {
                    const int a=mesh.indices[i],b=mesh.indices[i+1];CHECK(a<136 && b<136);
                    CHECK(b-a==17 || (b-a==1 && a/17==b/17));
                }
                ShutdownStandardMaterials();materials=g_pMaterialSystem=nullptr;
                for(auto &material:service.material)CHECK(material.refs==0);
            }
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;op->Operate(&c,strength,nullptr);
            CHECK((c.*Access(KillCount{}))==expectedCount);
            for(int i=0;i<expectedCount;++i)CHECK(kills[i].nIndex==unsigned(expected[i]) && kills[i].nFlags==0);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {float actual=c.GetFloatAttributePtr(0,i)[a*4];if(std::isnan(positions[i][a]))CHECK(std::isnan(actual));else CHECK(actual==positions[i][a]);}
            (c.*Access(ApplyKills{}))();CHECK(c.m_nActiveParticles==count-activeKilled);c.*Access(KillItems{})=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==576);g_pParticleSystemMgr=saved;puts("576 sphere cull cases and 48 native wireframe previews passed");return 0;
}

int TestPositionOffsetInitializer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticlePositionOffsetInitializer(owner);
    for(int cp:{-3,2,90})for(int count:{0,1,5})for(int first:{0,3})for(int seed:{37,4095})
    for(bool local:{false,true})for(bool proportional:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("position_offset_fixture");root->SetValue("max_particles",12);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Position Modify Offset Random");
        entry->SetValue("control_point_number",cp);entry->SetValue("offset min",Vector(-1,2,-3));entry->SetValue("offset max",Vector(4,-2,6));
        entry->SetValue("offset in local space 0/1",local);entry->SetValue("offset proportional to radius 0/1",proportional);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=8|256;
        auto *op=definition->m_Initializers[0];const int point=clamp(cp,0,63);
        CHECK(op->GetReadAttributes()==0x10d&&op->GetWrittenAttributes()==5&&op->GetReadControlPointMask()==(uint64(1)<<point));
        CHECK(op->InitMultipleOverride());
        {
            Collection c;(c.*Access(Init{}))(definition,0,seed);c.SetNActiveParticles(8);c.m_flCurTime=.5f;c.m_flDt=.25f;
            c.SetControlPoint(point,Vector(100,200,300));c.SetControlPointOrientation(point,Vector(0,0,1),Vector(0,1,0),Vector(1,0,0));
            for(int i=0;i<12;++i)
            {
                *c.GetFloatAttributePtrForWrite(3,i)=float(i%3)-1;
                *c.GetFloatAttributePtrForWrite(8,i)=float(i)*.125f;
                for(int a=0;a<3;++a)
                {c.GetFloatAttributePtrForWrite(0,i)[a*4]=float(i+a);c.GetFloatAttributePtrForWrite(2,i)[a*4]=float(i+a)-2;}
            }
            {
                MaterialService service;materials=g_pMaterialSystem=&service;
                op->Render(&c);
                CHECK(service.context.mesh.draws==1 && service.context.mesh.unlocks==1);
                CHECK(service.context.bound==&service.material[1]);
                CHECK(service.context.begins==1 && service.context.ends==1 && service.context.releases==1);
                // Expected native preview bounds: world mode adds CP position;
                // local mode rotates each bound, does not add CP translation.
                const Vector lo=local?Vector(-3,-2,-1):Vector(99,202,297);
                const Vector hi=local?Vector(6,2,4):Vector(104,198,306);
                int cornerCounts[8]{};
                for(int v=0;v<48;++v)
                {
                    const auto &vertex=service.context.mesh.vertices[v];
                    CHECK(vertex.color[0]==0 && vertex.color[1]==192 && vertex.color[2]==192 && vertex.color[3]==255);
                    int corner=0;
                    for(int axis=0;axis<3;++axis)
                    {
                        if(fabs(vertex.position[axis]-hi[axis])<1e-5f)corner|=1<<axis;
                        else CHECK(fabs(vertex.position[axis]-lo[axis])<1e-5f);
                    }
                    ++cornerCounts[corner];
                }
                for(int n:cornerCounts)CHECK(n==6);
                ShutdownStandardMaterials();
                for(auto &material:service.material)CHECK(material.refs==0);
                materials=g_pMaterialSystem=nullptr;
            }
            c.*Access(RandomQueries{})=17;
            op->InitNewParticles(&c,first,count,5,nullptr);
            CHECK((c.*Access(RandomQueries{}))==17+3*count);
            for(int i=0;i<12;++i)
            {
                Vector offset(0,0,0);
                if(i>=first&&i<first+count)
                {
                    Vector lo(-1,2,-3),hi(4,-2,6);
                    if(proportional){lo*=float(i%3)-1;hi*=float(i%3)-1;}
                    for(int a=0;a<3;++a)offset[a]=lo[a]+(hi[a]-lo[a])*s_pRandomFloats[(2*seed+17+3*(i-first)+a)&RANDOM_FLOAT_MASK];
                    if(local)offset=Vector(offset.z,-offset.y,offset.x);
                }
                for(int a=0;a<3;++a)
                {
                    CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-(float(i+a)+offset[a]))<1e-5f);
                    CHECK(fabs(c.GetFloatAttributePtr(2,i)[a*4]-(float(i+a)-2+offset[a]))<1e-5f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;puts("144 position-offset initialization and editor preview cases passed");return 0;
}

int TestControlPointMatrix()
{
    for(int requested:{0,2,63})for(float time:{-1.0f,.25f,.375f,.5f,.75f})
    for(float dt:{0.0f,.25f})for(int orientation=0;orientation<3;++orientation)
    {
        CParticleSystemDefinition definition;ConfigureDefinition(definition);definition.MarkReadsControlPoint(2);
        Collection c;(c.*Access(Init{}))(&definition,0,37);c.m_flCurTime=.5f;c.m_flDt=dt;
        CHECK(c.m_nNumControlPointsAllocated==4);
        const Vector forwards[]={Vector(0,1,0),Vector(0,0,1),Vector(2,3,4)};
        const Vector rights[]={Vector(1,0,0),Vector(0,1,0),Vector(-1,2,3)};
        const Vector ups[]={Vector(0,0,1),Vector(1,0,0),Vector(0,0,0)};
        for(int point=0;point<4;++point)
        {
            auto &cp=c.m_pCPInfo[point].m_ControlPoint;
            cp.m_Position=Vector(float(point)+4,8,12);cp.m_PrevPosition=Vector(float(point),0,0);
            cp.m_ForwardVector=forwards[orientation];cp.m_RightVector=rights[orientation];cp.m_UpVector=ups[orientation];
        }
        matrix3x4_t transform;c.GetControlPointTransformAtTime(requested,time,&transform);
        int point=requested==63?3:requested;
        const float fraction=dt==0?1:(MAX(time,.5f-dt)-(.5f-dt))/dt;
        const Vector expected(float(point)+4*fraction,8*fraction,12*fraction);
        for(int row=0;row<3;++row)
        {
            CHECK(transform[row][0]==forwards[orientation][row]);
            CHECK(transform[row][1]==-rights[orientation][row]);
            CHECK(transform[row][2]==ups[orientation][row]);
            CHECK(transform[row][3]==expected[row]);
        }
        Vector rotated;VectorRotate(Vector(1,0,0),transform,rotated);
        CHECK(rotated==forwards[orientation]);
        VectorRotate(Vector(0,1,0),transform,rotated);CHECK(rotated==-rights[orientation]);
    }
    puts("90 control-point matrix cases passed");return 0;
}

int TestPathValues()
{
    for(int seed:{37,4095})for(int timing=0;timing<3;++timing)for(int control:{0,1,2,7})
    for(int geometry=0;geometry<4;++geometry)for(int orientation=0;orientation<3;++orientation)
    for(float bulge:{-1.0f,0.0f,2.0f})for(float midpoint:{0.0f,.5f,1.25f})
    {
        CParticleSystemDefinition definition;ConfigureDefinition(definition);definition.MarkReadsControlPoint(2);
        Collection c;(c.*Access(Init{}))(&definition,0,seed);c.m_flCurTime=.5f;c.m_flDt=timing? .25f:0.0f;
        const float time=timing==2?.75f:.375f;
        Vector current0(0,0,0),current1=geometry==0?Vector(8,4,2):(geometry==1?Vector(0,0,0):(geometry==2?Vector(.5e-6f,0,0):Vector(1.5e-6f,0,0)));
        Vector previous0=geometry==0?Vector(-1,2,-3):current0,previous1=geometry==0?Vector(4,-2,1):current1;
        c.SetControlPoint(0,current0);c.SetControlPoint(2,current1);
        c.m_pCPInfo[0].m_ControlPoint.m_PrevPosition=previous0;c.m_pCPInfo[2].m_ControlPoint.m_PrevPosition=previous1;
        const Vector forward0=orientation==0?Vector(0,1,0):(orientation==1?Vector(2,1,-1):Vector(0,0,0));
        const Vector forward1=orientation==0?Vector(1,0,0):(orientation==1?Vector(0,0,0):Vector(-1,2,1));
        c.m_pCPInfo[0].m_ControlPoint.m_ForwardVector=forward0;c.m_pCPInfo[2].m_ControlPoint.m_ForwardVector=forward1;
        CPathParameters path;path.m_nStartControlPointNumber=0;path.m_nEndControlPointNumber=2;
        path.m_nBulgeControl=control;path.m_flBulge=bulge;path.m_flMidPoint=midpoint;
        c.*Access(RandomQueries{})=17;
        Vector start,middle,end;c.CalculatePathValues(path,time,&start,&middle,&end);
        CHECK((c.*Access(RandomQueries{}))==17);
        Vector first=current0,last=current1;
        if(timing)
        {
            const float fraction=(time-.25f)/.25f;
            first=previous0+(current0-previous0)*fraction;last=previous1+(current1-previous1)*fraction;
        }
        CHECK((start-first).Length()<1e-6f&&(end-last).Length()<1e-6f);
        Vector delta=last-first,expected=delta*midpoint+first;
        if(control==0)
        {
            for(int a=0;a<3;++a)expected[a]+=s_pRandomFloats[(seed+a)&RANDOM_FLOAT_MASK]*(bulge-(-bulge))+(-bulge);
        }
        else
        {
            const Vector forward=control==2?forward1:forward0;
            const float length=sqrtf((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
            const float forwardLength=sqrtf((forward.y*forward.y+forward.z*forward.z)+forward.x*forward.x);
            float alignmentScale=0;
            if(double(length)>1e-6)
            {
                Vector direction=delta*float(1.0/double(length));
                alignmentScale=1.0f-fabsf((forward.y*direction.y+forward.x*direction.x)+forward.z*direction.z);
            }
            if(double(forwardLength)>1e-6)expected+=forward*(((bulge*length)*alignmentScale)/forwardLength);
        }
        CHECK((middle-expected).Length()<1e-5f);
        Vector startAgain,middleAgain,endAgain;c.CalculatePathValues(path,time,&startAgain,&middleAgain,&endAgain);
        CHECK(startAgain==start&&middleAgain==middle&&endAgain==end&&(c.*Access(RandomQueries{}))==17);
    }
    {
        CParticleSystemDefinition definition;ConfigureDefinition(definition);definition.MarkReadsControlPoint(2);
        Collection c;(c.*Access(Init{}))(&definition,0,37);c.m_flDt=0;
        c.SetControlPoint(0,Vector(0,0,0));c.SetControlPoint(2,Vector(8,0,0));
        c.m_pCPInfo[0].m_ControlPoint.m_ForwardVector=Vector(0,1,0);
        c.m_pCPInfo[2].m_ControlPoint.m_ForwardVector=Vector(1,0,0);
        CPathParameters path;path.m_nStartControlPointNumber=0;path.m_nEndControlPointNumber=2;
        path.m_nBulgeControl=1;path.m_flBulge=.5f;path.m_flMidPoint=.5f;
        Vector start,middle,end;c.CalculatePathValues(path,0,&start,&middle,&end);
        CHECK(start==Vector(0,0,0)&&end==Vector(8,0,0)&&middle==Vector(4,4,0));
        path.m_nBulgeControl=2;c.CalculatePathValues(path,0,&start,&middle,&end);CHECK(middle==Vector(4,0,0));
    }
    puts("2592 path-value cases and two geometric examples passed: interpolation, deterministic bulges, orientation, thresholds and unchanged random query state");return 0;
}

int TestWorldTraceCachedHits()
{
    WorldCollisionQuery query; CParticleSystemMgr owner; CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleConstraints(owner);RegisterParticleMovementOperator(owner);
    for(int mode:{1,2,3})for(float bounce:{0.0f,.5f})for(float slide:{0.0f,.5f})
    for(bool kill:{false,true})for(int first:{0,1})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("world_cached_hit_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Collision via traces");
        entry->SetValue("collision mode",mode);entry->SetValue("radius scale",0.0f);
        entry->SetValue("amount of bounce",bounce);entry->SetValue("amount of slide",slide);entry->SetValue("kill particle on collision",kill);
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Constraints[0];
        CHECK(op->IsFinalConstaint()==(bounce!=0||slide!=0));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(first*4+5);c.m_flCurTime=1;c.m_flDt=.125f;
            auto *cache=static_cast<CWorldCollideContextData*>(MemAlloc_AllocAligned(sizeof(CWorldCollideContextData),16));
            memset(cache,0,sizeof(*cache));c.m_pCollisionCacheData[mode]=cache;
            cache->m_flLastUpdateTime=1;cache->m_nActivePlanes=1;cache->m_bPlaneActive[0]=true;
            cache->m_TraceStartPnt[0].DuplicateVector(Vector(0,0,1));cache->m_TraceEndPnt[0].DuplicateVector(Vector(3,0,-3));
            cache->m_PointOnPlane[0].DuplicateVector(Vector(0,0,0));cache->m_PlaneNormal[0].DuplicateVector(Vector(0,0,1));
            for(int i=0;i<16;++i)
            {
                c.GetFloatAttributePtrForWrite(0,i)[0]=float(i)+3;c.GetFloatAttributePtrForWrite(2,i)[0]=float(i);
                c.GetFloatAttributePtrForWrite(0,i)[4]=c.GetFloatAttributePtrForWrite(2,i)[4]=0;
                c.GetFloatAttributePtrForWrite(0,i)[8]=-3;c.GetFloatAttributePtrForWrite(2,i)[8]=1;
                *c.GetFloatAttributePtrForWrite(1,i)=10;
            }
            query.calls.clear();CHECK(op->EnforceConstraint(first,2,&c,nullptr,5));CHECK(query.calls.empty());
            const float inverse=SubFloat(ReciprocalSqrtEstSIMD(ReplicateX4(25)),0);
            const Vector reflected=Vector(3*inverse,0,4*inverse)*bounce,tangent=Vector(3,0,0)*slide;
            for(int i=0;i<16;++i)
            {
                const bool hit=i>=first*4 && i<first*4+(mode==3?5:8);
                Vector expected(float(i)+3,0,-3),history(float(i),0,1);
                if(hit&&!kill)
                {
                    expected=history+Vector(3,0,-4)*.25f;
                    if(bounce!=0||slide!=0)
                    {
                        expected+=reflected*.75f;expected+=tangent*.75f;
                        history=expected-(tangent+reflected);
                    }
                }
                for(int a=0;a<3;++a)
                {
                    CHECK(fabs(c.GetFloatAttributePtr(0,i)[a*4]-expected[a])<1e-5f);
                    CHECK(fabs(c.GetFloatAttributePtr(2,i)[a*4]-history[a])<1e-5f);
                }
                CHECK(*c.GetFloatAttributePtr(1,i)==(hit&&kill?0:10));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;puts("48 parsed cached-hit cases passed: bounce/slide/kill and partial blocks");return 0;
}

int TestWorldTraceCacheOwnership()
{
    WorldCollisionQuery query; CParticleSystemMgr owner; CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr; g_pParticleSystemMgr=&owner;
    RegisterParticleConstraints(owner); RegisterParticleMovementOperator(owner);
    const char *names[]={"Constrain distance to control point","Prevent passing through a plane",
        "Prevent passing through static part of world","Collision via traces",
        "Constrain distance to path between two control points","Constrain particles to a box"};
    const auto &registered=owner.GetAvailableParticleOperatorList(FUNCTION_CONSTRAINT);
    CHECK(registered.Count()==6);
    for(int i=0;i<6;++i)CHECK(!strcmp(registered[i]->GetName(),names[i]));
    for(int mode:{1,2,3})for(bool shared:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("world_trace_cache_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Collision via traces");entry->SetValue("collision mode",mode);
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Constraints[0];
        {
            Collection parent;(parent.*Access(Init{}))(definition,0,37);
            CWorldCollideContextData *retained=nullptr;
            {
                Collection c;(c.*Access(Init{}))(definition,0,37);c.m_pParent=shared?&parent:nullptr;
                c.SetNActiveParticles(4);c.m_flCurTime=.5f;c.m_flDt=.125f;
                for(int i=0;i<4;++i)for(int a=0;a<3;++a)
                {c.GetFloatAttributePtrForWrite(0,i)[a*4]=0;c.GetFloatAttributePtrForWrite(2,i)[a*4]=0;}
                query.calls.clear();query.fraction=1;
                CHECK(!op->EnforceConstraint(0,0,&c,nullptr,4));
                CHECK(!(shared?parent.m_pCollisionCacheData[mode]:c.m_pCollisionCacheData[mode]));
                CHECK(!op->EnforceConstraint(0,1,&c,nullptr,4));
                auto *cache=shared?parent.m_pCollisionCacheData[mode]:c.m_pCollisionCacheData[mode];
                CHECK(cache && cache->m_flLastUpdateTime==.5f);
                const size_t traces=mode==1?52:(mode==2?1:26);
                CHECK(query.calls.size()==traces);
                if(shared)CHECK(!c.m_pCollisionCacheData[mode]);
                for(int i=0;i<4;++i)if(i!=mode)CHECK(!c.m_pCollisionCacheData[i]&&!parent.m_pCollisionCacheData[i]);
                query.calls.clear();op->EnforceConstraint(0,1,&c,nullptr,4);CHECK(query.calls.empty());
                c.m_flCurTime=.75f;op->EnforceConstraint(0,1,&c,nullptr,4);
                CHECK(query.calls.empty() && cache->m_flLastUpdateTime==.75f);
                c.SetControlPoint(0,Vector(6,0,0));op->EnforceConstraint(0,1,&c,nullptr,4);CHECK(query.calls.empty());
                c.m_flCurTime=1;op->EnforceConstraint(0,1,&c,nullptr,4);
                CHECK(query.calls.size()==(mode==2?0:traces));
                CHECK(cache->m_flLastUpdateTime==1);
                CHECK(cache->m_vecLastUpdateOrigin==(mode==2?Vector(0,0,0):Vector(6,0,0)));
                if(shared)retained=cache;
            }
            if(shared)
            {
                CHECK(parent.m_pCollisionCacheData[mode]==retained);
                Collection sibling;(sibling.*Access(Init{}))(definition,0,37);sibling.m_pParent=&parent;
                sibling.SetNActiveParticles(4);sibling.m_flCurTime=1;
                for(int i=0;i<4;++i)for(int a=0;a<3;++a)
                {sibling.GetFloatAttributePtrForWrite(0,i)[a*4]=0;sibling.GetFloatAttributePtrForWrite(2,i)[a*4]=0;}
                query.calls.clear();op->EnforceConstraint(0,1,&sibling,nullptr,4);
                CHECK(query.calls.empty() && !sibling.m_pCollisionCacheData[mode]);
                CHECK(parent.m_pCollisionCacheData[mode]==retained);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;puts("Six cached-mode ownership/update cases and native constraint registration order passed");return 0;
}

int TestWorldTraceConstraint()
{
    WorldCollisionQuery query; CParticleSystemMgr owner; CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr; g_pParticleSystemMgr=&owner;
    RegisterParticleWorldTraceConstraint(owner); RegisterParticleMovementOperator(owner);
    for(bool kill:{false,true})for(bool confirm:{false,true})for(bool solid:{false,true})
    for(bool brush:{false,true})for(float speed:{-1.0f,8.0f})for(float fraction:{.25f,1.0f})
    {
        BeginDMXContext(); auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("world_trace_fixture"); root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator"); entry->SetValue("functionName","Collision via traces");
        entry->SetValue("kill particle on collision",kill); entry->SetValue("Confirm Collision",confirm);
        entry->SetValue("brush only",brush); entry->SetValue("minimum speed to kill on collision",speed);
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *movement=CreateDmxElement("DmeParticleOperator");movement->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(movement);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Constraints.Count()==1);auto *op=definition->m_Constraints[0];
        CHECK(op->GetReadAttributes()==9 && op->GetWrittenAttributes()==3 && op->GetReadControlPointMask()==1);
        CHECK(op->GetRequiredContextBytes()==0 && !op->IsFinalConstaint());
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(4);c.m_flDt=1;
            for(int i=0;i<4;++i)
            {
                c.GetFloatAttributePtrForWrite(0,i)[0]=c.GetFloatAttributePtrForWrite(2,i)[0]=float(i);
                c.GetFloatAttributePtrForWrite(0,i)[4]=c.GetFloatAttributePtrForWrite(2,i)[4]=0;
                c.GetFloatAttributePtrForWrite(0,i)[8]=i==3?1:-3;
                c.GetFloatAttributePtrForWrite(2,i)[8]=1;
                *c.GetFloatAttributePtrForWrite(1,i)=10;
            }
            query.calls.clear();query.solidQueries=0;query.fraction=fraction;query.pointSolid=solid;
            CHECK(!op->EnforceConstraint(0,0,&c,nullptr,4));CHECK(query.calls.empty());
            CHECK(op->EnforceConstraint(0,1,&c,nullptr,4)==(fraction<1));
            CHECK(query.calls.size()==4);CHECK(query.solidQueries==(confirm&&fraction<1?3:0));
            for(int i=0;i<4;++i)
            {
                CHECK(query.calls[i].group==17 && query.calls[i].mask==(brush?0x400bu:0x0200400bu));
                const bool hit=i<3 && fraction<1 && (!confirm||solid);
                const float expected=i==3?1:(hit&&!kill?0:-3);
                CHECK(c.GetFloatAttributePtr(0,i)[8]==expected);
                CHECK(c.GetFloatAttributePtr(2,i)[8]==1);
                CHECK(*c.GetFloatAttributePtr(1,i)==(hit&&(kill||speed>0)?0:10));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;puts("64 parsed world-trace cases passed");return 0;
}

int TestWorldCollisionResponse()
{
    const Vector normals[]={Vector(0,0,1),Vector(0,0,0),Vector(0,0,2)};
    for(unsigned mask=0;mask<16;++mask)for(float bounce:{0.0f,.5f,1.0f,-1.0f})
    for(float slide:{0.0f,.5f,1.0f,-1.0f})for(const Vector &normal:normals)
    {
        FourVectors position,previous,direction;
        direction.DuplicateVector(Vector(.6f,0,-.8f));
        ParticleWorldIntersection hit; hit.normal.DuplicateVector(normal);
        fltx4 active=Four_Zeros;
        const float fractions[]={0,.25f,.5f,1};
        for(int lane=0;lane<4;++lane)
        {
            SubFloat(previous.x,lane)=float(lane); SubFloat(previous.y,lane)=2; SubFloat(previous.z,lane)=5;
            SubFloat(position.x,lane)=float(lane)+3; SubFloat(position.y,lane)=2; SubFloat(position.z,lane)=1;
            SubFloat(hit.fraction,lane)=fractions[lane]; SubFloat(hit.remaining,lane)=1-fractions[lane];
            SubInt(active,lane)=(mask&(1u<<lane))?0xffffffff:0;
        }
        ParticleWorldCollisionResponse(position,previous,direction,hit,active,bounce,slide);
        for(int lane=0;lane<4;++lane)
        {
            const Vector old(float(lane),2,5),motion(3,0,-4),dir(.6f,0,-.8f);
            Vector expected=old+motion,history=old;
            if(mask&(1u<<lane))
            {
                expected=old+motion*fractions[lane];
                if(bounce!=0||slide!=0)
                {
                    const Vector reflected=(dir-normal*(2.0f*DotProduct(normal,dir)))*bounce;
                    const Vector tangent=(motion-normal*DotProduct(normal,motion))*slide;
                    expected+=reflected*(1-fractions[lane]); expected+=tangent*(1-fractions[lane]);
                    history=expected-(tangent+reflected);
                }
            }
            CHECK(fabs(SubFloat(position.x,lane)-expected.x)<1e-5f);
            CHECK(fabs(SubFloat(position.y,lane)-expected.y)<1e-5f);
            CHECK(fabs(SubFloat(position.z,lane)-expected.z)<1e-5f);
            CHECK(fabs(SubFloat(previous.x,lane)-history.x)<1e-5f);
            CHECK(fabs(SubFloat(previous.y,lane)-history.y)<1e-5f);
            CHECK(fabs(SubFloat(previous.z,lane)-history.z)<1e-5f);
        }
    }
    // Fixed head-on bounce: direction drives bounce magnitude, not travel length.
    FourVectors position,previous,direction;
    position.DuplicateVector(Vector(0,0,-3)); previous.DuplicateVector(Vector(0,0,1));
    direction.DuplicateVector(Vector(0,0,-1));
    ParticleWorldIntersection hit; hit.fraction=ReplicateX4(.25f); hit.remaining=ReplicateX4(.75f);
    hit.normal.DuplicateVector(Vector(0,0,1));
    ParticleWorldCollisionResponse(position,previous,direction,hit,CmpEqSIMD(Four_Zeros,Four_Zeros),1,0);
    CHECK(SubFloat(position.z,0)==.75f && SubFloat(previous.z,0)==-.25f);
    puts("768 world bounce/slide response cases and head-on regression passed"); return 0;
}

int TestAlternateWorldIntersection()
{
    WorldCollisionQuery query; CParticleSystemMgr owner; CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr; g_pParticleSystemMgr=&owner;
    FourVectors start,end; start.DuplicateVector(Vector(0,0,1)); end.DuplicateVector(Vector(0,0,-1));
    for(int cacheMode:{0,1,2})for(int mode:{1,3})for(unsigned mask=0;mask<16;++mask)
    for(float fraction:{.001f,.25f,1.0f})
    {
        CWorldCollideContextData cache; memset(&cache,0,sizeof(cache));
        if(cacheMode==2)
        {
            cache.m_nActivePlanes=1; cache.m_bPlaneActive[0]=true;
            cache.m_TraceStartPnt[0]=start; cache.m_TraceEndPnt[0]=end;
            cache.m_PointOnPlane[0].DuplicateVector(Vector(0,0,0));
            cache.m_PlaneNormal[0].DuplicateVector(Vector(0,0,1));
        }
        fltx4 active=Four_Zeros;
        for(int lane=0;lane<4;++lane)SubInt(active,lane)=(mask&(1u<<lane))?0xffffffff:0;
        query.calls.clear(); query.fraction=fraction;
        ParticleWorldIntersection result;
        ParticleWorldIntersectCached(result,start,end,7,0x400b,mode,cacheMode?&cache:nullptr,active,1);
        int calls=0;
        for(int lane=0;lane<4;++lane)
        {
            const bool enabled=(mask&(1u<<lane))!=0;
            float expected=cacheMode?2.0f:0.0f,remaining=0,normal=0;
            if(cacheMode && mode==3 && enabled)
            {
                if(cacheMode==2){expected=.5f;remaining=.5f;normal=1;}
                else
                {
                    const auto &call=query.calls[calls++];
                    const float extended=1.0f-2.0f*float(300.0/(2.0+0.01));
                    CHECK(call.start==Vector(0,0,1) && call.end==Vector(0,0,extended));
                    CHECK(call.mask==0x400b && call.group==7 && !call.ignore);
                    if(fraction==.001f)
                    {
                        const float point=1.0f+(extended-1.0f)*fraction;
                        expected=(1.0f-point)/((1.0f-point)-(-1.0f-point)); remaining=1.0f-expected; normal=1;
                    }
                }
            }
            CHECK(fabs(SubFloat(result.fraction,lane)-expected)<1e-6f);
            CHECK(fabs(SubFloat(result.remaining,lane)-remaining)<1e-6f);
            CHECK(SubFloat(result.normal.x,lane)==0 && SubFloat(result.normal.y,lane)==0 && SubFloat(result.normal.z,lane)==normal);
        }
        CHECK(int(query.calls.size())==calls);
    }
    g_pParticleSystemMgr=saved; puts("288 alternate world intersection cases passed"); return 0;
}

int TestWorldIntersection()
{
    WorldCollisionQuery query; CParticleSystemMgr owner;
    CHECK(owner.Init(&query,true)); auto *saved=g_pParticleSystemMgr; g_pParticleSystemMgr=&owner;
    FourVectors start,end;
    for(int lane=0;lane<4;++lane)
    {
        SubFloat(start.x,lane)=float(lane); SubFloat(start.y,lane)=2; SubFloat(start.z,lane)=float(lane)-1;
        SubFloat(end.x,lane)=-float(lane); SubFloat(end.y,lane)=-2; SubFloat(end.z,lane)=1-float(lane);
    }
    for(unsigned mask=0;mask<16;++mask)for(float fraction:{0.0f,.25f,1.0f})for(bool solid:{false,true})
    {
        query.calls.clear(); query.fraction=fraction; query.startSolid=solid;
        ParticleWorldIntersection result;
        ParticleWorldIntersect(result,start,end,13,0x400b,nullptr,mask);
        int count=0;
        for(int lane=0;lane<4;++lane)
        {
            bool active=(mask&(1u<<lane))!=0;
            CHECK(SubFloat(result.fraction,lane)==(active?fraction:0));
            CHECK(SubFloat(result.remaining,lane)==(active&&!solid?1-fraction:0));
            CHECK(SubFloat(result.normal.x,lane)==0 && SubFloat(result.normal.y,lane)==0);
            CHECK(SubFloat(result.normal.z,lane)==(active?1:0));
            if(active)
            {
                const auto &call=query.calls[count++];
                CHECK(call.start==Vector(float(lane),2,float(lane)-1));
                CHECK(call.end==Vector(-float(lane),-2,1-float(lane)));
                CHECK(call.mask==0x400b && call.group==13 && !call.ignore);
            }
        }
        CHECK(int(query.calls.size())==count);
    }
    for(int count=0;count<4;++count)for(unsigned mask=0;mask<16;++mask)for(int order=0;order<2;++order)
    {
        CWorldCollideContextData cache;
        memset(&cache,0,sizeof(cache)); cache.m_nActivePlanes=count;
        const Vector normal[3]={Vector(0,0,1),Vector(0,1,0),Vector(0,2,0)};
        const Vector point[3]={Vector(0,0,0),Vector(0,1,0),Vector(0,1,0)};
        for(int j=0;j<count;++j)
        {
            int k=order?count-1-j:j;
            cache.m_PlaneNormal[j].DuplicateVector(normal[k]);
            cache.m_PointOnPlane[j].DuplicateVector(point[k]);
        }
        query.calls.clear(); ParticleWorldIntersection result;
        ParticleWorldIntersect(result,start,end,13,0x400b,&cache,mask);
        CHECK(query.calls.empty());
        for(int lane=0;lane<4;++lane)
        {
            float fraction=2; Vector n(0,0,0);
            const Vector from(float(lane),2,float(lane)-1),to(-float(lane),-2,1-float(lane));
            for(int j=0;j<count;++j)
            {
                int k=order?count-1-j:j;
                const Vector a=from-point[k],b=to-point[k];
                const float d0=(normal[k].y*a.y+normal[k].x*a.x)+normal[k].z*a.z;
                const float d1=(normal[k].y*b.y+normal[k].x*b.x)+normal[k].z*b.z;
                if(d0>=0 && d1<0 && d0/(d0-d1)<fraction)
                {fraction=d0/(d0-d1);n=normal[k];}
            }
            CHECK(SubFloat(result.fraction,lane)==fraction);
            CHECK(SubFloat(result.remaining,lane)==(fraction<1?1-fraction:0));
            CHECK(SubFloat(result.normal.x,lane)==n.x && SubFloat(result.normal.y,lane)==n.y && SubFloat(result.normal.z,lane)==n.z);
        }
    }
    g_pParticleSystemMgr=saved;
    puts("96 direct and 128 cached world intersection cases passed"); return 0;
}

int TestWorldCollideConstraint()
{
    WorldCollisionQuery query;
    CParticleSystemMgr owner; CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr; g_pParticleSystemMgr=&owner;
    RegisterParticleWorldCollideConstraint(owner); RegisterParticleMovementOperator(owner);
    for(int planes : {0,1,2,3}) for(int first : {0,1}) for(int blocks : {0,1,2})
    for(int varying : {0,1})
    {
        BeginDMXContext(); auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("world_collision_fixture"); root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");
        entry->SetValue("functionName","Prevent passing through static part of world");
        root->AddAttribute("constraints")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *move=CreateDmxElement("DmeParticleOperator"); move->SetValue("functionName","Movement Basic");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(move);
        auto *dictionary=owner.*Access(Dictionary{}); auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Constraints.Count()==1);
        if(varying)definition->*Access(SimUpdated{})|=8;
        auto *op=definition->m_Constraints[0];
        CHECK(op->GetWrittenAttributes()==1 && op->GetReadAttributes()==9 && op->GetReadControlPointMask()==1);
        CHECK(op->GetRequiredContextBytes()==7952 && !op->IsFinalConstaint());
        {
            Collection c; (c.*Access(Init{}))(definition,0,37); c.SetNActiveParticles(9);
            c.m_flDt=c.m_flPreviousDt=.125f; c.SetControlPoint(0,Vector(0,0,0));
            CWorldCollideContextData cache;
            op->InitializeContextData(&c,&cache);
            CHECK(cache.m_nActivePlanes==0 && SubFloat(cache.m_PointOnPlane[0].x,0)==0);
            query.calls.clear(); query.fraction=.25f;
            op->SetupConstraintPerFrameData(&c,&cache);
            CHECK(query.calls.size()==52 && cache.m_nActivePlanes==26);
            cache.m_nActivePlanes=planes;
            const Vector points[]={Vector(0,0,0),Vector(1,0,0),Vector(0,0,0)};
            const Vector normals[]={Vector(0,0,1),Vector(1,0,0),Vector(0,0,0)};
            for(int j=0;j<planes;++j)
            {
                cache.m_PointOnPlane[j].DuplicateVector(points[j]);
                cache.m_PlaneNormal[j].DuplicateVector(normals[j]);
                cache.m_bPlaneActive[j]=false; // Native enforcement uses the count, not this flag.
            }
            Vector original[16],expected[16]; bool changed=false;
            for(int i=0;i<16;++i)
            {
                original[i]=expected[i]=Vector(float(i%4)-2,float(i),float(i%5)-2);
                if(varying)*c.GetFloatAttributePtrForWrite(3,i)=float(i%3)*.5f;
                for(int a=0;a<3;++a)
                {
                    c.GetFloatAttributePtrForWrite(0,i)[a*4]=original[i][a];
                    c.GetFloatAttributePtrForWrite(2,i)[a*4]=original[i][a];
                }
                if(i<first*4 || i>=(first+blocks)*4)continue;
                const float radius=*c.GetFloatAttributePtr(3,i);
                for(int j=0;j<planes;++j)
                {
                    const Vector delta=expected[i]-points[j];
                    float distance=(normals[j].x*delta.x+normals[j].y*delta.y)+normals[j].z*delta.z-radius;
                    if(distance<0){expected[i]-=normals[j]*distance; changed=true;}
                }
            }
            CHECK(op->EnforceConstraint(first,blocks,&c,&cache,1)==changed);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                CHECK(c.GetFloatAttributePtr(0,i)[a*4]==expected[i][a]);
                CHECK(c.GetFloatAttributePtr(2,i)[a*4]==original[i][a]);
            }
            // Exercise real movement dispatch with a miss-only world. Zero
            // normals report constraint activity but cannot displace particles.
            query.fraction=1; query.calls.clear();
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
                c.GetFloatAttributePtrForWrite(0,i)[a*4]=original[i][a];
            definition->m_Operators[0]->Operate(&c,1,nullptr);
            CHECK(query.calls.size()==52);
            for(int i=0;i<16;++i)for(int a=0;a<3;++a)
            {
                if(c.GetFloatAttributePtr(0,i)[a*4]!=original[i][a])fprintf(stderr,"world movement planes=%d first=%d blocks=%d varying=%d i=%d axis=%d got=%g expected=%g\n",planes,first,blocks,varying,i,a,c.GetFloatAttributePtr(0,i)[a*4],original[i][a]);
                CHECK(c.GetFloatAttributePtr(0,i)[a*4]==original[i][a]);
            }
        }
        dictionary->DestroyExistingElement(root); CleanupDMX(root); EndDMXContext(true);
    }
    g_pParticleSystemMgr=saved;
    puts("48 world-collision constraint cases and movement dispatch passed");
    return 0;
}

int TestWorldCollisionCache()
{
    WorldCollisionQuery query;
    CParticleSystemMgr owner;
    CParticleSystemMgr *saved = g_pParticleSystemMgr;
    CHECK(owner.Init(&query, true));
    g_pParticleSystemMgr = &owner;
    {
        CParticleSystemDefinition definition; ConfigureDefinition(definition);
        definition.MarkReadsControlPoint(0);
        Collection c; (c.*Access(Init{}))(&definition,0,37);
        c.SetControlPoint(0,Vector(10,20,30));
        const Vector offset(1,2,3), origin(11,22,33);
        for(int mode : {0,1,2,3,4}) for(float fraction : {.25f,1.0f})
        {
            CWorldCollideContextData cache = {};
            query.calls.clear(); query.fraction = fraction;
            cache.CalculatePlanes(&c,mode,17,&offset,0);
            const int count = mode==1?52:(mode==2?1:(mode==3?26:0));
            CHECK(int(query.calls.size())==count);
            CHECK(cache.m_nActivePlanes==(mode==2?1:((mode==1||mode==3)?26:0)));
            for(int i=0;i<count;++i)
            {
                const auto &call=query.calls[i];
                CHECK(call.start==origin && call.mask==0x0200400b && !call.ignore && call.group==17);
                if(mode==2) CHECK(call.end==origin+Vector(-1000,0,0));
                else
                {
                    int index=0;
                    for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z)
                    {
                        if(x==0&&y==0&&z==0)continue;
                        if(index++==i%26)CHECK(call.end==origin+Vector(float(x)*1000,float(y)*1000,float(z)*1000));
                    }
                }
            }
            if(count && fraction<1)
            {
                const Vector expected=origin+(query.calls[0].end-origin)*fraction;
                for(int lane=0;lane<4;++lane)
                {
                    CHECK(SubFloat(cache.m_PointOnPlane[0].x,lane)==expected.x);
                    CHECK(SubFloat(cache.m_PointOnPlane[0].y,lane)==expected.y);
                    CHECK(SubFloat(cache.m_PointOnPlane[0].z,lane)==expected.z);
                    CHECK(SubFloat(cache.m_PlaneNormal[0].z,lane)==1);
                }
            }
            if(count && fraction==1)CHECK(cache.m_bPlaneActive[0]==(mode!=2));
            if(mode==2)
            {
                cache.CalculatePlanes(&c,mode,17,nullptr,0);
                CHECK(int(query.calls.size())==count);
            }
        }
        CWorldCollideContextData cache = {};
        cache.m_flLastUpdateTime=1;
        cache.m_vecLastUpdateOrigin=Vector(10,20,30);
        query.calls.clear();
        cache.CalculatePlanes(&c,3,0,nullptr,1);
        CHECK(query.calls.empty());
        cache.CalculatePlanes(&c,3,0,nullptr,0);
        CHECK(query.calls.size()==26 && cache.m_flLastUpdateTime==1);
        query.fraction=.5f;
        cache.SetBaseTrace(0,Vector(2,4,6),Vector(10,20,30),8,false);
        query.fraction=1;
        cache.SetBaseTrace(0,Vector(20,40,60),Vector(1,2,3),8,true);
        CHECK(SubFloat(cache.m_PointOnPlane[0].x,0)==7);
        CHECK(SubFloat(cache.m_PlaneNormal[0].z,0)==0 && cache.m_bPlaneActive[0]);
        cache.SetBaseTrace(0,Vector(1,1,1),Vector(2,2,2),8,false);
        CHECK(!cache.m_bPlaneActive[0] && SubFloat(cache.m_TraceStartPnt[0].x,0)==20);
    }
    g_pParticleSystemMgr=saved;
    return 0;
}

int TestModelCullOperator()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;RegisterParticleModelCullOperator(owner);
    int cases=0;
    for(int cp:{-2,0,2,90})for(bool bounds:{false,true})for(bool outside:{false,true})
    for(int count:{0,1,5,12})for(float strength:{0.0f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("model_cull_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Cull relative to model");
        entry->SetValue("control_point_number",cp);entry->SetValue("use only bounding box",bounds);
        entry->SetValue("cull outside instead of inside",outside);
        if(bounds)entry->SetValue("hitbox set","custom");
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->MarkReadsControlPoint(2);definition->*Access(SimUpdated{})|=1;
        auto *op=definition->m_Operators[0];CHECK(op->GetReadAttributes()==1 && op->GetWrittenAttributes()==0 && op->GetFilter()==6);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            const int nativeCP=clamp(cp,0,63);auto &point=c.ControlPoint(nativeCP);
            for(int i=0;i<16;++i)
            { float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i%3-1);p[4]=float(i);p[8]=-float(i); }
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            query.hitboxCalls.clear();query.pointCalls.clear();query.hitboxCount=2;
            c.m_flCurTime=1;point.m_pObject=nullptr;op->Operate(&c,strength,nullptr);
            CHECK(query.hitboxCalls.empty() && query.pointCalls.empty());
            point.m_pObject=&c;op->Operate(&c,strength,nullptr);
            CHECK(query.hitboxCalls.size()==1 && query.pointCalls.empty());
            c.m_flCurTime=2;op->Operate(&c,strength,nullptr);
            CHECK(query.hitboxCalls.size()==2 && query.pointCalls.size()==size_t(count));
            CHECK(query.hitboxCalls.back().controlPoint==nativeCP && query.hitboxCalls.back().set==(bounds?"custom":"effects"));
            int killed=0;
            for(int i=0;i<count;++i)
            {
                const auto &call=query.pointCalls[i];CHECK(call.particles==&c && call.cp==nativeCP && call.bounds==bounds);
                CHECK(call.position==Vector(float(i%3-1),float(i),-float(i)));
                if((i%3!=0)!=outside){CHECK(kills[killed].nIndex==unsigned(i) && kills[killed].nFlags==0);++killed;}
            }
            CHECK(c.*Access(KillCount{})==killed);
            c.*Access(KillCount{})=0;query.pointCalls.clear();query.hitboxCount=1;c.m_flCurTime=3;
            op->Operate(&c,strength,nullptr);CHECK(query.pointCalls.empty() && c.*Access(KillCount{})==0);
            query.hitboxCount=0;c.m_flCurTime=4;op->Operate(&c,strength,nullptr);CHECK(query.pointCalls.empty());
            for(int i=0;i<16;++i)
            { const float *p=c.GetFloatAttributePtr(0,i);CHECK(p[0]==float(i%3-1) && p[4]==float(i) && p[8]==-float(i)); }
            c.*Access(KillItems{})=nullptr;point.m_pObject=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==128);g_pParticleSystemMgr=saved;return 0;
}

int TestModelCullInitializer()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;RegisterParticleModelCullInitializer(owner);
    int cases=0;
    for(int cp:{-2,0,2,90})for(bool bounds:{false,true})for(bool outside:{false,true})
    for(int count:{0,1,5,12})for(int first:{0,3})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("model_cull_fixture");root->SetValue("max_particles",16);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Cull relative to model");
        entry->SetValue("control_point_number",cp);entry->SetValue("use only bounding box",bounds);
        entry->SetValue("cull outside instead of inside",outside);
        if(bounds)entry->SetValue("hitbox set","custom");
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->MarkReadsControlPoint(2);definition->*Access(SimUpdated{})|=3;
        auto *op=definition->m_Initializers[0];CHECK(op->GetReadAttributes()==1 && op->GetWrittenAttributes()==1 && op->InitMultipleOverride());
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(first+count);
            const int nativeCP=clamp(cp,0,63);auto &point=c.ControlPoint(nativeCP);
            for(int i=0;i<16;++i)
            { float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i%3-1);p[4]=float(i);p[8]=-float(i);*c.GetFloatAttributePtrForWrite(1,i)=10; }
            KillListItem_t kills[16]{};c.*Access(KillItems{})=kills;
            query.hitboxCalls.clear();query.pointCalls.clear();query.hitboxCount=2;
            CHECK(op->GetReadControlPointMask()==(uint64(1)<<nativeCP));
            c.m_flCurTime=1;point.m_pObject=nullptr;
            op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            CHECK(query.hitboxCalls.size()==1 && query.pointCalls.empty());
            c.m_flCurTime=2;op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            CHECK(query.hitboxCalls.size()==2 && query.pointCalls.size()==size_t(count));
            CHECK(query.hitboxCalls.back().controlPoint==nativeCP && query.hitboxCalls.back().set==(bounds?"custom":"effects"));
            for(int i=0;i<16;++i)
            {
                const bool selected=i>=first && i<first+count;
                const bool rejected=selected && ((i%3!=0)!=outside);
                CHECK(*c.GetFloatAttributePtr(1,i)==(rejected?-1.0f:10.0f));
                if(selected)
                {
                    const auto &call=query.pointCalls[i-first];
                    CHECK(call.particles==&c && call.cp==nativeCP && call.bounds==bounds);
                    CHECK(call.position==Vector(float(i%3-1),float(i),-float(i)));
                }
                *c.GetFloatAttributePtrForWrite(1,i)=10;
            }
            CHECK(c.*Access(KillCount{})==0);
            query.pointCalls.clear();query.hitboxCount=1;c.m_flCurTime=3;
            op->InitNewParticlesScalar(&c,first,count,~0,nullptr);
            CHECK(query.pointCalls.empty() && c.*Access(KillCount{})==0);
            query.hitboxCount=0;c.m_flCurTime=4;op->InitNewParticlesScalar(&c,first,count,~0,nullptr);CHECK(query.pointCalls.empty());
            for(int i=0;i<16;++i)
            { const float *p=c.GetFloatAttributePtr(0,i);CHECK(*c.GetFloatAttributePtr(1,i)==10);CHECK(p[0]==float(i%3-1) && p[4]==float(i) && p[8]==-float(i)); }
            c.*Access(KillItems{})=nullptr;point.m_pObject=nullptr;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==128);g_pParticleSystemMgr=saved;return 0;
}

int TestModelCullInitializationPipeline()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleModelCullInitializer(owner);RegisterParticleRandomInitializers(owner);
    int cases=0;
    for(bool outside:{false,true})for(bool cullFirst:{false,true})for(bool preinitialized:{false,true})
    for(int first:{0,1,3})for(int count:{0,1,5,12,19})for(int seed:{0,37})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("model_cull_pipeline_fixture");root->SetValue("max_particles",32);
        auto *cull=CreateDmxElement("DmeParticleOperator");cull->SetValue("functionName","Cull relative to model");
        cull->SetValue("cull outside instead of inside",outside);
        auto *life=CreateDmxElement("DmeParticleOperator");life->SetValue("functionName","Lifetime Random");
        life->SetValue("lifetime_min",7.0f);life->SetValue("lifetime_max",7.0f);
        auto &list=root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>();
        list.AddToTail(cullFirst?cull:life);list.AddToTail(cullFirst?life:cull);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        {
            Collection c;(c.*Access(Init{}))(definition,0,seed);c.SetNActiveParticles(first+count);
            const auto &table=c.*Access(CurrentTable{});
            CHECK(table.m_nFloatStrides[0]==12 && table.m_nFloatStrides[1]==4);
            for(int i=0;i<32;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i%3-1);p[4]=float(i);p[8]=-float(i);
                *c.GetFloatAttributePtrForWrite(1,i)=10;
            }
            query.hitboxCalls.clear();query.pointCalls.clear();query.hitboxCount=2;
            c.m_flCurTime=1;c.UpdateHitBoxInfo(0,"effects");c.m_flCurTime=2;
            c.InitializeNewParticles(first,count,preinitialized?3:1,false);
            // Both pipeline dispatch paths skip empty ranges.
            CHECK(query.hitboxCalls.size()==size_t(count ? 2:1));
            CHECK(query.pointCalls.size()==size_t(count));
            for(int i=0;i<32;++i)
            {
                const bool selected=i>=first && i<first+count;
                const bool rejected=selected && ((i%3!=0)!=outside);
                CHECK(*c.GetFloatAttributePtr(1,i)==(rejected?-1.0f:(selected&&!preinitialized?7.0f:10.0f)));
                const float *p=c.GetFloatAttributePtr(0,i);
                CHECK(p[0]==float(i%3-1) && p[4]==float(i) && p[8]==-float(i));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==240);g_pParticleSystemMgr=saved;return 0;
}

int TestInitialScalarRemap()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;
    g_pParticleSystemMgr=&owner;RegisterParticleRemapScalarInitializer(owner);int cases=0;
    const int inputs[]={8,3,11,14},outputs[]={3,7,14,3};
    const float nan=std::numeric_limits<float>::quiet_NaN();
    const float low[]={0,2,1,nan},high[]={2,0,1,2};
    const float starts[]={-1,0,1,2},ends[]={-1,2,1,-1};
    for(int pair=0;pair<4;++pair)for(int range=0;range<4;++range)for(bool scale:{false,true})
    for(bool active:{false,true})for(int time=0;time<4;++time)for(int first:{0,1,3})for(int count:{0,1,19})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("initial_scalar_remap_fixture");root->SetValue("max_particles",32);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Initial Scalar");
        entry->SetValue("input field",inputs[pair]);entry->SetValue("output field",outputs[pair]);
        entry->SetValue("input minimum",low[range]);entry->SetValue("input maximum",high[range]);
        entry->SetValue("output minimum",-2.5f);entry->SetValue("output maximum",4.5f);
        entry->SetValue("emitter lifetime start time (seconds)",starts[time]);entry->SetValue("emitter lifetime end time (seconds)",ends[time]);
        entry->SetValue("output is scalar of initial random range",scale);entry->SetValue("only active within specified input range",active);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=(1u<<inputs[pair])|(1u<<outputs[pair])|256;
        auto *op=definition->m_Initializers[0];CHECK(op->GetReadAttributes()==(1u<<inputs[pair]) && op->GetWrittenAttributes()==(1u<<outputs[pair]));
        CHECK(op->GetFilter()==8 && op->InitMultipleOverride());
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(first+count);
            float expected[32],input[32],created[32];
            for(int i=0;i<32;++i)
            {
                created[i]=(i%7==6)?nan:float(i%7-2);*c.GetFloatAttributePtrForWrite(8,i)=created[i];
                input[i]=inputs[pair]==8?created[i]:float(i%7-2);
                if(inputs[pair]==11 || inputs[pair]==14)
                { int value=i%7-2;memcpy(c.GetFloatAttributePtrForWrite(inputs[pair],i),&value,4); }
                else *c.GetFloatAttributePtrForWrite(inputs[pair],i)=input[i];
                *c.GetFloatAttributePtrForWrite(outputs[pair],i)=expected[i]=2;
                if(i<first || i>=first+count)continue;
                if(starts[time]!=-1 && ends[time]!=-1 && (created[i]<starts[time] || created[i]>=ends[time]))continue;
                if(active && (input[i]<low[range] || input[i]>high[range]))continue;
                const float a=pair==1?0:-2.5f,b=pair==1?1:4.5f;
                float mapped;
                if(low[range]==high[range])mapped=(input[i]-high[range])>=0?b:a;
                else
                { float fraction=(input[i]-low[range])/(high[range]-low[range]);if(fraction<0)fraction=0;if(fraction>1)fraction=1;mapped=a+(b-a)*fraction; }
                if(scale)mapped=2*mapped;
                if(outputs[pair]==14)mapped=float(_mm_cvtt_ss2si(_mm_set_ss(mapped)));
                expected[i]=mapped;
            }
            op->InitNewParticles(&c,first,count,0,nullptr);
            for(int i=0;i<32;++i)
            {
                const float got=*c.GetFloatAttributePtr(outputs[pair],i);
                CHECK((std::isnan(got)&&std::isnan(expected[i])) || got==expected[i]);
                if(inputs[pair]==11 || inputs[pair]==14)
                { int value;memcpy(&value,c.GetFloatAttributePtr(inputs[pair],i),4);CHECK(value==i%7-2); }
                else CHECK((std::isnan(input[i])&&std::isnan(*c.GetFloatAttributePtr(inputs[pair],i))) || input[i]==*c.GetFloatAttributePtr(inputs[pair],i));
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==2304);g_pParticleSystemMgr=saved;return 0;
}

int TestInitialScalarRemapAliasing()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;
    g_pParticleSystemMgr=&owner;RegisterParticleRemapScalarInitializer(owner);int cases=0;
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    const float limits[]={1.75f,2147483520.0f,2147483648.0f,2147483904.0f,inf,nan,0};
    for(int attr:{3,14})for(bool constant:{false,true})for(float limit:limits)
    for(bool scale:{false,true})for(int window=0;window<3;++window)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("initial_remap_alias_fixture");root->SetValue("max_particles",32);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Initial Scalar");
        entry->SetValue("input field",attr);entry->SetValue("output field",attr);
        entry->SetValue("input minimum",0.0f);entry->SetValue("input maximum",0.0f);
        entry->SetValue("output minimum",-limit);entry->SetValue("output maximum",limit);
        const float start=window==1?nan:0,end=window==2?nan:2;
        entry->SetValue("emitter lifetime start time (seconds)",start);
        entry->SetValue("emitter lifetime end time (seconds)",end);
        entry->SetValue("output is scalar of initial random range",scale);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        auto *op=definition->m_Initializers[0];
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(22);
            alignas(16) float values[32],expected[32],created[4]={-1,0,1,nan};
            for(int i=0;i<32;++i)
            {
                if(attr==14){int v=i%4-2;memcpy(&values[i],&v,4);}
                else values[i]=float(i%4-2);
            }
            memcpy(expected,values,sizeof(values));
            auto &table=c.*Access(CurrentTable{});const auto original=table;
            table.m_pAttributes[attr]=values;table.m_nFloatStrides[attr]=constant?0:4;
            table.m_pAttributes[8]=created;table.m_nFloatStrides[8]=0;
            for(int i=3;i<22;++i)
            {
                const float time=created[i&3];
                // COMISS: unordered sets CF; JA is false and JB is true.
                if(start>time || time>=end)continue;
                const int slot=constant?(i&3):i;float input=expected[slot];
                if(attr==14){int raw;memcpy(&raw,&input,4);input=float(raw);}
                float mapped=input>=0?limit:-limit;
                if(scale)mapped=expected[slot]*mapped;
                if(attr==14)mapped=float(_mm_cvtt_ss2si(_mm_set_ss(mapped)));
                expected[slot]=mapped;
            }
            op->InitNewParticles(&c,3,19,0,nullptr);
            for(int i=0;i<32;++i)
                CHECK((std::isnan(values[i])&&std::isnan(expected[i])) || memcmp(&values[i],&expected[i],4)==0);
            CHECK(created[0]==-1 && created[1]==0 && created[2]==1 && std::isnan(created[3]));
            table=original;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==168);g_pParticleSystemMgr=saved;return 0;
}

int TestInitialScalarRemapPipeline()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;
    g_pParticleSystemMgr=&owner;RegisterParticleRemapScalarInitializer(owner);RegisterParticleRandomInitializers(owner);
    int cases=0;
    for(int ordering=0;ordering<4;++ordering)for(bool initialized:{false,true})
    for(int seed:{0,37})for(int first:{0,1,3})for(int count:{0,1,19})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("initial_remap_pipeline_fixture");root->SetValue("max_particles",32);
        auto *radius=CreateDmxElement("DmeParticleOperator");radius->SetValue("functionName","Radius Random");
        radius->SetValue("radius_min",2.0f);radius->SetValue("radius_max",2.0f);
        auto *alpha=CreateDmxElement("DmeParticleOperator");alpha->SetValue("functionName","Alpha Random");
        alpha->SetValue("alpha_min",128);alpha->SetValue("alpha_max",128);
        auto *forward=CreateDmxElement("DmeParticleOperator");forward->SetValue("functionName","Remap Initial Scalar");
        forward->SetValue("input field",3);forward->SetValue("input maximum",4.0f);
        forward->SetValue("output field",7);forward->SetValue("output is scalar of initial random range",true);
        auto *back=CreateDmxElement("DmeParticleOperator");back->SetValue("functionName","Remap Initial Scalar");
        back->SetValue("input field",7);back->SetValue("output field",3);
        back->SetValue("output minimum",10.0f);back->SetValue("output maximum",20.0f);
        auto &list=root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>();
        // Ordinary initializers can appear before or after overrides. Override order matters.
        CDmxElement *orders[4][4]={{radius,alpha,forward,back},{forward,back,alpha,radius},
            {radius,back,alpha,forward},{back,forward,radius,alpha}};
        for(auto *entry:orders[ordering])list.AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        {
            Collection c;(c.*Access(Init{}))(definition,0,seed);c.SetNActiveParticles(first+count);
            CHECK((c.*Access(CurrentTable{})).m_nFloatStrides[3]==4);
            CHECK((c.*Access(CurrentTable{})).m_nFloatStrides[7]==4);
            for(int i=0;i<32;++i)
            {*c.GetFloatAttributePtrForWrite(3,i)=1;*c.GetFloatAttributePtrForWrite(7,i)=.25f;}
            c.InitializeNewParticles(first,count,initialized?136:0,false);
            float r=initialized?1.0f:2.0f,a=initialized?.25f:128.0f*(1.0f/255.0f);
            if(ordering<2){a*=r/4;r=10+10*a;}
            else {r=10+10*a;a*=1;}
            for(int i=0;i<32;++i)
            {
                const bool selected=i>=first && i<first+count;
                CHECK(fabs(*c.GetFloatAttributePtr(3,i)-(selected?r:1))<1e-6f);
                CHECK(fabs(*c.GetFloatAttributePtr(7,i)-(selected?a:.25f))<1e-6f);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==144);g_pParticleSystemMgr=saved;return 0;
}

int TestInitialScalarToVector()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;
    g_pParticleSystemMgr=&owner;RegisterParticleRemapScalarToVectorInitializer(owner);int cases=0;
    const float lows[]={0,2,1},highs[]={2,0,1};
    for(int output:{0,2,6,17})for(bool local:{false,true})for(bool scale:{false,true})
    for(bool pipeline:{false,true})for(int motion=0;motion<3;++motion)
    for(int cp:{0,2})for(int count:{0,1,19})for(int range=0;range<3;++range)for(bool timed:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
        root->SetName("initial_vector_remap_fixture");root->SetValue("max_particles",32);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Remap Scalar to Vector");
        entry->SetValue("input field",3);entry->SetValue("input minimum",lows[range]);entry->SetValue("input maximum",highs[range]);
        entry->SetValue("output field",output);entry->SetValue("output minimum",Vector(-1,2,-3));entry->SetValue("output maximum",Vector(4,-2,6));
        entry->SetValue("output is scalar of initial random range",scale);entry->SetValue("use local system",local);entry->SetValue("control_point_number",cp);
        if(timed){entry->SetValue("emitter lifetime start time (seconds)",0.0f);entry->SetValue("emitter lifetime end time (seconds)",1.0f);}
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=1|8|256;
        auto *op=definition->m_Initializers[0];CHECK(op->GetReadAttributes()==8 && op->GetWrittenAttributes()==((1u<<output)|4));
        CHECK(op->GetReadControlPointMask()==(uint64(1)<<cp) && op->GetFilter()==8 && op->InitMultipleOverride());
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(3+count);c.m_flCurTime=2;c.m_flDt=motion==2?0:.5f;
            auto &point=c.ControlPoint(cp);point.m_Position=Vector(100,200,300);point.m_PrevPosition=motion?Vector(80,160,240):point.m_Position;
            point.m_ForwardVector=Vector(0,0,1);point.m_RightVector=Vector(0,1,0);point.m_UpVector=Vector(1,0,0);
            const float times[]={0,1,1.5f,1.75f,2,2.25f,3,-1};
            for(int i=0;i<32;++i)
            {
                *c.GetFloatAttributePtrForWrite(3,i)=float(i%5-1);*c.GetFloatAttributePtrForWrite(8,i)=times[i%8];
                for(int attr:{0,2,output})for(int axis=0;axis<3;++axis)
                    c.GetFloatAttributePtrForWrite(attr,i)[axis*4]=float(attr+axis+2);
            }
            if(pipeline)c.InitializeNewParticles(3,count,~0u,false);
            else op->InitNewParticles(&c,3,count,0,nullptr);
            for(int i=0;i<32;++i)
            {
                const float input=float(i%5-1);Vector mapped;
                for(int axis=0;axis<3;++axis)
                {
                    const float a=Vector(-1,2,-3)[axis],b=Vector(4,-2,6)[axis];
                    if(range==2)mapped[axis]=input>=1?b:a;
                    else {float f=(input-lows[range])/(highs[range]-lows[range]);f=f<0?0:(f>1?1:f);mapped[axis]=a+(b-a)*f;}
                }
                Vector origin(100,200,300);
                if(motion==1)
                { const float f=(MAX(times[i%8],1.5f)-1.5f)*2;origin=Vector(80,160,240)+Vector(20,40,60)*f; }
                if(output==0)mapped=origin+(local?Vector(mapped.z,-mapped.y,mapped.x):mapped);
                const bool selected=i>=3 && i<3+count && (!timed || (times[i%8]>=0 && times[i%8]<1));
                for(int attr:{0,2,output})for(int axis=0;axis<3;++axis)
                {
                    float expected=float(attr+axis+2);
                    if(selected && attr==output)expected=scale?expected*mapped[axis]:mapped[axis];
                    else if(selected && output==0 && attr==2)
                        expected=scale?float((local?0:2)+axis+2)*mapped[axis]:mapped[axis];
                    CHECK(fabs(c.GetFloatAttributePtr(attr,i)[axis*4]-expected)<1e-5f);
                }
                CHECK(*c.GetFloatAttributePtr(3,i)==input);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==3456);g_pParticleSystemMgr=saved;return 0;
}

struct DefinitionMaterial { using Type=CMaterialReference CParticleSystemDefinition::*; friend Type Access(DefinitionMaterial); };
template struct MemberAccess<DefinitionMaterial,&CParticleSystemDefinition::m_Material>;

int TestDefinitionMaterialGetter()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("material_getter_fixture");
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    TestIMaterial material;MaterialService service;auto *savedMaterials=materials;materials=&service;
    for(bool loaded:{false,true})for(bool precached:{false,true})
    {
        if(loaded)(definition->*Access(DefinitionMaterial{})).Init(&material);
        definition->m_bIsPrecached=precached;
        for(int i=0;i<3;++i)CHECK(definition->GetMaterial()==(loaded&&precached?&material:nullptr));
        CHECK(material.refs==(loaded?1:0));
        definition->m_bIsPrecached=false;(definition->*Access(DefinitionMaterial{})).Shutdown();CHECK(material.refs==0);
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    CHECK(material.refs==0);materials=savedMaterials;g_pParticleSystemMgr=saved;return 0;
}

class ProjectedPreviewContext final : public TestRenderContext
{
public:
    WireframeTestMesh mesh;IMaterial *bound=nullptr;int binds=0,states=0;
    Vector origin;float color[4],size,rotation;
    void Bind(IMaterial *material,void *proxy) override { if(proxy)std::abort();bound=material;++binds; }
    void SetFlashlightState(const FlashlightState_t &state,const VMatrix &) override
    {
        ++states;origin=state.m_vecLightOrigin;memcpy(color,state.m_Color,sizeof(color));
        size=state.m_flProjectionSize;rotation=state.m_flProjectionRotation;
    }
    IMesh *GetDynamicMesh(bool buffered,IMesh *v,IMesh *i,IMaterial *m) override
    { if(!buffered || v || i || m)std::abort();return &mesh; }
};
int TestProjectedRenderer()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;RegisterParticleProjectedRenderer(owner);
    { Collection empty;CHECK(empty.GetRenderer(0)==nullptr && empty.GetRendererContext(0)==nullptr); }
    MaterialService service;auto *savedMaterials=materials;materials=&service;int cases=0;
    for(int count:{0,1,5})for(bool cached:{false,true})for(bool editor:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("projected_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Render projected");
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=0x108d9;auto *op=definition->m_Renderers[0];
        CHECK(op->GetReadAttributes()==0x108d9 && op->GetWrittenAttributes()==0 && op->GetRequiredContextBytes()==4);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            (definition->*Access(DefinitionMaterial{})).Init(&service.material[0]);definition->m_bIsPrecached=cached;
            for(int i=0;i<8;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(10+i);p[4]=float(20+i);p[8]=float(30+i);
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.1f*float(i+1);p[4]=.7f;p[8]=.9f;
                *c.GetFloatAttributePtrForWrite(3,i)=5;*c.GetFloatAttributePtrForWrite(4,i)=.75f;
                *c.GetFloatAttributePtrForWrite(7,i)=.5f;*c.GetFloatAttributePtrForWrite(16,i)=.25f;
                int id=100+i;memcpy(c.GetFloatAttributePtrForWrite(11,i),&id,4);
            }
            CHECK(c.GetRenderer(0)==op);
            void *contextData=c.GetRendererContext(0);CHECK(contextData!=nullptr);
            CHECK(c.GetRendererContext(0)==contextData);
            void *&handle=*static_cast<void **>(contextData);CHECK(handle==nullptr);
            handle=&c;op->InitializeContextData(&c,contextData);CHECK(handle==nullptr);query.projections.clear();
            op->PostSimulate(&c,&handle);op->PostSimulate(&c,&handle);
            CHECK(query.projections.size()==size_t(count?2:0));CHECK(handle==(count?&query:nullptr));
            if(count)
            {
                const auto &call=query.projections[0];CHECK(call.id==100 && call.material==(cached?&service.material[0]:nullptr));
                CHECK(call.position==Vector(10,20,30) && call.radius==5 && call.rotation==.75f);
                CHECK(call.r==.1f && call.g==.2f && call.b==.1f*3 && call.alpha==.125f && call.prior==nullptr);
                CHECK(query.projections[1].prior==&query);
            }
            ProjectedPreviewContext context;context.mesh.expectedVertices=4;context.mesh.expectedIndices=6;
            query.editor=editor;Vector4D modulation(.2f,.4f,.6f,.8f);op->Render(&context,&c,modulation,&handle,0);
            CHECK(context.binds==(editor?1:0) && context.states==(editor&&count?1:0));
            CHECK(context.mesh.modulatedDraws==(editor&&count?1:0));
            if(editor&&count)
            {
                CHECK(context.origin==Vector(10,11,12));CHECK(context.color[0]==.1f*.125f && context.color[1]==.2f*.125f && context.color[2]==(.1f*3)*.125f && context.color[3]==0);
                CHECK(context.size==5 && context.rotation==.75f && context.mesh.unlocks==1);
                const Vector corners[]={Vector(-1000,-1000,0),Vector(1000,-1000,0),Vector(1000,1000,0),Vector(-1000,1000,0)};
                for(int v=0;v<4;++v)for(int a=0;a<3;++a)CHECK(context.mesh.vertices[v].position[a]==corners[v][a]);
                for(int i=0;i<6;++i)CHECK(context.mesh.indices[i]<4);
                for(int a=0;a<4;++a)CHECK(context.mesh.modulation[a]==modulation[a]);
            }
            c.SetNActiveParticles(0);op->PostSimulate(&c,&handle);CHECK(handle==nullptr);
            definition->m_bIsPrecached=false;(definition->*Access(DefinitionMaterial{})).Shutdown();
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==12 && service.material[0].refs==0);materials=savedMaterials;g_pParticleSystemMgr=saved;return 0;
}

int TestParticleRenderData()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    int cases=0;
    for(bool sorted:{false,true})for(bool culled:{false,true})for(bool visible:{false,true})
    for(bool constant:{false,true})for(int count:{0,1,5,12})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("render_data_fixture");root->SetValue("max_particles",16);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            alignas(16) float positions[48],alpha[16],alpha2[16],radius[16];
            for(int i=0;i<16;++i)
            {
                const int base=(i/4)*12+(i&3);positions[base]=float(i%4-2);positions[base+4]=float(i);positions[base+8]=0;
                alpha[i]=float(i%4)-.5f;alpha2[i]=.5f;radius[i]=float(i+2);
            }
            auto &table=c.*Access(CurrentTable{});const auto original=table;
            table.m_pAttributes[0]=positions;table.m_nFloatStrides[0]=constant?0:12;
            table.m_pAttributes[7]=alpha;table.m_nFloatStrides[7]=constant?0:4;
            table.m_pAttributes[16]=alpha2;table.m_nFloatStrides[16]=constant?0:4;
            table.m_pAttributes[3]=radius;table.m_nFloatStrides[3]=constant?0:4;
            alignas(16) ParticleRenderData_t output[16];memset(output,0xcd,sizeof(output));
            CParticleVisibilityData visibility={.75f,2.0f,visible};Vector camera(0,0,0),forward(1,0,0);
            GenerateParticleRenderData(&c,output,camera,culled?&forward:nullptr,visibility,sorted);
            const int padded=MAX(4,(count+3)&~3);uint32_t carry[4]={};
            for(int i=0;i<padded;++i)
            {
                const int j=constant?(i&3):i;const float a=alpha[j]*alpha2[j];
                __m128 av=_mm_set_ss(a);
                if(visible)av=_mm_max_ss(_mm_setzero_ps(),_mm_min_ss(_mm_set_ss(1),_mm_mul_ss(av,_mm_set_ss(.75f))));
                av=_mm_add_ss(_mm_mul_ss(av,_mm_set_ss(255)),_mm_set_ss(8388608));
                uint32_t ab=_mm_cvtsi128_si32(_mm_castps_si128(av));
                const float x=float(j%4-2),y=float(j);if(culled && x<0)ab=0;
                uint32_t key=carry[i&3];const float distance=y*y+x*x;if(sorted)memcpy(&key,&distance,4);
                uint32_t words[4];memcpy(words,&output[i],16);
                CHECK(words[0]==key && output[i].m_nIndex==i && words[3]==ab);
                CHECK(output[i].m_flRadius==radius[j]*(visible?2:1));
                if((i&3)==3 && !sorted)memcpy(carry,&output[i-3],16);
            }
            const unsigned char *bytes=reinterpret_cast<unsigned char*>(output);
            for(size_t i=padded*sizeof(ParticleRenderData_t);i<sizeof(output);++i)CHECK(bytes[i]==0xcd);
            table=original;
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==64);g_pParticleSystemMgr=saved;return 0;
}

class RenderListContext final : public TestRenderContext
{
public:
    Vector camera;int positions=0,vectors=0;
    void GetWorldSpaceCameraPosition(Vector *out) override { ++positions;*out=camera; }
    void GetWorldSpaceCameraVectors(Vector *forward,Vector *right,Vector *up) override
    { ++vectors;forward->Init(1,0,0);right->Init(0,1,0);up->Init(0,0,1); }
};
int TestParticleRenderList()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    int cases=0;
    for(int count:{0,1,5,32})for(bool requested:{false,true})for(bool allowed:{false,true})for(int location=0;location<4;++location)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("render_list_fixture");root->SetValue("max_particles",32);
        root->SetValue("Sort particles",allowed);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=1|8|128|65536;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);
            c.SetTestBounds(Vector(-1,-1,-1),Vector(1,1,1));
            for(int i=0;i<32;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);const float distance=float((i*13)%32+2);p[0]=i%2?distance:-distance;p[4]=0;p[8]=0;
                *c.GetFloatAttributePtrForWrite(3,i)=float(i+1);
                *c.GetFloatAttributePtrForWrite(7,i)=1;*c.GetFloatAttributePtrForWrite(16,i)=1;
            }
            RenderListContext context;context.camera=location==0?Vector(0,0,0):(location==1?Vector(1,0,0):(location==2?Vector(0,2,0):Vector(0,0,std::numeric_limits<float>::quiet_NaN())));
            CParticleVisibilityData visibility={1,1,false};int returned=-1;
            const ParticleRenderData_t *end=c.GetRenderList(&context,requested,&returned,&visibility);
            CHECK(returned==count && context.positions==1 && context.vectors==(location<2?1:0));
            const ParticleRenderData_t *begin=end-returned;bool seen[32]={};int32_t last=INT_MIN;
            for(int j=0;j<count;++j)
            {
                const auto &entry=begin[j];const int i=entry.m_nIndex;CHECK(i>=0 && i<count && !seen[i]);seen[i]=true;
                CHECK(entry.m_flRadius==float(i+1));CHECK(entry.m_nAlpha==((location<2 && i%2==0)?0:255));
                if(requested&&allowed)
                {
                    int32_t key;memcpy(&key,&entry.m_flSortKey,4);CHECK(key>=last);last=key;
                    if(location!=3){const float distance=float((i*13)%32+2);const float x=(i%2?distance:-distance)-context.camera.x;CHECK(entry.m_flSortKey==x*x+context.camera.y*context.camera.y);}
                }
                else CHECK(i==j);
            }
            // Shared native scratch buffer: a second call returns the same end pointer.
            CHECK(c.GetRenderList(&context,requested,&returned,&visibility)==end);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==64);g_pParticleSystemMgr=saved;return 0;
}

class VisibilityContext final : public TestRenderContext
{
public:
    std::vector<int> events;
    void MatrixMode(MaterialMatrixMode_t mode) override { events.push_back(10+int(mode)); }
    void PopMatrix() override { events.push_back(20); }
    void PushMatrix() override { events.push_back(21); }
    void LoadIdentity() override { events.push_back(22); }
    void Ortho(double l,double t,double r,double b,double n,double f) override
    { if(l!=-100||t!=-100||r!=100||b!=100||n!=-100||f!=100)std::abort();events.push_back(23); }
    void GetWorldSpaceCameraPosition(Vector *out) override { out->Init();events.push_back(30); }
    void GetMatrix(MaterialMatrixMode_t mode,VMatrix *out) override
    { if(mode!=MATERIAL_PROJECTION)std::abort();out->Identity();(*out)[0][0]=2;events.push_back(31); }
};
int TestParticleVisibility()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int cp:{-1,0,90})for(bool screen:{false,true})for(bool fov:{false,true})
    for(int mask=0;mask<8;++mask)for(bool reverse:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("visibility_fixture");
        root->SetValue("screen space effect",screen);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.m_flCurTime=2;c.m_flDt=.5f;
            auto &point=c.ControlPoint(cp<0?0:cp);point.m_Position.Init(3,4,0);point.m_PrevPosition.Init(1,2,0);point.m_ForwardVector.Init(1,0,0);
            CParticleVisibilityInputs inputs={};inputs.m_nCPin=cp;
            if(mask&1){inputs.m_flInputMin=reverse?1:0;inputs.m_flInputMax=reverse?0:1;}
            if(mask&2){inputs.m_flDotInputMin=reverse?1:-1;inputs.m_flDotInputMax=reverse?-1:1;}
            if(mask&4){inputs.m_flDistanceInputMin=reverse?10:0;inputs.m_flDistanceInputMax=reverse?0:10;}
            inputs.m_flProxyRadius=.25f;inputs.m_flAlphaScaleMin=.2f;inputs.m_flAlphaScaleMax=.8f;
            inputs.m_flRadiusScaleMin=2;inputs.m_flRadiusScaleMax=6;inputs.m_flRadiusScaleFOVBase=fov?90:0;
            query.pixelVisibility=.6f;query.pixelCalls=0;query.viewOriginCalls=0;
            VisibilityContext context;int handle=17;CParticleVisibilityData result={-999,-999,true};
            SetupParticleVisibility(&c,&result,inputs,&handle,&context);
            float expected=1;
            if(cp>=0)
            {
                if(mask&1)expected*=reverse?.45f:.15f;
                if(mask&2)expected*=reverse?.2f:.8f;
                if(mask&4)expected*=.5f;
            }
            CHECK(std::fabs(result.m_flAlphaVisibility-(.2f+.6f*expected))<1e-6f);
            CHECK(std::fabs(result.m_flRadiusVisibility-(2+4*expected)*(fov?.5f:1))<2e-6f);
            CHECK(result.m_bUseVisibility);
            CHECK(query.pixelCalls==((cp>=0&&(mask&1))?1:0));
            CHECK(query.viewOriginCalls==((cp>=0&&(mask&2))?1:0));
            CHECK(handle==(query.pixelCalls?73:17));
            if(query.pixelCalls)CHECK(query.pixelOrigin==Vector(3,4,0)&&query.pixelScale==.25f);
            std::vector<int> events;
            if(cp>=0&&(mask&4))events=screen?std::vector<int>{10,20,11,20,30,10,21,22,11,21,22,23}:std::vector<int>{30};
            if(fov)events.push_back(31);CHECK(context.events==events);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==192);g_pParticleSystemMgr=saved;return 0;
}

class ScreenVelocityRenderContext final : public TestRenderContext
{
public:
    int mode=0,views=0,projections=0,cameras=0;
    void GetMatrix(MaterialMatrixMode_t kind,matrix3x4_t *out) override
    {
        if(kind!=MATERIAL_VIEW)std::abort();++views;
        for(int row=0;row<3;++row)for(int col=0;col<4;++col)(*out)[row][col]=row==col?1.0f:0.0f;
        (*out)[0][3]=10;(*out)[1][3]=20;
        if(mode==1){(*out)[0][0]=0;(*out)[0][1]=-1;(*out)[1][0]=1;(*out)[1][1]=0;}
        if(mode==2)(*out)[0][3]=std::numeric_limits<float>::infinity();
        if(mode==3)(*out)[1][3]=std::numeric_limits<float>::quiet_NaN();
    }
    void GetMatrix(MaterialMatrixMode_t kind,VMatrix *out) override
    { if(kind!=MATERIAL_PROJECTION)std::abort();++projections;out->Identity(); }
    void GetWorldSpaceCameraPosition(Vector *out) override { ++cameras;out->Init(100,100,100); }
};
int TestScreenVelocityRenderer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    RegisterParticleScreenVelocityRenderer(owner);int cases=0;
    for(int count:{0,1,5})for(float angle:{-90.0f,0.0f,37.0f})for(int mode=0;mode<4;++mode)
    for(int visibility=0;visibility<3;++visibility)for(float rate:{0.0f,777.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("screen_velocity_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_screen_velocity_rotate");
        entry->SetValue("forward_angle",angle);entry->SetValue("rotate_rate(dps)",rate);
        entry->SetValue("Visibility Proxy Input Control Point Number",visibility==1?0:-1);
        entry->SetValue("Visibility Radius FOV Scale base",visibility==2?90.0f:0.0f);
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=0x15|8|128|65536;
        auto *op=definition->m_Renderers[0];CHECK(op->GetReadAttributes()==0x15 && op->GetWrittenAttributes()==0x10 && op->GetRequiredContextBytes()==16);
        CHECK(op->GetReadControlPointMask()==(visibility==1?1:0));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.SetTestBounds(Vector(-1,-1,-1),Vector(1,1,1));
            alignas(4) unsigned char sentinel[16];memset(sentinel,0xa5,16);op->InitializeContextData(&c,sentinel);
            for(int i=0;i<16;++i)CHECK(sentinel[i]==(i==8?(visibility?1:0):0xa5));
            const float dx[8]={1,0,-1,0,0,1,1,1},dy[8]={0,1,0,-1,0,1,1,1};
            for(int i=0;i<8;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=dx[i];p[4]=dy[i];p[8]=0;
                p=c.GetFloatAttributePtrForWrite(2,i);p[0]=p[4]=p[8]=0;
                *c.GetFloatAttributePtrForWrite(4,i)=99;
                *c.GetFloatAttributePtrForWrite(3,i)=1;*c.GetFloatAttributePtrForWrite(7,i)=1;*c.GetFloatAttributePtrForWrite(16,i)=1;
            }
            ScreenVelocityRenderContext context;context.mode=mode;
            op->Render(&context,&c,Vector4D(1,1,1,1),c.GetRendererContext(0),0);
            CHECK(context.views==1 && context.cameras==1 && context.projections==(visibility==2?1:0));
            for(int i=0;i<8;++i)
            {
                const float value=*c.GetFloatAttributePtr(4,i);
                if(i>=count||mode==2)CHECK(value==99);
                else if(mode==3)CHECK(std::isnan(value));
                else
                {
                    const float x=mode==1?-dy[i]:dx[i],y=mode==1?dx[i]:dy[i];
                    // Native view translation turns negative zero into positive zero.
                    const float expected=float(std::atan2(double(y+0.0f),double(x+0.0f)))+float(double(angle)*0.017453292519943295);
                    CHECK(std::fabs(value-expected)<1e-6f);
                }
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==216);g_pParticleSystemMgr=saved;return 0;
}

int TestModelRenderer()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;RegisterParticleModelRenderer(owner);int cases=0;
    for(int count:{0,1,5})for(bool orient:{false,true})for(bool scale:{false,true})
    for(bool activity:{false,true})for(int rotation=0;rotation<5;++rotation)for(int axis=0;axis<7;++axis)
    {
        const Vector inputNormals[]={Vector(1,0,0),Vector(0,1,0),Vector(0,0,1),Vector(1,2,3),Vector(-2,3,-4),Vector(10,20,30),Vector(0,0,0)};
        const double halfPi=1.5707963267948966;
        const double pitch=rotation==2?halfPi:(rotation==4?.2:0);
        const double yaw=rotation==1?halfPi:(rotation==4?-.4:0);
        const double roll=rotation==3?halfPi:(rotation==4?.6:0);
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("model_renderer_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Render models");
        entry->SetValue("sequence 0 model","models/test.mdl");entry->SetValue("animation rate",12.0f);
        entry->SetValue("scale animation rate",scale);entry->SetValue("animation rate scale field",10);
        entry->SetValue("orient model z to normal",orient);entry->SetValue("skin number",3);
        entry->SetValue("activity override",activity?"ACT_TEST":"");
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        // Native metadata omits sequence 2, but Render reads it for activity selection.
        definition->*Access(SimUpdated{})|=0x3112d9|1024|65536|8192;
        auto *op=definition->m_Renderers[0];CHECK(op->GetReadAttributes()==(0x3112d9|1024)&&op->GetWrittenAttributes()==0&&!op->IsBatchable());
        query.modelNames.clear();query.activityNames.clear();op->Precache();
        CHECK(query.modelNames==std::vector<std::string>{"models/test.mdl"});CHECK(query.activityNames.size()==size_t(activity?1:0));
        if(activity)CHECK(query.activityNames[0]=="ACT_TEST");
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.SetTestBounds(Vector(-1,-1,-1),Vector(1,1,1));c.m_Center.Init(4,5,6);
            for(int i=0;i<8;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i+10);p[4]=20;p[8]=30;
                p=c.GetFloatAttributePtrForWrite(21,i);p[0]=inputNormals[axis].x;p[4]=inputNormals[axis].y;p[8]=inputNormals[axis].z;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.1f*float(i+1);p[4]=.4f;p[8]=.7f;
                *c.GetFloatAttributePtrForWrite(3,i)=2;*c.GetFloatAttributePtrForWrite(4,i)=float(roll);
                *c.GetFloatAttributePtrForWrite(12,i)=float(yaw);*c.GetFloatAttributePtrForWrite(20,i)=float(pitch);
                *c.GetFloatAttributePtrForWrite(7,i)=.5f;*c.GetFloatAttributePtrForWrite(16,i)=.25f;
                *c.GetFloatAttributePtrForWrite(9,i)=float(i)+.75f;*c.GetFloatAttributePtrForWrite(13,i)=float(i+7)+.75f;
                *c.GetFloatAttributePtrForWrite(10,i)=.5f*float(i+1);
            }
            query.modelDraws.clear();query.beginModels=query.finishModels=0;ScreenVelocityRenderContext context;
            op->Render(&context,&c,Vector4D(.1f,.2f,.3f,.4f),c.GetRendererContext(0),0);
            CHECK(query.beginModels==1&&query.finishModels==1&&query.modelCount==count&&query.modelCenter==Vector(4,5,6));
            CHECK(query.modelDraws.size()==size_t(count));CHECK(context.cameras==1&&context.views==0);
            for(int j=0;j<count;++j)
            {
                const auto &draw=query.modelDraws[j];const int i=count-1-j;
                CHECK(draw.index==i&&draw.particles==&c&&draw.model==&query&&draw.body==i&&draw.submodel==1&&draw.skin==3);
                CHECK(draw.activity==(activity?42:i+7)&&draw.rate==(scale?6.0f*float(i+1):12));
                CHECK(draw.r==.1f*float(i+1)&&draw.g==.4f&&draw.b==.7f&&draw.a==.125f);
                // Independent double-precision geometry oracle: orthogonalize the
                // native tangent seed, then compose Rz(yaw)*Ry(pitch)*Rx(roll).
                double n[3]={inputNormals[axis].x,inputNormals[axis].y,inputNormals[axis].z};
                const auto unit=[](double *v){const double length=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(length)for(int k=0;k<3;++k)v[k]/=length;};
                unit(n);double t[3]={n[2]+(1-n[2])*n[1]*n[1],0,-n[0]};
                const double dot=t[0]*n[0]+t[1]*n[1]+t[2]*n[2];for(int k=0;k<3;++k)t[k]-=dot*n[k];unit(t);
                const double cross[3]={n[1]*t[2]-n[2]*t[1],n[2]*t[0]-n[0]*t[2],n[0]*t[1]-n[1]*t[0]};
                const double cp=std::cos(pitch),sp=std::sin(pitch),cy=std::cos(yaw),sy=std::sin(yaw),cr=std::cos(roll),sr=std::sin(roll);
                const double rotationMatrix[3][3]={{cy*cp,cy*sp*sr-sy*cr,cy*sp*cr+sy*sr},{sy*cp,sy*sp*sr+cy*cr,sy*sp*cr-cy*sr},{-sp,cp*sr,cp*cr}};
                for(int row=0;row<3;++row)for(int col=0;col<3;++col)
                {
                    const double expected=2*((orient?cross[row]:n[row])*rotationMatrix[0][col]+(orient?-t[row]:t[row])*rotationMatrix[1][col]+(orient?n[row]:cross[row])*rotationMatrix[2][col]);
                    CHECK(std::fabs(double(draw.transform[row][col])-expected)<2e-5);
                }
                // The model remains uniformly scaled after rotation; a zero
                // normal preserves the native collapsed transform.
                for(int col=0;col<3;++col)
                {
                    double squared=0;for(int row=0;row<3;++row)squared+=double(draw.transform[row][col])*draw.transform[row][col];
                    CHECK(std::fabs(squared-(axis==6?0.0:4.0))<5e-5);
                }
                CHECK(draw.transform[0][3]==float(i+10)&&draw.transform[1][3]==20&&draw.transform[2][3]==30);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==840);g_pParticleSystemMgr=saved;return 0;
}

namespace Blobulator
{
struct ParticleBlobCall
{
    bool enabled;IMatRenderContext *context;IMaterial *material;BlobRenderInfo_t info;
    const matrix3x4_t *portalMatrices;int matrixCount;std::vector<Vector4D> centers;std::vector<float> scales;
};
static std::vector<ParticleBlobCall> particleBlobCalls;
// Test boundary: capture the actual library call; GPU meshing is tested separately.
void RenderBlob(bool enabled,IMatRenderContext *context,IMaterial *material,const BlobRenderInfo_t &info,
    const matrix3x4_t *matrices,int matrixCount,ImpParticle *particles,int count)
{
    ParticleBlobCall call;call.enabled=enabled;call.context=context;call.material=material;call.info=info;
    call.portalMatrices=matrices;call.matrixCount=matrixCount;
    for(int i=0;i<count;++i){call.centers.emplace_back(particles[i].center[0],particles[i].center[1],particles[i].center[2],particles[i].center[3]);call.scales.push_back(particles[i].scale);}
    particleBlobCalls.push_back(call);
}
}
int TestBlobRenderer()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;RegisterParticleBlobRenderer(owner);
    MaterialService service;auto *savedMaterials=materials;materials=&service;int cases=0;
    for(int count:{0,1,5})for(bool cached:{false,true})for(int visibility=0;visibility<3;++visibility)
    for(int view:{0,1,-1})for(bool custom:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("blob_renderer_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_blobs");
        if(custom){entry->SetValue("cube_width",2.0f);entry->SetValue("cutoff_radius",5.0f);entry->SetValue("render_radius",4.0f);}
        entry->SetValue("Visibility Proxy Input Control Point Number",visibility==1?0:-1);
        entry->SetValue("Visibility Radius FOV Scale base",visibility==2?90.0f:0.0f);
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        definition->*Access(SimUpdated{})|=1|8|128|65536;auto *op=definition->m_Renderers[0];
        CHECK(op->GetReadAttributes()==1&&op->GetWrittenAttributes()==0&&!op->IsBatchable()&&op->GetRequiredContextBytes()==16);
        CHECK(op->GetReadControlPointMask()==(visibility==1?1:0));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.SetTestBounds(Vector(-2,0,2),Vector(6,8,10));
            (definition->*Access(DefinitionMaterial{})).Init(&service.material[0]);definition->m_bIsPrecached=cached;
            alignas(4) unsigned char sentinel[16];memset(sentinel,0xa5,16);op->InitializeContextData(&c,sentinel);
            for(int i=0;i<16;++i)CHECK(sentinel[i]==(i==8?(visibility?1:0):0xa5));
            for(int i=0;i<8;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i+10);p[4]=float(i+20);p[8]=float(i+30);
                *c.GetFloatAttributePtrForWrite(3,i)=float(i+2);*c.GetFloatAttributePtrForWrite(7,i)=i%2?.5f:0;
                *c.GetFloatAttributePtrForWrite(16,i)=.25f;
            }
            Blobulator::particleBlobCalls.clear();query.lightingOrigins.clear();query.pixelCalls=0;
            ScreenVelocityRenderContext context;op->Render(&context,&c,Vector4D(.1f,.2f,.3f,.4f),c.GetRendererContext(0),view);
            CHECK(Blobulator::particleBlobCalls.size()==1&&query.lightingOrigins.size()==1&&query.lightingOrigins[0]==Vector(2,4,6));
            CHECK(context.cameras==1&&context.projections==(visibility==2?1:0)&&query.pixelCalls==(visibility==1?1:0));
            const auto &call=Blobulator::particleBlobCalls[0];CHECK(call.enabled&&call.context==&context&&call.material==(cached?&service.material[0]:nullptr));
            CHECK(call.portalMatrices==nullptr&&call.matrixCount==0&&call.info.m_nViewID==view);
            CHECK(call.info.m_flCubeWidth==(custom?2:1)&&call.info.m_flCutoffRadius==(custom?5:3.3f)&&call.info.m_flRenderRadius==(custom?4:1.3f));
            CHECK(call.info.m_flViewScale==(view==0?1:1.6f)&&call.centers.size()==size_t(count));
            for(int j=0;j<count;++j)
            {
                const int i=count-1-j;const auto &center=call.centers[j];
                CHECK(center.x==float(i+10)&&center.y==float(i+20)&&center.z==float(i+30)&&center.w==1&&call.scales[j]==1);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==108);materials=savedMaterials;g_pParticleSystemMgr=saved;return 0;
}

int TestParticleRenderCull()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int cp:{-1,0,90})for(int start:{-1,0,2})for(int depth:{-1,0,1,2,3})
    for(bool screen:{false,true})for(int direction=0;direction<7;++direction)
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("render_cull_fixture");root->SetValue("screen space effect",screen);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->MarkReadsControlPoint(2);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);
            auto &point=c.ControlPoint(cp<0?0:cp);point.m_Position.Init(3,4,5);point.m_UpVector.Init(0,0,1);
            // Deliberately distinct from up: culling must not use forward.
            point.m_ForwardVector.Init(0,0,-1);
            const Vector offsets[]={Vector(0,0,2),Vector(0,0,-2),Vector(0,0,0),Vector(2,0,0),Vector(10,0,-1),Vector(10,0,-2),Vector(0,0,std::numeric_limits<float>::quiet_NaN())};
            RenderListContext context;context.camera=point.m_Position+offsets[direction];
            CullSystemByControlPointData_t inputs={cp,start};
            const bool active=!screen&&cp!=-1&&start!=-1&&depth>=start;
            const bool result=ShouldCullParticleSystem(inputs,&c,&context,depth);
            CHECK(result==(active&&(direction==1||direction==5)));
            CHECK(context.positions==(active?1:0)&&context.vectors==0);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    CHECK(cases==630);g_pParticleSystemMgr=saved;return 0;
}

int TestParticleMeshBatchSizes()
{
    struct QuadCase { int active,first,maxVertices,maxIndices,count,vertices,indices; };
    const QuadCase quads[]={
        {0,0,100,100,0,0,0},{1,0,100,100,1,4,6},{10,0,40,60,10,40,60},
        {10,0,23,60,5,20,30},{10,0,40,29,4,16,24},{10,7,40,60,3,12,18},
        {10,10,40,60,0,0,0},{10,0,3,60,0,0,0},{10,0,40,5,0,0,0}};
    for(const auto &test:quads)
    {
        int vertices=-999,indices=-999;
        CHECK(ParticleQuadBatchSize(test.active,test.first,test.maxVertices,test.maxIndices,&vertices,&indices)==test.count);
        CHECK(vertices==test.vertices&&indices==test.indices);
    }
    struct RopeCase { int active,first,subdivisions,maxVertices,maxIndices,count,vertices,indices; };
    const RopeCase ropes[]={
        {0,0,1,100,100,0,0,0},{1,0,1,100,100,0,0,0},{10,9,1,100,100,0,0,0},
        {10,0,1,20,60,10,20,60},{10,0,1,12,60,6,12,36},{10,0,1,20,24,4,8,24},
        {5,0,1,20,24,3,6,18},{10,5,1,20,24,3,6,18},{10,8,1,20,24,2,4,12},
        {10,0,2,38,120,10,38,120},{10,0,2,22,120,6,22,72},{10,0,2,38,48,4,14,48},
        {5,0,2,38,48,3,10,36},{2,0,2,6,24,2,6,24},{2,0,2,6,12,0,-2,0},
        {6,0,4,42,144,6,42,144},{6,0,4,34,144,4,26,96},{6,0,4,42,120,4,26,96}};
    for(const auto &test:ropes)
    {
        int vertices=-999,indices=-999;
        CHECK(ParticleRopeBatchSize(test.active,test.first,test.subdivisions,test.maxVertices,test.maxIndices,&vertices,&indices)==test.count);
        CHECK(vertices==test.vertices&&indices==test.indices);
    }
    // Exercise successive batches with realistic budgets; the native count
    // includes the trailing control particle rather than only drawn segments.
    for(int subdivisions:{1,2,4,8})for(int active:{2,5,17,65})
    {
        int first=0,iterations=0;
        while(first<active-1)
        {
            int vertices,indices;
            const int count=ParticleRopeBatchSize(active,first,subdivisions,2+14*subdivisions,48*subdivisions,&vertices,&indices);
            CHECK(count>=2&&count<=active-first&&vertices<=2+14*subdivisions&&indices<=48*subdivisions);
            CHECK(active-first-count!=1);first+=count;CHECK(++iterations<=active);
        }
        CHECK(first==active);
    }
    // Independently enumerate legal complete-interval batches and select the
    // largest that fits both budgets, including the shared final vertex pair.
    int cardCases=0;
    for(int active:{0,1,2,5,17,65})for(int divisions:{1,2,3,8})
    for(int vertexBudget:{0,1,2,3,4,7,8,19,32,66,130})
    for(int indexBudget:{0,1,5,6,11,12,35,96,192,384})
    {
        int expected=0;
        for(int intervals=1;intervals<active;++intervals)
            if(2+2*intervals*divisions<=vertexBudget && 6*intervals*divisions<=indexBudget)expected=intervals;
        const int capacity=ParticleRopeCardBatchCapacity(active,divisions,vertexBudget,indexBudget);
        CHECK(capacity==expected);
        if(capacity){
            int remaining=active-1,batches=0;
            while(remaining){const int n=MIN(remaining,capacity);CHECK(2+2*n*divisions<=vertexBudget && 6*n*divisions<=indexBudget);remaining-=n;++batches;CHECK(batches<active);}
        }
        ++cardCases;
    }
    CHECK(cardCases==2640);
    return 0;
}

int TestExtendedParticleList()
{
    class CameraContext final : public TestRenderContext
    {
    public:
        int calls=0;
        void GetWorldSpaceCameraPosition(Vector *out) override {++calls;out->Init(1,2,3);}
    } context;
    static_assert(sizeof(ParticleFullRenderData_SIMD_View)==208,"Native full-view block");
    static_assert(sizeof(ParticleRenderDataWithOutlineInformation_SIMD_View)==272,"Native outline block");
    static_assert(sizeof(ParticleRenderDataWithNormal_SIMD_View)==256,"Native normal block");
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("extended_list_fixture");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);
        c.*Access(PreviousMemory{})=static_cast<unsigned char*>(MemAlloc_AllocAligned(16,16));
        auto &current=c.*Access(CurrentTable{});auto &previous=c.*Access(PreviousTable{});const auto savedCurrent=current,savedPrevious=previous;
        alignas(16) float data[13][36]={},old[13][36]={};
        const int ids[]={0,6,7,16,3,4,12,8,9,13,21,22,23};
        const auto pack=[](float v){float encoded=v+8388608.0f;uint32 bits;std::memcpy(&bits,&encoded,4);return bits;};
        for(int count:{0,1,4,5,9})for(bool constant:{false,true})for(bool interpolate:{false,true})for(bool visible:{false,true})for(bool sorted:{false,true})
        {
            c.SetNActiveParticles(count);c.m_flCurTime=1;c.m_fl4CurTime=ReplicateX4(1);
            c.m_flPrevSimTime=.5f;c.m_flTargetDrawTime=interpolate?.75f:1;
            for(int a=0;a<13;++a)
            {
                const int stride=a<2||a==10||a==11?12:4;
                current.m_pAttributes[ids[a]]=data[a];current.m_nFloatStrides[ids[a]]=constant?0:stride;
                previous.m_pAttributes[ids[a]]=old[a];previous.m_nFloatStrides[ids[a]]=constant?0:stride;
                for(int i=0;i<12;++i)for(int axis=0;axis<(stride==12?3:1);++axis)
                {
                    const int index=(i/4)*stride+(i&3)+axis*4;
                    float value=float(i+axis+1);
                    if(a==1)value=float(axis+1)*.125f;
                    if(a==2||a==3)value=.5f;
                    if(a==7)value=float(i%4)*.25f;
                    if(a==8)value=float(i%3);
                    if(a==9)value=float(i%2+1);
                    data[a][index]=value;old[a][index]=value*.5f;
                }
            }
            alignas(16) ParticleFullRenderData_SIMD_View output[4];std::memset(output,0xa5,sizeof(output));
            ParticleFullRenderData_Scalar_View *pointers[16]={};
            CParticleVisibilityData visibility{};visibility.m_bUseVisibility=visible;visibility.m_flAlphaVisibility=2;visibility.m_flRadiusVisibility=.5f;
            Vector camera(1,2,3),ignoredForward(0,0,-1);
            CHECK(GenerateExtendedSortedIndexList(camera,&ignoredForward,&visibility,&c,sorted,output,pointers)==count);
            const int padded=MAX(4,(count+3)&~3);
            for(int i=0;i<padded;++i)
            {
                const int source=constant?(i&3):i;const float factor=interpolate&&!constant?.75f:1;
                const auto *record=reinterpret_cast<const ParticleFullRenderData_Scalar_View*>(reinterpret_cast<const unsigned char*>(&output[i/4])+(i&3)*4);
                CHECK(record->m_flX==(source+1)*factor&&record->m_flY==(source+2)*factor&&record->m_flZ==(source+3)*factor);
                CHECK(record->m_flRadius==(source+1)*factor*(visible?.5f:1));
                CHECK(record->m_flRotation==(source+1)*factor&&record->m_flYaw==(source+1)*factor);
                CHECK(record->m_flAnimationTimeValue==(interpolate?.75f:1)-float(source%4)*.25f);
                CHECK(record->m_nRed==static_cast<uint8>(pack(.125f*factor*255))&&record->m_nGreen==static_cast<uint8>(pack(.25f*factor*255))&&record->m_nBlue==static_cast<uint8>(pack(.375f*factor*255)));
                const float alpha=(.5f*factor)*(.5f*factor)*(visible?2:1);
                const uint8 expectedAlpha=interpolate&&source%4>=2?0:static_cast<uint8>(pack(alpha*255));
                CHECK(record->m_nAlpha==expectedAlpha);
                CHECK(record->m_nSequenceID==source%3&&record->m_nSequenceID1==(constant?0:source%2+1));
                if(sorted)
                {
                    const float x=(source+1)*factor-1,y=(source+2)*factor-2,z=(source+3)*factor-3;
                    float distance=(z*z+y*y)+x*x;int bits;std::memcpy(&bits,&distance,4);CHECK(record->m_nSortKey==bits);
                }
                else CHECK(static_cast<uint32>(record->m_nSortKey)==0xa5a5a5a5u);
            }
            for(int i=0;i<count;++i)
            {
                bool found=false;
                for(int physical=0;physical<count;++physical)if(pointers[i]==reinterpret_cast<ParticleFullRenderData_Scalar_View*>(reinterpret_cast<unsigned char*>(&output[physical/4])+(physical&3)*4))found=true;
                CHECK(found);for(int j=0;j<i;++j)CHECK(pointers[i]!=pointers[j]);
                if(sorted&&i)CHECK(pointers[i-1]->m_nSortKey<=pointers[i]->m_nSortKey);
            }
            const auto *bytes=reinterpret_cast<const unsigned char*>(output);
            for(size_t i=(padded/4)*sizeof(output[0]);i<sizeof(output);++i)CHECK(bytes[i]==0xa5);
            for(int i=padded;i<16;++i)CHECK(pointers[i]==nullptr);
            definition->m_bShouldSort=sorted;
            for(bool requestSort:{false,true})
            {
                int returned=-1;auto **end=GetExtendedRenderList(&c,&context,requestSort,&returned,&visibility);
                CHECK(returned==count);
                int outlineCount=-1,normalCount=-1;
                auto **outlineEnd=GetExtendedRenderListWithPerParticleGlow(&c,&context,requestSort,&outlineCount,&visibility);
                auto **normalEnd=GetExtendedRenderListWithNormals(&c,&context,requestSort,&normalCount,&visibility);
                CHECK(outlineCount==count&&normalCount==count);
                for(int i=0;i<count;++i)
                {
                    const auto *expected=sorted&&requestSort?pointers[i]:reinterpret_cast<ParticleFullRenderData_Scalar_View*>(reinterpret_cast<unsigned char*>(&output[i/4])+(i&3)*4);
                    const auto *actual=end[i-count];
                    CHECK(actual->m_flX==expected->m_flX&&actual->m_flY==expected->m_flY&&actual->m_flZ==expected->m_flZ);
                    CHECK(actual->m_nAlpha==expected->m_nAlpha&&actual->m_nSequenceID==expected->m_nSequenceID&&actual->m_nSequenceID1==expected->m_nSequenceID1);
                    CHECK(actual->m_flAnimationTimeValue==expected->m_flAnimationTimeValue);
                    const auto *outline=outlineEnd[i-count];const auto *normal=normalEnd[i-count];
                    CHECK(outline->m_flX==expected->m_flX&&normal->m_flX==expected->m_flX);
                    CHECK(outline->m_nAlpha==expected->m_nAlpha&&normal->m_nAlpha==expected->m_nAlpha);
                    CHECK(outline->m_nSequenceID==expected->m_nSequenceID&&normal->m_nSequenceID1==expected->m_nSequenceID1);
                    const float factor=interpolate&&!constant?.75f:1;
                    const float sourcePlusOne=expected->m_flX/factor;
                    CHECK(outline->m_flRed2==sourcePlusOne*factor&&outline->m_flGreen2==(sourcePlusOne+1)*factor&&outline->m_flBlue2==(sourcePlusOne+2)*factor);
                    CHECK(outline->m_flAlpha2==sourcePlusOne);
                    CHECK(normal->m_flNormalX==sourcePlusOne&&normal->m_flNormalY==sourcePlusOne+1&&normal->m_flNormalZ==sourcePlusOne+2);
                }
            }
            ++cases;
        }
        current=savedCurrent;previous=savedPrevious;
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==80&&context.calls==480);return 0;
}

int TestSpriteRenderInfo()
{
    static_assert(sizeof(void*)!=4 || sizeof(SpriteRenderInfo_t)==76,"Native x86 sprite view size");
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sprite_data_fixture");root->SetValue("max_particles",16);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(12);
        auto &table=c.*Access(CurrentTable{});const auto backup=table;
        alignas(16) float attributes[7][48]={};
        const int ids[]={0,4,12,6,8,9,13};
        CSheet sheet;
        for(int mask=0;mask<128;++mask)
        {
            for(int a=0;a<7;++a)
            {
                table.m_pAttributes[ids[a]]=attributes[a];
                table.m_nFloatStrides[ids[a]]=(mask&(1<<a))?0:((a==0||a==3)?12:4);
            }
            SpriteRenderInfo_t info;std::memset(&info,0xa5,sizeof(info));
            const float ageScale=float(mask)-32,ageScale2=float(mask)*.125f;
            CSheet *selectedSheet=(mask&1)?&sheet:nullptr;
            info.Init(&c,mask*4,ageScale,ageScale2,selectedSheet);
            const size_t strides[]={info.m_nXYZStride,info.m_nRotStride,info.m_nYawStride,info.m_nRGBStride,
                info.m_nCreationTimeStride,info.m_nSequenceStride,info.m_nSequence1Stride};
            const fltx4 *pointers[]={info.m_pXYZ,info.m_pRot,info.m_pYaw,info.m_pRGB,
                info.m_pCreationTimeStamp,info.m_pSequenceNumber,info.m_pSequence1Number};
            for(int a=0;a<7;++a)
            {
                CHECK(strides[a]==((mask&(1<<a))?0:((a==0||a==3)?3:1)));
                CHECK(pointers[a]==reinterpret_cast<const fltx4*>(attributes[a]));
            }
            CHECK(info.m_pParticles==&c&&info.m_pSheet==selectedSheet&&info.m_nVertexOffset==mask*4);
            CHECK(info.m_flAgeScale==ageScale&&info.m_flAgeScale2==ageScale2);
            if(sizeof(void*)==4)
            {
                // Independent byte layout from development PDB and RVA 608ef0.
                unsigned char expected[76]={};
                for(int a=0;a<7;++a)
                {
                    const unsigned stride=unsigned(table.m_nFloatStrides[ids[a]])>>2;
                    const float *pointer=attributes[a];
                    std::memcpy(expected+a*8,&stride,4);std::memcpy(expected+a*8+4,&pointer,4);
                }
                const int offset=mask*4;CParticleCollection *collection=&c;
                std::memcpy(expected+56,&ageScale,4);std::memcpy(expected+60,&ageScale2,4);
                std::memcpy(expected+64,&selectedSheet,4);std::memcpy(expected+68,&offset,4);std::memcpy(expected+72,&collection,4);
                CHECK(std::memcmp(expected,&info,76)==0);
            }
        }
        table=backup;
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;return 0;
}

int TestRopeSegmentData()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("rope_data_fixture");root->SetValue("max_particles",16);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(12);
        auto &table=c.*Access(CurrentTable{});const auto backup=table;
        alignas(16) float positions[48],colors[48],radii[16],alpha[16],alpha2[16];
        const float channel[]={0,.25f,.5f,1,1.5f,-.25f,.1f,.9f};
        for(int i=0;i<16;++i)
        {
            const int offset=(i/4)*12+(i&3);
            positions[offset]=float(i+1);positions[offset+4]=float(i+21);positions[offset+8]=float(i+41);
            colors[offset]=channel[i%8];colors[offset+4]=channel[(i+2)%8];colors[offset+8]=channel[(i+4)%8];
            radii[i]=float(i)*.75f;alpha[i]=channel[(i+1)%8];alpha2[i]=channel[(i+3)%8];
        }
        const auto pack=[](float value){return static_cast<unsigned char>(_mm_cvtsi128_si32(_mm_castps_si128(_mm_add_ss(_mm_mul_ss(_mm_set_ss(value),_mm_set_ss(255)),_mm_set_ss(8388608)))));};
        for(int mask=0;mask<32;++mask)
        {
            const int attributes[]={0,3,6,7,16};float *arrays[]={positions,radii,colors,alpha,alpha2};
            for(int a=0;a<5;++a){table.m_pAttributes[attributes[a]]=arrays[a];table.m_nFloatStrides[attributes[a]]=(mask&(1<<a))?0:((a==0||a==2)?12:4);}
            RopeRenderInfo_t info;info.Init(&c);CHECK(info.m_pParticles==&c);
            CHECK(info.m_nXYZStride==((mask&1)?0:3)&&info.m_nRadStride==((mask&2)?0:1));
            CHECK(info.m_nRGBStride==((mask&4)?0:3)&&info.m_nAlphaStride==((mask&8)?0:1)&&info.m_nAlpha2Stride==((mask&16)?0:1));
            for(int i=0;i<12;++i)
            {
                BeamSeg_t segment;memset(&segment,0xa5,sizeof(segment));unsigned char expected[sizeof(segment)];memset(expected,0xa5,sizeof(expected));
                const int pi=(mask&1)?(i&3):i,ri=(mask&2)?(i&3):i,ci=(mask&4)?(i&3):i,ai=(mask&8)?(i&3):i,a2i=(mask&16)?(i&3):i;
                const float xyz[]={float(pi+1),float(pi+21),float(pi+41)};memcpy(expected,xyz,12);
                const unsigned char rgba[]={pack(channel[ci%8]),pack(channel[(ci+2)%8]),pack(channel[(ci+4)%8]),pack(alpha2[a2i]*alpha[ai])};
                memcpy(expected+16,rgba,4);memcpy(expected+24,&radii[ri],4);
                info.GenerateSeg(i,&segment);CHECK(memcmp(&segment,expected,sizeof(segment))==0);++cases;
            }
        }
        table=backup;
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    CHECK(cases==384);g_pParticleSystemMgr=saved;return 0;
}

template<class Vertex>
int TestRopeCardPacking()
{
    for(int sample=0;sample<16;++sample)
    {
        RopeCardSpan span;
        for(int point=0;point<4;++point)for(int axis=0;axis<4;++axis)span.control[point][axis]=float(sample*17+point*4+axis)-32.5f;
        span.packedColor=int(0x80123400u+sample);
        span.endpointColor.Init(-.5f,float(sample)*.125f,1.5f,.75f);
        span.normal[0].Init(2,-3,4);span.normal[1].Init(-5,6,-7);
        const float t=float(sample)/8,textureV=float(sample)-4;
        Vertex output[3];std::memset(output,0xa5,sizeof(output));
        WriteRopeCardPair(output,span,t,textureV);
        unsigned char expected[sizeof(output)];std::memset(expected,0xa5,sizeof(expected));
        for(int side=0;side<2;++side)
        {
            auto *base=expected+sizeof(Vertex)*side;
            const float position[]={t,textureV,float(side)},corners[]={0,0,1,1};
            std::memcpy(base,position,12);std::memcpy(base+12,&span.packedColor,4);
            for(int point=0;point<4;++point)std::memcpy(base+16+point*16,span.control[point].Base(),16);
            std::memcpy(base+80,corners,16);std::memcpy(base+96,span.endpointColor.Base(),16);
            if(sizeof(Vertex)>112){std::memcpy(base+112,span.normal[0].Base(),12);std::memcpy(base+124,span.normal[1].Base(),12);}
        }
        CHECK(std::memcmp(output,expected,sizeof(output))==0);
    }
    return 0;
}

class RopeCardDrawMaterial final : public TestIMaterial
{
public:
    int widthCalls=0;
    int GetMappingWidth() override { ++widthCalls;return 16; }
};
int TestRopeContextSetup()
{
    int cases=0;
    for(int subdivisions:{-4,0,1,3,8})for(float texel:{-2.0f,0.0f,1.0f,2.0f,std::numeric_limits<float>::quiet_NaN()})
    for(bool hasMaterial:{false,true})
    {
        RopeMeshSettings settings={subdivisions,17,texel,.5f,4,0,1,true,false,true};
        const float step=NormalizeRopeSettings(settings);
        const int normalized=subdivisions>0?subdivisions:1;
        CHECK(settings.subdivisions==normalized && step==float(1.0/normalized));
        CHECK(std::isnan(texel)?std::isnan(settings.texelSize):settings.texelSize==(texel<=0?1:texel));
        CHECK(settings.textureScale==17 && settings.scrollRate==.5f && settings.textureOffset==4);
        RopeCardDrawMaterial material;float context[10];std::memset(context,0xa5,sizeof(context));
        const float scale=InitializeRopeContext(settings,hasMaterial?&material:nullptr,context);
        CHECK(context[0]==0 && material.widthCalls==(hasMaterial?1:0));
        for(int i=0;i<normalized;++i)CHECK(context[i+1]==float(i)/float(normalized));
        const unsigned char *tail=reinterpret_cast<const unsigned char *>(context+normalized+1);
        for(size_t i=0;i<sizeof(context)-sizeof(float)*(normalized+1);++i)CHECK(tail[i]==0xa5);
        if(hasMaterial&&std::isnan(texel))CHECK(std::isnan(scale));
        else CHECK(scale==(hasMaterial?1/(16*settings.texelSize):1));
        ++cases;
    }
    const int points[]={-2,-1,0,1,31,32,63,64,127,255,256,257};
    int maskCases=0;
    for(int flags=0;flags<8;++flags)for(int first:points)for(int second:points)
    {
        const RopeMeshSettings settings={3,1,4,0,0,first,second,bool(flags&1),bool(flags&2),bool(flags&4)};
        const bool enabled=flags!=0&&first>=0&&second>=0;
        CHECK(RopeUsesControlPointScaling(settings)==enabled);
        uint64 expected=0;
        if(enabled)for(int bit=0;bit<64;++bit)if(first%256==bit||second%256==bit)expected|=uint64(1)<<bit;
        CHECK(RopeReadControlPointMask(settings)==expected);++maskCases;
    }
    CHECK(maskCases==1152);
    CHECK(cases==50);return 0;
}

class RopeCardCachedMesh final : public ICachedPerFrameMeshData
{
public:
    int frees=0;
    void Free() override {++frees;}
};
class RopeCardDrawMesh final : public WireframeTestMesh
{
public:
    alignas(16) unsigned char raw[144*136];int stride=112,firstVertex=7;
    RopeCardCachedMesh cached;int captures=0,reconstructions=0;
    bool captureBatches=false;
    std::vector<std::vector<unsigned char>> rawBatches;
    std::vector<std::vector<unsigned short>> indexBatches;
    RopeCardCachedMesh batchCache[64];std::vector<int> restoredBatches;
    ICachedPerFrameMeshData *GetCachedPerFrameMeshData() override
    {if(captureBatches){if(captures>=64)std::abort();return &batchCache[captures++];}++captures;return &cached;}
    void ReconstructFromCachedPerFrameMeshData(ICachedPerFrameMeshData *data) override
    {
        if(captureBatches)
        {
            int slot=-1;for(int i=0;i<captures;++i)if(data==&batchCache[i])slot=i;
            if(slot<0 || batchCache[slot].frees)std::abort();restoredBatches.push_back(slot);
        }
        else if(data!=&cached)std::abort();
        ++reconstructions;
    }
    RopeCardDrawMesh(){std::memset(raw,0xa5,sizeof(raw));}
    void LockMesh(int vertices,int indexCount,MeshDesc_t &desc,MeshBuffersAllocationSettings_t *) override
    {
        if(captureBatches){expectedVertices=vertices;expectedIndices=indexCount;std::memset(raw,0xa5,sizeof(raw));}
        if(vertices>136 || indexCount>448)std::abort();
        if(vertices!=expectedVertices || indexCount!=expectedIndices)std::abort();
        Fill(desc);desc.m_ActualVertexSize=stride;desc.m_nFirstVertex=firstVertex;
        desc.m_pPosition=reinterpret_cast<float *>(raw);desc.m_VertexSize_Position=stride;
        desc.m_pColor=raw+12;desc.m_VertexSize_Color=stride;
        for(int i=0;i<8;++i){desc.m_pTexCoord[i]=reinterpret_cast<float *>(raw+(i<6?16+16*i:112+12*(i-6)));desc.m_VertexSize_TexCoord[i]=stride;}
    }
    void UnlockMesh(int vertices,int count,MeshDesc_t &desc) override
    {
        WireframeTestMesh::UnlockMesh(vertices,count,desc);
        if(captureBatches)
        {
            rawBatches.emplace_back(raw,raw+vertices*stride);
            indexBatches.emplace_back(indices,indices+count);
            for(size_t i=vertices*stride;i<sizeof(raw);++i)if(raw[i]!=0xa5)std::abort();
        }
    }
};
class RopeCardDrawContext final : public TestRenderContext
{
public:
    int begins=0,ends=0,releases=0;
    void BeginRender() override {++begins;}
    void EndRender() override {++ends;}
    int Release() override {++releases;return 0;}
    RopeCardDrawMesh mesh;IMaterial *bound=nullptr;int meshCalls=0,maxVertices=136,maxIndices=448;
    void Bind(IMaterial *material,void *proxy) override {if(proxy)std::abort();bound=material;}
    int GetMaxVerticesToRender(IMaterial *material) override {if(material!=bound)std::abort();return maxVertices;}
    int GetMaxIndicesToRender() override {return maxIndices;}
    IMesh *GetDynamicMesh(bool buffered,IMesh *v,IMesh *i,IMaterial *material) override
    {if(!buffered||v||i||material||!bound)std::abort();++meshCalls;return &mesh;}
};

class RopeBatchMesh final : public WireframeTestMesh
{
public:
    std::vector<std::vector<Vertex>> batches;
    std::vector<int> writtenIndices;
    void LockMesh(int vertexCount,int indexCount,MeshDesc_t &desc,MeshBuffersAllocationSettings_t *) override
    {expectedVertices=vertexCount;expectedIndices=indexCount;Fill(desc);}
    void UnlockMesh(int vertexCount,int indexCount,MeshDesc_t &) override
    {
        if(vertexCount!=expectedVertices || indexCount!=(vertexCount-2)*3 || indexCount>expectedIndices)std::abort();
        ++unlocks;batches.emplace_back(vertices,vertices+vertexCount);writtenIndices.push_back(indexCount);
        for(int i=0;i<indexCount;++i)if(indices[i]>=vertexCount)std::abort();
    }
};
class RopeBatchContext final : public TestRenderContext
{
public:
    RopeBatchMesh mesh;IMaterial *bound=nullptr;int vertexBudget,indexBudget,requests=0;
    void Bind(IMaterial *material,void *proxy) override {if(proxy)std::abort();bound=material;}
    int GetMaxVerticesToRender(IMaterial *material) override {if(material!=bound)std::abort();return vertexBudget;}
    int GetMaxIndicesToRender() override {return indexBudget;}
    void GetWorldSpaceCameraPosition(Vector *p) override {p->Init(0,0,100);}
    IMesh *GetDynamicMesh(bool buffered,IMesh *v,IMesh *i,IMaterial *material) override
    {if(!buffered||v||i||material)std::abort();++requests;return &mesh;}
};
int TestRopeMeshBatches(Collection &c)
{
    for(int subdivisions:{1,3,8})for(int capacity:{4,6})
    {
        RopeBatchContext context;RopeCardDrawMaterial material;
        context.vertexBudget=2+(capacity-1)*2*subdivisions;context.indexBudget=capacity*6*subdivisions;
        RopeMeshSettings settings={subdivisions,.25f,2,0,2,-1,-1,false,false,false};
        Vector4D modulation(.1f,.2f,.3f,.4f);float distance=91;
        CHECK(DrawRopeMesh(settings,&c,&material,&context,modulation,distance));
        int first=0;double expectedDistance=0;
        for(const auto &batch:context.mesh.batches)
        {
            const int remaining=c.m_nActiveParticles-first;
            const int count=MIN(remaining,capacity==remaining-1?capacity-1:capacity);
            CHECK(int(batch.size())==2*((count-1)*subdivisions+1));
            for(int endpoint=0;endpoint<2;++endpoint)
            {
                const int particle=endpoint?first+count-1:first;
                const int base=endpoint?int(batch.size())-2:0;
                CHECK(std::fabs((batch[base].position[0]+batch[base+1].position[0])*.5f-particle*particle)<1e-4);
                CHECK(std::fabs((batch[base].position[1]+batch[base+1].position[1])*.5f-particle*3)<1e-4);
            }
            CHECK(std::fabs(batch[0].uv[0][1]-(expectedDistance+2)*.25)<1e-4);
            for(int i=first;i<first+count-1;++i)expectedDistance+=std::sqrt(double((2*i+1)*(2*i+1)+13));
            CHECK(std::fabs(batch.back().uv[0][1]-(expectedDistance+2)*.25)<1e-4);
            first+=count;
        }
        CHECK(first==c.m_nActiveParticles && std::fabs(distance-expectedDistance)<1e-4);
        CHECK(context.requests==int(context.mesh.batches.size()) && context.mesh.modulatedDraws==context.requests && context.mesh.modulation==modulation);
    }
    return 0;
}

template<class Vertex>
int TestRopeCardStream(Collection &c)
{
    for(int subdivisions:{1,3,8})
    {
        const int count=c.m_nActiveParticles,pairs=(count-1)*subdivisions+1;
        std::vector<Vertex> vertices(pairs*2+1);std::memset(vertices.data(),0xa5,vertices.size()*sizeof(Vertex));
        std::vector<unsigned short> indices((pairs-1)*6+1,0xeeee);
        const RopeMeshSettings settings={subdivisions,99,2,.5f,4,-1,-1,false,false,false};
        c.m_flCurTime=3;
        CHECK(GenerateRopeCardStream(settings,&c,16,vertices.data(),indices.data())==pairs*2);
        RopeCardDrawContext context;RopeCardDrawMaterial material;
        context.mesh.stride=sizeof(Vertex);context.mesh.expectedVertices=pairs*2;context.mesh.expectedIndices=(pairs-1)*6;
        Vector4D modulation(.2f,.4f,.6f,.8f);
        CHECK(DrawRopeCardSingleBatch(settings,&c,&material,&context,modulation));
        CHECK(context.meshCalls==1 && context.mesh.unlocks==1 && context.mesh.modulatedDraws==1 && context.mesh.draws==0);
        CHECK(context.mesh.modulation==modulation && material.widthCalls==1);
        CHECK(std::memcmp(context.mesh.raw,vertices.data(),pairs*2*sizeof(Vertex))==0);
        for(int index=0;index<(pairs-1)*6;++index)CHECK(context.mesh.indices[index]==indices[index]+7);
        context.maxVertices=2;CHECK(!DrawRopeCardSingleBatch(settings,&c,&material,&context,modulation));
        CHECK(context.meshCalls==1 && context.mesh.modulatedDraws==1);
        context.maxVertices=136;
        {
            CCachedParticleBatches cache;
            CHECK(DrawRopeCardSingleBatch(settings,&c,&material,&context,modulation,&cache));
            CHECK(context.mesh.captures==1 && context.mesh.reconstructions==0 && context.mesh.unlocks==2);
            CHECK(cache.GetCachedBatch(0)==&context.mesh.cached);
            Vector4D otherModulation(.8f,.6f,.4f,.2f);
            CHECK(DrawRopeCardSingleBatch(settings,&c,&material,&context,otherModulation,&cache));
            CHECK(context.mesh.captures==1 && context.mesh.reconstructions==1 && context.mesh.unlocks==2);
            CHECK(context.mesh.modulatedDraws==3 && context.mesh.modulation==otherModulation && material.widthCalls==2);
            CHECK(context.mesh.cached.frees==0);
            cache.ClearBatches();CHECK(context.mesh.cached.frees==1);
            CHECK(DrawRopeCardSingleBatch(settings,&c,&material,&context,modulation,&cache));
            CHECK(context.mesh.captures==2 && context.mesh.reconstructions==1 && context.mesh.unlocks==3);
        }
        CHECK(context.mesh.cached.frees==2);
        for(int budget:{1,2,5,11})
        {
            RopeCardDrawContext split;split.mesh.stride=sizeof(Vertex);split.mesh.captureBatches=true;
            split.maxVertices=2*(budget+1);split.maxIndices=6*budget;
            CHECK(DrawRopeCardBatches(settings,&c,&material,&split,modulation));
            int consumed=0;
            for(size_t batch=0;batch<split.mesh.rawBatches.size();++batch)
            {
                const auto &raw=split.mesh.rawBatches[batch];const auto &idx=split.mesh.indexBatches[batch];
                const int quads=MIN(budget,pairs-1-consumed);
                CHECK(raw.size()==size_t(2*(quads+1)*sizeof(Vertex)) && idx.size()==size_t(6*quads));
                CHECK(std::memcmp(raw.data(),vertices.data()+2*consumed,raw.size())==0);
                const int pattern[]={0,1,2,1,3,2};
                for(int q=0;q<quads;++q)for(int k=0;k<6;++k)CHECK(idx[q*6+k]==7+q*2+pattern[k]);
                consumed+=quads;
            }
            CHECK(consumed==pairs-1 && split.mesh.modulatedDraws==split.meshCalls);
            CHECK(split.mesh.modulation==modulation);
            {
                CCachedParticleBatches cache;
                const int batchCount=split.meshCalls;
                const bool fits=batchCount<=MAX_CACHED_PARTICLE_BATCHES;
                CHECK(DrawRopeCardBatches(settings,&c,&material,&split,modulation,&cache));
                CHECK(split.mesh.captures==(fits?batchCount:0));
                const int locks=split.mesh.unlocks,widthCalls=material.widthCalls;
                const Vector4D other(.9f,.7f,.3f,.1f);
                CHECK(DrawRopeCardBatches(settings,&c,&material,&split,other,&cache));
                CHECK(split.mesh.reconstructions==(fits?batchCount:0));
                CHECK(split.mesh.unlocks==locks+(fits?0:batchCount));
                CHECK(material.widthCalls==widthCalls+(fits?0:1));
                CHECK(split.mesh.modulation==other);
                if(fits)
                {
                    for(int i=0;i<batchCount;++i)CHECK(split.mesh.restoredBatches[i]==i);
                    // A missing middle slot must regenerate the whole stream.
                    const int missing=batchCount/2;
                    cache.GetCachedBatch(missing)->Free();cache.SetCachedBatch(missing,nullptr);
                    CHECK(DrawRopeCardBatches(settings,&c,&material,&split,modulation,&cache));
                    CHECK(split.mesh.captures==2*batchCount && split.mesh.unlocks==locks+batchCount);
                    for(int i=0;i<batchCount;++i)CHECK(split.mesh.batchCache[i].frees==1);
                }
            }
            for(int i=0;i<split.mesh.captures;++i)CHECK(split.mesh.batchCache[i].frees==1);
            split.maxVertices=3;const int calls=split.meshCalls;
            CHECK(!DrawRopeCardBatches(settings,&c,&material,&split,modulation) && split.meshCalls==calls);
        }
        const auto *guard=reinterpret_cast<const unsigned char *>(&vertices.back());for(size_t i=0;i<sizeof(Vertex);++i)CHECK(guard[i]==0xa5);
        CHECK(indices.back()==0xeeee);
        const int corners[]={0,1,2,1,3,2};
        for(int pair=0;pair<pairs-1;++pair)for(int corner=0;corner<6;++corner)CHECK(indices[pair*6+corner]==pair*2+corners[corner]);
        double distance=0;
        for(int pair=0;pair<pairs;++pair)
        {
            const bool last=pair==pairs-1;
            const int first=last?count-2:pair/subdivisions;
            const double t=last?1:double(pair%subdivisions)/subdivisions;
            if(pair && pair%subdivisions==0 && !last){const double dx=2*(first-1)+1;distance+=std::sqrt(dx*dx+13);}
            const double dx=2*first+1;
            const double expectedV=5.75+2*(distance+t*std::sqrt(dx*dx+13));
            for(int side=0;side<2;++side)
            {
                const auto &v=vertices[pair*2+side];
                CHECK(std::fabs(v.m_vPosition.x-t)<1e-6 && v.m_vPosition.z==side);
                CHECK(std::fabs(v.m_vPosition.y-expectedV)<1e-4);
                CHECK(v.m_vP1==Vector4D(float(first*first),float(first*3),float(-first*2),float(first+1)));
                CHECK(v.m_vP2==Vector4D(float((first+1)*(first+1)),float((first+1)*3),float(-(first+1)*2),float(first+2)));
                CHECK(v.m_vEndPointColor==Vector4D(float(first+2)/16,.5f,.75f,.25f));
                if constexpr(sizeof(Vertex)>112){CHECK(v.m_vNormal0==Vector(float(first+2),-3,4));CHECK(v.m_vNormal1==Vector(float(first+3),-3,4));}
                if constexpr(sizeof(Vertex)==144){const auto *padding=reinterpret_cast<const unsigned char *>(&v)+136;for(int i=0;i<8;++i)CHECK(padding[i]==0xa5);}
            }
        }
    }
    return 0;
}

class RopeCacheMaterialSystem final : public TestMaterialSystem
{
public:
    MaterialThreadMode_t mode=MATERIAL_SINGLE_THREADED;uint32 frame=5;int modeQueries=0,frameQueries=0;
    MaterialThreadMode_t GetThreadMode() override {++modeQueries;return mode;}
    unsigned int GetCurrentFrameCount() override {++frameQueries;return frame;}
};

class RopeRendererMaterial final : public TestIMaterial
{
public:
    bool card=false;
    bool IsSpriteCard() override {return card;}
    int GetMappingWidth() override {return 16;}
};
class RopeRendererMaterials final : public TestMaterialSystem
{
public:
    RopeCardDrawContext context;
    MaterialThreadMode_t GetThreadMode() override {return MATERIAL_SINGLE_THREADED;}
    IMatRenderContext *GetRenderContext() override {return &context;}
};
class TrailQuadMesh final : public WireframeTestMesh
{
public:
    int writtenVertices=0,writtenIndices=0;
    void LockMesh(int v,int i,MeshDesc_t &desc,MeshBuffersAllocationSettings_t *) override
    {if(v!=expectedVertices||i!=expectedIndices)std::abort();Fill(desc);desc.m_nFirstVertex=11;}
    void UnlockMesh(int v,int i,MeshDesc_t &) override
    {if(v>expectedVertices||i>expectedIndices)std::abort();writtenVertices=v;writtenIndices=i;++unlocks;}
};
int TestLifetimeSpriteMesh()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("lifetime_sprite_fixture");root->SetValue("max_particles",8);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    for(int attribute:{0,1,4,6,8,9})definition->*Access(SimUpdated{})|=1u<<attribute;
    int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);c.m_flCurTime=8;
        c.m_flPrevSimTime=7;c.m_flTargetDrawTime=7.5f;
        c.*Access(PreviousMemory{})=static_cast<unsigned char*>(MemAlloc_AllocAligned(16,16));CHECK(c.IsUsingInterpolatedRendering());
        CSheet sheet;sheet.m_SheetInfo.SetCount(258);
        for(int i=0;i<258;++i)sheet.m_SheetInfo[i]={};
        for(int sequence:{0,257})
        {
            auto &info=sheet.m_SheetInfo[sequence];info.m_pSamples=new SheetSequenceSample_t[512]{};info.m_nNumFrames=2;
            info.m_SeqFlags=sequence?SEQ_FLAG_CLAMP:0;info.m_flFrameSpan=10;
            for(int i=0;i<512;++i){auto &uv=info.m_pSamples[i].m_TextureCoordData[0];uv.m_fLeft_U0=float(i)/512;uv.m_fTop_V0=.2f;uv.m_fRight_U0=sequence?.8f:.6f;uv.m_fBottom_V0=.9f;}
        }
        for(float lifetime:{-1.0f,0.0f,.5f,2.0f,3.0f})for(float age:{0.0f,.5f,4.0f})for(int sequence:{-1,0,257})for(int alpha:{0,255})
        {
            c.m_Sheet=sequence<0?nullptr:&sheet;
            float *p=c.GetFloatAttributePtrForWrite(0,4);p[0]=4;p[4]=5;p[8]=6;
            p=c.GetFloatAttributePtrForWrite(6,4);p[0]=.25f;p[4]=.5f;p[8]=.75f;
            *c.GetFloatAttributePtrForWrite(1,4)=lifetime;*c.GetFloatAttributePtrForWrite(4,4)=0;
            *c.GetFloatAttributePtrForWrite(8,4)=8-age;*c.GetFloatAttributePtrForWrite(9,4)=float(sequence);
            ParticleRenderData_t record{};record.m_nIndex=4;record.m_flRadius=2;record.m_nAlpha=static_cast<uint8>(alpha);
            TrailQuadMesh mesh;mesh.expectedVertices=4;mesh.expectedIndices=6;
            CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,4,6);
            const matrix3x4_t view(1,0,0,10,0,1,0,-2,0,0,1,3);
            CHECK(AppendLifetimeCameraFacingParticleSprite(&c,record,view,builder,0)==bool(alpha));
            builder.End();CHECK(mesh.writtenVertices==(alpha?4:0)&&mesh.writtenIndices==(alpha?6:0));
            if(alpha)
            {
                const float scale=lifetime>0?(1.0f/lifetime)*512:0;const int raw=int(double(age)*scale);
                const int sample=sequence==257?MIN(raw,511):raw&511;
                const int x[]={-1,-1,1,1},y[]={-1,1,1,-1};
                for(int corner=0;corner<4;++corner)
                {
                    const auto &v=mesh.vertices[corner];CHECK(v.position[0]==14+2*x[corner]&&v.position[1]==3+2*y[corner]&&v.position[2]==9);
                    CHECK(v.color[0]==191&&v.color[1]==128&&v.color[2]==64&&v.color[3]==255);
                    CHECK(v.uv[0][0]==(corner<2?(sequence<0?0:float(sample)/512):(sequence<0?1:(sequence==257?.8f:.6f))));
                    CHECK(v.uv[0][1]==((corner==0||corner==3)?(sequence<0?1:.9f):(sequence<0?0:.2f)));
                }
                const int indices[]={11,12,13,11,13,14};for(int i=0;i<6;++i)CHECK(mesh.indices[i]==indices[i]);
            }
            ++cases;
        }
        c.m_Sheet=nullptr;
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==90);return 0;
}

int TestSpriteCardMesh()
{
    Collection collection;collection.m_flCurTime=8;collection.m_flTargetDrawTime=7;
    CSheet sheet;sheet.m_SheetInfo.SetCount(258);
    for(int sequence=0;sequence<258;++sequence)sheet.m_SheetInfo[sequence]={};
    for(int sequence:{0,1,257})
    {
        auto &info=sheet.m_SheetInfo[sequence];info.m_pSamples=new SheetSequenceSample_t[512]{};
        info.m_nNumFrames=2;info.m_flFrameSpan=sequence?4:2;info.m_SeqFlags=sequence?SEQ_FLAG_CLAMP:0;
        info.m_bSequenceIsCopyOfAnotherSequence=false;
        for(int frame=0;frame<512;++frame)
        {
            float values[17];for(int field=0;field<17;++field)values[field]=float(sequence*10000+frame*32+field);
            std::memcpy(&info.m_pSamples[frame],values,sizeof(values));
        }
    }
    int cases=0;
    for(int kind=0;kind<5;++kind)for(int alpha:{0,128,255})for(int atlas:{0,1,2})for(bool fps:{false,true})for(float age:{.5f,5.0f})
    {
        ParticleFullRenderData_Scalar_View record{};record.m_flX=2;record.m_flY=3;record.m_flZ=4;
        record.m_flRadius=7;record.m_flRotation=.3f;record.m_flYaw=-.7f;record.m_nAlpha=static_cast<uint8>(alpha);
        record.m_nRed=64;record.m_nGreen=128;record.m_nBlue=191;record.m_flAnimationTimeValue=age;
        record.m_nSequenceID=atlas==2?1:0;record.m_nSequenceID1=atlas==2?0:1;
        SpriteRenderInfo_t info{};info.m_pSheet=atlas?&sheet:nullptr;info.m_flAgeScale=256;info.m_flAgeScale2=128;
        TrailQuadMesh mesh;mesh.expectedVertices=4;mesh.expectedIndices=6;
        std::memset(mesh.vertices,0xa5,sizeof(mesh.vertices));std::fill(std::begin(mesh.indices),std::end(mesh.indices),0xeeee);
        CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,4,6);bool emitted;
        if(kind==1)
        {
            ParticleRenderDataWithOutlineInformation_Scalar_View outlined{};static_cast<ParticleFullRenderData_Scalar_View&>(outlined)=record;
            outlined.m_flRed2=.1f;outlined.m_flGreen2=.2f;outlined.m_flBlue2=.3f;outlined.m_flAlpha2=.4f;
            emitted=AppendParticleSpriteCard(outlined,info,fps,builder);
        }
        else if(kind==2)
        {
            ParticleRenderDataWithNormal_Scalar_View normal{};static_cast<ParticleFullRenderData_Scalar_View&>(normal)=record;
            normal.m_flNormalX=.6f;normal.m_flNormalY=.8f;normal.m_flNormalZ=0;
            emitted=AppendParticleSpriteCard(normal,info,fps,builder);
        }
        else if(kind==4)
        {
            // Explicit index 5 must win over the ordinary record's index 0.
            ALIGN16 float xyz[24]{},rgb[24]{},rot[8]{},yaw[8]{},creation[8]{},sequence[8]{};
            xyz[13]=2;xyz[17]=3;xyz[21]=4;rgb[13]=.25f;rgb[17]=.5f;rgb[21]=.75f;
            rot[5]=.3f;yaw[5]=-.7f;creation[5]=8-age;sequence[5]=atlas==2?257.0f:0.0f;
            info.m_pXYZ=reinterpret_cast<const fltx4*>(xyz);info.m_nXYZStride=3;
            info.m_pRGB=reinterpret_cast<const fltx4*>(rgb);info.m_nRGBStride=3;
            info.m_pRot=reinterpret_cast<const fltx4*>(rot);info.m_nRotStride=1;
            info.m_pYaw=reinterpret_cast<const fltx4*>(yaw);info.m_nYawStride=1;
            info.m_pCreationTimeStamp=reinterpret_cast<const fltx4*>(creation);info.m_nCreationTimeStride=1;
            info.m_pSequenceNumber=reinterpret_cast<const fltx4*>(sequence);info.m_nSequenceStride=1;
            info.m_pParticles=&collection;
            ParticleRenderData_t raw{};raw.m_nIndex=0;raw.m_nAlpha=static_cast<uint8>(alpha);raw.m_flRadius=7;
            emitted=AppendUnsortedParticleSpriteCard(info,5,raw,fps,builder);
        }
        else emitted=AppendParticleSpriteCard(record,info,fps,kind==3,builder);
        builder.End();CHECK(emitted==bool(alpha));CHECK(info.m_nVertexOffset==(alpha?4:0));
        CHECK(mesh.writtenVertices==(alpha?4:0)&&mesh.writtenIndices==(alpha?6:0));
        const auto expected=[&](bool second,int field)
        {
            if(!atlas)return field==16||field%4>=2?1.0f:0.0f;
            const int sequence=kind==4&&atlas==2?257:(second?record.m_nSequenceID1:record.m_nSequenceID);
            const int frame=int(age*(second?128:256)/(fps?(sequence?4:2):1));
            const int sample=sequence?MIN(frame,511):frame&511;
            return float(sequence*10000+sample*32+field);
        };
        if(alpha)
        {
            for(int corner=0;corner<4;++corner)
            {
                const auto &v=mesh.vertices[corner];CHECK(v.position[0]==2&&v.position[1]==3&&v.position[2]==4);
                CHECK(v.color[0]==191&&v.color[1]==128&&v.color[2]==64&&v.color[3]==alpha);
                for(int field=0;field<4;++field){CHECK(v.uv[0][field]==expected(false,field));CHECK(v.uv[1][field]==expected(false,4+field));CHECK(v.uv[4][field]==expected(false,8+field));}
                CHECK(v.uv[2][0]==expected(false,16)&&v.uv[2][1]==.3f&&v.uv[2][2]==7&&v.uv[2][3]==-.7f);
                CHECK(v.uv[3][0]==((corner==1||corner==2)?1:0)&&v.uv[3][1]==(corner>=2?1:0));
                if(kind==1)CHECK(v.uv[5][0]==.1f&&v.uv[5][1]==.2f&&v.uv[5][2]==.3f&&v.uv[5][3]==.4f);
                if(kind==2)CHECK(v.uv[5][0]==.6f&&v.uv[5][1]==.8f&&v.uv[5][2]==0);
                if(kind==3)
                {
                    for(int field=0;field<4;++field){CHECK(v.uv[5][field]==expected(true,field));CHECK(v.uv[6][field]==expected(true,4+field));}
                    CHECK(v.uv[7][0]==expected(true,16)&&v.uv[7][1]==0&&v.uv[7][2]==0&&v.uv[7][3]==0);
                }
                const int dimensions[]={4,4,4,2,4,(kind==0||kind==4)?0:(kind==2?3:4),kind==3?4:0,kind==3?4:0};
                for(int channel=0;channel<8;++channel)for(int field=dimensions[channel];field<4;++field)
                {uint32 bits;std::memcpy(&bits,&v.uv[channel][field],4);CHECK(bits==0xa5a5a5a5u);}
            }
            const int indices[]={11,12,13,11,13,14};for(int i=0;i<6;++i)CHECK(mesh.indices[i]==indices[i]);
        }
        const auto *bytes=reinterpret_cast<const unsigned char*>(mesh.vertices);
        for(size_t i=(alpha?4:0)*sizeof(mesh.vertices[0]);i<sizeof(mesh.vertices);++i)CHECK(bytes[i]==0xa5);
        for(size_t i=alpha?6:0;i<std::size(mesh.indices);++i)CHECK(mesh.indices[i]==0xeeee);
        ++cases;
    }
    CHECK(cases==180);return 0;
}

int TestCameraFacingSpriteMesh()
{
    CSheet sheet;sheet.m_SheetInfo.SetCount(2);
    for(int sequence=0;sequence<2;++sequence)
    {
        auto &info=sheet.m_SheetInfo[sequence];info.m_pSamples=new SheetSequenceSample_t[512]{};
        info.m_nNumFrames=2;info.m_flFrameSpan=sequence?4:2;
        info.m_bSequenceIsCopyOfAnotherSequence=false;info.m_SeqFlags=sequence?SEQ_FLAG_CLAMP:0;
        for(int i=0;i<512;++i){auto &uv=info.m_pSamples[i].m_TextureCoordData[0];uv.m_fLeft_U0=float(i)/512;uv.m_fTop_V0=.2f;uv.m_fRight_U0=.8f;uv.m_fBottom_V0=.9f;}
    }
    int cases=0;
    for(int transform=0;transform<3;++transform)for(float rotation:{0.0f,.7f,-1.2f})for(int alpha:{0,128,255})for(int atlas:{0,1,2})for(bool fps:{false,true})for(float age:{.5f,5.0f})
    {
        matrix3x4_t view(1,0,0,0,0,1,0,0,0,0,1,0);
        if(transform==1)view=matrix3x4_t(0,-1,0,10,1,0,0,-5,0,0,1,8);
        if(transform==2)view=matrix3x4_t(2,0,0,-3,0,.5f,0,7,0,0,-1,12);
        ParticleFullRenderData_Scalar_View record{};record.m_flX=2;record.m_flY=3;record.m_flZ=4;
        record.m_flRadius=3;record.m_flRotation=rotation;record.m_nAlpha=static_cast<uint8>(alpha);
        record.m_nRed=64;record.m_nGreen=128;record.m_nBlue=191;record.m_flAnimationTimeValue=age;record.m_nSequenceID=atlas==2?1:0;
        const auto backup=record;
        TrailQuadMesh mesh;mesh.expectedVertices=4;mesh.expectedIndices=6;
        std::memset(mesh.vertices,0xa5,sizeof(mesh.vertices));std::fill(std::begin(mesh.indices),std::end(mesh.indices),0xeeee);
        CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,4,6);
        CHECK(AppendCameraFacingParticleSprite(record,view,.5f,fps,atlas?&sheet:nullptr,builder,0)==(alpha!=0));
        builder.End();CHECK(mesh.writtenVertices==(alpha?4:0)&&mesh.writtenIndices==(alpha?6:0));
        CHECK(std::memcmp(&record,&backup,sizeof(record))==0);
        if(alpha)
        {
            int sample=int(age*256/(fps?(atlas==2?4:2):1));sample=atlas==2?MIN(sample,511):sample&511;
            const int sx[]={-1,-1,1,1},sy[]={-1,1,1,-1};
            const double sine=std::sin(double(rotation)),cosine=std::cos(double(rotation));
            double center[3];for(int axis=0;axis<3;++axis)center[axis]=view[axis][0]*2+view[axis][1]*3+view[axis][2]*4+view[axis][3];
            for(int corner=0;corner<4;++corner)
            {
                const auto &v=mesh.vertices[corner];
                CHECK(std::fabs(v.position[0]-(center[0]+3*(sx[corner]*cosine-sy[corner]*sine)))<2e-5);
                CHECK(std::fabs(v.position[1]-(center[1]+3*(sx[corner]*sine+sy[corner]*cosine)))<2e-5);
                CHECK(v.position[2]==center[2]);
                CHECK(v.color[0]==191&&v.color[1]==128&&v.color[2]==64&&v.color[3]==alpha);
                CHECK(v.uv[0][0]==(corner<2?(atlas?float(sample)/512:0):(atlas?.8f:1)));
                CHECK(v.uv[0][1]==((corner==0||corner==3)?(atlas?.9f:1):(atlas?.2f:0)));
            }
            const int indices[]={11,12,13,11,13,14};
            for(int i=0;i<6;++i)CHECK(mesh.indices[i]==indices[i]);
        }
        const auto *bytes=reinterpret_cast<const unsigned char*>(mesh.vertices);
        for(size_t i=(alpha?4:0)*sizeof(mesh.vertices[0]);i<sizeof(mesh.vertices);++i)CHECK(bytes[i]==0xa5);
        for(size_t i=alpha?6:0;i<std::size(mesh.indices);++i)CHECK(mesh.indices[i]==0xeeee);
        ++cases;
    }
    // Invalid transformed X and invalid atlas sequence must not emit geometry.
    for(bool invalidX:{false,true})
    {
        ParticleFullRenderData_Scalar_View record{};record.m_nAlpha=255;record.m_nSequenceID=2;
        matrix3x4_t view(1,0,0,0,0,1,0,0,0,0,1,0);
        if(invalidX)record.m_flX=std::numeric_limits<float>::infinity();
        TrailQuadMesh mesh;mesh.expectedVertices=4;mesh.expectedIndices=6;
        CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,4,6);
        CHECK(!AppendCameraFacingParticleSprite(record,view,.1f,false,invalidX?nullptr:&sheet,builder,0));
        builder.End();CHECK(mesh.writtenVertices==0&&mesh.writtenIndices==0);
    }
    CHECK(cases==324);return 0;
}

int TestOrientedSpriteMesh()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("oriented_sprite_fixture");root->SetValue("max_particles",8);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);c.m_flCurTime=2;
        auto &table=c.*Access(CurrentTable{});const auto backup=table;
        alignas(16) float data[7][24]={};const int ids[]={0,4,12,6,8,9,13};
        CSheet sheet;sheet.m_SheetInfo.SetCount(1);auto &sequence=sheet.m_SheetInfo[0];
        sequence.m_pSamples=new SheetSequenceSample_t[512]{};sequence.m_nNumFrames=2;
        sequence.m_bSequenceIsCopyOfAnotherSequence=false;sequence.m_SeqFlags=0;sequence.m_flFrameSpan=1;
        for(int i=0;i<512;++i){auto &uv=sequence.m_pSamples[i].m_TextureCoordData[0];uv.m_fLeft_U0=float(i)/512;uv.m_fTop_V0=.2f;uv.m_fRight_U0=.8f;uv.m_fBottom_V0=.9f;}
        for(bool zAligned:{false,true})for(int basis=0;basis<3;++basis)for(float rotation:{0.0f,.7f,-1.2f})for(bool constant:{false,true})for(bool atlas:{false,true})for(int alpha:{0,128,255})
        {
            const Vector forward=basis==0?Vector(1,0,0):(basis==1?Vector(0,0,1):Vector(.6f,.8f,0));
            const Vector right=basis==0?Vector(0,-1,0):(basis==1?Vector(1,0,0):Vector(0,0,-1));
            const Vector camera=!zAligned||basis==0?Vector(0,0,0):(basis==1?Vector(3,4,0):Vector(0,0,100));
            for(int a=0;a<7;++a){table.m_pAttributes[ids[a]]=data[a];table.m_nFloatStrides[ids[a]]=constant?0:((a==0||a==3)?12:4);}
            for(int i=0;i<8;++i)
            {
                const int offset=(i/4)*12+(i&3);
                data[0][offset]=float(i)*2;data[0][offset+4]=0;data[0][offset+8]=0;
                data[1][i]=rotation;data[3][offset]=.25f;data[3][offset+4]=.5f;data[3][offset+8]=.75f;
                data[4][i]=float(i)*.25f;data[5][i]=0;
            }
            SpriteRenderInfo_t info;info.Init(&c,0,128,0,atlas?&sheet:nullptr);
            TrailQuadMesh mesh;mesh.expectedVertices=20;mesh.expectedIndices=30;
            std::memset(mesh.vertices,0xa5,sizeof(mesh.vertices));std::fill(std::begin(mesh.indices),std::end(mesh.indices),0xeeee);
            CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,20,30);int emitted=0;
            for(int i=0;i<5;++i)
            {
                const int source=constant?(i&3):i;const Vector center(float(source)*2,0,0);
                ParticleRenderData_t record{};record.m_nIndex=i;record.m_flRadius=4;record.m_nAlpha=static_cast<uint8>(alpha);
                const bool visible=alpha!=0&&(center-camera).Length()>=2;
                CHECK((zAligned?AppendZAlignedParticleSprite(info,record,camera,builder):AppendOrientedParticleSprite(info,record,camera,forward,right,builder))==visible);
                if(!visible){CHECK(info.m_nVertexOffset==4*emitted);continue;}
                const int sample=(256-source*32)&511;const double cosine=std::cos(double(rotation)),sine=std::sin(double(rotation));
                const int xsign[]={1,1,-1,-1},ysign[]={-1,1,1,-1};
                for(int corner=0;corner<4;++corner)
                {
                    const auto &vertex=mesh.vertices[4*emitted+corner];
                    const double x=4*(xsign[corner]*cosine-ysign[corner]*sine);
                    const double y=4*(xsign[corner]*sine+ysign[corner]*cosine);
                    if(zAligned)
                    {
                        const int horizontal[]={-1,-1,1,1},vertical[]={-1,1,1,-1};
                        const double h=4*(horizontal[corner]*cosine-vertical[corner]*sine);
                        const double v=4*(horizontal[corner]*sine+vertical[corner]*cosine);
                        const double denominator=std::sqrt(double(camera.x)*camera.x+double(camera.y)*camera.y)+1.1920928955078125e-7;
                        CHECK(std::fabs(vertex.position[0]-(center.x-camera.y/denominator*h))<2e-5);
                        CHECK(std::fabs(vertex.position[1]-(center.y+camera.x/denominator*h))<2e-5);
                        CHECK(std::fabs(vertex.position[2]-(center.z+v))<2e-5);
                    }
                    else for(int axis=0;axis<3;++axis)CHECK(std::fabs(vertex.position[axis]-(center[axis]+forward[axis]*x+right[axis]*y))<2e-5);
                    CHECK(vertex.color[0]==191&&vertex.color[1]==128&&vertex.color[2]==64&&vertex.color[3]==alpha);
                    CHECK(vertex.uv[0][0]==((corner<2)!=zAligned?(atlas?.8f:1):(atlas?float(sample)/512:0)));
                    CHECK(vertex.uv[0][1]==((corner==0||corner==3)?(atlas?.9f:1):(atlas?.2f:0)));
                }
                ++emitted;CHECK(info.m_nVertexOffset==4*emitted);
            }
            builder.End();CHECK(mesh.writtenVertices==4*emitted&&mesh.writtenIndices==6*emitted);
            const int pattern[]={0,1,2,0,2,3};for(int q=0;q<emitted;++q)for(int k=0;k<6;++k)CHECK(mesh.indices[q*6+k]==11+4*q+pattern[k]);
            for(size_t i=6*emitted;i<std::size(mesh.indices);++i)CHECK(mesh.indices[i]==0xeeee);
            const auto *bytes=reinterpret_cast<const unsigned char*>(mesh.vertices);
            for(size_t i=4*emitted*sizeof(mesh.vertices[0]);i<sizeof(mesh.vertices);++i)CHECK(bytes[i]==0xa5);
            ++cases;
        }
        table=backup;
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==216);return 0;
}

class TrailBatchMesh final : public WireframeTestMesh
{
public:
    struct Cached final : ICachedPerFrameMeshData
    {std::vector<Vertex> data;int frees=0;void Free() override {++frees;}};
    Cached cached[32];int captures=0,restores=0;
    std::vector<Vertex> current;
    std::vector<std::vector<Vertex>> rendered;
    ICachedPerFrameMeshData *GetCachedPerFrameMeshData() override
    {if(captures>=32)std::abort();cached[captures].data=current;return &cached[captures++];}
    void ReconstructFromCachedPerFrameMeshData(ICachedPerFrameMeshData *p) override
    {auto *c=static_cast<Cached *>(p);if(c->frees)std::abort();current=c->data;++restores;}
    void DrawModulated(const Vector4D &modulation,int first=-1,int count=0) override
    {WireframeTestMesh::DrawModulated(modulation,first,count);rendered.push_back(current);}
    std::vector<std::vector<Vertex>> batches;
    std::vector<int> reservations;
    void LockMesh(int v,int i,MeshDesc_t &desc,MeshBuffersAllocationSettings_t *) override
    {if(v>136||i>448)std::abort();expectedVertices=v;expectedIndices=i;Fill(desc);desc.m_nFirstVertex=13;reservations.push_back(v);}
    void UnlockMesh(int v,int i,MeshDesc_t &) override
    {
        if(v>expectedVertices||i!=v/4*6)std::abort();
        const int pattern[]={0,1,2,0,2,3};
        for(int q=0;q<v/4;++q)for(int k=0;k<6;++k)if(indices[q*6+k]!=13+4*q+pattern[k])std::abort();
        batches.emplace_back(vertices,vertices+v);current=batches.back();++unlocks;
    }
};
class CameraSpriteContext final : public TestRenderContext
{
public:
    void GetWorldSpaceCameraPosition(Vector *position) override {*position=Vector(0,0,100);}
    TrailBatchMesh mesh;IMaterial *bound=nullptr;int budget=1,requests=0;
    VMatrix view,original,clip;std::vector<VMatrix> stack;std::vector<int> events;
    bool clipping=false;MaterialMatrixMode_t mode=MATERIAL_PROJECTION;
    CameraSpriteContext(){view.Identity();original=view;}
    void Bind(IMaterial *m,void *proxy) override {if(proxy)std::abort();bound=m;}
    int GetMaxVerticesToRender(IMaterial *m) override {if(m!=bound)std::abort();return 4*budget;}
    int GetMaxIndicesToRender() override {return 6*budget;}
    void GetMatrix(MaterialMatrixMode_t m,VMatrix *out) override {if(m!=MATERIAL_VIEW)std::abort();*out=view;events.push_back(1);}
    void EnableUserClipTransformOverride(bool value) override {clipping=value;events.push_back(value?2:8);}
    void UserClipTransform(const VMatrix &m) override {clip=m;events.push_back(3);}
    void MatrixMode(MaterialMatrixMode_t m) override {if(m!=MATERIAL_VIEW)std::abort();mode=m;events.push_back(4);}
    void PushMatrix() override {if(mode!=MATERIAL_VIEW)std::abort();stack.push_back(view);events.push_back(5);}
    void LoadIdentity() override {if(stack.size()!=1)std::abort();view.Identity();events.push_back(6);}
    void PopMatrix() override {if(mode!=MATERIAL_VIEW||stack.size()!=1)std::abort();view=stack.back();stack.pop_back();events.push_back(9);}
    IMesh *GetDynamicMesh(bool buffered,IMesh *v,IMesh *i,IMaterial *m) override
    {
        VMatrix identity;identity.Identity();
        if(!buffered||v||i||m||!clipping||stack.size()!=1||std::memcmp(&view,&identity,sizeof(view))||std::memcmp(&clip,&original,sizeof(clip)))std::abort();
        ++requests;events.push_back(7);return &mesh;
    }
};

int TestCameraSpriteBatches()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("camera_sprite_batches_fixture");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    for(int attribute:{0,1,4,6,8,9})definition->*Access(SimUpdated{})|=1u<<attribute;
    int cases=0;
    {
    Collection collection;(collection.*Access(Init{}))(definition,0,37);collection.m_flCurTime=2;
    for(bool lifetime:{false,true})for(int count:{0,1,5,9})for(int budget:{1,3,12})for(int visibility:{0,1,2})for(bool transformed:{false,true})
    {
        collection.SetNActiveParticles(count);
        std::vector<ParticleFullRenderData_Scalar_View> records(count);
        std::vector<const ParticleFullRenderData_Scalar_View*> pointers(count);
        std::vector<ParticleRenderData_t> ordinary(count);
        for(int i=0;i<count;++i)
        {
            auto &r=records[i];r.m_flX=float(i)*10;r.m_flY=2;r.m_flZ=3;r.m_flRadius=2;
            r.m_nRed=64;r.m_nGreen=128;r.m_nBlue=191;r.m_nAlpha=visibility==2||(visibility==1&&i%2)?0:255;
            pointers[count-1-i]=&r;
            auto &raw=ordinary[count-1-i];raw.m_nIndex=i;raw.m_flRadius=r.m_flRadius;raw.m_nAlpha=r.m_nAlpha;
            float *p=collection.GetFloatAttributePtrForWrite(0,i);p[0]=r.m_flX;p[4]=r.m_flY;p[8]=r.m_flZ;
            p=collection.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
            *collection.GetFloatAttributePtrForWrite(4,i)=0;
        }
        CameraSpriteContext context;context.budget=budget;
        if(transformed)context.view=VMatrix(matrix3x4_t(0,-1,0,8,1,0,0,-5,0,0,1,7));
        context.original=context.view;RopeRendererMaterial material;const Vector4D modulation(.2f,.4f,.6f,.8f);
        if(lifetime)
        {CHECK(DrawLifetimeCameraFacingParticleSpriteBatches(&collection,count?ordinary.data()+count:nullptr,count,&material,&context,modulation));}
        else
        {CHECK(DrawCameraFacingParticleSpriteBatches(count?pointers.data()+count:nullptr,count,.1f,false,nullptr,&material,&context,modulation));}
        CHECK(context.requests==(count+budget-1)/budget&&context.mesh.modulatedDraws==context.requests);
        CHECK(context.stack.empty()&&!context.clipping&&std::memcmp(&context.view,&context.original,sizeof(VMatrix))==0);
        std::vector<int> events;
        if(count){events={1,2,3,4,5,6};for(int i=0;i<context.requests;++i)events.push_back(7);events.insert(events.end(),{8,4,9});}
        CHECK(context.events==events);
        if(count)CHECK(context.bound==&material&&context.mesh.modulation==modulation&&context.mode==MATERIAL_VIEW);
        int visited=0;
        for(size_t batch=0;batch<context.mesh.batches.size();++batch)
        {
            const int limit=MIN(count,visited+budget);CHECK(context.mesh.reservations[batch]==4*(limit-visited));
            const auto &output=context.mesh.batches[batch];int emitted=0;
            for(;visited<limit;++visited)
            {
                const auto &r=records[visited];if(!r.m_nAlpha)continue;
                const float x=transformed?6:r.m_flX,y=transformed?r.m_flX-5:2,z=transformed?10:3;
                const int sx[]={-1,-1,1,1},sy[]={-1,1,1,-1};
                for(int corner=0;corner<4;++corner)
                {
                    const auto &v=output[4*emitted+corner];CHECK(v.position[0]==x+2*sx[corner]&&v.position[1]==y+2*sy[corner]&&v.position[2]==z);
                    CHECK(v.color[0]==191&&v.color[1]==128&&v.color[2]==64&&v.color[3]==255);
                }
                ++emitted;
            }
            CHECK(int(output.size())==4*emitted);
        }
        CHECK(visited==count);++cases;
    }
    CameraSpriteContext context;context.budget=0;RopeRendererMaterial material;
    ParticleFullRenderData_Scalar_View record{};const auto *pointer=&record;
    CHECK(!DrawCameraFacingParticleSpriteBatches(&pointer+1,1,.1f,false,nullptr,&material,&context,Vector4D(1,1,1,1)));
    CHECK(context.requests==0&&context.events.empty()&&context.stack.empty()&&!context.clipping);
    ParticleRenderData_t raw{};
    CHECK(!DrawLifetimeCameraFacingParticleSpriteBatches(&collection,&raw+1,1,&material,&context,Vector4D(1,1,1,1)));
    CHECK(context.requests==0&&context.events.empty()&&context.stack.empty()&&!context.clipping);
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==144);return 0;
}

class TrailBatchContext : public TestRenderContext
{
public:
    TrailBatchMesh mesh;IMaterial *bound=nullptr;int budget=1,requests=0;
    Vector camera{0,0,100};
    void Bind(IMaterial *m,void *proxy) override {if(proxy)std::abort();bound=m;}
    void GetWorldSpaceCameraPosition(Vector *p) override {*p=camera;}
    int GetMaxVerticesToRender(IMaterial *m) override {if(m!=bound)std::abort();return 4*budget;}
    int GetMaxIndicesToRender() override {return 6*budget;}
    IMesh *GetDynamicMesh(bool buffered,IMesh *v,IMesh *i,IMaterial *m) override
    {if(!buffered||v||i||m)std::abort();++requests;return &mesh;}
};
class SpriteCardBatchContext final : public TrailBatchContext
{
public:
    int modeCalls=0;std::vector<VMatrix> bounds;
    void MatrixMode(MaterialMatrixMode_t mode) override {if(mode!=MATERIAL_MATRIX_UNUSED0)std::abort();++modeCalls;}
    void LoadMatrix(const VMatrix &matrix) override {if(modeCalls!=int(bounds.size())+1)std::abort();bounds.push_back(matrix);}
};

int TestSpriteCardBatches()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sprite_card_batches_fixture");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    for(int attribute:{0,3,4,6,7,8,9,12,13,16,21,22,23})definition->*Access(SimUpdated{})|=1u<<attribute;
    definition->m_bShouldSort=false;int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.m_flCurTime=2;c.m_fl4CurTime=ReplicateX4(2);
        for(int mode=0;mode<4;++mode)for(int count:{0,1,5,9})for(int budget:{1,3,12})for(int visibility:{0,1,2})
        {
            c.SetNActiveParticles(count);c.SetTestBounds(Vector(-1,-2,-3),Vector(10,20,30));
            for(int i=0;i<count;++i)
            {
                for(int attribute:{0,6,21,22})
                {
                    float *p=c.GetFloatAttributePtrForWrite(attribute,i);
                    if(attribute==0){p[0]=float(i)*10;p[4]=2;p[8]=3;}
                    else {p[0]=.25f;p[4]=.5f;p[8]=.75f;}
                }
                *c.GetFloatAttributePtrForWrite(3,i)=2;*c.GetFloatAttributePtrForWrite(4,i)=.3f;*c.GetFloatAttributePtrForWrite(12,i)=-.7f;
                *c.GetFloatAttributePtrForWrite(7,i)=visibility==2||(visibility==1&&i%2)?0:1;
                *c.GetFloatAttributePtrForWrite(16,i)=1;*c.GetFloatAttributePtrForWrite(23,i)=.4f;
                for(int attribute:{8,9,13})*c.GetFloatAttributePtrForWrite(attribute,i)=0;
            }
            SpriteCardBatchContext context;context.budget=budget;RopeRendererMaterial material;material.card=true;
            CParticleVisibilityData visible{};const Vector4D modulation(.1f,.2f,.3f,.4f);
            const auto draw=[&](CCachedParticleBatches *cache,const Vector4D &color)
            {return DrawParticleSpriteCardBatches(&c,static_cast<ParticleSpriteCardMode>(mode),&visible,.1f,.2f,false,&material,&context,color,cache);};
            CHECK(draw(nullptr,modulation));const int batchCount=(count+budget-1)/budget;
            CHECK(context.requests==batchCount&&context.mesh.modulatedDraws==batchCount&&context.modeCalls==batchCount);
            int remaining=count;
            for(size_t batch=0;batch<context.mesh.batches.size();++batch)
            {
                const int visited=MIN(remaining,budget);CHECK(context.mesh.reservations[batch]==visited*4);int emitted=0;
                const auto &out=context.mesh.batches[batch];
                for(int j=0;j<visited;++j)
                {
                    const int source=--remaining;if(visibility==2||(visibility==1&&source%2))continue;
                    for(int corner=0;corner<4;++corner)
                    {
                        const auto &v=out[4*emitted+corner];CHECK(v.position[0]==source*10&&v.position[1]==2&&v.position[2]==3);
                        CHECK(v.color[0]==191&&v.color[1]==128&&v.color[2]==64&&v.color[3]==255);
                        CHECK(v.uv[2][0]==1&&v.uv[2][1]==.3f&&v.uv[2][2]==2&&v.uv[2][3]==-.7f);
                        if(mode==1)CHECK(v.uv[5][0]==0&&v.uv[5][2]==1&&v.uv[7][0]==1);
                        if(mode==2)CHECK(v.uv[5][0]==.25f&&v.uv[5][1]==.5f&&v.uv[5][2]==.75f&&v.uv[5][3]==.4f);
                        if(mode==3)CHECK(v.uv[5][0]==.25f&&v.uv[5][1]==.5f&&v.uv[5][2]==.75f);
                    }
                    ++emitted;
                }
                CHECK(out.size()==size_t(4*emitted));
            }
            CHECK(remaining==0);
            if(count)
            {
                const auto expected=context.mesh.rendered;const int cachedCount=MIN(batchCount,MAX_CACHED_PARTICLE_BATCHES);
                {
                    CCachedParticleBatches cache;CHECK(draw(&cache,modulation));CHECK(context.mesh.captures==cachedCount);
                    const int locks=context.mesh.unlocks;const Vector4D other(.8f,.6f,.4f,.2f);
                    c.SetTestBounds(Vector(-4,-5,-6),Vector(40,50,60));
                    CHECK(draw(&cache,other));CHECK(context.mesh.restores==cachedCount&&context.mesh.unlocks==locks+batchCount-cachedCount);
                    CHECK(context.mesh.modulation==other);
                    const int missing=cachedCount/2;cache.GetCachedBatch(missing)->Free();cache.SetCachedBatch(missing,nullptr);
                    CHECK(draw(&cache,modulation));CHECK(context.mesh.captures==cachedCount+1);
                    for(int run=1;run<4;++run)for(int batch=0;batch<batchCount;++batch)
                    {
                        const auto &out=context.mesh.rendered[run*batchCount+batch];CHECK(out.size()==expected[batch].size());
                        if(!out.empty())CHECK(std::memcmp(out.data(),expected[batch].data(),out.size()*sizeof(out[0]))==0);
                    }
                }
                for(int i=0;i<context.mesh.captures;++i)CHECK(context.mesh.cached[i].frees==1);
            }
            CHECK(context.bounds.size()==size_t(context.requests));
            for(size_t i=0;i<context.bounds.size();++i)
            {
                const auto &m=context.bounds[i];const bool moved=int(i)>=batchCount*2;
                const float expected[2][3]={{moved?-4.0f:-1.0f,moved?-5.0f:-2.0f,moved?-6.0f:-3.0f},{moved?40.0f:10.0f,moved?50.0f:20.0f,moved?60.0f:30.0f}};
                for(int row=0;row<4;++row)for(int column=0;column<4;++column)CHECK(m[row][column]==(row<2&&column<3?expected[row][column]:0));
            }
            context.budget=0;const int requests=context.requests;CHECK(draw(nullptr,modulation)==(count==0));CHECK(context.requests==requests);
            ++cases;
        }
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==144);return 0;
}

int TestOrientedSpriteBatches()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sprite_batches_fixture");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    definition->*Access(SimUpdated{})|=1|16|64|256|512;definition->MarkReadsControlPoint(1);int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.m_flCurTime=2;
        c.SetControlPointOrientation(0,Vector(0,0,1),Vector(1,0,0),Vector(0,1,0));
        c.SetControlPointOrientation(1,Vector(0,1,0),Vector(0,0,1),Vector(1,0,0));
        for(bool zAligned:{false,true})for(int count:{0,1,5,9})for(int budget:{1,3,12})for(int cp:{-1,0,1})for(int visibility:{0,1,2})
        {
            c.SetNActiveParticles(count);std::vector<ParticleRenderData_t> records(count);
            for(int i=0;i<count;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i)*10;p[4]=0;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
                *c.GetFloatAttributePtrForWrite(4,i)=0;*c.GetFloatAttributePtrForWrite(8,i)=0;*c.GetFloatAttributePtrForWrite(9,i)=0;
                records[i].m_nIndex=count-1-i;records[i].m_flRadius=2;
                records[i].m_nAlpha=visibility==2||(visibility==1&&i%2)?0:255;
            }
            TrailBatchContext context;context.budget=budget;RopeRendererMaterial material;material.card=false;
            if(zAligned)context.camera.Init(3,4,100);
            const Vector4D modulation(.1f,.2f,.3f,.4f);
            CHECK(zAligned?DrawZAlignedParticleSpriteBatches(&c,count?records.data()+count:nullptr,count,.1f,nullptr,&material,&context,modulation):
                DrawOrientedParticleSpriteBatches(&c,count?records.data()+count:nullptr,count,cp,.1f,nullptr,&material,&context,modulation));
            CHECK(context.requests==(count+budget-1)/budget&&context.mesh.modulatedDraws==context.requests);
            if(count)CHECK(context.bound==&material&&context.mesh.modulation==modulation);
            int remaining=count;
            const Vector forward=cp<0?Vector(1,0,0):(cp==0?Vector(0,0,1):Vector(0,1,0));
            const Vector right=cp<0?Vector(0,-1,0):(cp==0?Vector(1,0,0):Vector(0,0,1));
            const int sx[]={1,1,-1,-1},sy[]={-1,1,1,-1};
            for(size_t batch=0;batch<context.mesh.batches.size();++batch)
            {
                const int visited=MIN(remaining,budget);CHECK(context.mesh.reservations[batch]==visited*4);
                const auto &output=context.mesh.batches[batch];int emitted=0;
                for(int i=0;i<visited;++i)
                {
                    const auto &record=records[--remaining];if(!record.m_nAlpha)continue;
                    for(int corner=0;corner<4;++corner)
                    {
                        const Vector expected=Vector(float(record.m_nIndex)*10,0,0)+2*(sx[corner]*forward+sy[corner]*right);
                        const auto &vertex=output[4*emitted+corner];
                        if(zAligned)
                        {
                            const int horizontal[]={-1,-1,1,1},vertical[]={-1,1,1,-1};
                            CHECK(std::fabs(vertex.position[0]-(float(record.m_nIndex)*10-1.6f*horizontal[corner]))<2e-5);
                            CHECK(std::fabs(vertex.position[1]-1.2f*horizontal[corner])<2e-5);
                            CHECK(vertex.position[2]==2*vertical[corner]);
                        }
                        else CHECK(std::memcmp(vertex.position,expected.Base(),12)==0);
                        CHECK(vertex.color[0]==191&&vertex.color[1]==128&&vertex.color[2]==64&&vertex.color[3]==255);
                    }
                    ++emitted;
                }
                CHECK(int(output.size())==emitted*4);
            }
            CHECK(remaining==0);++cases;
        }
        TrailBatchContext context;context.budget=0;RopeRendererMaterial material;
        ParticleRenderData_t record{};CHECK(!DrawOrientedParticleSpriteBatches(&c,&record+1,1,-1,.1f,nullptr,&material,&context,Vector4D(1,1,1,1)));
        CHECK(context.requests==0);
        CHECK(!DrawZAlignedParticleSpriteBatches(&c,&record+1,1,.1f,nullptr,&material,&context,Vector4D(1,1,1,1)));
        CHECK(context.requests==0);
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==216);return 0;
}

int TestTrailBatches()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("trail_batches_fixture");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    definition->*Access(SimUpdated{})|=1|4|64|256|512|1024;int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.m_flCurTime=2;c.m_flDt=1;
        {
            auto *savedMaterials=g_pMaterialSystem;RopeCacheMaterialSystem service;g_pMaterialSystem=&service;
            int gateCases=0;
            for(int mode:{0,1,2})for(bool sorted:{false,true})for(bool card:{false,true})for(bool visibility:{false,true})
            {
                service.mode=static_cast<MaterialThreadMode_t>(mode);definition->m_bShouldSort=sorted;
                CHECK(bool(SelectParticleTrailCache(&c,card,visibility))==(mode!=0&&!sorted&&card&&!visibility));++gateCases;
            }
            CHECK(gateCases==24);definition->m_bShouldSort=false;g_pMaterialSystem=savedMaterials;
        }
        for(int count:{0,1,5,9})for(int budget:{1,3,12})for(bool card:{false,true})for(int visibility:{0,1,2})
        {
            c.SetNActiveParticles(count);std::vector<ParticleRenderData_t> records(count);
            for(int i=0;i<count;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i);p[4]=0;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(2,i);p[0]=float(i);p[4]=5;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
                *c.GetFloatAttributePtrForWrite(8,i)=0;*c.GetFloatAttributePtrForWrite(10,i)=1;
                // Deliberately permute the render-list indices, then verify
                // traversal independently from the physical particle order.
                records[i].m_nIndex=count-1-i;records[i].m_flRadius=2;
                records[i].m_nAlpha=visibility==2 || (visibility==1&&i%2)?0:255;
            }
            TrailBatchContext context;context.budget=budget;RopeRendererMaterial material;material.card=card;
            const ParticleTrailGeometrySettings settings={0,0,2000,true};const Vector4D modulation(.1f,.2f,.3f,.4f);
            CHECK(DrawParticleTrailBatches(settings,&c,count?records.data()+count:nullptr,count,.1f,false,nullptr,Vector4D(1,1,1,1),&material,&context,modulation));
            CHECK(context.requests==(count+budget-1)/budget && context.mesh.modulatedDraws==context.requests);
            int remaining=count;
            for(size_t batch=0;batch<context.mesh.batches.size();++batch)
            {
                const int visited=MIN(remaining,budget);CHECK(context.mesh.reservations[batch]==visited*4);
                const auto &output=context.mesh.batches[batch];int emitted=0;
                for(int i=0;i<visited;++i)
                {
                    const auto &record=records[--remaining];if(!record.m_nAlpha)continue;
                    const auto &v=output[emitted*4];
                    if(card)CHECK(v.uv[1][0]==float(record.m_nIndex));
                    else CHECK(std::fabs((output[emitted*4].position[0]+output[emitted*4+1].position[0])*.5f-record.m_nIndex)<1e-6);
                    CHECK(v.color[3]==255);++emitted;
                }
                CHECK(output.size()==size_t(4*emitted));
            }
            CHECK(remaining==0);if(count)CHECK(context.mesh.modulation==modulation);
            if(card && count)
            {
                const int batchCount=context.requests,cachedCount=MIN(batchCount,MAX_CACHED_PARTICLE_BATCHES);
                const auto expected=context.mesh.rendered;
                {
                    CCachedParticleBatches cache;
                    CHECK(DrawParticleTrailBatches(settings,&c,records.data()+count,count,.1f,false,nullptr,Vector4D(1,1,1,1),&material,&context,modulation,&cache));
                    CHECK(context.mesh.captures==cachedCount&&cache.GetCachedRenderListCount()==count);
                    const int locks=context.mesh.unlocks;
                    const Vector4D other(.8f,.6f,.4f,.2f);
                    CHECK(DrawParticleTrailBatches(settings,&c,records.data()+count,count,.1f,false,nullptr,Vector4D(1,1,1,1),&material,&context,other,&cache));
                    CHECK(context.mesh.restores==cachedCount&&context.mesh.unlocks==locks+batchCount-cachedCount);
                    CHECK(context.mesh.modulation==other);
                    const int missing=cachedCount/2;cache.GetCachedBatch(missing)->Free();cache.SetCachedBatch(missing,nullptr);
                    CHECK(DrawParticleTrailBatches(settings,&c,records.data()+count,count,.1f,false,nullptr,Vector4D(1,1,1,1),&material,&context,modulation,&cache));
                    CHECK(context.mesh.captures==cachedCount+1);
                    CHECK(context.mesh.rendered.size()==size_t(batchCount*4));
                    for(int run=1;run<4;++run)for(int batch=0;batch<batchCount;++batch)
                    {
                        const auto &actual=context.mesh.rendered[run*batchCount+batch];const auto &reference=expected[batch];
                        CHECK(actual.size()==reference.size());
                        if(!actual.empty())CHECK(std::memcmp(actual.data(),reference.data(),actual.size()*sizeof(actual[0]))==0);
                    }
                }
                for(int i=0;i<context.mesh.captures;++i)CHECK(context.mesh.cached[i].frees==1);
            }
            context.budget=0;const int before=context.requests;
            CHECK(DrawParticleTrailBatches(settings,&c,count?records.data()+count:nullptr,count,.1f,false,nullptr,Vector4D(1,1,1,1),&material,&context,modulation)==(count==0));
            CHECK(context.requests==before);++cases;
        }
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==72);return 0;
}

class SpriteRendererVariable final : public TestIMaterialVar
{
public:
    int integerWrites=0,matrixWrites=0,value=0;VMatrix matrix;
    void SetIntValue(int v) override {value=v;++integerWrites;}
    void SetMatrixValue(const VMatrix &v) override {matrix=v;++matrixWrites;}
};
class SpriteRendererMaterial final : public TestIMaterial
{
public:
    bool card=false,variables=false;
    SpriteRendererVariable outline,orientation,matrix;
    bool IsSpriteCard() override {return card;}
    IMaterialVar *FindVarFast(const char *name,unsigned int *token) override
    {
        if(std::strcmp(name,"$perparticleoutline")&&std::strcmp(name,"$orientation")&&std::strcmp(name,"$orientationMatrix"))std::abort();
        if(variables)
        {
            if(!std::strcmp(name,"$perparticleoutline")){*token=101;return &outline;}
            if(!std::strcmp(name,"$orientation")){*token=102;return &orientation;}
            *token=103;return &matrix;
        }
        return nullptr;
    }
};

int TestNormalOffsetInitializer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleNormalOffsetInitializer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(bool local:{false,true})for(bool normalize:{false,true})for(int seed:{0,37})for(int first:{0,2})for(int count:{0,1,5})for(bool zero:{false,true})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("normal_offset_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Normal Modify Offset Random");entry->SetValue("control_point_number",100);
        const Vector low=zero?Vector(0,0,0):Vector(-1,2,-3),high=zero?Vector(0,0,0):Vector(4,-2,6);
        entry->SetValue("offset min",low);entry->SetValue("offset max",high);
        entry->SetValue("offset in local space 0/1",local);entry->SetValue("normalize output 0/1",normalize);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Initializers.Count()==1);
        auto *op=definition->m_Initializers[0];CHECK(op->GetReadAttributes()==0x200000&&op->GetWrittenAttributes()==0x200100);
        CHECK(op->GetReadControlPointMask()==(uint64(1)<<63)&&op->InitMultipleOverride());
        definition->*Access(SimUpdated{})|=(1u<<8)|(1u<<21);
        {
            Collection c;(c.*Access(Init{}))(definition,0,seed);c.SetNActiveParticles(8);c.m_flCurTime=2;c.m_flDt=.5f;
            c.SetControlPoint(63,Vector(100,200,300));auto &cp=c.ControlPoint(63);
            cp.m_ForwardVector=Vector(0,0,1);cp.m_RightVector=Vector(0,1,0);cp.m_UpVector=Vector(1,0,0);
            for(int i=0;i<8;++i)
            {float *p=c.GetFloatAttributePtrForWrite(21,i);p[0]=zero?0:float(i+1);p[4]=zero?0:float(i+2);p[8]=zero?0:float(i+3);*c.GetFloatAttributePtrForWrite(8,i)=float(i)-3;}
            c.*Access(RandomQueries{})=17;op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            CHECK((c.*Access(RandomQueries{}))==17+3*count);
            for(int i=0;i<8;++i)
            {
                Vector expected=zero?Vector(0,0,0):Vector(float(i+1),float(i+2),float(i+3));
                if(i>=first&&i<first+count)
                {
                    Vector offset;for(int a=0;a<3;++a)offset[a]=low[a]+(high[a]-low[a])*s_pRandomFloats[(2*(c.*Access(Seed{}))+17+3*(i-first)+a)&RANDOM_FLOAT_MASK];
                    if(local)offset=Vector(offset.z,-offset.y,offset.x);expected+=offset;
                    if(normalize)
                    {const double length=std::sqrt(double(expected.x)*expected.x+double(expected.y)*expected.y+double(expected.z)*expected.z);expected*=float(1.0/(length+FLT_EPSILON));}
                }
                const float *p=c.GetFloatAttributePtr(21,i);for(int a=0;a<3;++a)CHECK(std::fabs(p[a*4]-expected[a])<2e-6f);
                CHECK(*c.GetFloatAttributePtr(8,i)==float(i)-3);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==96);return 0;
}

int TestNormalAlignInitializer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleNormalAlignInitializer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int requested:{-3,0,63,100})for(int first:{0,2})for(int count:{0,1,5})for(int direction:{0,1,2})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("normal_align_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Normal Align to CP");entry->SetValue("control_point_number",requested);
        root->AddAttribute("initializers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Initializers.Count()==1);
        auto *op=definition->m_Initializers[0];const int point=MAX(0,MIN(63,requested));
        CHECK(op->GetReadAttributes()==0&&op->GetWrittenAttributes()==0x200000&&op->GetRequiredContextBytes()==0);
        CHECK(op->GetReadControlPointMask()==(uint64(1)<<point));definition->*Access(SimUpdated{})|=(1u<<8)|(1u<<21);
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(8);c.m_flCurTime=2;c.m_flDt=.5f;
            c.SetControlPoint(point,Vector(10,20,30));auto &cp=c.ControlPoint(point);
            const Vector forward=direction==0?Vector(2,3,4):direction==1?Vector(0,0,0):Vector(-4,2,-3);
            cp.m_ForwardVector=forward;cp.m_RightVector=Vector(5,6,7);cp.m_UpVector=Vector(8,9,10);
            for(int i=0;i<8;++i)
            {float *p=c.GetFloatAttributePtrForWrite(21,i);p[0]=11;p[4]=12;p[8]=13;*c.GetFloatAttributePtrForWrite(8,i)=float(i)-3;}
            op->InitNewParticlesScalar(&c,first,count,0,nullptr);
            for(int i=0;i<8;++i)
            {
                const float *p=c.GetFloatAttributePtr(21,i);const Vector expected=i>=first&&i<first+count?forward:Vector(11,12,13);
                CHECK(p[0]==expected.x&&p[4]==expected.y&&p[8]==expected.z);
            }
            cp.m_ForwardVector=Vector(7,8,9);op->InitNewParticlesScalar(&c,first,count,~0,nullptr);
            for(int i=first;i<first+count;++i){const float *p=c.GetFloatAttributePtr(21,i);CHECK(p[0]==7&&p[4]==8&&p[8]==9);}
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==72);return 0;
}

int TestNormalLockOperator()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleNormalLockOperator(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    for(int requested:{-3,0,63,100})for(int count:{0,1,5})for(float step:{0.0f,.5f,1.0f})for(float strength:{0.0f,1.0f})
    {
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("normal_lock_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","Normal Lock to Control Point");entry->SetValue("control_point_number",requested);
        root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);CHECK(definition->m_Operators.Count()==1);
        auto *op=definition->m_Operators[0];const int point=MAX(0,MIN(63,requested));
        CHECK(op->GetReadAttributes()==0x100&&op->GetWrittenAttributes()==0x200000&&op->GetRequiredContextBytes()==48);
        CHECK(op->GetReadControlPointMask()==(uint64(1)<<point));definition->*Access(SimUpdated{})|=1u<<8;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(count);c.m_flCurTime=2;c.m_flDt=step;
            c.SetControlPoint(point,Vector(10,20,30));auto &cp=c.ControlPoint(point);
            cp.m_ForwardVector=Vector(1,0,0);cp.m_RightVector=Vector(0,-1,0);cp.m_UpVector=Vector(0,0,1);
            matrix3x4_t context;op->InitializeContextData(&c,&context);
            CHECK(context[0][0]==1&&context[1][1]==1&&context[2][2]==1);
            for(int i=0;i<8;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(21,i);p[0]=2;p[4]=3;p[8]=4;
                const float ages[]={1,.25f,-.25f};*c.GetFloatAttributePtrForWrite(8,i)=2-ages[i%3];
            }
            cp.m_ForwardVector=Vector(0,1,0);cp.m_RightVector=Vector(1,0,0);cp.m_UpVector=Vector(0,0,1);
            op->Operate(&c,strength,&context);
            CHECK(context[0][0]==0&&context[1][0]==1&&context[0][1]==-1&&context[2][2]==1);
            for(int i=0;i<8;++i)
            {
                const float *p=c.GetFloatAttributePtr(21,i);
                if(i>=count){CHECK(p[0]==2&&p[4]==3&&p[8]==4);continue;}
                if(step==0)
                {
                    if(i%3==2)CHECK(std::isinf(p[0])&&p[0]>0&&std::isinf(p[4])&&p[4]>0);
                    else CHECK(std::isnan(p[0])&&std::isnan(p[4]));
                    CHECK(std::isnan(p[8]));continue;
                }
                const float ages[]={1,.25f,-.25f};const float weight=MIN(step,ages[i%3])/step;
                CHECK(p[0]==2-5*weight&&p[4]==3-weight&&p[8]==4);
            }
            if(step>0)
            {
                op->Operate(&c,strength,&context);
                for(int i=0;i<count;++i){const float *p=c.GetFloatAttributePtr(21,i);const float ages[]={1,.25f,-.25f};const float weight=MIN(step,ages[i%3])/step;CHECK(p[0]==2-5*weight&&p[4]==3-weight&&p[8]==4);}
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pParticleSystemMgr=saved;CHECK(cases==72);return 0;
}

int TestSpriteRenderer()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleSpriteRenderer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    auto *savedMaterials=g_pMaterialSystem;RopeCacheMaterialSystem service;g_pMaterialSystem=&service;
    int cases=0;
    for(bool card:{false,true})for(int orientation:{0,1,2,3})for(bool lifetime:{false,true})
    {
        SpriteRendererMaterial material;material.card=card;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sprite_renderer_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_animated_sprites");
        entry->SetValue("orientation_type",orientation);entry->SetValue("animation_fit_lifetime",lifetime);
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Renderers.Count()==1);auto *op=definition->m_Renderers[0];
        CHECK(op->GetReadAttributes()==0x23db&&op->GetWrittenAttributes()==0&&op->GetRequiredContextBytes()==28);
        CHECK(op->GetReadControlPointMask()==0);
        for(int attribute:{0,1,3,4,6,7,8,9,12,13,16,21})definition->*Access(SimUpdated{})|=1u<<attribute;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);c.m_flCurTime=2;c.m_fl4CurTime=ReplicateX4(2);
            c.SetTestBounds(Vector(-1,-1,-1),Vector(10,10,10));c.SetControlPoint(0,Vector(7,8,9));
            auto &cp=c.ControlPoint(0);cp.m_ForwardVector=Vector(2,3,4);cp.m_RightVector=Vector(5,6,7);cp.m_UpVector=Vector(8,9,10);
            matrix3x4_t matrix;VMatrix full;c.GetControlPointTransformAtCurrentTime(0,&matrix);c.GetControlPointTransformAtCurrentTime(0,&full);
            for(int row=0;row<3;++row)
            {CHECK(matrix[row][0]==row+2&&matrix[row][1]==-row-5&&matrix[row][2]==row+8&&matrix[row][3]==row+7);for(int col=0;col<4;++col)CHECK(full[row][col]==matrix[row][col]);}
            CHECK(full[3][0]==0&&full[3][1]==0&&full[3][2]==0&&full[3][3]==1);
            (definition->*Access(DefinitionMaterial{})).Init(&material);definition->m_bIsPrecached=true;
            for(int i=0;i<5;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i)*10;p[4]=2;p[8]=3;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
                *c.GetFloatAttributePtrForWrite(3,i)=2;*c.GetFloatAttributePtrForWrite(7,i)=1;
                *c.GetFloatAttributePtrForWrite(16,i)=1;*c.GetFloatAttributePtrForWrite(1,i)=4;
            }
            const Vector4D modulation(.2f,.4f,.6f,.8f);
            if(card)
            {SpriteCardBatchContext context;context.budget=3;op->Render(&context,&c,modulation,c.GetRendererContext(0),0);CHECK(context.requests==2&&context.mesh.modulatedDraws==2);}
            else if(orientation==0)
            {CameraSpriteContext context;context.budget=3;context.original=context.view;op->Render(&context,&c,modulation,c.GetRendererContext(0),0);CHECK(context.requests==2&&context.mesh.modulatedDraws==2);}
            else
            {TrailBatchContext context;context.budget=3;op->Render(&context,&c,modulation,c.GetRendererContext(0),0);CHECK(context.requests==(orientation==3?0:2));}
            TrailBatchContext context;TrailQuadMesh mesh;mesh.expectedVertices=8;mesh.expectedIndices=12;
            CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,8,12);
            op->RenderUnsorted(&c,c.GetRendererContext(0),&context,builder,4,1,2);builder.End();
            const bool emits=card||orientation==1||orientation==2;
            CHECK(mesh.writtenVertices==(emits?8:0)&&mesh.writtenIndices==(emits?12:0));
            if(emits)CHECK(mesh.indices[0]==15&&mesh.indices[6]==19);
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pMaterialSystem=savedMaterials;g_pParticleSystemMgr=saved;CHECK(cases==16);return 0;
}

int TestSpriteMaterialDispatch()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleSpriteRenderer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    auto *savedMaterials=g_pMaterialSystem;RopeCacheMaterialSystem service;g_pMaterialSystem=&service;
    int cases=0;
    for(int orientation:{-1,0,2,3,4})for(int point:{-1,0})for(bool outline:{false,true})for(bool dual:{false,true})
    {
        SpriteRendererMaterial material;material.card=material.variables=true;material.outline.Integer(outline?1:0);
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sprite_material_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_animated_sprites");
        entry->SetValue("orientation_type",orientation);entry->SetValue("orientation control point",point);
        entry->SetValue("second sequence animation rate",dual?.25f:0.0f);
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Renderers[0];
        CHECK(op->GetReadControlPointMask()==(point<0?0:1));
        for(int attribute:{0,3,4,6,7,8,9,12,13,16,21,22,23})definition->*Access(SimUpdated{})|=1u<<attribute;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(1);c.m_flCurTime=2;c.m_fl4CurTime=ReplicateX4(2);
            c.SetTestBounds(Vector(-1,-1,-1),Vector(10,10,10));c.SetControlPoint(0,Vector(7,8,9));
            auto &cp=c.ControlPoint(0);cp.m_ForwardVector=Vector(2,3,4);cp.m_RightVector=Vector(5,6,7);cp.m_UpVector=Vector(8,9,10);
            (definition->*Access(DefinitionMaterial{})).Init(&material);definition->m_bIsPrecached=true;
            auto *data=c.GetRendererContext(0);op->InitializeContextData(&c,data);
            CHECK(definition->m_nPerParticleOutlineMaterialVarToken==101);
            // Initialization preserves the native unused floats and padding.
            alignas(4) unsigned char sentinel[28];std::memset(sentinel,0xa5,sizeof(sentinel));op->InitializeContextData(&c,sentinel);
            for(int i=0;i<28;++i)
            {const int expected=i<8||i==16||(i>=20&&i<=24)?0:i==25?int(outline):0xa5;CHECK(sentinel[i]==expected);}
            float *p=c.GetFloatAttributePtrForWrite(0,0);p[0]=2;p[4]=3;p[8]=4;
            p=c.GetFloatAttributePtrForWrite(6,0);p[0]=.25f;p[4]=.5f;p[8]=.75f;
            p=c.GetFloatAttributePtrForWrite(21,0);p[0]=.6f;p[4]=.8f;p[8]=.3f;
            p=c.GetFloatAttributePtrForWrite(22,0);p[0]=.1f;p[4]=.2f;p[8]=.3f;
            *c.GetFloatAttributePtrForWrite(23,0)=.4f;
            *c.GetFloatAttributePtrForWrite(3,0)=2;*c.GetFloatAttributePtrForWrite(7,0)=1;*c.GetFloatAttributePtrForWrite(16,0)=1;
            SpriteCardBatchContext context;op->Render(&context,&c,Vector4D(1,1,1,1),data,0);
            CHECK(material.orientation.integerWrites==1&&material.orientation.value==MAX(0,MIN(3,orientation)));
            CHECK(material.matrix.matrixWrites==(orientation==2?1:0));
            if(orientation==2)
            {
                VMatrix expected;expected.Identity();if(point>=0)c.GetControlPointTransformAtCurrentTime(point,&expected);
                CHECK(std::memcmp(&expected,&material.matrix.matrix,sizeof(expected))==0);
            }
            CHECK(context.mesh.batches.size()==1&&context.mesh.batches[0].size()==4);
            for(const auto &v:context.mesh.batches[0])
            {
                if(outline)CHECK(v.uv[5][0]==.1f&&v.uv[5][1]==.2f&&v.uv[5][2]==.3f&&v.uv[5][3]==.4f);
                else if(orientation==3)CHECK(v.uv[5][0]==.6f&&v.uv[5][1]==.8f&&v.uv[5][2]==.3f);
                else if(dual)CHECK(v.uv[5][0]==0&&v.uv[5][1]==0&&v.uv[5][2]==1&&v.uv[5][3]==1&&v.uv[7][0]==1);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pMaterialSystem=savedMaterials;g_pParticleSystemMgr=saved;CHECK(cases==40);return 0;
}

int TestSpriteVisibilityCache()
{
    WorldCollisionQuery query;query.pixelVisibility=.5f;
    CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleSpriteRenderer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    auto *savedMaterials=g_pMaterialSystem;RopeCacheMaterialSystem service;g_pMaterialSystem=&service;
    int cases=0;
    for(int variant:{0,1,2,3})for(bool queued:{false,true})for(bool sorted:{false,true})for(bool visibility:{false,true})
    {
        service.mode=queued?MATERIAL_QUEUED_THREADED:MATERIAL_SINGLE_THREADED;++service.frame;
        SpriteRendererMaterial material;material.card=material.variables=true;material.outline.Integer(variant==1?1:0);
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("sprite_visibility_cache_fixture");root->SetValue("max_particles",4);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_animated_sprites");
        entry->SetValue("orientation_type",variant==2?3:0);entry->SetValue("second sequence animation rate",variant==3?.25f:0.0f);
        if(visibility)entry->SetValue("Visibility Proxy Input Control Point Number",0);
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);auto *op=definition->m_Renderers[0];
        definition->m_bShouldSort=sorted;
        for(int attribute:{0,3,4,6,7,8,9,12,13,16,21,22,23})definition->*Access(SimUpdated{})|=1u<<attribute;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(1);c.m_flCurTime=2;c.m_fl4CurTime=ReplicateX4(2);
            c.SetTestBounds(Vector(-1,-1,-1),Vector(10,10,10));c.SetControlPoint(0,Vector(7,8,9));
            (definition->*Access(DefinitionMaterial{})).Init(&material);definition->m_bIsPrecached=true;
            auto *data=c.GetRendererContext(0);op->InitializeContextData(&c,data);
            float *p=c.GetFloatAttributePtrForWrite(0,0);p[0]=2;p[4]=3;p[8]=4;
            p=c.GetFloatAttributePtrForWrite(6,0);p[0]=.25f;p[4]=.5f;p[8]=.75f;
            *c.GetFloatAttributePtrForWrite(3,0)=2;*c.GetFloatAttributePtrForWrite(7,0)=1;*c.GetFloatAttributePtrForWrite(16,0)=1;
            const bool cached=queued&&!sorted&&!visibility;
            SpriteCardBatchContext context;const int queries=query.pixelCalls;
            for(int draw=0;draw<4;++draw)
            {
                if(draw==3)++service.frame;
                query.pixelVisibility=float(draw+1)*.25f;
                *c.GetFloatAttributePtrForWrite(0,0)=float(2+draw);
                const Vector4D modulation(float(draw+1)/4,.5f,.75f,1);
                op->Render(&context,&c,modulation,data,0);
                CHECK(context.mesh.modulation==modulation);
                CHECK(context.mesh.rendered.back().size()==4);
                const int expectedAlpha[]={64,128,191,255};
                CHECK(context.mesh.rendered.back()[0].color[3]==(visibility?expectedAlpha[draw]:255));
                // A newly allocated cache has no frame stamp until the next call.
                const int source=cached&&draw==2?1:draw;
                CHECK(context.mesh.rendered.back()[0].position[0]==float(2+source));
            }
            CHECK(context.requests==4&&context.mesh.modulatedDraws==4);
            CHECK(context.mesh.captures==(cached?3:0)&&context.mesh.restores==(cached?1:0));
            CHECK(context.mesh.unlocks==(cached?3:4));
            CHECK(query.pixelCalls==queries+(visibility?4:0));
            CHECK(material.orientation.integerWrites==4);
            if(cached)
            {
                c.GetCachedParticleBatches()->ClearBatches();
                for(int i=0;i<context.mesh.captures;++i)CHECK(context.mesh.cached[i].frees==1);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pMaterialSystem=savedMaterials;g_pParticleSystemMgr=saved;CHECK(cases==32);return 0;
}

int TestTrailRenderer()
{
    WorldCollisionQuery query;CParticleSystemMgr owner;CHECK(owner.Init(&query,true));RegisterParticleTrailRenderer(owner);
    query.pixelVisibility=.5f;
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    auto *savedMaterials=g_pMaterialSystem;RopeCacheMaterialSystem service;service.mode=MATERIAL_SINGLE_THREADED;g_pMaterialSystem=&service;
    int cases=0;
    for(bool card:{false,true})for(bool custom:{false,true})for(bool visibility:{false,true})for(bool sorted:{false,true})
    {
        RopeRendererMaterial material;material.card=card;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("trail_renderer_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_sprite_trail");
        if(custom){entry->SetValue("max length",7.0f);entry->SetValue("min length",1.0f);entry->SetValue("ignore delta time",true);}
        if(visibility)entry->SetValue("Visibility Proxy Input Control Point Number",0);
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Renderers.Count()==1);auto *op=definition->m_Renderers[0];
        CHECK(definition->GetMaxTailLength()==(custom?7:2000));
        CHECK(op->GetReadAttributes()==0x7cd&&op->GetWrittenAttributes()==0&&op->GetRequiredContextBytes()==16);
        CHECK(op->GetReadControlPointMask()==(visibility?1:0));
        definition->m_bShouldSort=sorted;definition->*Access(SimUpdated{})|=65536;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);c.m_flCurTime=2;c.m_flDt=.5f;
            c.SetTestBounds(Vector(-1,-1,-1),Vector(10,10,10));c.SetControlPoint(0,Vector(0,0,0));
            (definition->*Access(DefinitionMaterial{})).Init(&material);definition->m_bIsPrecached=true;
            unsigned char sentinel[16];std::memset(sentinel,0xa5,sizeof(sentinel));op->InitializeContextData(&c,sentinel);
            for(int i=0;i<16;++i)CHECK(sentinel[i]==(i==8?(visibility?1:0):0xa5));
            for(int i=0;i<5;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i);p[4]=0;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(2,i);p[0]=float(i);p[4]=5;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
                *c.GetFloatAttributePtrForWrite(3,i)=2;*c.GetFloatAttributePtrForWrite(7,i)=1;
                *c.GetFloatAttributePtrForWrite(8,i)=0;*c.GetFloatAttributePtrForWrite(9,i)=0;
                *c.GetFloatAttributePtrForWrite(10,i)=1;*c.GetFloatAttributePtrForWrite(16,i)=1;
            }
            TrailBatchContext context;context.budget=3;const Vector4D modulation(.2f,.4f,.6f,.8f);
            const int queries=query.pixelCalls;op->Render(&context,&c,modulation,c.GetRendererContext(0),0);
            CHECK(context.requests==2&&context.mesh.modulatedDraws==2&&context.mesh.modulation==modulation);
            CHECK(query.pixelCalls==queries+(visibility?1:0));
            int vertices,indices;CHECK(op->GetParticlesToRender(&c,c.GetRendererContext(0),1,12,18,&vertices,&indices)==3);
            CHECK(vertices==12&&indices==18);
            if(!card)
            {
                TrailQuadMesh mesh;mesh.expectedVertices=8;mesh.expectedIndices=12;
                CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,8,12);
                op->RenderUnsorted(&c,c.GetRendererContext(0),&context,builder,0,1,2);builder.End();
                CHECK(mesh.writtenVertices==8&&mesh.writtenIndices==12);
            }
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pMaterialSystem=savedMaterials;g_pParticleSystemMgr=saved;CHECK(cases==16);return 0;
}

int TestTrailQuadMesh()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("trail_mesh_fixture");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    definition->*Access(SimUpdated{})|=1|4|64|256|1024;int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.m_flCurTime=2;
        for(int count:{1,5,9})for(int alpha:{0,128,255})for(float scale:{0.0f,2.0f})for(bool atlas:{false,true})
        {
            c.SetNActiveParticles(count);
            TrailQuadMesh mesh;mesh.expectedVertices=4*count;mesh.expectedIndices=6*count;
            std::memset(mesh.vertices,0xa5,sizeof(mesh.vertices));std::fill(std::begin(mesh.indices),std::end(mesh.indices),0xeeee);
            CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,4*count,6*count);
            const Vector4D rectangle=atlas?Vector4D(.1f,.2f,.7f,.9f):Vector4D(0,0,1,1);
            const ParticleTrailGeometrySettings settings={0,0,2000,true};int emitted=0;
            for(int i=0;i<count;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i);p[4]=0;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(2,i);p[0]=float(i);p[4]=5;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
                *c.GetFloatAttributePtrForWrite(8,i)=0;*c.GetFloatAttributePtrForWrite(10,i)=i%2?0:scale;
                ParticleRenderData_t record{};record.m_nIndex=i;record.m_nAlpha=static_cast<uint8>(alpha);record.m_flRadius=4;
                const bool visible=alpha!=0&&scale>0&&i%2==0;
                CHECK(AppendParticleTrailQuad(settings,&c,record,Vector(0,0,100),1,rectangle,builder,4*emitted)==visible);
                if(visible)
                {
                    Vector expected[4];CHECK(GenerateParticleTrailQuad(settings,Vector(float(i),0,0),Vector(float(i),5,0),Vector(0,0,100),2,1,scale,4,expected));
                    for(int corner=0;corner<4;++corner)
                    {
                        const auto &v=mesh.vertices[4*emitted+corner];
                        CHECK(std::memcmp(v.position,expected[corner].Base(),12)==0);
                        CHECK(v.color[0]==191&&v.color[1]==128&&v.color[2]==64&&v.color[3]==alpha);
                        CHECK(v.uv[0][0]==((corner==0||corner==3)?rectangle.x:rectangle.z));
                        CHECK(v.uv[0][1]==(corner<2?rectangle.w:rectangle.y));
                    }
                    ++emitted;
                }
            }
            builder.End();CHECK(mesh.writtenVertices==4*emitted&&mesh.writtenIndices==6*emitted);
            const int pattern[]={0,1,2,0,2,3};for(int q=0;q<emitted;++q)for(int k=0;k<6;++k)CHECK(mesh.indices[q*6+k]==11+4*q+pattern[k]);
            for(size_t i=6*emitted;i<std::size(mesh.indices);++i)CHECK(mesh.indices[i]==0xeeee);
            const auto *bytes=reinterpret_cast<const unsigned char *>(mesh.vertices);
            for(size_t i=4*emitted*sizeof(mesh.vertices[0]);i<sizeof(mesh.vertices);++i)CHECK(bytes[i]==0xa5);
            ++cases;
        }
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==36);return 0;
}

int TestAnimatedTrailMesh()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("animated_trail_fixture");root->SetValue("max_particles",8);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    definition->*Access(SimUpdated{})|=1|4|64|256|512|1024;int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);c.m_flCurTime=2;
        CSheet sheet;sheet.m_SheetInfo.SetCount(1);auto &info=sheet.m_SheetInfo[0];
        info.m_pSamples=new SheetSequenceSample_t[512]{};info.m_nNumFrames=2;info.m_bSequenceIsCopyOfAnotherSequence=false;info.m_flFrameSpan=1;
        for(int i=0;i<512;++i){auto &uv=info.m_pSamples[i].m_TextureCoordData[0];uv.m_fLeft_U0=float(i)/512;uv.m_fTop_V0=.2f;uv.m_fRight_U0=.8f;uv.m_fBottom_V0=.9f;}
        for(float age:{0.0f,.5f,2.0f})for(float rate:{.1f,1.0f})for(float dt:{0.0f,.5f})for(bool ignore:{false,true})for(int mode:{0,1,2})
        {
            c.m_flDt=dt;info.m_SeqFlags=mode==2?SEQ_FLAG_CLAMP:0;
            TrailQuadMesh mesh;mesh.expectedVertices=20;mesh.expectedIndices=30;
            CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,20,30);
            RopeCardDrawMesh packed;packed.expectedVertices=20;packed.expectedIndices=30;
            TrailQuadMesh general;general.expectedVertices=20;general.expectedIndices=30;
            CMeshBuilder packedBuilder,generalBuilder;
            packedBuilder.Begin(&packed,MATERIAL_TRIANGLES,20,30);generalBuilder.Begin(&general,MATERIAL_TRIANGLES,20,30);
            const Vector4D tailColor(.25f,.5f,.75f,.5f);
            const ParticleTrailGeometrySettings settings={0,0,2000,true};
            for(int i=0;i<5;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=0;p[4]=0;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(2,i);p[0]=0;p[4]=5;p[8]=0;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=1;p[4]=1;p[8]=1;
                *c.GetFloatAttributePtrForWrite(8,i)=2-age;*c.GetFloatAttributePtrForWrite(9,i)=0;*c.GetFloatAttributePtrForWrite(10,i)=1;
                ParticleRenderData_t record{};record.m_nIndex=i;record.m_nAlpha=255;record.m_flRadius=2;
                CHECK(AppendAnimatedParticleTrailQuad(settings,&c,record,Vector(0,0,100),rate,ignore,mode?&sheet:nullptr,builder,4*i));
                CHECK(AppendAnimatedParticleTrailCard(settings,&c,record,rate,ignore,mode?&sheet:nullptr,tailColor,packedBuilder,4*i));
                CHECK(AppendAnimatedParticleTrailCard(settings,&c,record,rate,ignore,mode?&sheet:nullptr,tailColor,generalBuilder,4*i));
            }
            ParticleRenderData_t rejected{};rejected.m_nIndex=0;rejected.m_flRadius=2;
            CHECK(!AppendAnimatedParticleTrailCard(settings,&c,rejected,rate,ignore,mode?&sheet:nullptr,tailColor,packedBuilder,20));
            rejected.m_nAlpha=255;*c.GetFloatAttributePtrForWrite(10,0)=0;
            CHECK(!AppendAnimatedParticleTrailCard(settings,&c,rejected,rate,ignore,mode?&sheet:nullptr,tailColor,packedBuilder,20));
            packedBuilder.End();generalBuilder.End();CHECK(general.writtenVertices==20&&general.writtenIndices==30);
            builder.End();CHECK(mesh.writtenVertices==20&&mesh.writtenIndices==30);
            const int frame=int(double(age)*double(rate*512.0f));const int sample=mode==2?MIN(frame,511):frame%512;
            for(int i=0;i<5;++i)
            {
                CHECK(mesh.vertices[4*i].uv[0][0]==(mode?float(sample)/512:0));
                CHECK(mesh.vertices[4*i].uv[0][1]==(mode?.9f:1));
                CHECK(mesh.vertices[4*i+2].uv[0][0]==(mode?.8f:1));
                CHECK(mesh.vertices[4*i+2].uv[0][1]==(mode?.2f:0));
                CHECK(mesh.vertices[4*i+2].position[1]==((ignore||dt==0)?5:10));
                const Vector4D rectangle=mode?Vector4D(float(sample)/512,.2f,.8f,.9f):Vector4D(0,0,1,1);
                FastRopeVertex_t expected[4];CHECK(GenerateParticleTrailCard(settings,Vector(0,0,0),Vector(0,5,0),age,(ignore||dt==0)?1:2,1,2,Vector(1,1,1),255,tailColor,rectangle,expected));
                CHECK(std::memcmp(packed.raw+4*i*112,expected,sizeof(expected))==0);
                for(int j=0;j<4;++j)
                {
                    const auto &v=general.vertices[4*i+j];const auto &e=expected[j];
                    CHECK(std::memcmp(v.position,e.m_vPosition.Base(),12)==0&&std::memcmp(v.color,&e.m_vColor,4)==0);
                    const Vector4D attributes[]={e.m_vP0,e.m_vP1,e.m_vP2,e.m_vP3,e.m_vCorners,e.m_vEndPointColor};
                    for(int channel=0;channel<6;++channel)CHECK(std::memcmp(v.uv[channel],attributes[channel].Base(),16)==0);
                }
                const int pattern[]={0,1,2,0,2,3};for(int k=0;k<6;++k)
                {CHECK(packed.indices[6*i+k]==7+4*i+pattern[k]);CHECK(general.indices[6*i+k]==11+4*i+pattern[k]);}
            }
            for(size_t i=20*112;i<sizeof(packed.raw);++i)CHECK(packed.raw[i]==0xa5);
            ++cases;
        }
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;
    CHECK(cases==72);return 0;
}

int TestParticleSheetSampling()
{
    static_assert(SEQUENCE_SAMPLE_COUNT==512,"Native particle sheet resolution");
    int cases=0;
    const float ages[]={-5.75f,-.75f,0,1,511.75f,512,513,2147483648.0f,4294967808.0f,1e20f,
        std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()};
    CHECK(GetParticleSheetSample(nullptr,0,1,0)==nullptr);
    for(int frames:{1,2})for(bool clamp:{false,true})
    {
        CSheet sheet;sheet.m_SheetInfo.SetCount(1);auto &info=sheet.m_SheetInfo[0];
        info.m_pSamples=new SheetSequenceSample_t[512];info.m_nNumFrames=static_cast<int16>(frames);
        info.m_SeqFlags=clamp?SEQ_FLAG_CLAMP:0;info.m_bSequenceIsCopyOfAnotherSequence=false;info.m_flFrameSpan=1;
        CHECK(GetParticleSheetSample(&sheet,0,1,-1)==nullptr && GetParticleSheetSample(&sheet,0,1,1)==nullptr);
        for(float age:ages)for(float rate:{.5f,1.0f,512.0f})
        {
            const double product=double(age)*rate;double word=0;
            if(std::isfinite(product)&&product>=-9223372036854775808.0&&product<9223372036854775808.0)
            {word=std::fmod(std::trunc(product),4294967296.0);if(word<0)word+=4294967296.0;}
            const int index=frames==1?0:clamp?int(std::min(word,511.0)):int(std::fmod(word,512.0));
            CHECK(GetParticleSheetSample(&sheet,age,rate,0)==info.m_pSamples+index);++cases;
        }
    }
    CHECK(cases==144);return 0;
}

int TestTrailCardGeometry()
{
    int cases=0;
    for(const Vector delta:{Vector(0,0,0),Vector(0,5,0),Vector(3,4,0)})
    for(float age:{-1.0f,0.0f,.5f,2.0f})for(float fadeTime:{0.0f,1.0f})
    for(bool constrain:{false,true})for(float scale:{-1.0f,0.0f,2.0f})for(int alpha:{0,128,255})
    {
        const ParticleTrailGeometrySettings settings={fadeTime,2,6,constrain};
        struct Storage{FastRopeVertex_t output[4];unsigned char guard[32];} storage;
        std::memset(&storage,0xa5,sizeof(storage));
        const Vector position(2,3,4),color(.25f,.5f,.75f);
        const Vector4D tailScale(.5f,2,1,.5f),rect(.1f,.2f,.8f,.9f);
        const bool result=GenerateParticleTrailCard(settings,position,position+delta,age,1,scale,4,color,static_cast<uint8>(alpha),tailScale,rect,storage.output);
        const double ratio=double(age)/fadeTime,fade=ratio<=1?ratio:1;
        const double distance=std::sqrt(double(delta.x)*delta.x+double(delta.y)*delta.y);
        const double raw=distance*fade*scale;
        const bool expected=alpha!=0&&raw>0;
        CHECK(result==expected);
        for(unsigned char c:storage.guard)CHECK(c==0xa5);
        if(!result){const auto *p=reinterpret_cast<const unsigned char *>(storage.output);for(size_t i=0;i<sizeof(storage.output);++i)CHECK(p[i]==0xa5);}
        else
        {
            const double length=std::max(2.0,std::min(raw,6.0));
            const double radius=constrain?std::min(length,4.0):4;
            for(int i=0;i<4;++i)
            {
                const auto &v=storage.output[i];CHECK(v.m_vPosition==Vector(i>=2?1.0f:0.0f,i<2?1.0f:0.0f,(i==1||i==2)?1.0f:0.0f));
                CHECK(uint32(v.m_vColor)==(uint32(alpha)<<24|0x4080bf));
                const Vector4D points[]={v.m_vP0,v.m_vP1,v.m_vP2,v.m_vP3};
                for(int j=0;j<4;++j)
                {
                    const double x=2+(j-1)*length*delta.x/distance,y=3+(j-1)*length*delta.y/distance;
                    // Hardware reciprocal-square-root estimates deliberately
                    // retain native precision instead of exact normalization.
                    CHECK(std::fabs(points[j].x-x)<.01 && std::fabs(points[j].y-y)<.01 && points[j].z==4);
                    CHECK(std::fabs(points[j].w-radius)<.01);
                }
                CHECK(v.m_vCorners==rect&&v.m_vEndPointColor.x==.125f&&v.m_vEndPointColor.y==1&&v.m_vEndPointColor.z==.75f);
                CHECK(std::fabs(v.m_vEndPointColor.w-double(alpha)/510)<1e-7);
            }
        }
        ++cases;
    }
    CHECK(cases==432);return 0;
}

int TestTrailQuadGeometry()
{
    int cases=0;
    for(const Vector delta:{Vector(0,5,0),Vector(3,4,0)})
    for(float age:{-1.0f,0.0f,.5f,2.0f})for(float inverseDT:{0.0f,1.0f,2.0f})
    for(float scale:{-1.0f,0.0f,.25f,4.0f})for(int bounds:{0,1,2})for(bool constrain:{false,true})
    {
        const ParticleTrailGeometrySettings settings={1,bounds==0?0.0f:(bounds==1?2.0f:5.0f),bounds==0?2000.0f:(bounds==1?3.0f:2.0f),constrain};
        const Vector position(2,3,4),camera(2,3,104);Vector output[4];for(auto &p:output)p.Init(77,88,99);
        const double raw=std::min(double(age),1.0)*5*inverseDT*scale;
        const bool result=GenerateParticleTrailQuad(settings,position,position+delta,camera,age,inverseDT,scale,6,output);
        CHECK(result==(raw>0));
        if(!result){for(const auto &p:output)CHECK(p==Vector(77,88,99));}
        else
        {
            const double length=std::max(double(settings.minLength),std::min(raw,double(settings.maxLength)));
            const double width=constrain?std::min(6.0,length):6.0;
            for(int i=0;i<4;++i)
            {
                const double sign=(i==0||i==3)?1:-1;
                const double x=2+sign*width*.5*delta.y/5+(i>=2?length*delta.x/5:0);
                const double y=3-sign*width*.5*delta.x/5+(i>=2?length*delta.y/5:0);
                CHECK(std::fabs(output[i].x-x)<1e-5 && std::fabs(output[i].y-y)<1e-5 && output[i].z==4);
            }
        }
        ++cases;
    }
    CHECK(cases==576);return 0;
}

int TestRopeRenderer()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));RegisterParticleRopeRenderer(owner);
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    auto *savedMaterials=g_pMaterialSystem;int cases=0;
    for(int subdivisions:{0,1,3})for(bool card:{false,true})for(bool scaling:{false,true})
    {
        RopeRendererMaterials service;g_pMaterialSystem=&service;
        RopeRendererMaterial material;material.card=card;
        BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("rope_renderer_fixture");root->SetValue("max_particles",8);
        auto *entry=CreateDmxElement("DmeParticleOperator");entry->SetValue("functionName","render_rope");
        entry->SetValue("subdivision_count",subdivisions);
        if(scaling){entry->SetValue("scale CP start",0);entry->SetValue("scale CP end",1);entry->SetValue("scale texture by CP distance",true);}
        root->AddAttribute("renderers")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
        CHECK(definition->m_Renderers.Count()==1);auto *op=definition->m_Renderers[0];
        const int div=MAX(1,subdivisions);
        CHECK(op->GetReadAttributes()==0x100c9 && op->GetWrittenAttributes()==0 && op->IsOrderImportant() && op->IsBatchable());
        CHECK(op->GetReadControlPointMask()==(scaling?3:0) && op->GetRequiredContextBytes()==size_t(4*(div+1)));
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(5);
            (definition->*Access(DefinitionMaterial{})).Init(&material);definition->m_bIsPrecached=true;
            c.SetControlPoint(0,Vector(0,0,0));c.SetControlPoint(1,Vector(4,0,0));
            for(int i=0;i<5;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i*i);p[4]=3.0f*i;p[8]=-2.0f*i;
                *c.GetFloatAttributePtrForWrite(3,i)=1;*c.GetFloatAttributePtrForWrite(7,i)=1;*c.GetFloatAttributePtrForWrite(16,i)=1;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=.25f;p[4]=.5f;p[8]=.75f;
            }
            auto *state=static_cast<float *>(c.GetRendererContext(0));op->InitializeContextData(&c,state);
            CHECK(state[0]==0);for(int i=0;i<div;++i)CHECK(state[i+1]==float(i)/div);
            int vertices,indices;CHECK(op->GetParticlesToRender(&c,state,0,136,448,&vertices,&indices)==5);
            CHECK(vertices==2*(4*div+1)&&indices==30*div);
            Vector4D modulation(.2f,.4f,.6f,.8f);
            RopeBatchContext ordinary;ordinary.vertexBudget=136;ordinary.indexBudget=448;
            service.context.mesh.captureBatches=true;
            op->Render(&ordinary,&c,modulation,state,0);
            if(card)
            {
                CHECK(ordinary.requests==0 && service.context.meshCalls==1);
                CHECK(service.context.begins==1&&service.context.ends==1&&service.context.releases==1);
                CHECK(service.context.mesh.rawBatches[0].size()==size_t(2*(4*div+1)*112));
                CHECK(service.context.mesh.modulation==modulation && state[0]==0);
            }
            else
            {CHECK(ordinary.requests==1 && ordinary.mesh.batches.size()==1 && state[0]>0);CHECK(service.context.meshCalls==0);}
        }
        dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_pMaterialSystem=savedMaterials;g_pParticleSystemMgr=saved;CHECK(cases==12);return 0;
}

int TestRopeCardSampling()
{
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("rope_card_sampling");root->SetValue("max_particles",12);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    definition->*Access(SimUpdated{})|=1|8|64|128|65536|(1u<<21);int cases=0;
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);
        for(int count:{2,3,5,9})for(bool oriented:{false,true})
        {
            c.SetNActiveParticles(count);
            for(int i=0;i<count;++i)
            {
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=float(i*i);p[4]=float(i*3);p[8]=float(-i*2);
                *c.GetFloatAttributePtrForWrite(3,i)=float(i+1);
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=float(i+1)/16;p[4]=.5f;p[8]=.75f;
                *c.GetFloatAttributePtrForWrite(7,i)=.5f;*c.GetFloatAttributePtrForWrite(16,i)=.5f;
                p=c.GetFloatAttributePtrForWrite(21,i);p[0]=float(i+2);p[4]=-3;p[8]=4;
            }
            if(!oriented){
                CHECK(TestRopeMeshBatches(c)==0);
                CHECK(TestRopeCardStream<FastRopeVertex_t>(c)==0);
                CHECK(TestRopeCardStream<FastRopeVertexNormal_t>(c)==0);
                CHECK(TestRopeCardStream<FastRopeVertexNormalCacheAligned_t>(c)==0);
            }
            for(int first=0;first<count-1;++first)
            {
                RopeCardSpan span;std::memset(&span,0xa5,sizeof(span));SampleRopeCardSpan(&c,first,oriented,span);
                for(int point=0;point<4;++point)for(int axis=0;axis<4;++axis)
                {
                    const auto value=[&](int i){return axis==0?float(i*i):axis==1?float(i*3):axis==2?float(-i*2):float(i+1);};
                    const int index=first+point-1;
                    const float expected=index<0?2*value(0)-value(1):index>=count?2*value(count-1)-value(count-2):value(index);
                    CHECK(span.control[point][axis]==expected);
                }
                const unsigned char *bytes=reinterpret_cast<const unsigned char *>(&span.packedColor);
                CHECK(bytes[0]==191 && bytes[1]==128 && bytes[2]==unsigned(std::nearbyint(float(first+1)*255/16)) && bytes[3]==64);
                CHECK(span.endpointColor==Vector4D(float(first+2)/16,.5f,.75f,.25f));
                if(oriented)for(int side=0;side<2;++side)CHECK(span.normal[side]==Vector(float(first+side+2),-3,4));
                else {const auto *bytes=reinterpret_cast<const unsigned char *>(span.normal);for(size_t i=0;i<sizeof(span.normal);++i)CHECK(bytes[i]==0xa5);}
                FastRopeVertex_t pair[2];WriteRopeCardPair(pair,span,.25f,2);
                CHECK(pair[0].m_vP0==span.control[0] && pair[1].m_vP3==span.control[3] && pair[0].m_vColor==span.packedColor);
                ++cases;
            }
        }
    }
    auto *savedMaterials=g_pMaterialSystem;
    for(int mode:{0,1,2})for(bool sorted:{false,true})for(bool allocated:{false,true})
    {
        RopeCacheMaterialSystem service;service.mode=static_cast<MaterialThreadMode_t>(mode);g_pMaterialSystem=&service;
        definition->m_bShouldSort=sorted;RopeCardCachedMesh cachedMesh;
        {
            Collection c;(c.*Access(Init{}))(definition,0,37);
            CCachedParticleBatches *before=nullptr;
            if(allocated){before=c.GetCachedParticleBatches();before->m_nLastValidParticleCacheFrame=4;before->m_nCachedRenderListCount=9;before->SetCachedBatch(0,&cachedMesh);}
            auto *selected=SelectRopeCardCache(&c);const bool eligible=mode!=0&&!sorted;
            CHECK((selected!=nullptr)==eligible && service.modeQueries==1);
            CHECK(service.frameQueries==(eligible&&allocated?1:0));
            CHECK(cachedMesh.frees==(eligible&&allocated?1:0));
            if(eligible){
                CHECK(selected==c.GetCachedParticleBatches());
                CHECK(selected->m_nLastValidParticleCacheFrame==(allocated?5u:0xffffffffu));
                CHECK(selected->m_nCachedRenderListCount==0);
                CHECK(SelectRopeCardCache(&c)==selected && selected->m_nLastValidParticleCacheFrame==5);
                CHECK(service.frameQueries==(allocated?2:1));
            }else if(before){CHECK(before->m_nCachedRenderListCount==9 && before->GetCachedBatch(0)==&cachedMesh);}
        }
        CHECK(cachedMesh.frees==(allocated?1:0));
    }
    g_pMaterialSystem=savedMaterials;
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);g_pParticleSystemMgr=saved;CHECK(cases==30);return 0;
}

class RopeMeshContext final : public TestRenderContext
{
public:
    int cameraCalls=0;
    void GetWorldSpaceCameraPosition(Vector *position) override { position->Init(0,0,100);++cameraCalls; }
};
class RopeMeshMaterial final : public TestIMaterial
{
public:
    int widthCalls=0;
    int GetMappingWidth() override { ++widthCalls;return 16; }
};

int TestRopeSubdivision()
{
    // Material vertex streams are selected by stride; retain all layouts in
    // the test PDB for field-by-field comparison with the development PDB.
    volatile FastRopeVertex_t vertex;
    volatile FastRopeVertexNormal_t normalVertex;
    volatile FastRopeVertexNormalCacheAligned_t paddedVertex;
    vertex.m_vColor=112;normalVertex.m_vColor=136;paddedVertex.m_vColor=144;
    CHECK(vertex.m_vColor==sizeof(vertex) && normalVertex.m_vColor==sizeof(normalVertex) && paddedVertex.m_vColor==sizeof(paddedVertex));
    CParticleSystemMgr owner;CHECK(owner.Init(nullptr,true));auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;int cases=0;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("rope_subdivision_fixture");root->SetValue("max_particles",8);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);definition->*Access(SimUpdated{})|=1|8|64|128|65536;definition->MarkReadsControlPoint(1);
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);c.SetNActiveParticles(6);
        for(bool curved:{false,true})for(int first:{0,2})for(int count:{1,2,4})
        for(int divisions:{1,2,4})for(float seed:{0.0f,17.0f})
        {
            Vector positions[6];
            for(int i=0;i<6;++i)
            {
                positions[i]=Vector(float(i*3),curved?float((i%3)*4):0,curved?float(i%2):0);
                float *p=c.GetFloatAttributePtrForWrite(0,i);p[0]=positions[i].x;p[4]=positions[i].y;p[8]=positions[i].z;
                p=c.GetFloatAttributePtrForWrite(6,i);p[0]=float(i*32)/255;p[4]=float(192-i*16)/255;p[8]=64.0f/255;
                *c.GetFloatAttributePtrForWrite(3,i)=float(i+1);*c.GetFloatAttributePtrForWrite(7,i)=128.0f/255;*c.GetFloatAttributePtrForWrite(16,i)=1;
            }
            RopeRenderInfo_t info;info.Init(&c);BeamSeg_t output[14];memset(output,0xa5,sizeof(output));
            float distance=seed;const int written=GenerateRopeSegments(info,first,count,divisions,2.0f,.25f,distance,output);
            CHECK(written==(count-1)*divisions+1);
            const unsigned char *tail=reinterpret_cast<const unsigned char *>(output+written);
            for(size_t byte=0;byte<sizeof(output)-written*sizeof(BeamSeg_t);++byte)CHECK(tail[byte]==0xa5);
            double running=first?seed:0;
            CHECK(static_cast<const Vector &>(output[0].m_vPos)==positions[first]&&output[0].m_flWidth==float(first+1));
            CHECK(output[0].m_flTexCoord==float((running+2)*.25));
            for(int segment=1;segment<count;++segment)
            {
                const int right=first+segment;const Vector delta=positions[right]-positions[right-1];
                const double length=std::sqrt(double(delta.x)*delta.x+double(delta.y)*delta.y+double(delta.z)*delta.z);
                for(int part=1;part<=divisions;++part)
                {
                    const double t=double(part)/divisions;const auto &value=output[(segment-1)*divisions+part];
                    const Vector &a=positions[MAX(0,right-2)],&b=positions[right-1],&d=positions[MIN(right+1,5)],&cc=positions[right];
                    for(int axis=0;axis<3;++axis)
                    {
                        const double expected=part==divisions?cc[axis]:(.5*((2*b[axis])+(-a[axis]+cc[axis])*t+(2*a[axis]-5*b[axis]+4*cc[axis]-d[axis])*t*t+(-a[axis]+3*b[axis]-3*cc[axis]+d[axis])*t*t*t));
                        CHECK(std::fabs(double(value.m_vPos[axis])-expected)<1e-5);
                    }
                    CHECK(std::fabs(value.m_flWidth-(right+t))<1e-6);
                    CHECK(std::fabs(value.m_flTexCoord-(running+length*t+2)*.25)<1e-5);
                    CHECK(std::abs(int(value.m_color.r)-int((right-1)*32+32*t))<=1);
                    CHECK(std::abs(int(value.m_color.g)-int(192-(right-1)*16-16*t))<=1);
                    CHECK(value.m_color.b==64&&value.m_color.a==128);
                }
                running+=length;
            }
            CHECK(std::fabs(double(distance)-running)<1e-5);
            if(count>1)
            {
                RopeMeshContext context;RopeMeshMaterial material;WireframeTestMesh mesh;
                mesh.expectedVertices=written*2;mesh.expectedIndices=(written-1)*6;
                CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,mesh.expectedVertices,mesh.expectedIndices);
                const RopeMeshSettings settings={divisions,.25f,1,0,2,-1,-1,false,false,false};
                float meshDistance=seed;
                RenderRopeMesh(settings,&c,&material,&context,builder,0,first,count,meshDistance);
                builder.End();CHECK(meshDistance==distance && context.cameraCalls==1 && mesh.draws==0 && mesh.unlocks==1);
                for(int seg=0;seg<written;++seg)
                {
                    const auto &a=mesh.vertices[seg*2],&b=mesh.vertices[seg*2+1];float widthSquared=0;
                    for(int axis=0;axis<3;++axis){CHECK(std::fabs((a.position[axis]+b.position[axis])*.5f-output[seg].m_vPos[axis])<1e-5);float d=a.position[axis]-b.position[axis];widthSquared+=d*d;}
                    CHECK(std::fabs(std::sqrt(widthSquared)-output[seg].m_flWidth)<.005f);
                    CHECK(a.uv[0][1]==output[seg].m_flTexCoord && b.uv[1][1]==output[seg].m_flTexCoord);
                    CHECK(a.color[0]==output[seg].m_color.b && a.color[1]==output[seg].m_color.g && a.color[2]==output[seg].m_color.r && a.color[3]==output[seg].m_color.a);
                }
            }
            ++cases;
        }
        int textureCases=0;
        for(int flags=0;flags<8;++flags)for(float length:{0.0f,32.0f})for(int cpMode:{0,1,2})
        {
            c.SetControlPoint(0,Vector(0,0,0));c.SetControlPoint(1,Vector(length,0,0));c.m_flCurTime=3;
            RopeMeshMaterial material;RopeMeshContext context;WireframeTestMesh mesh;
            mesh.expectedVertices=4;mesh.expectedIndices=6;
            CMeshBuilder builder;builder.Begin(&mesh,MATERIAL_TRIANGLES,4,6);
            RopeMeshSettings settings={1,.25f,2,.5f,4,cpMode==1?-1:0,cpMode==2?90:1,bool(flags&1),bool(flags&2),bool(flags&4)};
            float distance=91;RenderRopeMesh(settings,&c,&material,&context,builder,0,0,2,distance);builder.End();
            // Oversized CP indices clamp to the extra initialized origin slot.
            const float cpDistance=cpMode==2?0:length;
            float expectedOffset=4,expectedScale=.25f;
            if(cpMode!=1){
                if(flags&1)expectedScale=1/(2*cpDistance+FLT_EPSILON);
                if(flags&2)expectedOffset=cpDistance/16*4;
                if(flags&4)expectedOffset+=cpDistance/16*4;
            }
            const float expected=(expectedOffset+1.5f)*expectedScale;
            CHECK(std::fabs(mesh.vertices[0].uv[0][1]-expected)<=std::fabs(expected)*1e-6f+1e-6f);
            CHECK(material.widthCalls==(cpMode==1?0:((flags&2?1:0)+(flags&4?1:0))));++textureCases;
        }
        CHECK(textureCases==48);
        int cardCases=0;
        for(int flags=0;flags<8;++flags)for(float length:{0.0f,32.0f})for(int cpMode:{0,1,2})
        for(int subdivisions:{1,3,8})for(float time:{0.0f,3.0f})
        {
            c.SetControlPoint(0,Vector(0,0,0));c.SetControlPoint(1,Vector(length,0,0));c.m_flCurTime=time;
            const RopeMeshSettings settings={subdivisions,99,2,.5f,4,cpMode==1?-1:0,cpMode==2?90:1,bool(flags&1),bool(flags&2),bool(flags&4)};
            const auto state=InitializeRopeCardTexture(settings,&c,16);
            const double d=cpMode==2?0:length;
            double factor=2,rate=.5,offset=.25;
            if(cpMode!=1){
                if(flags&1)factor=1/(2*d+FLT_EPSILON);
                if(flags&2)rate=d/16*factor*.5;
                if(flags&4)offset=(d/16+1)*.25;
            }
            const double expected=time*rate+offset+4;
            CHECK(std::fabs(state.textureV-expected)<=std::fabs(expected)*2e-6+1e-6);
            CHECK(std::fabs(state.stepPerWorldUnit-factor/subdivisions)<=std::fabs(factor/subdivisions)*2e-6+1e-6);
            RopeCardSpan span={};span.control[1].Init(1,2,3,1000);span.control[2].Init(4,6,3,-1000);
            const float step=RopeCardTextureStep(state,span);
            CHECK(std::fabs(step-5*factor/subdivisions)<=std::fabs(5*factor/subdivisions)*2e-6+1e-6);
            ++cardCases;
        }
        CHECK(cardCases==288);
        RopeMeshMaterial sprite;sprite.sprite=true;RopeMeshContext unused;CMeshBuilder unopened;
        const RopeMeshSettings settings={1,1,1,0,0,-1,-1,false,false,false};float untouched=99;
        RenderRopeMesh(settings,&c,&sprite,&unused,unopened,0,0,2,untouched);
        CHECK(untouched==99 && unused.cameraCalls==0);
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);CHECK(cases==72);g_pParticleSystemMgr=saved;return 0;
}

int TestModelHitboxHistory()
{
    WorldCollisionQuery query; CParticleSystemMgr owner; CHECK(owner.Init(&query,true));
    auto *saved=g_pParticleSystemMgr;g_pParticleSystemMgr=&owner;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");
    root->SetName("model_hitbox_history_fixture");root->SetValue("max_particles",16);
    auto *dictionary=owner.*Access(Dictionary{});auto *definition=dictionary->AddParticleSystem(root);
    definition->MarkReadsControlPoint(2);
    {
        Collection c;(c.*Access(Init{}))(definition,0,37);
        auto &info=c.ControlPointHitBox(90);
        CHECK(&info==&c.ControlPointHitBox(3));
        CHECK(info.m_nNumHitBoxes==0 && info.m_pHitBoxes==nullptr && info.m_pPrevBoxes==nullptr);
        info.m_flLastUpdateTime=-1;c.m_flCurTime=-1;c.UpdateHitBoxInfo(90,"initial");CHECK(query.hitboxCalls.empty());
        ModelHitBoxInfo_t *previousBuffer=nullptr;
        const int counts[]={2,2,1,0,256,256};
        for(int step=0;step<6;++step)
        {
            c.m_flCurTime=float(step);query.hitboxCount=counts[step];
            c.UpdateHitBoxInfo(90,"body");
            CHECK(query.hitboxCalls.size()==size_t(step+1));
            const auto &call=query.hitboxCalls.back();
            CHECK(call.particles==&c && call.controlPoint==90 && call.capacity==256 && call.set=="body");
            CHECK(call.buffer==info.m_pHitBoxes && info.m_pPrevBoxes!=info.m_pHitBoxes);
            CHECK(info.m_flLastUpdateTime==float(step) && info.m_flPrevLastUpdateTime==float(step));
            CHECK(info.m_nNumHitBoxes==counts[step]);
            CHECK(info.m_nNumPrevHitBoxes==(step?counts[step-1]:0));
            CHECK(info.CurAndPrevValid()==(step && counts[step]!=0 && counts[step]==counts[step-1]));
            if(step)
            {
                CHECK(info.m_pPrevBoxes==previousBuffer);
                for(int i=0;i<counts[step-1];++i)
                    CHECK(info.m_pPrevBoxes[i].m_vecBoxMins==Vector(float(step),float(i),-1));
            }
            for(int i=0;i<counts[step];++i)
                CHECK(info.m_pHitBoxes[i].m_vecBoxMins==Vector(float(step+1),float(i),-1));
            previousBuffer=info.m_pHitBoxes;
            c.UpdateHitBoxInfo(3,"other_set_same_time");
            CHECK(query.hitboxCalls.size()==size_t(step+1));
        }
        c.m_flCurTime=std::numeric_limits<float>::quiet_NaN();
        c.UpdateHitBoxInfo(90,"nan");c.UpdateHitBoxInfo(90,"nan_again");
        CHECK(query.hitboxCalls.size()==8);
        CHECK(std::isnan(info.m_flLastUpdateTime) && std::isnan(info.m_flPrevLastUpdateTime));
        c.m_flCurTime=-2;c.UpdateHitBoxInfo(2,"independent");
        CHECK(query.hitboxCalls.size()==9 && c.ControlPointHitBox(2).m_nNumPrevHitBoxes==0);
        CHECK(c.ControlPointHitBox(2).m_pHitBoxes!=info.m_pHitBoxes);
    }
    dictionary->DestroyExistingElement(root);CleanupDMX(root);EndDMXContext(true);
    g_pParticleSystemMgr=saved;return 0;
}

int main()
{
    CHECK(TestSpriteRenderInfo()==0);
    CHECK(TestExtendedParticleList()==0);
    CHECK(TestCameraFacingSpriteMesh()==0);
    CHECK(TestSpriteCardMesh()==0);
    CHECK(TestLifetimeSpriteMesh()==0);
    CHECK(TestSpriteCardBatches()==0);
    CHECK(TestCameraSpriteBatches()==0);
    CHECK(TestOrientedSpriteMesh()==0);
    CHECK(TestOrientedSpriteBatches()==0);
    CHECK(TestDefaultQuery()==0);
    CHECK(TestManagerInit()==0);
    CHECK(TestMaterialManagerInit()==0);
    CHECK(TestDefinitionReplacement()==0);
    CHECK(TestDefinitionSchema()==0);
    CHECK(TestContextLayout()==0);
    CHECK(!(manager.*Access(Dictionary{})));
    CHECK(manager.Init(nullptr,true));
    manager.ShouldLoadSheets(true);
    CHECK(TestSimulationLoop()==0);
    CHECK(TestBasicMovement()==0);
    CHECK(TestBasicForces()==0);
    CHECK(TestPlaneForce()==0);
    CHECK(TestTurbulenceForce()==0);
    CHECK(TestAttractionForce()==0);
    CHECK(TestTwistForce()==0);
    CHECK(TestParentVortices()==0);
    CHECK(TestPlanarConstraint()==0);
    CHECK(TestBoxConstraint()==0);
    CHECK(TestDistanceConstraint()==0);
    CHECK(TestPathConstraint()==0);
    CHECK(TestPathValues()==0);
    CHECK(TestControlPointMatrix()==0);
    CHECK(TestDistanceCullOperator()==0);
    CHECK(TestModelHitboxHistory()==0);
    CHECK(TestModelCullOperator()==0);
    CHECK(TestModelCullInitializer()==0);
    CHECK(TestModelCullInitializationPipeline()==0);
    CHECK(TestInitialScalarRemap()==0);
    CHECK(TestInitialScalarRemapAliasing()==0);
    CHECK(TestInitialScalarRemapPipeline()==0);
    CHECK(TestInitialScalarToVector()==0);
    CHECK(TestDefinitionMaterialGetter()==0);
    CHECK(TestProjectedRenderer()==0);
    CHECK(TestParticleRenderData()==0);
    CHECK(TestParticleRenderList()==0);
    CHECK(TestParticleVisibility()==0);
    CHECK(TestScreenVelocityRenderer()==0);
    CHECK(TestModelRenderer()==0);
    CHECK(TestBlobRenderer()==0);
    CHECK(TestRopeRenderer()==0);
    CHECK(TestTrailQuadGeometry()==0);
    CHECK(TestTrailQuadMesh()==0);
    CHECK(TestParticleSheetSampling()==0);
    CHECK(TestAnimatedTrailMesh()==0);
    CHECK(TestTrailCardGeometry()==0);
    CHECK(TestTrailBatches()==0);
    CHECK(TestTrailRenderer()==0);
    CHECK(TestSpriteRenderer()==0);
    CHECK(TestSpriteMaterialDispatch()==0);
    CHECK(TestSpriteVisibilityCache()==0);
    CHECK(TestNormalLockOperator()==0);
    CHECK(TestNormalAlignInitializer()==0);
    CHECK(TestNormalOffsetInitializer()==0);
    CHECK(TestSimpleScalarRamps()==0);
    CHECK(TestRandomLinearRamp()==0);
    CHECK(TestRandomScalarOscillation()==0);
    CHECK(TestRandomVectorOscillation()==0);
    CHECK(TestRandomSplineRamp()==0);
    CHECK(TestRandomFadeIn()==0);
    CHECK(TestDirectionOrientation()==0);
    CHECK(TestDampenToCP()==0);
    CHECK(TestPositionLock()==0);
    CHECK(TestPositionLockOriginHistory()==0);
    CHECK(TestBoneLock()==0);
    CHECK(TestCPDistance()==0);
    CHECK(TestCPDistanceConfiguration()==0);
    CHECK(TestCPPercentage()==0);
    CHECK(TestCPPercentageAliasing()==0);
    CHECK(TestDistanceToCP()==0);
    CHECK(TestCPPlacement()==0);
    CHECK(TestCPOrientation()==0);
    CHECK(TestEmissionLifecycle()==0);
    CHECK(TestRestartLifecycle()==0);
    CHECK(TestCPOffset()==0);
    CHECK(TestCPRotationComposition()==0);
    CHECK(TestBoundsVolume()==0);
    CHECK(TestAverageScalar()==0);
    CHECK(TestCPDirectionVector()==0);
    CHECK(TestCPScalarRemap()==0);
    CHECK(TestCPVectorRemap()==0);
    CHECK(TestCPVelocityVector()==0);
    CHECK(TestCPSpeedRemap()==0);
    CHECK(TestParticleSpeedRemap()==0);
    CHECK(TestDirectionToCP()==0);
    CHECK(TestDotRemap()==0);
    CHECK(TestSequentialDifference()==0);
    CHECK(TestSimpleOscillation()==0);
    CHECK(TestFadeAndDecay()==0);
    CHECK(TestTracerFadeAndDecay()==0);
    CHECK(TestRandomFadeOut()==0);
    CHECK(TestEndCapLerp()==0);
    CHECK(TestInitialLerp()==0);
    CHECK(TestRadiusScale()==0);
    CHECK(TestColorFade()==0);
    CHECK(TestRandomColorLightingCache()==0);
    CHECK(TestRandomColorInitializer()==0);
    CHECK(TestRandomVectorFields()==0);
    CHECK(TestParticleRenderCull()==0);
    CHECK(TestParticleMeshBatchSizes()==0);
    CHECK(TestRopeSegmentData()==0);
    CHECK(TestRopeCardPacking<FastRopeVertex_t>()==0);
    CHECK(TestRopeCardPacking<FastRopeVertexNormal_t>()==0);
    CHECK(TestRopeCardPacking<FastRopeVertexNormalCacheAligned_t>()==0);
    CHECK(TestRopeContextSetup()==0);
    CHECK(TestRopeCardSampling()==0);
    CHECK(TestRopeSubdivision()==0);
    CHECK(TestPlaneCullOperator()==0);
    CHECK(TestMaxVelocityOperator()==0);
    CHECK(TestRemapVelocityOperator()==0);
    CHECK(TestRemapScalarOperator()==0);
    CHECK(TestNormalizeVectorOperator()==0);
    CHECK(TestClampOperators()==0);
    CHECK(TestSimpleFadeOperators()==0);
    CHECK(TestSimpleFadeComposition()==0);
    CHECK(TestPositionOffsetInitializer()==0);
    CHECK(TestWorldCollisionCache()==0);
    CHECK(TestWorldCollideConstraint()==0);
    CHECK(TestWorldIntersection()==0);
    CHECK(TestAlternateWorldIntersection()==0);
    CHECK(TestWorldCollisionResponse()==0);
    CHECK(TestWorldTraceConstraint()==0);
    CHECK(TestWorldTraceCacheOwnership()==0);
    CHECK(TestWorldTraceCachedHits()==0);
    CHECK(TestNoiseEmitter()==0);
    CHECK(TestContinuousEmitter()==0);
    CHECK(TestMaintainEmitter()==0);
    CHECK(TestBurstEmitter()==0);
    CHECK(TestGeneralSpinOperators()==0);
    CHECK(TestSpinUpdateOperator()==0);
    CHECK(TestBuiltinDecayOperators()==0);
    CHECK(TestAlphaVelocityDecayOperators()==0);
    CHECK(TestMaintainCountDecayOperator()==0);
    CHECK(TestRandomScalarInitializers()==0);
    CHECK(TestRandomYawFlip()==0);
    CHECK(TestSequenceInitializers()==0);
    CHECK(TestCPVelocityInitializers()==0);
    CHECK(TestBoxInitializer()==0);
    CHECK(TestSequenceLifetimeInitializer()==0);
    CHECK(TestSequenceFromControlPoint()==0);
    CHECK(TestSimulationChildren()==0);
    CHECK(TestParticleBounds()==0);
    CHECK(TestKillListPool()==0);
    CHECK(TestParentDeathEmission()==0);
    CHECK(TestKillCompaction()==0);
    CHECK(TestFirstFrame()==0);
    CHECK(TestDefinitionMaterialPrecache()==0);
    CHECK(TestManagerRegistration()==0);
    CHECK(TestDictionary()==0);
    CHECK(TestManagerState()==0);
    manager.SetLastSimulationTime(100.0f);
    CHECK(TestIdFactories()==0);
    CHECK(TestSelection()==0);
    CHECK(TestSheetLoading()==0);
    CHECK(TestManagerShutdown()==0);
    unsigned cases=0;
    const uint64 masks[]={0,1,uint64(1)<<1,uint64(1)<<62,uint64(1)<<63};
    const int seeds[]={0,7,-1,INT_MAX};
    for(uint64 mask:masks) for(int seed:seeds) for(int children=0;children<=1;++children)
    {
        CParticleSystemDefinition def;
        def.m_nMaxParticles=16;def.*Access(DefRead{})=mask;def.*Access(DefNonpos{})=2;
        def.m_flNoDrawTimeToGoToSleep=2.5f;
        def.*Access(ColorValue{})=Color(10,20,30,40);def.*Access(Normal{})=Vector(1,2,3);
        def.*Access(Radius{})=5.5f;def.*Access(Rotation{})=1.5f;def.*Access(Speed{})=-2.0f;
        def.*Access(Sequence{})=3;def.*Access(Sequence1{})=7;
        CUtlVector<CParticleOperatorInstance*> *lists[]={&def.m_Operators,&def.m_Renderers,&def.m_Initializers,&def.m_Emitters,&def.m_ForceGenerators,&def.m_Constraints};
        CUtlVector<size_t> *offsets[]={&def.m_nOperatorsCtxOffsets,&def.m_nRenderersCtxOffsets,&def.m_nInitializersCtxOffsets,&def.m_nEmittersCtxOffsets,&def.m_nForceGeneratorsCtxOffsets,&def.m_nConstraintsCtxOffsets};
        for(int n=0;n<6;++n) lists[n]->AddToTail(new ContextProbe(n));
        (def.*Access(SetupContext{}))();
        CHECK(def.*Access(ContextSize{})==96);
        for(int n=0;n<6;++n) CHECK((*offsets[n])[0]==n*16);
        CParticleSystemDefinition childDefinitions[2];
        auto *dictionary=manager.*Access(Dictionary{});
        for(int n=0;n<2;++n)
        {
            ConfigureDefinition(childDefinitions[n]);
            childDefinitions[n].*Access(DefRead{})=uint64(1)<<5;
            childDefinitions[n].*Access(DefNonpos{})=uint64(1)<<8;
        }
        DmObjectId_t childId{};reinterpret_cast<unsigned char*>(&childId)[0]=73;
        childDefinitions[1].*Access(DefinitionId{})=childId;
        dictionary->m_ParticleIdMap.RemoveAll();
        if(children) dictionary->m_ParticleIdMap.AddToTail(&childDefinitions[1]);
        if(children) for(int n=0;n<3;++n)
        {
            ParticleChildrenInfo_t info{};info.m_flDelay=n+0.5f;info.m_bUseNameBasedLookup=n!=2;info.m_bEndCap=n==2;
            info.m_Name=manager.FindOrAddParticleSystemIndex(n==0?"child_live":"child_missing");
            dictionary->m_ParticleNameMap[static_cast<UtlSymId_t>(info.m_Name)]=n==0?&childDefinitions[0]:nullptr;
            info.m_Id=childId;
            def.m_Children.AddToTail(info);
        }
        contextCalls=0;
        Collection c;
        (c.*Access(Init{}))(&def,1.25f,seed);
        CHECK(def.IsSheetSymbolCached() && contextCalls==6);
        CHECK(c.m_pDef.GetObject()==&def && def.FirstCollection()==&c);
        CHECK(c.m_flCurTime==-1.25f && c.m_flNextSleepTime==102.5f);
        for(int lane=0;lane<4;++lane) CHECK(SubFloat(c.m_fl4CurTime,lane)==-1.25f);
        if(seed) CHECK((c.*Access(Seed{}))==seed);
        CHECK((reinterpret_cast<uintptr_t>(c.m_pOperatorContextData)&15)==0);
        for(int n=0;n<96;++n) CHECK(c.m_pOperatorContextData[n]==n/16+1);
        const uint64 expectedRead=mask|(children?(uint64(1)<<5):0);
        CHECK((c.*Access(Read{}))==expectedRead);
        CHECK((c.*Access(Nonpos{}))==(uint64(2)|(children?(uint64(1)<<8):0)));
        int highest=0;for(int n=0;n<64;++n) if(expectedRead&(uint64(1)<<n)) highest=n;
        CHECK(c.m_nNumControlPointsAllocated==MIN(highest+2,64));
        for(int n=0;n<c.m_nNumControlPointsAllocated;++n)
        {
            auto &cp=c.m_pCPInfo[n].m_ControlPoint;auto &hit=c.m_pCPInfo[n].m_CPHitBox;
            CHECK(cp.m_Position==vec3_origin && cp.m_PrevPosition==vec3_origin);
            CHECK(cp.m_ForwardVector==Vector(0,1,0)&&cp.m_UpVector==Vector(0,0,1)&&cp.m_RightVector==Vector(1,0,0));
            CHECK(!cp.m_pObject&&!cp.m_pSnapshot&&cp.m_nParent==0);
            CHECK(hit.m_flLastUpdateTime==0&&hit.m_flPrevLastUpdateTime==0&&!hit.m_pHitBoxes&&!hit.m_pPrevBoxes&&!hit.m_nNumHitBoxes&&!hit.m_nNumPrevHitBoxes);
        }
        const float scalar[][2]={{1,1},{3,5.5f},{4,1.5f},{5,-2},{7,40*(1.0f/255)},{8,0},{9,3},{10,0.1f},{11,0},{12,0},{13,7},{16,1},{20,0},{23,1}};
        const float *values=c.*Access(Constants{});
        for(auto &pair:scalar) for(int lane=0;lane<4;++lane) CHECK(values[int(pair[0])*12+lane]==pair[1]);
        for(int lane=0;lane<12;++lane)
        {
            CHECK(values[lane]==0&&values[2*12+lane]==0&&values[22*12+lane]==1);
            CHECK(values[21*12+lane]==float(lane/4+1));
            CHECK(values[6*12+lane]==float((lane/4+1)*10)*(1.0f/255));
        }
        CHECK(!c.IsTranslucent()&&!c.IsTwoPass()&&!c.UsesFullFrameBufferTexture(false)&&!c.UsesPowerOfTwoFrameBufferTexture(false));
        if(children)
        {
            int expectedSeed=seed;
            auto *child=c.m_Children.m_pHead;
            CHECK(child&&child->m_pParent==&c&&child->m_flCurTime==-1.75f);
            CHECK(child->m_pDef.GetObject()==&childDefinitions[0]);
            if(expectedSeed) { expectedSeed=static_cast<int>(static_cast<uint32>(expectedSeed)+129u);CHECK((child->*Access(Seed{}))==expectedSeed); }
            child=child->m_pNext;
            CHECK(child&&child->m_pParent==&c&&child->m_flCurTime==-FLT_MAX&&!child->m_pNext);
            CHECK(child->m_pDef.GetObject()==&childDefinitions[1]);
            if(expectedSeed)
            {
                expectedSeed=static_cast<int>(static_cast<uint32>(expectedSeed)+129u);
                if(expectedSeed) expectedSeed=static_cast<int>(static_cast<uint32>(expectedSeed)+129u);
                CHECK((child->*Access(Seed{}))==expectedSeed);
            }
        }
        dictionary->m_ParticleIdMap.RemoveAll();
        if(children) dictionary->m_ParticleNameMap["child_live"]=nullptr;
        ++cases;
    }
    printf("%u full collection initialization fixtures passed with controlled manager dependencies\n",cases);
    return 0;
}
