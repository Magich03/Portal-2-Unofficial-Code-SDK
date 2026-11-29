#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <climits>

namespace
{
struct MaintainContext
{
    int target;
    float restartTime;
    bool enabled;
};
static_assert(sizeof(MaintainContext) == 12, "Native maintain context size");
uint64 MaintainControlPointBit(int point)
{ return point >= 0 && point < 64 ? uint64(1) << point : 0; }
}
class C_OP_MaintainEmitter final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_MaintainEmitter);
    int m_nParticlesToMaintain;
    float m_flStartTime;
    int m_nScaleControlPoint;
    int m_nScaleControlPointField;
    int m_nSnapshotControlPoint;

    void UpdateActualParticlesToMaintain(CParticleCollection *particles, MaintainContext &state) const
    {
        int count = m_nParticlesToMaintain;
        if (m_nSnapshotControlPoint >= 0)
        {
            CParticleSnapshot *snapshot = particles->GetControlPointSnapshot(m_nSnapshotControlPoint);
            if (snapshot) count = snapshot->NumCols();
        }
        else if (m_nScaleControlPoint >= 0)
        {
            Vector scale;
            const float when = m_flStartTime + state.restartTime;
            if (particles->m_flCurTime >= when && when >= particles->m_flCurTime - particles->m_flPreviousDt)
                particles->GetControlPointAtTime(m_nScaleControlPoint, when, &scale);
            else scale = particles->GetControlPointAtCurrentTime(m_nScaleControlPoint);
            const float value = float(m_nParticlesToMaintain) * scale[m_nScaleControlPointField];
            count = value >= -2147483648.0f && value < 2147483648.0f ? int(value) : INT_MIN;
        }
        state.target = MAX(0, count);
    }
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    uint32 GetReadAttributes() const override { return 0; }
    uint64 GetReadControlPointMask() const override
    { return MaintainControlPointBit(m_nScaleControlPoint) | MaintainControlPointBit(m_nSnapshotControlPoint); }
    uint64 GetNonPositionalControlPointMask() const override { return GetReadControlPointMask(); }
    size_t GetRequiredContextBytes() const override { return sizeof(MaintainContext); }
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nScaleControlPointField = clamp(m_nScaleControlPointField, 0, 2);
        m_nScaleControlPoint = clamp(m_nScaleControlPoint, -1, 64);
        m_nSnapshotControlPoint = clamp(m_nSnapshotControlPoint, -1, 64);
    }
    void InitializeContextData(CParticleCollection *, void *context) const override
    {
        auto &state = *static_cast<MaintainContext *>(context);
        state.target = m_nParticlesToMaintain;
        state.restartTime = 0;
        state.enabled = true;
    }
    bool MayCreateMoreParticles(const CParticleCollection *, void *context) const override
    { return static_cast<MaintainContext *>(context)->enabled; }
    void StopEmission(CParticleCollection *, void *context, bool) const override
    { static_cast<MaintainContext *>(context)->enabled = false; }
    void StartEmission(CParticleCollection *, void *context, bool) const override
    { static_cast<MaintainContext *>(context)->enabled = true; }
    void Restart(CParticleCollection *particles, void *context) override
    {
        auto &state = *static_cast<MaintainContext *>(context);
        state.restartTime = particles->m_flCurTime;
        state.enabled = true;
    }
    uint32 Emit(CParticleCollection *particles, float, void *context) const override
    {
        auto &state = *static_cast<MaintainContext *>(context);
        if (!state.enabled) return 0;
        const float start = m_flStartTime + state.restartTime;
        if (start > particles->m_flCurTime) return 0;
        UpdateActualParticlesToMaintain(particles, state);
        const int first = particles->m_nActiveParticles;
        if (first >= state.target || state.target <= 0) return 0;
        const int count = MIN(state.target - first, particles->m_nMaxAllowedParticles - first);
        if (count < 0) return 0;
        particles->SetNActiveParticles(first + count);
        float created = particles->m_flPrevSimTime > start ? particles->m_flPrevSimTime : start;
        // Native returns the creation-time mask even at zero remaining capacity.
        // Avoid an unused division by zero without changing that return value.
        if (!count) return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
        const float interval = (particles->m_flCurTime - created) / float(count);
        for (int i = first; i < first + count; ++i)
        {
            if (!(particles->m_flCurTime > created)) created = particles->m_flCurTime;
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_CREATION_TIME, i) = created;
            created += interval;
        }
        return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_MaintainEmitter, "emit to maintain count", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_MaintainEmitter)
    DMXELEMENT_UNPACK_FIELD("emission start time", "0", float, m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("count to maintain", "100", int, m_nParticlesToMaintain)
    DMXELEMENT_UNPACK_FIELD("maintain count scale control point", "-1", int, m_nScaleControlPoint)
    DMXELEMENT_UNPACK_FIELD("maintain count scale control point field", "0", int, m_nScaleControlPointField)
    DMXELEMENT_UNPACK_FIELD("control point with snapshot data", "-1", int, m_nSnapshotControlPoint)
END_PARTICLE_OPERATOR_UNPACK(C_OP_MaintainEmitter)

void RegisterParticleMaintainEmitter(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_EMITTER, &s_C_OP_MaintainEmitterFactory);
}
