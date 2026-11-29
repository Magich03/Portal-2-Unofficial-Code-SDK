#include "particles/particles.h"
#include "particle_dictionary.h"
#include "dmxloader/dmxelement.h"
#include "tier1/strtools.h"
#include <atomic>
#include <thread>

namespace
{
struct ParticleKillListSlot
{
    std::atomic<bool> busy{false};
    std::atomic<KillListItem_t *> data{nullptr};
    ~ParticleKillListSlot() { delete[] data.load(); }
};
ParticleKillListSlot particleKillLists[16];
}

void CParticleSystemMgr::AttachKillList(CParticleCollection *particles)
{
    for (;;)
    {
        for (auto &slot : particleKillLists)
        {
            bool expected = false;
            if (!slot.busy.compare_exchange_strong(expected, true, std::memory_order_acquire)) continue;
            auto *data = slot.data.load(std::memory_order_acquire);
            if (!data)
            {
                data = new KillListItem_t[MAX_PARTICLES_IN_A_SYSTEM];
                slot.data.store(data, std::memory_order_release);
            }
            particles->m_pParticleKillList = data;
            return;
        }
        std::this_thread::yield();
    }
}

void CParticleSystemMgr::DetachKillList(CParticleCollection *particles)
{
    if (!particles->m_pParticleKillList) return;
    for (auto &slot : particleKillLists)
    {
        if (slot.data.load(std::memory_order_acquire) != particles->m_pParticleKillList) continue;
        particles->m_pParticleKillList = nullptr;
        slot.busy.store(false, std::memory_order_release);
        return;
    }
}

void CParticleSystemMgr::PrecacheParticleSystem(int precacheIndex, const char *name)
{
    if (!name || !*name) return;
    auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
    UtlSymId_t symbol = names.Find(name);
    if (symbol == UTL_INVAL_SYMBOL)
    {
        Warning("Attempted to precache unknown particle system %s\n", name);
        symbol = names.Find("error");
    }
    auto &lookup = precacheIndex < 0 ? m_ClientPrecacheLookup : m_PrecacheLookup;
    const int index = precacheIndex < 0 ? -1 - precacheIndex : precacheIndex;
    while (lookup.Count() <= index) lookup.AddToTail(UTL_INVAL_SYMBOL);
    lookup[index] = symbol;
    if (auto *definition = FindParticleSystem(static_cast<ParticleSystemHandle_t>(symbol)))
        definition->Precache();
    else
        Warning("Attempted to precache unknown particle system %s\n", name);
}

CParticleSystemDefinition *CParticleSystemMgr::FindPrecachedParticleSystem(int precacheIndex)
{
    const auto &lookup = precacheIndex < 0 ? m_ClientPrecacheLookup : m_PrecacheLookup;
    const int index = precacheIndex < 0 ? -1 - precacheIndex : precacheIndex;
    return index < lookup.Count() ? FindParticleSystem(lookup[index]) : nullptr;
}

CParticleSystemDefinition *CParticleSystemMgr::FindParticleSystem(const char *name)
{
    auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
    return names.Defined(name) ? names[name] : nullptr;
}

ParticleSystemHandle_t CParticleSystemMgr::FindOrAddParticleSystemIndex(const char *name)
{
    if (!name) return UTL_INVAL_SYMBOL;
    auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
    const int oldCount = names.GetNumStrings();
    const UtlSymId_t index = names.AddString(name);
    if (index >= oldCount) names[index] = nullptr;
    return index;
}

const char *CParticleSystemMgr::GetParticleSystemNameFromIndex(ParticleSystemHandle_t index)
{
    auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
    if (index < 0 || index == UTL_INVAL_SYMBOL || index >= names.GetNumStrings()) return "Unknown";
    CParticleSystemDefinition *definition = names[static_cast<UtlSymId_t>(index)];
    return definition ? definition->m_Name.String() : "Unknown";
}

int CParticleSystemMgr::GetParticleSystemCount()
{
    return m_pParticleSystemDictionary->m_ParticleNameMap.GetNumStrings();
}

CParticleSystemDefinition *CParticleSystemMgr::FindParticleSystem(ParticleSystemHandle_t index)
{
    auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
    if (index < 0 || index == UTL_INVAL_SYMBOL || index >= names.GetNumStrings()) return nullptr;
    return names[static_cast<UtlSymId_t>(index)];
}

CParticleSystemDefinition *CParticleSystemMgr::FindParticleSystem(const DmObjectId_t &id)
{
    const auto &definitions = m_pParticleSystemDictionary->m_ParticleIdMap;
    const int count = definitions.Count();
    for (int index = 0; index < count; ++index)
    {
        CParticleSystemDefinition *definition = definitions[index];
        if (definition && IsUniqueIdEqual(definition->m_Id, id)) return definition;
    }
    return nullptr;
}

CParticleCollection *CParticleSystemMgr::CreateParticleCollection(ParticleSystemHandle_t index, float delay, int seed)
{
    if (index == UTL_INVAL_SYMBOL) return nullptr;
    CParticleSystemDefinition *definition = FindParticleSystem(index);
    if (!definition)
    {
        Warning("Attempted to create unknown particle system with unknown symbol\n");
        return nullptr;
    }
    auto *collection = new CParticleCollection;
    collection->Init(definition, delay, seed);
    return collection;
}

CParticleCollection *CParticleSystemMgr::CreateParticleCollection(const DmObjectId_t &id, float delay, int seed)
{
    if (!IsUniqueIdValid(id)) return nullptr;
    CParticleSystemDefinition *definition = FindParticleSystem(id);
    if (!definition)
    {
        char text[256];
        UniqueIdToString(id, text, sizeof(text));
        Warning("Attempted to create unknown particle system id %s\n", text);
        return nullptr;
    }
    auto *collection = new CParticleCollection;
    collection->Init(definition, delay, seed);
    return collection;
}

CParticleSystemDictionary::~CParticleSystemDictionary()
{
    m_ParticleIdMap.PurgeAndDeleteElements();
}

void CParticleSystemMgr::UncacheAllParticleSystems()
{
    m_PrecacheLookup.RemoveAll();
    m_ClientPrecacheLookup.RemoveAll();
    if (m_pParticleSystemDictionary)
    {
        const auto &ids = m_pParticleSystemDictionary->m_ParticleIdMap;
        for (int i = 0; i < ids.Count(); ++i)
            if (ids[i]) ids[i]->Uncache();
        auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
        for (int i = 0; i < names.GetNumStrings(); ++i)
            if (auto *definition = names[static_cast<UtlSymId_t>(i)]) definition->Uncache();
    }
    FlushAllSheets();
}

CParticleSystemMgr::~CParticleSystemMgr()
{
    // Sheet references must be invalidated before definitions and their operators.
    FlushAllSheets();
    delete m_pParticleSystemDictionary;
    m_pParticleSystemDictionary = nullptr;
}

void CParticleSystemDictionary::DestroyExistingElement(CDmxElement *element)
{
    if (!element) return;
    if (!element->GetValue<bool>("preventNameBasedLookup"))
    {
        const char *name=element->GetName();
        if (!m_ParticleNameMap.Defined(name)) return;
        delete m_ParticleNameMap[name];
        m_ParticleNameMap[name]=nullptr;
        return;
    }
    for (int i=0; i<m_ParticleIdMap.Count(); ++i)
    {
        CParticleSystemDefinition *definition=m_ParticleIdMap[i];
        if (definition && IsUniqueIdEqual(definition->GetId(),element->GetId()))
        {
            m_ParticleIdMap.FastRemove(i);
            delete definition;
            return;
        }
    }
}

CParticleSystemDefinition *CParticleSystemDictionary::AddParticleSystem(CDmxElement *element)
{
    if (!element || Q_stricmp(element->GetTypeString(),"DmeParticleSystemDefinition")) return nullptr;
    DestroyExistingElement(element);
    auto *definition=new CParticleSystemDefinition;
    if (element->GetValue<bool>("preventNameBasedLookup"))
        m_ParticleIdMap.AddToTail(definition);
    else m_ParticleNameMap[element->GetName()]=definition;
    definition->Read(element);
    return definition;
}
