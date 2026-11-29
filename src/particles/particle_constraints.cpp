#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "particle_world_collision.h"
#include "tier0/memalloc.h"

void RegisterParticleConstraints(CParticleSystemMgr &manager)
{
    RegisterParticleDistanceConstraint(manager);
    RegisterParticlePlaneConstraint(manager);
    RegisterParticleWorldCollideConstraint(manager);
    RegisterParticleWorldTraceConstraint(manager);
    RegisterParticlePathConstraint(manager);
    RegisterParticleBoxConstraint(manager);
}

class C_OP_WorldTraceConstraint final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_WorldTraceConstraint);
    Vector m_vecCpOffset;
    int m_nCollisionMode;
    float m_flBounceAmount;
    float m_flSlideAmount;
    float m_flRadiusScale;
    float m_flCpMovementTolerance;
    float m_flTraceTolerance;
    float m_flMinSpeed;
    bool m_bKillonContact;
    bool m_bConfirmCollision;
    char m_CollisionGroupName[128];
    int m_nCollisionGroupNumber;
    bool m_bBrushOnly;
public:
    uint32 GetWrittenAttributes() const override { return 3; }
    uint32 GetReadAttributes() const override { return 9; }
    uint64 GetReadControlPointMask() const override { return 1; }
    bool IsFinalConstaint() const override { return m_flBounceAmount != 0 || m_flSlideAmount != 0; }
    void InitParams(CParticleSystemDefinition *) override
    { m_nCollisionGroupNumber = g_pParticleSystemMgr->Query()->GetCollisionGroupFromName(m_CollisionGroupName); }
    bool EnforceConstraint(int firstBlock, int blocks, CParticleCollection *particles,
        void *, int lastChunk) const override
    {
        if (blocks <= 0) return false;
        CWorldCollideContextData *cache = nullptr;
        if (m_nCollisionMode >= 1 && m_nCollisionMode <= 3)
        {
            auto *owner = particles->m_pParent ? particles->m_pParent : particles;
            auto *&slot = owner->m_pCollisionCacheData[m_nCollisionMode];
            if (!slot)
            {
                slot = static_cast<CWorldCollideContextData *>(MemAlloc_AllocAligned(sizeof(*slot),16));
                // Native initializes only count/time. Define preserved miss data.
                memset(slot,0,sizeof(*slot)); slot->m_flLastUpdateTime = -1;
            }
            cache = slot;
            if (cache->m_flLastUpdateTime != particles->m_flCurTime)
            {
                cache->CalculatePlanes(particles,m_nCollisionMode,m_nCollisionGroupNumber,
                    &m_vecCpOffset,m_flCpMovementTolerance);
                cache->m_flLastUpdateTime = particles->m_flCurTime;
            }
        }
        const unsigned int traceMask = m_bBrushOnly ? 0x400b : 0x0200400b;
        size_t stride, previousStride;
        FourVectors *position = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,&stride);
        FourVectors *previous = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,&previousStride);
        position += firstBlock*stride; previous += firstBlock*previousStride;
        bool changed = false;
        for (int block=0; block<blocks; ++block,position+=stride,previous+=previousStride)
        {
            FourVectors delta, direction, end;
            delta.x=SubSIMD(position->x,previous->x); delta.y=SubSIMD(position->y,previous->y); delta.z=SubSIMD(position->z,previous->z);
            const fltx4 lengthSquared=AddSIMD(AddSIMD(MulSIMD(delta.y,delta.y),MulSIMD(delta.x,delta.x)),MulSIMD(delta.z,delta.z));
            const fltx4 stationary=CmpLeSIMD(lengthSquared,Four_Zeros);
            const fltx4 inverse=AndNotSIMD(stationary,ReciprocalSqrtEstSIMD(lengthSquared));
            direction.x=MulSIMD(delta.x,inverse); direction.y=MulSIMD(delta.y,inverse); direction.z=MulSIMD(delta.z,inverse);
            const int particle=(firstBlock+block)*4;
            const fltx4 radius=MulSIMD(LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,particle)),ReplicateX4(m_flRadiusScale));
            end.x=AddSIMD(MulSIMD(direction.x,radius),position->x);
            end.y=AddSIMD(MulSIMD(direction.y,radius),position->y);
            end.z=AddSIMD(MulSIMD(direction.z,radius),position->z);
            const int lanes=(block==blocks-1 && (lastChunk&3)) ? (lastChunk&3) : 4;
            ParticleWorldIntersection hit;
            if (m_nCollisionMode==3)
            {
                fltx4 active=Four_Zeros;
                for(int lane=0;lane<lanes;++lane) SubInt(active,lane)=0xffffffff;
                ParticleWorldIntersectCached(hit,*previous,end,m_nCollisionGroupNumber,traceMask,
                    m_nCollisionMode,cache,active,m_flTraceTolerance*m_flTraceTolerance);
            }
            else ParticleWorldIntersect(hit,*previous,end,m_nCollisionGroupNumber,traceMask,cache,(1u<<lanes)-1);
            fltx4 collision=AndNotSIMD(stationary,CmpLtSIMD(hit.fraction,Four_Ones));
            const int hits=TestSignSIMD(collision);
            if (!hits) continue;
            changed=true;
            if(m_bConfirmCollision)
                for(int lane=0;lane<4;++lane)
                    if(hits&(1<<lane))
                    {
                        const Vector point(SubFloat(end.x,lane),SubFloat(end.y,lane),SubFloat(end.z,lane));
                        SubInt(collision,lane)=g_pParticleSystemMgr->Query()->IsPointInSolid(point,traceMask)?0xffffffff:0;
                    }
            if(m_bKillonContact || m_flMinSpeed>0)
            {
                fltx4 kill=collision;
                if(!m_bKillonContact)
                    kill=AndSIMD(collision,CmpLtSIMD(SqrtSIMD(lengthSquared),ReplicateX4(m_flMinSpeed*particles->m_flDt)));
                float *life=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION,particle);
                StoreAlignedSIMD(life,MaskedAssign(kill,Four_Zeros,LoadAlignedSIMD(life)));
            }
            if(!m_bKillonContact)
                ParticleWorldCollisionResponse(*position,*previous,direction,hit,collision,m_flBounceAmount,m_flSlideAmount);
        }
        return changed;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_WorldTraceConstraint, "Collision via traces", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_WorldTraceConstraint)
    DMXELEMENT_UNPACK_FIELD("collision mode","0",int,m_nCollisionMode)
    DMXELEMENT_UNPACK_FIELD("amount of bounce","0",float,m_flBounceAmount)
    DMXELEMENT_UNPACK_FIELD("amount of slide","0",float,m_flSlideAmount)
    DMXELEMENT_UNPACK_FIELD("radius scale","1",float,m_flRadiusScale)
    DMXELEMENT_UNPACK_FIELD("brush only","0",bool,m_bBrushOnly)
    DMXELEMENT_UNPACK_FIELD_STRING("collision group","NONE",m_CollisionGroupName)
    DMXELEMENT_UNPACK_FIELD("control point offset for fast collisions","0 0 0",Vector,m_vecCpOffset)
    DMXELEMENT_UNPACK_FIELD("control point movement distance tolerance","5",float,m_flCpMovementTolerance)
    DMXELEMENT_UNPACK_FIELD("kill particle on collision","0",bool,m_bKillonContact)
    DMXELEMENT_UNPACK_FIELD("minimum speed to kill on collision","-1",float,m_flMinSpeed)
    DMXELEMENT_UNPACK_FIELD("Confirm Collision","0",bool,m_bConfirmCollision)
    DMXELEMENT_UNPACK_FIELD("trace accuracy tolerance","24",float,m_flTraceTolerance)
END_PARTICLE_OPERATOR_UNPACK(C_OP_WorldTraceConstraint)

void RegisterParticleWorldTraceConstraint(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_CONSTRAINT,&s_C_OP_WorldTraceConstraintFactory); }

class C_OP_WorldCollideConstraint final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_WorldCollideConstraint);
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_RADIUS_MASK; }
    uint64 GetReadControlPointMask() const override { return 1; }
    size_t GetRequiredContextBytes() const override { return sizeof(CWorldCollideContextData); }
    void InitializeContextData(CParticleCollection *, void *context) const override
    {
        // Misses preserve plane points. Give those points a defined initial value
        // rather than depending on the allocator's previous contents.
        // FourVectors has a default constructor that leaves its lanes uninitialized.
        memset(context, 0, sizeof(CWorldCollideContextData));
    }
    void SetupConstraintPerFrameData(CParticleCollection *particles, void *context) const override
    { static_cast<CWorldCollideContextData *>(context)->CalculatePlanes(particles, 1, 0, nullptr, 0); }
    bool EnforceConstraint(int firstBlock, int blocks, CParticleCollection *particles,
        void *context, int) const override
    {
        if (blocks <= 0) return false;
        const auto &cache = *static_cast<const CWorldCollideContextData *>(context);
        size_t stride;
        FourVectors *position = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ, &stride);
        position += firstBlock * stride;
        bool changed = false;
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            const fltx4 radius = LoadAlignedSIMD(particles->GetFloatAttributePtr(
                PARTICLE_ATTRIBUTE_RADIUS, (firstBlock + block) * 4));
            for (int plane = 0; plane < cache.m_nActivePlanes; ++plane)
            {
                const FourVectors &point = cache.m_PointOnPlane[plane];
                const FourVectors &normal = cache.m_PlaneNormal[plane];
                const fltx4 distance = SubSIMD(AddSIMD(AddSIMD(
                    MulSIMD(normal.x, SubSIMD(position->x, point.x)),
                    MulSIMD(normal.y, SubSIMD(position->y, point.y))),
                    MulSIMD(normal.z, SubSIMD(position->z, point.z))), radius);
                if (TestSignSIMD(CmpLtSIMD(distance, Four_Zeros)))
                {
                    const fltx4 correction = MinSIMD(Four_Zeros, distance);
                    position->x = SubSIMD(position->x, MulSIMD(normal.x, correction));
                    position->y = SubSIMD(position->y, MulSIMD(normal.y, correction));
                    position->z = SubSIMD(position->z, MulSIMD(normal.z, correction));
                    changed = true;
                }
            }
        }
        return changed;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_WorldCollideConstraint, "Prevent passing through static part of world", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_WorldCollideConstraint)
END_PARTICLE_OPERATOR_UNPACK(C_OP_WorldCollideConstraint)

void RegisterParticleWorldCollideConstraint(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_CONSTRAINT, &s_C_OP_WorldCollideConstraintFactory); }

class C_OP_PlanarConstraint final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_PlanarConstraint);
    Vector m_PointOnPlane;
    Vector m_PlaneNormal;
    int m_nControlPointNumber;
    bool m_bGlobalOrigin;
    bool m_bGlobalNormal;
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_RADIUS_MASK; }
    uint64 GetReadControlPointMask() const override
    {
        return (m_nControlPointNumber >= 0 && m_nControlPointNumber < 64)
            ? uint64(1) << m_nControlPointNumber : 0;
    }
    bool EnforceConstraint(int firstBlock, int blocks, CParticleCollection *particles,
        void *, int) const override
    {
        // Native requires a nonempty range for its do/while loop.
        if (blocks <= 0) return false;
        FourVectors normal;
        normal.DuplicateVector(particles->TransformAxis(m_PlaneNormal, !m_bGlobalNormal, m_nControlPointNumber));
        const fltx4 inverse = ReciprocalSqrtSIMD(AddSIMD(AddSIMD(
            MulSIMD(normal.y, normal.y), MulSIMD(normal.x, normal.x)), MulSIMD(normal.z, normal.z)));
        normal.x = MulSIMD(inverse, normal.x);
        normal.y = MulSIMD(normal.y, inverse);
        normal.z = MulSIMD(normal.z, inverse);
        Vector point = m_PointOnPlane;
        if (!m_bGlobalOrigin)
        {
            const Vector offset = particles->TransformAxis(m_PointOnPlane, true, m_nControlPointNumber);
            particles->GetControlPointAtTime(m_nControlPointNumber, particles->m_flCurTime, &point);
            point += offset;
        }
        FourVectors plane; plane.DuplicateVector(point);
        size_t stride;
        FourVectors *position = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ, &stride);
        position += firstBlock * stride;
        bool changed = false;
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            const fltx4 x = MulSIMD(SubSIMD(position->x, plane.x), normal.x);
            const fltx4 y = MulSIMD(SubSIMD(position->y, plane.y), normal.y);
            const fltx4 z = MulSIMD(SubSIMD(position->z, plane.z), normal.z);
            const fltx4 distance = SubSIMD(AddSIMD(AddSIMD(y, x), z),
                LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS, (firstBlock + block) * 4)));
            if (TestSignSIMD(CmpLtSIMD(distance, Four_Zeros)))
            {
                const fltx4 correction = MinSIMD(Four_Zeros, distance);
                position->x = SubSIMD(position->x, MulSIMD(normal.x, correction));
                position->y = SubSIMD(position->y, MulSIMD(normal.y, correction));
                position->z = SubSIMD(position->z, MulSIMD(normal.z, correction));
                changed = true;
            }
        }
        return changed;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_PlanarConstraint, "Prevent passing through a plane", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_PlanarConstraint)
    DMXELEMENT_UNPACK_FIELD("control point number", "0", int, m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("plane point", "0 0 0", Vector, m_PointOnPlane)
    DMXELEMENT_UNPACK_FIELD("plane normal", "0 0 1", Vector, m_PlaneNormal)
    DMXELEMENT_UNPACK_FIELD("global origin", "0", bool, m_bGlobalOrigin)
    DMXELEMENT_UNPACK_FIELD("global normal", "0", bool, m_bGlobalNormal)
END_PARTICLE_OPERATOR_UNPACK(C_OP_PlanarConstraint)

void RegisterParticlePlaneConstraint(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_CONSTRAINT, &s_C_OP_PlanarConstraintFactory); }


class C_OP_BoxConstraint final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_BoxConstraint);
    Vector m_vecMin;
    Vector m_vecMax;
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    bool EnforceConstraint(int firstBlock, int blocks, CParticleCollection *particles,
        void *, int) const override
    {
        if (blocks <= 0) return false;
        FourVectors minimum, maximum;
        minimum.DuplicateVector(m_vecMin); maximum.DuplicateVector(m_vecMax);
        size_t stride;
        FourVectors *position = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ, &stride);
        position += firstBlock * stride;
        bool changed = false;
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            const fltx4 x = MinSIMD(MaxSIMD(position->x, minimum.x), maximum.x);
            const fltx4 y = MinSIMD(MaxSIMD(position->y, minimum.y), maximum.y);
            const fltx4 z = MinSIMD(MaxSIMD(position->z, minimum.z), maximum.z);
            const fltx4 same = AndSIMD(AndSIMD(CmpEqSIMD(position->x, x), CmpEqSIMD(position->y, y)),
                CmpEqSIMD(position->z, z));
            changed |= TestSignSIMD(same) != 15;
            position->x = x; position->y = y; position->z = z;
        }
        return changed;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_BoxConstraint, "Constrain particles to a box", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_BoxConstraint)
    DMXELEMENT_UNPACK_FIELD("min coords", "0 0 0", Vector, m_vecMin)
    DMXELEMENT_UNPACK_FIELD("max coords", "0 0 0", Vector, m_vecMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_BoxConstraint)

void RegisterParticleBoxConstraint(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_CONSTRAINT, &s_C_OP_BoxConstraintFactory); }


class C_OP_ConstrainDistance final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ConstrainDistance);
    float m_fMinDistance;
    float m_fMaxDistance;
    int m_nControlPointNumber;
    Vector m_CenterOffset;
    bool m_bGlobalCenter;
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    uint64 GetReadControlPointMask() const override
    {
        return (m_nControlPointNumber >= 0 && m_nControlPointNumber < 64)
            ? uint64(1) << m_nControlPointNumber : 0;
    }
    bool EnforceConstraint(int firstBlock, int blocks, CParticleCollection *particles,
        void *, int) const override
    {
        if (blocks <= 0) return false;
        const fltx4 minimum = ReplicateX4(m_fMinDistance);
        const fltx4 maximum = ReplicateX4(m_fMaxDistance);
        const fltx4 minimumSquared = ReplicateX4(m_fMinDistance * m_fMinDistance);
        const fltx4 maximumSquared = ReplicateX4(m_fMaxDistance * m_fMaxDistance);
        Vector point = m_CenterOffset;
        if (!m_bGlobalCenter)
        {
            particles->GetControlPointAtTime(m_nControlPointNumber, particles->m_flCurTime, &point);
            point = particles->TransformAxis(m_CenterOffset, true, m_nControlPointNumber) + point;
        }
        FourVectors center; center.DuplicateVector(point);
        size_t stride;
        FourVectors *position = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ, &stride);
        position += firstBlock * stride;
        bool changed = false;
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            fltx4 x = SubSIMD(position->x, center.x);
            fltx4 y = SubSIMD(position->y, center.y);
            fltx4 z = SubSIMD(position->z, center.z);
            const fltx4 squared = AddSIMD(AddSIMD(MulSIMD(y, y), MulSIMD(x, x)), MulSIMD(z, z));
            const fltx4 tooNear = CmpLtSIMD(squared, minimumSquared);
            const fltx4 tooFar = CmpLtSIMD(maximumSquared, squared);
            if (!TestSignSIMD(OrSIMD(tooNear, tooFar))) continue;
            // Only the reciprocal-square-root estimate substitutes epsilon at
            // zero; native refinement still uses the original squared distance.
            const fltx4 estimate = ReciprocalSqrtEstSaturateSIMD(squared);
            const fltx4 inverse = MulSIMD(MulSIMD(SubSIMD(Four_Threes,
                MulSIMD(MulSIMD(estimate, estimate), squared)), estimate), Four_PointFives);
            x = MulSIMD(x, inverse); y = MulSIMD(y, inverse); z = MulSIMD(z, inverse);
            const fltx4 farX = AddSIMD(MulSIMD(x, maximum), center.x);
            const fltx4 farY = AddSIMD(MulSIMD(y, maximum), center.y);
            const fltx4 farZ = AddSIMD(center.z, MulSIMD(z, maximum));
            const fltx4 nearX = AddSIMD(MulSIMD(x, minimum), center.x);
            const fltx4 nearY = AddSIMD(MulSIMD(y, minimum), center.y);
            const fltx4 nearZ = AddSIMD(MulSIMD(minimum, z), center.z);
            // Both masks can be true for reversed bounds; the minimum wins.
            position->x = MaskedAssign(tooNear, nearX, MaskedAssign(tooFar, farX, position->x));
            position->y = MaskedAssign(tooNear, nearY, MaskedAssign(tooFar, farY, position->y));
            position->z = MaskedAssign(tooNear, nearZ, MaskedAssign(tooFar, farZ, position->z));
            changed = true;
        }
        return changed;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ConstrainDistance, "Constrain distance to control point", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ConstrainDistance)
    DMXELEMENT_UNPACK_FIELD("minimum distance", "0", float, m_fMinDistance)
    DMXELEMENT_UNPACK_FIELD("maximum distance", "100", float, m_fMaxDistance)
    DMXELEMENT_UNPACK_FIELD("control point number", "0", int, m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("offset of center", "0 0 0", Vector, m_CenterOffset)
    DMXELEMENT_UNPACK_FIELD("global center point", "0", bool, m_bGlobalCenter)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ConstrainDistance)

void RegisterParticleDistanceConstraint(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_CONSTRAINT, &s_C_OP_ConstrainDistanceFactory); }


class C_OP_ConstrainDistanceToPath final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ConstrainDistanceToPath);
    float m_fMinDistance;
    float m_flMaxDistance0;
    float m_flMaxDistanceMid;
    float m_flMaxDistance1;
    CPathParameters m_PathParameters;
    float m_flTravelTime;
public:
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
    uint32 GetReadAttributes() const override
    { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
    uint64 GetReadControlPointMask() const override
    {
        const int start = m_PathParameters.m_nStartControlPointNumber;
        const int end = m_PathParameters.m_nEndControlPointNumber;
        return ((start >= 0 && start < 64) ? uint64(1) << start : 0)
            | ((end >= 0 && end < 64) ? uint64(1) << end : 0);
    }
    bool EnforceConstraint(int firstBlock, int blocks, CParticleCollection *particles,
        void *, int) const override
    {
        if (blocks <= 0) return false;
        Vector start, middle, end;
        particles->CalculatePathValues(m_PathParameters, particles->m_flCurTime, &start, &middle, &end);
        double travelTime = double(m_flTravelTime);
        if (travelTime <= 0.001) travelTime = 0.001;
        const fltx4 inverseTime = ReplicateX4(float(1.0 / travelTime));
        const fltx4 currentTime = ReplicateX4(particles->m_flCurTime);
        float middleRadius = m_flMaxDistance0;
        bool constantRadius = true;
        if (m_flMaxDistanceMid >= 0)
        {
            middleRadius = m_flMaxDistanceMid;
            constantRadius = middleRadius == m_flMaxDistance0;
        }
        float endRadius = middleRadius;
        if (m_flMaxDistance1 >= 0)
        {
            endRadius = m_flMaxDistance1;
            constantRadius = constantRadius && endRadius == m_flMaxDistance0;
        }
        const fltx4 radius0 = ReplicateX4(m_flMaxDistance0);
        const fltx4 radiusMid = ReplicateX4(middleRadius);
        const fltx4 deltaRadius0 = SubSIMD(radiusMid, radius0);
        const fltx4 deltaRadius1 = SubSIMD(ReplicateX4(endRadius), radiusMid);
        fltx4 maximum = MaxSIMD(radius0, MaxSIMD(radiusMid, ReplicateX4(endRadius)));
        const fltx4 largestSquared = MulSIMD(maximum, maximum);
        const fltx4 minimum = ReplicateX4(m_fMinDistance);
        const fltx4 minimumSquared = ReplicateX4(m_fMinDistance * m_fMinDistance);
        FourVectors first, mid, delta0, delta1;
        first.DuplicateVector(start); mid.DuplicateVector(middle);
        delta0.DuplicateVector(middle - start); delta1.DuplicateVector(end - middle);
        size_t stride;
        FourVectors *position = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ, &stride);
        position += firstBlock * stride;
        bool changed = false;
        for (int block = 0; block < blocks; ++block, position += stride)
        {
            // Native caps age at the end but allows negative ages to extrapolate.
            const fltx4 t = MinSIMD(Four_Ones, MulSIMD(SubSIMD(currentTime,
                LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,
                    (firstBlock + block) * 4))), inverseTime));
            FourVectors a, b, center;
            a.x = AddSIMD(MulSIMD(delta0.x, t), first.x);
            a.y = AddSIMD(MulSIMD(delta0.y, t), first.y);
            a.z = AddSIMD(MulSIMD(delta0.z, t), first.z);
            b.x = AddSIMD(MulSIMD(delta1.x, t), mid.x);
            b.y = AddSIMD(MulSIMD(delta1.y, t), mid.y);
            b.z = AddSIMD(MulSIMD(delta1.z, t), mid.z);
            center.x = AddSIMD(MulSIMD(SubSIMD(b.x, a.x), t), a.x);
            center.y = AddSIMD(MulSIMD(SubSIMD(b.y, a.y), t), a.y);
            center.z = AddSIMD(MulSIMD(SubSIMD(b.z, a.z), t), a.z);
            fltx4 x = SubSIMD(position->x, center.x);
            fltx4 y = SubSIMD(position->y, center.y);
            fltx4 z = SubSIMD(position->z, center.z);
            const fltx4 squared = AddSIMD(AddSIMD(MulSIMD(y, y), MulSIMD(x, x)), MulSIMD(z, z));
            fltx4 tooFar = CmpLtSIMD(largestSquared, squared);
            if (!constantRadius && !TestSignSIMD(tooFar))
            {
                const fltx4 r0 = AddSIMD(MulSIMD(t, deltaRadius0), radius0);
                const fltx4 r1 = AddSIMD(MulSIMD(t, deltaRadius1), radiusMid);
                maximum = AddSIMD(MulSIMD(SubSIMD(r1, r0), t), r0);
                tooFar = CmpLtSIMD(MulSIMD(maximum, maximum), squared);
            }
            // Native retains the last interpolated per-lane radius when a later
            // block bypasses interpolation because any lane exceeds the largest radius.
            const fltx4 tooNear = CmpLtSIMD(squared, minimumSquared);
            if (!TestSignSIMD(OrSIMD(tooNear, tooFar))) continue;
            const fltx4 inverse = ReciprocalSqrtSIMD(squared);
            x = MulSIMD(x, inverse); y = MulSIMD(y, inverse); z = MulSIMD(z, inverse);
            const fltx4 farX = AddSIMD(MulSIMD(x, maximum), center.x);
            const fltx4 farY = AddSIMD(center.y, MulSIMD(y, maximum));
            const fltx4 farZ = AddSIMD(center.z, MulSIMD(z, maximum));
            const fltx4 nearX = AddSIMD(MulSIMD(x, minimum), center.x);
            const fltx4 nearY = AddSIMD(center.y, MulSIMD(y, minimum));
            const fltx4 nearZ = AddSIMD(center.z, MulSIMD(z, minimum));
            position->x = MaskedAssign(tooNear, nearX, MaskedAssign(tooFar, farX, position->x));
            position->y = MaskedAssign(tooNear, nearY, MaskedAssign(tooFar, farY, position->y));
            position->z = MaskedAssign(tooNear, nearZ, MaskedAssign(tooFar, farZ, position->z));
            changed = true;
        }
        return changed;
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ConstrainDistanceToPath, "Constrain distance to path between two control points", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ConstrainDistanceToPath)
    DMXELEMENT_UNPACK_FIELD("minimum distance", "0", float, m_fMinDistance)
    DMXELEMENT_UNPACK_FIELD("maximum distance", "100", float, m_flMaxDistance0)
    DMXELEMENT_UNPACK_FIELD("maximum distance middle", "-1", float, m_flMaxDistanceMid)
    DMXELEMENT_UNPACK_FIELD("maximum distance end", "-1", float, m_flMaxDistance1)
    DMXELEMENT_UNPACK_FIELD("travel time", "10", float, m_flTravelTime)
    DMXELEMENT_UNPACK_FIELD("random bulge", "0", float, m_PathParameters.m_flBulge)
    DMXELEMENT_UNPACK_FIELD("start control point number", "0", int, m_PathParameters.m_nStartControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("end control point number", "0", int, m_PathParameters.m_nEndControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("bulge control 0=random 1=orientation of start pnt 2=orientation of end point", "0", int, m_PathParameters.m_nBulgeControl)
    DMXELEMENT_UNPACK_FIELD("mid point position", "0.5", float, m_PathParameters.m_flMidPoint)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ConstrainDistanceToPath)

void RegisterParticlePathConstraint(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_CONSTRAINT, &s_C_OP_ConstrainDistanceToPathFactory); }
