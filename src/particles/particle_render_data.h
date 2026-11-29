#pragma once
#include "particles/particles.h"
#include "particle_rope_vertices.h"
// Attribute view shared by the native sprite rendering paths. Strides are
// in SIMD vectors; zero denotes a constant attribute shared by every block.
struct SpriteRenderInfo_t
{
    size_t m_nXYZStride;const fltx4 *m_pXYZ;
    size_t m_nRotStride;const fltx4 *m_pRot;
    size_t m_nYawStride;const fltx4 *m_pYaw;
    size_t m_nRGBStride;const fltx4 *m_pRGB;
    size_t m_nCreationTimeStride;const fltx4 *m_pCreationTimeStamp;
    size_t m_nSequenceStride;const fltx4 *m_pSequenceNumber;
    size_t m_nSequence1Stride;const fltx4 *m_pSequence1Number;
    float m_flAgeScale,m_flAgeScale2;
    CSheet *m_pSheet;
    int m_nVertexOffset;
    CParticleCollection *m_pParticles;
    void Init(CParticleCollection *particles,int vertexOffset,float ageScale,float ageScale2,CSheet *sheet);
};
// Ordinary oriented sprites use the control point's forward/right basis
// (or +X/-Y without a control point). Advances the view's vertex offset only
// when a quad is emitted. Rotation attributes are radians.
bool AppendOrientedParticleSprite(SpriteRenderInfo_t &info,const ParticleRenderData_t &record,
    const Vector &camera,const Vector &forward,const Vector &right,CMeshBuilder &builder);
// Consumes a one-past-end render list backwards, resetting local indices for
// each hardware-budgeted mesh. Negative orientationCP selects the native XY basis.
bool DrawOrientedParticleSpriteBatches(CParticleCollection *particles,const ParticleRenderData_t *end,
    int count,int orientationCP,float animationRate,CSheet *sheet,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation);
bool AppendZAlignedParticleSprite(SpriteRenderInfo_t &info,const ParticleRenderData_t &record,
    const Vector &camera,CMeshBuilder &builder);
bool DrawZAlignedParticleSpriteBatches(CParticleCollection *particles,const ParticleRenderData_t *end,
    int count,float animationRate,CSheet *sheet,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation);
// Emits view-space geometry from the native extended render-list entry.
// The draw caller must use the corresponding identity view state.
bool AppendCameraFacingParticleSprite(const ParticleFullRenderData_Scalar_View &record,
    const matrix3x4_t &view,float animationRate,bool animateAsFPS,CSheet *sheet,
    CMeshBuilder &builder,int vertexOffset);
bool AppendLifetimeCameraFacingParticleSprite(CParticleCollection *particles,const ParticleRenderData_t &record,
    const matrix3x4_t &view,CMeshBuilder &builder,int vertexOffset);
// Lifetime fitting consumes ordinary records and current collection attributes.
bool DrawLifetimeCameraFacingParticleSpriteBatches(CParticleCollection *particles,
    const ParticleRenderData_t *end,int count,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation);
// Pointer list uses the native extended-render-list one-past-end convention.
// Temporarily replaces the view matrix, supplying the original to clip planes.
bool DrawCameraFacingParticleSpriteBatches(const ParticleFullRenderData_Scalar_View *const *end,
    int count,float animationRate,bool animateAsFPS,CSheet *sheet,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation);
// Shader card variants share position/color, two frame rectangles, blend,
// rotation/radius/yaw, corner ID and the second image's first rectangle.
bool AppendParticleSpriteCard(const ParticleFullRenderData_Scalar_View &record,
    SpriteRenderInfo_t &info,bool animateAsFPS,bool dualSequence,CMeshBuilder &builder);
bool AppendParticleSpriteCard(const ParticleRenderDataWithOutlineInformation_Scalar_View &record,
    SpriteRenderInfo_t &info,bool animateAsFPS,CMeshBuilder &builder);
bool AppendParticleSpriteCard(const ParticleRenderDataWithNormal_Scalar_View &record,
    SpriteRenderInfo_t &info,bool animateAsFPS,CMeshBuilder &builder);
enum class ParticleSpriteCardMode { Ordinary, DualSequence, Outline, Normal };
// Native unsorted cards read current attributes at the explicit particle index;
// the ordinary record supplies alpha/radius, not the attribute index.
bool AppendUnsortedParticleSpriteCard(SpriteRenderInfo_t &info,int particleIndex,
    const ParticleRenderData_t &record,bool animateAsFPS,CMeshBuilder &builder);
bool DrawParticleSpriteCardBatches(CParticleCollection *particles,ParticleSpriteCardMode mode,
    CParticleVisibilityData *visibility,float animationRate,float secondAnimationRate,bool animateAsFPS,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,CCachedParticleBatches *cache=nullptr);
// Generates native four-particle records; caller provides at least four slots,
// or the active count rounded up to four. Sorting is performed by the caller.
void GenerateParticleRenderData(CParticleCollection *particles, ParticleRenderData_t *out,
    const Vector &camera, const Vector *forward, const CParticleVisibilityData &visibility,
    bool distanceKeys);

void SetupParticleVisibility(CParticleCollection *particles,CParticleVisibilityData *visibility,
    const CParticleVisibilityInputs &inputs,int *queryHandle,IMatRenderContext *context);

struct CullSystemByControlPointData_t
{
    int m_nCullControlPoint;
    int m_nViewRecursionDepthStart;
};
bool ShouldCullParticleSystem(const CullSystemByControlPointData_t &data,
    CParticleCollection *particles,IMatRenderContext *context,int viewDepth);

// Native mesh counts for the sprite/trail and rope renderers. The rope
// subdivision count must already be normalized by its InitParams (>= 1).
int ParticleQuadBatchSize(int active,int first,int maxVertices,int maxIndices,int *vertices,int *indices);
int ParticleRopeBatchSize(int active,int first,int subdivisions,int maxVertices,int maxIndices,int *vertices,int *indices);

// Sprite-card ropes budget complete intervals, with an extra vertex pair for
// the final endpoint. This differs from the ordinary renderer's particle count.
// Normalized subdivisions >= 1 and nonnegative hardware budgets are required.
int ParticleRopeCardBatchCapacity(int active,int subdivisions,int maxVertices,int maxIndices);

// Scalar trail geometry used by the ordinary (non-sprite-card) mesh path.
// Degenerate camera alignment retains native floating-point behavior.
struct ParticleTrailGeometrySettings
{
    float fadeInTime,minLength,maxLength;
    bool constrainRadius;
};
bool GenerateParticleTrailQuad(const ParticleTrailGeometrySettings &settings,
    const Vector &position,const Vector &previous,const Vector &camera,
    float age,float inverseDeltaTime,float trailScale,float radius,Vector (&corners)[4]);

// Appends one visible ordinary trail to an open builder. textureRect is
// left/top/right/bottom from the selected sheet sample. vertexOffset is the
// mesh-local index of the first appended vertex (mesh base is added by builder).
bool AppendParticleTrailQuad(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t &record,
    const Vector &camera,float inverseDeltaTime,const Vector4D &textureRect,
    CMeshBuilder &builder,int vertexOffset);

struct SheetSequenceSample_t;
// Particle renderer sampling uses the low 32 bits of a truncated signed
// 64-bit product, unlike the general bitmap API's guarded 32-bit conversion.
const SheetSequenceSample_t *GetParticleSheetSample(CSheet *sheet,float age,float ageScale,int sequence);

bool AppendAnimatedParticleTrailQuad(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t &record,const Vector &camera,
    float animationRate,bool ignoreDeltaTime,CSheet *sheet,CMeshBuilder &builder,int vertexOffset);

// Shader trail uses the native 112-byte spline-card stream and approximate
// reciprocal-square-root normalization, distinct from the ordinary quad path.
bool GenerateParticleTrailCard(const ParticleTrailGeometrySettings &settings,
    const Vector &position,const Vector &previous,float age,float inverseDeltaTime,
    float trailScale,float radius,const Vector &color,uint8 alpha,
    const Vector4D &tailColorScale,const Vector4D &textureRect,FastRopeVertex_t (&vertices)[4]);

bool AppendAnimatedParticleTrailCard(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t &record,float animationRate,
    bool ignoreDeltaTime,CSheet *sheet,const Vector4D &tailColorScale,CMeshBuilder &builder,int vertexOffset);

// Consumes the native render list backwards from its one-past-end pointer.
// Budgets count visited records, while rejected trails consume no mesh space.
bool DrawParticleTrailBatches(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t *end,int count,
    float animationRate,bool ignoreDeltaTime,CSheet *sheet,const Vector4D &tailColorScale,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,
    CCachedParticleBatches *cache=nullptr);

// Native gate: queued, unsorted, sprite-card material, no visibility fading.
CCachedParticleBatches *SelectParticleTrailCache(CParticleCollection *particles,bool spriteCard,bool usesVisibility);
