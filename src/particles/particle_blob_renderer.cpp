#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "particle_render_data.h"
#include "blobulator/iblob_renderer.h"

struct BlobParticleContext
{
    CParticleVisibilityData visibility;
    int queryHandle;
};
static_assert(sizeof(BlobParticleContext)==16,"Native blob context layout");
class C_OP_RenderBlobs final : public CParticleRenderOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderBlobs);
public:
    uint32 GetReadAttributes() const override { return 1; }
    uint32 GetWrittenAttributes() const override { return 0; }
    bool IsBatchable() const override { return false; }
    uint64 GetReadControlPointMask() const override
    {
        if(VisibilityInputs.m_nCPin<0)return 0;
        const unsigned shift=unsigned(VisibilityInputs.m_nCPin)&255u;
        return shift<64?(uint64(1)<<shift):0;
    }
    size_t GetRequiredContextBytes() const override { return sizeof(BlobParticleContext); }
    void InitializeContextData(CParticleCollection *,void *data) const override
    {
        static_cast<BlobParticleContext *>(data)->visibility.m_bUseVisibility=
            VisibilityInputs.m_nCPin>=0||VisibilityInputs.m_flRadiusScaleFOVBase>0;
    }
    void Render(IMatRenderContext *context,CParticleCollection *particles,const Vector4D &,void *data,int viewID) const override
    {
        auto &state=*static_cast<BlobParticleContext *>(data);
        if(state.visibility.m_bUseVisibility)
            SetupParticleVisibility(particles,&state.visibility,VisibilityInputs,&state.queryHandle,context);
        IMaterial *material=particles->m_pDef->GetMaterial();int count;
        const ParticleRenderData_t *end=particles->GetRenderList(context,false,&count,&state.visibility);
        Vector minimum,maximum;particles->GetBounds(&minimum,&maximum);
        g_pParticleSystemMgr->Query()->SetUpLightingEnvironment((maximum+minimum)*.5f);
        Blobulator::ImpParticleList blobs;blobs.SetCount(count);
        for(int i=0;i<count;++i)
        {
            const float *position=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,(--end)->m_nIndex);
            blobs[i].center[0]=position[0];blobs[i].center[1]=position[4];blobs[i].center[2]=position[8];
            blobs[i].center[3]=1.0f;blobs[i].scale=1.0f;
        }
        const Blobulator::BlobRenderInfo_t info={m_cubeWidth,m_cutoffRadius,m_renderRadius,viewID==0?1.0f:1.6f,viewID};
        Blobulator::RenderBlob(true,context,material,info,nullptr,0,blobs.Base(),count);
    }
    float m_cubeWidth;
    float m_cutoffRadius;
    float m_renderRadius;
};
DEFINE_PARTICLE_OPERATOR(C_OP_RenderBlobs,"render_blobs",OPERATOR_SINGLETON);
BEGIN_PARTICLE_RENDER_OPERATOR_UNPACK(C_OP_RenderBlobs)
    DMXELEMENT_UNPACK_FIELD("cube_width","1.0f",float,m_cubeWidth)
    DMXELEMENT_UNPACK_FIELD("cutoff_radius","3.3f",float,m_cutoffRadius)
    DMXELEMENT_UNPACK_FIELD("render_radius","1.3f",float,m_renderRadius)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderBlobs)
void RegisterParticleBlobRenderer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderBlobsFactory); }
