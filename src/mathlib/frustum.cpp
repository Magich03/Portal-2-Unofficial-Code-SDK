// Portal 2 plane packets. Layout and boundary semantics verified against
// the reference math library; see tools/tests/frustum_test.cpp.
#include "mathlib/ssemath.h"
#include "mathlib/vplane.h"
#include <cstring>

void fourplanes_t::ComputeSignbits()
{
    xSign = CmpLtSIMD(nX, Four_Zeros);
    ySign = CmpLtSIMD(nY, Four_Zeros);
    zSign = CmpLtSIMD(nZ, Four_Zeros);
    nXAbs = AndSIMD(nX, LoadAlignedSIMD(g_SIMD_clear_signmask));
    nYAbs = AndSIMD(nY, LoadAlignedSIMD(g_SIMD_clear_signmask));
    nZAbs = AndSIMD(nZ, LoadAlignedSIMD(g_SIMD_clear_signmask));
}

void fourplanes_t::SetPlane(int index, const Vector &normal, float distance)
{
    Assert(index >= 0 && index < 4);
    SubFloat(nX, index) = normal.x;
    SubFloat(nY, index) = normal.y;
    SubFloat(nZ, index) = normal.z;
    SubFloat(dist, index) = distance;
    ComputeSignbits();
}

void fourplanes_t::GetPlane(int index, Vector *normal, float *distance) const
{
    Assert(index >= 0 && index < 4);
    normal->Init(SubFloat(nX, index), SubFloat(nY, index), SubFloat(nZ, index));
    *distance = SubFloat(dist, index);
}

void fourplanes_t::Set4Planes(const VPlane *p)
{
    for (int i = 0; i < 4; ++i)
    {
        SubFloat(nX, i) = p[i].m_Normal.x;
        SubFloat(nY, i) = p[i].m_Normal.y;
        SubFloat(nZ, i) = p[i].m_Normal.z;
        SubFloat(dist, i) = p[i].m_Dist;
    }
    ComputeSignbits();
}

void fourplanes_t::Set2Planes(const VPlane *p)
{
    // The last packet contains near/far plus two inert lanes, not duplicates.
    nX = nY = nZ = dist = Four_Zeros;
    for (int i = 0; i < 2; ++i)
    {
        SubFloat(nX, i) = p[i].m_Normal.x;
        SubFloat(nY, i) = p[i].m_Normal.y;
        SubFloat(nZ, i) = p[i].m_Normal.z;
        SubFloat(dist, i) = p[i].m_Dist;
    }
    ComputeSignbits();
}

void fourplanes_t::Get4Planes(VPlane *p)
{
    for (int i = 0; i < 4; ++i) GetPlane(i, &p[i].m_Normal, &p[i].m_Dist);
}

void fourplanes_t::Get2Planes(VPlane *p)
{
    for (int i = 0; i < 2; ++i) GetPlane(i, &p[i].m_Normal, &p[i].m_Dist);
}

Frustum_t::Frustum_t() { std::memset(planes, 0, sizeof(planes)); }

void Frustum_t::SetPlane(int i, const Vector &normal, float distance)
{
    Assert(i >= 0 && i < FRUSTUM_NUMPLANES);
    planes[i / 4].SetPlane(i % 4, normal, distance);
}

void Frustum_t::GetPlane(int i, Vector *normal, float *distance) const
{
    Assert(i >= 0 && i < FRUSTUM_NUMPLANES);
    planes[i / 4].GetPlane(i % 4, normal, distance);
}

void Frustum_t::SetPlanes(const VPlane *p)
{
    planes[0].Set4Planes(p);
    planes[1].Set2Planes(p + 4);
}

void Frustum_t::GetPlanes(VPlane *p)
{
    planes[0].Get4Planes(p);
    planes[1].Get2Planes(p + 4);
}

static fltx4 SelectPlaneCorner(const fltx4 &negative, const fltx4 &low, const fltx4 &high)
{
    return OrSIMD(AndSIMD(negative, low), AndNotSIMD(negative, high));
}

bool Frustum_t::CullBox(const fltx4 &mins, const fltx4 &maxs) const
{
    for (const fourplanes_t &p : planes)
    {
        const fltx4 x = MulSIMD(p.nX, SelectPlaneCorner(p.xSign, SplatXSIMD(mins), SplatXSIMD(maxs)));
        const fltx4 y = MulSIMD(p.nY, SelectPlaneCorner(p.ySign, SplatYSIMD(mins), SplatYSIMD(maxs)));
        const fltx4 z = MulSIMD(p.nZ, SelectPlaneCorner(p.zSign, SplatZSIMD(mins), SplatZSIMD(maxs)));
        if (TestSignSIMD(CmpLtSIMD(AddSIMD(AddSIMD(z, y), x), p.dist))) return true;
    }
    return false;
}

bool Frustum_t::CullBox(const Vector &mins, const Vector &maxs) const
{
    return CullBox(LoadUnaligned3SIMD(mins.Base()), LoadUnaligned3SIMD(maxs.Base()));
}

bool Frustum_t::CullBoxCenterExtents(const fltx4 &center, const fltx4 &extents) const
{
    for (const fourplanes_t &p : planes)
    {
        const fltx4 x = AddSIMD(MulSIMD(p.nXAbs, SplatXSIMD(extents)), MulSIMD(p.nX, SplatXSIMD(center)));
        const fltx4 y = AddSIMD(MulSIMD(p.nYAbs, SplatYSIMD(extents)), MulSIMD(p.nY, SplatYSIMD(center)));
        const fltx4 z = AddSIMD(MulSIMD(p.nZAbs, SplatZSIMD(extents)), MulSIMD(p.nZ, SplatZSIMD(center)));
        if (TestSignSIMD(CmpLtSIMD(AddSIMD(AddSIMD(y, z), x), p.dist))) return true;
    }
    return false;
}

bool Frustum_t::CullBoxCenterExtents(const Vector &center, const Vector &extents) const
{
    return CullBoxCenterExtents(LoadUnaligned3SIMD(center.Base()), LoadUnaligned3SIMD(extents.Base()));
}
