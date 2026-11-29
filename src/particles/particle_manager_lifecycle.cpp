#include "particles/particles.h"
#include "trace.h"
#include "raytrace.h"
#include "particle_dictionary.h"
#include "materialsystem/imaterialsystem.h"
#include "tier1/KeyValues.h"
#include "dmxloader/dmxelement.h"

namespace
{
class CDefaultParticleSystemQuery final : public CBaseAppSystem<IParticleSystemQuery>
{
public:
    bool IsEditor() override { return false; }
    void GetLightingAtPoint(const Vector &, Color &tint) override { tint.SetColor(255,255,255,255); }
    void TraceLine(const Vector &, const Vector &, unsigned int, const IHandleEntity *, int, CBaseTrace *trace) override
    { trace->fraction = 1.0f; }
    bool IsPointInSolid(const Vector &, int) override { return false; }
    void GetRandomPointsOnControllingObjectHitBox(CParticleCollection *, int, int count, float, int,
        Vector *points, Vector, Vector *, int *, int, const char *) override
    {
        for (int i=0; i<count; ++i) points[i].Init();
    }
    void GetClosestControllingObjectHitBox(CParticleCollection *, int, int count, float,
        Vector *, Vector *relative, int *indices, int, const char *) override
    {
        for (int i=0; i<count; ++i)
        {
            if (indices) indices[i]=0;
            if (relative) relative[i].Init();
        }
    }
    void TraceAgainstRayTraceEnv(int, const FourRays &, fltx4, fltx4,
        RayTracingResult *result, int32) const override
    {
        result->HitDistance=ReplicateX4(1.0f);
        result->surface_normal.DuplicateVector(vec3_origin);
    }
    Vector GetCurrentViewOrigin() override { return vec3_origin; }
    int GetActivityCount() override { return 0; }
    float GetPixelVisibility(int *, const Vector &, float) override { return 0.0f; }
    void PreSimulate() override {}
    void PostSimulate() override {}
    void DebugDrawLine(const Vector &, const Vector &, int, int, int, bool, float) override {}
    void DrawModel(void *, const matrix3x4_t &, CParticleCollection *, int, int, int,
        int, int, float, float, float, float, float) override {}
    void UpdateProjectedTexture(int, IMaterial *, Vector &, float, float,
        float, float, float, float, void *&) override {}
};
CDefaultParticleSystemQuery defaultQuery;

const DmxElementUnpackStructure_t childUnpack[] = {
    {"delay", "0.0", AT_FLOAT, offsetof(ParticleChildrenInfo_t,m_flDelay), sizeof(float), NO_BIT_OFFSET, NOT_A_BITFIELD, nullptr, nullptr, nullptr, 0},
    {"end cap effect", "0", AT_BOOL, offsetof(ParticleChildrenInfo_t,m_bEndCap), sizeof(bool), NO_BIT_OFFSET, NOT_A_BITFIELD, nullptr, nullptr, nullptr, 0},
    {nullptr, nullptr, AT_UNKNOWN, 0, 0, NO_BIT_OFFSET, NOT_A_BITFIELD, nullptr, nullptr, nullptr, 0}
};
class CChildOperatorDefinition final : public IParticleOperatorDefinition
{
public:
    const char *GetName() const override { return nullptr; }
    CParticleOperatorInstance *CreateInstance(const DmObjectId_t &) const override { return nullptr; }
    const DmxElementUnpackStructure_t *GetUnpackStructure() const override { return childUnpack; }
    ParticleOperatorId_t GetId() const override { return OPERATOR_GENERIC; }
    uint32 GetFilter() const override { return 0; }
    bool IsObsolete() const override { return false; }
};
CChildOperatorDefinition childOperator;

}

CParticleSystemMgr::CParticleSystemMgr()
    : m_pParticleSystemDictionary(nullptr), m_SheetList(true,32),
      m_pVisualizedParticles(nullptr), m_VisualizedOperatorId{}, m_pQuery(&defaultQuery),
      m_pShadowDepthMaterial(nullptr), m_flLastSimulationTime(0), m_flLastSimulationDuration(0),
      m_bDidInit(false), m_bUsingDefaultQuery(true), m_bShouldLoadSheets(true), m_bAllowPrecache(true),
      m_nNumFramesMeasured(0), m_flFallbackBase(0), m_flFallbackMultiplier(0),
      m_flSimFallbackBaseMultiplier(0), m_flSimThresholdMs(0), m_nCPULevel(0), m_nGPULevel(0)
{
    InitAttributeTable();
}

bool CParticleSystemMgr::Init(IParticleSystemQuery *query, bool allowPrecache)
{
    if (g_pMaterialSystem && !g_pMaterialSystem->QueryInterface(MATERIAL_SYSTEM_INTERFACE_VERSION))
    {
        Warning("CParticleSystemMgr compiled using an old IMaterialSystem\n");
        return false;
    }
    if (m_bUsingDefaultQuery && query)
    {
        m_pQuery=query;
        m_bUsingDefaultQuery=false;
    }
    if (!m_bDidInit)
    {
        m_pParticleSystemDictionary=new CParticleSystemDictionary;
        AddParticleOperator(FUNCTION_CHILDREN,&childOperator);
        m_pShadowDepthMaterial=nullptr;
        if (g_pMaterialSystem)
        {
            auto *parameters=new KeyValues("DepthWrite");
            parameters->SetInt("$no_fullbright",1);
            parameters->SetInt("$model",0);
            parameters->SetInt("$alphatest",0);
            m_pShadowDepthMaterial=g_pMaterialSystem->CreateMaterial("__particlesDepthWrite",parameters);
        }
        SeedRandSIMD(12345678);
        m_bDidInit=true;
    }
    m_bAllowPrecache=allowPrecache;
    return true;
}

const DmxElementUnpackStructure_t *GetParticleChildUnpackStructure()
{
    return childUnpack;
}
