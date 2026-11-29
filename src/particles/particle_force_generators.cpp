#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"

class C_OP_RandomForce final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RandomForce);
    Vector m_MinForce;
    Vector m_MaxForce;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    void AddForces(FourVectors *forces, CParticleCollection *, int blocks,
        float strength, void *) const override
    {
        fltx4 minimum[3], range[3];
        for (int axis = 0; axis < 3; ++axis)
        {
            minimum[axis] = ReplicateX4(m_MinForce[axis] * strength);
            range[axis] = SubSIMD(ReplicateX4(m_MaxForce[axis] * strength), minimum[axis]);
        }
        const int context = GetSIMDRandContext();
        for (int i = 0; i < blocks; ++i)
        {
            forces[i].x = AddSIMD(AddSIMD(MulSIMD(range[0], RandSIMD(context)), minimum[0]), forces[i].x);
            forces[i].y = AddSIMD(AddSIMD(MulSIMD(range[1], RandSIMD(context)), minimum[1]), forces[i].y);
            forces[i].z = AddSIMD(AddSIMD(MulSIMD(range[2], RandSIMD(context)), minimum[2]), forces[i].z);
        }
        ReleaseSIMDRandContext(context);
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_RandomForce, "random force", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RandomForce)
    DMXELEMENT_UNPACK_FIELD("min force", "0 0 0", Vector, m_MinForce)
    DMXELEMENT_UNPACK_FIELD("max force", "0 0 0", Vector, m_MaxForce)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RandomForce)

class C_OP_TimeVaryingForce final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_TimeVaryingForce);
    float m_flStartLerpTime;
    Vector m_StartingForce;
    float m_flEndLerpTime;
    Vector m_EndingForce;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    void AddForces(FourVectors *forces, CParticleCollection *particles, int blocks,
        float strength, void *) const override
    {
        fltx4 starting[3], range[3];
        for (int axis = 0; axis < 3; ++axis)
        {
            starting[axis] = ReplicateX4(m_StartingForce[axis] * strength);
            range[axis] = SubSIMD(ReplicateX4(m_EndingForce[axis] * strength), starting[axis]);
        }
        const fltx4 start = ReplicateX4(m_flStartLerpTime);
        const fltx4 inverseDuration = ReplicateX4(float(1.0 / double(m_flEndLerpTime - m_flStartLerpTime)));
        for (int i = 0; i < blocks; ++i)
        {
            const fltx4 age = SubSIMD(particles->m_fl4CurTime,
                LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME, i * 4)));
            // Keep native operand order, including equal-time/NaN behavior.
            const fltx4 fraction = MaxSIMD(Four_Zeros, MinSIMD(Four_Ones,
                MulSIMD(SubSIMD(age, start), inverseDuration)));
            forces[i].x = AddSIMD(AddSIMD(MulSIMD(range[0], fraction), starting[0]), forces[i].x);
            forces[i].y = AddSIMD(forces[i].y, AddSIMD(MulSIMD(range[1], fraction), starting[1]));
            forces[i].z = AddSIMD(forces[i].z, AddSIMD(MulSIMD(range[2], fraction), starting[2]));
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_TimeVaryingForce, "time varying force", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_TimeVaryingForce)
    DMXELEMENT_UNPACK_FIELD("time to start transition", "0", float, m_flStartLerpTime)
    DMXELEMENT_UNPACK_FIELD("starting force", "0 0 0", Vector, m_StartingForce)
    DMXELEMENT_UNPACK_FIELD("time to end transition", "10", float, m_flEndLerpTime)
    DMXELEMENT_UNPACK_FIELD("ending force", "0 0 0", Vector, m_EndingForce)
END_PARTICLE_OPERATOR_UNPACK(C_OP_TimeVaryingForce)

class C_OP_ForceBasedOnDistanceToPlane final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ForceBasedOnDistanceToPlane);
    float m_flMinDist;
    Vector m_vecForceAtMinDist;
    float m_flMaxDist;
    Vector m_vecForceAtMaxDist;
    Vector m_vecPlaneNormal;
    int m_nControlPointNumber;
    float m_flExponent;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    // Native metadata omits XYZ; movement supplies the position storage.
    uint32 GetReadAttributes() const override { return 0; }
    uint64 GetReadControlPointMask() const override
    {
        return (m_nControlPointNumber >= 0 && m_nControlPointNumber < 64)
            ? uint64(1) << m_nControlPointNumber : 0;
    }
    void AddForces(FourVectors *forces, CParticleCollection *particles, int blocks,
        float, void *) const override
    {
        const float duration = m_flMaxDist - m_flMinDist;
        const fltx4 inverseRange = ReplicateX4(duration != 0 ? float(1.0 / double(duration)) : 0.0f);
        const Vector &point = particles->GetControlPointAtCurrentTime(m_nControlPointNumber);
        FourVectors center, normal, minimum, range;
        center.DuplicateVector(point);
        normal.DuplicateVector(m_vecPlaneNormal);
        minimum.DuplicateVector(m_vecForceAtMinDist);
        range.DuplicateVector(m_vecForceAtMaxDist - m_vecForceAtMinDist);
        const fltx4 minimumDistance = ReplicateX4(m_flMinDist);
        const int exponent = static_cast<int>(m_flExponent * 4.0f);
        size_t stride;
        const FourVectors *position = particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ, &stride);
        for (int i = 0; i < blocks; ++i, position += stride)
        {
            const fltx4 x = MulSIMD(SubSIMD(position->x, center.x), normal.x);
            const fltx4 y = MulSIMD(SubSIMD(position->y, center.y), normal.y);
            const fltx4 z = MulSIMD(SubSIMD(position->z, center.z), normal.z);
            fltx4 fraction = MulSIMD(SubSIMD(AddSIMD(AddSIMD(y, x), z), minimumDistance), inverseRange);
            fraction = MaxSIMD(Four_Zeros, MinSIMD(Four_Ones, fraction));
            fraction = Pow_FixedPoint_Exponent_SIMD(fraction, exponent);
            // Native force ignores operator strength and does not normalize the plane normal.
            forces[i].x = AddSIMD(AddSIMD(MulSIMD(range.x, fraction), minimum.x), forces[i].x);
            forces[i].y = AddSIMD(forces[i].y, AddSIMD(MulSIMD(range.y, fraction), minimum.y));
            forces[i].z = AddSIMD(forces[i].z, AddSIMD(MulSIMD(range.z, fraction), minimum.z));
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ForceBasedOnDistanceToPlane, "Force based on distance from plane", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ForceBasedOnDistanceToPlane)
    DMXELEMENT_UNPACK_FIELD("Min distance from plane", "0", float, m_flMinDist)
    DMXELEMENT_UNPACK_FIELD("Force at Min distance", "0 0 0", Vector, m_vecForceAtMinDist)
    DMXELEMENT_UNPACK_FIELD("Max Distance from plane", "1", float, m_flMaxDist)
    DMXELEMENT_UNPACK_FIELD("Force at Max distance", "0 0 0", Vector, m_vecForceAtMaxDist)
    DMXELEMENT_UNPACK_FIELD("Plane Normal", "0 0 1", Vector, m_vecPlaneNormal)
    DMXELEMENT_UNPACK_FIELD("Control point number", "0", int, m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("Exponent", "1", float, m_flExponent)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ForceBasedOnDistanceToPlane)

class C_OP_TurbulenceForce final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_TurbulenceForce);
    float m_flNoiseCoordScale[4];
    Vector m_vecNoiseAmount[4];
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    void AddForces(FourVectors *forces, CParticleCollection *particles, int blocks,
        float, void *) const override
    {
        fltx4 scales[4];
        FourVectors amounts[4];
        for (int octave = 0; octave < 4; ++octave)
        {
            scales[octave] = ReplicateX4(m_flNoiseCoordScale[octave]);
            amounts[octave].DuplicateVector(m_vecNoiseAmount[octave]);
        }
        size_t stride;
        const FourVectors *position = particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ, &stride);
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            // Native evaluates all four octaves, including zero coordinate scales,
            // and does not multiply the resulting acceleration by operator strength.
            for (int octave = 0; octave < 4; ++octave)
            {
                FourVectors coordinates;
                coordinates.x = MulSIMD(scales[octave], position->x);
                coordinates.y = MulSIMD(scales[octave], position->y);
                coordinates.z = MulSIMD(scales[octave], position->z);
                const FourVectors noise = DNoiseSIMD(coordinates);
                forces[block].x = AddSIMD(MulSIMD(amounts[octave].x, noise.x), forces[block].x);
                forces[block].y = AddSIMD(forces[block].y, MulSIMD(amounts[octave].y, noise.y));
                forces[block].z = AddSIMD(forces[block].z, MulSIMD(amounts[octave].z, noise.z));
            }
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_TurbulenceForce, "turbulent force", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_TurbulenceForce)
    DMXELEMENT_UNPACK_FIELD("Noise scale 0", "1", float, m_flNoiseCoordScale[0])
    DMXELEMENT_UNPACK_FIELD("Noise amount 0", "1 1 1", Vector, m_vecNoiseAmount[0])
    DMXELEMENT_UNPACK_FIELD("Noise scale 1", "0", float, m_flNoiseCoordScale[1])
    DMXELEMENT_UNPACK_FIELD("Noise amount 1", ".5 .5 .5", Vector, m_vecNoiseAmount[1])
    DMXELEMENT_UNPACK_FIELD("Noise scale 2", "0", float, m_flNoiseCoordScale[2])
    DMXELEMENT_UNPACK_FIELD("Noise amount 2", ".25 .25 .25", Vector, m_vecNoiseAmount[2])
    DMXELEMENT_UNPACK_FIELD("Noise scale 3", "0", float, m_flNoiseCoordScale[3])
    DMXELEMENT_UNPACK_FIELD("Noise amount 3", ".125 .125 .125", Vector, m_vecNoiseAmount[3])
END_PARTICLE_OPERATOR_UNPACK(C_OP_TurbulenceForce)

class C_OP_AttractToControlPoint final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_AttractToControlPoint);
    float m_fForceAmount;
    float m_fFalloffPower;
    int m_nControlPointNumber;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    uint64 GetReadControlPointMask() const override
    {
        return (m_nControlPointNumber >= 0 && m_nControlPointNumber < 64)
            ? uint64(1) << m_nControlPointNumber : 0;
    }
    void AddForces(FourVectors *forces, CParticleCollection *particles, int blocks,
        float strength, void *) const override
    {
        const int exponent = static_cast<int>(m_fFalloffPower * -4.0f);
        const fltx4 amount = ReplicateX4(-(m_fForceAmount * strength));
        Vector point;
        particles->GetControlPointAtTime(m_nControlPointNumber, particles->m_flCurTime, &point);
        FourVectors center; center.DuplicateVector(point);
        size_t stride;
        const FourVectors *position = particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ, &stride);
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            const fltx4 x = SubSIMD(position->x, center.x);
            const fltx4 y = SubSIMD(position->y, center.y);
            const fltx4 z = SubSIMD(position->z, center.z);
            const fltx4 distance = SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(y, y), MulSIMD(x, x)), MulSIMD(z, z)));
            const fltx4 scale = MulSIMD(ReciprocalSaturateSIMD(distance), amount);
            const fltx4 scaledX = MulSIMD(x, scale);
            const fltx4 scaledY = MulSIMD(y, scale);
            const fltx4 scaledZ = MulSIMD(z, scale);
            const fltx4 falloff = Pow_FixedPoint_Exponent_SIMD(distance, exponent);
            // Mask after calculating falloff, matching native behavior at the target.
            const fltx4 valid = CmpLtSIMD(Four_Epsilons, distance);
            forces[block].x = AddSIMD(AndSIMD(MulSIMD(scaledX, falloff), valid), forces[block].x);
            forces[block].y = AddSIMD(AndSIMD(MulSIMD(scaledY, falloff), valid), forces[block].y);
            forces[block].z = AddSIMD(AndSIMD(MulSIMD(scaledZ, falloff), valid), forces[block].z);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_AttractToControlPoint, "Pull towards control point", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_AttractToControlPoint)
    DMXELEMENT_UNPACK_FIELD("amount of force", "0", float, m_fForceAmount)
    DMXELEMENT_UNPACK_FIELD("falloff power", "2", float, m_fFalloffPower)
    DMXELEMENT_UNPACK_FIELD("control point number", "0", int, m_nControlPointNumber)
END_PARTICLE_OPERATOR_UNPACK(C_OP_AttractToControlPoint)

class C_OP_TwistAroundAxis final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_TwistAroundAxis);
    float m_fForceAmount;
    Vector m_TwistAxis;
    bool m_bLocalSpace;
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    void AddForces(FourVectors *forces, CParticleCollection *particles, int blocks,
        float strength, void *) const override
    {
        FourVectors axis;
        axis.DuplicateVector(particles->TransformAxis(m_TwistAxis, m_bLocalSpace, 0));
        const fltx4 axisInverse = ReciprocalSqrtSIMD(AddSIMD(AddSIMD(
            MulSIMD(axis.y, axis.y), MulSIMD(axis.x, axis.x)), MulSIMD(axis.z, axis.z)));
        axis.x = MulSIMD(axisInverse, axis.x);
        axis.y = MulSIMD(axis.y, axisInverse);
        axis.z = MulSIMD(axis.z, axisInverse);
        Vector point;
        particles->GetControlPointAtTime(0, particles->m_flCurTime, &point);
        FourVectors center; center.DuplicateVector(point);
        const fltx4 amount = ReplicateX4(m_fForceAmount * strength);
        size_t stride;
        const FourVectors *position = particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ, &stride);
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            fltx4 x = SubSIMD(position->x, center.x);
            fltx4 y = SubSIMD(position->y, center.y);
            fltx4 z = SubSIMD(position->z, center.z);
            const fltx4 lengthSquared = AddSIMD(MulSIMD(z, z), AddSIMD(MulSIMD(x, x), MulSIMD(y, y)));
            const fltx4 inverse = ReciprocalSqrtSIMD(lengthSquared);
            x = MulSIMD(inverse, x); y = MulSIMD(y, inverse); z = MulSIMD(z, inverse);
            const fltx4 dot = AddSIMD(AddSIMD(MulSIMD(y, axis.y), MulSIMD(x, axis.x)), MulSIMD(z, axis.z));
            // Preserve the native component-wise subtraction, which uses the
            // direction itself rather than an axis projection.
            x = SubSIMD(x, MulSIMD(x, dot));
            y = SubSIMD(y, MulSIMD(y, dot));
            z = SubSIMD(z, MulSIMD(z, dot));
            const fltx4 adjustedLength = AddSIMD(AddSIMD(MulSIMD(x, x), MulSIMD(y, y)), MulSIMD(z, z));
            const fltx4 valid = AndSIMD(CmpLtSIMD(Four_Epsilons, lengthSquared),
                CmpLtSIMD(Four_Epsilons, adjustedLength));
            const fltx4 adjustedInverse = ReciprocalSqrtSIMD(adjustedLength);
            x = MulSIMD(adjustedInverse, x); y = MulSIMD(y, adjustedInverse); z = MulSIMD(z, adjustedInverse);
            const fltx4 tx = SubSIMD(MulSIMD(y, axis.z), MulSIMD(z, axis.y));
            const fltx4 ty = SubSIMD(MulSIMD(z, axis.x), MulSIMD(axis.z, x));
            const fltx4 tz = SubSIMD(MulSIMD(axis.y, x), MulSIMD(y, axis.x));
            forces[block].x = AddSIMD(forces[block].x, AndSIMD(MulSIMD(tx, amount), valid));
            forces[block].y = AddSIMD(forces[block].y, AndSIMD(MulSIMD(ty, amount), valid));
            forces[block].z = AddSIMD(forces[block].z, AndSIMD(MulSIMD(tz, amount), valid));
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_TwistAroundAxis, "twist around axis", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_TwistAroundAxis)
    DMXELEMENT_UNPACK_FIELD("amount of force", "0", float, m_fForceAmount)
    DMXELEMENT_UNPACK_FIELD("twist axis", "0 0 1", Vector, m_TwistAxis)
    DMXELEMENT_UNPACK_FIELD("object local space axis 0/1", "0", bool, m_bLocalSpace)
END_PARTICLE_OPERATOR_UNPACK(C_OP_TwistAroundAxis)

class C_OP_ParentVortices final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ParentVortices);
    float m_flForceScale;
    Vector m_vecTwistAxis;
    bool m_bFlipBasedOnYaw;
    struct Vortex
    {
        FourVectors center;
        fltx4 inverseRadiusSquared;
        fltx4 amount;
    };
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    void AddForces(FourVectors *forces, CParticleCollection *particles, int blocks,
        float strength, void *) const override
    {
        CParticleCollection *parent = particles->m_pParent;
        if (!parent || parent->m_nActiveParticles == 0) return;
        FourVectors axis; axis.DuplicateVector(m_vecTwistAxis);
        const fltx4 axisInverse = ReciprocalSqrtSIMD(AddSIMD(AddSIMD(
            MulSIMD(axis.x, axis.x), MulSIMD(axis.y, axis.y)), MulSIMD(axis.z, axis.z)));
        axis.x = MulSIMD(axisInverse, axis.x);
        axis.y = MulSIMD(axis.y, axisInverse);
        axis.z = MulSIMD(axis.z, axisInverse);
        // Native caches parent data on the stack. Aligned owned storage avoids a
        // parent-count-dependent stack allocation without changing the force data.
        CUtlVector<Vortex, CUtlMemoryAligned<Vortex, 16>> vortices;
        vortices.SetCount(parent->m_nActiveParticles);
        for (int i = 0; i < vortices.Count(); ++i)
        {
            Vortex &v = vortices[i];
            const float radius = *parent->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS, i);
            const fltx4 inverse = ReplicateX4(float(1.0 / (double(radius) + 0.00001)));
            v.inverseRadiusSquared = MulSIMD(inverse, inverse);
            v.amount = ReplicateX4((m_flForceScale * strength) *
                *parent->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA, i));
            const float *position = parent->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ, i);
            v.center.x = ReplicateX4(position[0]);
            v.center.y = ReplicateX4(position[4]);
            v.center.z = ReplicateX4(position[8]);
            // Despite the parameter name, native negates the vortex center,
            // not its axis, when parent yaw reaches double-precision pi.
            if (m_bFlipBasedOnYaw &&
                double(*parent->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_YAW, i)) >= 3.141592653589793)
            {
                v.center.x = MulSIMD(v.center.x, ReplicateX4(-1));
                v.center.y = MulSIMD(v.center.y, ReplicateX4(-1));
                v.center.z = MulSIMD(v.center.z, ReplicateX4(-1));
            }
        }
        size_t stride;
        const FourVectors *position = particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ, &stride);
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            FourVectors sum; sum.x = sum.y = sum.z = Four_Zeros;
            for (int i = 0; i < vortices.Count(); ++i)
            {
                const Vortex &v = vortices[i];
                fltx4 x = SubSIMD(position->x, v.center.x);
                fltx4 y = SubSIMD(position->y, v.center.y);
                fltx4 z = SubSIMD(position->z, v.center.z);
                const fltx4 lengthSquared = AddSIMD(AddSIMD(MulSIMD(x, x), MulSIMD(y, y)), MulSIMD(z, z));
                const fltx4 inverse = ReciprocalSqrtSIMD(lengthSquared);
                x = MulSIMD(inverse, x); y = MulSIMD(y, inverse); z = MulSIMD(z, inverse);
                const fltx4 dot = AddSIMD(AddSIMD(MulSIMD(y, axis.y), MulSIMD(x, axis.x)), MulSIMD(z, axis.z));
                x = SubSIMD(x, MulSIMD(x, dot)); y = SubSIMD(y, MulSIMD(y, dot)); z = SubSIMD(z, MulSIMD(z, dot));
                const fltx4 adjustedLength = AddSIMD(AddSIMD(MulSIMD(x, x), MulSIMD(y, y)), MulSIMD(z, z));
                const fltx4 valid = AndSIMD(CmpLtSIMD(Four_Epsilons, lengthSquared), CmpLtSIMD(Four_Epsilons, adjustedLength));
                const fltx4 adjustedInverse = ReciprocalSqrtSIMD(adjustedLength);
                x = MulSIMD(adjustedInverse, x); y = MulSIMD(y, adjustedInverse); z = MulSIMD(z, adjustedInverse);
                const fltx4 tx = SubSIMD(MulSIMD(y, axis.z), MulSIMD(z, axis.y));
                const fltx4 ty = SubSIMD(MulSIMD(z, axis.x), MulSIMD(x, axis.z));
                const fltx4 tz = SubSIMD(MulSIMD(x, axis.y), MulSIMD(y, axis.x));
                const fltx4 scale = MulSIMD(MaxSIMD(Four_Zeros,
                    SubSIMD(Four_Ones, MulSIMD(v.inverseRadiusSquared, lengthSquared))), v.amount);
                sum.x = AddSIMD(AndSIMD(MulSIMD(tx, scale), valid), sum.x);
                sum.y = AddSIMD(AndSIMD(MulSIMD(ty, scale), valid), sum.y);
                sum.z = AddSIMD(AndSIMD(MulSIMD(tz, scale), valid), sum.z);
            }
            forces[block].x = AddSIMD(forces[block].x, sum.x);
            forces[block].y = AddSIMD(forces[block].y, sum.y);
            forces[block].z = AddSIMD(forces[block].z, sum.z);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ParentVortices, "Create vortices from parent particles", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ParentVortices)
    DMXELEMENT_UNPACK_FIELD("amount of force", "0", float, m_flForceScale)
    DMXELEMENT_UNPACK_FIELD("twist axis", "0 0 1", Vector, m_vecTwistAxis)
    DMXELEMENT_UNPACK_FIELD("flip twist axis with yaw", "0", bool, m_bFlipBasedOnYaw)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ParentVortices)

void RegisterParticleForces(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_RandomForceFactory);
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_TwistAroundAxisFactory);
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_ParentVorticesFactory);
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_AttractToControlPointFactory);
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_TimeVaryingForceFactory);
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_TurbulenceForceFactory);
    manager.AddParticleOperator(FUNCTION_FORCEGENERATOR, &s_C_OP_ForceBasedOnDistanceToPlaneFactory);
}
