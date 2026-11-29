#include "particles/particles.h"
#include "interfaces/interfaces.h"

void CParticleCollection::ResetParticleCache()
{
    if(!m_pCachedParticleBatches)return;
    const uint32 frame=g_pMaterialSystem->GetCurrentFrameCount();
    if(m_pCachedParticleBatches->m_nLastValidParticleCacheFrame==frame)return;
    m_pCachedParticleBatches->ClearBatches();
    m_pCachedParticleBatches->m_nLastValidParticleCacheFrame=frame;
}


CCachedParticleBatches *SelectRopeCardCache(CParticleCollection *particles)
{
    if(g_pMaterialSystem->GetThreadMode()==MATERIAL_SINGLE_THREADED || particles->m_pDef->m_bShouldSort)
        return nullptr;
    particles->ResetParticleCache();
    return particles->GetCachedParticleBatches();
}

CCachedParticleBatches *SelectParticleTrailCache(CParticleCollection *particles,bool spriteCard,bool usesVisibility)
{
    if(!spriteCard || usesVisibility)return nullptr;
    return SelectRopeCardCache(particles);
}
