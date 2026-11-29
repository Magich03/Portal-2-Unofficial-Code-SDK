#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <climits>

namespace
{
struct BurstContext
{
    int remaining;
    int requested;
    bool countUpdated;
    float restartTime;
    float startTime;
    bool enabled;
};
static_assert(sizeof(BurstContext) == 24, "Native burst context size");
uint64 ControlPointBit(int point)
{
    // Native 64-bit shift helper returns zero for counts >= 64.
    return point >= 0 && point < 64 ? uint64(1) << point : 0;
}
}
class C_OP_InstantaneousEmitter final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_InstantaneousEmitter);
    int m_nParticlesToEmit;
    int m_nMinParticlesToEmit;
    float m_flStartTime;
    float m_flStartTimeMax;
    int m_nMaxEmittedPerFrame;
    int m_nScaleControlPoint;
    int m_nScaleControlPointField;
    int m_nSnapshotControlPoint;

    void UpdateActualParticlesToEmit(CParticleCollection *particles, BurstContext &state, bool force) const
    {
        if (state.countUpdated && !force) return;
        int count = state.requested;
        if (m_nSnapshotControlPoint >= 0)
        {
            CParticleSnapshot *snapshot = particles->GetControlPointSnapshot(m_nSnapshotControlPoint);
            if (snapshot) count = snapshot->NumCols();
        }
        else if (m_nScaleControlPoint >= 0)
        {
            Vector scale;
            // The native scaling query uses the configured start time, not
            // the randomized start time stored in the emission context.
            const float when = m_flStartTime + state.restartTime;
            if (particles->m_flCurTime >= when && when >= particles->m_flCurTime - particles->m_flPreviousDt)
                particles->GetControlPointAtTime(m_nScaleControlPoint, when, &scale);
            else scale = particles->GetControlPointAtCurrentTime(m_nScaleControlPoint);
            const float value = float(state.requested) * scale[m_nScaleControlPointField];
            count = value >= -2147483648.0f && value < 2147483648.0f ? int(value) : INT_MIN;
        }
        state.remaining = MAX(0, count);
        state.countUpdated = true;
    }
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    uint32 GetReadAttributes() const override { return 0; }
    uint64 GetReadControlPointMask() const override
    { return ControlPointBit(m_nScaleControlPoint) | ControlPointBit(m_nSnapshotControlPoint); }
    uint64 GetNonPositionalControlPointMask() const override { return ControlPointBit(m_nScaleControlPoint); }
    size_t GetRequiredContextBytes() const override { return sizeof(BurstContext); }
    void InitParams(CParticleSystemDefinition *definition) override
    {
        if (m_nMinParticlesToEmit >= 0 && m_nMinParticlesToEmit > m_nParticlesToEmit)
            V_swap(m_nMinParticlesToEmit, m_nParticlesToEmit);
        if (m_nMaxEmittedPerFrame < 0) m_nMaxEmittedPerFrame = MIN(definition->m_nMaxParticles, 5000);
        m_nScaleControlPointField = clamp(m_nScaleControlPointField, 0, 2);
        m_nScaleControlPoint = clamp(m_nScaleControlPoint, -1, 64);
        m_nSnapshotControlPoint = clamp(m_nSnapshotControlPoint, -1, 64);
    }
    void InitializeContextData(CParticleCollection *particles, void *context) const override
    {
        auto &state = *static_cast<BurstContext *>(context);
        state.requested = m_nMinParticlesToEmit >= 0 ? particles->RandomInt(m_nMinParticlesToEmit, m_nParticlesToEmit) : m_nParticlesToEmit;
        state.remaining = state.requested;
        state.countUpdated = false;
        state.restartTime = 0;
        state.enabled = true;
        state.startTime = m_flStartTimeMax > 0 ? particles->RandomFloat(m_flStartTime, m_flStartTimeMax) : m_flStartTime;
    }
    bool MayCreateMoreParticles(const CParticleCollection *, void *context) const override
    {
        const auto &state = *static_cast<BurstContext *>(context);
        return state.enabled && state.remaining > 0;
    }
    void StopEmission(CParticleCollection *, void *context, bool infiniteOnly) const override
    { if (!infiniteOnly) static_cast<BurstContext *>(context)->enabled = false; }
    void SkipToTime(float time, CParticleCollection *, void *context) const override
    {
        auto &state = *static_cast<BurstContext *>(context);
        if (time > m_flStartTime + state.restartTime + 2.0f) state.enabled = false;
    }
    void StartEmission(CParticleCollection *particles, void *context, bool infiniteOnly) const override
    {
        if (infiniteOnly) return;
        auto &state = *static_cast<BurstContext *>(context);
        UpdateActualParticlesToEmit(particles, state, true);
        SkipToTime(particles->m_flCurTime, particles, context);
        state.enabled = true;
    }
    void Restart(CParticleCollection *particles, void *context) override
    {
        auto &state = *static_cast<BurstContext *>(context);
        UpdateActualParticlesToEmit(particles, state, true);
        state.restartTime = particles->m_flCurTime;
        state.enabled = true;
        state.startTime = m_flStartTimeMax > 0 ? particles->RandomFloat(m_flStartTime, m_flStartTimeMax) : m_flStartTime;
    }
    uint32 Emit(CParticleCollection *particles, float, void *context) const override
    {
        auto &state = *static_cast<BurstContext *>(context);
        if (!state.enabled) return 0;
        const float when = state.startTime + state.restartTime;
        if (when > particles->m_flCurTime) return 0;
        UpdateActualParticlesToEmit(particles, state, false);
        if (state.remaining <= 0) return 0;
        int count = MIN(state.remaining, m_nMaxEmittedPerFrame);
        // Capacity loss consumes the burst quota, just as the native emitter.
        state.remaining -= count;
        count = MIN(count, particles->m_nMaxAllowedParticles - particles->m_nActiveParticles);
        if (!count) return 0;
        const int first = particles->m_nActiveParticles;
        particles->SetNActiveParticles(first + count);
        for (int i = first; i < first + count; ++i)
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME, i) = when;
        return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_InstantaneousEmitter, "emit_instantaneously", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_InstantaneousEmitter)
    DMXELEMENT_UNPACK_FIELD("emission_start_time", "0", float, m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emission_start_time max", "-1", float, m_flStartTimeMax)
    DMXELEMENT_UNPACK_FIELD("num_to_emit_minimum", "-1", int, m_nMinParticlesToEmit)
    DMXELEMENT_UNPACK_FIELD("num_to_emit", "100", int, m_nParticlesToEmit)
    DMXELEMENT_UNPACK_FIELD("maximum emission per frame", "-1", int, m_nMaxEmittedPerFrame)
    DMXELEMENT_UNPACK_FIELD("emission count scale control point", "-1", int, m_nScaleControlPoint)
    DMXELEMENT_UNPACK_FIELD("emission count scale control point field", "0", int, m_nScaleControlPointField)
    DMXELEMENT_UNPACK_FIELD("control point with snapshot data", "-1", int, m_nSnapshotControlPoint)
END_PARTICLE_OPERATOR_UNPACK(C_OP_InstantaneousEmitter)

void RegisterParticleBurstEmitter(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_EMITTER, &s_C_OP_InstantaneousEmitterFactory);
}
