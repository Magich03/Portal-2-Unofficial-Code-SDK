#pragma once
#include <cstddef>
#include "mathlib/vector.h"
#include "mathlib/vector4d.h"

// Native Portal 2 spline-card vertex streams. POSITION carries spline t,
// texture v and side, rather than a world-space position. TEXCOORD0..3
// carry spline xyz/diameter, 4 the texture rectangle, and 5 endpoint RGBA.
struct FastRopeVertex_t
{
    Vector m_vPosition;
    int m_vColor;
    Vector4D m_vP0, m_vP1, m_vP2, m_vP3;
    Vector4D m_vCorners, m_vEndPointColor;
};
// ORIENTATION=3 adds two three-component normals in TEXCOORD6 and 7.
struct FastRopeVertexNormal_t
{
    Vector m_vPosition;
    int m_vColor;
    Vector4D m_vP0, m_vP1, m_vP2, m_vP3;
    Vector4D m_vCorners, m_vEndPointColor;
    Vector m_vNormal0, m_vNormal1;
};
struct FastRopeVertexNormalCacheAligned_t : FastRopeVertexNormal_t
{
    int m_nPadding[2];
};
static_assert(sizeof(FastRopeVertex_t)==112,"Portal 2 spline-card vertex stride");
static_assert(sizeof(FastRopeVertexNormal_t)==136,"Portal 2 oriented spline-card vertex stride");
static_assert(sizeof(FastRopeVertexNormalCacheAligned_t)==144,"Portal 2 padded spline-card vertex stride");
static_assert(offsetof(FastRopeVertex_t,m_vColor)==12,"Packed color offset");
static_assert(offsetof(FastRopeVertex_t,m_vP0)==16,"Spline data offset");
static_assert(offsetof(FastRopeVertex_t,m_vCorners)==80,"Texture rectangle offset");
static_assert(offsetof(FastRopeVertex_t,m_vEndPointColor)==96,"Endpoint color offset");
static_assert(offsetof(FastRopeVertexNormal_t,m_vNormal0)==112,"First normal offset");
static_assert(offsetof(FastRopeVertexNormal_t,m_vNormal1)==124,"Second normal offset");

// One spline interval, already sampled from the collection. Color is the
// native packed vertex word; endpointColor remains floating-point RGBA.
struct RopeCardSpan
{
    Vector4D control[4];
    int packedColor;
    Vector4D endpointColor;
    Vector normal[2];
};
void WriteRopeCardPair(FastRopeVertex_t *output,const RopeCardSpan &span,float t,float textureV);
void WriteRopeCardPair(FastRopeVertexNormal_t *output,const RopeCardSpan &span,float t,float textureV);
void WriteRopeCardPair(FastRopeVertexNormalCacheAligned_t *output,const RopeCardSpan &span,float t,float textureV);
