#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cfloat>
#include <cmath>

static void NormalizeParticleVector(FourVectors &value,const fltx4 &scale)
{
            const fltx4 squared=AddSIMD(AddSIMD(MulSIMD(value.y,value.y),
                MulSIMD(value.x,value.x)),MulSIMD(value.z,value.z));
            // Native uses an unsaturated estimate and one Newton step. A zero
            // vector consequently produces NaNs; operator strength is ignored.
            const fltx4 estimate=ReciprocalSqrtEstSIMD(squared);
            const fltx4 inverse=MulSIMD(MulSIMD(SubSIMD(ReplicateX4(3),
                MulSIMD(MulSIMD(estimate,estimate),squared)),estimate),ReplicateX4(0.5f));
            value.x=MulSIMD(MulSIMD(inverse,value.x),scale);
            value.y=MulSIMD(MulSIMD(value.y,inverse),scale);
            value.z=MulSIMD(MulSIMD(value.z,inverse),scale);
}

class C_OP_NormalizeVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_NormalizeVector);
    int m_nFieldOutput;
    float m_flScale;
public:
    uint32 GetWrittenAttributes() const override { return 1u<<(m_nFieldOutput&31); }
    uint32 GetReadAttributes() const override { return GetWrittenAttributes(); }
    void Operate(CParticleCollection *particles,float,void *) const override
    {
        size_t stride;
        FourVectors *values=particles->Get4VAttributePtrForWrite(m_nFieldOutput,&stride);
        const fltx4 scale=ReplicateX4(m_flScale);
        for(int first=0;first<particles->m_nActiveParticles;first+=4,values+=stride)
        {
            NormalizeParticleVector(*values,scale);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_NormalizeVector,"Normalize Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_NormalizeVector)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("scale factor","1",float,m_flScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_NormalizeVector)

void RegisterParticleNormalizeVectorOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_NormalizeVectorFactory); }

class C_OP_RemapVelocityToVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RemapVelocityToVector);
    int m_nFieldOutput;
    float m_flScale;
    bool m_bNormalize;
public:
    uint32 GetWrittenAttributes() const override { return 1u<<(m_nFieldOutput&31); }
    // Native advertises 3 even though Operate reads XYZ and PREV_XYZ.
    uint32 GetReadAttributes() const override { return 3; }
    void Operate(CParticleCollection *particles,float,void *) const override
    {
        size_t currentStride,previousStride,outputStride;
        const FourVectors *current=particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ,&currentStride);
        const FourVectors *previous=particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,&previousStride);
        FourVectors *output=particles->Get4VAttributePtrForWrite(m_nFieldOutput,&outputStride);
        double timestep=particles->m_flPreviousDt;
        if(1e-20>timestep)timestep=1e-20;
        const fltx4 scale=ReplicateX4(m_bNormalize?m_flScale:float(double(m_flScale)/timestep));
        for(int first=0;first<particles->m_nActiveParticles;first+=4,
            current+=currentStride,previous+=previousStride,output+=outputStride)
        {
            FourVectors value;
            value.x=SubSIMD(current->x,previous->x);
            value.y=SubSIMD(current->y,previous->y);
            value.z=SubSIMD(current->z,previous->z);
            if(m_bNormalize)NormalizeParticleVector(value,scale);
            else {value.x=MulSIMD(value.x,scale);value.y=MulSIMD(value.y,scale);value.z=MulSIMD(value.z,scale);}
            *output=value;
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_RemapVelocityToVector,"Remap Velocity to Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RemapVelocityToVector)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("normalize","0",bool,m_bNormalize)
    DMXELEMENT_UNPACK_FIELD("scale factor","1",float,m_flScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RemapVelocityToVector)

void RegisterParticleRemapVelocityOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RemapVelocityToVectorFactory); }

class C_OP_NormalLock final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_NormalLock);
    int m_nControlPointNumber;
public:
    uint32 GetReadAttributes() const override {return 0x100;}
    uint32 GetWrittenAttributes() const override {return 0x200000;}
    uint64 GetReadControlPointMask() const override
    {const unsigned shift=unsigned(m_nControlPointNumber)&255u;return shift<64?uint64(1)<<shift:0;}
    void InitParams(CParticleSystemDefinition *) override
    {m_nControlPointNumber=MAX(0,MIN(63,m_nControlPointNumber));}
    size_t GetRequiredContextBytes() const override {return sizeof(matrix3x4_t);}
    void InitializeContextData(CParticleCollection *particles,void *data) const override
    {particles->GetControlPointTransformAtTime(m_nControlPointNumber,particles->m_flCurTime,static_cast<matrix3x4_t*>(data));}
    void Operate(CParticleCollection *particles,float,void *data) const override
    {
        auto &previous=*static_cast<matrix3x4_t*>(data);
        matrix3x4_t current,inverse,change;
        particles->GetControlPointTransformAtTime(m_nControlPointNumber,particles->m_flCurTime,&current);
        MatrixInvert(previous,inverse);ConcatTransforms(current,inverse,change);
        for(int i=0;i<particles->m_nActiveParticles;++i)
        {
            const float age=particles->m_flCurTime-*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            const float step=particles->m_flDt;
            const float weight=(1.0f/step)*(step<=age?step:age);
            float *normal=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_NORMAL,i);
            const Vector before(normal[0],normal[4],normal[8]);Vector after;
            VectorRotate(before,change,after);
            for(int axis=0;axis<3;++axis)normal[axis*4]=(after[axis]-before[axis])*weight+before[axis];
        }
        previous=current;
    }
};
static_assert(sizeof(C_OP_NormalLock)==92,"Native Windows x86 normal-lock operator");
DEFINE_PARTICLE_OPERATOR(C_OP_NormalLock,"Normal Lock to Control Point",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_NormalLock)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
END_PARTICLE_OPERATOR_UNPACK(C_OP_NormalLock)
void RegisterParticleNormalLockOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_NormalLockFactory);}

class C_INIT_NormalAlignToCP final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_NormalAlignToCP);
    int m_nControlPointNumber;
    // Present in the native layout, but absent from its unpack table and kernel.
    Vector m_vOffsetMin,m_vOffsetMax;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 0x200000;}
    uint64 GetReadControlPointMask() const override
    {const unsigned shift=unsigned(m_nControlPointNumber)&255u;return shift<64?uint64(1)<<shift:0;}
    void InitParams(CParticleSystemDefinition *) override
    {m_nControlPointNumber=MAX(0,MIN(63,m_nControlPointNumber));}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
        {
            Vector forward,right,up;
            particles->GetControlPointOrientationAtTime(m_nControlPointNumber,
                *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i),&forward,&right,&up);
            float *normal=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_NORMAL,i);
            normal[0]=forward.x;normal[4]=forward.y;normal[8]=forward.z;
        }
    }
};
static_assert(sizeof(C_INIT_NormalAlignToCP)==120,"Native Windows x86 normal alignment initializer");
DEFINE_PARTICLE_OPERATOR(C_INIT_NormalAlignToCP,"Normal Align to CP",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_NormalAlignToCP)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_NormalAlignToCP)
void RegisterParticleNormalAlignInitializer(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_NormalAlignToCPFactory);}

class C_INIT_NormalOffset final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_NormalOffset);
    Vector m_OffsetMin,m_OffsetMax;
    int m_nControlPointNumber;
    bool m_bLocalCoords,m_bProportional,m_bNormalize;
public:
    uint32 GetReadAttributes() const override {return 0x200000;}
    uint32 GetWrittenAttributes() const override {return 0x200100;}
    uint64 GetReadControlPointMask() const override
    {const unsigned shift=unsigned(m_nControlPointNumber)&255u;return shift<64?uint64(1)<<shift:0;}
    bool InitMultipleOverride() override {return true;}
    void InitParams(CParticleSystemDefinition *) override
    {m_nControlPointNumber=MAX(0,MIN(63,m_nControlPointNumber));}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
        {
            Vector offset;particles->RandomVector(m_OffsetMin,m_OffsetMax,&offset);
            if(m_bLocalCoords)
            {
                matrix3x4_t transform;
                particles->GetControlPointTransformAtTime(m_nControlPointNumber,
                    *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i),&transform);
                Vector rotated;VectorRotate(offset,transform,rotated);offset=rotated;
            }
            float *normal=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_NORMAL,i);
            Vector result(offset.x+normal[0],normal[4]+offset.y,normal[8]+offset.z);
            if(m_bNormalize)VectorNormalize(result);
            normal[0]=result.x;normal[4]=result.y;normal[8]=result.z;
        }
    }
};
static_assert(sizeof(C_INIT_NormalOffset)==124,"Native Windows x86 normal offset initializer");
DEFINE_PARTICLE_OPERATOR(C_INIT_NormalOffset,"Normal Modify Offset Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_NormalOffset)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("offset min","0 0 0",Vector,m_OffsetMin)
    DMXELEMENT_UNPACK_FIELD("offset max","0 0 0",Vector,m_OffsetMax)
    DMXELEMENT_UNPACK_FIELD("offset in local space 0/1","0",bool,m_bLocalCoords)
    DMXELEMENT_UNPACK_FIELD("normalize output 0/1","0",bool,m_bNormalize)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_NormalOffset)
void RegisterParticleNormalOffsetInitializer(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_NormalOffsetFactory);}

class C_INIT_InheritVelocity final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_InheritVelocity);
    int m_nControlPointNumber;
    float m_flVelocityScale;
public:
    uint32 GetReadAttributes() const override {return 4;}
    uint32 GetWrittenAttributes() const override {return 4;}
    uint64 GetReadControlPointMask() const override {return uint64(1)<<m_nControlPointNumber;}
    bool InitMultipleOverride() override {return true;}
    void InitParams(CParticleSystemDefinition *) override
    {m_nControlPointNumber=MAX(0,MIN(63,m_nControlPointNumber));}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        Vector previous;particles->GetControlPointAtPrevTime(m_nControlPointNumber,&previous);
        const Vector delta=(particles->GetControlPointAtCurrentTime(m_nControlPointNumber)-previous)*m_flVelocityScale;
        for(int i=first;i<first+count;++i)
        {
            float *position=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            for(int axis=0;axis<3;++axis)position[axis*4]-=delta[axis];
        }
    }
};
static_assert(sizeof(C_INIT_InheritVelocity)==100,"Native Windows x86 inherited velocity layout");
DEFINE_PARTICLE_OPERATOR(C_INIT_InheritVelocity,"Velocity Inherit from Control Point",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_InheritVelocity)
    DMXELEMENT_UNPACK_FIELD("control point number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("velocity scale","1",float,m_flVelocityScale)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_InheritVelocity)

class C_INIT_VelocityFromCP final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_VelocityFromCP);
    int m_nControlPoint,m_nControlPointCompare,m_nControlPointLocal;
    float m_flVelocityScale;
    bool m_bDirectionOnly;
public:
    uint32 GetReadAttributes() const override {return 4;}
    uint32 GetWrittenAttributes() const override {return 4;}
    uint64 GetReadControlPointMask() const override
    {
        uint64 mask=0;
        const int points[]={m_nControlPoint,m_nControlPointCompare,m_nControlPointLocal};
        for(int cp:points)
        {const unsigned shift=unsigned(cp)&255u;if(cp!=-1&&shift<64)mask|=uint64(1)<<shift;}
        return mask;
    }
    bool InitMultipleOverride() override {return true;}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        Vector velocity=particles->GetControlPointAtCurrentTime(m_nControlPoint);
        if(m_nControlPointCompare>=0)velocity-=particles->GetControlPointAtCurrentTime(m_nControlPointCompare);
        if(m_nControlPointLocal>=0)
        {
            matrix3x4_t transform;particles->GetControlPointTransformAtCurrentTime(m_nControlPointLocal,&transform);
            Vector rotated;VectorRotate(velocity,transform,rotated);velocity=rotated;
        }
        if(m_bDirectionOnly)VectorNormalize(velocity);
        const float scale=m_flVelocityScale*particles->m_flPreviousDt;
        for(int i=first;i<first+count;++i)
        {
            float *position=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            for(int axis=0;axis<3;++axis)position[axis*4]-=scale*velocity[axis];
        }
    }
};
static_assert(sizeof(C_INIT_VelocityFromCP)==112,"Native Windows x86 CP velocity layout");
DEFINE_PARTICLE_OPERATOR(C_INIT_VelocityFromCP,"Velocity Set from Control Point",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_VelocityFromCP)
    DMXELEMENT_UNPACK_FIELD("control point number","0",int,m_nControlPoint)
    DMXELEMENT_UNPACK_FIELD("velocity scale","1",float,m_flVelocityScale)
    DMXELEMENT_UNPACK_FIELD("comparison control point number","-1",int,m_nControlPointCompare)
    DMXELEMENT_UNPACK_FIELD("local space control point number","-1",int,m_nControlPointLocal)
    DMXELEMENT_UNPACK_FIELD("direction only","0",bool,m_bDirectionOnly)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_VelocityFromCP)
void RegisterParticleCPVelocityInitializers(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_InheritVelocityFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_VelocityFromCPFactory);
}

static float ParticleDirectionAngle(float x,float y,float offset)
{
    const float squared=(x*x+FLT_EPSILON)+y*y;
    const float estimate=SubFloat(ReciprocalSqrtEstSIMD(ReplicateX4(squared)),0);
    const float inverse=(3.f-(estimate*squared)*estimate)*(estimate*.5f);
    const float angle=float(atan2(double(inverse*y),double(inverse*x)));
    return float(double(angle)+3.14159265358979323846)+float(double(offset)*0.017453292519943295);
}

class C_OP_OrientTo2dDirection final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_OrientTo2dDirection);
    float m_flRotOffset,m_flSpinStrength;
    int m_nFieldOutput;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadAttributes() const override {return 5;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float *position=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
            const float *previous=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            const float x=position[0]-previous[0],y=position[4]-previous[4];
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            *output=(ParticleDirectionAngle(x,y,m_flRotOffset)-*output)*m_flSpinStrength+*output;
        }
    }
};
static_assert(sizeof(C_OP_OrientTo2dDirection)==100,"Native Windows x86 orientation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_OrientTo2dDirection,"Rotation Orient to 2D Direction",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_OrientTo2dDirection)
    DMXELEMENT_UNPACK_FIELD("Rotation Offset","0",float,m_flRotOffset)
    DMXELEMENT_UNPACK_FIELD("Spin Strength","1",float,m_flSpinStrength)
    DMXELEMENT_UNPACK_FIELD("rotation field","4",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_OrientTo2dDirection)

class C_OP_Orient2DRelToCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_Orient2DRelToCP);
    float m_flRotOffset,m_flSpinStrength;
    int m_nCP;
    int m_nFieldOutput;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint64 GetReadControlPointMask() const override {const unsigned cp=unsigned(m_nCP)&255u;return cp<64?uint64(1)<<cp:0;}
    uint32 GetReadAttributes() const override {return 1;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float *position=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
            const Vector &point=p->GetControlPointAtCurrentTime(m_nCP);
            const float x=position[0]-point.x,y=position[4]-point.y;
            float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            *output=(ParticleDirectionAngle(x,y,m_flRotOffset)-*output)*m_flSpinStrength+*output;
        }
    }
};
static_assert(sizeof(C_OP_Orient2DRelToCP)==104,"Native Windows x86 orientation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_Orient2DRelToCP,"Rotation Orient Relative to CP",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_Orient2DRelToCP)
    DMXELEMENT_UNPACK_FIELD("Rotation Offset","0",float,m_flRotOffset)
    DMXELEMENT_UNPACK_FIELD("Spin Strength","1",float,m_flSpinStrength)
    DMXELEMENT_UNPACK_FIELD("Control Point","0",int,m_nCP)
    DMXELEMENT_UNPACK_FIELD("rotation field","4",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_Orient2DRelToCP)

void RegisterParticleOrientationOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_OrientTo2dDirectionFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_Orient2DRelToCPFactory);
}

class C_OP_DampenToCP final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DampenToCP);
    int m_nControlPointNumber;
    float m_flRange,m_flScale;
public:
    uint32 GetWrittenAttributes() const override {return 5;}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint64 GetReadControlPointMask() const override {const unsigned cp=unsigned(m_nControlPointNumber)&255u;return cp<64?uint64(1)<<cp:0;}
    void InitParams(CParticleSystemDefinition *) override {m_nControlPointNumber=clamp(m_nControlPointNumber,0,63);}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        if(m_flRange<=0)return;
        const Vector center=p->GetControlPointAtCurrentTime(m_nControlPointNumber);
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            float *position=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,i);
            const float *previous=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            const float x=position[0]-center.x,y=position[4]-center.y,z=position[8]-center.z;
            const float distance=sqrtf((y*y+z*z)+x*x);
            if(distance>m_flRange)continue;
            const float fraction=powf(distance/m_flRange,m_flScale);
            for(int axis=0;axis<3;++axis)
            {
                const int index=axis*4;
                position[index]=(((position[index]-previous[index])*fraction+previous[index])-position[index])*strength+position[index];
            }
        }
    }
};
static_assert(sizeof(C_OP_DampenToCP)==100,"Native Windows x86 CP damping layout");
DEFINE_PARTICLE_OPERATOR(C_OP_DampenToCP,"Movement Dampen Relative to Control Point",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DampenToCP)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("falloff range","100",float,m_flRange)
    DMXELEMENT_UNPACK_FIELD("dampen scale","1",float,m_flScale)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DampenToCP)

void RegisterParticleDampenOperator(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_DampenToCPFactory);
}


// Per-collection history, independent of the operator's native-layout fields.
struct PositionLockContext
{
    Vector previousPosition;
    matrix3x4_t previousTransform;
};
static_assert(sizeof(PositionLockContext)==60,"Native position-lock context");

static fltx4 PositionLockDivide(const fltx4 &a,const fltx4 &b)
{
    fltx4 result;
    for(int lane=0;lane<4;++lane)SubFloat(result,lane)=SubFloat(a,lane)/SubFloat(b,lane);
    return result;
}

class C_OP_PositionLock final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_PositionLock);
    int m_nControlPointNumber;
    Vector m_vPrevPosition;
    float m_flStartTime_min,m_flStartTime_max,m_flStartTime_exp;
    float m_flEndTime_min,m_flEndTime_max,m_flEndTime_exp;
    float m_flRange;
    bool m_bLockRot;
public:
    uint32 GetWrittenAttributes() const override {return 5;}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nControlPointNumber)&255u;return cp<64?uint64(1)<<cp:0;}
    void InitParams(CParticleSystemDefinition *) override {m_nControlPointNumber=clamp(m_nControlPointNumber,0,63);}
    size_t GetRequiredContextBytes() const override {return sizeof(PositionLockContext);}
    void InitializeContextData(CParticleCollection *p,void *data) const override
    {
        auto &context=*static_cast<PositionLockContext*>(data);
        context.previousPosition.Init();
        p->GetControlPointTransformAtTime(m_nControlPointNumber,p->m_flCurTime,&context.previousTransform);
    }
    void Operate(CParticleCollection *p,float strength,void *data) const override
    {
        auto &context=*static_cast<PositionLockContext*>(data);
        const Vector center=p->GetControlPointAtCurrentTime(m_nControlPointNumber);
        matrix3x4_t current,change;
        p->GetControlPointTransformAtTime(m_nControlPointNumber,p->m_flCurTime,&current);
        if(context.previousPosition==vec3_origin)
        {
            context.previousPosition=center;
            p->GetControlPointTransformAtTime(m_nControlPointNumber,p->m_flCurTime,&context.previousTransform);
        }
        else if(m_bLockRot?MatricesAreEqual(current,context.previousTransform,1e-5f):center==context.previousPosition)return;
        if(m_bLockRot)
        {
            matrix3x4_t inverse;
            MatrixInvert(context.previousTransform,inverse);
            ConcatTransforms(current,inverse,change);
        }
        const int randomContext=GetSIMDRandContext();
        const Vector delta=(center-context.previousPosition)*strength;
        const fltx4 zero=ReplicateX4(0),one=ReplicateX4(1),dt=ReplicateX4(p->m_flDt);
        const fltx4 bias=SubSIMD(ReciprocalSIMD(ReplicateX4(.2f)),ReplicateX4(2));
        const fltx4 inverseRange=ReplicateX4(m_flRange!=0?float(1.0/double(m_flRange)):1.f);
        const bool fade=!(m_flStartTime_min>=1.f);
        size_t positionStride,previousStride,creationStride,lifeStride;
        FourVectors *position=p->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,&positionStride);
        FourVectors *previous=p->Get4VAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,&previousStride);
        const fltx4 *creation=p->GetM128AttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,&creationStride);
        const fltx4 *life=p->GetM128AttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,&lifeStride);
        for(int first=0;first<p->m_nActiveParticles;first+=4,position+=positionStride,
            previous+=previousStride,creation+=creationStride,life+=lifeStride)
        {
            const fltx4 elapsed=SubSIMD(p->m_fl4CurTime,*creation);
            const fltx4 birth=MulSIMD(MinSIMD(elapsed,dt),PositionLockDivide(one,dt));
            FourVectors translation;
            translation.x=MulSIMD(ReplicateX4(delta.x),birth);
            translation.y=MulSIMD(ReplicateX4(delta.y),birth);
            translation.z=MulSIMD(ReplicateX4(delta.z),birth);
            fltx4 rotationWeight=ReplicateX4(strength);
            if(fade)
            {
                const fltx4 age=MaxSIMD(zero,MinSIMD(one,MulSIMD(ReciprocalEstSIMD(*life),elapsed)));
                const fltx4 start=AddSIMD(MulSIMD(Pow_FixedPoint_Exponent_SIMD(RandSIMD(randomContext),int(m_flStartTime_exp*4)),ReplicateX4(m_flStartTime_max-m_flStartTime_min)),ReplicateX4(m_flStartTime_min));
                const fltx4 end=AddSIMD(MulSIMD(Pow_FixedPoint_Exponent_SIMD(RandSIMD(randomContext),int(m_flEndTime_exp*4)),ReplicateX4(m_flEndTime_max-m_flEndTime_min)),ReplicateX4(m_flEndTime_min));
                rotationWeight=SubSIMD(one,MaxSIMD(zero,MinSIMD(one,PositionLockDivide(SubSIMD(age,start),SubSIMD(end,start)))));
                bool any=false;
                for(int lane=0;lane<4;++lane)any|=SubFloat(rotationWeight,lane)>0;
                if(!any)continue;
                translation.x=MulSIMD(translation.x,rotationWeight);
                translation.y=MulSIMD(translation.y,rotationWeight);
                translation.z=MulSIMD(translation.z,rotationWeight);
            }
            if(m_flRange!=0)
            {
                const fltx4 x=SubSIMD(AddSIMD(position->x,translation.x),ReplicateX4(center.x));
                const fltx4 y=SubSIMD(AddSIMD(position->y,translation.y),ReplicateX4(center.y));
                const fltx4 z=SubSIMD(AddSIMD(position->z,translation.z),ReplicateX4(center.z));
                const fltx4 distance=SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(y,y),MulSIMD(x,x)),MulSIMD(z,z)));
                const fltx4 fraction=MinSIMD(one,MulSIMD(distance,inverseRange));
                const fltx4 biased=PositionLockDivide(fraction,AddSIMD(MulSIMD(SubSIMD(one,fraction),bias),one));
                const fltx4 weight=SubSIMD(one,biased);
                translation.x=MulSIMD(translation.x,weight);
                translation.y=MulSIMD(translation.y,weight);
                translation.z=MulSIMD(translation.z,weight);
                // Native rotation blends use 1 - biased * weight, not weight * (1 - biased).
                rotationWeight=SubSIMD(one,MulSIMD(biased,rotationWeight));
            }
            if(m_bLockRot)
            {
                rotationWeight=MulSIMD(rotationWeight,birth);
                FourVectors transformed=*position,oldTransformed=*previous;
                transformed.TransformBy(change);oldTransformed.TransformBy(change);
                position->x=AddSIMD(MulSIMD(SubSIMD(transformed.x,position->x),rotationWeight),position->x);
                position->y=AddSIMD(MulSIMD(SubSIMD(transformed.y,position->y),rotationWeight),position->y);
                position->z=AddSIMD(MulSIMD(SubSIMD(transformed.z,position->z),rotationWeight),position->z);
                previous->x=AddSIMD(MulSIMD(SubSIMD(oldTransformed.x,previous->x),rotationWeight),previous->x);
                previous->y=AddSIMD(MulSIMD(SubSIMD(oldTransformed.y,previous->y),rotationWeight),previous->y);
                previous->z=AddSIMD(MulSIMD(SubSIMD(oldTransformed.z,previous->z),rotationWeight),previous->z);
            }
            else
            {
                position->x=AddSIMD(position->x,translation.x);position->y=AddSIMD(translation.y,position->y);position->z=AddSIMD(translation.z,position->z);
                previous->x=AddSIMD(translation.x,previous->x);previous->y=AddSIMD(translation.y,previous->y);previous->z=AddSIMD(translation.z,previous->z);
            }
        }
        context.previousPosition=center;context.previousTransform=current;
        ReleaseSIMDRandContext(randomContext);
    }
};
static_assert(sizeof(C_OP_PositionLock)==136,"Native Windows x86 position-lock layout");
DEFINE_PARTICLE_OPERATOR(C_OP_PositionLock,"Movement Lock to Control Point",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_PositionLock)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("start_fadeout_min","1",float,m_flStartTime_min)
    DMXELEMENT_UNPACK_FIELD("start_fadeout_max","1",float,m_flStartTime_max)
    DMXELEMENT_UNPACK_FIELD("start_fadeout_exponent","1",float,m_flStartTime_exp)
    DMXELEMENT_UNPACK_FIELD("end_fadeout_min","1",float,m_flEndTime_min)
    DMXELEMENT_UNPACK_FIELD("end_fadeout_max","1",float,m_flEndTime_max)
    DMXELEMENT_UNPACK_FIELD("end_fadeout_exponent","1",float,m_flEndTime_exp)
    DMXELEMENT_UNPACK_FIELD("distance fade range","0",float,m_flRange)
    DMXELEMENT_UNPACK_FIELD("lock rotation","0",bool,m_bLockRot)
END_PARTICLE_OPERATOR_UNPACK(C_OP_PositionLock)

void RegisterParticlePositionLockOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_PositionLockFactory);}


class C_OP_LockToBone final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_LockToBone);
    int m_nControlPointNumber;
    float m_flLifeTimeFadeStart,m_flLifeTimeFadeEnd;
    char m_HitboxSetName[128];
public:
    uint32 GetWrittenAttributes() const override {return 5;}
    uint32 GetReadAttributes() const override {return 0xc105;}
    uint64 GetReadControlPointMask() const override
    {const unsigned cp=unsigned(m_nControlPointNumber)&255u;return cp<64?uint64(1)<<cp:0;}
    void InitParams(CParticleSystemDefinition *) override {m_nControlPointNumber=clamp(m_nControlPointNumber,0,63);}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        p->UpdateHitBoxInfo(m_nControlPointNumber,m_HitboxSetName);
        const auto &history=p->ControlPointHitBox(m_nControlPointNumber);
        if(!history.CurAndPrevValid())return;
        const float end=m_flLifeTimeFadeEnd<=0?1e20f:m_flLifeTimeFadeEnd;
        const float inverseFade=m_flLifeTimeFadeStart<m_flLifeTimeFadeEnd?
            float(1.0/double(m_flLifeTimeFadeEnd-m_flLifeTimeFadeStart)):0.f;
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float elapsed=p->m_flCurTime-*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            const float birth=(1.f/p->m_flDt)*(elapsed<p->m_flDt?elapsed:p->m_flDt);
            const int index=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_HITBOX_INDEX,i);
            if(!(elapsed<end)||index<0||index>=history.m_nNumHitBoxes||index>=history.m_nNumPrevHitBoxes)continue;
            const float *relative=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ,i);
            const auto &box=history.m_pHitBoxes[index];const auto &oldBox=history.m_pPrevBoxes[index];
            Vector local,oldLocal,current,previous;
            for(int axis=0;axis<3;++axis)
            {
                local[axis]=(box.m_vecBoxMaxes[axis]-box.m_vecBoxMins[axis])*relative[axis*4]+box.m_vecBoxMins[axis];
                oldLocal[axis]=(oldBox.m_vecBoxMaxes[axis]-oldBox.m_vecBoxMins[axis])*relative[axis*4]+oldBox.m_vecBoxMins[axis];
            }
            VectorTransform(local,box.m_Transform,current);VectorTransform(oldLocal,oldBox.m_Transform,previous);
            Vector movement=(current-previous)*birth;
            // The native kernel applies strength only after the fade-start boundary.
            if(m_flLifeTimeFadeStart<elapsed)movement*=(1.f-(elapsed-m_flLifeTimeFadeStart)*inverseFade)*strength;
            float *position=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,i);
            float *oldPosition=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            for(int axis=0;axis<3;++axis){position[axis*4]+=movement[axis];oldPosition[axis*4]+=movement[axis];}
        }
    }
};
static_assert(sizeof(C_OP_LockToBone)==228,"Native Windows x86 bone-lock layout");
DEFINE_PARTICLE_OPERATOR(C_OP_LockToBone,"Movement Lock to Bone",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_LockToBone)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("lifetime fade start","0",float,m_flLifeTimeFadeStart)
    DMXELEMENT_UNPACK_FIELD("lifetime fade end","0",float,m_flLifeTimeFadeEnd)
    DMXELEMENT_UNPACK_FIELD_STRING("hitbox set","effects",m_HitboxSetName)
END_PARTICLE_OPERATOR_UNPACK(C_OP_LockToBone)

void RegisterParticleBoneLockOperator(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_LockToBoneFactory);}

class C_OP_SetControlPointToPlayer final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_SetControlPointToPlayer);
    int m_nCP1;
    Vector m_vecCP1Pos;
    bool m_bOrientToEyes;
public:
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 0x400;}
    bool ShouldRunBeforeEmitters() const override {return true;}
    void InitParams(CParticleSystemDefinition *) override {m_nCP1=clamp(m_nCP1,0,63);}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        auto *query=g_pParticleSystemMgr->Query();
        p->SetControlPoint(m_nCP1,query->GetLocalPlayerPos()+m_vecCP1Pos);
        Vector forward,right,up;query->GetLocalPlayerEyeVectors(&forward,&right,&up);
        if(!m_bOrientToEyes&&double(fabsf(forward.z-1.f))>.001)
        {
            forward.z=0;VectorNormalize(forward);
            right.Init(forward.y,-forward.x,0);up.Init(0,0,1);
        }
        p->SetControlPointOrientation(m_nCP1,forward,right,up);
    }
};
static_assert(sizeof(C_OP_SetControlPointToPlayer)==108,"Native Windows x86 CP placement layout");
DEFINE_PARTICLE_OPERATOR(C_OP_SetControlPointToPlayer,"Set Control Point To Player",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_SetControlPointToPlayer)
    DMXELEMENT_UNPACK_FIELD("Control Point Number","1",int,m_nCP1)
    DMXELEMENT_UNPACK_FIELD("Control Point Offset","0 0 0",Vector,m_vecCP1Pos)
    DMXELEMENT_UNPACK_FIELD("Use Eye Orientation","0",bool,m_bOrientToEyes)
END_PARTICLE_OPERATOR_UNPACK(C_OP_SetControlPointToPlayer)
class C_OP_SetControlPointToCenter final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_SetControlPointToCenter);
    int m_nCP1;
    Vector m_vecCP1Pos;
public:
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 0x400;}
    bool ShouldRunBeforeEmitters() const override {return true;}
    void InitParams(CParticleSystemDefinition *) override {m_nCP1=clamp(m_nCP1,0,63);}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        Vector minimum,maximum;p->GetBounds(&minimum,&maximum);
        p->SetControlPoint(m_nCP1,m_vecCP1Pos+(maximum+minimum)*.5f);
    }
};
static_assert(sizeof(C_OP_SetControlPointToCenter)==104,"Native Windows x86 CP placement layout");
DEFINE_PARTICLE_OPERATOR(C_OP_SetControlPointToCenter,"Set Control Point To Particles' Center",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_SetControlPointToCenter)
    DMXELEMENT_UNPACK_FIELD("Control Point Number to Set","1",int,m_nCP1)
    DMXELEMENT_UNPACK_FIELD("Center Offset","0 0 0",Vector,m_vecCP1Pos)
END_PARTICLE_OPERATOR_UNPACK(C_OP_SetControlPointToCenter)

void RegisterParticleCPPlacementOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_SetControlPointToPlayerFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_SetControlPointToCenterFactory);
}


class C_OP_SetCPOrientationToDirection final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_SetCPOrientationToDirection);
    int m_nInputControlPoint;
    int m_nOutputControlPoint;
public:
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    uint64 GetReadControlPointMask() const override
    {
        const unsigned a=unsigned(m_nInputControlPoint)&255u,b=unsigned(m_nOutputControlPoint)&255u;
        return (a<64?uint64(1)<<a:0)|(b<64?uint64(1)<<b:0);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        const Vector current=p->GetControlPointAtCurrentTime(m_nInputControlPoint);
        Vector previous;p->GetControlPointAtPrevTime(m_nInputControlPoint,&previous);
        Vector forward=current-previous,right,up;
        VectorNormalize(forward);VectorVectors(forward,right,up);
        p->SetControlPointOrientation(m_nOutputControlPoint,forward,right,up);
    }
};
static_assert(sizeof(C_OP_SetCPOrientationToDirection)==96,"Native Windows x86 CP direction layout");
DEFINE_PARTICLE_OPERATOR(C_OP_SetCPOrientationToDirection,"Set CP Orientation to CP Direction",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_SetCPOrientationToDirection)
    DMXELEMENT_UNPACK_FIELD("input control point","0",int,m_nInputControlPoint)
    DMXELEMENT_UNPACK_FIELD("output control point","0",int,m_nOutputControlPoint)
END_PARTICLE_OPERATOR_UNPACK(C_OP_SetCPOrientationToDirection)

class C_OP_SetControlPointRotation final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_SetControlPointRotation);
    Vector m_vecRotAxis;
    float m_flRotRate;
    int m_nCP;
    int m_nLocalCP;
public:
    uint32 GetWrittenAttributes() const override {return 0;}
    uint32 GetReadAttributes() const override {return 0;}
    bool ShouldRunBeforeEmitters() const override {return true;}
    uint64 GetReadControlPointMask() const override
    {
        const unsigned a=unsigned(m_nCP)&255u,b=unsigned(m_nLocalCP)&255u;
        return (a<64?uint64(1)<<a:0)|(m_nLocalCP!=-1&&b<64?uint64(1)<<b:0);
    }
    void InitParams(CParticleSystemDefinition *) override {VectorNormalize(m_vecRotAxis);}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        Vector axis=m_vecRotAxis;
        matrix3x4_t local,current,rotation;
        if(m_nLocalCP>=0)
        {
            p->GetControlPointTransformAtCurrentTime(m_nLocalCP,&local);
            VectorRotate(m_vecRotAxis,local,axis);
        }
        p->GetControlPointTransformAtCurrentTime(m_nCP,&current);
        MatrixBuildRotationAboutAxis(axis,m_flRotRate*p->m_flDt,rotation);
        ConcatTransforms(current,rotation,current);
        // Preserve the native quaternion round-trip before extracting the basis.
        Quaternion q;MatrixQuaternion(current,q);QuaternionMatrix(q,local);
        Vector forward,right,up;MatrixVectors(local,&forward,&right,&up);
        p->SetControlPointOrientation(m_nCP,forward,right,up);
    }
};
static_assert(sizeof(C_OP_SetControlPointRotation)==112,"Native Windows x86 CP rotation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_SetControlPointRotation,"Set Control Point Rotation",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_SetControlPointRotation)
    DMXELEMENT_UNPACK_FIELD("Rotation Axis","0 0 1",Vector,m_vecRotAxis)
    DMXELEMENT_UNPACK_FIELD("Rotation Rate","180",float,m_flRotRate)
    DMXELEMENT_UNPACK_FIELD("Control Point","0",int,m_nCP)
    DMXELEMENT_UNPACK_FIELD("Local Space Control Point","-1",int,m_nLocalCP)
END_PARTICLE_OPERATOR_UNPACK(C_OP_SetControlPointRotation)

void RegisterParticleCPOrientationOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_SetCPOrientationToDirectionFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_SetControlPointRotationFactory);
}
