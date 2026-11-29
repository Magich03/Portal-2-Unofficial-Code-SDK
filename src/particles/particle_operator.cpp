#include "particles/particles.h"
#include "tier0/memalloc.h"
#include <climits>

KillListItem_t *CParticleOperatorInstance::GetParentKillList(CParticleCollection *particles,
                                                          int &count) const
{
    if (!particles->m_pParent)
    {
        count = 0;
        return nullptr;
    }
    count = particles->m_pParent->m_nNumParticlesToKill;
    return particles->m_pParent->m_pParticleKillList;
}

void *CParticleOperatorInstance::operator new(size_t bytes)
{
    return MemAlloc_AllocAligned(bytes, 16);
}

void *CParticleOperatorInstance::operator new(size_t bytes, int, const char *file, int line)
{
    return MemAlloc_AllocAlignedFileLine(bytes, 16, file, line);
}

void CParticleOperatorInstance::operator delete(void *memory)
{
    MemAlloc_FreeAligned(memory);
}

void CParticleOperatorInstance::operator delete(void *memory, int, const char *file, int line)
{
    MemAlloc_FreeAligned(memory, file, line);
}

void CParticleOperatorInstance::InitNewParticles(CParticleCollection *particles, int first, int count,
    int writeMask, void *context) const
{
    if (first < 0 || count <= 0 || count > INT_MAX - first) return;
    if (count < 16)
    {
        InitNewParticlesScalar(particles, first, count, writeMask, context);
        return;
    }
    if (first & 3)
    {
        const int head = 4 - (first & 3);
        InitNewParticlesScalar(particles, first, head, writeMask, context);
        first += head;
        count -= head;
    }
    const int blocks = count / 4;
    if (blocks)
    {
        InitNewParticlesBlock(particles, first / 4, blocks, writeMask, context);
        first += blocks * 4;
        count -= blocks * 4;
    }
    if (count) InitNewParticlesScalar(particles, first, count, writeMask, context);
}

void CParticleOperatorInstance::CheckForFastPath()
{
    m_bStrengthFastPath =
        m_flOpStartFadeInTime == 0.0f &&
        m_flOpEndFadeOutTime == 0.0f &&
        m_flOpStartFadeOutTime == 0.0f &&
        m_flOpTimeOffsetMin == 0.0f && m_flOpTimeOffsetMax == 0.0f &&
        m_flOpTimeScaleMin == 1.0f && m_flOpTimeScaleMax == 1.0f &&
        m_flOpStrengthMaxScale == 1.0f && m_flOpStrengthMinScale == 1.0f &&
        m_nOpEndCapState == -1;
}
