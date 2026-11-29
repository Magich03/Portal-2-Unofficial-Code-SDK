#include <vector>
#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "materialsystem/imaterialvar.h"
#include "mathlib/vmatrix.h"
#include "particle_builtin_operators.h"
#include "particle_render_data.h"

struct SpriteParticleContext
{
    unsigned orientationToken,matrixToken;
    CParticleVisibilityData visibility;
    int queryHandle;
    bool warned,outline;
};
static_assert(sizeof(SpriteParticleContext)==28,"Native sprite context");

class C_OP_RenderSprites final : public CParticleRenderOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderSprites);
public:
    uint32 GetReadAttributes() const override {return 0x23db;}
    uint32 GetWrittenAttributes() const override {return 0;}
    uint64 GetReadControlPointMask() const override
    {
        uint64 result=0;
        for(int point:{m_nOrientationControlPoint,VisibilityInputs.m_nCPin})
            if(point>=0){const unsigned shift=unsigned(point)&255u;if(shift<64)result|=uint64(1)<<shift;}
        return result;
    }
    size_t GetRequiredContextBytes() const override {return sizeof(SpriteParticleContext);}
    void InitializeContextData(CParticleCollection *particles,void *data) const override
    {
        auto &state=*static_cast<SpriteParticleContext*>(data);
        state.orientationToken=state.matrixToken=0;state.queryHandle=0;state.warned=false;state.outline=false;
        state.visibility.m_bUseVisibility=VisibilityInputs.m_nCPin>=0||VisibilityInputs.m_flRadiusScaleFOVBase>0;
        if(auto *material=particles->m_pDef->GetMaterial())
            if(auto *var=material->FindVarFast("$perparticleoutline",&particles->m_pDef->m_nPerParticleOutlineMaterialVarToken))
                state.outline=var->GetIntValue()!=0;
    }
    int GetParticlesToRender(CParticleCollection *particles,void *,int first,int vertices,int indices,int *usedVertices,int *usedIndices) const override
    {return ParticleQuadBatchSize(particles->m_nActiveParticles,first,vertices,indices,usedVertices,usedIndices);}
    void Render(IMatRenderContext *context,CParticleCollection *particles,const Vector4D &modulation,void *data,int view) const override
    {
        if(ShouldCullParticleSystem(m_cullData,particles,context,view))return;
        auto *material=particles->m_pDef->GetMaterial();if(!material)return;
        auto &state=*static_cast<SpriteParticleContext*>(data);
        if(state.visibility.m_bUseVisibility)
            SetupParticleVisibility(particles,&state.visibility,VisibilityInputs,&state.queryHandle,context);
        if(auto *var=material->FindVarFast("$orientation",&state.orientationToken))
            var->SetIntValue(MAX(0,MIN(3,m_nOrientationType)));
        if(material->IsSpriteCard())
        {
            if(m_nOrientationType==2)
                if(auto *var=material->FindVarFast("$orientationMatrix",&state.matrixToken))
                {
                    VMatrix matrix;matrix.Identity();
                    if(m_nOrientationControlPoint>=0)particles->GetControlPointTransformAtCurrentTime(m_nOrientationControlPoint,&matrix);
                    var->SetMatrixValue(matrix);
                }
            const auto mode=state.outline?ParticleSpriteCardMode::Outline:
                m_nOrientationType==3?ParticleSpriteCardMode::Normal:
                m_flAnimationRate2*512.0f!=0?ParticleSpriteCardMode::DualSequence:ParticleSpriteCardMode::Ordinary;
            auto *cache=SelectParticleTrailCache(particles,true,state.visibility.m_bUseVisibility);
            DrawParticleSpriteCardBatches(particles,mode,&state.visibility,m_flAnimationRate,m_flAnimationRate2,m_bAnimateInFPS,
                material,context,modulation,cache);
            return;
        }
        state.warned=true;
        int count;
        if(m_nOrientationType==0&&!m_bFitCycleToLifetime)
        {
            auto **end=GetExtendedRenderList(particles,context,true,&count,&state.visibility);
            DrawCameraFacingParticleSpriteBatches(end,count,m_flAnimationRate,m_bAnimateInFPS,particles->m_Sheet,material,context,modulation);
        }
        else if(m_nOrientationType>=0&&m_nOrientationType<=2)
        {
            const auto *end=particles->GetRenderList(context,true,&count,&state.visibility);
            if(m_nOrientationType==0)DrawLifetimeCameraFacingParticleSpriteBatches(particles,end,count,material,context,modulation);
            else if(m_nOrientationType==1)DrawZAlignedParticleSpriteBatches(particles,end,count,m_flAnimationRate,particles->m_Sheet,material,context,modulation);
            else DrawOrientedParticleSpriteBatches(particles,end,count,m_nOrientationControlPoint,m_flAnimationRate,particles->m_Sheet,material,context,modulation);
        }
    }
    void RenderUnsorted(CParticleCollection *particles,void *data,IMatRenderContext *context,CMeshBuilder &builder,int vertexOffset,int first,int count) const override
    {
        if(first<0||count<=0||first>=particles->m_nActiveParticles)return;
        auto *material=particles->m_pDef->GetMaterial();if(!material)return;
        const bool card=material->IsSpriteCard();
        if(!card&&(m_nOrientationType<1||m_nOrientationType>2))return;
        Vector camera;context->GetWorldSpaceCameraPosition(&camera);
        auto &state=*static_cast<SpriteParticleContext*>(data);
        std::vector<ParticleRenderData_t> records(MAX(4,(particles->m_nActiveParticles+3)&~3));
        GenerateParticleRenderData(particles,records.data(),camera,nullptr,state.visibility,false);
        SpriteRenderInfo_t info;info.Init(particles,vertexOffset,m_flAnimationRate*512.0f,m_flAnimationRate2*512.0f,particles->m_Sheet);
        Vector forward(1,0,0),right(0,-1,0);
        if(!card&&m_nOrientationType==2&&m_nOrientationControlPoint>=0)
        {const auto &point=particles->ControlPoint(m_nOrientationControlPoint);forward=point.m_ForwardVector;right=point.m_RightVector;}
        const int last=first+MIN(count,particles->m_nActiveParticles-first);
        for(int i=first;i<last;++i)
        {
            if(card)AppendUnsortedParticleSpriteCard(info,i,records[i],m_bAnimateInFPS,builder);
            else if(m_nOrientationType==1)AppendZAlignedParticleSprite(info,records[i],camera,builder);
            else AppendOrientedParticleSprite(info,records[i],camera,forward,right,builder);
        }
    }
    float m_flAnimationRate,m_flAnimationRate2;
    bool m_bFitCycleToLifetime,m_bAnimateInFPS;
    int m_nOrientationType,m_nOrientationControlPoint;
    CullSystemByControlPointData_t m_cullData;
};
static_assert(sizeof(C_OP_RenderSprites)==168,"Native Windows x86 sprite renderer layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RenderSprites,"render_animated_sprites",OPERATOR_SINGLETON);
BEGIN_PARTICLE_RENDER_OPERATOR_UNPACK(C_OP_RenderSprites)
    DMXELEMENT_UNPACK_FIELD("animation rate",".1",float,m_flAnimationRate)
    DMXELEMENT_UNPACK_FIELD("animation_fit_lifetime","0",bool,m_bFitCycleToLifetime)
    DMXELEMENT_UNPACK_FIELD("orientation_type","0",int,m_nOrientationType)
    DMXELEMENT_UNPACK_FIELD("orientation control point","-1",int,m_nOrientationControlPoint)
    DMXELEMENT_UNPACK_FIELD("second sequence animation rate","0",float,m_flAnimationRate2)
    DMXELEMENT_UNPACK_FIELD("use animation rate as FPS","0",bool,m_bAnimateInFPS)
    DMXELEMENT_UNPACK_FIELD("cull system when CP normal faces away from camera","-1",int,m_cullData.m_nCullControlPoint)
    DMXELEMENT_UNPACK_FIELD("cull system starting at this recursion depth","-1",int,m_cullData.m_nViewRecursionDepthStart)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderSprites)
void RegisterParticleSpriteRenderer(CParticleSystemMgr &manager)
{manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderSpritesFactory);}
