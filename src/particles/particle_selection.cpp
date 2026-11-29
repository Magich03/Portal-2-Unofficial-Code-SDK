#include "particles/particles.h"

CParticleSystemDefinition *CParticleSystemDefinition::GetFallbackReplacementDefinition() const
{
    if (!HasFallback()) return nullptr;
    auto *definition = const_cast<CParticleSystemDefinition *>(this);
    if (!m_pFallback)
    {
        // This is a lazy reference cache; the referenced definition remains owned by the manager.
        definition->m_pFallback.Set(g_pParticleSystemMgr->FindParticleSystem(m_FallbackReplacementName.String()));
    }
    return definition->m_pFallback.GetObject();
}

int CParticleCollection::GetCurrentParticleDefCount(CParticleSystemDefinition *definition)
{
    int count = definition->m_nFallbackCurrentCount;
    while (definition->HasFallback())
    {
        definition = definition->GetFallbackReplacementDefinition();
        // Invalid fallback definitions must not turn a missing asset into a null dereference.
        if (!definition) break;
        count += definition->m_nFallbackCurrentCount;
    }
    return count;
}

bool CParticleCollection::Init(const char *name)
{
    if (!name) return false;
    CParticleSystemDefinition *definition = g_pParticleSystemMgr->FindParticleSystem(name);
    if (!definition)
    {
        Warning("Attempted to create unknown particle system type \"%s\"!\n", name);
        return false;
    }
    return Init(definition);
}

bool CParticleCollection::Init(CParticleSystemDefinition *definition)
{
    if (!definition) return false;
    if (definition->m_nMinCPULevel > g_pParticleSystemMgr->m_nCPULevel ||
        definition->m_nMinGPULevel > g_pParticleSystemMgr->m_nGPULevel) return false;

    float base = g_pParticleSystemMgr->m_flFallbackBase;
    const float multiplier = g_pParticleSystemMgr->m_flFallbackMultiplier;
    const float threshold = g_pParticleSystemMgr->m_flSimThresholdMs;
    int count = GetCurrentParticleDefCount(definition);
    const float milliseconds = g_pParticleSystemMgr->m_flLastSimulationDuration * 1000.0f;
    if (milliseconds > threshold)
        base += (milliseconds - threshold) * g_pParticleSystemMgr->m_flSimFallbackBaseMultiplier;
    while (definition->HasFallback() && count * multiplier + base >= definition->m_nFallbackMaxCount)
    {
        count -= definition->m_nFallbackCurrentCount;
        definition = definition->GetFallbackReplacementDefinition();
        if (!definition)
        {
            Warning("Particlelib: Missing precache for particle system type \"unknown\"!\n");
            definition = g_pParticleSystemMgr->FindParticleSystem("error");
            if (!definition) return false;
            break;
        }
    }
    Init(definition, 0.0f, 0);
    return m_pDef.GetObject() != nullptr;
}
