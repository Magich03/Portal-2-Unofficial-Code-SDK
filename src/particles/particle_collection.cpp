#include "bitmap/psheet.h"
#include "particles/particles.h"
#include "mathlib/vmatrix.h"
#include "tier0/memalloc.h"
#include <cstring>
#include <cmath>
#include <cfloat>

void CParticleCollection::GetBounds(Vector *minimum, Vector *maximum)
{
    *minimum = m_MinBounds;
    *maximum = m_MaxBounds;
}

void CParticleCollection::RecomputeBounds()
{
    if (!m_nActiveParticles)
    {
        m_bBoundsValid = false;
        m_MinBounds.Init(FLT_MAX, FLT_MAX, FLT_MAX);
        m_MaxBounds.Init(-FLT_MAX, -FLT_MAX, -FLT_MAX);
        m_Center.Init();
        return;
    }
    m_MinBounds.Init(1.0e23f, 1.0e23f, 1.0e23f);
    m_MaxBounds.Init(-1.0e23f, -1.0e23f, -1.0e23f);
    const bool tails = m_pDef->m_flMaxTailLength > 0.0f;
    const float inverseDt = m_flDt != 0.0f ? 1.0f / m_flDt : 1.0f;
    const int groupedCount = m_nActiveParticles & ~3;
    float laneSums[3][4]{};
    Vector sum(0, 0, 0);
    const auto include = [this](const Vector &point)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            m_MinBounds[axis] = MIN(m_MinBounds[axis], point[axis]);
            m_MaxBounds[axis] = MAX(m_MaxBounds[axis], point[axis]);
        }
    };
    for (int i = 0; i < m_nActiveParticles; ++i)
    {
        if (i == groupedCount)
            for (int axis = 0; axis < 3; ++axis)
                sum[axis] = ((laneSums[axis][0] + laneSums[axis][1]) + laneSums[axis][2]) + laneSums[axis][3];
        const float *position = GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ, i);
        const Vector point(position[0], position[4], position[8]);
        include(point);
        if (i < groupedCount)
            for (int axis = 0; axis < 3; ++axis) laneSums[axis][i & 3] += point[axis];
        else sum += point;
        if (tails)
        {
            const float *previous = GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ, i);
            Vector direction(previous[0] - point.x, previous[4] - point.y, previous[8] - point.z);
            const float distance = direction.Length();
            const float safeDistance = MAX(0.001f, distance);
            // Native four-particle blocks clamp the normalization denominator;
            // the scalar remainder normalizes the actual displacement.
            if (i < groupedCount) direction *= 1.0f / safeDistance;
            else VectorNormalize(direction);
            const float length = MIN(m_pDef->m_flMaxTailLength,
                safeDistance * *GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TRAIL_LENGTH, i) * inverseDt);
            const Vector endpoint = point + direction * length;
            include(endpoint);
            if (i < groupedCount)
                for (int axis = 0; axis < 3; ++axis) laneSums[axis][i & 3] += endpoint[axis];
            else sum += endpoint;
        }
    }
    if (groupedCount == m_nActiveParticles)
        for (int axis = 0; axis < 3; ++axis)
            sum[axis] = ((laneSums[axis][0] + laneSums[axis][1]) + laneSums[axis][2]) + laneSums[axis][3];
    m_MinBounds += m_pDef->m_BoundingBoxMin;
    m_MaxBounds += m_pDef->m_BoundingBoxMax;
    m_Center = sum * static_cast<float>(1.0 / (m_nActiveParticles * (tails ? 2 : 1)));
    m_bBoundsValid = true;
}

void CParticleCollection::BloatBoundsUsingControlPoint()
{
    RecomputeBounds();
    for (auto *child = m_Children.m_pHead; child; child = child->m_pNext)
    {
        if (child->m_nActiveParticles <= 0) continue;
        for (int axis = 0; axis < 3; ++axis)
        {
            m_MinBounds[axis] = MIN(m_MinBounds[axis], child->m_MinBounds[axis]);
            m_MaxBounds[axis] = MAX(m_MaxBounds[axis], child->m_MaxBounds[axis]);
        }
        m_bBoundsValid = m_bBoundsValid || child->m_bBoundsValid;
    }
}

// Native collection defaults, expressed per member to preserve C++ object lifetimes.
CParticleCollection::CParticleCollection()
    : m_Sheet{},
    m_bTriedLoadingSheet{},
    m_fl4CurTime{},
    m_nPaddedActiveParticles{},
    m_flCurTime{},
    m_flPrevSimTime{},
    m_flTargetDrawTime{},
    m_nActiveParticles{},
    m_flDt{},
    m_flPreviousDt{0.05f},
    m_flNextSleepTime{},
    m_pDef{},
    m_nAllocatedParticles{},
    m_nMaxAllowedParticles{},
    m_bDormant{},
    m_bEmissionStopped{},
    m_bPendingRestart{},
    m_bQueuedStartEmission{},
    m_bFrozen{},
    m_bInEndCap{},
    m_LocalLightingCP{-1},
    m_LocalLighting{255, 255, 255, 255},
    m_nNumControlPointsAllocated{},
    m_pCPInfo{},
    m_pOperatorContextData{},
    m_pNext{},
    m_pPrev{},
    m_pCollisionCacheData{},
    m_pParent{},
    m_Children{},
    m_Center{0, 0, 0},
    m_pRenderable{},
    m_bBoundsValid{},
    m_MinBounds{0, 0, 0},
    m_MaxBounds{0, 0, 0},
    m_nHighestCP{},
    m_nAttributeMemorySize{},
    m_pParticleMemory{},
    m_pParticleInitialMemory{},
    m_pConstantMemory{},
    m_pPreviousAttributeMemory{},
    m_nPerParticleInitializedAttributeMask{},
    m_nPerParticleUpdatedAttributeMask{},
    m_nPerParticleReadInitialAttributeMask{},
    m_ParticleAttributes{},
    m_ParticleInitialAttributes{},
    m_PreviousFrameAttributes{},
    m_pConstantAttributes{},
    m_nControlPointReadMask{},
    m_nControlPointNonPositionalMask{},
    m_nParticleFlags{1},
    m_bIsScrubbable{},
    m_bIsRunningInitializers{},
    m_bIsRunningOperators{},
    m_bIsTranslucent{},
    m_bIsTwoPass{},
    m_bAnyUsesPowerOfTwoFrameBufferTexture{},
    m_bAnyUsesFullFrameBufferTexture{},
    m_bIsBatchable{},
    m_bIsOrderImportant{},
    m_bRunForParentApplyKillList{},
    m_bUsesPowerOfTwoFrameBufferTexture{},
    m_bUsesFullFrameBufferTexture{},
    m_nDrawnFrames{},
    m_nUniqueParticleId{},
    m_nRandomQueryCount{},
    m_nRandomSeed{},
    m_nOperatorRandomSampleOffset{},
    m_flMinDistSqr{},
    m_flMaxDistSqr{},
    m_flOOMaxDistSqr{1.0f},
    m_vecLastCameraPos{0, 0, 0},
    m_flLastMinDistSqr{},
    m_flLastMaxDistSqr{},
    m_nNumParticlesToKill{},
    m_pParticleKillList{},
    m_pNextDef{},
    m_pPrevDef{},
    m_pCachedParticleBatches{},
    m_pRenderOp{}
{
}

CParticleCollection::~CParticleCollection()
{
    if (m_pDef)
    {
        --m_pDef->m_nFallbackCurrentCount;
        if (m_pDef->m_pFirstCollection == this)
            m_pDef->m_pFirstCollection = m_pNextDef;
        else
            m_pPrevDef->m_pNextDef = m_pNextDef;
        if (m_pNextDef) m_pNextDef->m_pPrevDef = m_pPrevDef;
        m_pNextDef = m_pPrevDef = nullptr;
    }
    m_Children.Purge();
    MemAlloc_FreeAligned(m_pParticleMemory);
    MemAlloc_FreeAligned(m_pPreviousAttributeMemory);
    MemAlloc_FreeAligned(m_pParticleInitialMemory);
    MemAlloc_FreeAligned(m_pConstantMemory);
    MemAlloc_FreeAligned(m_pOperatorContextData);
    for (auto *cache : m_pCollisionCacheData) MemAlloc_FreeAligned(cache);
    delete[] m_pCPInfo;
    delete m_pCachedParticleBatches;
}

void *CParticleCollection::operator new(size_t bytes)
{
    return MemAlloc_AllocAligned(bytes, 16);
}

void *CParticleCollection::operator new(size_t bytes, int, const char *file, int line)
{
    return MemAlloc_AllocAlignedFileLine(bytes, 16, file, line);
}

void CParticleCollection::operator delete(void *memory)
{
    MemAlloc_FreeAligned(memory);
}

void CParticleCollection::operator delete(void *memory, int, const char *file, int line)
{
    MemAlloc_FreeAligned(memory, file, line);
}

void CParticleCollection::CopyParticleAttributesToPreviousAttributes() const
{
    for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
    {
        const size_t stride = m_PreviousFrameAttributes.Stride(attribute);
        if (stride)
        {
            const size_t bytes = m_nPaddedActiveParticles * stride * sizeof(float);
            std::memcpy(m_PreviousFrameAttributes.Address(attribute),
                m_ParticleAttributes.Address(attribute), bytes);
        }
    }
}

CCachedParticleBatches *CParticleCollection::GetCachedParticleBatches()
{
    if (!m_pCachedParticleBatches)
        m_pCachedParticleBatches = new CCachedParticleBatches;
    return m_pCachedParticleBatches;
}

void CParticleCollection::UpdatePrevControlPoints(float dt)
{
    m_flPreviousDt = dt;
    for (int point = 0; point <= m_nHighestCP; ++point)
        ControlPoint(point).m_PrevPosition = ControlPoint(point).m_Position;
    m_nParticleFlags |= PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED;
}

int CParticleCollection::GetHighestControlPoint() const
{
    return m_nHighestCP;
}

void CParticleCollection::GetControlPointAtPrevTime(int point, Vector *position)
{
    *position = ControlPoint(point).m_PrevPosition;
}

void CParticleCollection::GetControlPointTransformAtTime(int point, float time, matrix3x4_t *transform)
{
    Vector position;
    GetControlPointAtTime(point,time,&position);
    const CParticleControlPoint &control = ControlPoint(point);
    for(int row=0;row<3;++row)
    {
        (*transform)[row][0]=control.m_ForwardVector[row];
        (*transform)[row][1]=control.m_RightVector[row]*-1.0f;
        (*transform)[row][2]=control.m_UpVector[row];
        (*transform)[row][3]=position[row];
    }
}

void CParticleCollection::GetControlPointTransformAtCurrentTime(int point,matrix3x4_t *transform)
{
    const CParticleControlPoint &control=ControlPoint(point);
    for(int row=0;row<3;++row)
    {
        (*transform)[row][0]=control.m_ForwardVector[row];
        (*transform)[row][1]=control.m_RightVector[row]*-1.0f;
        (*transform)[row][2]=control.m_UpVector[row];
        (*transform)[row][3]=control.m_Position[row];
    }
}

void CParticleCollection::GetControlPointTransformAtCurrentTime(int point,VMatrix *transform)
{
    matrix3x4_t current;GetControlPointTransformAtCurrentTime(point,&current);
    *transform=VMatrix(current);
}

void CParticleCollection::GetControlPointAtTime(int point, float time, Vector *position)
{
    const float previousTime = m_flCurTime - m_flDt;
    if (time < previousTime) time = previousTime;
    const CParticleControlPoint &control = ControlPoint(point);
    if (m_flDt == 0.0f)
    {
        *position = control.m_Position;
        return;
    }
    const float fraction = (time - previousTime) / m_flDt;
    VectorLerp(control.m_PrevPosition, control.m_Position, fraction, *position);
}

void CParticleCollection::GetControlPointOrientationAtTime(int point, float,
    Vector *forward, Vector *right, Vector *up)
{
    const CParticleControlPoint &control = ControlPoint(point);
    *forward = control.m_ForwardVector;
    *right = control.m_RightVector;
    *up = control.m_UpVector;
}

void CParticleCollection::InitStorage(CParticleSystemDefinition *definition)
{
    Assert(definition->m_nMaxParticles >= 0);
    m_nMaxAllowedParticles = MIN(definition->m_nMaxParticles, MAX_PARTICLES_IN_A_SYSTEM);
    m_nAllocatedParticles = ((m_nMaxAllowedParticles + 3) / 4) * 4 + 4;
    constexpr size_t constantFloatsPerAttribute = 12;
    constexpr size_t vectorPaddingBytes = 12 * sizeof(float);
    m_pConstantMemory = static_cast<unsigned char *>(MemAlloc_AllocAligned(
        MAX_PARTICLE_ATTRIBUTES * constantFloatsPerAttribute * sizeof(float) + 16, 16));
    m_pConstantAttributes = reinterpret_cast<float *>(m_pConstantMemory);
    m_nPerParticleInitializedAttributeMask = definition->m_nPerParticleInitializedAttributeMask;
    m_nPerParticleUpdatedAttributeMask = definition->m_nPerParticleUpdatedAttributeMask;
    m_nPerParticleReadInitialAttributeMask = m_nPerParticleInitializedAttributeMask &
        definition->m_nInitialAttributeReadMask & m_nPerParticleUpdatedAttributeMask;
    const unsigned currentMask = m_nPerParticleInitializedAttributeMask | m_nPerParticleUpdatedAttributeMask;
    const unsigned aliasMask = m_nPerParticleInitializedAttributeMask &
        definition->m_nInitialAttributeReadMask & ~m_nPerParticleUpdatedAttributeMask;
    size_t currentComponents = 0, initialComponents = 0;
    for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
    {
        const unsigned bit = 1u << attribute;
        const size_t components = (bit & ATTRIBUTES_WHICH_ARE_VEC3S_MASK) ? 3 : 1;
        if (currentMask & bit) currentComponents += components;
        if (m_nPerParticleReadInitialAttributeMask & bit) initialComponents += components;
    }
    m_nAttributeMemorySize = m_nAllocatedParticles * currentComponents * sizeof(float) + vectorPaddingBytes;
    m_pParticleMemory = static_cast<unsigned char *>(MemAlloc_AllocAligned(m_nAttributeMemorySize, 16));
    std::memset(m_pParticleMemory, 0, m_nAttributeMemorySize);
    if (initialComponents)
    {
        const size_t bytes = m_nAllocatedParticles * initialComponents * sizeof(float) + vectorPaddingBytes;
        m_pParticleInitialMemory = static_cast<unsigned char *>(MemAlloc_AllocAligned(bytes, 16));
        std::memset(m_pParticleInitialMemory, 0, bytes);
    }
    float *current = reinterpret_cast<float *>(m_pParticleMemory);
    float *initial = reinterpret_cast<float *>(m_pParticleInitialMemory);
    for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
    {
        const unsigned bit = 1u << attribute;
        const size_t components = (bit & ATTRIBUTES_WHICH_ARE_VEC3S_MASK) ? 3 : 1;
        float *constant = m_pConstantAttributes + attribute * constantFloatsPerAttribute;
        m_ParticleAttributes.m_pAttributes[attribute] = (currentMask & bit) ? current : constant;
        m_ParticleAttributes.m_nFloatStrides[attribute] = (currentMask & bit) ? components * 4 : 0;
        if (currentMask & bit) current += m_nAllocatedParticles * components;
        auto &address = m_ParticleInitialAttributes.m_pAttributes[attribute];
        auto &stride = m_ParticleInitialAttributes.m_nFloatStrides[attribute];
        if (!(definition->m_nInitialAttributeReadMask & bit))
        {
            address = nullptr;
            stride = 0;
        }
        else if (m_nPerParticleReadInitialAttributeMask & bit)
        {
            address = initial;
            stride = components * 4;
            initial += m_nAllocatedParticles * components;
        }
        else if (aliasMask & bit)
        {
            address = m_ParticleAttributes.Address(attribute);
            stride = m_ParticleAttributes.Stride(attribute);
        }
        else
        {
            address = constant;
            stride = 0;
        }
    }
}

void CParticleSystemDefinition::UnlinkAllCollections()
{
    while (m_pFirstCollection)
    {
        CParticleCollection *collection = m_pFirstCollection;
        --collection->m_pDef->m_nFallbackCurrentCount;
        m_pFirstCollection = collection->m_pNextDef;
        if (m_pFirstCollection) m_pFirstCollection->m_pPrevDef = nullptr;
        collection->m_pNextDef = collection->m_pPrevDef = nullptr;
    }
    // The reference-list member clears collection references when the definition dies.
}

void CParticleCollection::CopyInitialAttributeValues(int first, int count)
{
    if (!m_nPerParticleReadInitialAttributeMask || count <= 0) return;
    Assert(first >= 0 && first <= m_nAllocatedParticles - count);
    for (int particle = first; particle < first + count; ++particle)
    {
        const size_t group = particle / 4;
        const size_t lane = particle & 3;
        for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
        {
            if (!(m_nPerParticleReadInitialAttributeMask & (1u << attribute))) continue;
            const size_t sourceStride = m_ParticleAttributes.Stride(attribute);
            const float *source = m_ParticleAttributes.Address(attribute) + group * sourceStride + lane;
            float *destination = m_ParticleInitialAttributes.Address(attribute) +
                group * m_ParticleInitialAttributes.Stride(attribute) + lane;
            // Attribute slots also carry integer IDs. Copy their representation without
            // a floating-point conversion that could alter a NaN-shaped integer value.
            std::memcpy(destination, source, sizeof(float));
            if (sourceStride == 12)
            {
                std::memcpy(destination + 4, source + 4, sizeof(float));
                std::memcpy(destination + 8, source + 8, sizeof(float));
            }
        }
    }
}

void CParticleCollection::InitParticleAttributes(int first, int count, int attributes)
{
    if (!attributes || count <= 0) return;
    Assert(first >= 0 && first <= m_nAllocatedParticles - count);
    for (int particle = first; particle < first + count; ++particle)
    {
        const size_t group = particle / 4;
        const size_t lane = particle & 3;
        for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
        {
            if (!(attributes & (1u << attribute))) continue;
            const size_t stride = m_ParticleAttributes.Stride(attribute);
            float *destination = m_ParticleAttributes.Address(attribute) + group * stride + lane;
            if (attribute == PARTICLE_ATTRIBUTE_PARTICLE_ID)
            {
                const unsigned id = (static_cast<unsigned>(m_nRandomSeed) +
                    static_cast<unsigned>(m_nUniqueParticleId)) & RANDOM_FLOAT_MASK;
                std::memcpy(destination, &id, sizeof(id));
                ++m_nUniqueParticleId;
            }
            else if (attribute == PARTICLE_ATTRIBUTE_CREATION_TIME)
            {
                *destination = m_flCurTime;
            }
            else
            {
                const float *constant = m_pConstantAttributes + attribute * 12;
                std::memcpy(destination, constant, sizeof(float));
                if (stride == 12)
                {
                    std::memcpy(destination + 4, constant + 4, sizeof(float));
                    std::memcpy(destination + 8, constant + 8, sizeof(float));
                }
            }
        }
    }
}

void CParticleCollection::Simulate(float dt)
{
    if (dt < 0.0f || m_bFrozen || !m_pDef) return;
    if (m_flCurTime < 0.0f)
    {
        if (double(dt) < 1.0e-22) return;
        m_flCurTime += dt;
        m_fl4CurTime = ReplicateX4(m_flCurTime);
        UpdatePrevControlPoints(dt);
        return;
    }
    if (m_nParticleFlags & PCFLAGS_FIRST_FRAME)
    {
        SimulateFirstFrame();
        m_nParticleFlags &= ~PCFLAGS_FIRST_FRAME;
    }
    else if (!(m_nParticleFlags & PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED))
        UpdatePrevControlPoints(m_flPreviousDt);
    if (double(dt) < 1.0e-22) return;

    m_bPendingRestart = false;
    const bool ownKillList = !m_pParticleKillList;
    if (ownKillList) g_pParticleSystemMgr->AttachKillList(this);
    const float maxStep = m_pDef->m_flMaximumTimeStep > 0.0f ? m_pDef->m_flMaximumTimeStep : 0.1f;
    float remaining = dt;
    if (m_pDef->m_flMaximumSimTime != 0.0f && m_nDrawnFrames <= m_pDef->m_nMinimumFrames)
    {
        if (m_flCurTime + dt > m_pDef->m_flMaximumSimTime)
            remaining = MAX(m_pDef->m_flMaximumSimTime - m_flCurTime, m_pDef->m_flMinimumSimTime);
        ++m_nDrawnFrames;
    }
    remaining = MIN(remaining, maxStep * 10.0f);
    m_flTargetDrawTime += remaining;
    if (m_flTargetDrawTime >= m_flPrevSimTime && m_flCurTime > m_flTargetDrawTime)
        remaining = 0.0f;
    bool interpolate = false;
    const float minStep = m_pDef->m_flMinimumTimeStep;
    while (remaining > 0.0f)
    {
        float step = remaining;
        if (remaining > maxStep) step = maxStep;
        else if (minStep > remaining) { step = minStep; interpolate = true; }
        remaining -= step;
        if (m_flDt != 0.0f) m_flPreviousDt = m_flDt;
        m_flPrevSimTime = m_flCurTime;
        m_flDt = step;
        m_flCurTime += step;
        m_fl4CurTime = ReplicateX4(m_flCurTime);
        if (interpolate)
        {
            if (!m_pPreviousAttributeMemory)
            {
                m_pPreviousAttributeMemory = static_cast<unsigned char*>(MemAlloc_AllocAligned(m_nAttributeMemorySize, 16));
                std::memset(m_pPreviousAttributeMemory, 0, m_nAttributeMemorySize);
                m_PreviousFrameAttributes = m_ParticleAttributes;
                for (int a = 0; a < MAX_PARTICLE_ATTRIBUTES; ++a)
                    if (m_ParticleAttributes.Stride(a))
                        m_PreviousFrameAttributes.m_pAttributes[a] = reinterpret_cast<float*>(
                            m_pPreviousAttributeMemory +
                            (reinterpret_cast<unsigned char*>(m_ParticleAttributes.Address(a)) - m_pParticleMemory));
            }
            CopyParticleAttributesToPreviousAttributes();
        }
        m_nOperatorRandomSampleOffset = 0;
        int operatorCount = m_pDef->m_Operators.Count();
        for (int i = 0; i < operatorCount; ++i)
        {
            auto *op = m_pDef->m_Operators[i];
            float strength;
            if (!op->ShouldRunBeforeEmitters() || !CheckIfOperatorShouldRun(op, &strength, false)) continue;
            op->Operate(this, strength, m_pOperatorContextData + m_pDef->m_nOperatorsCtxOffsets[i]);
            if (m_nNumParticlesToKill) ApplyKillList();
            m_nOperatorRandomSampleOffset += 17;
        }
        EmitAndInit(this, false);
        m_nOperatorRandomSampleOffset = 0;
        operatorCount = m_pDef->m_Operators.Count();
        if (m_nActiveParticles)
            for (int i = 0; i < operatorCount; ++i)
            {
                auto *op = m_pDef->m_Operators[i];
                float strength;
                if (op->ShouldRunBeforeEmitters() || !CheckIfOperatorShouldRun(op, &strength, false)) continue;
                op->Operate(this, strength, m_pOperatorContextData + m_pDef->m_nOperatorsCtxOffsets[i]);
                if (m_nNumParticlesToKill)
                {
                    ApplyKillList();
                    if (!m_nActiveParticles) break;
                }
                m_nOperatorRandomSampleOffset += 17;
            }
        const int rendererCount = m_pDef->m_Renderers.Count();
        for (int i = 0; i < rendererCount; ++i)
            m_pDef->m_Renderers[i]->PostSimulate(this, m_pOperatorContextData + m_pDef->m_nRenderersCtxOffsets[i]);
    }
    for (auto *child = m_Children.m_pHead; child; child = child->m_pNext)
    {
        child->m_nNumParticlesToKill = 0;
        child->m_pParticleKillList = m_pParticleKillList;
        child->Simulate(dt);
        child->m_pParticleKillList = nullptr;
    }
    if (ownKillList) g_pParticleSystemMgr->DetachKillList(this);
    UpdatePrevControlPoints(dt);
    BloatBoundsUsingControlPoint();
    if (m_flCurTime > m_pDef->m_flStopSimulationAfterTime) m_bFrozen = true;
}

void CParticleCollection::ApplyKillList()
{
    // KillParticle appends strictly increasing indices. Operators may have
    // reduced the active count since the list was assembled.
    while (m_nNumParticlesToKill &&
           m_pParticleKillList[m_nNumParticlesToKill - 1].nIndex >= unsigned(m_nActiveParticles))
        --m_nNumParticlesToKill;
    if (!m_nNumParticlesToKill) return;

    for (auto *child = m_Children.m_pHead; child; child = child->m_pNext)
        EmitAndInit(child, true);

    int active = m_nActiveParticles;
    const int killed = m_nNumParticlesToKill;
    const auto copy = [this](int source, int destination)
    {
        m_ParticleAttributes.CopyParticleAttributes(source, destination);
        m_ParticleInitialAttributes.CopyParticleAttributes(source, destination);
        if (m_pPreviousAttributeMemory)
            m_PreviousFrameAttributes.CopyParticleAttributes(source, destination);
    };
    if (killed == active)
        active = 0;
    else if (m_bIsOrderImportant)
    {
        m_pParticleKillList[killed].nIndex = active;
        for (int i = 0; i < killed; ++i)
        {
            const int end = m_pParticleKillList[i + 1].nIndex;
            for (int source = m_pParticleKillList[i].nIndex + 1; source < end; ++source)
                copy(source, source - i - 1);
        }
        active -= killed;
    }
    else
    {
        int first = 0, remaining = killed;
        while (remaining)
        {
            const int destination = m_pParticleKillList[first++].nIndex;
            --remaining;
            while (remaining && m_pParticleKillList[first + remaining - 1].nIndex == unsigned(active - 1))
            {
                --active;
                --remaining;
            }
            --active;
            if (destination == active) break;
            copy(active, destination);
        }
    }
    SetNActiveParticles(active);
    m_nNumParticlesToKill = 0;
}

void CParticleCollection::SimulateFirstFrame()
{
    m_flPrevSimTime = 1.0e23f;
    m_flDt = 0.0f;
    m_nDrawnFrames = 0;
    if (!(m_nParticleFlags & PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED))
        UpdatePrevControlPoints(0.05f);
    m_nOperatorRandomSampleOffset = 0;
    const int count = m_pDef->m_Operators.Count();
    for (int i = 0; i < count; ++i)
    {
        auto *op = m_pDef->m_Operators[i];
        float strength = 0.0f;
        if (op->ShouldRunBeforeEmitters() && CheckIfOperatorShouldRun(op, &strength, false))
        {
            op->Operate(this, strength, m_pOperatorContextData + m_pDef->m_nOperatorsCtxOffsets[i]);
            UpdatePrevControlPoints(0.05f);
        }
        m_nOperatorRandomSampleOffset += 17;
    }
    const int initialCount = MIN(m_pDef->m_nInitialParticles, m_nMaxAllowedParticles);
    if (initialCount > 0)
    {
        SetNActiveParticles(initialCount);
        InitializeNewParticles(0, initialCount, 0, false);
    }
}

void CParticleCollection::InitializeNewParticles(int first, int count, uint32 initializedMask,
    bool applyingParentKillList)
{
    uint32 remaining = (m_nPerParticleInitializedAttributeMask | m_nPerParticleUpdatedAttributeMask) &
        ~initializedMask;
    const int operatorCount = m_pDef->m_Initializers.Count();
    // Ordinary initializers claim unwritten attributes first; override initializers
    // then run even when a previous initializer has already written their attributes.
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int index = 0; index < operatorCount; ++index)
        {
            CParticleOperatorInstance *op = m_pDef->m_Initializers[index];
            const uint32 written = op->GetWrittenAttributes();
            if (!pass && !(remaining & written)) continue;
            if (op->InitMultipleOverride() != (pass != 0)) continue;
            if (!op->ShouldRun(applyingParentKillList)) continue;
            void *context = m_pOperatorContextData + m_pDef->m_nInitializersCtxOffsets[index];
            if (m_bIsScrubbable && !op->IsScrubSafe())
            {
                for (int particle = first; particle < first + count; ++particle)
                    op->InitNewParticlesScalar(this, particle, 1, remaining, context);
            }
            else
            {
                op->InitNewParticles(this, first, count, remaining, context);
            }
            remaining &= ~written;
        }
    }
    InitParticleAttributes(first, count, remaining);
    CopyInitialAttributeValues(first, count);
}

bool CParticleCollection::CheckIfOperatorShouldRun(const CParticleOperatorInstance *op,
    float *strength, bool applyingParentKillList)
{
    if (!op->ShouldRun(applyingParentKillList)) return false;
    if (op->m_bStrengthFastPath)
    {
        *strength = 1.0f;
        return true;
    }
    if (op->m_nOpEndCapState != -1 && m_bInEndCap != (op->m_nOpEndCapState == 1))
        return false;
    float time = m_flCurTime;
    if (op->m_nOpTimeOffsetSeed)
    {
        time += RandomFloat(op->m_nOpTimeOffsetSeed, op->m_flOpTimeOffsetMin, op->m_flOpTimeOffsetMax);
        if (time < 0.0f) time = 0.0f;
    }
    if (op->m_nOpTimeScaleSeed && time > op->m_flOpStartFadeInTime)
    {
        const double scale = MAX(0.0001, static_cast<double>(RandomFloat(
            op->m_nOpTimeScaleSeed, op->m_flOpTimeScaleMin, op->m_flOpTimeScaleMax)));
        time = op->m_flOpStartFadeInTime + (time - op->m_flOpStartFadeInTime) *
            static_cast<float>(1.0 / scale);
    }
    if (op->m_flOpFadeOscillatePeriod > 0.0f)
    {
        // Native oscillation uses original collection time, before offset/scaling.
        time = static_cast<float>(std::fmod(static_cast<double>(m_flCurTime) /
            op->m_flOpFadeOscillatePeriod, 1.0));
    }
    const float startIn = op->m_flOpStartFadeInTime;
    float value = 0.0f;
    if (!(time < startIn) && !(op->m_flOpEndFadeOutTime > 0.0f && time > op->m_flOpEndFadeOutTime))
    {
        const float endIn = MAX(op->m_flOpEndFadeInTime, startIn);
        const float startOut = MAX(op->m_flOpStartFadeOutTime, endIn);
        const float endOut = MAX(op->m_flOpEndFadeOutTime, startOut);
        value = 1.0f;
        if (time < endIn && endIn > startIn)
            value = MIN(value, (time - startIn) / (endIn - startIn));
        if (time > startOut && endOut > startOut)
            value = MIN(value, (time - endOut) / (startOut - endOut));
    }
    if (op->m_nOpStrengthScaleSeed)
    {
        const float scaled = value * RandomFloat(op->m_nOpStrengthScaleSeed,
            op->m_flOpStrengthMinScale, op->m_flOpStrengthMaxScale);
        // This second multiplication is present in the native implementation.
        value = static_cast<float>(static_cast<double>(value) * MAX(0.0, static_cast<double>(scaled)));
    }
    *strength = value;
    return value > 0.0f;
}

void CParticleCollection::EmitAndInit(CParticleCollection *collection, bool applyingParentKillList)
{
    if (applyingParentKillList && !collection->m_bRunForParentApplyKillList) return;
    const int emitterCount = collection->m_pDef->m_Emitters.Count();
    for (int index = 0; index < emitterCount; ++index)
    {
        const int first = collection->m_nActiveParticles;
        float strength = 0.0f;
        CParticleOperatorInstance *emitter = collection->m_pDef->m_Emitters[index];
        if (!collection->CheckIfOperatorShouldRun(emitter, &strength, applyingParentKillList)) continue;
        void *context = collection->m_pOperatorContextData +
            collection->m_pDef->m_nEmittersCtxOffsets[index];
        const uint32 initialized = emitter->Emit(collection, strength, context);
        if (collection->m_nActiveParticles != first)
            collection->InitializeNewParticles(first, collection->m_nActiveParticles - first,
                initialized, applyingParentKillList);
    }
}

void CParticleCollection::LinkIntoDefList()
{
    Assert(m_pDef);
    ++m_pDef->m_nFallbackCurrentCount;
    m_pPrevDef = nullptr;
    m_pNextDef = m_pDef->m_pFirstCollection;
    m_pDef->m_pFirstCollection = this;
    if (m_pNextDef) m_pNextDef->m_pPrevDef = this;
}

bool CParticleCollection::IsFinished() const
{
    if (!m_pDef) return true;
    if ((m_nParticleFlags & PCFLAGS_FIRST_FRAME) || m_nActiveParticles || m_bDormant)
        return false;

    const int emitterCount = m_pDef->m_Emitters.Count();
    for (int index = 0; index < emitterCount; ++index)
    {
        void *context = m_pOperatorContextData + m_pDef->m_nEmittersCtxOffsets[index];
        if (m_pDef->m_Emitters[index]->MayCreateMoreParticles(this, context)) return false;
    }

    int index = 0;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext, ++index)
    {
        if (!child->IsFinished() && !m_pDef->m_Children[index].m_bEndCap) return false;
        // Native code queries end-cap children again, including their emitter callbacks.
        if (m_pDef->m_Children[index].m_bEndCap && !child->IsFinished() && m_bInEndCap)
            return false;
    }
    return true;
}

bool CParticleCollection::ComputeIsBatchable()
{
    const int count = m_pDef ? m_pDef->m_Renderers.Count() : 0;
    for (int index = 0; index < count; ++index)
        if (!m_pDef->m_Renderers[index]->IsBatchable()) return false;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (!child->m_bIsBatchable) return false;
    return true;
}

bool CParticleCollection::ComputeIsOrderImportant()
{
    const int count = m_pDef ? m_pDef->m_Renderers.Count() : 0;
    for (int index = 0; index < count; ++index)
        if (m_pDef->m_Renderers[index]->IsOrderImportant()) return true;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (child->m_bIsOrderImportant) return true;
    return false;
}

bool CParticleCollection::SystemContainsParticlesWithBoolSet(bool CParticleCollection::*field) const
{
    if (m_nActiveParticles && this->*field) return true;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (child->SystemContainsParticlesWithBoolSet(field)) return true;
    return false;
}

bool CParticleCollection::UsesPowerOfTwoFrameBufferTexture(bool thisFrame) const
{
    if (!m_bAnyUsesPowerOfTwoFrameBufferTexture) return false;
    return !thisFrame || SystemContainsParticlesWithBoolSet(&CParticleCollection::m_bUsesPowerOfTwoFrameBufferTexture);
}

bool CParticleCollection::UsesFullFrameBufferTexture(bool thisFrame) const
{
    if (!m_bAnyUsesFullFrameBufferTexture) return false;
    return !thisFrame || SystemContainsParticlesWithBoolSet(&CParticleCollection::m_bUsesFullFrameBufferTexture);
}

bool CParticleCollection::IsTranslucent() const
{
    return m_bIsTranslucent;
}

bool CParticleCollection::IsTwoPass() const
{
    return m_bIsTwoPass;
}

void CParticleCollection::UpdateHitBoxInfo(int controlPoint, const char *hitboxSet)
{
    CModelHitBoxesInfo &info = ControlPointHitBox(controlPoint);
    if (info.m_flLastUpdateTime == m_flCurTime) return;
    info.m_flLastUpdateTime = m_flCurTime;
    if (!info.m_pHitBoxes) info.m_pHitBoxes = new ModelHitBoxInfo_t[256];
    if (!info.m_pPrevBoxes) info.m_pPrevBoxes = new ModelHitBoxInfo_t[256];
    info.m_nNumPrevHitBoxes = info.m_nNumHitBoxes;
    // The native routine copies the timestamp after updating it.
    info.m_flPrevLastUpdateTime = info.m_flLastUpdateTime;
    V_swap(info.m_pHitBoxes, info.m_pPrevBoxes);
    info.m_nNumHitBoxes = g_pParticleSystemMgr->Query()->GetControllingObjectHitBoxInfo(
        this, controlPoint, 256, info.m_pHitBoxes, hitboxSet);
}

CParticleOperatorInstance *CParticleCollection::GetRenderer(int index)
{
    return m_pDef ? m_pDef->m_Renderers[index] : nullptr;
}

void *CParticleCollection::GetRendererContext(int index)
{
    return m_pDef ? m_pOperatorContextData + m_pDef->m_nRenderersCtxOffsets[index] : nullptr;
}


void CParticleCollection::StartEmission(bool infiniteOnly)
{
    if(!m_pDef)return;
    m_bEmissionStopped=false;
    for(int i=0;i<m_pDef->m_Emitters.Count();++i)
        m_pDef->m_Emitters[i]->StartEmission(this,m_pOperatorContextData+m_pDef->m_nEmittersCtxOffsets[i],infiniteOnly);
    int index=0;
    for(auto *child=m_Children.m_pHead;child;child=child->m_pNext,++index)
        if(!m_pDef->m_Children[index].m_bEndCap)child->StartEmission(infiniteOnly);
    m_flNextSleepTime=g_pParticleSystemMgr->GetLastSimulationTime()+m_pDef->m_flNoDrawTimeToGoToSleep;
}

void CParticleCollection::StopEmission(bool infiniteOnly,bool removeAll,bool wakeOnStop,bool playEndCap)
{
    if(!m_pDef)return;
    m_bDormant=false;
    if(wakeOnStop)
    {
        const float wake=g_pParticleSystemMgr->GetLastSimulationTime()+10.f;
        m_flNextSleepTime=wake<m_flNextSleepTime?m_flNextSleepTime:wake;
    }
    m_bEmissionStopped=true;
    for(int i=0;i<m_pDef->m_Emitters.Count();++i)
        m_pDef->m_Emitters[i]->StopEmission(this,m_pOperatorContextData+m_pDef->m_nEmittersCtxOffsets[i],infiniteOnly);
    if(removeAll){m_nActiveParticles=0;m_nPaddedActiveParticles=0;}
    if(!playEndCap)
    {
        for(auto *child=m_Children.m_pHead;child;child=child->m_pNext)
            child->StopEmission(infiniteOnly,removeAll,false,false);
        return;
    }
    m_bInEndCap=true;
    int index=0;
    for(auto *child=m_Children.m_pHead;child;child=child->m_pNext,++index)
    {
        child->m_bInEndCap=true;
        if(m_pDef->m_Children[index].m_bEndCap)
        {
            child->m_flCurTime=0;
            child->StartEmission(infiniteOnly);
        }
        else child->StopEmission(infiniteOnly,removeAll,wakeOnStop,playEndCap);
    }
}


void CParticleCollection::RunRestartedEmitters()
{
    if(m_nParticleFlags&PCFLAGS_FIRST_FRAME)
    {
        SimulateFirstFrame();
        m_nParticleFlags&=~PCFLAGS_FIRST_FRAME;
    }
    else UpdatePrevControlPoints(m_flPreviousDt);
    const int count=m_pDef->m_Emitters.Count();
    for(int i=0;i<count;++i)
    {
        const int first=m_nActiveParticles;
        float strength=0;
        auto *emitter=m_pDef->m_Emitters[i];
        if(CheckIfOperatorShouldRun(emitter,&strength,false))
        {
            const uint32 mask=emitter->Emit(this,strength,m_pOperatorContextData+m_pDef->m_nEmittersCtxOffsets[i]);
            if(first!=m_nActiveParticles)
                InitializeNewParticles(first,m_nActiveParticles-first,mask,false);
        }
    }
    for(auto *child=m_Children.m_pHead;child;child=child->m_pNext)
        child->RunRestartedEmitters();
}

void CParticleCollection::Restart(EParticleRestartMode_t mode)
{
    m_nDrawnFrames=0;
    if(m_bPendingRestart)
    {
        RunRestartedEmitters();
        m_bPendingRestart=false;
    }
    if(mode==RESTART_RESET_AND_MAKE_SURE_EMITS_HAPPEN)
    {
        m_nParticleFlags&=~PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED;
        m_bPendingRestart=true;
    }
    for(int i=0;i<m_pDef->m_Emitters.Count();++i)
        m_pDef->m_Emitters[i]->Restart(this,m_pOperatorContextData+m_pDef->m_nEmittersCtxOffsets[i]);
    for(int i=0;i<m_pDef->m_Initializers.Count();++i)
        m_pDef->m_Initializers[i]->Restart(this,m_pOperatorContextData+m_pDef->m_nInitializersCtxOffsets[i]);
    for(auto *child=m_Children.m_pHead;child;child=child->m_pNext)
        child->Restart(mode);
}
