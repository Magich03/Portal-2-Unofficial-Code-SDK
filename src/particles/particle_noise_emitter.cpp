#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>
#include <climits>

namespace
{
struct NoiseEmitterContext
{
    float total;
    int accounted;
    float initialStart;
    float restartTime;
    bool enabled;
};
static_assert(sizeof(NoiseEmitterContext) == 20, "Native noise emitter context size");
}
class C_OP_NoiseEmitter final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_NoiseEmitter);
    float m_flEmissionDuration;
    float m_flStartTime;
    float m_flTimePerEmission;
    float m_flEmissionScale;
    bool m_bAbsVal;
    bool m_bAbsValInv;
    float m_flOffset;
    float m_flOutputMin;
    float m_flOutputMax;
    float m_flNoiseScale;
    float m_flNoiseScaleLoc;
    Vector m_vecOffsetLoc;
    float m_flWorldTimeScale;
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    uint32 GetReadAttributes() const override { return 0; }
    size_t GetRequiredContextBytes() const override { return sizeof(NoiseEmitterContext); }
    void InitParams(CParticleSystemDefinition *) override
    { if (m_flEmissionDuration < 0) m_flEmissionDuration = 0; }
    void InitializeContextData(CParticleCollection *, void *context) const override
    {
        auto &state = *static_cast<NoiseEmitterContext *>(context);
        state.total = 1; state.accounted = 0; state.initialStart = m_flStartTime;
        state.restartTime = 0; state.enabled = true;
    }
    bool MayCreateMoreParticles(const CParticleCollection *particles, void *context) const override
    {
        const auto &state = *static_cast<NoiseEmitterContext *>(context);
        if (!state.enabled) return false;
        return m_flEmissionDuration == 0 || !(particles->m_flCurTime - particles->m_flDt >
            m_flStartTime + state.restartTime + m_flEmissionDuration);
    }
    void StopEmission(CParticleCollection *, void *context, bool infiniteOnly) const override
    {
        if (!infiniteOnly || m_flEmissionDuration == 0) static_cast<NoiseEmitterContext *>(context)->enabled = false;
    }
    void StartEmission(CParticleCollection *particles, void *context, bool infiniteOnly) const override
    {
        if (!infiniteOnly || m_flEmissionDuration == 0)
        {
            static_cast<NoiseEmitterContext *>(context)->enabled = true;
            SkipToTime(particles->m_flCurTime, particles, context);
        }
    }
    void Restart(CParticleCollection *particles, void *context) override
    {
        if (m_flEmissionDuration == 0) return;
        auto &state = *static_cast<NoiseEmitterContext *>(context);
        state.initialStart = m_flStartTime + particles->m_flCurTime;
        state.total = 1; state.accounted = 0; state.restartTime = particles->m_flCurTime;
    }
    void SkipToTime(float time, CParticleCollection *particles, void *context) const override
    {
        auto &state = *static_cast<NoiseEmitterContext *>(context);
        if (m_flStartTime + state.restartTime >= time) return;
        particles->GetHighestControlPoint();
        float strength;
        particles->CheckIfOperatorShouldRun(this, &strength, false);
        state.total = 1; state.accounted = 0;
    }
    uint32 Emit(CParticleCollection *particles, float strength, void *context) const override
    {
        const float scale = m_flEmissionScale * float(particles->GetHighestControlPoint());
        const float coordinate = (particles->m_flCurTime + m_flOffset) * m_flNoiseScale;
        FourVectors coordinates;
        // Native samples the millisecond clock separately for each coordinate.
        // Double arithmetic retains the unsigned x87 clock conversion before
        // rounding the product to float. Spatial offset members are unused.
        coordinates.x = ReplicateX4(coordinate + float(double(Plat_MSTime()) * double(m_flWorldTimeScale)));
        coordinates.y = ReplicateX4(coordinate + float(double(Plat_MSTime()) * double(m_flWorldTimeScale)));
        coordinates.z = ReplicateX4(coordinate + float(double(Plat_MSTime()) * double(m_flWorldTimeScale)));
        float noise = SubFloat(NoiseSIMD(coordinates), 0);
        if (m_bAbsVal) noise = std::fabs(noise);
        if (m_bAbsValInv) noise = 1.0f - noise;
        const float factor = m_bAbsVal ? 1.0f : 0.5f;
        const float range = m_flOutputMax - m_flOutputMin;
        const float multiplier = range * factor;
        const float offset = (1.0f - factor) * range + m_flOutputMin;
        float rate = multiplier * noise + offset;
        if (rate < 0) rate = 0;
        else if (rate > 2147483648.0f) rate = 2147483648.0f;
        rate *= strength;
        if (scale != 0) rate *= scale;
        if (rate == 0 || !MayCreateMoreParticles(particles, context)) return 0;
        auto &state = *static_cast<NoiseEmitterContext *>(context);
        const float start = m_flStartTime + state.restartTime;
        float end = particles->m_flCurTime;
        if (start > end) return 0;
        float begin = end - particles->m_flDt;
        if (m_flEmissionDuration != 0)
        {
            if (start > begin) begin = start;
            if (end > start + m_flEmissionDuration) end = start + m_flEmissionDuration;
        }
        const float span = end - begin;
        state.total += span * rate;
        const float needed = std::floor(state.total) - float(state.accounted);
        int count = needed >= -2147483648.0f && needed < 2147483648.0f ? int(needed) : INT_MIN;
        state.accounted = int(uint32(state.accounted) + uint32(count));
        if (!count) return 0;
        const int first = particles->m_nActiveParticles;
        count = MIN(count, particles->m_nMaxAllowedParticles - first);
        if (count <= 0) return 0;
        particles->SetNActiveParticles(first + count);
        const float interval = span / float(count);
        float created = begin + interval;
        for (int i = first; i < first + count; ++i)
        {
            if (!(end > created)) created = end;
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME, i) = created;
            created += interval;
        }
        return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_NoiseEmitter, "emit noise", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_NoiseEmitter)
    DMXELEMENT_UNPACK_FIELD("emission_start_time", "0", float, m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emission_duration", "0", float, m_flEmissionDuration)
    DMXELEMENT_UNPACK_FIELD("scale emission to used control points", "0.0", float, m_flEmissionScale)
    DMXELEMENT_UNPACK_FIELD("time noise coordinate scale", "0.1", float, m_flNoiseScale)
    DMXELEMENT_UNPACK_FIELD("time coordinate offset", "0", float, m_flOffset)
    DMXELEMENT_UNPACK_FIELD("absolute value", "0", bool, m_bAbsVal)
    DMXELEMENT_UNPACK_FIELD("invert absolute value", "0", bool, m_bAbsValInv)
    DMXELEMENT_UNPACK_FIELD("emission minimum", "0", float, m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("emission maximum", "100", float, m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("world time noise coordinate scale", "0", float, m_flWorldTimeScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_NoiseEmitter)
void RegisterParticleNoiseEmitter(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_EMITTER, &s_C_OP_NoiseEmitterFactory); }
void RegisterParticleEmitters(CParticleSystemMgr &manager)
{
    RegisterParticleContinuousEmitter(manager);
    RegisterParticleBurstEmitter(manager);
    RegisterParticleNoiseEmitter(manager);
    RegisterParticleMaintainEmitter(manager);
}
