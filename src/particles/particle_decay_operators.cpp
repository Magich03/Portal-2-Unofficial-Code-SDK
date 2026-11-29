#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <climits>

class C_OP_Decay final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_Decay);
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_LIFE_DURATION_MASK | PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    void Operate(CParticleCollection *particles, float, void *) const override
    {
        // The native operator visits every lane in each active four-particle
        // block. ApplyKillList trims inactive tail indices before compaction.
        for (int i = 0; i < particles->m_nPaddedActiveParticles * 4; ++i)
        {
            const float lifetime = *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION, i);
            const float age = particles->m_flCurTime -
                *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME, i);
            if (lifetime <= 0.0f || lifetime <= age) particles->KillParticle(i);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_Decay, "Lifespan Decay", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_Decay)
END_PARTICLE_OPERATOR_UNPACK(C_OP_Decay)

class C_OP_RadiusDecay final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RadiusDecay);
    float m_flMinRadius;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_RADIUS_MASK; }
    void Operate(CParticleCollection *particles, float, void *) const override
    {
        for (int i = 0; i < particles->m_nPaddedActiveParticles * 4; ++i)
            if (*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS, i) <= m_flMinRadius)
                particles->KillParticle(i);
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_RadiusDecay, "Lifespan Minimum Radius Decay", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RadiusDecay)
    DMXELEMENT_UNPACK_FIELD("minimum radius", "1", float, m_flMinRadius)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RadiusDecay)

namespace
{
void KillDecayLanes(CParticleCollection *particles, int first, fltx4 dead)
{
    const int mask = TestSignSIMD(dead);
    for (int lane = 0; lane < 4; ++lane)
        if (mask & (1 << lane)) particles->KillParticle(first + lane);
}
}

class C_OP_AlphaDecay final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_AlphaDecay);
    float m_flMinAlpha;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_ALPHA_MASK | PARTICLE_ATTRIBUTE_ALPHA2_MASK; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    void InitParams(CParticleSystemDefinition *) override
    {
        if (m_flMinAlpha < 0.0f) m_flMinAlpha = 0.0f;
    }
    void Operate(CParticleCollection *particles, float, void *) const override
    {
        // Native alpha decay compares the product of both alpha attributes and
        // includes one float epsilon in the threshold.
        const fltx4 minimum = AddSIMD(ReplicateX4(m_flMinAlpha), ReplicateX4(0x1p-23f));
        for (int first = 0; first < particles->m_nPaddedActiveParticles * 4; first += 4)
        {
            const fltx4 alpha = LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA, first));
            const fltx4 alpha2 = LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2, first));
            KillDecayLanes(particles, first, CmpLeSIMD(MulSIMD(alpha2, alpha), minimum));
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_AlphaDecay, "Lifespan Minimum Alpha Decay", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_AlphaDecay)
    DMXELEMENT_UNPACK_FIELD("minimum alpha", "0", float, m_flMinAlpha)
END_PARTICLE_OPERATOR_UNPACK(C_OP_AlphaDecay)

class C_OP_VelocityDecay final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_VelocityDecay);
    float m_flMinVelocity;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_PREV_XYZ_MASK; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    void Operate(CParticleCollection *particles, float, void *) const override
    {
        // Preserve the native reciprocal estimate: exact division changes which
        // particles are removed close to the minimum-speed threshold.
        const fltx4 inverseDt = ReciprocalEstSIMD(ReplicateX4(particles->m_flDt));
        const fltx4 minimum = ReplicateX4(m_flMinVelocity);
        for (int first = 0; first < particles->m_nPaddedActiveParticles * 4; first += 4)
        {
            const float *position = particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ, first);
            const float *previous = particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ, first);
            const fltx4 x = SubSIMD(LoadAlignedSIMD(position), LoadAlignedSIMD(previous));
            const fltx4 y = SubSIMD(LoadAlignedSIMD(position + 4), LoadAlignedSIMD(previous + 4));
            const fltx4 z = SubSIMD(LoadAlignedSIMD(position + 8), LoadAlignedSIMD(previous + 8));
            const fltx4 distance = SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(x, x), MulSIMD(y, y)), MulSIMD(z, z)));
            KillDecayLanes(particles, first, CmpLeSIMD(MulSIMD(distance, inverseDt), minimum));
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_VelocityDecay, "Lifespan Minimum Velocity Decay", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_VelocityDecay)
    DMXELEMENT_UNPACK_FIELD("minimum velocity", "1", float, m_flMinVelocity)
END_PARTICLE_OPERATOR_UNPACK(C_OP_VelocityDecay)

class C_OP_DecayMaintainCount final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DecayMaintainCount);
    int m_nParticlesToMaintain;
    int m_nScaleControlPoint;
    int m_nScaleControlPointField;
    float m_flDecayDelay;
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_LIFE_DURATION_MASK; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    size_t GetRequiredContextBytes() const override { return sizeof(int); }
    void InitializeContextData(CParticleCollection *, void *context) const override
    { *static_cast<int *>(context) = 0; }
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nScaleControlPoint = clamp(m_nScaleControlPoint, -1, 64);
        m_nScaleControlPointField = clamp(m_nScaleControlPointField, 0, 2);
    }
    void Operate(CParticleCollection *particles, float, void *context) const override
    {
        int target = m_nParticlesToMaintain;
        if (m_nScaleControlPoint >= 0)
        {
            float scaled = particles->GetControlPointAtCurrentTime(m_nScaleControlPoint)[m_nScaleControlPointField] *
                static_cast<float>(target);
            const float maximum = static_cast<float>(particles->m_pDef->m_nMaxParticles);
            if (scaled > maximum) scaled = maximum;
            // CVTTSS2SI returns INT_MIN for NaN and out-of-range values. Avoid
            // undefined float-to-int conversion while retaining that contract.
            target = scaled >= -2147483648.0f && scaled < 2147483648.0f ? static_cast<int>(scaled) : INT_MIN;
        }
        int &scheduled = *static_cast<int *>(context);
        int excess = particles->m_nActiveParticles > target ?
            static_cast<int>(static_cast<uint32>(particles->m_nActiveParticles) -
                             static_cast<uint32>(scheduled) - static_cast<uint32>(target)) : 0;
        for (int i = 0; i < particles->m_nActiveParticles; ++i)
        {
            const float created = *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME, i);
            float *lifetime = particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION, i);
            const float age = particles->m_flCurTime - created;
            if (age > *lifetime)
            {
                particles->KillParticle(i);
                --excess;
                scheduled = MAX(0, scheduled - 1);
            }
            else if (excess > 0)
            {
                const float deadline = particles->m_flCurTime + m_flDecayDelay;
                // Native compares duration with the absolute deadline before
                // storing deadline minus creation time; preserve this ordering.
                if (*lifetime > deadline)
                {
                    --excess;
                    *lifetime = deadline - created;
                    ++scheduled;
                }
            }
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_DecayMaintainCount, "Lifespan Maintain Count Decay", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DecayMaintainCount)
    DMXELEMENT_UNPACK_FIELD("count to maintain", "100", int, m_nParticlesToMaintain)
    DMXELEMENT_UNPACK_FIELD("decay delay", "0", float, m_flDecayDelay)
    DMXELEMENT_UNPACK_FIELD("maintain count scale control point", "-1", int, m_nScaleControlPoint)
    DMXELEMENT_UNPACK_FIELD("maintain count scale control point field", "0", int, m_nScaleControlPointField)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DecayMaintainCount)

void RegisterParticleDecayOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_DecayFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_RadiusDecayFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_AlphaDecayFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_VelocityDecayFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_DecayMaintainCountFactory);
}
