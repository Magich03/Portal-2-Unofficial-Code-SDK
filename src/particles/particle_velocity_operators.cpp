#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>
#include <cfloat>

class C_OP_MaxVelocity final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_MaxVelocity);
    float m_flMaxVelocity;
    int m_nOverrideCP;
    int m_nOverrideCPField;
public:
    uint32 GetReadAttributes() const override { return 5; }
    uint32 GetWrittenAttributes() const override { return 5; }
    uint64 GetReadControlPointMask() const override
    { const unsigned shift=static_cast<unsigned>(m_nOverrideCP)&255; return shift<64?uint64(1)<<shift:0; }
    void InitParams(CParticleSystemDefinition *) override
    { m_nOverrideCPField=clamp(m_nOverrideCPField,0,2); }
    void Operate(CParticleCollection *particles,float,void *) const override
    {
        float limit=m_flMaxVelocity;
        if(m_nOverrideCP>=0)
            limit=particles->GetControlPointAtCurrentTime(m_nOverrideCP)[m_nOverrideCPField];
        for(int i=0;i<particles->m_nActiveParticles;++i)
        {
            float *current=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,i);
            const float *previous=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            const Vector delta(current[0]-previous[0],current[4]-previous[4],current[8]-previous[8]);
            const float length=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
            const float squared=((delta.x*delta.x+FLT_EPSILON)+delta.y*delta.y)+delta.z*delta.z;
            const float estimate=SubFloat(ReciprocalSqrtEstSIMD(ReplicateX4(squared)),0);
            const float inverse=(3.0f-(estimate*squared)*estimate)*(estimate*0.5f);
            const Vector direction(delta.x*inverse,delta.y*inverse,delta.z*inverse);
            const float maximum=limit*particles->m_flDt;
            const float distance=maximum>length?length:maximum;
            for(int axis=0;axis<3;++axis)current[axis*4]=previous[axis*4]+direction[axis]*distance;
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_MaxVelocity,"Movement Max Velocity",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_MaxVelocity)
    DMXELEMENT_UNPACK_FIELD("Maximum Velocity","0",float,m_flMaxVelocity)
    DMXELEMENT_UNPACK_FIELD("Override Max Velocity from this CP","-1",int,m_nOverrideCP)
    DMXELEMENT_UNPACK_FIELD("Override CP field","0",int,m_nOverrideCPField)
END_PARTICLE_OPERATOR_UNPACK(C_OP_MaxVelocity)

void RegisterParticleMaxVelocityOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_MaxVelocityFactory); }
