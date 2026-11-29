#include "bitmap/psheet.h"
#include "particles/particles.h"
#include "tier0/memalloc.h"
#include <cfloat>
#include <cstdint>

void CParticleCollection::Init(CParticleSystemDefinition *definition, float delay, int randomSeed)
{
    m_pDef.Set(definition);
    LinkIntoDefList();
    m_pRenderable = nullptr;
    InitStorage(definition);
    m_Sheet.Set(g_pParticleSystemMgr->FindOrLoadSheet(definition, false));
    m_bTriedLoadingSheet = false;
    m_bIsScrubbable = randomSeed != 0;
    m_nRandomSeed = randomSeed ? randomSeed : static_cast<int>(
        static_cast<uint32>(reinterpret_cast<uintptr_t>(this)) + Plat_MSTime());

    SetAttributeToConstant(PARTICLE_ATTRIBUTE_XYZ, 0, 0, 0);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_PREV_XYZ, 0, 0, 0);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_LIFE_DURATION, 1);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_RADIUS, definition->m_flConstantRadius);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_ROTATION, definition->m_flConstantRotation);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_ROTATION_SPEED, definition->m_flConstantRotationSpeed);
    const float colorScale = 1.0f / 255.0f;
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_TINT_RGB, definition->m_ConstantColor.r() * colorScale,
        definition->m_ConstantColor.g() * colorScale, definition->m_ConstantColor.b() * colorScale);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_ALPHA, definition->m_ConstantColor.a() * colorScale);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_CREATION_TIME, 0);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER, static_cast<float>(definition->m_nConstantSequenceNumber));
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1, static_cast<float>(definition->m_nConstantSequenceNumber1));
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_TRAIL_LENGTH, 0.1f);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_PARTICLE_ID, 0);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_YAW, 0);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_ALPHA2, 1);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_PITCH, 0);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_NORMAL, definition->m_ConstantNormal.x,
        definition->m_ConstantNormal.y, definition->m_ConstantNormal.z);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_GLOW_RGB, 1, 1, 1);
    SetAttributeToConstant(PARTICLE_ATTRIBUTE_GLOW_ALPHA, 1);

    m_flCurTime = -delay;
    m_fl4CurTime = ReplicateX4(m_flCurTime);
    if (definition->m_nContextDataSize)
        m_pOperatorContextData = static_cast<uint8 *>(MemAlloc_AllocAligned(definition->m_nContextDataSize, 16));
    m_flNextSleepTime = g_pParticleSystemMgr->GetLastSimulationTime() + definition->m_flNoDrawTimeToGoToSleep;
    m_nControlPointReadMask = definition->m_nControlPointReadMask;
    m_nControlPointNonPositionalMask = definition->m_nControlPointNonPositionalMask;

    const int childCount = definition->m_Children.Count();
    for (int index = 0; index < childCount; ++index)
    {
        if (randomSeed) randomSeed = static_cast<int>(static_cast<uint32>(randomSeed) + 129u);
        const ParticleChildrenInfo_t &info = definition->m_Children[index];
        const float childDelay = info.m_flDelay - m_flCurTime;
        CParticleCollection *child = info.m_bUseNameBasedLookup
            ? g_pParticleSystemMgr->CreateParticleCollection(info.m_Name, childDelay, randomSeed)
            : g_pParticleSystemMgr->CreateParticleCollection(info.m_Id, childDelay, randomSeed);
        if (!child) continue;
        child->m_pParent = this;
        m_Children.AddToTail(child);
        m_nControlPointReadMask |= child->m_nControlPointReadMask;
        m_nControlPointNonPositionalMask |= child->m_nControlPointNonPositionalMask;
        if (info.m_bEndCap) child->m_flCurTime = -FLT_MAX;
    }

    m_bIsTranslucent = ComputeIsTranslucent();
    m_bIsTwoPass = ComputeIsTwoPass();
    m_bIsBatchable = ComputeIsBatchable();
    m_bIsOrderImportant = ComputeIsOrderImportant();
    m_bRunForParentApplyKillList = ComputeRunForParentApplyKillList();
    LabelTextureUsage();
    m_bAnyUsesPowerOfTwoFrameBufferTexture = ComputeUsesPowerOfTwoFrameBufferTexture();
    m_bAnyUsesFullFrameBufferTexture = ComputeUsesFullFrameBufferTexture();
    m_bInEndCap = false;

    int highest = MAX_PARTICLE_CONTROL_POINTS - 1;
    while (highest > 0 && !(m_nControlPointReadMask & (uint64(1) << highest))) --highest;
    m_nNumControlPointsAllocated = MIN(highest + 2, MAX_PARTICLE_CONTROL_POINTS);
    m_pCPInfo = new CParticleCPInfo[m_nNumControlPointsAllocated];
    for (int index = 0; index < m_nNumControlPointsAllocated; ++index)
    {
        CParticleControlPoint &point = m_pCPInfo[index].m_ControlPoint;
        point.m_Position.Init(); point.m_PrevPosition.Init();
        point.m_ForwardVector.Init(0, 1, 0);
        point.m_UpVector.Init(0, 0, 1);
        point.m_RightVector.Init(1, 0, 0);
        point.m_pObject = nullptr; point.m_nParent = 0; point.m_pSnapshot = nullptr;
        // Native initialization clears these after constructing the hitbox owner.
        m_pCPInfo[index].m_CPHitBox.m_flLastUpdateTime = 0;
        m_pCPInfo[index].m_CPHitBox.m_flPrevLastUpdateTime = 0;
    }

    CUtlVector<CParticleOperatorInstance *> *lists[] = { &definition->m_Operators,
        &definition->m_Renderers, &definition->m_Initializers, &definition->m_Emitters,
        &definition->m_ForceGenerators, &definition->m_Constraints };
    CUtlVector<size_t> *offsets[] = { &definition->m_nOperatorsCtxOffsets,
        &definition->m_nRenderersCtxOffsets, &definition->m_nInitializersCtxOffsets,
        &definition->m_nEmittersCtxOffsets, &definition->m_nForceGeneratorsCtxOffsets,
        &definition->m_nConstraintsCtxOffsets };
    for (int list = 0; list < 6; ++list)
    {
        const int count = lists[list]->Count();
        for (int index = 0; index < count; ++index)
            (*lists[list])[index]->InitializeContextData(this,
                m_pOperatorContextData + (*offsets[list])[index]);
    }
}

bool CParticleCollection::ComputeRunForParentApplyKillList()
{
    const int count = m_pDef->m_Emitters.Count();
    for (int index = 0; index < count; ++index)
        if (m_pDef->m_Emitters[index]->ShouldRun(true)) return true;
    return false;
}
