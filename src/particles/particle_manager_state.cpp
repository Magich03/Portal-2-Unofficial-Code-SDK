#include "particles/particles.h"

void CParticleSystemMgr::SetLastSimulationTime(float time)
{
    m_flLastSimulationTime = time;
}

float CParticleSystemMgr::GetLastSimulationTime() const
{
    return m_flLastSimulationTime;
}

void CParticleSystemMgr::SetLastSimulationDuration(float duration)
{
    m_flLastSimulationDuration = duration;
}

float CParticleSystemMgr::GetLastSimulationDuration() const
{
    return m_flLastSimulationDuration;
}

void CParticleSystemMgr::SetFallbackParameters(float base, float multiplier,
    float simulationMultiplier, float thresholdMilliseconds)
{
    m_flFallbackBase = base;
    m_flFallbackMultiplier = multiplier;
    m_flSimFallbackBaseMultiplier = simulationMultiplier;
    m_flSimThresholdMs = thresholdMilliseconds;
}

float CParticleSystemMgr::GetFallbackBase() const
{
    return m_flFallbackBase;
}

float CParticleSystemMgr::GetFallbackMultiplier() const
{
    return m_flFallbackMultiplier;
}

float CParticleSystemMgr::GetSimFallbackThresholdMs() const
{
    return m_flSimThresholdMs;
}

float CParticleSystemMgr::GetSimFallbackBaseMultiplier() const
{
    return m_flSimFallbackBaseMultiplier;
}

void CParticleSystemMgr::SetSystemLevel(int cpuLevel, int gpuLevel)
{
    m_nCPULevel = cpuLevel;
    m_nGPULevel = gpuLevel;
}

int CParticleSystemMgr::GetParticleCPULevel() const
{
    return m_nCPULevel;
}

int CParticleSystemMgr::GetParticleGPULevel() const
{
    return m_nGPULevel;
}

CParticleSystemMgr::ParticleAttribute_t CParticleSystemMgr::s_AttributeTable[MAX_PARTICLE_ATTRIBUTES];

void CParticleSystemMgr::InitAttributeTable()
{
    s_AttributeTable[PARTICLE_ATTRIBUTE_XYZ] = { PARTICLE_ATTRIBUTE_XYZ_DATATYPE, "XYZ" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_LIFE_DURATION] = { PARTICLE_ATTRIBUTE_LIFE_DURATION_DATATYPE, "LIFE_DURATION" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_PREV_XYZ] = { PARTICLE_ATTRIBUTE_PREV_XYZ_DATATYPE, "PREV_XYZ" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_RADIUS] = { PARTICLE_ATTRIBUTE_RADIUS_DATATYPE, "RADIUS" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_ROTATION] = { PARTICLE_ATTRIBUTE_ROTATION_DATATYPE, "ROTATION" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_ROTATION_SPEED] = { PARTICLE_ATTRIBUTE_ROTATION_SPEED_DATATYPE, "ROTATION_SPEED" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_TINT_RGB] = { PARTICLE_ATTRIBUTE_TINT_RGB_DATATYPE, "TINT_RGB" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_ALPHA] = { PARTICLE_ATTRIBUTE_ALPHA_DATATYPE, "ALPHA" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_CREATION_TIME] = { PARTICLE_ATTRIBUTE_CREATION_TIME_DATATYPE, "CREATION_TIME" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER] = { PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER_DATATYPE, "SEQUENCE_NUMBER" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_TRAIL_LENGTH] = { PARTICLE_ATTRIBUTE_TRAIL_LENGTH_DATATYPE, "TRAIL_LENGTH" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_PARTICLE_ID] = { PARTICLE_ATTRIBUTE_PARTICLE_ID_DATATYPE, "PARTICLE_ID" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_YAW] = { PARTICLE_ATTRIBUTE_YAW_DATATYPE, "YAW" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1] = { PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1_DATATYPE, "SEQUENCE_NUMBER1" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_HITBOX_INDEX] = { PARTICLE_ATTRIBUTE_HITBOX_INDEX_DATATYPE, "HITBOX_INDEX" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ] = { PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ_DATATYPE, "HITBOX_RELATIVE_XYZ" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_ALPHA2] = { PARTICLE_ATTRIBUTE_ALPHA2_DATATYPE, "ALPHA2" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_SCRATCH_VEC] = { PARTICLE_ATTRIBUTE_SCRATCH_VEC_DATATYPE, "SCRATCH_VEC" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_SCRATCH_FLOAT] = { PARTICLE_ATTRIBUTE_SCRATCH_FLOAT_DATATYPE, "SCRATCH_FLOAT" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_UNUSED] = { PARTICLE_ATTRIBUTE_UNUSED_DATATYPE, "UNUSED" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_PITCH] = { PARTICLE_ATTRIBUTE_PITCH_DATATYPE, "PITCH" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_NORMAL] = { PARTICLE_ATTRIBUTE_NORMAL_DATATYPE, "NORMAL" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_GLOW_RGB] = { PARTICLE_ATTRIBUTE_GLOW_RGB_DATATYPE, "GLOW_RGB" };
    s_AttributeTable[PARTICLE_ATTRIBUTE_GLOW_ALPHA] = { PARTICLE_ATTRIBUTE_GLOW_ALPHA_DATATYPE, "GLOW_ALPHA" };
}

const char *CParticleSystemMgr::GetParticleAttributeName(int attribute) const
{
    if (static_cast<unsigned>(attribute) >= MAX_PARTICLE_ATTRIBUTES) return "unknown";
    return s_AttributeTable[attribute].pName;
}

EAttributeDataType CParticleSystemMgr::GetParticleAttributeDataType(int attribute) const
{
    // Callers must supply a valid attribute index, as in the native API.
    return s_AttributeTable[attribute].nDataType;
}

void CParticleSystemMgr::AddParticleOperator(ParticleFunctionType_t type,
    IParticleOperatorDefinition *factory)
{
    m_ParticleOperators[type].AddToTail(factory);
}

CUtlVector<IParticleOperatorDefinition *> &CParticleSystemMgr::GetAvailableParticleOperatorList(ParticleFunctionType_t type)
{
    return m_ParticleOperators[type];
}
