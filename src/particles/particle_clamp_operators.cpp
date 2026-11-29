#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"

// Keep ordered comparisons: reversed bounds and NaNs do not have the same
// behavior as a vector min/max clamp. Strength blends, without saturation.
static float ClampParticleValue(float value,float low,float high,float strength)
{
    const float bounded=low>value?low:(value>high?high:value);
    return value+(bounded-value)*strength;
}

class C_OP_ClampScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ClampScalar);
    int m_nFieldOutput;
    float m_flOutputMin;
    float m_flOutputMax;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return 1u<<(m_nFieldOutput&31); }
    void Operate(CParticleCollection *particles,float strength,void *) const override
    {
        for(int i=0;i<particles->m_nActiveParticles;++i)
        {
            float *value=particles->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            *value=ClampParticleValue(*value,m_flOutputMin,m_flOutputMax,strength);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ClampScalar,"Clamp Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ClampScalar)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ClampScalar)

class C_OP_ClampVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ClampVector);
    int m_nFieldOutput;
    Vector m_vecOutputMin;
    Vector m_vecOutputMax;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return 1u<<(m_nFieldOutput&31); }
    void Operate(CParticleCollection *particles,float strength,void *) const override
    {
        for(int i=0;i<particles->m_nActiveParticles;++i)
        {
            float *value=particles->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            for(int axis=0;axis<3;++axis)
                value[axis*4]=ClampParticleValue(value[axis*4],m_vecOutputMin[axis],m_vecOutputMax[axis],strength);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ClampVector,"Clamp Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ClampVector)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0 0 0",Vector,m_vecOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1 1 1",Vector,m_vecOutputMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ClampVector)

void RegisterParticleClampOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_ClampScalarFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_ClampVectorFactory);
}
