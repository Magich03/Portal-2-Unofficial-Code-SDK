#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>
#include <climits>

extern int g_nParticle_Multiplier;
bool g_bDontMakeSkipToTimeTakeForever = false;
namespace
{
struct ContinuousContext
{
    float total;
    int accounted;
    float initialStart;
    float restartTime;
    bool enabled;
};
static_assert(sizeof(ContinuousContext) == 20, "Native continuous context size");
int ParticleTruncate(float value)
{ return value >= -2147483648.0f && value < 2147483648.0f ? int(value) : INT_MIN; }
void WriteContinuousTimes(CParticleCollection *particles, int first, int count, float begin, float end, float span)
{
    if (!count) return;
    const float interval = span / float(count);
    float created = begin + interval;
    for (int i = first; i < first + count; ++i)
    {
        if (!(end > created)) created = end;
        *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME, i) = created;
        created += interval;
    }
}
}
class C_OP_ContinuousEmitter final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ContinuousEmitter);
    float m_flEmissionDuration;
    float m_flStartTime;
    float m_flEmitRate;
    float m_flTimePerEmission;
    float m_flEmissionScale;
    int m_nScaleControlPoint;
    int m_nScaleControlPointField;
    bool m_bScalePerParticle;
    bool m_bInitFromKilledParentParticles;

    float ScaledRate(CParticleCollection *particles, float strength, bool skipping) const
    {
        float rate = m_flEmitRate * strength;
        if (m_nScaleControlPoint >= 0)
        {
            Vector position;
            particles->GetControlPointAtTime(m_nScaleControlPoint, particles->m_flCurTime, &position);
            float factor = position[m_nScaleControlPointField];
            if (factor < 0) factor = 0;
            rate *= factor;
        }
        float scale = m_flEmissionScale * float(particles->GetHighestControlPoint());
        if (!skipping && m_bScalePerParticle)
            scale = m_flEmissionScale * (particles->m_pParent ? float(particles->m_pParent->m_nActiveParticles) : 1.0f);
        if (scale != 0 || (!skipping && m_bScalePerParticle)) rate *= scale;
        return rate;
    }
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    uint32 GetReadAttributes() const override { return 0; }
    uint64 GetReadControlPointMask() const override
    { return m_nScaleControlPoint >= 0 && m_nScaleControlPoint < 64 ? uint64(1) << m_nScaleControlPoint : 0; }
    uint64 GetNonPositionalControlPointMask() const override { return GetReadControlPointMask(); }
    size_t GetRequiredContextBytes() const override { return sizeof(ContinuousContext); }
    void InitParams(CParticleSystemDefinition *) override
    {
        if (m_flEmitRate < 0) m_flEmitRate = 0;
        if (m_flEmissionDuration < 0) m_flEmissionDuration = 0;
        m_flEmitRate *= float(g_nParticle_Multiplier);
    }
    void InitializeContextData(CParticleCollection *, void *context) const override
    {
        auto &state = *static_cast<ContinuousContext *>(context);
        state.total = 0; state.accounted = 0; state.initialStart = m_flStartTime;
        state.restartTime = 0; state.enabled = true;
    }
    bool ShouldRun(bool parentKills) const override { return parentKills == m_bInitFromKilledParentParticles; }
    bool MayCreateMoreParticles(const CParticleCollection *particles, void *context) const override
    {
        const auto &state = *static_cast<ContinuousContext *>(context);
        if (!state.enabled || m_bInitFromKilledParentParticles || m_flEmitRate <= 0) return false;
        return m_flEmissionDuration == 0 || !(particles->m_flCurTime - particles->m_flDt >
            m_flStartTime + state.restartTime + m_flEmissionDuration);
    }
    void StopEmission(CParticleCollection *, void *context, bool infiniteOnly) const override
    {
        if (!infiniteOnly || m_flEmissionDuration == 0) static_cast<ContinuousContext *>(context)->enabled = false;
    }
    void StartEmission(CParticleCollection *particles, void *context, bool infiniteOnly) const override
    {
        if (!infiniteOnly || m_flEmissionDuration == 0)
        {
            static_cast<ContinuousContext *>(context)->enabled = true;
            SkipToTime(particles->m_flCurTime, particles, context);
        }
    }
    void Restart(CParticleCollection *particles, void *context) override
    {
        if (m_flEmissionDuration == 0) return;
        auto &state = *static_cast<ContinuousContext *>(context);
        state.initialStart = m_flStartTime + particles->m_flCurTime;
        state.total = 0; state.accounted = 0; state.restartTime = particles->m_flCurTime;
    }
    uint32 Emit(CParticleCollection *particles, float strength, void *context) const override
    {
        auto &state = *static_cast<ContinuousContext *>(context);
        const float start = m_flStartTime + state.restartTime;
        if (start > particles->m_flCurTime) return 0;
        float begin, end = particles->m_flCurTime, span, amount;
        if (m_bInitFromKilledParentParticles)
        {
            int killed = 0; GetParentKillList(particles, killed);
            amount = float(killed);
            if (m_flEmissionDuration != 0) end = clamp(end, start, start + m_flEmissionDuration);
            begin = end; span = 0;
        }
        else
        {
            const float rate = ScaledRate(particles, strength, false);
            if (rate == 0 || !MayCreateMoreParticles(particles, context)) return 0;
            begin = end - particles->m_flDt;
            if (m_flEmissionDuration != 0)
            {
                if (!(begin > start)) begin = start;
                const float finish = start + m_flEmissionDuration;
                if (!(finish > end)) end = finish;
            }
            span = end - begin; amount = rate * span;
        }
        state.total += amount;
        int count = ParticleTruncate(std::floor(state.total) - float(state.accounted));
        state.accounted = int(uint32(state.accounted) + uint32(count));
        if (!count) return 0;
        const int first = particles->m_nActiveParticles;
        count = MIN(count, particles->m_nMaxAllowedParticles - first);
        if (!count) return 0;
        particles->SetNActiveParticles(first + count);
        WriteContinuousTimes(particles, first, count, begin, end, span);
        return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
    }
    void SkipToTime(float time, CParticleCollection *particles, void *context) const override
    {
        auto &state = *static_cast<ContinuousContext *>(context);
        const float start = m_flStartTime + state.restartTime;
        if (start >= time || m_bInitFromKilledParentParticles) return;
        float strength = 1.0f;
        if (!particles->CheckIfOperatorShouldRun(this, &strength, false)) strength = 1.0f;
        const float rate = ScaledRate(particles, strength, true);
        const float now = particles->m_flCurTime;
        float begin = now - time;
        if (m_flEmissionDuration != 0 && start > begin) begin = start;
        const float span = float(MIN(double(now - begin), 4.0));
        state.total = span * rate; state.accounted = 0;
        int count = ParticleTruncate(std::floor(state.total));
        const int first = particles->m_nActiveParticles;
        count = MIN(count, particles->m_nMaxAllowedParticles - first);
        particles->SetNActiveParticles(first + count);
        begin = now - span;
        WriteContinuousTimes(particles, first, count, begin, now, span);
        if (!g_bDontMakeSkipToTimeTakeForever)
        {
            const float oldest = now - particles->m_pDef->m_flNoDrawTimeToGoToSleep;
            if (!(begin > oldest)) begin = oldest;
            particles->m_flCurTime = begin; particles->m_fl4CurTime = ReplicateX4(begin);
            particles->m_flTargetDrawTime = begin;
            for (float simulated = begin; now > simulated; simulated = float(double(simulated) + 0.1))
                particles->Simulate(0.1f);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ContinuousEmitter, "emit_continuously", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ContinuousEmitter)
    DMXELEMENT_UNPACK_FIELD("emission_start_time", "0", float, m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emission_rate", "100", float, m_flEmitRate)
    DMXELEMENT_UNPACK_FIELD("emission_duration", "0", float, m_flEmissionDuration)
    DMXELEMENT_UNPACK_FIELD("scale emission to used control points", "0.0", float, m_flEmissionScale)
    DMXELEMENT_UNPACK_FIELD("use parent particles for emission scaling", "0", bool, m_bScalePerParticle)
    DMXELEMENT_UNPACK_FIELD("emission count scale control point", "-1", int, m_nScaleControlPoint)
    DMXELEMENT_UNPACK_FIELD("emission count scale control point field", "0", int, m_nScaleControlPointField)
    DMXELEMENT_UNPACK_FIELD("emit particles for killed parent particles", "0", bool, m_bInitFromKilledParentParticles)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ContinuousEmitter)
void RegisterParticleContinuousEmitter(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_EMITTER, &s_C_OP_ContinuousEmitterFactory); }
