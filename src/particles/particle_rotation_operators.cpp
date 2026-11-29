#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>

class CSpinUpdateBase : public CParticleOperatorInstance
{
public:
    virtual int GetAttributeToSpin() const = 0;
    virtual int GetSpinSpeedAttribute() const = 0;
    uint32 GetWrittenAttributes() const override { return 1u << GetAttributeToSpin(); }
    uint32 GetReadAttributes() const override
    {
        return GetWrittenAttributes() | (1u << GetSpinSpeedAttribute()) |
            PARTICLE_ATTRIBUTE_CREATION_TIME_MASK;
    }
    uint32 GetFilter() const override { return FILTER_ROTATION_MASK; }
    void Operate(CParticleCollection *particles, float strength, void *) const override
    {
        const fltx4 dt = ReplicateX4(particles->m_flDt);
        const fltx4 scale = ReplicateX4(strength);
        for (int first = 0; first < particles->m_nActiveParticles; first += 4)
        {
            const fltx4 age = SubSIMD(particles->m_fl4CurTime,
                LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME, first)));
            // Newly emitted particles only rotate for their age within this
            // step. Native code does not clamp negative ages or wrap angles.
            fltx4 delta = MulSIMD(MinSIMD(dt, age), scale);
            delta = MulSIMD(delta, LoadAlignedSIMD(
                particles->GetFloatAttributePtr(GetSpinSpeedAttribute(), first)));
            float *angle = particles->GetFloatAttributePtrForWrite(GetAttributeToSpin(), first);
            StoreAlignedSIMD(angle, AddSIMD(delta, LoadAlignedSIMD(angle)));
        }
    }
};

class C_OP_SpinUpdate final : public CSpinUpdateBase
{
    DECLARE_PARTICLE_OPERATOR(C_OP_SpinUpdate);
public:
    int GetAttributeToSpin() const override { return PARTICLE_ATTRIBUTE_ROTATION; }
    int GetSpinSpeedAttribute() const override { return PARTICLE_ATTRIBUTE_ROTATION_SPEED; }
};
DEFINE_PARTICLE_OPERATOR(C_OP_SpinUpdate, "Rotation Basic", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_SpinUpdate)
END_PARTICLE_OPERATOR_UNPACK(C_OP_SpinUpdate)

class CGeneralSpin : public CParticleOperatorInstance
{
protected:
    int m_nSpinRateDegrees;
    int m_nSpinRateMinDegrees;
    float m_fSpinRateRadians;
    float m_fSpinRateStopTime;
    float m_fSpinRateMinRadians;
public:
    virtual int GetAttributeToSpin() const = 0;
    uint32 GetWrittenAttributes() const override
    { return m_nSpinRateDegrees ? 1u << GetAttributeToSpin() : 0; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_LIFE_DURATION_MASK | PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    void InitParams(CParticleSystemDefinition *) override
    {
        constexpr double degreesToRadians = 0.017453292519943295;
        m_fSpinRateRadians = float(double(float(m_nSpinRateDegrees)) * degreesToRadians);
        m_fSpinRateMinRadians = float(double(float(m_nSpinRateMinDegrees)) * degreesToRadians);
    }
    void Operate(CParticleCollection *particles, float strength, void *) const override
    {
        const float rate = m_fSpinRateRadians * strength;
        if (rate == 0.0f) return;
        constexpr double pi = 3.141592653589793;
        constexpr float fullTurn = 6.2831854820251465f;
        float step = float(std::fabs(double(rate * 2.0f) * pi) * double(particles->m_flDt));
        if (m_fSpinRateStopTime == 0.0f) step = float(std::fmod(double(step), double(fullTurn)));
        if (rate < 0.0f) step = -step;
        const fltx4 increment = ReplicateX4(step);
        const fltx4 minimum = ReplicateX4(float(std::fabs(double(m_fSpinRateMinRadians * 2.0f) * pi) * double(particles->m_flDt)));
        const fltx4 zero = ReplicateX4(0.0f), one = ReplicateX4(1.0f);
        const fltx4 turn = ReplicateX4(fullTurn), negativeTurn = ReplicateX4(-fullTurn);
        for (int first = 0; first < particles->m_nActiveParticles; first += 4)
        {
            fltx4 inverseStop = zero;
            if (m_fSpinRateStopTime != 0.0f)
                inverseStop = DivSIMD(one, MulSIMD(LoadAlignedSIMD(
                    particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION, first)), ReplicateX4(m_fSpinRateStopTime)));
            const fltx4 age = SubSIMD(particles->m_fl4CurTime, LoadAlignedSIMD(
                particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME, first)));
            fltx4 delta = MulSIMD(MaxSIMD(zero, SubSIMD(one, MulSIMD(age, inverseStop))), increment);
            // Preserve the native signed comparison against the minimum step.
            delta = MaskedAssign(CmpLeSIMD(delta, minimum), minimum, delta);
            float *angle = particles->GetFloatAttributePtrForWrite(GetAttributeToSpin(), first);
            fltx4 value = AddSIMD(delta, LoadAlignedSIMD(angle));
            if (!particles->IsUsingInterpolatedRendering())
            {
                const fltx4 below = CmpLeSIMD(value, negativeTurn);
                value = MaskedAssign(CmpLeSIMD(turn, value), SubSIMD(value, turn), value);
                value = MaskedAssign(below, AddSIMD(value, turn), value);
            }
            StoreAlignedSIMD(angle, value);
        }
    }
};
class C_OP_Spin final : public CGeneralSpin
{
    DECLARE_PARTICLE_OPERATOR(C_OP_Spin);
public:
    int GetAttributeToSpin() const override { return PARTICLE_ATTRIBUTE_ROTATION; }
};
DEFINE_PARTICLE_OPERATOR(C_OP_Spin, "Rotation Spin Roll", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_Spin)
    DMXELEMENT_UNPACK_FIELD("spin_rate_degrees", "0", int, m_nSpinRateDegrees)
    DMXELEMENT_UNPACK_FIELD("spin_stop_time", "0", float, m_fSpinRateStopTime)
    DMXELEMENT_UNPACK_FIELD("spin_rate_min", "0", int, m_nSpinRateMinDegrees)
END_PARTICLE_OPERATOR_UNPACK(C_OP_Spin)
class C_OP_SpinYaw final : public CGeneralSpin
{
    DECLARE_PARTICLE_OPERATOR(C_OP_SpinYaw);
public:
    int GetAttributeToSpin() const override { return PARTICLE_ATTRIBUTE_YAW; }
};
DEFINE_PARTICLE_OPERATOR(C_OP_SpinYaw, "Rotation Spin Yaw", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_SpinYaw)
    DMXELEMENT_UNPACK_FIELD("yaw_rate_degrees", "0", int, m_nSpinRateDegrees)
    DMXELEMENT_UNPACK_FIELD("yaw_stop_time", "0", float, m_fSpinRateStopTime)
    DMXELEMENT_UNPACK_FIELD("yaw_rate_min", "0", int, m_nSpinRateMinDegrees)
END_PARTICLE_OPERATOR_UNPACK(C_OP_SpinYaw)

void RegisterParticleRotationOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_SpinUpdateFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_SpinFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_SpinYawFactory);
}
