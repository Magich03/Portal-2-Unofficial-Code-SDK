#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "tier2/renderutils.h"

class C_INIT_PositionOffset final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_PositionOffset);
    Vector m_OffsetMin;
    Vector m_OffsetMax;
    int m_nControlPointNumber;
    bool m_bLocalCoords;
    bool m_bProportional;
public:
    uint32 GetWrittenAttributes() const override { return 5; }
    uint32 GetReadAttributes() const override { return 0x10d; }
    uint64 GetReadControlPointMask() const override { return uint64(1)<<m_nControlPointNumber; }
    bool InitMultipleOverride() override { return true; }
    void InitParams(CParticleSystemDefinition *) override
    { m_nControlPointNumber=clamp(m_nControlPointNumber,0,63); }
    void Render(CParticleCollection *particles) const override
    {
        Vector low=m_OffsetMin,high=m_OffsetMax,origin(0,0,0);
        if(m_bLocalCoords)
        {
            matrix3x4_t transform;
            particles->GetControlPointTransformAtTime(m_nControlPointNumber,particles->m_flCurTime,&transform);
            VectorRotate(m_OffsetMin,transform,low);
            VectorRotate(m_OffsetMax,transform,high);
        }
        else
            particles->GetControlPointAtTime(m_nControlPointNumber,particles->m_flCurTime,&origin);
        // Native preview rotates the bounds without translation in local mode;
        // proportional radius affects initialization, not this editor display.
        RenderWireframeBox(origin,QAngle(0,0,0),low,high,Color(192,192,0,255),false);
    }
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
        {
            Vector low=m_OffsetMin,high=m_OffsetMax,offset;
            if(m_bProportional)
            {
                const float radius=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,i);
                low*=radius;high*=radius;
            }
            particles->RandomVector(low,high,&offset);
            if(m_bLocalCoords)
            {
                matrix3x4_t transform;
                particles->GetControlPointTransformAtTime(m_nControlPointNumber,
                    *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i),&transform);
                Vector rotated;VectorRotate(offset,transform,rotated);offset=rotated;
            }
            float *position=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,i);
            float *previous=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
            for(int axis=0;axis<3;++axis)
            {position[axis*4]+=offset[axis];previous[axis*4]+=offset[axis];}
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_PositionOffset,"Position Modify Offset Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_PositionOffset)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("offset min","0 0 0",Vector,m_OffsetMin)
    DMXELEMENT_UNPACK_FIELD("offset max","0 0 0",Vector,m_OffsetMax)
    DMXELEMENT_UNPACK_FIELD("offset in local space 0/1","0",bool,m_bLocalCoords)
    DMXELEMENT_UNPACK_FIELD("offset proportional to radius 0/1","0",bool,m_bProportional)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_PositionOffset)

void RegisterParticlePositionOffsetInitializer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_PositionOffsetFactory); }

class C_INIT_ModelCull final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_ModelCull);
    int m_nControlPointNumber;
    bool m_bBoundBox;
    bool m_bCullOutside;
    char m_HitboxSetName[128];
public:
    uint32 GetReadAttributes() const override { return 1; }
    // Native metadata declares XYZ, although rejection writes life duration.
    uint32 GetWrittenAttributes() const override { return 1; }
    uint64 GetReadControlPointMask() const override { return uint64(1)<<m_nControlPointNumber; }
    bool InitMultipleOverride() override { return true; }
    void InitParams(CParticleSystemDefinition *) override
    { m_nControlPointNumber=clamp(m_nControlPointNumber,0,63); }
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        particles->UpdateHitBoxInfo(m_nControlPointNumber,m_HitboxSetName);
        if (!particles->ControlPointHitBox(m_nControlPointNumber).CurAndPrevValid()) return;
        for (int i=first;i<first+count;++i)
        {
            const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
            const bool inside=g_pParticleSystemMgr->Query()->IsPointInControllingObjectHitBox(
                particles,m_nControlPointNumber,Vector(p[0],p[4],p[8]),m_bBoundBox);
            if (inside!=m_bCullOutside)
                *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)=-1.0f;
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_ModelCull,"Cull relative to model",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_ModelCull)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("use only bounding box","0",bool,m_bBoundBox)
    DMXELEMENT_UNPACK_FIELD("cull outside instead of inside","0",bool,m_bCullOutside)
    DMXELEMENT_UNPACK_FIELD_STRING("hitbox set","effects",m_HitboxSetName)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_ModelCull)

void RegisterParticleModelCullInitializer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_ModelCullFactory); }

class C_INIT_CreateWithinBox final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_CreateWithinBox);
    Vector m_vecMin,m_vecMax;
    int m_nControlPointNumber;
    bool m_bLocalSpace;
public:
    uint32 GetWrittenAttributes() const override {return 5;}
    uint32 GetReadAttributes() const override {return 0x100;}
    uint64 GetReadControlPointMask() const override
    {const unsigned shift=unsigned(m_nControlPointNumber)&255u;return shift<64?uint64(1)<<shift:0;}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int writeMask,void *) const override
    {
        const int point=clamp(m_nControlPointNumber,0,63);
        for(int i=first;i<first+count;++i)
        {
            Vector position;particles->RandomVector(m_vecMin,m_vecMax,&position);
            const float time=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i);
            if(m_bLocalSpace)
            {
                matrix3x4_t transform;particles->GetControlPointTransformAtTime(m_nControlPointNumber,time,&transform);
                Vector rotated;VectorRotate(position,transform,rotated);position=rotated;
            }
            else
            {
                Vector origin;particles->GetControlPointAtTime(point,time,&origin);position+=origin;
            }
            float *current=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,i);
            for(int axis=0;axis<3;++axis)current[axis*4]=position[axis];
            if(writeMask & PARTICLE_ATTRIBUTE_PREV_XYZ_MASK)
            {
                float *previous=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
                if(previous)for(int axis=0;axis<3;++axis)previous[axis*4]=position[axis];
            }
        }
    }
    void Render(CParticleCollection *particles) const override
    {
        Vector origin;particles->GetControlPointAtTime(m_nControlPointNumber,particles->m_flCurTime,&origin);
        RenderWireframeBox(origin,QAngle(0,0,0),m_vecMin,m_vecMax,Color(192,192,0,255),false);
    }
};
static_assert(sizeof(C_INIT_CreateWithinBox)==124,"Native Windows x86 box initializer layout");
DEFINE_PARTICLE_OPERATOR(C_INIT_CreateWithinBox,"Position Within Box Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_CreateWithinBox)
    DMXELEMENT_UNPACK_FIELD("min","0 0 0",Vector,m_vecMin)
    DMXELEMENT_UNPACK_FIELD("max","0 0 0",Vector,m_vecMax)
    DMXELEMENT_UNPACK_FIELD("control point number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("use local space","0",bool,m_bLocalSpace)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_CreateWithinBox)
void RegisterParticleBoxInitializer(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_CreateWithinBoxFactory);}
