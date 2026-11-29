#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "materialsystem/imesh.h"
#include "mathlib/vmatrix.h"

class C_OP_RenderProjected final : public CParticleRenderOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderProjected);
public:
    uint32 GetReadAttributes() const override { return 0x108d9; }
    uint32 GetWrittenAttributes() const override { return 0; }
    size_t GetRequiredContextBytes() const override { return sizeof(void *); }
    void InitializeContextData(CParticleCollection *,void *context) const override
    { *static_cast<void **>(context)=nullptr; }
    void PostSimulate(CParticleCollection *particles,void *context) const override
    {
        IMaterial *material=particles->m_pDef->GetMaterial();
        void *&projection=*static_cast<void **>(context);
        if(particles->m_nActiveParticles<1){projection=nullptr;return;}
        const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,0);
        const float *color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,0);
        Vector position(p[0],p[4],p[8]);
        int id;memcpy(&id,particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,0),sizeof(id));
        const float alpha=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,0)*
            *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,0);
        // Native reads adjacent tint lanes, rather than vector component strides.
        g_pParticleSystemMgr->Query()->UpdateProjectedTexture(id,material,position,
            *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,0),
            *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ROTATION,0),
            color[0],color[1],color[2],alpha,projection);
    }
    void Render(IMatRenderContext *context,CParticleCollection *particles,
        const Vector4D &modulation,void *,int) const override
    {
        if(!g_pParticleSystemMgr->Query()->IsEditor())return;
        context->Bind(particles->m_pDef->GetMaterial(),nullptr);
        if(particles->m_nActiveParticles<=0)return;
        const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,0);
        const float *color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,0);
        FlashlightState_t state;
        // The editor path also reads adjacent position lanes in the native binary.
        state.m_vecLightOrigin.Init(p[0],p[1],p[2]);
        const float alpha=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,0)*
            *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,0);
        for(int i=0;i<3;++i)state.m_Color[i]=color[i]*alpha;
        state.m_Color[3]=0;
        state.m_flProjectionSize=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,0);
        state.m_flProjectionRotation=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ROTATION,0);
        // Native passes an uninitialized matrix. Supply deterministic editor state.
        VMatrix worldToTexture;worldToTexture.Identity();
        context->SetFlashlightState(state,worldToTexture);
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_QUADS,1);
        builder.Position3f(-1000,-1000,0);builder.AdvanceVertex();
        builder.Position3f(1000,-1000,0);builder.AdvanceVertex();
        builder.Position3f(1000,1000,0);builder.AdvanceVertex();
        builder.Position3f(-1000,1000,0);builder.AdvanceVertex();
        builder.End();mesh->DrawModulated(modulation,-1,0);
    }
};
DEFINE_PARTICLE_OPERATOR(C_OP_RenderProjected,"Render projected",OPERATOR_SINGLETON);
BEGIN_PARTICLE_RENDER_OPERATOR_UNPACK(C_OP_RenderProjected)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderProjected)

void RegisterParticleProjectedRenderer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderProjectedFactory); }
