#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>

class C_OP_BasicMovement final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_BasicMovement);
    Vector m_Gravity;
    float m_fDrag;
    int m_nMaxConstraintPasses;
public:
    uint32 GetWrittenAttributes() const override
    { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_PREV_XYZ_MASK; }
    uint32 GetReadAttributes() const override { return 0; }
    void Operate(CParticleCollection *particles, float, void *) const override
    {
        const int blocks = particles->m_nPaddedActiveParticles;
        // Native dispatch assumes an active block. Avoid its do/while underflow
        // when a caller explicitly invokes movement on an empty collection.
        if (blocks <= 0) return;
        double drag = double(m_fDrag);
        if (drag <= 0) drag = 0;
        float exponent = std::log(float(1.0 - drag));
        exponent *= 29.999998092651367f;
        exponent *= particles->m_flDt;
        const fltx4 velocityScale = ReplicateX4(std::exp(exponent) * (particles->m_flDt / particles->m_flPreviousDt));
        const fltx4 dtSquared = ReplicateX4(particles->m_flDt * particles->m_flDt);
        FourVectors forces[(MAX_PARTICLES_IN_A_SYSTEM + 3) / 4];
        const bool hasForces = particles->m_pDef->m_ForceGenerators.Count() != 0;
        const int forceBlocks = hasForces ? blocks : 1;
        for (int i = 0; i < forceBlocks; ++i)
        {
            forces[i].x = ReplicateX4(m_Gravity.x);
            forces[i].y = ReplicateX4(m_Gravity.y);
            forces[i].z = ReplicateX4(m_Gravity.z);
        }
        for (int i = 0; i < particles->m_pDef->m_ForceGenerators.Count(); ++i)
        {
            auto *generator = particles->m_pDef->m_ForceGenerators[i];
            float strength;
            if (particles->CheckIfOperatorShouldRun(generator, &strength, false))
                generator->AddForces(forces, particles, blocks, strength,
                    particles->m_pOperatorContextData + particles->m_pDef->m_nForceGeneratorsCtxOffsets[i]);
        }
        size_t positionStride, previousStride;
        FourVectors *positions = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ, &positionStride);
        FourVectors *previous = particles->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ, &previousStride);
        for (int block = 0; block < blocks; ++block)
        {
            const FourVectors &force = forces[hasForces ? block : 0];
            previous->x = AddSIMD(AddSIMD(MulSIMD(SubSIMD(positions->x, previous->x), velocityScale), MulSIMD(force.x, dtSquared)), positions->x);
            previous->y = AddSIMD(AddSIMD(MulSIMD(SubSIMD(positions->y, previous->y), velocityScale), MulSIMD(force.y, dtSquared)), positions->y);
            previous->z = AddSIMD(AddSIMD(MulSIMD(SubSIMD(positions->z, previous->z), velocityScale), MulSIMD(force.z, dtSquared)), positions->z);
            positions += positionStride; previous += previousStride;
        }
        particles->SwapPosAndPrevPos();
        const int count = particles->m_pDef->m_Constraints.Count();
        CUtlVectorFixedGrowable<unsigned char, 100> done, finalConstraint;
        done.SetCount(count); finalConstraint.SetCount(count);
        for (int i = 0; i < count; ++i)
        {
            auto *constraint = particles->m_pDef->m_Constraints[i];
            done[i] = 0; finalConstraint[i] = constraint->IsFinalConstaint();
            constraint->SetupConstraintPerFrameData(particles,
                particles->m_pOperatorContextData + particles->m_pDef->m_nConstraintsCtxOffsets[i]);
        }
        for (int pass = 0; pass < m_nMaxConstraintPasses; ++pass)
        {
            for (int i = 0; i < count; ++i)
            {
                if (done[i]) continue;
                done[i] = 1;
                if (finalConstraint[i]) continue;
                auto *constraint = particles->m_pDef->m_Constraints[i];
                float strength;
                if (particles->CheckIfOperatorShouldRun(constraint, &strength, false) &&
                    constraint->EnforceConstraint(0, blocks, particles,
                        particles->m_pOperatorContextData + particles->m_pDef->m_nConstraintsCtxOffsets[i],
                        particles->m_nActiveParticles))
                {
                    for (int other = 0; other < count; ++other) if (other != i) done[other] = 0;
                }
            }
        }
        for (int i = 0; i < count; ++i)
        {
            if (!finalConstraint[i]) continue;
            auto *constraint = particles->m_pDef->m_Constraints[i];
            float strength;
            if (particles->CheckIfOperatorShouldRun(constraint, &strength, false))
                constraint->EnforceConstraint(0, blocks, particles,
                    particles->m_pOperatorContextData + particles->m_pDef->m_nConstraintsCtxOffsets[i],
                    particles->m_nActiveParticles);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_BasicMovement, "Movement Basic", OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_BasicMovement)
    DMXELEMENT_UNPACK_FIELD("gravity", "0 0 0", Vector, m_Gravity)
    DMXELEMENT_UNPACK_FIELD("drag", "0", float, m_fDrag)
    DMXELEMENT_UNPACK_FIELD("max constraint passes", "3", int, m_nMaxConstraintPasses)
END_PARTICLE_OPERATOR_UNPACK(C_OP_BasicMovement)
void RegisterParticleMovementOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR, &s_C_OP_BasicMovementFactory); }
