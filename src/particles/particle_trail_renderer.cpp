#include <vector>
#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include "particle_render_data.h"

struct TrailParticleContext
{
    CParticleVisibilityData visibility;
    int queryHandle;
};
static_assert(sizeof(TrailParticleContext)==16,"Native trail context");

class C_OP_RenderSpritesTrail final : public CParticleRenderOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderSpritesTrail);
public:
    uint32 GetReadAttributes() const override {return 0x7cd;}
    uint32 GetWrittenAttributes() const override {return 0;}
    uint64 GetReadControlPointMask() const override
    {
        if(VisibilityInputs.m_nCPin<0)return 0;
        const unsigned shift=unsigned(VisibilityInputs.m_nCPin)&255u;
        return shift<64?(uint64(1)<<shift):0;
    }
    size_t GetRequiredContextBytes() const override {return sizeof(TrailParticleContext);}
    void InitParams(CParticleSystemDefinition *definition) override {definition->SetMaxTailLength(m_flMaxLength);}
    void InitializeContextData(CParticleCollection *,void *data) const override
    {static_cast<TrailParticleContext *>(data)->visibility.m_bUseVisibility=VisibilityInputs.m_nCPin>=0||VisibilityInputs.m_flRadiusScaleFOVBase>0;}
    int GetParticlesToRender(CParticleCollection *particles,void *,int first,int vertices,int indices,int *usedVertices,int *usedIndices) const override
    {return ParticleQuadBatchSize(particles->m_nActiveParticles,first,vertices,indices,usedVertices,usedIndices);}
    void Render(IMatRenderContext *context,CParticleCollection *particles,const Vector4D &modulation,void *data,int view) const override
    {
        if(ShouldCullParticleSystem(m_cullData,particles,context,view))return;
        IMaterial *material=particles->m_pDef->GetMaterial();if(!material)return;
        auto &state=*static_cast<TrailParticleContext *>(data);
        if(state.visibility.m_bUseVisibility)
            SetupParticleVisibility(particles,&state.visibility,VisibilityInputs,&state.queryHandle,context);
        CCachedParticleBatches *cache=SelectParticleTrailCache(particles,material->IsSpriteCard(),state.visibility.m_bUseVisibility);
        int count;const ParticleRenderData_t *end=particles->GetRenderList(context,true,&count,&state.visibility);
        DrawParticleTrailBatches(Settings(),particles,end,count,m_flAnimationRate,m_bIgnoreDT,particles->m_Sheet,
            m_FadeColor,material,context,modulation,cache);
    }
    void RenderUnsorted(CParticleCollection *particles,void *data,IMatRenderContext *context,CMeshBuilder &builder,int vertexOffset,int first,int count) const override
    {
        if(first<0 || count<=0 || first>=particles->m_nActiveParticles)return;
        Vector camera;context->GetWorldSpaceCameraPosition(&camera);
        auto &state=*static_cast<TrailParticleContext *>(data);
        std::vector<ParticleRenderData_t> records(MAX(4,(particles->m_nActiveParticles+3)&~3));
        GenerateParticleRenderData(particles,records.data(),camera,nullptr,state.visibility,false);
        const int last=first+MIN(count,particles->m_nActiveParticles-first);int emitted=0;
        for(int i=first;i<last;++i)
            if(AppendAnimatedParticleTrailQuad(Settings(),particles,records[i],camera,m_flAnimationRate,m_bIgnoreDT,
                particles->m_Sheet,builder,vertexOffset+emitted*4))++emitted;
    }
    Vector4D m_FadeColor;
    float m_flAnimationRate,m_flLengthFadeInTime,m_flMaxLength,m_flMinLength;
    bool m_bConstrainRadius,m_bIgnoreDT;
    CullSystemByControlPointData_t m_cullData;
private:
    ParticleTrailGeometrySettings Settings() const
    {return {m_flLengthFadeInTime,m_flMinLength,m_flMaxLength,m_bConstrainRadius};}
};
static_assert(sizeof(C_OP_RenderSpritesTrail)==184,"Native Windows x86 trail renderer layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RenderSpritesTrail,"render_sprite_trail",OPERATOR_SINGLETON);
BEGIN_PARTICLE_RENDER_OPERATOR_UNPACK(C_OP_RenderSpritesTrail)
    DMXELEMENT_UNPACK_FIELD("animation rate",".1",float,m_flAnimationRate)
    DMXELEMENT_UNPACK_FIELD("length fade in time","0",float,m_flLengthFadeInTime)
    DMXELEMENT_UNPACK_FIELD("max length","2000",float,m_flMaxLength)
    DMXELEMENT_UNPACK_FIELD("min length","0",float,m_flMinLength)
    DMXELEMENT_UNPACK_FIELD("constrain radius to length","1",bool,m_bConstrainRadius)
    DMXELEMENT_UNPACK_FIELD("ignore delta time","0",bool,m_bIgnoreDT)
    DMXELEMENT_UNPACK_FIELD("tail color and alpha scale factor","1 1 1 1",Vector4D,m_FadeColor)
    DMXELEMENT_UNPACK_FIELD("cull system when CP normal faces away from camera","-1",int,m_cullData.m_nCullControlPoint)
    DMXELEMENT_UNPACK_FIELD("cull system starting at this recursion depth","-1",int,m_cullData.m_nViewRecursionDepthStart)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderSpritesTrail)
void RegisterParticleTrailRenderer(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderSpritesTrailFactory);}
