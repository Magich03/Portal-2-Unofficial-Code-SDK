#pragma once
#include "particles/particles.h"
#include "tier2/beamsegdraw.h"
#include "particle_rope_vertices.h"

struct RopeRenderInfo_t
{
    size_t m_nXYZStride;const fltx4 *m_pXYZ;
    size_t m_nRadStride;const fltx4 *m_pRadius;
    size_t m_nRGBStride;const fltx4 *m_pRGB;
    size_t m_nAlphaStride;const fltx4 *m_pAlpha;
    size_t m_nAlpha2Stride;const fltx4 *m_pAlpha2;
    CParticleCollection *m_pParticles;
    void Init(CParticleCollection *particles);
    void GenerateSeg(int index,BeamSeg_t *segment);
};

// Caller supplies (count-1)*subdivisions+1 output segments, count >= 1,
// subdivisions >= 1. Distance is the renderer context's running texture distance.
int GenerateRopeSegments(RopeRenderInfo_t &info,int first,int count,int subdivisions,
    float textureOffset,float textureScale,float &distance,BeamSeg_t *output);

// Settings consumed by rope mesh and spline-card paths. Internal SDK data,
// not an engine-facing class layout.
struct RopeMeshSettings
{
    int subdivisions;
    float textureScale, texelSize, scrollRate, textureOffset;
    int scaleCP1, scaleCP2;
    bool scaleByDistance, scaleScrollByDistance, scaleOffsetByDistance;
};
// Caller supplies normalized subdivisions >= 1, count >= 2 and an open
// builder with room for 2*((count-1)*subdivisions+1) vertices and
// 6*(count-1)*subdivisions indices. Sprite-card materials are handled elsewhere.
void RenderRopeMesh(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,CMeshBuilder &builder,
    int vertexOffset,int first,int count,float &distance);

// Samples interval [first, first+1] (at least two active particles). Spline-card
// ends extrapolate xyz and diameter; they do not duplicate the endpoint as the
// CPU ribbon path does. Normals are read only for oriented streams.
void SampleRopeCardSpan(CParticleCollection *particles,int first,bool oriented,RopeCardSpan &span);

struct RopeCardTextureState
{
    float textureV;
    float stepPerWorldUnit;
};
RopeCardTextureState InitializeRopeCardTexture(const RopeMeshSettings &settings,
    CParticleCollection *particles,float materialMappingWidth);
float RopeCardTextureStep(const RopeCardTextureState &texture,const RopeCardSpan &span);

// Complete unbatched spline-card stream. Caller provides 2*((active-1)*
// subdivisions+1) vertices and 6*(active-1)*subdivisions indices, with vertex
// count <= 65536. Subdivisions must be normalized (>=1). Returns vertices used.
// Only the three native stream types have instantiations.
template<class Vertex>
int GenerateRopeCardStream(const RopeMeshSettings &settings,CParticleCollection *particles,
    float mappingWidth,Vertex *vertices,unsigned short *indices);

// Draws a complete stream when it fits one native dynamic mesh. False means
// batching or an unsupported vertex format needs handling by the caller.
// The caller must invalidate an optional cache for the current frame and only
// provide it when native queue/sorting eligibility permits caching.
bool DrawRopeCardSingleBatch(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,
    CCachedParticleBatches *cache=nullptr);

// Bounded streaming draw. Adjacent meshes share an endpoint pair from the
// unbatched stream. Deliberately avoids the native split-loop overrun; see
// particle-rope-card-native-counts.json. Optional cache requires the same frame,
// material, particles and mesh budgets on reuse; caller owns eligibility/reset.
// Ropes exceeding the native cache slot count are drawn without caching.
bool DrawRopeCardBatches(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,
    CCachedParticleBatches *cache=nullptr);

// Native spline-card cache gate: queued material modes and unsorted systems.
// Reset happens before lazy allocation, matching the native first-use lifecycle.
CCachedParticleBatches *SelectRopeCardCache(CParticleCollection *particles);

// Native rope parameter/context setup. Returns t step; invalid nonpositive
// subdivision/texel-size values are normalized. NaN texel size is preserved.
float NormalizeRopeSettings(RopeMeshSettings &settings);
// Requires normalized subdivisions and room for subdivisions+1 floats.
// Returns the ordinary mesh texture scale; absent material uses 1.
float InitializeRopeContext(const RopeMeshSettings &settings,IMaterial *material,float *context);

bool RopeUsesControlPointScaling(const RopeMeshSettings &settings);
uint64 RopeReadControlPointMask(const RopeMeshSettings &settings);

// Ordinary (non-sprite-card) rope rendering across native mesh budgets.
// Returns false for a sprite-card material or a budget unable to draw a span.
bool DrawRopeMesh(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,float &distance);
