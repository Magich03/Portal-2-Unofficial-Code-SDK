#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>
#include <cfloat>
#include "trace.h"
#include <cstring>
#include <cstdint>

static float ClampRemapUnit(float value)
{ return value<0?0:(value>1?1:value); }

class C_OP_RemapScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapScalar);
    int m_nFieldInput;
    int m_nFieldOutput;
    float m_flInputMin;
    float m_flInputMax;
    float m_flOutputMin;
    float m_flOutputMax;
public:
    uint32 GetWrittenAttributes() const override { return 1u<<(m_nFieldOutput&31); }
    uint32 GetReadAttributes() const override { return 1u<<(m_nFieldInput&31); }
    uint32 GetFilter() const override { return FILTER_PARAMETER_REMAPPING_MASK; }
    void Operate(CParticleCollection *particles,float strength,void *) const override
    {
        float low=m_flOutputMin,high=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080)
        { low=ClampRemapUnit(low);high=ClampRemapUnit(high); }
        for(int i=0;i<particles->m_nActiveParticles;++i)
        {
            float *output=particles->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            const float input=*particles->GetFloatAttributePtr(m_nFieldInput,i);
            float mapped;
            if(m_flInputMin==m_flInputMax)
                mapped=(input-m_flInputMax)>=0?high:low;
            else
            {
                const float fraction=ClampRemapUnit((input-m_flInputMin)/(m_flInputMax-m_flInputMin));
                mapped=low+(high-low)*fraction;
            }
            *output=*output+(mapped-*output)*strength;
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_RemapScalar,"Remap Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapScalar)
    DMXELEMENT_UNPACK_FIELD("input field","7",int,m_nFieldInput)
    DMXELEMENT_UNPACK_FIELD("input minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapScalar)

void RegisterParticleRemapScalarOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapScalarFactory); }

class C_INIT_RemapScalar final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RemapScalar);
    int m_nFieldInput;
    int m_nFieldOutput;
    float m_flInputMin;
    float m_flInputMax;
    float m_flOutputMin;
    float m_flOutputMax;
    float m_flStartTime;
    float m_flEndTime;
    bool m_bScaleInitialRange;
    bool m_bActiveRange;
public:
    uint32 GetWrittenAttributes() const override { return 1u<<(m_nFieldOutput&31); }
    uint32 GetReadAttributes() const override { return 1u<<(m_nFieldInput&31); }
    uint32 GetFilter() const override { return FILTER_PARAMETER_REMAPPING_MASK; }
    bool InitMultipleOverride() override { return true; }
    void InitParams(CParticleSystemDefinition *) override
    {
        if(GetWrittenAttributes()&0x10080)
        { m_flOutputMin=ClampRemapUnit(m_flOutputMin);m_flOutputMax=ClampRemapUnit(m_flOutputMax); }
    }
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
        {
            const float created=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            const float *source=particles->GetFloatAttributePtr(m_nFieldInput,i);
            float input;
            if(GetReadAttributes()&0x4800)
            { int32_t integer;std::memcpy(&integer,source,sizeof(integer));input=float(integer); }
            else input=*source;
            // Preserve the native unordered comparisons and -1 sentinel behavior.
            if((m_flStartTime>created || created>=m_flEndTime) && m_flStartTime!=-1 && m_flEndTime!=-1)continue;
            if(m_bActiveRange && (m_flInputMin>input || input>m_flInputMax))continue;
            float mapped;
            if(m_flInputMin==m_flInputMax)
                mapped=(input-m_flInputMax)>=0?m_flOutputMax:m_flOutputMin;
            else
                mapped=m_flOutputMin+(m_flOutputMax-m_flOutputMin)*
                    ClampRemapUnit((input-m_flInputMin)/(m_flInputMax-m_flInputMin));
            float *output=particles->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            if(m_bScaleInitialRange)mapped=*output*mapped;
            if(GetWrittenAttributes()&0x4800)
            {
                // CVTTSS2SI returns the integer-indefinite value on invalid conversion;
                // native then converts that integer back to float before storing it.
                mapped=(!std::isfinite(mapped)||mapped>=2147483648.0f||mapped< -2147483648.0f)
                    ?-2147483648.0f:float(static_cast<int32_t>(mapped));
            }
            *output=mapped;
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RemapScalar,"Remap Initial Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RemapScalar)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime start time (seconds)","-1",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime end time (seconds)","-1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("input field","8",int,m_nFieldInput)
    DMXELEMENT_UNPACK_FIELD("input minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("only active within specified input range","0",bool,m_bActiveRange)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RemapScalar)

void RegisterParticleRemapScalarInitializer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_RemapScalarFactory); }

class C_INIT_RemapScalarToVector final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RemapScalarToVector);
    int m_nFieldInput;
    int m_nFieldOutput;
    float m_flInputMin;
    float m_flInputMax;
    Vector m_vecOutputMin;
    Vector m_vecOutputMax;
    float m_flStartTime;
    float m_flEndTime;
    bool m_bScaleInitialRange;
    int m_nControlPointNumber;
    bool m_bLocalCoords;
public:
    uint32 GetWrittenAttributes() const override { return (1u<<(m_nFieldOutput&31))|4; }
    uint32 GetReadAttributes() const override { return 1u<<(m_nFieldInput&31); }
    uint64 GetReadControlPointMask() const override
    { const unsigned shift=static_cast<unsigned>(m_nControlPointNumber)&255;return shift<64?uint64(1)<<shift:0; }
    uint32 GetFilter() const override { return FILTER_PARAMETER_REMAPPING_MASK; }
    bool InitMultipleOverride() override { return true; }
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
        {
            const float created=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            if((m_flStartTime>created || created>=m_flEndTime) && m_flStartTime!=-1 && m_flEndTime!=-1)continue;
            const float input=*particles->GetFloatAttributePtr(m_nFieldInput,i);
            Vector mapped;
            for(int axis=0;axis<3;++axis)
            {
                if(m_flInputMin==m_flInputMax)
                    mapped[axis]=(input-m_flInputMax)>=0?m_vecOutputMax[axis]:m_vecOutputMin[axis];
                else mapped[axis]=m_vecOutputMin[axis]+(m_vecOutputMax[axis]-m_vecOutputMin[axis])*
                    ClampRemapUnit((input-m_flInputMin)/(m_flInputMax-m_flInputMin));
            }
            float *output=particles->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            if(m_nFieldOutput==PARTICLE_ATTRIBUTE_XYZ)
            {
                float *previous=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
                if(m_bLocalCoords)
                {
                    matrix3x4_t transform;Vector transformed;
                    particles->GetControlPointTransformAtTime(m_nControlPointNumber,created,&transform);
                    VectorTransform(mapped,transform,transformed);
                    for(int axis=0;axis<3;++axis)
                    {
                        const float value=m_bScaleInitialRange?output[axis*4]*transformed[axis]:transformed[axis];
                        output[axis*4]=previous[axis*4]=value;
                    }
                }
                else
                {
                    Vector point;particles->GetControlPointAtTime(m_nControlPointNumber,created,&point);
                    for(int axis=0;axis<3;++axis)
                    {
                        const float value=point[axis]+mapped[axis];
                        output[axis*4]=m_bScaleInitialRange?output[axis*4]*value:value;
                        previous[axis*4]=m_bScaleInitialRange?previous[axis*4]*value:value;
                    }
                }
            }
            else for(int axis=0;axis<3;++axis)
                output[axis*4]=m_bScaleInitialRange?output[axis*4]*mapped[axis]:mapped[axis];
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RemapScalarToVector,"Remap Scalar to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RemapScalarToVector)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime start time (seconds)","-1",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime end time (seconds)","-1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("input field","8",int,m_nFieldInput)
    DMXELEMENT_UNPACK_FIELD("input minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0 0 0",Vector,m_vecOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1 1 1",Vector,m_vecOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("use local system","1",bool,m_bLocalCoords)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RemapScalarToVector)

void RegisterParticleRemapScalarToVectorInitializer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_RemapScalarToVectorFactory); }


static uint64 DistanceControlPointMask(int point)
{const unsigned shift=unsigned(point)&255u;return shift<64?uint64(1)<<shift:0;}

static float DistanceControlPoints(CParticleCollection *p,int startCP,int endCP,
    bool lineOfSight,float maximum,float failureScale,int collisionGroup)
{
    const Vector start=p->GetControlPointAtCurrentTime(startCP);
    Vector end=p->GetControlPointAtCurrentTime(endCP);
    const Vector delta=start-end;
    float distance=sqrtf((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
    if(lineOfSight)
    {
        const float fullDistance=distance;
        if(maximum!=-1.f&&maximum<distance)
        {
            // Native short traces normalize the absolute destination, not end-start.
            VectorNormalize(end);end=end*maximum+start;
        }
        CBaseTrace trace;
        g_pParticleSystemMgr->Query()->TraceLine(start,end,0x02004081,nullptr,collisionGroup,&trace);
        if(trace.fraction!=1.f)distance=(failureScale*trace.fraction)*fullDistance;
    }
    return distance;
}

class C_OP_DistanceBetweenCPs final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DistanceBetweenCPs);
    int m_nFieldOutput,m_nStartCP,m_nEndCP,m_nCollisionGroupNumber;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax,m_flMaxTraceLength,m_flLOSScale;
    char m_CollisionGroupName[128];
    bool m_bLOS,m_bScaleInitialRange,m_bScaleCurrent;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override {return DistanceControlPointMask(m_nStartCP)|DistanceControlPointMask(m_nEndCP);}
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nCollisionGroupNumber=g_pParticleSystemMgr->Query()->GetCollisionGroupFromName(m_CollisionGroupName);
        m_nStartCP=clamp(m_nStartCP,0,63);m_nEndCP=clamp(m_nEndCP,0,63);
    }
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        float low=m_flOutputMin,high=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080u){low=clamp(low,0.f,1.f);high=clamp(high,0.f,1.f);}
        const float distance=DistanceControlPoints(p,m_nStartCP,m_nEndCP,m_bLOS,m_flMaxTraceLength,m_flLOSScale,m_nCollisionGroupNumber);
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            float value=RemapValClamped(distance,m_flInputMin,m_flInputMax,low,high);
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            if(m_bScaleInitialRange)value=*p->GetInitialFloatAttributePtr(m_nFieldOutput,i)*value;
            if(m_bScaleCurrent)value=*output*value;
            *output=(value-*output)*strength+*output;
        }
    }
};
static_assert(sizeof(C_OP_DistanceBetweenCPs)==260,"Native Windows x86 CP distance scalar layout");
DEFINE_PARTICLE_OPERATOR(C_OP_DistanceBetweenCPs,"Remap Distance Between Two Control Points to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceBetweenCPs)
    DMXELEMENT_UNPACK_FIELD("distance minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("distance maximum","128",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("starting control point","0",int,m_nStartCP)
    DMXELEMENT_UNPACK_FIELD("ending control point","1",int,m_nEndCP)
    DMXELEMENT_UNPACK_FIELD("ensure line of sight","0",bool,m_bLOS)
    DMXELEMENT_UNPACK_FIELD_STRING("LOS collision group","NONE",m_CollisionGroupName)
    DMXELEMENT_UNPACK_FIELD("Maximum Trace Length","-1",float,m_flMaxTraceLength)
    DMXELEMENT_UNPACK_FIELD("LOS Failure Scalar","0",float,m_flLOSScale)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceBetweenCPs)

class C_OP_DistanceBetweenCPsToCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DistanceBetweenCPsToCP);
    int m_nStartCP,m_nEndCP,m_nOutputCP,m_nOutputCPField,m_nCollisionGroupNumber;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax,m_flMaxTraceLength,m_flLOSScale;
    bool m_bLOS;
    char m_CollisionGroupName[128];
public:
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override {return DistanceControlPointMask(m_nStartCP)|DistanceControlPointMask(m_nEndCP)|DistanceControlPointMask(m_nOutputCP);}
    bool ShouldRunBeforeEmitters() const override {return true;}
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nCollisionGroupNumber=g_pParticleSystemMgr->Query()->GetCollisionGroupFromName(m_CollisionGroupName);
        m_nStartCP=clamp(m_nStartCP,0,63);m_nEndCP=clamp(m_nEndCP,0,63);m_nOutputCP=clamp(m_nOutputCP,0,63);m_nOutputCPField=clamp(m_nOutputCPField,0,2);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        const float distance=DistanceControlPoints(p,m_nStartCP,m_nEndCP,m_bLOS,m_flMaxTraceLength,m_flLOSScale,m_nCollisionGroupNumber);
        Vector output=p->GetControlPointAtCurrentTime(m_nOutputCP);
        output[m_nOutputCPField]=RemapValClamped(distance,m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax);
        p->SetControlPoint(m_nOutputCP,output);
    }
};
static_assert(sizeof(C_OP_DistanceBetweenCPsToCP)==264,"Native Windows x86 CP distance output layout");
DEFINE_PARTICLE_OPERATOR(C_OP_DistanceBetweenCPsToCP,"Remap Distance Between Two Control Points to CP",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceBetweenCPsToCP)
    DMXELEMENT_UNPACK_FIELD("distance minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("distance maximum","128",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output control point","2",int,m_nOutputCP)
    DMXELEMENT_UNPACK_FIELD("output control point field","0",int,m_nOutputCPField)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("starting control point","0",int,m_nStartCP)
    DMXELEMENT_UNPACK_FIELD("ending control point","1",int,m_nEndCP)
    DMXELEMENT_UNPACK_FIELD("ensure line of sight","0",bool,m_bLOS)
    DMXELEMENT_UNPACK_FIELD_STRING("LOS collision group","NONE",m_CollisionGroupName)
    DMXELEMENT_UNPACK_FIELD("Maximum Trace Length","-1",float,m_flMaxTraceLength)
    DMXELEMENT_UNPACK_FIELD("LOS Failure Scale","0",float,m_flLOSScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceBetweenCPsToCP)

void RegisterParticleCPDistanceOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_DistanceBetweenCPsFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_DistanceBetweenCPsToCPFactory);
}


static fltx4 PercentageDivide(const fltx4 &a,const fltx4 &b)
{
    fltx4 result;for(int lane=0;lane<4;++lane)SubFloat(result,lane)=SubFloat(a,lane)/SubFloat(b,lane);return result;
}

static void RemapControlPointPercentage(CParticleCollection *p,int field,int startCP,int endCP,
    float inputMin,float inputMax,const float *outputMin,const float *outputMax,int components,
    bool radial,bool scaleInitial,bool scaleCurrent,bool activeRange)
{
    FourVectors start,end;start.DuplicateVector(p->GetControlPointAtCurrentTime(startCP));end.DuplicateVector(p->GetControlPointAtCurrentTime(endCP));
    FourVectors span=start;span-=end;
    const fltx4 distance=SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(span.x,span.x),MulSIMD(span.y,span.y)),MulSIMD(span.z,span.z)));
    const fltx4 low=ReplicateX4(inputMin),high=ReplicateX4(inputMax),one=ReplicateX4(1),zero=ReplicateX4(0);
    const fltx4 denominator=ReplicateX4(inputMin==inputMax?1.f:inputMax-inputMin);
    size_t positionStride;const FourVectors *position=p->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ,&positionStride);
    for(int first=0;first<p->m_nActiveParticles;first+=4,position+=positionStride)
    {
        fltx4 percentage;
        if(radial)
        {
            FourVectors delta=start;delta-=*position;
            const fltx4 radius=SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(delta.x,delta.x),MulSIMD(delta.y,delta.y)),MulSIMD(delta.z,delta.z)));
            percentage=PercentageDivide(one,PercentageDivide(distance,AddSIMD(radius,ReplicateX4(FLT_EPSILON))));
        }
        else
        {
            FourVectors closest;FourVectors::CalcClosestPointOnLineSIMD(*position,start,end,closest,&percentage);
        }
        const fltx4 t=MaxSIMD(zero,MinSIMD(one,PercentageDivide(SubSIMD(percentage,low),denominator)));
        const fltx4 mask=AndSIMD(CmpLeSIMD(percentage,high),CmpLeSIMD(low,percentage));
        float *output=p->GetFloatAttributePtrForWrite(field,first);
        const float *initial=p->GetInitialFloatAttributePtr(field,first);
        for(int axis=0;axis<components;++axis)
        {
            fltx4 value=AddSIMD(MulSIMD(t,ReplicateX4(outputMax[axis]-outputMin[axis])),ReplicateX4(outputMin[axis]));
            if(scaleInitial)value=MulSIMD(value,LoadAlignedSIMD(initial+axis*4));
            const fltx4 current=LoadAlignedSIMD(output+axis*4);
            if(scaleCurrent)value=MulSIMD(value,current);
            if(activeRange)value=OrSIMD(AndSIMD(mask,value),AndNotSIMD(mask,current));
            StoreAlignedSIMD(output+axis*4,value);
        }
    }
}

class C_OP_PercentageBetweenCPs final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_PercentageBetweenCPs);
    int m_nFieldOutput;
    float m_flInputMin;
    float m_flInputMax;
    float m_flOutputMin;
    float m_flOutputMax;
    int m_nStartCP;
    int m_nEndCP;
    bool m_bScaleInitialRange;
    bool m_bScaleCurrent;
    bool m_bActiveRange;
    bool m_bRadialCheck;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadAttributes() const override {return 1;}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override {return DistanceControlPointMask(m_nStartCP)|DistanceControlPointMask(m_nEndCP);}
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nStartCP=clamp(m_nStartCP,0,63);m_nEndCP=clamp(m_nEndCP,0,63);
        if(GetWrittenAttributes()&0x10080u){m_flOutputMin=clamp(m_flOutputMin,0.f,1.f);m_flOutputMax=clamp(m_flOutputMax,0.f,1.f);}
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        RemapControlPointPercentage(p,m_nFieldOutput,m_nStartCP,m_nEndCP,m_flInputMin,m_flInputMax,&m_flOutputMin,&m_flOutputMax,1,m_bRadialCheck,m_bScaleInitialRange,m_bScaleCurrent,m_bActiveRange);
    }
};
static_assert(sizeof(C_OP_PercentageBetweenCPs)==120,"Native Windows x86 CP percentage layout");
DEFINE_PARTICLE_OPERATOR(C_OP_PercentageBetweenCPs,"Remap Percentage Between Two Control Points to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_PercentageBetweenCPs)
    DMXELEMENT_UNPACK_FIELD("percentage minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("percentage maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("starting control point","0",int,m_nStartCP)
    DMXELEMENT_UNPACK_FIELD("ending control point","1",int,m_nEndCP)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
    DMXELEMENT_UNPACK_FIELD("only active within input range","0",bool,m_bActiveRange)
    DMXELEMENT_UNPACK_FIELD("treat distance between points as radius","1",bool,m_bRadialCheck)
END_PARTICLE_OPERATOR_UNPACK(C_OP_PercentageBetweenCPs)

class C_OP_PercentageBetweenCPsVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_PercentageBetweenCPsVector);
    int m_nFieldOutput;
    float m_flInputMin;
    float m_flInputMax;
    Vector m_vecOutputMin;
    Vector m_vecOutputMax;
    int m_nStartCP;
    int m_nEndCP;
    bool m_bScaleInitialRange;
    bool m_bScaleCurrent;
    bool m_bActiveRange;
    bool m_bRadialCheck;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadAttributes() const override {return 1;}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override {return DistanceControlPointMask(m_nStartCP)|DistanceControlPointMask(m_nEndCP);}
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nStartCP=clamp(m_nStartCP,0,63);m_nEndCP=clamp(m_nEndCP,0,63);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        RemapControlPointPercentage(p,m_nFieldOutput,m_nStartCP,m_nEndCP,m_flInputMin,m_flInputMax,m_vecOutputMin.Base(),m_vecOutputMax.Base(),3,m_bRadialCheck,m_bScaleInitialRange,m_bScaleCurrent,m_bActiveRange);
    }
};
static_assert(sizeof(C_OP_PercentageBetweenCPsVector)==136,"Native Windows x86 CP percentage layout");
DEFINE_PARTICLE_OPERATOR(C_OP_PercentageBetweenCPsVector,"Remap Percentage Between Two Control Points to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_PercentageBetweenCPsVector)
    DMXELEMENT_UNPACK_FIELD("percentage minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("percentage maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","6",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0 0 0",Vector,m_vecOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1 1 1",Vector,m_vecOutputMax)
    DMXELEMENT_UNPACK_FIELD("starting control point","0",int,m_nStartCP)
    DMXELEMENT_UNPACK_FIELD("ending control point","1",int,m_nEndCP)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
    DMXELEMENT_UNPACK_FIELD("only active within input range","0",bool,m_bActiveRange)
    DMXELEMENT_UNPACK_FIELD("treat distance between points as radius","1",bool,m_bRadialCheck)
END_PARTICLE_OPERATOR_UNPACK(C_OP_PercentageBetweenCPsVector)

void RegisterParticleCPPercentageOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_PercentageBetweenCPsFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_PercentageBetweenCPsVectorFactory);
}

class C_OP_DistanceToCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DistanceToCP);
    int m_nFieldOutput;
    float m_flInputMin;
    float m_flInputMax;
    float m_flOutputMin;
    float m_flOutputMax;
    int m_nStartCP;
    bool m_bLOS;
    char m_CollisionGroupName[128];
    int m_nCollisionGroupNumber;
    float m_flMaxTraceLength;
    float m_flLOSScale;
    bool m_bScaleInitialRange;
    bool m_bScaleCurrent;
    bool m_bActiveRange;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadAttributes() const override {return 1;}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override {return DistanceControlPointMask(m_nStartCP);}
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nCollisionGroupNumber=g_pParticleSystemMgr->Query()->GetCollisionGroupFromName(m_CollisionGroupName);
        m_nStartCP=clamp(m_nStartCP,0,63);
    }
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        float low=m_flOutputMin,high=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080u){low=clamp(low,0.f,1.f);high=clamp(high,0.f,1.f);}
        const Vector start=p->GetControlPointAtCurrentTime(m_nStartCP);
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float *position=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
            Vector end(position[0],position[4],position[8]);const Vector delta=start-end;
            float distance=sqrtf((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
            // Eligibility uses the full distance, before obstruction alters the remap input.
            if(m_bActiveRange&&!(m_flInputMin<=distance&&distance<=m_flInputMax))continue;
            if(m_bLOS)
            {
                const float fullDistance=distance;
                if(m_flMaxTraceLength!=-1.f&&m_flMaxTraceLength<distance)
                {VectorNormalize(end);end=end*m_flMaxTraceLength+start;}
                CBaseTrace trace;
                g_pParticleSystemMgr->Query()->TraceLine(start,end,0x02004081,nullptr,m_nCollisionGroupNumber,&trace);
                if(trace.fraction!=1.f)distance=(m_flLOSScale*trace.fraction)*fullDistance;
            }
            float value=RemapValClamped(distance,m_flInputMin,m_flInputMax,low,high);
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            if(m_bScaleInitialRange)value=*p->GetInitialFloatAttributePtr(m_nFieldOutput,i)*value;
            if(m_bScaleCurrent)value=*output*value;
            *output=(value-*output)*strength+*output;
        }
    }
};
static_assert(sizeof(C_OP_DistanceToCP)==260,"Native Windows x86 distance-to-CP layout");
DEFINE_PARTICLE_OPERATOR(C_OP_DistanceToCP,"Remap Distance to Control Point to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceToCP)
    DMXELEMENT_UNPACK_FIELD("distance minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("distance maximum","128",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("control point","0",int,m_nStartCP)
    DMXELEMENT_UNPACK_FIELD("ensure line of sight","0",bool,m_bLOS)
    DMXELEMENT_UNPACK_FIELD_STRING("LOS collision group","NONE",m_CollisionGroupName)
    DMXELEMENT_UNPACK_FIELD("Maximum Trace Length","-1",float,m_flMaxTraceLength)
    DMXELEMENT_UNPACK_FIELD("LOS Failure Scalar","0",float,m_flLOSScale)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
    DMXELEMENT_UNPACK_FIELD("only active within specified distance","0",bool,m_bActiveRange)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceToCP)

void RegisterParticleDistanceToCPOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_DistanceToCPFactory);}


class C_OP_RemapBoundingVolumetoCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapBoundingVolumetoCP);
    int m_nOutControlPointNumber;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 0x400;}
    bool ShouldRunBeforeEmitters() const override {return true;}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nOutControlPointNumber)&255u;return cp<64?uint64(1)<<cp:0;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        if(m_nOutControlPointNumber<0)return;
        Vector minimum,maximum;p->GetBounds(&minimum,&maximum);
        const Vector extent=maximum-minimum;
        // Native uses a float-rounded one-third exponent promoted to double.
        const float dimension=float(std::pow(double((extent.y*extent.x)*extent.z),double(1.f/3.f)));
        p->SetControlPoint(m_nOutControlPointNumber,Vector(RemapValClamped(dimension,m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax),0,0));
    }
};
static_assert(sizeof(C_OP_RemapBoundingVolumetoCP)==108,"Native Windows x86 bounds-volume layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapBoundingVolumetoCP,"Remap Particle BBox Volume to CP",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapBoundingVolumetoCP)
    DMXELEMENT_UNPACK_FIELD("input volume minimum in cubic units","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input volume maximum in cubic units","128",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output control point","-1",int,m_nOutControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapBoundingVolumetoCP)
void RegisterParticleBoundsVolumeOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapBoundingVolumetoCPFactory);}


class C_OP_RemapAverageScalarValuetoCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapAverageScalarValuetoCP);
    int m_nOutControlPointNumber,m_nField;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax;
public:
    uint32 GetReadAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 0x400;}
    bool ShouldRunBeforeEmitters() const override {return true;}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nOutControlPointNumber)&255u;return cp<64?uint64(1)<<cp:0;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        float sum=0;
        for(int i=0;i<p->m_nActiveParticles;++i)sum+=*p->GetFloatAttributePtr(m_nField,i);
        const float average=sum/float(p->m_nActiveParticles);
        p->SetControlPoint(m_nOutControlPointNumber,Vector(RemapValClamped(average,m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax),0,0));
    }
};
static_assert(sizeof(C_OP_RemapAverageScalarValuetoCP)==112,"Native Windows x86 average-value layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapAverageScalarValuetoCP,"Remap Average Scalar Value to CP",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapAverageScalarValuetoCP)
    DMXELEMENT_UNPACK_FIELD("Scalar field","3",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("input volume minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input volume maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output control point","1",int,m_nOutControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapAverageScalarValuetoCP)
void RegisterParticleAverageScalarOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapAverageScalarValuetoCPFactory);}


class C_OP_RemapControlPointDirectionToVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapControlPointDirectionToVector);
    int m_nFieldOutput;
    float m_flScale;
    int m_nControlPointNumber;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nControlPointNumber)&255u;return cp<64?uint64(1)<<cp:0;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        Vector forward,right,up;p->GetControlPointOrientationAtCurrentTime(m_nControlPointNumber,&forward,&right,&up);
        const Vector value=forward*m_flScale;
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,first);
            for(int axis=0;axis<3;++axis)for(int lane=0;lane<4;++lane)output[axis*4+lane]=value[axis];
        }
    }
};
static_assert(sizeof(C_OP_RemapControlPointDirectionToVector)==100,"Native Windows x86 direction-vector layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapControlPointDirectionToVector,"Remap Control Point Direction to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapControlPointDirectionToVector)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("control point number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("scale factor","1",float,m_flScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapControlPointDirectionToVector)
void RegisterParticleCPDirectionOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapControlPointDirectionToVectorFactory);}


class C_OP_RemapCPtoScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapCPtoScalar);
    int m_nCPInput,m_nFieldOutput,m_nField;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax,m_flStartTime,m_flEndTime;
    bool m_bScaleInitialRange,m_bScaleCurrent;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return m_bScaleInitialRange?GetWrittenAttributes():0;}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nCPInput)&255u;return cp<64?uint64(1)<<cp:0;}
    void InitParams(CParticleSystemDefinition *) override {m_nField=clamp(m_nField,0,2);}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        float low=m_flOutputMin,high=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080u){low=ClampRemapUnit(low);high=ClampRemapUnit(high);}
        const float input=p->GetControlPointAtCurrentTime(m_nCPInput)[m_nField];
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float creation=*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            if((m_flStartTime>creation||creation>=m_flEndTime)&&m_flStartTime!=-1.f&&m_flEndTime!=-1.f)continue;
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            float value=RemapValClamped(input,m_flInputMin,m_flInputMax,low,high);
            if(m_bScaleInitialRange)value*=*p->GetInitialFloatAttributePtr(m_nFieldOutput,i);
            if(m_bScaleCurrent)value*=*output;
            if(GetWrittenAttributes()&0x4800u)
                value=(!std::isfinite(value)||value>=2147483648.0f||value< -2147483648.0f)?-2147483648.0f:float(static_cast<int32_t>(value));
            *output=value;
        }
    }
};
static_assert(sizeof(C_OP_RemapCPtoScalar)==128,"Native Windows x86 CP scalar layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapCPtoScalar,"Remap Control Point to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapCPtoScalar)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime start time (seconds)","-1",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime end time (seconds)","-1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("input control point number","0",int,m_nCPInput)
    DMXELEMENT_UNPACK_FIELD("input minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("input field 0-2 X/Y/Z","0",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapCPtoScalar)
void RegisterParticleCPScalarOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapCPtoScalarFactory);}


class C_OP_RemapCPtoVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapCPtoVector);
    int m_nCPInput,m_nFieldOutput,m_nField,m_nLocalSpaceCP;
    Vector m_vInputMin,m_vInputMax,m_vOutputMin,m_vOutputMax;
    float m_flStartTime,m_flEndTime;
    bool m_bScaleInitialRange,m_bScaleCurrent,m_bOffset,m_bAccelerate;
public:
    uint32 GetReadAttributes() const override {return 0x100;}
    uint32 GetWrittenAttributes() const override {return (1u<<(unsigned(m_nFieldOutput)&31u))|4;}
    uint32 GetReadInitialAttributes() const override {return m_bScaleInitialRange?1u<<(unsigned(m_nFieldOutput)&31u):0;}
    uint64 GetReadControlPointMask() const override
    {
        const unsigned input=unsigned(m_nCPInput)&255u,local=unsigned(m_nLocalSpaceCP)&255u;
        return (input<64?uint64(1)<<input:0)|(m_nLocalSpaceCP!=-1&&local<64?uint64(1)<<local:0);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        Vector input,low=m_vOutputMin,high=m_vOutputMax;
        p->GetControlPointAtTime(m_nCPInput,p->m_flCurTime,&input);
        if(m_nLocalSpaceCP!=-1)
        {
            matrix3x4_t transform;p->GetControlPointTransformAtTime(m_nLocalSpaceCP,p->m_flCurTime,&transform);
            VectorRotate(m_vOutputMin,transform,low);VectorRotate(m_vOutputMax,transform,high);
        }
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float creation=*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            if((m_flStartTime>creation||creation>=m_flEndTime)&&m_flStartTime!=-1.f&&m_flEndTime!=-1.f)continue;
            Vector value;
            for(int a=0;a<3;++a)value[a]=RemapValClamped(input[a],m_vInputMin[a],m_vInputMax[a],low[a],high[a]);
            if(m_bScaleInitialRange)
            {
                const float *initial=p->GetInitialFloatAttributePtr(m_nFieldOutput,i);
                for(int a=0;a<3;++a)value[a]*=initial[a*4];
            }
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            // Native scales all three components by the current X component.
            if(m_bScaleCurrent)value*=output[0];
            if((1u<<(unsigned(m_nFieldOutput)&31u))&0xc100c0u)
            {
                for(int a=0;a<3;++a)output[a*4]=value[a]<1.f?(value[a]<0.f?0.f:value[a]):1.f;
                continue;
            }
            float *previous=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            Vector oldPrevious(previous[0],previous[4],previous[8]);
            if(m_bOffset)value+=Vector(output[0],output[4],output[8]);
            if(m_bAccelerate)
            {
                for(int a=0;a<3;++a)output[a*4]=m_bOffset?p->m_flDt*value[a]+value[a]:p->m_flDt*value[a];
                if(m_bOffset)for(int a=0;a<3;++a)previous[a*4]=oldPrevious[a]+value[a];
            }
            else
            {
                for(int a=0;a<3;++a)output[a*4]=value[a];
                for(int a=0;a<3;++a)previous[a*4]=m_bOffset?oldPrevious[a]+value[a]:value[a];
            }
        }
    }
};
static_assert(sizeof(C_OP_RemapCPtoVector)==164,"Native Windows x86 CP vector layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapCPtoVector,"Remap Control Point to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapCPtoVector)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime start time (seconds)","-1",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("emitter lifetime end time (seconds)","-1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("input control point number","0",int,m_nCPInput)
    DMXELEMENT_UNPACK_FIELD("input minimum","0 0 0",Vector,m_vInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","0 0 0",Vector,m_vInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0 0 0",Vector,m_vOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","0 0 0",Vector,m_vOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
    DMXELEMENT_UNPACK_FIELD("offset position","0",bool,m_bOffset)
    DMXELEMENT_UNPACK_FIELD("accelerate position","0",bool,m_bAccelerate)
    DMXELEMENT_UNPACK_FIELD("local space CP","-1",int,m_nLocalSpaceCP)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapCPtoVector)
void RegisterParticleCPVectorOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapCPtoVectorFactory);}


class C_OP_RemapCPVelocityToVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapCPVelocityToVector);
    int m_nControlPoint,m_nFieldOutput;
    float m_flScale;
    bool m_bNormalize;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nControlPoint)&255u;return cp<64?uint64(1)<<cp:0;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        Vector previous;p->GetControlPointAtPrevTime(m_nControlPoint,&previous);
        Vector movement=p->GetControlPointAtCurrentTime(m_nControlPoint)-previous;
        float scale=m_flScale;
        if(m_bNormalize)VectorNormalize(movement);
        else
        {
            const double dt=p->m_flPreviousDt;
            scale=float(double(m_flScale)/(1e-20>dt?1e-20:dt));
        }
        movement*=scale;
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,first);
            for(int a=0;a<3;++a)for(int lane=0;lane<4;++lane)output[a*4+lane]=movement[a];
        }
    }
};
static_assert(sizeof(C_OP_RemapCPVelocityToVector)==104,"Native Windows x86 CP velocity-vector layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapCPVelocityToVector,"Remap CP Velocity to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapCPVelocityToVector)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("control point","0",int,m_nControlPoint)
    DMXELEMENT_UNPACK_FIELD("normalize","0",bool,m_bNormalize)
    DMXELEMENT_UNPACK_FIELD("scale factor","1",float,m_flScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapCPVelocityToVector)
void RegisterParticleCPVelocityVectorOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapCPVelocityToVectorFactory);}


class C_OP_RemapSpeedtoCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapSpeedtoCP);
    int m_nInControlPointNumber,m_nOutControlPointNumber,m_nField;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 0x400;}
    bool ShouldRunBeforeEmitters() const override {return true;}
    uint64 GetReadControlPointMask() const override
    {
        const unsigned input=unsigned(m_nInControlPointNumber)&255u,output=unsigned(m_nOutControlPointNumber)&255u;
        return (input<64?uint64(1)<<input:0)|(output<64?uint64(1)<<output:0);
    }
    void InitParams(CParticleSystemDefinition *) override
    {if(m_nInControlPointNumber==m_nOutControlPointNumber)m_nOutControlPointNumber=-1;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        if(m_nOutControlPointNumber<0)return;
        Vector previous;p->GetControlPointAtPrevTime(m_nInControlPointNumber,&previous);
        const Vector delta=p->GetControlPointAtCurrentTime(m_nInControlPointNumber)-previous;
        const float speed=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x)/p->m_flPreviousDt;
        Vector output=p->GetControlPointAtCurrentTime(m_nOutControlPointNumber);
        output[m_nField]=RemapValClamped(speed,m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax);
        p->SetControlPoint(m_nOutControlPointNumber,output);
    }
};
static_assert(sizeof(C_OP_RemapSpeedtoCP)==116,"Native Windows x86 CP speed-remap layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapSpeedtoCP,"Remap CP Speed to CP",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapSpeedtoCP)
    DMXELEMENT_UNPACK_FIELD("input control point","0",int,m_nInControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("input minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output control point","-1",int,m_nOutControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("Output field 0-2 X/Y/Z","0",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapSpeedtoCP)
void RegisterParticleCPSpeedOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapSpeedtoCPFactory);}


class C_OP_RemapSpeed final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapSpeed);
    int m_nFieldOutput;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax;
    bool m_bScaleInitialRange,m_bScaleCurrent;
public:
    uint32 GetReadAttributes() const override {return 5;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetFilter() const override {return 8;}
    void InitParams(CParticleSystemDefinition *) override
    {
        m_flInputMin=float(.001>double(m_flInputMin)?.001:double(m_flInputMin));
        m_flInputMax=float(.001>double(m_flInputMax)?.001:double(m_flInputMax));
    }
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        float outputMin=m_flOutputMin,outputMax=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080u){outputMin=ClampRemapUnit(outputMin);outputMax=ClampRemapUnit(outputMax);}
        const fltx4 low=ReplicateX4(m_flInputMin),denominator=ReplicateX4(m_flInputMin==m_flInputMax?1.f:m_flInputMax-m_flInputMin);
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            const float *position=p->GetFloatAttributePtr(0,first),*previous=p->GetFloatAttributePtr(2,first);
            const fltx4 x=SubSIMD(LoadAlignedSIMD(position),LoadAlignedSIMD(previous));
            const fltx4 y=SubSIMD(LoadAlignedSIMD(position+4),LoadAlignedSIMD(previous+4));
            const fltx4 z=SubSIMD(LoadAlignedSIMD(position+8),LoadAlignedSIMD(previous+8));
            const fltx4 speed=PercentageDivide(SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(y,y),MulSIMD(x,x)),MulSIMD(z,z))),ReplicateX4(p->m_flDt));
            const fltx4 weight=MaxSIMD(Four_Zeros,MinSIMD(Four_Ones,PercentageDivide(SubSIMD(speed,low),denominator)));
            fltx4 value=AddSIMD(MulSIMD(weight,ReplicateX4(outputMax-outputMin)),ReplicateX4(outputMin));
            if(m_bScaleInitialRange)value=MulSIMD(value,LoadAlignedSIMD(p->GetInitialFloatAttributePtr(m_nFieldOutput,first)));
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,first);const fltx4 old=LoadAlignedSIMD(output);
            if(m_bScaleCurrent)value=MulSIMD(value,old);
            StoreAlignedSIMD(output,AddSIMD(MulSIMD(SubSIMD(value,old),ReplicateX4(strength)),old));
        }
    }
};
static_assert(sizeof(C_OP_RemapSpeed)==112,"Native Windows x86 particle speed-remap layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapSpeed,"Remap Speed to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapSpeed)
    DMXELEMENT_UNPACK_FIELD("input minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapSpeed)
void RegisterParticleSpeedOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapSpeedFactory);}


class C_OP_RemapDirectionToCPToVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapDirectionToCPToVector);
    int m_nCP,m_nFieldOutput;
    float m_flScale,m_flOffsetRot;
    Vector m_vecOffsetAxis;
    bool m_bNormalize;
public:
    uint32 GetReadAttributes() const override {return 3;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nCP)&255u;return cp<64?uint64(1)<<cp:0;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        matrix3x4_t rotation;MatrixBuildRotationAboutAxis(m_vecOffsetAxis,m_flOffsetRot,rotation);
        FourVectors control;control.DuplicateVector(p->GetControlPointAtCurrentTime(m_nCP));
        const double dt=p->m_flPreviousDt;
        const fltx4 scale=ReplicateX4(m_bNormalize?m_flScale:float(double(m_flScale)/(1e-20>dt?1e-20:dt)));
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            const float *position=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,first);
            FourVectors direction;
            // Retail's non-normalized branch adds uninitialized stack vectors here.
            // Define each block from its particles, avoiding stack-dependent output.
            direction.x=SubSIMD(LoadAlignedSIMD(position),control.x);
            direction.y=SubSIMD(LoadAlignedSIMD(position+4),control.y);
            direction.z=SubSIMD(LoadAlignedSIMD(position+8),control.z);
            direction.RotateBy(rotation);
            if(m_bNormalize)
            {
                const fltx4 squared=AddSIMD(AddSIMD(MulSIMD(direction.y,direction.y),MulSIMD(direction.x,direction.x)),MulSIMD(direction.z,direction.z));
                direction*=ReciprocalSqrtSIMD(squared);
            }
            direction*=scale;
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,first);
            StoreAlignedSIMD(output,direction.x);StoreAlignedSIMD(output+4,direction.y);StoreAlignedSIMD(output+8,direction.z);
        }
    }
};
static_assert(sizeof(C_OP_RemapDirectionToCPToVector)==120,"Native Windows x86 direction-to-CP layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapDirectionToCPToVector,"Remap Direction to CP to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapDirectionToCPToVector)
    DMXELEMENT_UNPACK_FIELD("control point","0",int,m_nCP)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("normalize","0",bool,m_bNormalize)
    DMXELEMENT_UNPACK_FIELD("offset axis","0 0 0",Vector,m_vecOffsetAxis)
    DMXELEMENT_UNPACK_FIELD("offset rotation","0",float,m_flOffsetRot)
    DMXELEMENT_UNPACK_FIELD("scale factor","1",float,m_flScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapDirectionToCPToVector)
void RegisterParticleDirectionToCPOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapDirectionToCPToVectorFactory);}


class C_OP_RemapDotProductToScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapDotProductToScalar);
    int m_nInputCP1,m_nInputCP2,m_nFieldOutput;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax;
    bool m_bUseParticleVelocity,m_bScaleInitialRange,m_bScaleCurrent,m_bActiveRange;
public:
    uint32 GetReadAttributes() const override {return 5;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return m_bScaleInitialRange?GetWrittenAttributes():0;}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override
    {
        const unsigned a=unsigned(m_nInputCP1)&255u,b=unsigned(m_nInputCP2)&255u;
        return (a<64?uint64(1)<<a:0)|(b<64?uint64(1)<<b:0);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        Vector first,second,right,up;
        p->GetControlPointOrientationAtTime(m_nInputCP1,p->m_flCurTime,&first,&right,&up);
        p->GetControlPointOrientationAtTime(m_nInputCP2,p->m_flCurTime,&second,&right,&up);
        const float dot=(second.y*first.y+second.x*first.x)+second.z*first.z;
        if(m_bActiveRange&&!m_bUseParticleVelocity&&(m_flInputMin>dot||dot>m_flInputMax))return;
        float low=m_flOutputMin,high=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080u){low=ClampRemapUnit(low);high=ClampRemapUnit(high);}
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            if(m_bUseParticleVelocity)
            {
                const float *position=p->GetFloatAttributePtr(0,i),*previous=p->GetFloatAttributePtr(2,i);
                Vector velocity(position[0]-previous[0],position[4]-previous[4],position[8]-previous[8]);
                const float squared=((velocity.x*velocity.x+FLT_EPSILON)+velocity.y*velocity.y)+velocity.z*velocity.z;
                const float guess=SubFloat(ReciprocalSqrtEstSIMD(ReplicateX4(squared)),0);
                velocity*=(3.f-(guess*squared)*guess)*(guess*.5f);
                const float particleDot=(second.y*velocity.y+second.x*velocity.x)+second.z*velocity.z;
                if(m_bActiveRange&&(m_flInputMin>particleDot||particleDot>m_flInputMax))continue;
            }
            // Native velocity mode only changes eligibility; the CP dot is remapped.
            float value=RemapValClamped(dot,m_flInputMin,m_flInputMax,low,high);
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            if(m_bScaleInitialRange)value=*p->GetInitialFloatAttributePtr(m_nFieldOutput,i)*value;
            if(m_bScaleCurrent)value=*output*value;
            if(GetWrittenAttributes()&0x4800u)value=(!std::isfinite(value)||value>=2147483648.0f||value< -2147483648.0f)?-2147483648.0f:float(static_cast<int32_t>(value));
            *output=value;
        }
    }
};
static_assert(sizeof(C_OP_RemapDotProductToScalar)==120,"Native Windows x86 dot-remap layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RemapDotProductToScalar,"Remap Dot Product to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapDotProductToScalar)
    DMXELEMENT_UNPACK_FIELD("use particle velocity for first input","0",bool,m_bUseParticleVelocity)
    DMXELEMENT_UNPACK_FIELD("first input control point","0",int,m_nInputCP1)
    DMXELEMENT_UNPACK_FIELD("second input control point","0",int,m_nInputCP2)
    DMXELEMENT_UNPACK_FIELD("input minimum (-1 to 1)","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("input maximum (-1 to 1)","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("output is scalar of current value","0",bool,m_bScaleCurrent)
    DMXELEMENT_UNPACK_FIELD("only active within specified input range","0",bool,m_bActiveRange)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapDotProductToScalar)
void RegisterParticleDotRemapOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapDotProductToScalarFactory);}


class C_OP_DifferencePreviousParticle final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DifferencePreviousParticle);
    int m_nFieldInput,m_nFieldOutput;
    float m_flInputMin,m_flInputMax,m_flOutputMin,m_flOutputMax;
    bool m_bScaleInitialRange,m_bActiveRange,m_bSetPreviousParticle;
public:
    uint32 GetReadAttributes() const override {return 1u<<(unsigned(m_nFieldInput)&31u);}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetFilter() const override {return 8;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        float low=m_flOutputMin,high=m_flOutputMax;
        if(GetWrittenAttributes()&0x10080u){low=ClampRemapUnit(low);high=ClampRemapUnit(high);}
        Vector previous=vec3_invalid;int previousIndex=0;
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float *input=p->GetFloatAttributePtr(m_nFieldInput,i);
            const Vector current(input[0],input[4],input[8]);
            if(previous!=vec3_invalid)
            {
                const Vector delta=previous-current;
                const float distance=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
                if(m_bActiveRange&&(m_flInputMin>distance||distance>m_flInputMax))continue;
                const float value=RemapValClamped(distance,m_flInputMin,m_flInputMax,low,high);
                float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
                *output=m_bScaleInitialRange?*output*value:value;
                if(m_bSetPreviousParticle)*p->GetFloatAttributePtrForWrite(m_nFieldOutput,previousIndex)*=value;
            }
            // Re-read after writes so an aliased input observes the native ordering.
            previous.Init(input[0],input[4],input[8]);previousIndex=i;
        }
    }
};
static_assert(sizeof(C_OP_DifferencePreviousParticle)==116,"Native Windows x86 sequential-difference layout");
DEFINE_PARTICLE_OPERATOR(C_OP_DifferencePreviousParticle,"Remap Difference of Sequential Particle Vector to Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DifferencePreviousParticle)
    DMXELEMENT_UNPACK_FIELD("difference minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("difference maximum","128",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("input field","0",int,m_nFieldInput)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("output minimum","0",float,m_flOutputMin)
    DMXELEMENT_UNPACK_FIELD("output maximum","1",float,m_flOutputMax)
    DMXELEMENT_UNPACK_FIELD("output is scalar of initial random range","0",bool,m_bScaleInitialRange)
    DMXELEMENT_UNPACK_FIELD("only active within specified difference","0",bool,m_bActiveRange)
    DMXELEMENT_UNPACK_FIELD("also set ouput to previous particle","0",bool,m_bSetPreviousParticle)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DifferencePreviousParticle)
void RegisterParticleSequentialDifferenceOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_DifferencePreviousParticleFactory);}


class C_OP_CPOffsetToPercentageBetweenCPs final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_CPOffsetToPercentageBetweenCPs);
    float m_flInputMin,m_flInputMax,m_flInputBias;
    int m_nStartCP,m_nEndCP,m_nOffsetCP,m_nOuputCP,m_nInputCP;
    bool m_bRadialCheck,m_bScaleOffset;
    Vector m_vecOffset;
public:
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetReadInitialAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 8;}
    uint64 GetReadControlPointMask() const override
    {
        // Native excludes m_nInputCP from this declaration.
        return (uint64(1)<<m_nStartCP)|(uint64(1)<<m_nEndCP)|(uint64(1)<<m_nOffsetCP)|(uint64(1)<<m_nOuputCP);
    }
    void InitParams(CParticleSystemDefinition *) override
    {
        m_nStartCP=clamp(m_nStartCP,0,63);m_nEndCP=clamp(m_nEndCP,0,63);
        m_nOffsetCP=clamp(m_nOffsetCP,0,63);m_nOuputCP=clamp(m_nOuputCP,0,63);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        const Vector start=p->GetControlPointAtCurrentTime(m_nStartCP),end=p->GetControlPointAtCurrentTime(m_nEndCP);
        const Vector origin=p->GetControlPointAtCurrentTime(m_nOffsetCP),input=p->GetControlPointAtCurrentTime(m_nInputCP);
        const Vector delta=start-end;const float length=sqrtf((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
        Vector offset=m_vecOffset;if(m_bScaleOffset)offset*=length;
        float fraction;
        if(m_bRadialCheck)
        {
            const Vector d=start-input;const float distance=sqrtf((d.y*d.y+d.z*d.z)+d.x*d.x);
            fraction=1.f/(length/(distance+FLT_EPSILON));
        }
        else {Vector closest;CalcClosestPointOnLine(input,start,end,closest,&fraction);}
        if(m_flInputMin==m_flInputMax)fraction=(fraction-m_flInputMax)>=0?1.f:0.f;
        else
        {
            fraction=(fraction-m_flInputMin)/(m_flInputMax-m_flInputMin);
            if(fraction<0)fraction=0;else if(fraction>1)fraction=1;
        }
        fraction=Bias(fraction,m_flInputBias);
        p->SetControlPoint(m_nOuputCP,origin+(vec3_origin+(offset-vec3_origin)*fraction));
    }
};
static_assert(sizeof(C_OP_CPOffsetToPercentageBetweenCPs)==136,"Native Windows x86 CP offset layout");
DEFINE_PARTICLE_OPERATOR(C_OP_CPOffsetToPercentageBetweenCPs,"Set CP Offset to CP Percentage Between Two Control Points",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_CPOffsetToPercentageBetweenCPs)
    DMXELEMENT_UNPACK_FIELD("percentage minimum","0",float,m_flInputMin)
    DMXELEMENT_UNPACK_FIELD("percentage maximum","1",float,m_flInputMax)
    DMXELEMENT_UNPACK_FIELD("percentage bias",".5",float,m_flInputBias)
    DMXELEMENT_UNPACK_FIELD("starting control point","0",int,m_nStartCP)
    DMXELEMENT_UNPACK_FIELD("ending control point","1",int,m_nEndCP)
    DMXELEMENT_UNPACK_FIELD("offset control point","2",int,m_nOffsetCP)
    DMXELEMENT_UNPACK_FIELD("input control point","3",int,m_nInputCP)
    DMXELEMENT_UNPACK_FIELD("output control point","4",int,m_nOuputCP)
    DMXELEMENT_UNPACK_FIELD("offset amount","0 0 0",Vector,m_vecOffset)
    DMXELEMENT_UNPACK_FIELD("treat distance between points as radius","1",bool,m_bRadialCheck)
    DMXELEMENT_UNPACK_FIELD("treat offset as scale of total distance","0",bool,m_bScaleOffset)
END_PARTICLE_OPERATOR_UNPACK(C_OP_CPOffsetToPercentageBetweenCPs)
void RegisterParticleCPOffsetOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_CPOffsetToPercentageBetweenCPsFactory);}
