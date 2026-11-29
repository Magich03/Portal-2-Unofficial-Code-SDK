#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "tier2/renderutils.h"

class C_OP_PlaneCull final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_PlaneCull);
    int m_nPlaneControlPoint;
    Vector m_vecPlaneDirection;
    float m_flPlaneOffset;
public:
    uint32 GetReadAttributes() const override { return 1; }
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    uint64 GetReadControlPointMask() const override
    { const unsigned shift=static_cast<unsigned>(m_nPlaneControlPoint)&255;return shift<64?uint64(1)<<shift:0; }
    void Operate(CParticleCollection *particles,float,void *) const override
    {
        fltx4 nx=ReplicateX4(m_vecPlaneDirection.x),ny=ReplicateX4(m_vecPlaneDirection.y),nz=ReplicateX4(m_vecPlaneDirection.z);
        const fltx4 squared=AddSIMD(AddSIMD(MulSIMD(ny,ny),MulSIMD(nx,nx)),MulSIMD(nz,nz));
        const fltx4 estimate=ReciprocalSqrtEstSIMD(squared);
        const fltx4 inverse=MulSIMD(MulSIMD(SubSIMD(ReplicateX4(3),
            MulSIMD(MulSIMD(estimate,estimate),squared)),estimate),ReplicateX4(0.5f));
        nx=MulSIMD(inverse,nx);ny=MulSIMD(ny,inverse);nz=MulSIMD(nz,inverse);
        const Vector &point=particles->GetControlPointAtCurrentTime(m_nPlaneControlPoint);
        const fltx4 offset=ReplicateX4(m_flPlaneOffset);
        const fltx4 px=SubSIMD(ReplicateX4(point.x),MulSIMD(nx,offset));
        const fltx4 py=SubSIMD(ReplicateX4(point.y),MulSIMD(ny,offset));
        const fltx4 pz=SubSIMD(ReplicateX4(point.z),MulSIMD(nz,offset));
        size_t stride;const FourVectors *position=particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ,&stride);
        for(int block=0;block<particles->m_nPaddedActiveParticles;++block,position+=stride)
        {
            const fltx4 distance=AddSIMD(AddSIMD(MulSIMD(SubSIMD(position->y,py),ny),
                MulSIMD(SubSIMD(position->x,px),nx)),MulSIMD(SubSIMD(position->z,pz),nz));
            // Native tests sign bits, not an ordered less-than comparison.
            const int mask=TestSignSIMD(distance);
            for(int lane=0;lane<4;++lane)if(mask&(1<<lane))particles->KillParticle(block*4+lane);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_PlaneCull,"Cull when crossing plane",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_PlaneCull)
    DMXELEMENT_UNPACK_FIELD("Control Point for point on plane","0",int,m_nPlaneControlPoint)
    DMXELEMENT_UNPACK_FIELD("Cull plane offset","0",float,m_flPlaneOffset)
    DMXELEMENT_UNPACK_FIELD("Plane Normal","0 0 1",Vector,m_vecPlaneDirection)
END_PARTICLE_OPERATOR_UNPACK(C_OP_PlaneCull)

void RegisterParticlePlaneCullOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_PlaneCullFactory); }

class C_OP_DistanceCull final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_DistanceCull);
    int m_nControlPoint;
    Vector m_vecPointOffset;
    float m_flDistance;
    bool m_bCullInside;
public:
    uint32 GetReadAttributes() const override { return 1; }
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetFilter() const override { return FILTER_LIFE_DURATION_MASK; }
    uint64 GetReadControlPointMask() const override
    { const unsigned shift=static_cast<unsigned>(m_nControlPoint)&255;return shift<64?uint64(1)<<shift:0; }
    void Operate(CParticleCollection *particles,float,void *) const override
    {
        const Vector &point=particles->GetControlPointAtCurrentTime(m_nControlPoint);
        const fltx4 cx=ReplicateX4(m_vecPointOffset.x+point.x),cy=ReplicateX4(m_vecPointOffset.y+point.y),cz=ReplicateX4(m_vecPointOffset.z+point.z);
        const fltx4 radius=ReplicateX4(m_flDistance);
        size_t stride;const FourVectors *position=particles->Get4VAttributePtr(PARTICLE_ATTRIBUTE_XYZ,&stride);
        for(int block=0;block<particles->m_nPaddedActiveParticles;++block,position+=stride)
        {
            const fltx4 x=SubSIMD(position->x,cx),y=SubSIMD(position->y,cy),z=SubSIMD(position->z,cz);
            const fltx4 distance=SqrtSIMD(AddSIMD(AddSIMD(MulSIMD(y,y),MulSIMD(x,x)),MulSIMD(z,z)));
            const int mask=TestSignSIMD(m_bCullInside?CmpLtSIMD(distance,radius):CmpLtSIMD(radius,distance));
            for(int lane=0;lane<4;++lane)if(mask&(1<<lane))particles->KillParticle(block*4+lane);
        }
    }
    void Render(CParticleCollection *particles) const override
    {
        const Vector center=particles->GetControlPointAtCurrentTime(m_nControlPoint)+m_vecPointOffset;
        RenderWireframeSphere(center,m_flDistance,16,8,Color(255,255,255,255),false);
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_DistanceCull,"Cull when crossing sphere",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceCull)
    DMXELEMENT_UNPACK_FIELD("Control Point","0",int,m_nControlPoint)
    DMXELEMENT_UNPACK_FIELD("Cull Distance","0",float,m_flDistance)
    DMXELEMENT_UNPACK_FIELD("Control Point offset","0 0 0",Vector,m_vecPointOffset)
    DMXELEMENT_UNPACK_FIELD("Cull inside instead of outside","0",bool,m_bCullInside)
END_PARTICLE_OPERATOR_UNPACK(C_OP_DistanceCull)

void RegisterParticleDistanceCullOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_DistanceCullFactory); }

class C_OP_ModelCull final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ModelCull);
    int m_nControlPointNumber;
    bool m_bBoundBox;
    bool m_bCullOutside;
    char m_HitboxSetName[128];
public:
    uint32 GetReadAttributes() const override { return 1; }
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetFilter() const override { return FILTER_POSITION_AND_VELOCITY_MASK | FILTER_LIFE_DURATION_MASK; }
    void InitParams(CParticleSystemDefinition *) override
    { m_nControlPointNumber=clamp(m_nControlPointNumber,0,63); }
    void Operate(CParticleCollection *particles,float,void *) const override
    {
        if (!particles->ControlPoint(m_nControlPointNumber).m_pObject) return;
        particles->UpdateHitBoxInfo(m_nControlPointNumber,m_HitboxSetName);
        if (!particles->ControlPointHitBox(m_nControlPointNumber).CurAndPrevValid()) return;
        for (int i=0;i<particles->m_nActiveParticles;++i)
        {
            const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
            const bool inside=g_pParticleSystemMgr->Query()->IsPointInControllingObjectHitBox(
                particles,m_nControlPointNumber,Vector(p[0],p[4],p[8]),m_bBoundBox);
            if (inside!=m_bCullOutside) particles->KillParticle(i);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_ModelCull,"Cull relative to model",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ModelCull)
    DMXELEMENT_UNPACK_FIELD("control_point_number","0",int,m_nControlPointNumber)
    DMXELEMENT_UNPACK_FIELD("use only bounding box","0",bool,m_bBoundBox)
    DMXELEMENT_UNPACK_FIELD("cull outside instead of inside","0",bool,m_bCullOutside)
    DMXELEMENT_UNPACK_FIELD_STRING("hitbox set","effects",m_HitboxSetName)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ModelCull)

void RegisterParticleModelCullOperator(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_ModelCullFactory); }
