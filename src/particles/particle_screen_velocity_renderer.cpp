#include <cmath>
#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "particle_render_data.h"

struct ScreenVelocityContext
{
    CParticleVisibilityData visibility;
    int queryHandle;
};
static_assert(sizeof(ScreenVelocityContext)==16,"Native renderer context layout");

class C_OP_RenderScreenVelocityRotate final : public CParticleRenderOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderScreenVelocityRotate);
public:
    uint32 GetReadAttributes() const override { return 0x15; }
    uint32 GetWrittenAttributes() const override { return 0x10; }
    uint64 GetReadControlPointMask() const override
    {
        if(VisibilityInputs.m_nCPin<0)return 0;
        const unsigned shift=unsigned(VisibilityInputs.m_nCPin)&255u;
        return shift<64?(uint64(1)<<shift):0;
    }
    size_t GetRequiredContextBytes() const override { return sizeof(ScreenVelocityContext); }
    void InitializeContextData(CParticleCollection *,void *data) const override
    {
        // The native initializer only writes this flag; query history is retained.
        static_cast<ScreenVelocityContext *>(data)->visibility.m_bUseVisibility=
            VisibilityInputs.m_nCPin>=0 || VisibilityInputs.m_flRadiusScaleFOVBase>0;
    }
    void Render(IMatRenderContext *context,CParticleCollection *particles,
        const Vector4D &,void *data,int) const override
    {
        auto &state=*static_cast<ScreenVelocityContext *>(data);
        if(state.visibility.m_bUseVisibility)
            SetupParticleVisibility(particles,&state.visibility,VisibilityInputs,&state.queryHandle,context);
        matrix3x4_t view;context->GetMatrix(MATERIAL_VIEW,&view);
        int count;const ParticleRenderData_t *end=particles->GetRenderList(context,false,&count,&state.visibility);
        const float forward=float(double(m_flForwardDegrees)*0.017453292519943295);
        while(count-- >0)
        {
            const int index=(--end)->m_nIndex;
            const float *current=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,index);
            const float *previous=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,index);
            const float x=((view[0][1]*current[4]+view[0][0]*current[0])+view[0][2]*current[8])+view[0][3];
            const float y=((view[1][1]*current[4]+view[1][0]*current[0])+view[1][2]*current[8])+view[1][3];
            // Native checks only the transformed current X component.
            if(!std::isfinite(x))continue;
            const float previousX=((view[0][0]*previous[0]+view[0][1]*previous[4])+view[0][2]*previous[8])+view[0][3];
            const float previousY=((view[1][0]*previous[0]+view[1][1]*previous[4])+view[1][2]*previous[8])+view[1][3];
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_ROTATION,index)=
                float(std::atan2(double(y-previousY),double(x-previousX)))+forward;
        }
    }
    float m_flRotateRateDegrees;
    float m_flForwardDegrees;
};
DEFINE_PARTICLE_OPERATOR(C_OP_RenderScreenVelocityRotate,"render_screen_velocity_rotate",OPERATOR_SINGLETON);
BEGIN_PARTICLE_RENDER_OPERATOR_UNPACK(C_OP_RenderScreenVelocityRotate)
    DMXELEMENT_UNPACK_FIELD("rotate_rate(dps)","0.0f",float,m_flRotateRateDegrees)
    DMXELEMENT_UNPACK_FIELD("forward_angle","-90.0f",float,m_flForwardDegrees)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderScreenVelocityRotate)

void RegisterParticleScreenVelocityRenderer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderScreenVelocityRotateFactory); }
