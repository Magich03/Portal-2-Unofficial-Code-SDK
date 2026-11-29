#include "particles/particles.h"
#include "particle_dictionary.h"
extern int g_nParticle_Multiplier;
#include "dmxloader/dmxelement.h"
#include "dmxloader/dmxloader.h"
#include "tier1/utlbuffer.h"
#include "filesystem.h"
#include "dmx_test_filesystem.h"
#include "particle_operator_alias_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);std::exit(10);}}while(0)
CParticleSystemMgr manager;
CParticleSystemMgr *g_pParticleSystemMgr=&manager;
template<class Tag, typename Tag::Type Member> struct MemberAccess
{ friend typename Tag::Type Access(Tag) { return Member; } };
struct Cache {using Type=void(CParticleSystemDefinition::*)();friend Type Access(Cache);};
template struct MemberAccess<Cache,&CParticleSystemDefinition::Precache>;
struct Uncache {using Type=void(CParticleSystemDefinition::*)();friend Type Access(Uncache);};
template struct MemberAccess<Uncache,&CParticleSystemDefinition::Uncache>;
struct Cached {using Type=bool(CParticleSystemDefinition::*)()const;friend Type Access(Cached);};
template struct MemberAccess<Cached,&CParticleSystemDefinition::IsPrecached>;
struct Parse {using Type=void(CParticleSystemDefinition::*)(const char*,ParticleFunctionType_t,CDmxElement*,CUtlVector<CParticleOperatorInstance*>&);friend Type Access(Parse);};
template struct MemberAccess<Parse,&CParticleSystemDefinition::ParseOperators>;
struct Lists {using Type=CUtlVector<IParticleOperatorDefinition*> (CParticleSystemMgr::*)[PARTICLE_FUNCTION_COUNT];friend Type Access(Lists);};
template struct MemberAccess<Lists,&CParticleSystemMgr::m_ParticleOperators>;
struct Read {using Type=int CParticleSystemDefinition::*;friend Type Access(Read);};
template struct MemberAccess<Read,&CParticleSystemDefinition::m_nAttributeReadMask>;
struct Initial {using Type=int CParticleSystemDefinition::*;friend Type Access(Initial);};
template struct MemberAccess<Initial,&CParticleSystemDefinition::m_nInitialAttributeReadMask>;
struct Updated {using Type=int CParticleSystemDefinition::*;friend Type Access(Updated);};
template struct MemberAccess<Updated,&CParticleSystemDefinition::m_nPerParticleUpdatedAttributeMask>;
struct Initialized {using Type=int CParticleSystemDefinition::*;friend Type Access(Initialized);};
template struct MemberAccess<Initialized,&CParticleSystemDefinition::m_nPerParticleInitializedAttributeMask>;
struct CP {using Type=uint64 CParticleSystemDefinition::*;friend Type Access(CP);};
template struct MemberAccess<CP,&CParticleSystemDefinition::m_nControlPointReadMask>;
struct Nonpos {using Type=uint64 CParticleSystemDefinition::*;friend Type Access(Nonpos);};
template struct MemberAccess<Nonpos,&CParticleSystemDefinition::m_nControlPointNonPositionalMask>;
static int deleted=0;
class ParsedOperator : public CParticleOperatorInstance
{
public:
    int parameter=0;bool idRead=false;CParticleSystemDefinition *parent=nullptr;
    int precaches=0, uncaches=0;
    void Precache() override { CHECK((parent->*Access(Cached{}))()); ++precaches; }
    void Uncache() override { CHECK(!(parent->*Access(Cached{}))()); ++uncaches; }
    ParsedOperator()
    {
        m_flOpStartFadeInTime=m_flOpEndFadeInTime=m_flOpStartFadeOutTime=m_flOpEndFadeOutTime=m_flOpFadeOscillatePeriod=0;
        m_flOpTimeOffsetMin=m_flOpTimeOffsetMax=0;m_nOpTimeOffsetSeed=m_nOpStrengthScaleSeed=m_nOpTimeScaleSeed=0;
        m_flOpStrengthMinScale=m_flOpStrengthMaxScale=m_flOpTimeScaleMin=m_flOpTimeScaleMax=1;
        m_nOpEndCapState=-1;m_bStrengthFastPath=false;
    }
    ~ParsedOperator() override {++deleted;}
    void InitParams(CParticleSystemDefinition *definition) override
    {parent=definition;if(parameter>0)m_flOpStartFadeInTime=float(parameter);}
    size_t GetRequiredContextBytes() const override {return 17;}
    uint32 GetWrittenAttributes() const override {return 8;}
    uint32 GetReadAttributes() const override {return 32|(idRead?2048:0);}
    uint32 GetReadInitialAttributes() const override {return 16;}
    uint64 GetReadControlPointMask() const override {return (uint64(1)<<63)|1;}
    uint64 GetNonPositionalControlPointMask() const override {return uint64(1)<<62;}
};
static const DmxElementUnpackStructure_t fields[]={
    {"parameter","0",AT_INT,offsetof(ParsedOperator,parameter),sizeof(int),-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0},
    {nullptr,nullptr,AT_UNKNOWN,0,0,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0}
};
class Factory : public IParticleOperatorDefinition
{
public:
    const char *name="native";bool nullInstance=false,noSchema=false,idRead=false;
    mutable int calls=0;mutable DmObjectId_t received{};
    const char *GetName() const override {return name;}
    CParticleOperatorInstance *CreateInstance(const DmObjectId_t &id) const override
    {++calls;received=id;if(nullInstance)return nullptr;auto *result=new ParsedOperator;result->idRead=idRead;return result;}
    const DmxElementUnpackStructure_t *GetUnpackStructure() const override {return noSchema?nullptr:fields;}
    ParticleOperatorId_t GetId() const override {return OPERATOR_GENERIC;}
    uint32 GetFilter() const override {return 0;}
    bool IsObsolete() const override {return false;}
};
struct ContextSize {using Type=size_t CParticleSystemDefinition::*;friend Type Access(ContextSize);};
template struct MemberAccess<ContextSize,&CParticleSystemDefinition::m_nContextDataSize>;
struct InitialCount {using Type=int CParticleSystemDefinition::*;friend Type Access(InitialCount);};
template struct MemberAccess<InitialCount,&CParticleSystemDefinition::m_nInitialParticles>;
struct Dictionary {using Type=CParticleSystemDictionary* CParticleSystemMgr::*;friend Type Access(Dictionary);};
template struct MemberAccess<Dictionary,&CParticleSystemMgr::m_pParticleSystemDictionary>;
struct PrecacheLookup {using Type=CUtlVector<ParticleSystemHandle_t> CParticleSystemMgr::*;friend Type Access(PrecacheLookup);};
template struct MemberAccess<PrecacheLookup,&CParticleSystemMgr::m_PrecacheLookup>;
struct ClientPrecacheLookup {using Type=CUtlVector<ParticleSystemHandle_t> CParticleSystemMgr::*;friend Type Access(ClientPrecacheLookup);};
template struct MemberAccess<ClientPrecacheLookup,&CParticleSystemMgr::m_ClientPrecacheLookup>;
class Collection:public CParticleCollection {public:Collection()=default;};
void TestDefinitionRead()
{
    auto *dictionary=manager.*Access(Dictionary{});auto &lists=manager.*Access(Lists{});
    const char *keys[]={"renderers","operators","initializers","emitters",nullptr,"forces","constraints"};
    Factory factory;factory.idRead=true;
    for(int type=0;type<PARTICLE_FUNCTION_COUNT;++type)if(keys[type])manager.AddParticleOperator(static_cast<ParticleFunctionType_t>(type),&factory);
    const int maxima[]={-2,1,49,6000},initials[]={-7,0,3,7000};unsigned cases=0;
    for(int byId=0;byId<2;++byId)for(int multiplier=0;multiplier<3;++multiplier)
    for(int max:maxima)for(int initial:initials)
    {
        g_nParticle_Multiplier=multiplier;BeginDMXContext();
        auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("loaded_root");
        root->SetValue("preventNameBasedLookup",bool(byId));root->SetValue("max_particles",max);root->SetValue("initial_particles",initial);
        root->SetValue("cull_radius",5.0f);root->SetValue("cull_control_point",63);
        for(int type=0;type<PARTICLE_FUNCTION_COUNT;++type)if(keys[type])
        {
            auto *op=CreateDmxElement("operator");op->SetValue("functionName","native");op->SetValue("parameter",type+1);
            root->AddAttribute(keys[type])->GetArrayForEdit<CDmxElement*>().AddToTail(op);
        }
        auto *child=CreateDmxElement("DmeParticleSystemDefinition");child->SetName("loaded_child");
        child->SetValue("preventNameBasedLookup",bool(!byId));
        auto *entry=CreateDmxElement("child");entry->SetValue("child",child);entry->SetValue("delay",2.5f);entry->SetValue("end cap effect",true);
        auto &children=root->AddAttribute("children")->GetArrayForEdit<CDmxElement*>();children.AddToTail(entry);
        children.AddToTail(nullptr);children.AddToTail(CreateDmxElement("child"));
        auto *definition=dictionary->AddParticleSystem(root);CHECK(definition);
        CHECK(!strcmp(definition->GetName(),"loaded_root")&&IsUniqueIdEqual(definition->GetId(),root->GetId()));
        const int scaled=(max<1?1:max)*multiplier;
        CHECK(definition->m_nMaxParticles==(scaled>5000?5000:scaled));
        CHECK((definition->*Access(InitialCount{}))==(initial<0?0:initial));
        CHECK((definition->*Access(ContextSize{}))==192);
        CHECK(definition->m_Children.Count()==1);
        const auto &info=definition->m_Children[0];CHECK(info.m_flDelay==2.5f&&info.m_bEndCap);
        CHECK(info.m_bUseNameBasedLookup==bool(byId));
        CHECK(byId?manager.FindParticleSystem(info.m_Name)!=nullptr:manager.FindParticleSystem(info.m_Id)!=nullptr);
        if(byId)CHECK(manager.FindParticleSystem(root->GetId())==definition);
        else CHECK(manager.FindParticleSystem("LOADED_ROOT")==definition);
        CUtlVector<CParticleOperatorInstance*> *groups[]={&definition->m_Operators,&definition->m_Renderers,&definition->m_Initializers,&definition->m_Emitters,&definition->m_ForceGenerators,&definition->m_Constraints};
        CUtlVector<size_t> *offsets[]={&definition->m_nOperatorsCtxOffsets,&definition->m_nRenderersCtxOffsets,&definition->m_nInitializersCtxOffsets,&definition->m_nEmittersCtxOffsets,&definition->m_nForceGeneratorsCtxOffsets,&definition->m_nConstraintsCtxOffsets};
        for(int i=0;i<6;++i){CHECK(groups[i]->Count()==1&&offsets[i]->Count()==1&&(*offsets[i])[0]==i*32);CHECK(static_cast<ParsedOperator*>((*groups[i])[0])->parent==definition);}
        auto *childDefinition=byId?manager.FindParticleSystem(info.m_Name):manager.FindParticleSystem(info.m_Id);
        ParticleChildrenInfo_t backlink{};
        backlink.m_bUseNameBasedLookup=!byId;
        if(byId)CopyUniqueId(root->GetId(),&backlink.m_Id);
        else backlink.m_Name=manager.FindOrAddParticleSystemIndex("loaded_root");
        childDefinition->m_Children.AddToTail(backlink);
        CHECK(!(definition->*Access(Cached{}))()&&!(childDefinition->*Access(Cached{}))());
        CHECK(!definition->ShouldAlwaysPrecache());
        (definition->*Access(Cache{}))();(definition->*Access(Cache{}))();
        CHECK((definition->*Access(Cached{}))()&&(childDefinition->*Access(Cached{}))());
        (manager.*Access(PrecacheLookup{})).AddToTail(7);
        (manager.*Access(ClientPrecacheLookup{})).AddToTail(9);
        definition->CacheSheetSymbol(3);childDefinition->CacheSheetSymbol(4);
        manager.UncacheAllParticleSystems();manager.UncacheAllParticleSystems();
        CHECK((manager.*Access(PrecacheLookup{})).Count()==0);
        CHECK((manager.*Access(ClientPrecacheLookup{})).Count()==0);
        CHECK(!definition->IsSheetSymbolCached()&&!childDefinition->IsSheetSymbolCached());
        CHECK(!(definition->*Access(Cached{}))()&&!(childDefinition->*Access(Cached{}))());
        for(int i=0;i<6;++i)
        {
            auto *op=static_cast<ParsedOperator*>((*groups[i])[0]);
            CHECK(op->precaches==(i==1?1:0)&&op->uncaches==(i==1?1:0));
        }
        CUtlReference<CParticleSystemDefinition> old;old.Set(definition);
        auto *replacement=dictionary->AddParticleSystem(root);CHECK(replacement&&!old);
        dictionary->DestroyExistingElement(root);dictionary->DestroyExistingElement(child);
        CleanupDMX(root);EndDMXContext(true);++cases;
    }
    g_nParticle_Multiplier=1;
    for(int type=0;type<PARTICLE_FUNCTION_COUNT;++type)if(keys[type])lists[type].Purge();
    CHECK(dictionary->m_ParticleIdMap.Count()==0);
    printf("%u real definition loading/replacement fixtures passed with all operator lists and recursive children\n",cases);
}
struct LoadDefinitions {using Type=bool(CParticleSystemMgr::*)(CUtlBuffer&,const char*,bool,bool);friend Type Access(LoadDefinitions);};
template struct MemberAccess<LoadDefinitions,&CParticleSystemMgr::ReadParticleDefinitions>;
void TestDefinitionBuffers()
{
    unsigned cases=0;
    for(int text=0;text<2;++text)for(int allow=0;allow<2;++allow)
    for(int precache=0;precache<2;++precache)for(int decommit=0;decommit<2;++decommit)
    for(int shape=0;shape<5;++shape)
    {
        CHECK(manager.Init(nullptr,bool(allow)));
        BeginDMXContext();
        auto *root=CreateDmxElement(shape==0?"DmeParticleSystemDefinition":"container");
        root->SetName("buffer_effect");
        if(shape==1)
        {
            auto *effect=CreateDmxElement("DmeParticleSystemDefinition");effect->SetName("buffer_effect");
            auto &array=root->AddAttribute("particleSystemDefinitions")->GetArrayForEdit<CDmxElement*>();
            array.AddToTail(effect);array.AddToTail(nullptr);array.AddToTail(CreateDmxElement("wrong_type"));
        }
        if(shape==2)root->SetValue("particleSystemDefinitions",17);
        if(shape==4)root->AddAttribute("particleSystemDefinitions")->GetArrayForEdit<CDmxElement*>();
        CUtlBuffer buffer(0,0,text?CUtlBuffer::TEXT_BUFFER:0);
        CHECK(SerializeDMX(buffer,root));CleanupDMX(root);EndDMXContext(true);
        CHECK(manager.ReadParticleConfigFile(buffer,bool(precache),bool(decommit),"fixture.pcf")==(shape<2||shape==4));
        auto *definition=manager.FindParticleSystem("buffer_effect");
        CHECK((definition!=nullptr)==(shape<2));
        if(definition)
        {
            CHECK(definition->ShouldAlwaysPrecache()==bool(precache));
            CHECK((definition->*Access(Cached{}))()==bool(precache&&allow));
            (definition->*Access(Uncache{}))();
            BeginDMXContext();auto *key=CreateDmxElement("DmeParticleSystemDefinition");key->SetName("buffer_effect");
            (manager.*Access(Dictionary{}))->DestroyExistingElement(key);CleanupDMX(key);EndDMXContext(true);
        }
        ++cases;
    }
    CUtlBuffer corrupt;corrupt.PutString("not a DMX file");
    CHECK(!(manager.*Access(LoadDefinitions{}))(corrupt,"corrupt.pcf",true,true));
    CHECK(manager.Init(nullptr,true));
    printf("%u text/binary definition-buffer fixtures and malformed input passed\n",cases);
}
class ParticleFileSystem : public DmxFileSystem
{
public:
    CUtlBuffer *data=nullptr;bool fail=false;int reads=0;
    bool ReadFile(const char *name,const char *path,CUtlBuffer &buffer,int limit,int offset,FSAllocFunc_t alloc) override
    {
        CHECK(!strcmp(name,"effects.pcf")&&!strcmp(path,"GAME"));
        CHECK(!limit&&!offset&&!alloc&&!buffer.IsText());++reads;
        if(fail)return false;
        buffer.Put(data->Base(),data->TellPut());return true;
    }
};
void TestDefinitionFiles()
{
    ParticleFileSystem host;g_pFullFileSystem=&host;
    BeginDMXContext();auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("file_effect");
    CUtlBuffer data;CHECK(SerializeDMX(data,root));CleanupDMX(root);EndDMXContext(true);host.data=&data;
    for(int prefix=0;prefix<2;++prefix)for(int request=0;request<2;++request)
    for(int allow=0;allow<2;++allow)for(int decommit=0;decommit<2;++decommit)
    {
        CHECK(manager.Init(nullptr,bool(allow)));
        CHECK(manager.ReadParticleConfigFile(prefix?"!effects.pcf":"effects.pcf",bool(request),bool(decommit)));
        auto *definition=manager.FindParticleSystem("file_effect");CHECK(definition);
        CHECK(definition->ShouldAlwaysPrecache()==bool(prefix||request));
        CHECK((definition->*Access(Cached{}))()==bool((prefix||request)&&allow));
        (definition->*Access(Uncache{}))();
    }
    CHECK(host.reads==16);host.fail=true;
    CHECK(!manager.ReadParticleConfigFile("effects.pcf",true));
    CHECK(!manager.ReadParticleConfigFile(nullptr,true));
    CHECK(host.reads==17);
    BeginDMXContext();auto *key=CreateDmxElement("DmeParticleSystemDefinition");key->SetName("file_effect");
    (manager.*Access(Dictionary{}))->DestroyExistingElement(key);CleanupDMX(key);EndDMXContext(true);
    g_pFullFileSystem=nullptr;CHECK(!manager.ReadParticleConfigFile("effects.pcf",true));
    CHECK(manager.Init(nullptr,true));
    printf("16 filename entry cases plus failed reads and missing filesystem passed\n");
}
void TestPrecacheIndices()
{
    manager.UncacheAllParticleSystems();
    CHECK(!manager.FindPrecachedParticleSystem(0)&&!manager.FindPrecachedParticleSystem(-1));
    CHECK(manager.Init(nullptr,false));
    auto *dictionary=manager.*Access(Dictionary{});
    BeginDMXContext();
    auto *root=CreateDmxElement("DmeParticleSystemDefinition");root->SetName("indexed_effect");
    auto *error=CreateDmxElement("DmeParticleSystemDefinition");error->SetName("error");
    auto *definition=dictionary->AddParticleSystem(root);
    const int indices[]={0,1,7,32,127,-1,-2,-8,-33,-128};
    for(int index:indices)
    {
        manager.PrecacheParticleSystem(index,"INDEXED_EFFECT");
        CHECK(manager.FindPrecachedParticleSystem(index)==definition);
        CHECK((definition->*Access(Cached{}))());
    }
    CHECK(!manager.FindPrecachedParticleSystem(3)&&!manager.FindPrecachedParticleSystem(-4));
    CHECK(!manager.FindPrecachedParticleSystem(128)&&!manager.FindPrecachedParticleSystem(-129));
    manager.PrecacheParticleSystem(3,nullptr);manager.PrecacheParticleSystem(-4,"");
    CHECK(!manager.FindPrecachedParticleSystem(3)&&!manager.FindPrecachedParticleSystem(-4));
    manager.PrecacheParticleSystem(3,"unregistered");CHECK(!manager.FindPrecachedParticleSystem(3));
    auto *fallback=dictionary->AddParticleSystem(error);
    manager.PrecacheParticleSystem(3,"unregistered");CHECK(manager.FindPrecachedParticleSystem(3)==fallback);
    CHECK((fallback->*Access(Cached{}))());
    manager.FindOrAddParticleSystemIndex("reserved_empty");
    manager.PrecacheParticleSystem(-4,"reserved_empty");CHECK(!manager.FindPrecachedParticleSystem(-4));
    auto *replacement=dictionary->AddParticleSystem(root);
    for(int index:indices)CHECK(manager.FindPrecachedParticleSystem(index)==replacement);
    manager.PrecacheParticleSystem(-1,"indexed_effect");
    CHECK((replacement->*Access(Cached{}))());
    manager.UncacheAllParticleSystems();
    for(int index:indices)CHECK(!manager.FindPrecachedParticleSystem(index));
    CHECK(!(replacement->*Access(Cached{}))()&&!(fallback->*Access(Cached{}))());
    dictionary->DestroyExistingElement(root);dictionary->DestroyExistingElement(error);
    CleanupDMX(root);CleanupDMX(error);EndDMXContext(true);
    CHECK(manager.Init(nullptr,true));
    printf("Precache indices: sparse server/client slots, fallback, replacement and cleanup passed\n");
}
int main()
{
    manager.UncacheAllParticleSystems();
    CHECK(manager.Init(nullptr,true));auto &lists=manager.*Access(Lists{});
    unsigned cases=0;
    for(int type=0;type<PARTICLE_FUNCTION_COUNT;++type)if(type!=FUNCTION_CHILDREN)
    for(int mode=0;mode<5;++mode)for(int withId=0;withId<2;++withId)
    {
        Factory first,duplicate;first.idRead=withId;first.noSchema=mode==2;first.nullInstance=mode==3;
        manager.AddParticleOperator(static_cast<ParticleFunctionType_t>(type),&first);
        manager.AddParticleOperator(static_cast<ParticleFunctionType_t>(type),&duplicate);
        BeginDMXContext();auto *root=CreateDmxElement("definition");auto *entry=CreateDmxElement("operator");
        entry->SetValue("functionName",mode==4?"missing":"NATIVE");
        if(mode==1)entry->SetValue("parameter",7);
        auto &entries=root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>();entries.AddToTail(entry);
        CParticleSystemDefinition definition;CUtlVector<CParticleOperatorInstance*> output;
        (definition.*Access(Parse{}))("operators",static_cast<ParticleFunctionType_t>(type),root,output);
        const bool created=mode!=3&&mode!=4;
        CHECK(output.Count()==int(created)&&duplicate.calls==0&&first.calls==(mode==4?0:1));
        if(first.calls)CHECK(IsUniqueIdEqual(first.received,entry->GetId()));
        if(created)
        {
            auto *op=static_cast<ParsedOperator*>(output[0]);CHECK(op->parent==&definition);
            CHECK(op->parameter==(mode==1?7:0)&&op->m_bStrengthFastPath==(mode!=1));
            const bool initializer=type==FUNCTION_INITIALIZER||type==FUNCTION_EMITTER;
            CHECK((definition.*Access(Read{}))==(32|(withId?2048:0)));
            CHECK((definition.*Access(Updated{}))==(initializer?0:8));
            CHECK((definition.*Access(Initialized{}))==((initializer?8:0)|(withId?2048:0)));
            CHECK((definition.*Access(Initial{}))==((initializer?0:16)|(withId?2048:0)));
            CHECK((definition.*Access(CP{}))==((uint64(1)<<63)|1));
            CHECK((definition.*Access(Nonpos{}))==(uint64(1)<<62));
        }
        output.PurgeAndDeleteElements();CleanupDMX(root);EndDMXContext(true);lists[type].Purge();++cases;
    }
    for(const auto &alias:nativeAliases)
    {
        Factory factory;factory.name=alias[1];manager.AddParticleOperator(FUNCTION_OPERATOR,&factory);
        BeginDMXContext();auto *root=CreateDmxElement("definition");auto *entry=CreateDmxElement("operator");
        entry->SetValue("functionName",alias[0]);root->AddAttribute("operators")->GetArrayForEdit<CDmxElement*>().AddToTail(entry);
        CParticleSystemDefinition definition;CUtlVector<CParticleOperatorInstance*> output;
        (definition.*Access(Parse{}))("operators",FUNCTION_OPERATOR,root,output);
        CHECK(output.Count()==1&&factory.calls==1);
        CHECK(!strcmp(root->GetValueString("functionName"),alias[1]));
        CHECK(!strcmp(entry->GetValueString("functionName"),alias[0]));
        output.PurgeAndDeleteElements();CleanupDMX(root);EndDMXContext(true);lists[FUNCTION_OPERATOR].Purge();++cases;
    }
    BeginDMXContext();auto *root=CreateDmxElement("definition");CParticleSystemDefinition definition;CUtlVector<CParticleOperatorInstance*> output;
    (definition.*Access(Parse{}))("operators",FUNCTION_OPERATOR,root,output);
    root->SetValue("operators",42);(definition.*Access(Parse{}))("operators",FUNCTION_OPERATOR,root,output);
    CHECK(output.Count()==0);CleanupDMX(root);EndDMXContext(true);
    CHECK(deleted==36+53);
    TestDefinitionRead();
    TestDefinitionBuffers();
    TestDefinitionFiles();
    TestPrecacheIndices();
    printf("%u operator parsing fixtures passed, including all 53 native aliases\n",cases);
}
