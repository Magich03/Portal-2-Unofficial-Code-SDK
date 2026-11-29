#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "interfaces/interfaces.h"
#include "particle_builtin_operators.h"
#include "particle_render_data.h"
#include "particle_rope_data.h"

class C_OP_RenderRope final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderRope);
public:
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0x100c9; }
    bool IsOrderImportant() const override { return true; }
    uint64 GetReadControlPointMask() const override { return RopeReadControlPointMask(Settings()); }
    size_t GetRequiredContextBytes() const override { return (size_t(m_nSubdivCount)+1)*sizeof(float); }
    void InitParams(CParticleSystemDefinition *) override
    {
        RopeMeshSettings settings=Settings();m_flTStep=NormalizeRopeSettings(settings);
        m_nSubdivCount=settings.subdivisions;m_flTexelSizeInUnits=settings.texelSize;
        m_bUsesCPScaling=RopeUsesControlPointScaling(settings);
    }
    void InitializeContextData(CParticleCollection *particles,void *data) const override
    { m_flTextureScale=InitializeRopeContext(Settings(),particles->m_pDef->GetMaterial(),static_cast<float *>(data)); }
    int GetParticlesToRender(CParticleCollection *particles,void *,int first,int vertices,int indices,int *usedVertices,int *usedIndices) const override
    { return ParticleRopeBatchSize(particles->m_nActiveParticles,first,m_nSubdivCount,vertices,indices,usedVertices,usedIndices); }
    void RenderUnsorted(CParticleCollection *particles,void *data,IMatRenderContext *context,CMeshBuilder &builder,int vertexOffset,int first,int count) const override
    { RenderRopeMesh(Settings(),particles,particles->m_pDef->GetMaterial(),context,builder,vertexOffset,first,count,*static_cast<float *>(data)); }
    void Render(IMatRenderContext *context,CParticleCollection *particles,const Vector4D &modulation,void *data,int view) const override
    {
        if(ShouldCullParticleSystem(m_cullData,particles,context,view))return;
        IMaterial *material=particles->m_pDef->GetMaterial();
        if(!material)return;
        if(material->IsSpriteCard())
        {
            CCachedParticleBatches *cache=SelectRopeCardCache(particles);
            CMatRenderContextPtr cardContext(g_pMaterialSystem);
            DrawRopeCardBatches(Settings(),particles,material,cardContext,modulation,cache);
        }
        else DrawRopeMesh(Settings(),particles,material,context,modulation,*static_cast<float *>(data));
    }
    int m_nSubdivCount,m_nScaleCP1,m_nScaleCP2;
    float m_flTexelSizeInUnits;
    mutable float m_flTextureScale;
    float m_flTextureScrollRate,m_flTextureOffset,m_flTStep;
    bool m_bScaleByControlPointDistance,m_bScaleScrollByControlPointDistance,m_bScaleOffsetByControlPointDistance,m_bUsesCPScaling;
    CullSystemByControlPointData_t m_cullData;
private:
    RopeMeshSettings Settings() const
    { return {m_nSubdivCount,m_flTextureScale,m_flTexelSizeInUnits,m_flTextureScrollRate,m_flTextureOffset,m_nScaleCP1,m_nScaleCP2,m_bScaleByControlPointDistance,m_bScaleScrollByControlPointDistance,m_bScaleOffsetByControlPointDistance}; }
};
static_assert(sizeof(C_OP_RenderRope)==132,"Native Windows x86 rope renderer layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RenderRope,"render_rope",OPERATOR_SINGLETON);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RenderRope)
    DMXELEMENT_UNPACK_FIELD("subdivision_count","3",int,m_nSubdivCount)
    DMXELEMENT_UNPACK_FIELD("texel_size","4.0f",float,m_flTexelSizeInUnits)
    DMXELEMENT_UNPACK_FIELD("texture_scroll_rate","0.0f",float,m_flTextureScrollRate)
    DMXELEMENT_UNPACK_FIELD("texture_offset","0.0f",float,m_flTextureOffset)
    DMXELEMENT_UNPACK_FIELD("scale CP start","-1",int,m_nScaleCP1)
    DMXELEMENT_UNPACK_FIELD("scale CP end","-1",int,m_nScaleCP2)
    DMXELEMENT_UNPACK_FIELD("scale texture by CP distance","0",bool,m_bScaleByControlPointDistance)
    DMXELEMENT_UNPACK_FIELD("scale scroll by CP distance","0",bool,m_bScaleScrollByControlPointDistance)
    DMXELEMENT_UNPACK_FIELD("scale offset by CP distance","0",bool,m_bScaleOffsetByControlPointDistance)
    DMXELEMENT_UNPACK_FIELD("cull system when CP normal faces away from camera","-1",int,m_cullData.m_nCullControlPoint)
    DMXELEMENT_UNPACK_FIELD("cull system starting at this recursion depth","-1",int,m_cullData.m_nViewRecursionDepthStart)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderRope)
void RegisterParticleRopeRenderer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderRopeFactory); }
