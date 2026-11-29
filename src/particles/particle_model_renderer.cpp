#include <cmath>
#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"

static void NormalizeModelAxis(Vector &axis)
{
    const float length=std::sqrt((axis.x*axis.x+axis.y*axis.y)+axis.z*axis.z);
    axis*=1.0f/(length+1.1920928955078125e-7f);
}
static int ModelSequence(float value)
{
    return !std::isfinite(value)||value>=2147483648.0f||value< -2147483648.0f?
        (-2147483647-1):int(value);
}
class C_OP_RenderModels final : public CParticleRenderOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RenderModels);
public:
    uint32 GetReadAttributes() const override { return (uint32(1)<<(unsigned(m_nAnimationScaleField)&31u))|0x3112d9; }
    uint32 GetWrittenAttributes() const override { return 0; }
    bool IsBatchable() const override { return false; }
    void Precache() override
    {
        auto *query=g_pParticleSystemMgr->Query();m_pModels[0]=query->GetModel(m_pszModelNames[0]);
        m_nActivity=m_ActivityName[0]?query->GetActivityNumber(m_pModels[0],m_ActivityName):-1;
    }
    void Render(IMatRenderContext *context,CParticleCollection *particles,const Vector4D &,void *,int) const override
    {
        CParticleVisibilityData visibility={1,1,false};int count;
        const ParticleRenderData_t *end=particles->GetRenderList(context,false,&count,&visibility);
        auto *query=g_pParticleSystemMgr->Query();query->BeginDrawModels(count,particles->m_Center,particles);
        while(count-- >0)
        {
            const int i=(--end)->m_nIndex;
            const auto scalar=[&](int attribute){return *particles->GetFloatAttributePtr(attribute,i);};
            const float *position=particles->GetFloatAttributePtr(0,i);
            const float *axis=particles->GetFloatAttributePtr(21,i);
            Vector normal(axis[0],axis[4],axis[8]);NormalizeModelAxis(normal);
            Vector tangent;
            const auto makeTangent=[&]()
            {
                tangent.Init(normal.z+(1-normal.z)*(normal.y*normal.y),0,-normal.x);
                NormalizeModelAxis(tangent);
                tangent-=normal*DotProduct(tangent,normal);NormalizeModelAxis(tangent);
            };
            makeTangent();
            if(std::fabs(DotProduct(tangent,normal))>=.1f)makeTangent();
            Vector side;CrossProduct(normal,tangent,side);
            const float radius=scalar(3);
            matrix3x4_t basis,angles,transform;
            const Vector first=m_bOrientZ?side:normal;
            const Vector second=m_bOrientZ?-tangent:tangent;
            const Vector third=m_bOrientZ?normal:side;
            for(int row=0;row<3;++row)
            {
                basis[row][0]=first[row]*radius;basis[row][1]=second[row]*radius;
                basis[row][2]=third[row]*radius;basis[row][3]=0;
            }
            AngleMatrix(QAngle(scalar(20)*57.295780181884766f,scalar(12)*57.295780181884766f,
                scalar(4)*57.295780181884766f),angles);
            ConcatTransforms(basis,angles,transform);
            transform[0][3]=position[0];transform[1][3]=position[4];transform[2][3]=position[8];
            const float *color=particles->GetFloatAttributePtr(6,i);
            const float rate=m_bScaleAnimationRate?scalar(m_nAnimationScaleField)*m_flAnimationRate:m_flAnimationRate;
            query->DrawModel(m_pModels[0],transform,particles,i,ModelSequence(scalar(9)),1,m_nSkin,
                m_nActivity==-1?ModelSequence(scalar(13)):m_nActivity,rate,color[0],color[4],color[8],scalar(16)*scalar(7));
        }
        query->FinishDrawModels(particles);
    }
    char m_ActivityName[256];
    char m_pszModelNames[1][256];
    void *m_pModels[1];
    bool m_bOrientZ;
    bool m_bScaleAnimationRate;
    int m_nAnimationScaleField;
    int m_nSkin;
    int m_nActivity;
    float m_flAnimationRate;
};
DEFINE_PARTICLE_OPERATOR(C_OP_RenderModels,"Render models",OPERATOR_SINGLETON);
BEGIN_PARTICLE_RENDER_OPERATOR_UNPACK(C_OP_RenderModels)
    DMXELEMENT_UNPACK_FIELD_STRING("sequence 0 model","NONE",m_pszModelNames[0])
    DMXELEMENT_UNPACK_FIELD("animation rate","30.0",float,m_flAnimationRate)
    DMXELEMENT_UNPACK_FIELD("scale animation rate","0",bool,m_bScaleAnimationRate)
    DMXELEMENT_UNPACK_FIELD("animation rate scale field","10",int,m_nAnimationScaleField)
    DMXELEMENT_UNPACK_FIELD("orient model z to normal","0",bool,m_bOrientZ)
    DMXELEMENT_UNPACK_FIELD("skin number","0",int,m_nSkin)
    DMXELEMENT_UNPACK_FIELD_STRING("activity override","",m_ActivityName)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RenderModels)
void RegisterParticleModelRenderer(CParticleSystemMgr &manager)
{ manager.AddParticleOperator(FUNCTION_RENDERER,&s_C_OP_RenderModelsFactory); }
