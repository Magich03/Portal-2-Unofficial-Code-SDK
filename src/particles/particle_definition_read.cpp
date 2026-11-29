#include "particles/particles.h"
#include "particle_dictionary.h"
#include "dmxloader/dmxelement.h"
#include "dmxloader/dmxloader.h"
#include "tier1/strtools.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterial.h"
#include "filesystem.h"
#include "tier1/utlbuffer.h"

extern IMaterialSystem *g_pMaterialSystem;

bool CParticleSystemMgr::ReadParticleConfigFile(CUtlBuffer &buffer, bool precache,
                                              bool decommitTempMemory, const char *fileName)
{
    return ReadParticleDefinitions(buffer, fileName, precache, decommitTempMemory);
}

bool CParticleSystemMgr::ReadParticleConfigFile(const char *fileName, bool precache,
                                              bool decommitTempMemory)
{
    if (!fileName || !g_pFullFileSystem) return false;
    if (*fileName == '!')
    {
        precache = true;
        ++fileName;
    }
    CUtlBuffer buffer;
    if (!g_pFullFileSystem->ReadFile(fileName, "GAME", buffer))
    {
        Warning("Unable to open particle configuration %s\n", fileName);
        return false;
    }
    return ReadParticleDefinitions(buffer, fileName, precache, decommitTempMemory);
}

bool CParticleSystemMgr::ReadParticleDefinitions(CUtlBuffer &buffer, const char *fileName,
                                               bool precache, bool decommitTempMemory)
{
    BeginDMXContext();
    CDmxElement *root = nullptr;
    if (!UnserializeDMX(buffer, &root, fileName))
    {
        Warning("Unable to read particle definitions from %s\n", fileName ? fileName : "buffer");
        EndDMXContext(decommitTempMemory);
        return false;
    }
    const auto addDefinition = [this, precache](CDmxElement *element)
    {
        auto *definition = m_pParticleSystemDictionary->AddParticleSystem(element);
        if (definition && precache)
        {
            definition->m_bAlwaysPrecache = true;
            if (m_bAllowPrecache) definition->Precache();
        }
    };
    bool loaded = false;
    if (root && !Q_stricmp(root->GetTypeString(), "DmeParticleSystemDefinition"))
    {
        addDefinition(root);
        loaded = true;
    }
    else if (root)
    {
        const auto *attribute = root->GetAttribute("particleSystemDefinitions");
        if (attribute && attribute->GetType() == AT_ELEMENT_ARRAY)
        {
            const auto &definitions = attribute->GetArray<CDmxElement *>();
            for (int i = 0; i < definitions.Count(); ++i) addDefinition(definitions[i]);
            loaded = true;
        }
    }
    if (root) CleanupDMX(root);
    EndDMXContext(decommitTempMemory);
    return loaded;
}

int g_nParticle_Multiplier=1;

const char *CParticleSystemDefinition::GetName() const
{
    return m_Name.String();
}

bool CParticleSystemDefinition::IsPrecached() const { return m_bIsPrecached; }
bool CParticleSystemDefinition::ShouldAlwaysPrecache() const { return m_bAlwaysPrecache; }

void CParticleSystemDefinition::Precache()
{
    if (m_bIsPrecached) return;
    // Set before following dependencies so shared and cyclic references terminate.
    m_bIsPrecached = true;
    if (g_pMaterialSystem)
    {
        m_Material.Init(g_pMaterialSystem->FindMaterial(m_MaterialName, TEXTURE_GROUP_OTHER, true));
        if (m_Material->IsErrorMaterial())
        {
            Warning("Particle material %s is unavailable; using debug/particleerror\n", m_Material->GetName());
            m_Material.Init(g_pMaterialSystem->FindMaterial("debug/particleerror", TEXTURE_GROUP_OTHER, true));
        }
        g_pParticleSystemMgr->FindOrLoadSheet(this, false);
        m_Material->GetColorModulation(&m_vecMaterialModulation.x, &m_vecMaterialModulation.y, &m_vecMaterialModulation.z);
        m_vecMaterialModulation.w = m_Material->GetAlphaModulation();
    }
    if (HasFallback())
        if (auto *fallback = GetFallbackReplacementDefinition()) fallback->Precache();
    for (int i = 0; i < m_Renderers.Count(); ++i) m_Renderers[i]->Precache();
    for (int i = 0; i < m_Children.Count(); ++i)
    {
        const auto &info = m_Children[i];
        auto *child = info.m_bUseNameBasedLookup ? g_pParticleSystemMgr->FindParticleSystem(info.m_Name)
                                               : g_pParticleSystemMgr->FindParticleSystem(info.m_Id);
        if (child) child->Precache();
    }
}

void CParticleSystemDefinition::Uncache()
{
    if (!m_bIsPrecached) return;
    m_bIsPrecached = false;
    m_Material.Shutdown();
    if (HasFallback())
        if (auto *fallback = GetFallbackReplacementDefinition()) fallback->Uncache();
    for (int i = 0; i < m_Renderers.Count(); ++i) m_Renderers[i]->Uncache();
    for (int i = 0; i < m_Children.Count(); ++i)
    {
        const auto &info = m_Children[i];
        auto *child = info.m_bUseNameBasedLookup ? g_pParticleSystemMgr->FindParticleSystem(info.m_Name)
                                               : g_pParticleSystemMgr->FindParticleSystem(info.m_Id);
        if (child) child->Uncache();
    }
}

void CParticleSystemDefinition::Read(CDmxElement *element)
{
    m_Name=element->GetName();
    CopyUniqueId(element->GetId(),&m_Id);
    element->UnpackIntoStructure(this,g_pParticleSystemMgr->GetParticleSystemDefinitionUnpackStructure());
    if (m_nInitialParticles<0) m_nInitialParticles=0;
    if (m_nMaxParticles<1) m_nMaxParticles=1;
    m_nMaxParticles=static_cast<int>(static_cast<uint32>(m_nMaxParticles)*static_cast<uint32>(g_nParticle_Multiplier));
    if (m_nMaxParticles>=5000) m_nMaxParticles=5000;
    if (m_flCullRadius>0 && static_cast<unsigned>(m_nCullControlPoint)<64)
        m_nControlPointReadMask|=uint64(1)<<m_nCullControlPoint;
    ParseOperators("renderers",FUNCTION_RENDERER,element,m_Renderers);
    ParseOperators("operators",FUNCTION_OPERATOR,element,m_Operators);
    ParseOperators("initializers",FUNCTION_INITIALIZER,element,m_Initializers);
    ParseOperators("emitters",FUNCTION_EMITTER,element,m_Emitters);
    ParseChildren(element);
    ParseOperators("forces",FUNCTION_FORCEGENERATOR,element,m_ForceGenerators);
    ParseOperators("constraints",FUNCTION_CONSTRAINT,element,m_Constraints);
    SetupContextData();
}

void CParticleSystemDefinition::ParseChildren(CDmxElement *element)
{
    const auto &children=element->GetArray<CDmxElement *>("children");
    for (int i=0; i<children.Count(); ++i)
    {
        CDmxElement *entry=children[i];
        if (!entry) continue;
        CDmxElement *definition=entry->GetValue<CDmxElement *>("child");
        if (!definition || Q_stricmp(definition->GetTypeString(),"DmeParticleSystemDefinition")) continue;
        ParticleChildrenInfo_t info{};
        entry->UnpackIntoStructure(&info,GetParticleChildUnpackStructure());
        info.m_bUseNameBasedLookup=!definition->GetValue<bool>("preventNameBasedLookup");
        if (info.m_bUseNameBasedLookup)
            info.m_Name=g_pParticleSystemMgr->FindOrAddParticleSystemIndex(definition->GetName());
        else CopyUniqueId(definition->GetId(),&info.m_Id);
        m_Children.AddToTail(info);
        g_pParticleSystemMgr->m_pParticleSystemDictionary->AddParticleSystem(definition);
    }
}
